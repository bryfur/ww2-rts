// navy [--days N] [--runs N] [--seed N] [--threads N] [--log] [--squadron NAME] [--start ID]: whole wars, on land by the theatre's rules, and
//     what became of the ships in them, beside history's figures by month (data/oob/sea_losses.tsv). The measure over many wars, not an aim for one.
// navy --alone ...: the war at sea by itself, with the land as history had it for a background (who is at war, who holds Gdynia and Hel): for looking
//     at the rules. navy --routes: how long some ways are.
#include "calendar.hpp"
#include "campaign/campaign.hpp"
#include "map/world.hpp"
#include "navy.hpp"
#include "table.hpp"
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <array>
#include <cstdlib>
#include <map>
#include <thread>
#include <tuple>
using namespace navy;

constexpr int kFirst = calendar::dayOf(1939, 9, 1), kHour = kFirst * 24;
struct Land : Shore {
    const map::World& world;
    std::vector<uint8_t> near;                                  // who holds the nearest land, by 2 km
    int side = 0;
    explicit Land(const map::World& w) : world(w) {
        side = int(w.ownerSide) / 2, near.assign(size_t(side) * size_t(side), 0);
        std::vector<int> queue;
        for (int y = 0; y < side; ++y) for (int x = 0; x < side; ++x) { const uint8_t o = w.owner[size_t(y * 2) * w.ownerSide + size_t(x * 2)]; if (o && o != 255) near[size_t(y * side + x)] = o, queue.push_back(y * side + x); }
        for (size_t k = 0, round = 0, end = queue.size(); round < 6; ++round, end = queue.size()) for (; k < end; ++k) for (int d : {1, -1, side, -side}) if (const int o = queue[k] + d; o >= 0 && size_t(o) < near.size() && !near[size_t(o)]) near[size_t(o)] = near[size_t(queue[k])], queue.push_back(o);
    }
    uint8_t germany = 0, poland = 0;
    Point gdynia, hel;
    int fallsGdynia = kHour + 13 * 24, fallsHel = kHour + 31 * 24;
    uint8_t owner(Point p) const override {
        const int x = int((p.x + 4096000.0) / 4000 * 1), y = int((p.y + 3686400.0) / 4000 * 1);
        (void)x, (void)y;
        const int cx = int((p.x + 4096000.0) / (double(8192000) / side)), cy = int((p.y + 3686400.0) / (double(8192000) / side));
        uint8_t o = cx < 0 || cy < 0 || cx >= side || cy >= side ? uint8_t(0) : near[size_t(cy * side + cx)];
        if (o < kNations && names[o] == "Danzig") o = germany;
        if (o == poland && apart(p, gdynia) < 12000 && hour >= fallsGdynia) o = germany;
        if (o == poland && apart(p, hel) < 30000 && hour >= fallsHel) o = germany;
        return o;
    }
    bool stands(const std::string&, uint8_t nation, Point p) const override { return !fallen[nation] && owner(p) == nation; }
    std::vector<std::string> names;
};

// ---- Whole wars -------------------------------------------------------------------------------------------------
struct Row { std::string group, what; };
// What a war's losses come to under the names of sea_losses.tsv, month by month: [month][side, group, what] = ships, tons.
using Books = std::map<int, std::map<std::string, std::pair<double, double>>>;
static Books books(const Navy& n, int until) {
    Books b;
    for (auto& l : n.losses) {
        const int month = calendar::monthOf(l.hour / 24);
        if (l.hour >= until) continue;
        const std::string who = n.book->nations[l.nation], hunter = n.book->nations[l.by];
        const Cause c = Cause(l.cause);
        auto put = [&](const std::string& key) { auto& e = b[month][key]; e.first += 1, e.second += l.tons; };
        if (l.kind == Kind::Merchant) {
            if (who == "Germany" || who == "Italy") continue;
            const char* cause = c == Cause::Torpedo ? "submarine" : c == Cause::Mine ? "mine" : c == Cause::Bombs ? "aircraft" : l.ship == -1 ? "submarine" : "warship";
            put(std::string("merchant ships: ") + cause), put("merchant ships: total");
        } else if (c != Cause::Interned && l.ship >= 0) {
            const Ship& s = n.ships[size_t(l.ship)];
            if (s.kind == Kind::Submarine) put(who + ": submarines");
            else if (s.kind == Kind::Destroyer) put(who + ": destroyers");
            else if (s.kind <= Kind::Cruiser) put(who + ": larger ships");
            else put(who + ": small craft");
        }
    }
    return b;
}
static int wars(const std::string& data, const std::string& id, int days, int runs, int threads, uint64_t seed, bool log, const std::string& watch, const std::string& country) {
    map::World world;
    std::string error;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    auto ground = campaign::readGround(world, error);
    campaign::Campaign start;
    std::vector<std::string> notes;
    if (!ground || !campaign::readStart(campaign::findFiles("."), world, ground, start, error, notes, id, country.empty() ? "Germany" : country)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    if (!start.sea) { for (auto& n : notes) printf("  %s\n", n.c_str()); return fprintf(stderr, "no navies\n"), 1; }
    const int end = start.hour / 24 * 24 + days * 24;
    std::vector<Books> all(static_cast<size_t>(runs));
    std::vector<std::map<std::string, std::string>> fates(static_cast<size_t>(runs));
    std::vector<double> spent(size_t(runs), 0.0);
    std::vector<std::map<int, std::map<std::string, double>>> means(static_cast<size_t>(runs));       // by month: what was done, beside what came of it
    std::vector<std::vector<std::pair<int, int>>> fields(static_cast<size_t>(runs));       // German ones: mines, and merchant ships sunk by them
    std::atomic<int> next{0};
    std::atomic<bool> back{true};                                // the first war, saved and opened
    auto one = [&](int r) {
        campaign::Campaign c = start;
        c.seed = seed + uint64_t(r);
        const auto t = std::chrono::steady_clock::now();
        size_t told = 0, heard = 0;
        std::map<std::array<int, 3>, std::pair<int, int>> seen;  // German minefields: when and where laid; mines, merchant ships sunk
        while (c.hour < end) {
            if (log && !country.empty() && c.hour % 24 == 9) for (auto& paper : c.asks()) printf("%s  -- asked: row %d, done on %s\n", calendar::words(c.hour / 24).c_str(), paper.row, calendar::words(paper.due).c_str());
            for (auto& paper : c.asks()) c.answer(paper.row, states::Reply::Go);        // a player who signs what his state lays before him
            c.step();
            for (size_t k = heard; k < c.events.size(); ++k) if (const auto& e = c.events[k]; e.what == campaign::Event::Sea && e.squadron >= 0 && (e.text.find(" without success") != std::string::npos || (e.text.find("torpedoed and sinks") != std::string::npos && e.nation == c.sea.squadrons[size_t(e.squadron)].nation))) means[size_t(r)][calendar::monthOf(e.hour / 24)]["attacks by submarines on warships"] += 1;
            for (size_t k = heard; k < c.events.size(); ++k) if (c.events[k].what == campaign::Event::Sea && c.nations[c.events[k].nation].name == "Germany" && c.events[k].text.find(" sights a convoy") != std::string::npos) means[size_t(r)][calendar::monthOf(c.events[k].hour / 24)]["convoys met by ocean submarines"] += 1;
            for (size_t k = heard; k < c.events.size(); ++k) if (const auto& e = c.events[k]; e.what == campaign::Event::Sea && e.squadron >= 0 && e.text.find(" ship of ") != std::string::npos && e.text.find(" sunk by U-") != std::string::npos && e.text.find("A German") != 0) {
                auto& m = means[size_t(r)][calendar::monthOf(e.hour / 24)];
                m[e.text.find("in convoy") != std::string::npos ? "sunk by U-boats in convoy" : "sunk by U-boats alone"] += 1;
                if (e.squadron >= 0) m[c.sea.book->classes[size_t(c.sea.ships[size_t(c.sea.squadrons[size_t(e.squadron)].ships.empty() ? 0 : c.sea.squadrons[size_t(e.squadron)].ships[0])].type)].torpedoes > 8 ? "sunk by ocean submarines" : "sunk by small submarines"] += 1;
            }
            for (; heard < c.events.size(); ++heard) if (const auto& e = c.events[heard]; e.what == campaign::Event::Sea) if (const size_t at_ = e.text.find(" mines laid"); at_ != std::string::npos) {
                const size_t from = e.text.rfind(' ', at_ - 1);
                const char* by = e.squadron < 0 ? "aircraft" : c.sea.squadrons[size_t(e.squadron)].kind == Kind::Submarine ? "submarines" : "ships";
                auto& m = means[size_t(r)][calendar::monthOf(e.hour / 24)];
                m[c.nations[e.nation].name + ": mines laid by " + by] += std::atoi(e.text.c_str() + (from == std::string::npos ? 0 : from + 1)), m[c.nations[e.nation].name + ": fields laid by " + by] += 1;
            }
            // Measures that are not the number of losses: ships in convoy, those of them sunk, and what submarines used.
            if (c.hour % 24 == 0) for (size_t k = 0; k < c.sea.traffic.size(); ++k) if (const auto& t = c.sea.traffic[k]; t.convoys >= 0 && t.convoys <= c.hour) means[size_t(r)][calendar::monthOf(c.hour / 24)]["ships sailed in convoy"] += c.sea.book->routes[k].ships * 2 * t.open / 1000 * 24 / 730.0;
            for (auto& m : c.sea.mines) if (c.nations[m.nation].name == "Germany" && m.hour > c.start) seen[{m.hour, m.a.x, m.a.y}] = {m.number, m.sunk};
            if (c.hour % 24 == 12) for (auto& q : c.sea.squadrons) if (q.kind == Kind::Submarine && q.sea() && !q.ships.empty() && c.nations[q.nation].name == "Germany") {
                const auto month = calendar::dateOf(c.hour / 24);
                means[size_t(r)][calendar::monthOf(c.hour / 24)][c.sea.book->classes[size_t(c.sea.ships[size_t(q.ships[0])].type)].range > 5000 ? "Germany: ocean submarines at sea" : "Germany: small submarines at sea"] += 1.0 / calendar::daysIn(month.year, month.month);
            }
            if (log && !country.empty()) for (size_t k = told; k < c.events.size(); ++k) if (const auto& e = c.events[k]; e.what == campaign::Event::War || e.what == campaign::Event::Asks) printf("%s %02d:00  -- %s\n", calendar::words(e.hour / 24).c_str(), e.hour % 24, e.text.c_str());
            if (log) for (; told < c.events.size(); ++told) if (const auto& e = c.events[told]; e.what == campaign::Event::Sea && (country.empty() || (e.weight > 0 && c.hears(c.player, e)))) printf("%s %02d:%02d  %s[%s] %s\n", calendar::words(e.hour / 24).c_str(), e.hour % 24, e.minute, e.weight > 1 ? "** " : "", c.nations[e.nation].name.c_str(), e.text.c_str());
            const Navy& n = c.sea;
            if (!watch.empty()) for (size_t k = 0; k < n.squadrons.size(); ++k) if (const Squadron& q = n.squadrons[k]; (watch == "all" || q.name.rfind(watch, 0) == 0) && !q.ships.empty()) { const Pose p = n.lead(int(k), 0); double lon, lat; map::unproject(p.x, p.y, lon, lat); const Ship& s = n.ships[size_t(q.ships[0])]; printf("  %s %02d:00 %s: %.3f %.3f, %s%s, %d knots, %d ships, hull %d, engine %d, fuel %d, %s\n", calendar::words(n.hour / 24).c_str(), n.hour % 24, q.name.c_str(), lon, lat, words(q.task.order), p.moored ? " moored" : "", q.knots, n.fit(q), s.hull, s.engine, s.miles, words(Why(q.why)));
                for (auto& f : n.falls) if (f.squadron == int(k)) { double x, y; map::unproject(f.at.x, f.at.y, x, y); printf("      %d shells of %d mm on %.4f %.4f, minute %d to %d\n", f.shells, f.calibre, x, y, f.from / 60, f.until / 60); } }
        }
        for (auto& [key, f] : seen) fields[size_t(r)].push_back(f);
        spent[size_t(r)] = std::chrono::duration<double>(std::chrono::steady_clock::now() - t).count();
        all[size_t(r)] = books(c.sea, end);
        for (auto& s : c.sea.ships) if (c.nations[s.nation].name == "Poland" || (runs == 1 && s.gone())) fates[size_t(r)][s.name] = s.gone() ? s.fate.substr(0, s.fate.find(',')) + (runs == 1 ? ", " + calendar::words(s.endHour / 24) : "") : s.squadron >= 0 && c.sea.squadrons[size_t(s.squadron)].port >= 0 ? "at " + c.sea.book->ports[size_t(c.sea.squadrons[size_t(s.squadron)].port)].name : "afloat";
        if (r == 0) { campaign::Campaign again = start; const auto bytes = c.save(); back = again.load(bytes) && again.hash() == c.hash(); printf("a save of %zu bytes, %zu of them the sea's%s\n", bytes.size(), c.sea.save().size(), back ? "" : ": IT DOES NOT COME BACK"); }
    };
    std::vector<std::thread> pool;
    for (int t = 0; t < std::min(threads, runs); ++t) pool.emplace_back([&] { for (int r; (r = next++) < runs;) one(r); });
    for (auto& t : pool) t.join();
    double sum = 0;
    for (double s : spent) sum += s;
    printf("%d wars of %d days from %s: %.1f ms an hour\n", runs, days, calendar::words(start.hour / 24).c_str(), sum * 1000 / runs / (days * 24));
    // What each field sank, beside what is told of those of 1939: a measure of the mine itself, apart from how many are laid.
    for (auto [name, few, much] : {std::tuple{"fields of up to 12 mines (history: 34 fields, mean 1.1, none 11 times, most 4)", 0, 12}, std::tuple{"fields of 13 to 40, and of seaplanes", 13, 40}, std::tuple{"fields of 60 and more (history: 5 fields, 2 to 13, mean 8)", 60, 100000}}) {
        std::map<int, int> count;
        double sunk = 0, all_ = 0;
        for (auto& f : fields) for (auto [n, k] : f) if (n >= few && n <= much) ++count[k], sunk += k, ++all_;
        printf("%s: %.0f in all the wars, mean %.2f; sunk x fields:", name, all_, sunk / std::max(1.0, all_));
        for (auto [k, n] : count) printf(" %dx%d", k, n);
        printf("\n");
    }
    // History beside it.
    Books past;
    if (Table t; t.read(findFiles().oob + "/sea_losses.tsv")) for (auto& r : t.rows) {
        int y = 0, m = 0;
        std::sscanf(t.text(r, "month").c_str(), "%d-%d", &y, &m);
        const std::string group = t.text(r, "group"), what = t.text(r, "what"), side = t.text(r, "side");
        std::string key;
        if (group == "cause") key = "merchant ships: " + (what == "unknown and other" ? "submarine" : what);
        else if (group == "total") key = "merchant ships: total";
        else if (group == "warships") key = side + (what == "submarine" ? ": submarines" : what == "destroyer" ? ": destroyers" : ": larger ships");
        else continue;
        auto& e = past[calendar::monthOf(calendar::dayOf(y, m, 1))][key];
        e.first += t.number(r, "ships"), e.second += t.number(r, "tons");
    }
    for (int m = calendar::monthOf(start.hour / 24); m <= calendar::monthOf(end / 24 - 1); ++m) {
        const calendar::Date d = calendar::dateOfMonth(m);
        printf("%s %d\n", calendar::monthName(d.month), d.year);
        std::map<std::string, double> done;
        for (auto& o : means) for (auto& [k, v] : o[m]) done[k] += v / runs;
        for (auto& [k, v] : done) printf("  %-34s %7.1f\n", k.c_str(), v);
        std::map<std::string, int> keys;
        for (auto& b : all) if (b.count(m)) for (auto& [k, v] : b.at(m)) keys[k] = 1;
        for (auto& [k, v] : past[m]) keys[k] = 1;
        for (auto& [k, _] : keys) {
            std::vector<double> n; double tons = 0;
            for (auto& b : all) { double x = 0; if (b.count(m) && b.at(m).count(k)) x = b.at(m).at(k).first, tons += b.at(m).at(k).second / runs; n.push_back(x); }
            std::sort(n.begin(), n.end());
            double mean = 0;
            for (double x : n) mean += x / runs;
            const auto h = past[m].count(k) ? past[m].at(k) : std::pair(0.0, 0.0);
            printf("  %-34s %6.1f (%.0f-%.0f)  %7.0f t   history %3.0f  %7.0f t\n", k.c_str(), mean, n.front(), n.back(), tons, h.first, h.second);
        }
    }
    std::map<std::string, std::map<std::string, int>> of;
    for (auto& f : fates) for (auto& [name, fate] : f) ++of[name][fate];
    for (auto& [name, f] : of) { printf("  %-28s", name.c_str()); for (auto& [w, k] : f) if (runs > 1) printf("  %s %d", w.c_str(), k); else printf("  %s", w.c_str()); printf("\n"); }
    return back ? 0 : 1;
}

int main(int argc, char** argv) {
    std::string data = std::getenv("WW2_DATA") ? std::getenv("WW2_DATA") : ".", error, watch, which;
    int days = 35, runs = 1, threads = 5;
    uint64_t seed = 1;
    std::string voyage, there;
    int after = 0;
    std::string fleets, country;                                // --country: who the player is; --log then tells what he hears
    bool log = false, routes = false, alone = false;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        if (a == "--days" && i + 1 < argc) days = std::atoi(argv[++i]);
        else if (a == "--runs" && i + 1 < argc) runs = std::atoi(argv[++i]);
        else if (a == "--seed" && i + 1 < argc) seed = strtoull(argv[++i], nullptr, 10);
        else if (a == "--log") log = true;
        else if (a == "--alone") alone = true;
        else if (a == "--threads" && i + 1 < argc) threads = std::atoi(argv[++i]);
        else if (a == "--start" && i + 1 < argc) which = argv[++i];
        else if (a == "--country" && i + 1 < argc) country = argv[++i];
        else if (a == "--voyage" && i + 2 < argc) voyage = argv[i + 1], there = argv[i + 2], i += 2;
        else if (a == "--after" && i + 1 < argc) after = std::atoi(argv[++i]);
        else if (a == "--routes") routes = true;
        else if (a == "--fleets" && i + 1 < argc) fleets = argv[++i];
        else if (a == "--squadron" && i + 1 < argc) watch = argv[++i];
        else return fprintf(stderr, "navy [--alone] [--days N] [--seed N] [--runs N] [--threads N] [--start ID] [--log] [--squadron NAME] [--routes]\n"), 2;
    }
    if (!fleets.empty()) {                                      // --fleets all, or a country: what each navy has at the start, and where
        map::World world;
        std::string error_;
        if (!world.open(data + "/europe.map", data + "/europe.vec", error_)) return fprintf(stderr, "%s\n", error_.c_str()), 1;
        auto ground = campaign::readGround(world, error_);
        campaign::Campaign c;
        std::vector<std::string> notes;
        if (!ground || !campaign::readStart(campaign::findFiles("."), world, ground, c, error_, notes, which)) return fprintf(stderr, "%s\n", error_.c_str()), 1;
        for (auto& n : notes) if (n.find("no class") == 0 || n.find("no port") == 0 || n.find("ship") != std::string::npos) printf("note: %s\n", n.c_str());
        for (int n = 1; n < kNations; ++n) {
            const std::string& name = c.nations[size_t(n)].name;
            std::map<Kind, std::array<int, 3>> count;
            for (auto& s : c.sea.ships) if (s.nation == n) ++count[s.kind][s.state == State::Ready ? 0 : s.state == State::Building ? 2 : 1];
            if (count.empty() || (fleets != "all" && fleets != name)) continue;
            printf("%s:", name.c_str());
            for (auto& [k, v] : count) printf(" %s %d (+%d in hand, +%d building),", words(k), v[0], v[1], v[2]);
            printf("\n");
            if (fleets == name) for (auto& q : c.sea.squadrons) if (q.nation == n && !q.ships.empty()) { printf("  %-34s %-20s %s:", q.name.c_str(), words(q.kind), q.port >= 0 ? c.sea.book->ports[size_t(q.port)].name.c_str() : q.station >= 0 ? c.sea.book->ports[size_t(q.station)].name.c_str() : "at sea"); for (int i : q.ships) printf(" %s;", c.sea.ships[size_t(i)].name.c_str()); printf("\n"); }
        }
        return 0;
    }
    if (!voyage.empty()) {                                      // --voyage UNIT LON:LAT: can that division of data/oob/units.tsv go there by sea, and what becomes of it
        map::World world;
        std::string error_;
        if (!world.open(data + "/europe.map", data + "/europe.vec", error_)) return fprintf(stderr, "%s\n", error_.c_str()), 1;
        auto ground = campaign::readGround(world, error_);
        campaign::Campaign c;
        std::vector<std::string> notes;
        if (!ground || !campaign::readStart(campaign::findFiles("."), world, ground, c, error_, notes, which)) return fprintf(stderr, "%s\n", error_.c_str()), 1;
        c.seed = seed;
        double lon = 0, lat = 0, x = 0, y = 0;
        std::sscanf(there.c_str(), "%lf:%lf", &lon, &lat), map::project(lon, lat, x, y);
        for (int d = 0; d < after; ++d) for (int h = 0; h < 24; ++h) c.step();
        for (int i = 0; i < int(c.units.size()); ++i) if (c.units[size_t(i)].id == voyage) {
            const auto r = c.orderVoyage(i, ground->cellAt(x, y));
            printf("%s: %s", c.units[size_t(i)].name.c_str(), r.ok ? "yes" : r.no.c_str());
            if (!r.ok) return printf("\n"), 1;
            printf(", %d ships, %s to %s, sails in %d hours, ashore in %d, %d such at one time, %d of 1000 ships and %d of 1000 men may be lost\n", r.ships, c.sea.book->ports[size_t(r.from)].name.c_str(), r.to < 0 ? "the shore" : c.sea.book->ports[size_t(r.to)].name.c_str(), r.sails, r.lands, r.most, r.risk, r.men);
            const int men = c.units[size_t(i)].men, from = c.hour;
            size_t told = c.events.size();
            Voyage::Leg leg = Voyage::Gathering;
            for (int h = 0; h < 24 * 40; ++h) {
                c.step();
                const Voyage* v = c.sea.voyage(i);
                for (; told < c.events.size(); ++told) if (const auto& e = c.events[told]; e.what == campaign::Event::Sea && e.text.find(c.units[size_t(i)].name) != std::string::npos) printf("  hour %3d: %s\n", c.hour - from, e.text.c_str());
                if (v && v->leg != leg) leg = v->leg, printf("  hour %3d: %s\n", c.hour - from, leg == Voyage::Loading ? "loading" : leg == Voyage::Sailing ? "sails" : "lands");
                if (log && v && v->open() && (c.hour - from) % 8 == 0) {       // who could come at it
                    const Merchant at = c.sea.steamer(*v, std::countr_one(v->sunk), c.hour);
                    printf("  hour %3d: seen %llx, %d h ago, held by %d\n", c.hour - from, (unsigned long long)v->seen, c.hour - v->seenHour, c.owner[size_t(c.units[size_t(i)].cell)]);
                    for (auto& q : c.sea.squadrons) if (!q.ships.empty() && c.enemies(q.nation, v->what.nation) && (q.kind <= Kind::Destroyer || q.kind == Kind::Submarine)) if (const double d = std::hypot(c.sea.lead(int(&q - c.sea.squadrons.data()), 0).x - at.x, c.sea.lead(int(&q - c.sea.squadrons.data()), 0).y - at.y) / 1852; d < 400)
                        printf("      %4.0f miles %-34s %-12s fit %d, %s, %s (%s), rest %d\n", d, q.name.c_str(), words(q.kind), c.sea.fit(q), q.port >= 0 ? c.sea.book->ports[size_t(q.port)].name.c_str() : "at sea", words(q.task.order), words(Why(q.why)), std::max(0, q.rest - c.hour));
                }
                if (v || (c.units[size_t(i)].state >= campaign::State::OnTrain && c.units[size_t(i)].state < campaign::State::Destroyed)) continue;
                double a, b;
                const auto& u = c.units[size_t(i)];
                map::unproject(ground->mapX(u.cell), ground->mapY(u.cell), a, b);
                printf("  hour %3d: %s at %.2f %.2f with %d of %d men, the square is %s\n", c.hour - from, u.gone_() ? "lost" : "ready", a, b, u.men, men, c.nations[c.owner[size_t(u.cell)]].name.c_str());
                return 0;
            }
        }
        return printf("no such unit\n"), 1;
    }
    if (!alone && !routes) return wars(data, which, days, runs, threads, seed, log, watch, country);
    map::World world;
    if (!world.open(data + "/europe.map", data + "/europe.vec", error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    using Clock = std::chrono::steady_clock;
    auto t = Clock::now();
    auto since = [&] { const double ms = std::chrono::duration<double, std::milli>(Clock::now() - t).count(); t = Clock::now(); return ms; };
    Navy start;
    std::vector<std::string> notes;
    Files files = findFiles();
    if (const char* oob = std::getenv("WW2_OOB")) files.oob = oob;
    if (!read(files, world, calendar::dayOf(1939, 9, 1), start, error, notes)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    printf("read in %.0f ms: %zu ships in %zu squadrons, %zu ports, %zu batteries\n", since(), start.ships.size(), start.squadrons.size(), start.book->ports.size(), start.batteries.size());
    for (auto& n : notes) printf("  %s\n", n.c_str());
    auto at = [](double lon, double lat) { double x, y; map::project(lon, lat, x, y); return Point{int32_t(x), int32_t(y)}; };
    if (routes) {
        struct { const char *a, *b; int draught, length; } all[] = {{"Gdynia", "Leith", 35, 110}, {"Kiel", "Wilhelmshaven", 45, 120}, {"Kiel", "Wilhelmshaven", 99, 251}, {"Pillau", "Brest", 95, 200}, {"Sevastopol", "Taranto", 60, 150}, {"Leningrad", "Murmansk", 60, 150}, {"Peiraiás", "Brindisi", 40, 100}, {"Narvik", "Emden", 80, 150}, {"Luleå", "Stettin", 70, 150}, {"Hel", "Kronstadt", 30, 80}, {"Genova", "Alexandria", 90, 190}, {"Archangel", "Liverpool", 90, 190}, {"Danzig", "Hel", 82, 128}, {"Gdynia", "Kiel", 50, 100}};
        for (auto& r : all) {
            Water::Ship s; s.draught = r.draught, s.length = r.length;
            std::vector<int> used;
            since();
            const auto w = start.book->water.way(at(0, 0), at(0, 0), s);
            const Port &a = start.book->ports[size_t(start.book->port(r.a))], &b = start.book->ports[size_t(start.book->port(r.b))];
            const auto way = start.book->water.way(a.lane.front(), b.lane.front(), s, &used);
            double l = 0;
            for (size_t i = 0; i + 1 < way.size(); ++i) l += apart(way[i], way[i + 1]);
            printf("%s to %s: %.0f sea miles, %zu points, %.0f ms", r.a, r.b, l / 1852, way.size(), since());
            for (int u : used) printf(", %s", start.book->water.passages[size_t(u)].name.c_str());
            printf("\n");
        }
        return 0;
    }
    Land land(world);
    land.names = start.book->nations;
    auto id = [&](const char* n) { for (int i = 1; i < kNations; ++i) if (land.names[size_t(i)] == n) return uint8_t(i); return uint8_t(0); };
    land.germany = id("Germany"), land.poland = id("Poland"), land.gdynia = at(18.54, 54.53), land.hel = at(18.79, 54.62), land.start = kHour * 60 + 285, land.player = land.germany;
    const uint8_t uk = id("United Kingdom"), fr = id("France");
    std::map<std::string, int> fates;
    std::map<std::string, std::map<std::string, int>> of;
    double total = 0;
    for (int run = 0; run < runs; ++run) {
        Navy n = start;
        land.seed = seed + uint64_t(run), land.foes = {}, land.friends = {}, land.fallen = {}, land.hour = kHour + 4;
        auto war = [&](uint8_t a, uint8_t b) { land.foes[a] |= 1ull << b, land.foes[b] |= 1ull << a; };
        auto pact = [&](uint8_t a, uint8_t b) { land.friends[a] |= 1ull << b, land.friends[b] |= 1ull << a; };
        war(land.germany, land.poland), pact(uk, fr);
        land.pledged[uk] = land.pledged[fr] = 1ull << land.poland;
        // The dive bombers of the first days, near the coast: some thirty from Pomerania [air_units.tsv has them; here by hand].
        land.planes = {{1, land.germany, at(16.0, 54.2), 250, 33, 75, true, false}, {2, land.germany, at(18.9, 54.3), 150, 12, 85, true, false}, {3, land.germany, at(19.9, 54.6), 300, 12, 60, false, true}};
        n.begin(land);
        since();
        size_t heard = 0;
        uint64_t h = 0;
        for (land.hour = kHour + 4; land.hour < kHour + days * 24; ++land.hour) {
            if (land.hour == kHour + 59) war(uk, land.germany), pact(uk, land.poland), pact(fr, land.poland);
            if (land.hour == kHour + 65) war(fr, land.germany);
            land.fallen[land.poland] = land.hour > kHour + 36 * 24;
            land.needs.clear();
            if (land.hour < land.fallsHel) { if (land.hour < kHour + 6 * 24 + 6) land.needs.push_back({land.germany, at(18.670, 54.408), 400}); else if (land.hour < land.fallsGdynia) land.needs.push_back({land.germany, at(18.52, 54.55), 800}); land.needs.push_back({land.germany, at(18.72, 54.66), 200}); }
            n.plan(land);
            if (log) for (auto& c : n.clashes) printf("%2d Sep %02d:%02d  %s\n", land.hour / 24 - kFirst + 1, land.hour % 24, c.from / 60, c.name.c_str());
            if (!watch.empty()) for (size_t k = 0; k < n.squadrons.size(); ++k) if (n.squadrons[k].name.rfind(watch, 0) == 0 && !n.squadrons[k].ships.empty()) { const Pose p = n.lead(int(k), 0); double lon, lat; map::unproject(p.x, p.y, lon, lat); const Ship& s = n.ships[size_t(n.squadrons[k].ships[0])]; printf("  %d/%02d %s: %.3f %.3f, %s%s, %d knots, port %d, path %zu, hull %d, fuel %d, %s\n", land.hour / 24 - kFirst + 1, land.hour % 24, n.squadrons[k].name.c_str(), lon, lat, words(n.squadrons[k].task.order), p.moored ? " moored" : "", n.squadrons[k].knots, n.squadrons[k].port, n.squadrons[k].path.size(), s.hull, s.miles, words(Why(n.squadrons[k].why))); }
            n.settle(land);
            for (; heard < n.news.size(); ++heard) if (const News& e = n.news[heard]; log) printf("%2d Sep %02d:%02d  %s[%s] %s\n", e.hour / 24 - kFirst + 1, e.hour % 24, e.second / 60, e.weight > 1 ? "** " : "", land.names[e.nation].c_str(), e.text.c_str());
        }
        total += since(), h = n.hash();
        Navy again = start;
        if (!again.load(n.save()) || again.hash() != h) printf("A SAVE THAT DOES NOT COME BACK\n");
        if (runs == 1) printf("%d days in %.0f ms, state %zu bytes, hash %016llx\n", days, total, n.save().size(), static_cast<unsigned long long>(h));
        std::map<std::string, int> sunk;
        for (auto& s : n.ships) if (s.nation == land.poland || (s.gone() && runs == 1)) {
            std::string f = s.gone() ? s.fate : s.squadron >= 0 && n.squadrons[size_t(s.squadron)].port >= 0 ? "at " + n.book->ports[size_t(n.squadrons[size_t(s.squadron)].port)].name : "at sea";
            const std::string when = s.gone() ? " on day " + std::to_string(s.endHour / 24 - kFirst + 1) : "";
            if (runs == 1) printf("  %-28s %s%s\n", s.name.c_str(), f.c_str(), when.c_str());
            if (s.nation == land.poland) ++of[s.name][s.gone() ? (s.state == State::Sunk ? f.substr(0, f.find(',')) : f) : f];
        }
        for (auto& l : n.losses) if (l.nation == land.germany) ++fates[n.ships[size_t(l.ship)].name + " " + words(Cause(l.cause))];
    }
    if (runs > 1) {
        printf("%d runs of %d days, %.0f ms each\n", runs, days, total / runs);
        for (auto& [name, f] : of) { printf("  %-20s", name.c_str()); for (auto& [w, k] : f) printf("  %s %d", w.c_str(), k); printf("\n"); }
        for (auto& [w, k] : fates) printf("  lost by Germany: %s %d\n", w.c_str(), k);
    }
    return 0;
}
