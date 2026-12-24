// What an interface may show of the fleets and of what the war at sea is about. As sea.cpp: only what the player's own side knows, and asking changes nothing.
#include "calendar.hpp"
#include "campaign/campaign.hpp"
#include "sea.hpp"
#include <cmath>
#include <cstring>
#include <map>
#include <set>

namespace app {
using namespace navy;
namespace {
std::string num(int64_t n) { std::string s = std::to_string(n); for (int i = int(s.size()) - 3; i > (n < 0 ? 1 : 0); i -= 3) s.insert(size_t(i), ","); return s; }
std::string big(std::string s) { if (!s.empty()) s[0] = char(std::toupper(static_cast<unsigned char>(s[0]))); return s; }
std::string clock(int hour, int minute) { char b[48]; const calendar::Date d = calendar::dateOf(hour / 24); std::snprintf(b, sizeof b, "%d %.3s, %02d:%02d", d.day, calendar::monthName(d.month), hour % 24, minute); return b; }
const char* numeral(int n) { static const char* w[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"}; return n >= 0 && n <= 12 ? w[n] : ""; }
std::string count(int n) { return n <= 12 ? numeral(n) : num(n); }
std::string many(int n, Kind k) {
    const std::string w = navy::words(k);
    return n == 1 ? w : count(n) + " " + (w == "auxiliary" ? "auxiliaries" : w + "s");
}
std::string in(const Waters& w) { return w.name.empty() ? "there" : (w.name.rfind("the coast", 0) == 0 || w.name.rfind("the waters", 0) == 0 ? "off " : "in ") + w.name; }
bool his(const Game& g, uint8_t n) { return n && (n == g.nation || g.war->friends(g.nation, n)); }
uint8_t held(const Game& g, const Route& r, int e) {            // whose harbour stands at that end now; beyond the map whose trade it is
    const Navy& n = g.war->sea;
    if (r.ends[e] < 0) return r.nations[e];
    const Port& p = n.book->ports[size_t(r.ends[e])];
    const int cell = g.war->ground->cellAt(p.at.x, p.at.y);
    const uint8_t o = cell >= 0 ? g.war->owner[size_t(cell)] : uint8_t(0);
    return !o || o == n.atFirst[size_t(r.ends[e])] ? p.power : o;
}
const char* cause(Cause c) { return c == Cause::Torpedo ? "torpedoed" : c == Cause::Mine ? "mined" : c == Cause::Bombs ? "bombed" : c == Cause::Charges ? "sunk by depth charges" : c == Cause::Scuttled ? "scuttled" : c == Cause::Interned ? "interned" : c == Cause::Taken ? "taken" : "sunk by gunfire"; }
// "Off Dunkirk", as the diary has it, and not "off Dunkerque" beside it.
std::string placed(const Navy& n, Point at) {
    const std::string t = n.place(at);
    for (const char* w : {" of ", "at ", "off "}) if (const size_t i = t.find(w), k = i + std::strlen(w); i != t.npos) return t.substr(0, k) + campaign::english(t.substr(k));
    return t;
}
}  // namespace

std::string fleetSentence(const Standing& o) {
    const std::string risk = o.risk == Risk::Careful ? ", carefully." : o.risk == Risk::Any ? ", whatever it costs." : ".";
    const std::string where = o.where.name.empty() ? " in the waters you have drawn" : " " + in(o.where);
    switch (o.what) {
    case Charge::Battle: return "Seek battle" + where + risk;
    case Charge::Convoys: return "Guard convoys" + where + risk;
    case Charge::Hunters: return "Hunt submarines" + where + risk;
    case Charge::Blockade: return "Stop all enemy trade" + where + risk;
    case Charge::Raid: return "Sink enemy merchant ships" + where + risk;
    case Charge::Lay: return "Lay mines on the enemy's lanes" + where + risk;
    case Charge::Sweep: return "Sweep mines" + where + risk;
    case Charge::Landing: return "Bring troops ashore" + where + " and cover them" + risk;
    case Charge::Threat: return o.risk == Risk::Any ? "Stay in harbour, and sail when there is a chance." : "Stay in harbour as a threat; sail only when the odds are ours.";
    default: return "Its staff leads it.";
    }
}

std::vector<FleetRow> fleetRows(const Game& g) {
    std::vector<FleetRow> out;
    if (!g.war || !g.war->sea) return out;
    const Navy& n = g.war->sea;
    for (size_t f = 0; f < n.fleets.size(); ++f) if (const Fleet& t = n.fleets[f]; t.nation == g.nation) {
        FleetRow r;
        r.id = int(f), r.name = t.name, r.admiral = t.admiral, r.base = t.base >= 0 ? campaign::english(n.book->ports[size_t(t.base)].name) : "", r.held = t.held, r.ordered = t.order.what != Charge::None;
        double w = 0;
        int most = 0, here = 0;
        std::map<Order, int> doing;
        for (int k = 0; k < int(n.squadrons.size()); ++k) if (const Squadron& q = n.squadrons[size_t(k)]; q.fleet == int(f) && !q.ships.empty()) {
            const double s = n.strength(q) + 0.1;
            ++r.squadrons, r.fit += n.fit(q), r.all += int(q.ships.size()), r.strong += s, r.sea += q.sea(), here += q.station < 0;
            for (int i : q.ships) if (n.ships[size_t(i)].tons > most) most = n.ships[size_t(i)].tons, r.kind = n.ships[size_t(i)].kind, r.first = n.ships[size_t(i)].name;
            if (q.sea()) ++doing[q.task.order];
            if (q.station < 0) { const Pose p = n.lead(k, 0); r.x += p.x * s, r.y += p.y * s, w += s; }
        }
        if (!r.squadrons && !t.own) continue;
        if (w > 0) r.x /= w, r.y /= w;
        r.distant = r.squadrons && !here;
        if (r.ordered) r.doing = fleetSentence(t.order), r.doing.pop_back();
        else if (!r.squadrons) r.doing = "No ships yet";
        else if (r.distant) r.doing = "On distant stations";
        else if (doing.empty()) r.doing = "In harbour";
        else {
            const auto top = std::max_element(doing.begin(), doing.end(), [](auto& a, auto& b) { return a.second < b.second; });
            r.doing = big(count(r.sea)) + (r.sea == 1 ? " squadron" : " squadrons") + " at sea, " + (r.sea == 1 ? "" : "most ") + (top->first == Order::Stay ? "on the way home" : navy::words(top->first));
        }
        out.push_back(std::move(r));
    }
    std::stable_sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.distant != b.distant ? b.distant : a.strong > b.strong; });
    return out;
}

// Of so many minefields so many are magnetic, against which there is no sweep before the fourth month.
static std::string magnetic(int fields, int of) {
    if (!of) return "";
    return (of < fields ? " " + big(count(of)) + (of == 1 ? " is" : " are") : fields == 1 ? std::string(" It is") : std::string(" They are")) + " magnetic: nobody can sweep that yet, and ships are led round " + (of == 1 ? "it." : "them.");
}
std::vector<std::string> fleetAccount(const Game& g, int fleet) {
    std::vector<std::string> out;
    const Navy& n = g.war->sea;
    const Fleet& f = n.fleets[size_t(fleet)];
    const auto& c = f.count;
    if (f.order.what == Charge::None || f.since < 0) return out;
    std::string t;
    auto add = [&](int v, const std::string& one, const std::string& more) { if (v) t += (t.empty() ? "" : ", ") + (v == 1 ? one : count(v) + " " + more); };
    add(c.convoys, "a convoy brought through", "convoys brought through"), add(c.missed, "a ship lost out of a convoy", "ships lost out of convoys"), add(c.stopped, "a ship stopped", "ships stopped");
    if (c.merchants) t += (t.empty() ? "" : ", ") + count(c.merchants) + (c.merchants == 1 ? " merchant ship of " : " merchant ships of ") + num(c.tons / 100 * 100) + " tons sunk or taken";
    add(c.warships, "a warship sunk", "warships sunk"), add(c.mines, "a mine laid", "mines laid"), add(c.swept, "a mine swept", "mines swept"), add(c.lost, "a ship of ours lost", "ships of ours lost");
    const calendar::Date d = calendar::dateOf(f.since / 24);
    if (f.order.what == Charge::Sweep && !c.swept) {            // why there is nothing to tell
        int fields = 0, of = 0;
        for (auto& m : n.mines) if (m.left > 0 && m.known.has(g.nation) && g.war->enemies(g.nation, m.nation) && f.order.where.has(m.a)) ++fields, of += n.unswept(m);
        if (of) t = count(fields) + (fields == 1 ? " minefield is" : " minefields are") + " known." + magnetic(fields, of), t.pop_back();
    }
    out.push_back("Since " + std::to_string(d.day) + " " + calendar::monthName(d.month) + ": " + (t.empty() ? g.war->war(g.nation) ? "nothing to report yet" : "waiting for the war" : t) + ".");
    return out;
}
std::vector<std::string> fleetNews(const Game& g, int fleet, int most) {
    std::vector<std::string> out;
    const auto& events = g.war->events;
    const Navy& n = g.war->sea;
    for (size_t e = events.size(); e-- > 0 && events.size() - e < 6000 && int(out.size()) < most;) if (const auto& w = events[e]; w.what == campaign::Event::Sea && w.squadron >= 0 && size_t(w.squadron) < n.squadrons.size() && n.squadrons[size_t(w.squadron)].fleet == fleet && w.nation == g.nation && g.war->hears(g.nation, w)) out.push_back(clock(w.hour, w.minute) + "  " + w.text);
    return out;
}

std::string fleetMeans(const Game& g, const Standing& o, const Navy::Estimate& e, bool& bad) {
    bad = !e.ok;
    if (!e.ok) return big(e.no) + ".";
    auto time = [](int h) { return h < 2 ? std::string("within the hour") : h < 48 ? "in " + std::to_string(h) + " hours" : "in " + std::to_string((h + 12) / 24) + " days"; };
    std::string t = (e.fit == 1 ? std::string("One ship can do it") : num(e.fit) + " ships can do it") + (o.what == Charge::Threat ? "" : ", the first are there " + time(e.hours)) + ".";
    if (e.other) t += " " + big(count(e.other)) + (e.other == 1 ? " squadron stays with its staff." : " squadrons stay with their staffs.");
    if (o.what == Charge::Threat) return t + " As long as they are whole, the enemy has to keep as many against them.";
    const bool guards = o.what == Charge::Convoys || o.what == Charge::Hunters || o.what == Charge::Sweep;
    if (guards || o.what == Charge::Blockade || o.what == Charge::Raid || o.what == Charge::Lay) t += e.ships ? " " + num(e.ships) + (guards ? " ships of our side" : " ships for the enemy") + " pass there in a month." : guards ? " Hardly a ship of ours passes there." : e.any > 20 ? " " + num(e.any) + " ships pass there in a month, none of them the enemy's" + (g.war->war(g.nation) ? "." : " as yet.") : " Hardly a ship passes there.";
    if (guards && e.boats) t += " " + big(count(e.boats)) + (e.boats == 1 ? " submarine has" : " submarines have") + " been reported there this week.";
    if (o.what == Charge::Sweep) t += e.fields ? " " + big(count(e.fields)) + (e.fields == 1 ? " minefield is known." : " minefields are known.") + magnetic(e.fields, e.magnetic) : " No minefield is known there; they look for some.";
    if (o.what == Charge::Battle || o.what == Charge::Blockade || o.what == Charge::Landing) {
        if (e.theirs < 5) t += " No enemy warship is known there.";
        else { const double k = e.ours / e.theirs; t += k > 3 ? " We are far stronger than what is known there." : k > 1.3 ? " We are stronger than what is known there." : k > 0.75 ? " The enemy is about as strong there." : " The enemy is stronger there.", bad = k < 0.75 && o.risk != Risk::Any; }
    }
    if (o.what == Charge::Landing) t += " The troops go by the landing you have prepared: divisions in hand, the right button on the shore.";
    if (!g.war->war(g.nation)) t += " The order holds from the first day of war.";
    return t;
}

std::vector<FleetIdea> fleetIdeas(const Game& g) {
    std::vector<FleetIdea> out;
    if (!g.war || !g.war->sea) return out;
    const Navy& n = g.war->sea;
    const bool war = g.war->war(g.nation);
    for (auto& a : g.war->adviceAtSea(g.nation)) {
        FleetIdea i;
        i.fleet = a.fleet, i.order = a.order;
        const std::string sea = in(a.order.where), who = n.fleets[size_t(a.fleet)].name;
        const std::string unguarded = a.guards ? "Few of ours are there." : "Nobody of ours is there.";
        switch (a.order.what) {
        case Charge::Hunters: i.why = big(count(a.boats)) + (a.boats == 1 ? " submarine has" : " submarines have") + " been reported " + sea + " this week. " + unguarded; break;
        case Charge::Convoys: i.why = num((a.ships + 5) / 10 * 10) + (a.own ? " merchant ships to and from our harbours pass " : " merchant ships of our side pass ") + sea.substr(sea.find(' ') + 1) + " in a month. " + (war ? unguarded : "Nobody is told off to guard them if war comes."); break;
        case Charge::Landing: for (auto& l : g.war->landings) if (l.live() && l.nation == g.nation) { i.why = l.away ? "Our men are being taken off " + l.at() + ". No fleet covers them." : "Our troops go ashore " + l.at() + " on " + clock(l.hour, 0).substr(0, clock(l.hour, 0).find(',')) + ". No fleet covers them."; break; } break;
        case Charge::Sweep: i.why = big(count(a.fields)) + (a.fields == 1 ? " minefield lies" : " minefields lie") + " on our lanes " + sea + "."; break;
        case Charge::Raid: case Charge::Blockade: case Charge::Lay: i.why = num((a.ships + 5) / 10 * 10) + " ships a month sail for the enemy " + sea + ". Nothing of ours stands in their way."; break;
        default: i.why = "";
        }
        i.what = who + ": " + fleetSentence(a.order);
        out.push_back(std::move(i));
    }
    return out;
}
std::string freshName(const Game& g) {
    const Navy& n = g.war->sea;
    const std::string land = n.book->nations[g.nation];
    for (int i = 0; i < 26; ++i) {
        const std::string s = land == "Germany" ? "Battle Group " + std::to_string(i + 1) : land == "Soviet Union" ? "Detachment " + std::to_string(i + 1) : land == "Italy" ? "Naval Group " + std::to_string(i + 1) : std::string("Force ") + char('A' + i);
        if (std::none_of(n.fleets.begin(), n.fleets.end(), [&](const Fleet& f) { return f.nation == g.nation && f.name == s; })) return s;
    }
    return "New fleet";
}

// ---- What it is about -----------------------------------------------------------------------------------------
std::vector<SeaLane> seaLanes(const Game& g) {
    std::vector<SeaLane> out;
    if (!g.war || !g.war->sea) return out;
    const Navy& n = g.war->sea;
    for (size_t k = 0; k < n.book->routes.size() && k < n.traffic.size(); ++k) {
        const Route& r = n.book->routes[k];
        if (r.ships <= 0 || r.kind == Route::Ferry || r.id.back() == '~') continue;
        SeaLane l;
        l.route = int(k), l.name = campaign::english(r.names[0]) + " to " + campaign::english(r.names[1]), l.cargo = r.cargo, l.ships = r.ships;
        int64_t year = r.year;
        for (auto& o : n.book->routes) if (o.id == r.id + "~") year += o.year, l.ships += o.ships;
        const uint8_t a = held(g, r, 0), b = held(g, r, 1);
        l.ours = a == g.nation || b == g.nation || r.nations[0] == g.nation || r.nations[1] == g.nation, l.theirs = g.war->against(g.nation, a) || g.war->against(g.nation, b);
        l.tons = year / 12, l.share = std::max(0, n.flow(r.id)), l.arrives = l.tons * l.share / 1000;
        const Traffic& t = n.traffic[k];
        l.why = l.share >= 950 ? "" : Stop(t.why) == Stop::None ? "ships sunk" : Stop(t.why) == Stop::Danger ? "ships stay in port: danger" : navy::words(Stop(t.why));
        out.push_back(std::move(l));
    }
    return out;
}
SeaBooks seaBooks(const Game& g) {
    SeaBooks b;
    if (!g.war || !g.war->sea) return b;
    const Navy& n = g.war->sea;
    for (auto& l : seaLanes(g)) if (l.ours && l.tons > 0 && !(l.theirs && !l.share)) b.plan += l.tons, b.comes += l.arrives, b.lanes.push_back(l);
    std::stable_sort(b.lanes.begin(), b.lanes.end(), [](auto& x, auto& y) { return x.tons > y.tons; });
    if (const campaign::Country* k = g.war->books(g.nation); k && k->files) {
        const nation::Data& d = *k->files->data;
        const auto now = k->economy.now();
        const auto* last = k->economy.months().empty() ? nullptr : &k->economy.months().back();
        const campaign::Cargo cargo = g.war->cargo(g.nation);   // the one sum of what is bought and comes by ship: the page Trade has the same
        b.buys = cargo.plan, b.gets = cargo.comes;
        for (int m = 0; m < nation::kMats; ++m) if (const auto& v = cargo.goods[size_t(m)]; v.first > 0) {
            SeaGood q;
            q.name = nation::kMatName[m], q.vital = m != nation::Copper && m != nation::Aluminium, q.comes = v.second / 1000, q.share = int(v.second * 1000 / v.first);
            // What the store has to stand in for if nothing more came over the sea: what is used less what is made at home and comes by land.
            int64_t need = v.first;
            if (last && last->used[m] > 0) need = std::max<int64_t>(v.first / 4, last->used[m] - last->made[m] - std::max<int64_t>(0, last->imported[m] - v.second));
            q.weeks = double(k->economy.stock(nation::Mat(m))) / double(std::max<int64_t>(1, need)) * 4.35;
            b.goods.push_back(std::move(q));
        }
        (void)now;
        std::stable_sort(b.goods.begin(), b.goods.end(), [](auto& x, auto& y) { return x.weeks < y.weeks; });
    }
    // Month by month since we are at war, or this month alone.
    const int today = g.war->hour / 24, to = calendar::monthOf(today);
    int from = to;
    if (g.war->war(g.nation)) from = calendar::monthOf(std::max(g.war->nations[g.nation].warSince, g.war->start) / 24);
    std::map<int, SeaMonth> all;
    for (int m = from; m <= to; ++m) all[m].month = m;
    for (int day = std::max(g.war->start / 24, g.war->nations[g.nation].warSince / 24); day <= today; ++day) if (auto it = all.find(calendar::monthOf(day)); it != all.end()) {
        it->second.built += n.book->built(g.nation, day);
        for (int o = 1; o < g.war->here(); ++o) if (g.war->enemies(g.nation, uint8_t(o))) it->second.yards += n.book->built(uint8_t(o), day);
    }
    for (auto& [m, v] : all) v.built /= 1000, v.yards /= 1000;
    for (auto& l : n.losses) if (l.kind == Kind::Merchant) if (auto it = all.find(calendar::monthOf(l.hour / 24)); it != all.end()) {
        if (l.nation == g.nation) it->second.sunk += l.tons, ++it->second.ships, it->second.seamen += n.crew(l);
        else if (l.by && his(g, l.by) && !his(g, l.nation)) it->second.theirs += l.tons, ++it->second.prey;
    }
    for (auto& [m, v] : all) b.months.push_back(v);
    return b;
}
std::vector<ShipLost> shipsLost(const Game& g) {
    std::vector<ShipLost> out;
    if (!g.war || !g.war->sea) return out;
    const Navy& n = g.war->sea;
    for (size_t i = n.losses.size(); i-- > 0;) if (const Loss& l = n.losses[i]; l.ship >= 0 && (his(g, l.nation) || g.war->enemies(g.nation, l.nation))) {
        const Ship& s = n.ships[size_t(l.ship)];
        ShipLost o;
        o.name = s.name, o.kind = navy::words(s.kind), o.hour = l.hour, o.ours = l.nation == g.nation, o.fate = cause(Cause(l.cause));
        if (l.nation != g.nation) o.kind = n.book->nations[l.nation] + ", " + o.kind;
        const auto m = n.men(l.ship);
        o.aboard = m.aboard, o.dead = m.dead;
        out.push_back(std::move(o));
    }
    return out;
}

// ---- A fight ---------------------------------------------------------------------------------------------------
std::vector<SeaFight> seaFights(const Game& g) {
    std::vector<SeaFight> out;
    if (!g.war || !g.war->sea) return out;
    const Navy& n = g.war->sea;
    const double now = std::clamp(g.minutes() * 60 - n.hour * 3600.0, 0.0, 3599.9);
    for (auto& c : n.clashes) {
        SeaFight f;
        f.from = c.from, f.until = c.until, f.x = c.at.x, f.y = c.at.y, f.place = placed(n, c.at), f.on = now >= c.from, f.over = now >= c.until;
        std::set<int> mine, foes;
        uint8_t whose[2] = {g.nation, 0};                       // the last named, of ours and of theirs
        std::set<std::pair<uint8_t, std::string>> named;
        const bool air = c.name.rfind("air attack", 0) == 0;
        for (int k : c.squadrons) {
            const Squadron& q = n.squadrons[size_t(k)];
            const bool friendly = his(g, q.nation);
            if (!friendly && !g.war->enemies(g.nation, q.nation)) continue;
            auto& side = friendly ? f.mine : f.his;
            // "Destroyer Division" alone is anybody's: it was Poland's. Of several of one country the first says whose they are; and one name stands there once.
            const std::string who = (q.nation == (friendly ? whose[0] : whose[1]) ? "" : g.war->adjective(q.nation) + " ") + q.name;
            (friendly ? whose[0] : whose[1]) = q.nation;
            if (named.insert({q.nation, q.name}).second) side.who += (side.who.empty() ? "" : ", ") + who;
            side.strong += n.strength(q), side.fit += n.fit(q);
            std::map<Kind, int> kinds;
            for (int i : q.ships) if (n.ships[size_t(i)].fit()) ++kinds[n.ships[size_t(i)].kind], (friendly ? mine : foes).insert(i);
            if (q.ships.size() == 1 && n.ships[size_t(q.ships[0])].name == q.name) kinds.clear();       // a ship that sails alone is named already: "Schlesien, Schlesien"
            for (auto& [kind, m] : kinds) side.ships += (side.ships.empty() ? "" : ", ") + (q.ships.size() == 1 || (m == 1 && kind <= Kind::Cruiser) ? n.ships[size_t(q.ships[0])].name : many(m, kind));
            if (q.nation == g.nation) f.ours = true, f.squadrons.push_back(k);
        }
        if (air || !f.ours || (f.his.who.empty() && c.batteries.empty())) { if (!air || !f.ours) continue; }
        if (f.his.who.empty()) f.his.who = air ? "enemy aircraft" : c.batteries.empty() ? "" : n.batteries[size_t(c.batteries[0])].name;
        // What is seen, blow by blow. Hits on one ship within a few minutes are one line.
        auto name = [&](int ship) { return n.ships[size_t(ship)].name; };
        auto stamp = [&](int second) { char b[24]; std::snprintf(b, sizeof b, "%02d:%02d", n.hour % 24, second / 60); return std::string(b) + "  "; };
        if (!air) f.told.push_back(stamp(c.from) + (f.his.who + (f.his.who.find(',') != std::string::npos ? " come" : " comes") + " in sight " + f.place));
        std::map<int, std::pair<int, size_t>> last;             // [ship]: second of its last line, and which
        std::map<int, int> hits;
        std::map<int, decltype(Blow::what)> struck;             // [ship]: what that line told
        for (auto& b : n.blows) if (b.second >= c.from && b.second <= std::min(now, c.until + 120.0) && b.ship >= 0 && (mine.count(b.ship) || foes.count(b.ship))) {
            if (b.what == Blow::Sunk || std::any_of(n.losses.begin(), n.losses.end(), [&](auto& l) { return l.hour == n.hour && l.ship == b.ship && b.second > n.ending(b.ship); })) continue;        // "she is sunk" at 18:46, "is on fire" at 18:47
            const std::string what = b.what == Blow::Fire ? " is on fire" : b.what == Blow::Torpedoed ? " is struck by a torpedo" : b.what == Blow::Bombed ? " is hit by a bomb" : " is hit";
            if (auto it = last.find(b.ship); it != last.end() && b.second - it->second.first < 300 && (b.what == Blow::Hit || (b.what == Blow::Bombed && struck[b.ship] == b.what))) { ++hits[b.ship], it->second.first = b.second; auto& line = f.told[it->second.second]; line = line.substr(0, 7) + name(b.ship) + (b.what == Blow::Bombed ? " is hit by " + count(hits[b.ship]) + " bombs" : " is hit " + (hits[b.ship] == 2 ? std::string("twice") : count(hits[b.ship]) + " times")); continue; }
            struck[b.ship] = b.what, hits[b.ship] = 1, f.told.push_back(stamp(b.second) + name(b.ship) + what), last[b.ship] = {b.second, f.told.size() - 1};
        }
        // Ships that go down, with their men; as the hour laid out has it, and only once it has happened.
        for (auto& l : n.losses) if (l.hour == n.hour && l.ship >= 0 && (mine.count(l.ship) || foes.count(l.ship))) {
            const auto end = n.ending(l.ship);
            if (end > now) continue;
            const auto m = n.men(l.ship);
            f.told.push_back(stamp(end) + (mine.count(l.ship) ? num(m.dead) + " of the " + num(m.aboard) + " men of " + name(l.ship) + " are lost: she is " + (Cause(l.cause) == Cause::Torpedo ? "sunk by a torpedo" : Cause(l.cause) == Cause::Mine ? "sunk by a mine" : Cause(l.cause) == Cause::Bombs ? "sunk by bombs" : cause(Cause(l.cause))) : name(l.ship) + " goes down with " + num(m.aboard) + " men aboard"));       // of the enemy's nobody here has counted who was saved
        }
        std::stable_sort(f.told.begin(), f.told.end(), [](const std::string& a, const std::string& b) { return a.compare(0, 5, b, 0, 5) < 0; });
        // When it counts: even odds or worse at first sight, or when one of our great ones is badly hurt and still fighting.
        if (!air && !f.his.who.empty() && f.his.strong > 0) {
            bool great = false, foe = false;
            for (int i : mine) great |= n.ships[size_t(i)].nation == g.nation && n.ships[size_t(i)].kind <= Kind::Cruiser;
            for (int i : foes) foe |= n.ships[size_t(i)].kind <= Kind::Cruiser;
            int destroyers = 0;
            for (int i : mine) destroyers += n.ships[size_t(i)].nation == g.nation && n.ships[size_t(i)].kind == Kind::Destroyer;
            const double k = f.mine.strong / std::max(0.5, f.his.strong);
            f.turns = k < 1;
            const bool counts = great || foe || destroyers >= 3;
            if (counts && k < 2.2) f.ask = c.from + 60, f.balance = k > 1.25 ? "We are the stronger, but not by much." : k > 0.8 ? "The two sides are about equal." : k > 0.45 ? "The enemy is the stronger." : "The enemy is far stronger.";
            if (n.hour * 60 + c.from / 60 >= 0) for (auto& v : n.verdicts) for (int s : f.squadrons) if (v.squadron == s) f.ask = -1;        // he has decided
        }
        out.push_back(std::move(f));
    }
    std::stable_sort(out.begin(), out.end(), [](auto& a, auto& b) { return a.ours != b.ours ? a.ours : a.from < b.from; });
    return out;
}
}  // namespace app
