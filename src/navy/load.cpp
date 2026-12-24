// A start at sea out of the text files: what each of them holds stands at its head.
#include "calendar.hpp"
#include "kin.hpp"
#include "map/weather.hpp"
#include "map/world.hpp"
#include "navy.hpp"
#include "table.hpp"
#include <cmath>
#include <filesystem>
#include <map>
#include <set>

namespace navy {
namespace {
using Row = std::vector<std::string>;
Point at(double lon, double lat) { double x, y; map::project(0, lon, lat, x, y); return {int32_t(std::lround(x)), int32_t(std::lround(y))}; }
std::vector<Point> all(const std::string& s) { std::vector<Point> out; for (auto [x, y] : places(s)) out.push_back(at(x, y)); return out; }
Guns guns(const std::string& s) {                               // "9x283/40900"
    int n = 0, mm = 0, range = 0;
    std::sscanf(s.c_str(), "%dx%d/%d", &n, &mm, &range);
    // The usual reach of a calibre, for those that do not say: a fit through the guns that do.
    if (!range) range = mm >= 280 ? 24000 : mm >= 200 ? 28000 : mm >= 145 ? 21500 : mm >= 119 ? 16500 : mm >= 99 ? 15000 : mm >= 70 ? 12000 : 7000;
    return {int16_t(n), int16_t(mm), range};
}
Kind kindOf(const std::string& k) {
    static const std::map<std::string, Kind> names = {{"battleship", Kind::Battleship}, {"battlecruiser", Kind::Battleship}, {"aircraft carrier", Kind::Carrier}, {"escort carrier", Kind::Carrier}, {"seaplane carrier", Kind::Auxiliary},
        {"heavy cruiser", Kind::Cruiser}, {"light cruiser", Kind::Cruiser}, {"cruiser", Kind::Cruiser}, {"armoured cruiser", Kind::Cruiser}, {"minelaying cruiser", Kind::Minelayer}, {"coastal defence ship", Kind::CoastShip},
        {"destroyer", Kind::Destroyer}, {"escort destroyer", Kind::Destroyer}, {"torpedo boat", Kind::TorpedoBoat}, {"submarine", Kind::Submarine}, {"motor torpedo boat", Kind::FastBoat}, {"motor gunboat", Kind::FastBoat},
        {"escort", Kind::Escort}, {"sloop", Kind::Escort}, {"corvette", Kind::Escort}, {"patrol vessel", Kind::Escort}, {"minesweeper", Kind::Minesweeper}, {"motor minesweeper", Kind::Minesweeper}, {"minesweeping trawler", Kind::Minesweeper}, {"minelayer", Kind::Minelayer},
        {"escort ship", Kind::Escort}, {"submarine chaser", Kind::Escort}, {"anti-submarine trawler", Kind::Escort},
        {"gunboat", Kind::Gunboat}, {"river monitor", Kind::Gunboat}, {"river gunboat", Kind::Gunboat}, {"monitor", Kind::Gunboat}, {"merchant", Kind::Merchant}};
    auto it = names.find(k);
    return it == names.end() ? Kind::Auxiliary : it->second;
}
const char* usual(Kind k) {                                     // the row of classes.tsv for a kind
    static const char* w[] = {"battleship", "aircraft carrier", "light cruiser", "destroyer", "torpedo boat", "submarine", "motor torpedo boat", "escort", "minesweeper", "minelayer", "gunboat", "coastal defence ship", "auxiliary", "merchant"};
    return w[std::min(int(k), 13)];
}
uint32_t mix(const std::string& s) { uint32_t h = 2166136261u; for (unsigned char c : s) h = (h ^ c) * 16777619u; return h; }
}  // namespace

int Book::basin(Point p) const {
    for (size_t k = 0; k < basins.size(); ++k) {
        const auto& o = basins[k].outline;
        bool in = false;
        for (size_t i = 0, j = o.size() - 1; i < o.size(); j = i++) if ((o[i].y > p.y) != (o[j].y > p.y) && p.x < o[i].x + (double(o[j].x) - o[i].x) * (double(p.y) - o[i].y) / (double(o[j].y) - o[i].y)) in = !in;
        if (in) return int(k);
    }
    return -1;
}
int Book::port(const std::string& name) const { for (size_t i = 0; i < ports.size(); ++i) if (ports[i].name == name) return int(i); return -1; }

Files findFiles() {
    for (std::string up = ""; up.size() < 16; up += "../") if (std::filesystem::exists(up + "data/navy/classes.tsv")) return {up + "data/navy", up + "data/oob", up + "data/units"};
    return {};
}

bool read(const Files& f, map::World& world, int day, Navy& out, std::string& error, std::vector<std::string>& notes) {
    auto open = [&](Table& t, const std::string& path) { if (t.read(path)) return true; error = "no " + path; return false; };
    auto book = std::make_shared<Book>();
    std::map<std::string, uint8_t> byName;
    book->nations.assign(kNations, "");
    for (auto& c : world.countries) if (c.id < kNations && !kin::find(c.name)) byName[c.name] = c.id, book->nations[c.id] = c.name;
    auto nation = [&](const std::string& n) { auto it = byName.find(n); return it == byName.end() ? uint8_t(0) : it->second; };

    // The grid of the sea belongs to the map and lies beside it (out/squares); one in data/navy is of the map it was made with.
    if (!book->water.read(world, {world.folder + "europe.sea", f.navy + "/europe.sea"})) { error = "no sea on the map"; return false; }
    Table lanes, passages, bases, ports, berths;
    if (!open(lanes, f.navy + "/lanes.tsv") || !open(passages, f.navy + "/passages.tsv") || !open(bases, f.navy + "/../map/bases.tsv") || !open(ports, f.navy + "/ports.tsv") || !open(berths, f.navy + "/berths.tsv")) return false;
    std::map<std::string, const Row*> lane;
    for (auto& r : lanes.rows) lane[lanes.text(r, "kind") + ":" + lanes.text(r, "name")] = &r;
    std::vector<Passage> ways;
    for (auto& r : passages.rows) {
        Passage p;
        p.name = passages.text(r, "name"), p.owners = split(passages.text(r, "owners"), ','), p.draught = int(std::lround(passages.number(r, "draught", 99) * 10)), p.length = int(passages.number(r, "length", 999)), p.knots = int(passages.number(r, "knots")), p.hours = int(passages.number(r, "hours"));
        if (passages.text(r, "kind") == "shoal") { for (Point q : all(passages.text(r, "points"))) book->water.shoals.push_back({q, int(passages.number(r, "radius", 5) * 1000), p.draught}); continue; }
        if (passages.text(r, "kind") == "watched") {
            for (Point q : all(passages.text(r, "points"))) {
                Book::Narrow w{q, int(passages.number(r, "radius", 20) * 1000), {}};
                for (auto& o : p.owners) if (const uint8_t n = nation(o)) w.owners.push_back(n);
                book->narrows.push_back(std::move(w));
            }
            continue;
        }
        if (auto it = lane.find("passage:" + p.name); it != lane.end()) p.way = all(lanes.text(*it->second, "lane"));
        else { notes.push_back("lanes.tsv has no way through " + p.name); continue; }
        ways.push_back(std::move(p));
    }
    book->water.join(std::move(ways));
    Table basins;
    if (!open(basins, f.navy + "/basins.tsv")) return false;
    for (auto& r : basins.rows) book->basins.push_back({basins.text(r, "name"), int(basins.number(r, "closed")), all(basins.text(r, "outline"))});
    if (Table t; t.read(f.navy + "/areas.tsv")) for (auto& r : t.rows) {      // of the seas of this map
        Waters w;
        w.name = t.text(r, "name"), w.line = {at(t.number(r, "lon"), t.number(r, "lat"))}, w.reach = int(t.number(r, "km", 150)) * 1000;
        if (const int near = book->water.nearest(w.line[0], 30); near >= 0) book->seas.push_back(std::move(w));
    }
    if (Table t; t.read(f.navy + "/tides.tsv")) for (auto& r : t.rows) book->tides.push_back({at(t.number(r, "lon"), t.number(r, "lat")), t.number(r, "range"), t.number(r, "high")});
    if (Table t; t.read(f.navy + "/craft.tsv")) for (auto& r : t.rows) if (const std::string who = t.text(r, "country"); who == "*" || nation(who)) if (int then = 0; calendar::read(t.text(r, "date").c_str(), then)) book->craft.push_back({who == "*" ? uint8_t(0) : nation(who), then, int(t.number(r, "men")), t.number(r, "calm") > 0, int(t.number(r, "towed", 9999))});
    for (auto* t : {&bases, &ports}) for (auto& r : t->rows) {
        const std::string kind = t->text(r, "kind");
        if (kind != "port" && kind != "station") continue;
        Port p;
        p.name = t->text(r, "name"), p.nation = t->text(r, "nation"), p.at = at(t->number(r, "lon"), t->number(r, "lat")), p.size = int(t->number(r, "size", 1)), p.station = kind == "station", p.miles = int(t->number(r, "miles"));
        if (book->port(p.name) >= 0) continue;
        if (auto it = lane.find("port:" + p.name); it != lane.end()) {
            p.lane = all(lanes.text(*it->second, "lane"));
            for (auto& b : berths.rows) if (berths.text(b, "port") == p.name) {
                Berth q;
                q.at = at(berths.number(b, "lon"), berths.number(b, "lat")), q.heading = float(berths.number(b, "heading") * 0.017453293), q.length = int(berths.number(b, "length"));
                const std::string side = berths.text(b, "side");
                q.side = side == "left" ? 1 : side == "right" ? -1 : 0, q.keeps = berths.text(b, "ship"), p.berths.push_back(q);
            }
            // Ships at anchor point into the wind; without one, along the lane.
            const Point a = p.lane.front(), b = p.lane.back();
            const float along = std::atan2(float(a.y - b.y), float(a.x - b.x));
            for (Point q : all(lanes.text(*it->second, "anchors"))) p.berths.push_back({q, along + float(mix(p.name + std::to_string(q.x)) % 100) * 0.004f - 0.2f, 260, 0, {}});
        } else if (!p.station) { notes.push_back("no way into " + p.name); continue; }
        book->ports.push_back(std::move(p));
    }
    if (Table t; open(t, f.navy + "/powers.tsv")) { for (auto& r : t.rows) if (const uint8_t c = nation(t.text(r, "country")), p = nation(t.text(r, "power")); c && p) book->power[c] = p; for (auto& p : book->ports) { std::string who = p.nation; for (auto& r : t.rows) if (t.text(r, "country") == who) { who = t.text(r, "power"); break; } p.power = nation(who); } } else return false;
    auto portOf = [&](const std::string& base, const std::string& lat, const std::string& lon) {
        if (const int i = book->port(base); i >= 0) return i;
        if (lat.empty()) return -1;
        const Point p = at(std::atof(lon.c_str()), std::atof(lat.c_str()));
        int best = -1;
        double far = 40000;                                     // the sources' name for a place we know under another
        for (size_t i = 0; i < book->ports.size(); ++i) if (!book->ports[i].station) if (const double d = apart(book->ports[i].at, p); d < far) far = d, best = int(i);
        return best;
    };

    if (Table t; t.read(f.navy + "/building.tsv")) for (auto& r : t.rows) if (const uint8_t who = nation(t.text(r, "nation"))) book->yards.push_back({who, int(t.number(r, "year")), int(t.number(r, "thousand_tons") * 1000)});
    // Fleets, and who commands them on this day.
    if (Table t; t.read(f.navy + "/fleets.tsv")) for (auto& r : t.rows) {
        int from = -(1 << 20), until = 1 << 20;
        const uint8_t who = nation(t.text(r, "nation"));
        const auto month = [](const std::string& s, int& v) { if (int y = 0, m = 0; std::sscanf(s.c_str(), "%d-%d", &y, &m) == 2) v = calendar::dayOf(y, m, 1); };
        month(t.text(r, "from"), from), month(t.text(r, "until"), until);
        if (!who || day < from || day >= until || std::any_of(book->musters.begin(), book->musters.end(), [&](auto& m) { return m.nation == who && m.name == t.text(r, "name"); })) continue;
        Book::Muster m;
        m.nation = who, m.name = t.text(r, "name"), m.admiral = t.text(r, "admiral"), m.base = book->port(t.text(r, "base"));
        for (auto& w : split(t.text(r, "takes"), '|')) if (const size_t colon = w.find(':'); colon != std::string::npos) m.takes.push_back({w.substr(0, colon), w.substr(colon + 1)});
        book->musters.push_back(std::move(m));
    } else notes.push_back("no fleets.tsv: every country has one fleet");

    // Classes and what stands for them on the map.
    Table classes, looks, more;
    if (!open(classes, f.navy + "/classes.tsv") || !open(looks, f.units + "/ship_looks.tsv") || !open(more, f.navy + "/looks.tsv")) return false;
    for (auto& r : classes.rows) {
        Class c;
        auto n = [&](const char* k) { return int(classes.number(r, k)); };
        c.nation = classes.text(r, "nation"), c.name = classes.text(r, "class"), c.length = n("length"), c.beam = n("beam"), c.draught = int(std::lround(classes.number(r, "draught") * 10)), c.knots = n("knots"), c.cruise = std::max(1, n("cruise")), c.range = n("range"), c.belt = n("belt"), c.deck = n("deck"), c.flak = n("flak"), c.mines = n("mines"), c.asw = n("asw"), c.men = n("men");
        c.guns = guns(classes.text(r, "main")), c.second = guns(classes.text(r, "second"));
        const std::string t = classes.text(r, "tubes");
        c.boat = t.find('/') != std::string::npos, c.tubes = std::atoi(t.c_str()), c.torpedoes = t.find('/') == std::string::npos ? c.tubes : std::atoi(t.c_str() + t.find('/') + 1);
        book->classes.push_back(std::move(c));
    }
    // The small ones, as the orders of battle describe them; what is not said there is that of their kind.
    if (Table t; t.read(f.oob + "/small_craft_classes.tsv")) for (auto& r : t.rows) {
        const std::string who = t.text(r, "nation"), name = t.text(r, "class"), kind = t.text(r, "kind");
        if (std::any_of(book->classes.begin(), book->classes.end(), [&](const Class& c) { return c.nation == who && c.name == name; })) continue;
        const Class* like = nullptr;
        for (auto& c : book->classes) if (c.nation == "*" && (c.name == kind || (!like && c.name == usual(kindOf(kind))))) like = &c;
        if (!like) { notes.push_back("small_craft_classes.tsv: nothing is known of the kind " + kind); continue; }
        Class c = *like;
        const double tons = t.number(r, "tons", 300);
        c.nation = who, c.name = name, c.knots = int(t.number(r, "speed_kn", c.knots)), c.cruise = std::min(c.cruise, std::max(6, c.knots * 6 / 10)), c.men = int(t.number(r, "men", c.men)), c.mines = int(t.number(r, "mines")), c.asw = int(std::min(4.0, t.number(r, "depth_charge_throwers") * 1.5));
        // Length, beam and draught follow from the tons well enough for a place at a quay [ours]: 183 t are 45 m, 923 t 88 m.
        c.length = int(std::lround(7.6 * std::pow(tons, 0.345) * (c.knots > 30 && tons > 200 ? 1.1 : 1))), c.beam = std::max(3, c.length / 9), c.draught = std::max(6, int(std::lround(3.2 * std::pow(tons, 0.31))));
        int n = 0, mm = 0;
        c.guns = std::sscanf(t.text(r, "guns").c_str(), "%dx %d", &n, &mm) == 2 ? guns(std::to_string(n) + "x" + std::to_string(mm)) : Guns{};
        c.flak = mm > 0 ? 3 : 1;
        c.tubes = c.torpedoes = std::atoi(t.text(r, "torpedo_tubes").c_str());
        book->classes.push_back(std::move(c));
    }
    auto classOf = [&](const std::string& nation, const std::string& cls, const std::string& name, const std::string& kind) {
        const bool boat = kindOf(kind) == Kind::Submarine;     // two classes may have one name: the submarines and the destroyers of the letter H
        for (const bool strict : {true, false}) for (const std::string& n : {name, cls}) if (!n.empty()) for (size_t i = 0; i < book->classes.size(); ++i)
            if (const Class& c = book->classes[i]; c.nation == nation && c.name == n && (!strict || c.boat == boat)) return int(i);
        for (size_t i = 0; i < book->classes.size(); ++i) if (book->classes[i].nation == "*" && book->classes[i].name == kind) return int(i);
        for (size_t i = 0; i < book->classes.size(); ++i) if (book->classes[i].nation == "*" && book->classes[i].name == usual(kindOf(kind))) return int(i);
        return -1;
    };
    auto model = [&](const std::string& name, double length, double draught) {
        for (size_t i = 0; i < book->models.size(); ++i) if (book->models[i].name == name) return int(i);
        book->models.push_back({name, float(length), float(draught)});
        return int(book->models.size()) - 1;
    };
    auto lookOf = [&](const char* table, const std::string& nation, const std::string& cls, const std::string& name, const std::string& kind) {
        const Row* found = nullptr;
        for (auto& r : looks.rows) if (looks.text(r, "table") == table && looks.text(r, "nation") == nation) {
            if (!name.empty() && looks.text(r, "name") == name) { found = &r; break; }
            if (!found && looks.text(r, "name").empty() && looks.text(r, "class") == cls) found = &r;
        }
        if (found) return model(looks.text(*found, "model"), looks.number(*found, "length", 100), looks.number(*found, "draught", 4));
        for (const std::string& k : {cls, kind, std::string(usual(kindOf(kind)))}) for (auto& r : more.rows) if (more.text(r, "class") == k) return model(more.text(r, "model"), more.number(r, "length", 100), more.number(r, "draught", 4));
        return -1;
    };

    // The ships. On 1 September 1939 the files say how each one was; on any other day it follows from their dates.
    auto hourOf = [&](const std::string& s, int otherwise) {     // "1938-05-21", or shorter
        int y = 0, m = 0, d = 0;
        const int n = std::sscanf(s.c_str(), "%d-%d-%d", &y, &m, &d);
        return n < 1 || y < 1000 ? otherwise : calendar::dayOf(y, n > 1 ? m : 7, n > 2 ? d : 1) * 24;
    };
    const int now = day * 24;
    Table flotillas;
    if (!open(flotillas, f.oob + "/submarine_flotillas.tsv")) return false;
    struct Seat { std::string group; int port = -1; };
    std::map<std::string, Seat> flotilla;
    for (auto& r : flotillas.rows) flotilla[flotillas.text(r, "id")] = {flotillas.text(r, "name"), portOf(flotillas.text(r, "base"), flotillas.text(r, "lat"), flotillas.text(r, "lon"))};
    std::map<std::string, std::vector<int>> groups;             // nation, group, port: ships
    // Another start may have a list of its own, of destroyers and larger ships and of submarines: it goes before the one of 1939, which then only gives those that
    // are not launched yet, the smaller kinds, and a harbour where the older list knows none.
    std::set<std::string> listed;
    Table first39, boats39;
    first39.read(f.oob + "/ships.tsv"), boats39.read(f.oob + "/submarines.tsv");
    std::map<std::string, std::string> beyond;                  // nation and base beyond the map: the station that stands for it
    if (Table t; t.read(f.navy + "/far_bases.tsv")) for (auto& r : t.rows) beyond[t.text(r, "nation") + "\t" + t.text(r, "base")] = t.text(r, "station");
    std::set<std::string> nameless;
    int inland = 0;
    auto take = [&](const std::string& path, const char* table, bool must) {
        Table t;
        if (!t.read(path)) { if (must) error = "no " + path; return false; }
        const bool boats = table == std::string("submarines"), own = table == std::string("own"), known = own || day == calendar::dayOf(1939, 9, 1);
        if (own) table = "ships";
        for (auto& r : t.rows) {
            if (!own && listed.count(t.text(r, "id"))) continue;
            Ship s;
            const std::string who = t.text(r, "nation"), cls = t.text(r, "class"), kind = boats ? "submarine" : t.text(r, "kind"), state = t.text(r, "state");
            s.id = t.text(r, "id"), s.name = t.text(r, "name"), s.nation = nation(who);
            if (!s.nation) { if (nameless.insert(who).second) notes.push_back("no country " + who + " on the map for its ships"); continue; }
            s.kind = kindOf(kind), s.type = int16_t(classOf(who, cls, s.name, kind)), s.look = int16_t(lookOf(own && s.kind == Kind::Submarine ? "submarines" : table, who, cls, s.name, kind));
            if (s.type < 0) { notes.push_back("no class for " + s.name); continue; }
            const Class& c = book->classes[size_t(s.type)];
            s.tons = std::max(20, int(t.number(r, "tons", c.men * 9)));
            const int joined = hourOf(t.text(r, "commissioned"), -1000000), lost = hourOf(t.text(r, "lost"), 1 << 30);
            // The Soviet submarines are for the most part not in the list of 1936; every other ship of these kinds that is not in it was not there.
            if (!own && !listed.empty() && joined <= now && (s.kind <= Kind::Destroyer || (s.kind == Kind::Submarine && who != "Soviet Union") || s.kind == Kind::CoastShip)) continue;
            std::string base = t.text(r, "base"), group = boats ? "" : t.text(r, "group");
            if (own) listed.insert(s.id);
            int port = boats ? flotilla[t.text(r, "flotilla")].port : portOf(base, t.text(r, "lat"), t.text(r, "lon"));
            if (own && base.empty()) {                          // where it lay in 1939, for want of something better
                for (auto& o : first39.rows) if (first39.text(o, "id") == s.id) port = portOf(first39.text(o, "base"), first39.text(o, "lat"), first39.text(o, "lon"));
                for (auto& o : boats39.rows) if (boats39.text(o, "id") == s.id) port = flotilla[boats39.text(o, "flotilla")].port;
            }
            if (port < 0) if (auto it = beyond.find(who + "\t" + base); it != beyond.end()) port = book->port(it->second);
            if (size_t cut = group.find(" , "); cut != std::string::npos) group.resize(cut);
            if (lost < now && !known) continue;
            // New ships work up for two months before they count [ours].
            if (joined > now) s.state = State::Building, s.due = joined + 60 * 24;
            else if (known && (state == "building" || state == "planned" || state == "later" || state == "foreign")) { if (joined < now) continue; s.state = State::Building; }
            else if (state == "refit" && known) s.state = State::Refit, s.due = now + (30 + int(mix(s.id) % 90)) * 24;           // the note says until when only in words
            else if (state == "reserve") s.state = State::Reserve;
            else if (state == "school") s.state = State::School;
            if (boats && s.state == State::Ready && flotilla[t.text(r, "flotilla")].group.find("Training") != std::string::npos && who != "Poland") s.state = State::School;       // schools stay schools
            if (t.text(r, "commissioned").empty() && s.state == State::Ready && (state == "building" || state == "planned" || state == "later")) continue;
            if (port < 0 && !own && !t.text(r, "lat").empty()) { ++inland; continue; }           // on rivers and lakes: not here
            if (port < 0) {                                     // the port of its kind and country, or any
                int size = 0;
                for (size_t i = 0; i < book->ports.size(); ++i) if (!book->ports[i].station && book->ports[i].nation == who && book->ports[i].size > size) size = book->ports[i].size, port = int(i);
                if (port < 0) { notes.push_back("no port for " + s.name); continue; }
            }
            s.home = int16_t(port), s.miles = c.range, s.torpedoes = int16_t(c.torpedoes), s.mines = int16_t(s.kind == Kind::Minelayer ? c.mines : 0);
            // How good a crew is: years in service, up to three. Invented, as the steps between the navies are.
            const int years = joined > -900000 ? std::clamp((now - joined) / 8766, 0, 3) : 3;
            s.skill = int16_t(420 + 70 * years + (who == "United Kingdom" || who == "Germany" ? 60 : 0));
            const int index = int(out.ships.size());
            out.ships.push_back(s);
            if (s.state != State::Ready) continue;
            const std::string bucket = s.kind == Kind::Submarine || s.kind == Kind::Battleship || s.kind == Kind::Carrier || s.kind == Kind::CoastShip || s.kind == Kind::Auxiliary || group.empty() ? s.name : group;
            groups[who + "\t" + bucket + "\t" + std::to_string(port)].push_back(index);
        }
        return true;
    };
    {
        const calendar::Date d = calendar::dateOf(day);
        char own[64];
        std::snprintf(own, sizeof own, "/ships_%04d-%02d-%02d.tsv", d.year, d.month, d.day);
        if (Table t; t.read(f.oob + own) && t.column.count("id") && t.column.count("state")) take(f.oob + own, "own", false);
    }
    if (!take(f.oob + "/ships.tsv", "ships", true) || !take(f.oob + "/submarines.tsv", "submarines", true)) return false;
    if (!take(f.oob + "/small_craft.tsv", "ships", false)) notes.push_back("no small craft: data/oob/small_craft.tsv is not there");

    if (inland) notes.push_back(std::to_string(inland) + " craft of rivers and lakes left out");
    auto found = [&](uint8_t who, const std::string& name) { for (size_t i = 0; i < out.ships.size(); ++i) if (out.ships[i].nation == who && out.ships[i].name == name) return int(i); return -1; };
    auto rank = [&](int i) { const Ship& s = out.ships[size_t(i)]; return std::pair(-s.tons, i); };
    auto form = [&](std::string name, std::vector<int> list) {
        Squadron q;
        q.nation = out.ships[size_t(list[0])].nation, q.name = std::move(name), q.home = q.port = out.ships[size_t(list[0])].home;
        q.kind = out.ships[size_t(list[0])].kind;
        for (int i : list) out.ships[size_t(i)].squadron = int(out.squadrons.size()), q.ships.push_back(i);
        if (book->ports[size_t(q.home)].station) q.station = q.home, q.port = -1;
        out.squadrons.push_back(std::move(q));
        return int(out.squadrons.size()) - 1;
    };
    // First those who are somewhere of their own.
    const calendar::Date date = calendar::dateOf(day);
    char file[64];
    std::snprintf(file, sizeof file, "/at_sea_%04d-%02d-%02d.tsv", date.year, date.month, date.day);
    static const std::map<std::string, Order> orders = {{"Stay", Order::Stay}, {"Train", Order::Train}, {"Patrol", Order::Patrol}, {"Hunt", Order::Hunt}, {"Block", Order::Block}, {"Support", Order::Support}, {"Strike", Order::Strike}, {"Lay", Order::Lay}, {"Sweep", Order::Sweep}, {"Escort", Order::Escort}, {"Move", Order::Move}, {"Escape", Order::Escape}, {"Raid", Order::Raid}};
    auto orderOf = [&](const std::string& w) { auto it = orders.find(w); if (it != orders.end()) return it->second; notes.push_back("no order " + w); return Order::Stay; };
    if (Table t; t.read(f.navy + file)) for (auto& r : t.rows) {
        const uint8_t who = nation(t.text(r, "nation"));
        std::vector<int> list;
        for (auto& n : split(t.text(r, "ships"), '|')) if (const int i = found(who, n); i >= 0 && out.ships[size_t(i)].state == State::Ready) list.push_back(i); else notes.push_back(file + 1 + (": no ship " + n));
        if (list.empty()) continue;
        for (auto& [k, v] : groups) std::erase_if(v, [&](int i) { return std::find(list.begin(), list.end(), i) != list.end(); });
        Squadron& q = out.squadrons[size_t(form(t.text(r, "squadron"), list))];
        for (int i : list) q.kind = std::min(q.kind, out.ships[size_t(i)].kind);
        q.port = q.station = -1, q.sailed = now - (t.text(r, "order") == "Raid" ? 24 * 11 : 48);       // the submarines in the Atlantic had left between 19 and 23 August (Dönitz's war log)
        q.path = {at(t.number(r, "lon"), t.number(r, "lat"))}, q.limit = {0};
        q.task.order = orderOf(t.text(r, "order")), q.task.reach = int(t.number(r, "reach")) * 1000;
        q.task.port = book->port(t.text(r, "to"));
        if (auto p = all(t.text(r, "at")); !p.empty()) q.task.at = p[0];
        q.why = int16_t(Why::Plan);
    }
    for (auto& [key, list] : groups) if (!list.empty()) {
        const auto k = split(key, '\t');
        std::sort(list.begin(), list.end(), [&](int a, int b) { return rank(a) < rank(b); });
        form(list.size() > 1 || k[1] != out.ships[size_t(list[0])].name ? k[1] : out.ships[size_t(list[0])].name, list);
    }
    // Two or more destroyers or cruisers of one port without a flotilla of their own go together, four at a time.
    for (size_t i = 0; i < out.squadrons.size(); ++i) {
        Squadron& q = out.squadrons[i];
        if (q.ships.size() != 1 || q.sea() || (q.kind != Kind::Destroyer && q.kind != Kind::Cruiser && q.kind != Kind::TorpedoBoat && q.kind != Kind::Minesweeper && q.kind != Kind::Escort && q.kind != Kind::Gunboat) || q.name != out.ships[size_t(q.ships[0])].name) continue;
        for (size_t j = i + 1; j < out.squadrons.size() && q.ships.size() < 4; ++j) {
            Squadron& o = out.squadrons[j];
            if (o.nation != q.nation || o.kind != q.kind || o.home != q.home || o.sea() || o.ships.size() != 1 || o.name != out.ships[size_t(o.ships[0])].name) continue;
            q.ships.push_back(o.ships[0]), out.ships[size_t(o.ships[0])].squadron = int(i), o.ships.clear();
        }
        if (q.ships.size() > 1) q.name = std::string(q.kind == Kind::Destroyer ? "Destroyers" : q.kind == Kind::Cruiser ? "Cruisers" : q.kind == Kind::TorpedoBoat ? "Torpedo boats" : q.kind == Kind::Minesweeper ? "Minesweepers" : q.kind == Kind::Gunboat ? "Gunboats" : "Escorts") + " at " + book->ports[size_t(q.home)].name;
    }
    std::vector<Squadron> kept;
    for (auto& q : out.squadrons) if (!q.ships.empty()) { for (int i : q.ships) out.ships[size_t(i)].squadron = int(kept.size()); kept.push_back(std::move(q)); }
    out.squadrons = std::move(kept);

    // Several such groups of one port are numbered.
    std::map<std::pair<uint8_t, std::string>, std::vector<int>> alike;
    for (size_t i = 0; i < out.squadrons.size(); ++i) if (const auto& q = out.squadrons[i]; !q.sea() && q.name.find(" at ") != std::string::npos) alike[{q.nation, q.name}].push_back(int(i));
    for (auto& [key, list] : alike) if (list.size() > 1) for (size_t j = 0; j < list.size(); ++j) out.squadrons[size_t(list[j])].name += ", group " + std::to_string(j + 1);

    // Halves of one flotilla in two harbours: told apart by where they are at home.
    for (size_t i = 0; i < out.squadrons.size(); ++i) {
        std::vector<size_t> same{i};
        for (size_t j = i + 1; j < out.squadrons.size(); ++j) if (out.squadrons[j].nation == out.squadrons[i].nation && out.squadrons[j].name == out.squadrons[i].name) same.push_back(j);
        if (same.size() > 1) for (size_t j : same) if (!out.squadrons[j].sea()) out.squadrons[j].name += ", " + book->ports[size_t(out.squadrons[j].home)].name;
    }

    // What each command means to do.
    Table plans;
    if (!open(plans, f.navy + "/plans.tsv")) return false;
    for (auto& r : plans.rows) {
        Plan p;
        p.nation = nation(plans.text(r, "nation")), p.squadron = plans.text(r, "squadron"), p.when = plans.text(r, "when") == "threat" ? Plan::Threat : Plan::War, p.against = nation(plans.text(r, "against"));
        p.from = int(plans.number(r, "from")), p.until = int(plans.number(r, "until", 100000)), p.weight = int(plans.number(r, "weight", 50)), p.port = plans.text(r, "port");
        p.task.order = orderOf(plans.text(r, "order")), p.task.reach = int(plans.number(r, "reach")) * 1000, p.task.port = p.port.empty() ? -1 : book->port(p.port);
        if (auto a = all(plans.text(r, "at")); !a.empty()) p.task.at = a[0];
        if (auto a = all(plans.text(r, "to")); !a.empty()) p.to = a[0];
        if (p.nation && p.against) book->plans.push_back(p); else notes.push_back("plans.tsv: a nation is not known in the line of " + p.squadron);
    }
    // Merchant routes.
    if (Table t; t.read(f.oob + "/sea_routes.tsv")) {
        static const std::map<std::string, std::string> peoples = {{"British", "United Kingdom"}, {"German", "Germany"}, {"Norwegian", "Norway"}, {"Swedish", "Sweden"}, {"Danish", "Denmark"}, {"Dutch", "Netherlands"}, {"French", "France"}, {"Finnish", "Finland"}, {"Estonian", "Estonia"}, {"Latvian", "Latvia"}, {"Danzig", "Danzig"}, {"Polish", "Poland"}, {"Soviet", "Soviet Union"},
            {"Belgian", "Belgium"}, {"Italian", "Italy"}, {"Greek", "Greece"}, {"Romanian", "Romania"}, {"Yugoslav", "Yugoslavia"}, {"Spanish", "Spain"}, {"Turkish", "Turkey"}};
        static const std::map<std::string, Route::Kind> kinds = {{"bulk", Route::Bulk}, {"trade", Route::Trade}, {"ocean", Route::Ocean}, {"convoy", Route::Convoy}, {"coast", Route::Coast}, {"ferry", Route::Ferry}, {"supply", Route::Supply}};
        for (auto& r : t.rows) {
            Route w;
            w.id = t.text(r, "id"), w.names[0] = t.text(r, "from"), w.names[1] = t.text(r, "to"), w.cargo = t.text(r, "cargo"), w.ships = int(t.number(r, "ships_month")), w.year = int64_t(t.number(r, "tons_year"));
            auto it = lane.find("route:" + w.id);
            if (it == lane.end()) { notes.push_back("lanes.tsv has no way for the route " + w.id); continue; }
            if (auto k = kinds.find(t.text(r, "kind")); k != kinds.end()) w.kind = k->second;
            // The rows ger_ hold the whole trade with a country, the ore and coal of the other rows too: their ships would sail twice.
            if (w.id == "ger_sweden") w.ships = std::max(0, w.ships - 107 - 45);
            w.way = all(lanes.text(*it->second, "lane"));
            if (w.way.size() < 2) continue;
            w.lo = w.hi = w.way[0];
            for (size_t i = 0; i < w.way.size(); ++i) { w.along.push_back(w.length); if (i + 1 < w.way.size()) w.length += apart(w.way[i], w.way[i + 1]); w.lo = {std::min(w.lo.x, w.way[i].x), std::min(w.lo.y, w.way[i].y)}, w.hi = {std::max(w.hi.x, w.way[i].x), std::max(w.hi.y, w.way[i].y)}; }
            // How much water there is on either side. Since 26 August 1939 the Admiralty gave each ship her own way, off the lanes of peace, and so did others; how far apart is
            // ours: six tenths of the water there is, 110 km (sixty miles) at most; on the last miles to a harbour and along the coast of England in one channel.
            w.room.assign(w.way.size(), {});
            constexpr double kMost = 110000, kChannel = 3500, kFlare = 0.3;
            for (size_t i = 0; i < w.way.size() && w.way.size() > 1; ++i) {
                const Point a = w.way[i ? i - 1 : 0], b = w.way[std::min(i + 1, w.way.size() - 1)];
                const double l = std::max(1.0, apart(a, b));
                Route::Room& r = w.room[i];
                r.x = -(double(b.y) - a.y) / l, r.y = (double(b.x) - a.x) / l, r.left = r.right = kMost;
                for (size_t e = i ? i - 1 : 0; e <= i && e + 1 < w.way.size(); ++e) {
                    const Point c = w.way[e], d = w.way[e + 1];
                    const int parts = std::max(1, int(apart(c, d) / 10000));
                    for (int k = 0; k <= parts; ++k) {
                        const double x = c.x + (double(d.x) - c.x) * k / parts, y = c.y + (double(d.y) - c.y) * k / parts;
                        for (int side : {1, -1}) {
                            double& most = side > 0 ? r.left : r.right;
                            double off = 0;
                            while (off < most / 0.6 && book->water.open({int32_t(x + r.x * side * off), int32_t(y + r.y * side * off)})) off += 3000;
                            most = std::min(most, off * 0.6);
                        }
                    }
                }
            }
            if (!w.room.empty()) {
                auto narrow = [&](size_t i, double most) { w.room[i].left = std::min(w.room[i].left, most), w.room[i].right = std::min(w.room[i].right, most); };
                if (w.kind == Route::Convoy || w.kind == Route::Ferry) for (size_t i = 0; i < w.room.size(); ++i) narrow(i, kChannel);
                narrow(0, kChannel), narrow(w.room.size() - 1, kChannel);
                auto flare = [&](size_t i, size_t from) { const double l = apart(w.way[i], w.way[from]) * kFlare; w.room[i].left = std::min(w.room[i].left, w.room[from].left + l), w.room[i].right = std::min(w.room[i].right, w.room[from].right + l); };
                for (size_t i = 1; i < w.room.size(); ++i) flare(i, i - 1);
                for (size_t i = w.room.size() - 1; i-- > 0;) flare(i, i + 1);
                double broad = 0;
                for (auto& r : w.room) broad = std::max({broad, r.left, r.right});
                w.lo.x -= int32_t(broad), w.lo.y -= int32_t(broad), w.hi.x += int32_t(broad), w.hi.y += int32_t(broad);
            }
            int a = 1, b = 12;
            if (std::sscanf(t.text(r, "months").c_str(), "%d-%d", &a, &b) == 2) { w.months = 0; for (int m = a; m <= b; ++m) w.months |= uint16_t(1 << (m - 1)); }
            for (std::string n : split(t.text(r, "flags"), ',')) { while (!n.empty() && n[0] == ' ') n.erase(0, 1); if (auto p = peoples.find(n); p != peoples.end()) if (const uint8_t c = nation(p->second)) w.flags.push_back(c); }
            if (w.flags.empty()) for (const char* n : {"Norway", "Greece", "United Kingdom", "Sweden", "Netherlands"}) w.flags.push_back(nation(n));
            for (int e = 0; e < 2; ++e) {
                const Point p = e ? w.way.back() : w.way.front();
                double far = 60000;
                for (size_t i = 0; i < book->ports.size(); ++i) if (!book->ports[i].station && !book->ports[i].lane.empty()) if (const double d = apart(book->ports[i].lane.back(), p); d < far) far = d, w.ends[e] = int16_t(i);
                w.nations[e] = w.ends[e] >= 0 ? book->ports[size_t(w.ends[e])].power : uint8_t(0);
            }
            const bool oil = w.cargo.find("oil") != std::string::npos && w.kind != Route::Ocean, ore = w.cargo.find("ore") == 0 || w.cargo.find("iron ore") == 0, coal = w.cargo.find("coal") == 0;
            auto like = [&](const char* kind) { return int16_t(lookOf("types", "", kind, "", "merchant")); };
            const int16_t tramp = like("tramp");
            if (w.kind == Route::Ferry) w.knots = 15, w.tons = w.cargo.find("train") != std::string::npos ? 3000 : 2000, w.looks[0] = w.looks[1] = w.looks[2] = like(w.cargo.find("train") != std::string::npos ? "train ferry" : "passenger steamer");
            else if (oil) w.knots = 10, w.tons = 7500, w.looks[0] = w.looks[1] = w.looks[2] = like("tanker");
            else if (ore) w.tons = 4200, w.looks[0] = w.looks[1] = like("ore ship"), w.looks[2] = tramp;
            else if (coal) w.tons = w.kind == Route::Coast ? 1800 : 2600, w.knots = 9, w.looks[0] = w.looks[1] = like("collier"), w.looks[2] = tramp;
            else if (w.length < 900000) w.tons = 1500, w.looks[0] = w.looks[1] = like("coaster"), w.looks[2] = tramp;
            else w.tons = w.kind == Route::Ocean ? 5200 : 4000, w.looks[0] = w.looks[1] = tramp, w.looks[2] = w.kind == Route::Ocean ? like("tanker") : like("collier");
            book->routes.push_back(std::move(w));
        }
    } else notes.push_back("no merchant routes");
    // Those that sail alone all the same, too fast or too slow for a convoy, neutral or in a hurry, have a route of their own beside it.
    if (Table t; t.read(f.navy + "/convoys.tsv")) for (auto& r : t.rows) if (const double part_ = t.number(r, "share", 1000) / 1000; part_ < 1) for (size_t k = 0, n = book->routes.size(); k < n; ++k) if (book->routes[k].id == t.text(r, "route")) {
        Route o = book->routes[k];
        o.id += "~", o.ships = int(std::lround(o.ships * (1 - part_))), book->routes[k].ships -= o.ships;
        o.year = int64_t(double(o.year) * (1 - part_)), book->routes[k].year -= o.year;
        book->routes.push_back(std::move(o));
    }
    if (Table t; t.read(f.navy + "/convoys.tsv")) for (auto& r : t.rows) for (auto& w : book->routes) if (w.id == t.text(r, "route"))
        w.convoys = int16_t(t.number(r, "days")), w.gap = int16_t(std::max(6.0, t.number(r, "every", 48))), w.columns = int16_t(std::max(1.0, t.number(r, "columns", 2))), w.home = t.text(r, "home") == "to", w.escorted = t.number(r, "escorted") > 0 ? t.number(r, "escorted") * 1000 : 1e9, w.leaves = t.number(r, "parts") * 1000;
    // What carries troops: a fiftieth of a country's merchant fleet at one time [ours].
    if (Table t; t.read(f.oob + "/merchant_fleets.tsv")) for (auto& r : t.rows) if (const uint8_t c = nation(t.text(r, "nation"))) if (int then = 0; calendar::read(t.text(r, "day").c_str(), then) && (then <= day || !book->lift[c])) book->lift[c] = int32_t(t.number(r, "tons") / 50);
    book->steamers[0] = int16_t(lookOf("types", "", "passenger steamer", "", "merchant")), book->steamers[1] = int16_t(lookOf("types", "", "tramp", "", "merchant"));
    out.traffic.assign(book->routes.size(), {});
    // How each makes war on trade, and from when. The line of * for whoever has none of his own.
    {
        static const char* what[] = {"unseen", "shipmines", "airmines", "airtrade", "magnetic", "unwarned"};
        book->conduct.assign(kNations, {0, 60, -1, 60, 0, 0});
        Table t;
        if (t.read(f.navy + "/conduct.tsv")) for (int round = 0; round < 2; ++round) for (auto& r : t.rows) {
            const bool any = t.text(r, "nation") == "*";
            const uint8_t n = any ? uint8_t(0) : nation(t.text(r, "nation"));
            if (any != (round == 0) || (!any && !n)) continue;
            for (size_t k = 0; k < std::size(what); ++k) if (t.text(r, "what") == what[k]) for (int o = 0; o < kNations; ++o) if (any || o == n) book->conduct[size_t(o)][k] = int16_t(t.number(r, "days", -1));
        }
        // Seaplanes that lay mines: He 59 and He 115 of the coastal groups. Reach and load are ours, from what the types could do.
        const calendar::Date d = calendar::dateOf(day);
        char own[64];
        snprintf(own, sizeof own, "/air_units_%04d-%02d-%02d.tsv", d.year, d.month, d.day);
        if (Table a; a.read(f.oob + own) || a.read(f.oob + "/air_units.tsv")) for (auto& r : a.rows) {
            const std::string plane = a.text(r, "aircraft");
            const bool old = plane.find("He 59") != std::string::npos;
            if (a.text(r, "level") != "unit" || (!old && plane.find("He 115") == std::string::npos)) continue;
            out.flights.push_back({a.text(r, "name"), nation(a.text(r, "nation")), at(a.number(r, "lon"), a.number(r, "lat")), int16_t(a.number(r, "strength", 9)), int16_t(old ? 550 : 900), int16_t(old ? 1 : 2)});
        }
    }
    // Guns on the shore: the works the orders of battle name as `coast`.
    if (Table t; t.read(f.oob + "/positions_forts.tsv")) {
        Table units;
        units.read(f.oob + "/units.tsv");
        for (auto& r : t.rows) if (t.text(r, "class") == "coast") {
            Battery b;
            int n = 0, mm = 0;
            if (std::sscanf(t.text(r, "guns").c_str(), "%d of %d", &n, &mm) != 2) continue;
            b.name = t.text(r, "name"), b.unit = t.text(r, "units"), b.at = at(t.number(r, "lon"), t.number(r, "lat")), b.guns = guns(std::to_string(n) + "x" + std::to_string(mm));
            b.pits = all(t.text(r, "points")), b.facing = float(t.number(r, "facing", -1));
            if (mm == 152) b.guns.range = 26600;                // Bofors 1930, on Hel (Polish Wikipedia)
            for (auto& u : units.rows) if (units.text(u, "id") == b.unit) b.nation = nation(units.text(u, "nation"));
            if (b.nation) out.batteries.push_back(b);
        }
    }
    std::string why;
    if (auto sky = map::Weather::of(world.folder + "europe.sky", why)) book->weather = sky;
    else notes.push_back("fair weather everywhere at sea: " + why);
    out.book = std::move(book);
    return true;
}
}  // namespace navy
