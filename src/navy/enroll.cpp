// The navies of the powers beyond Europe, by name and harbour, out of data/world: Japan's, America's, and the few great ships of the others. Called when the countries beyond the chart have their numbers. They are ships and squadrons
// like any others and lie on stations; what they do there is the affair of ocean.cpp and admirals.cpp.
#include "calendar.hpp"
#include "kinds.hpp"
#include "map/world.hpp"
#include "table.hpp"
#include <cmath>
#include <set>

namespace navy {

void enroll(const Files& f, int day, const std::function<uint8_t(const std::string&)>& nation, Navy& out, std::vector<std::string>& notes) {
    if (!out.book || !out.book->net) return;
    auto book = std::make_shared<Book>(*out.book);
    const std::string world = f.navy + "/../world";
    const bool late = day >= calendar::dayOf(1939, 6, 24);
    const std::string date = late ? "1939-09-01" : "1936-01-01";
    // Harbours whose power had no number yet.
    for (auto& p : book->ports) if (p.station && !p.power) p.power = nation(p.nation);
    // Classes stand behind all others; how many aircraft a carrier of each has.
    Table classes, carriers, ships, boats;
    if (classes.read(world + "/ship_classes.tsv")) for (auto& r : classes.rows) {
        Class c;
        auto n = [&](const char* k) { return int(classes.number(r, k)); };
        c.nation = classes.text(r, "nation"), c.name = classes.text(r, "class"), c.length = n("length"), c.beam = n("beam"), c.draught = int(std::lround(classes.number(r, "draught") * 10)), c.knots = n("knots"), c.cruise = std::max(1, n("cruise")), c.range = n("range"), c.belt = n("belt"), c.deck = n("deck"), c.flak = n("flak"), c.mines = n("mines"), c.asw = n("asw"), c.men = n("men");
        c.guns = guns(classes.text(r, "main")), c.second = guns(classes.text(r, "second"));
        const std::string t = classes.text(r, "tubes");
        c.boat = t.find('/') != std::string::npos, c.tubes = std::atoi(t.c_str()), c.torpedoes = c.boat ? std::atoi(t.c_str() + t.find('/') + 1) : c.tubes;
        book->classes.push_back(std::move(c));
    }
    if (carriers.read(f.navy + "/carriers.tsv")) for (auto& r : carriers.rows) for (auto& c : book->classes) if (c.nation == carriers.text(r, "nation") && c.name == carriers.text(r, "class")) c.planes = int(carriers.number(r, "planes")), c.fighters = int(carriers.number(r, "fighters"));
    auto classOf = [&](const std::string& who, const std::string& cls, const std::string& kind) {
        for (size_t i = 0; i < book->classes.size(); ++i) if (book->classes[i].nation == who && book->classes[i].name == cls) return int(i);
        for (const std::string& k : {kind, std::string(usual(kindOf(kind)))}) for (size_t i = 0; i < book->classes.size(); ++i) if (book->classes[i].nation == "*" && book->classes[i].name == k) return int(i);
        return -1;
    };
    // What stands for a ship on a picture: that of the ship of its kind whose length is nearest.
    auto look = [&](Kind k, int length) {
        int best = -1, off = 1 << 30;
        for (auto& s : out.ships) if (s.kind == k && s.look >= 0) if (const int d = std::abs(book->classes[size_t(s.type)].length - length); d < off) off = d, best = s.look;
        return best;
    };
    auto harbour = [&](const Table& t, const std::vector<std::string>& r, uint8_t who) {
        int p = book->port(t.text(r, "base"));
        if (p >= 0 && book->ports[size_t(p)].station) return p;
        if (!t.text(r, "lat").empty()) {
            const auto at = map::ball::at(t.number(r, "lon"), t.number(r, "lat"));
            double far = 200;                                   // the sources' name for a place we know under another
            for (size_t i = 0; i < book->ports.size(); ++i) if (book->ports[i].station && book->ports[i].point >= 0) if (const double d = seaMiles(book->net.points[size_t(book->ports[i].point)].at, at); d < far) far = d, p = int(i);
            if (p >= 0 && book->ports[size_t(p)].station) return p;
        }
        p = -1;
        for (size_t i = 0; i < book->ports.size(); ++i) if (book->ports[i].station && book->ports[i].power == who && (p < 0 || book->ports[i].size > book->ports[size_t(p)].size)) p = int(i);
        return p;
    };
    auto hourOf = [](const std::string& s, int otherwise) { int y = 0, m = 0, d = 0; const int n = std::sscanf(s.c_str(), "%d-%d-%d", &y, &m, &d); return n < 1 || y < 1000 ? otherwise : calendar::dayOf(y, n > 1 ? m : 7, n > 2 ? d : 1) * 24; };
    const int now = day * 24;
    auto& roll = book->afar;
    std::map<std::string, std::vector<int>> groups;             // by nation, harbour, kind and class
    auto keep = [&](Ship s, const std::string& group) {
        const Class& c = book->classes[size_t(s.type)];
        s.miles = c.range, s.torpedoes = int16_t(c.torpedoes), s.look = int16_t(look(s.kind, c.length));
        roll.ships.push_back(s);
        if (s.state == State::Ready) groups[group].push_back(int(roll.ships.size()) - 1);
    };
    if (!ships.read(world + "/ships_" + date + ".tsv")) notes.push_back("no navies beyond Europe: data/world/ships_" + date + ".tsv is not there");
    for (auto& r : ships.rows) {
        Ship s;
        const std::string who = ships.text(r, "nation"), kind = ships.text(r, "kind"), cls = ships.text(r, "class"), state = ships.text(r, "state");
        s.id = ships.text(r, "id"), s.name = ships.text(r, "name"), s.nation = nation(who), s.kind = kindOf(kind), s.tons = std::max(20, int(ships.number(r, "tons", 1000)));
        const int type = classOf(who, cls, kind), port = s.nation >= kFar ? harbour(ships, r, s.nation) : -1;
        if (type < 0 || port < 0) continue;
        s.type = int16_t(type), s.home = int16_t(port);
        const int joined = hourOf(ships.text(r, "commissioned"), -1000000);
        // Whoever joins trains for two months before she counts; a dockyard keeps a ship from one to four months: as at home, ours.
        if (joined > now) s.state = State::Building, s.due = joined + 60 * 24;
        else if (state == "building") continue;
        else if (state == "refit") s.state = State::Refit, s.due = now + (30 + int(mix(s.id) % 90)) * 24;
        else if (state == "reserve") s.state = State::Reserve;
        else if (state == "school") s.state = State::School;
        const int years = joined > -900000 ? std::clamp((now - joined) / 8766, 0, 3) : 3;
        s.skill = int16_t(420 + 70 * years);
        keep(std::move(s), who + "\t" + std::to_string(port) + "\t" + (kindOf(kind) <= Kind::Carrier ? ships.text(r, "name") : cls) + "\t" + kind);
    }
    // Submarines are known by flotilla alone: their boats have numbers, and no names.
    if (boats.read(world + "/submarine_flotillas_1939-09-01.tsv")) for (auto& r : boats.rows) {
        const std::string who = boats.text(r, "nation"), name = boats.text(r, "name"), what = boats.text(r, "classes");
        const uint8_t n = nation(who);
        const int port = n >= kFar ? harbour(boats, r, n) : -1;
        const std::string cls = who == "Japan" ? what.find("Ro-") != std::string::npos ? "Ro boats" : what.find("Junsen") != std::string::npos ? "Junsen" : "Kaidai" : who == "United States" ? what.find("Porpoise") != std::string::npos ? "Fleet submarines" : "S class" : "submarine";
        const int type = classOf(who, cls, "submarine");
        if (port < 0 || type < 0) continue;
        for (int k = 0, all = int(boats.number(r, "boats")); k < all; ++k) {
            Ship s;
            s.id = boats.text(r, "id") + "_" + std::to_string(k + 1), s.name = "boat " + std::to_string(k + 1) + " of the " + name, s.nation = n, s.kind = Kind::Submarine, s.type = int16_t(type), s.home = int16_t(port), s.skill = 600;
            s.tons = cls == "Junsen" ? 2100 : cls == "Kaidai" ? 1600 : cls == "Fleet submarines" ? 1400 : 850;
            keep(std::move(s), who + "\t" + std::to_string(port) + "\t" + name + " " + std::to_string(k / 4 + 1) + "\tsubmarine");
        }
    }
    std::map<std::string, int> count;
    for (auto& [key, list] : groups) for (size_t first = 0; first < list.size(); first += 4) {        // four to a division
        const auto k = split(key, '\t');
        Squadron q;
        const Ship& lead = roll.ships[size_t(list[first])];
        q.nation = lead.nation, q.kind = lead.kind, q.home = q.station = lead.home;
        for (size_t i = first; i < std::min(list.size(), first + 4); ++i) q.ships.push_back(list[i]), roll.ships[size_t(list[i])].squadron = int(roll.squadrons.size());
        static const std::map<Kind, const char*> many = {{Kind::Cruiser, "Cruisers"}, {Kind::Destroyer, "Destroyers"}, {Kind::TorpedoBoat, "Torpedo boats"}, {Kind::Auxiliary, "Seaplane carriers"}, {Kind::CoastShip, "Coastal ships"}};
        const auto m = many.find(lead.kind);
        q.name = q.ships.size() == 1 ? lead.name : lead.kind == Kind::Submarine ? k[2] : m == many.end() ? k[2] : std::string(m->second) + ", " + k[2] + " class";
        if (const int n = count[k[0] + q.name]++; n) q.name += ", group " + std::to_string(n + 1);
        roll.squadrons.push_back(std::move(q));
    }
    // Aircraft on the shore out there: how many each has, by the lists of the air forces, and where they were.
    if (Table a; a.read(world + "/air_units_" + date + ".tsv")) for (auto& r : a.rows) {
        const uint8_t n = nation(a.text(r, "nation"));
        const double lon = a.number(r, "lon"), lat = a.number(r, "lat");
        if (!n || a.text(r, "base") == "at sea" || map::ball::charted(lon, lat) || (n < kFar && lon < 60)) continue;
        book->shoreAir[n] += int32_t(a.number(r, "strength"));
    }
    // How each fights at sea.
    if (Table a; a.read(f.navy + "/admirals.tsv")) for (auto& r : a.rows) if (const bool any = a.text(r, "nation") == "*"; any || nation(a.text(r, "nation"))) {
        Book::Admiralty m{any ? uint8_t(0) : nation(a.text(r, "nation")), 0, int16_t(a.number(r, "daring", 100)), int16_t(a.number(r, "oilers", 100)), int16_t(a.number(r, "airmen", 100)), int16_t(a.number(r, "night", 100)), int16_t(a.number(r, "boats", 100)), int16_t(a.number(r, "guards", 100))};
        if (calendar::read(a.text(r, "from").c_str(), m.from)) book->admiralties.push_back(m);
    }
    // Ways of trade out there.
    if (Table t; t.read(f.navy + "/ocean_trade.tsv")) for (auto& r : t.rows) {
        Book::Lane l;
        l.id = t.text(r, "id"), l.name = t.text(r, "name"), l.cargo = t.text(r, "cargo"), l.ships = int(t.number(r, "ships_month")), l.nation = nation(t.text(r, "for"));
        const int a = book->net.find(t.text(r, "from")), b = book->net.find(t.text(r, "to"));
        l.way = book->net.way(a, b);
        for (auto& w : split(t.text(r, "flags"), '|')) if (const uint8_t n = nation(w)) l.flags.push_back(n);
        if (!l.way || !l.nation || l.flags.empty()) notes.push_back("ocean_trade.tsv: " + l.id); else book->sealanes.push_back(std::move(l));
    }
    // And who commands them.
    if (Table t; t.read(f.navy + "/fleets.tsv")) for (auto& r : t.rows) if (const uint8_t who = nation(t.text(r, "nation")); who >= kFar) {
        int from = -(1 << 20), until = 1 << 20;
        const auto month = [](const std::string& s, int& v) { if (int y = 0, m = 0; std::sscanf(s.c_str(), "%d-%d", &y, &m) == 2) v = calendar::dayOf(y, m, 1); };
        month(t.text(r, "from"), from), month(t.text(r, "until"), until);
        if (day < from || day >= until || std::any_of(book->musters.begin(), book->musters.end(), [&](auto& m) { return m.nation == who && m.name == t.text(r, "name"); })) continue;
        Book::Muster m;
        m.nation = who, m.name = t.text(r, "name"), m.admiral = t.text(r, "admiral"), m.base = book->port(t.text(r, "base"));
        for (auto& w : split(t.text(r, "takes"), '|')) if (const size_t colon = w.find(':'); colon != std::string::npos) m.takes.push_back({w.substr(0, colon), w.substr(colon + 1)});
        book->musters.push_back(std::move(m));
    }
    out.book = std::move(book);
    out.enlist();
}

// They join the others behind all that is there: when a war begins, and in one that was saved before they were counted.
void Navy::enlist() {
    if (!book || book->afar.ships.empty() || std::any_of(ships.begin(), ships.end(), [&](const Ship& s) { return s.id == book->afar.ships[0].id; })) return;
    const int first = int(ships.size()), group = int(squadrons.size());
    for (Ship s : book->afar.ships) { if (s.squadron >= 0) s.squadron += group; ships.push_back(std::move(s)); }
    for (Squadron q : book->afar.squadrons) { for (int32_t& i : q.ships) i += first; squadrons.push_back(std::move(q)); }
}
}  // namespace navy
