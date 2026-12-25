// The powers beyond the chart (docs/powers.md): what each of them had on the first day, whose land touches whose, who fights already, and what a power of the chart and one beyond the sea are to one another.
// All of it out of data/world, by the names of data/world/countries.tsv.
#include "campaign.hpp"
#include "calendar.hpp"
#include "diplomacy.hpp"
#include "map/world.hpp"
#include "states/table.hpp"
#include <algorithm>
#include <cmath>
#include <map>

namespace campaign {
using states::Table;

// `d` is what the governments were read into: the names on the map change with the day (Siam, Thailand).
void readBeyond(const std::string& folder, const map::World& world, int day, states::Data& d, Campaign& c, std::vector<std::string>& notes) {
    if (d.beyond <= d.first) return;
    const bool late = day >= calendar::dayOf(1939, 6, 24);
    const char* const year = late ? "1939-09-01" : "1936-01-01";
    const std::string era = late ? "_1939" : "_1936";
    std::string why;
    auto all = std::make_shared<std::vector<Beyond>>(d.beyond - d.first);
    std::map<std::string, std::string> idOf;                    // by every name a land has had
    std::map<std::string, size_t> row;
    Table t;
    if (!t.read(folder + "/countries.tsv", why)) { notes.push_back("the world: " + why); return; }
    for (size_t i = 0; i < t.rows.size(); ++i) { row[t.at(i, "id")] = i; for (const char* k : {"name", "name_1939"}) if (!t.at(i, k).empty()) idOf[t.at(i, k)] = t.at(i, "id"); }
    for (size_t p = d.first; p < d.beyond; ++p) {
        Beyond& b = (*all)[p - d.first];
        b.id = d.powers[p].id;
        if (const auto at = row.find(b.id); at == row.end()) notes.push_back("the world: no land " + b.id);
        else {
            const size_t i = at->second;
            const std::string now = late && !t.at(i, "capital_1939").empty() ? "_1939" : "";
            if (late && !t.at(i, "name_1939").empty()) d.powers[p].name = t.at(i, "name_1939");
            for (auto& q : d.questions) if (q.form == states::Question::Attack && q.target == int(p)) q.title = d.powers[p].name;
            b.capital = t.at(i, ("capital" + now).c_str()), b.lon = std::atof(t.at(i, ("lon" + now).c_str()).c_str()), b.lat = std::atof(t.at(i, ("lat" + now).c_str()).c_str());
            b.government = t.at(i, ("government" + era).c_str()), b.kind = t.at(i, ("kind" + era).c_str()), b.people = std::atoll(t.at(i, ("people" + era).c_str()).c_str());
        }
        // Egypt, Iraq, Iran, Arabia lie on the chart and go with Britain's wars there: they have no say of their own yet.
        b.nation = std::any_of(world.countries.begin(), world.countries.end(), [&](auto& k) { return k.name == d.powers[p].name; }) ? uint8_t(0) : uint8_t(kFar + p - d.first);
        if (b.nation) c.nations[b.nation].name = d.powers[p].name;
    }
    if (Table a; a.read(folder + "/states/powers.tsv", why)) for (size_t i = 0; i < a.rows.size(); ++i) for (auto& b : *all) if (b.id == a.at(i, "id")) b.arms = a.number(i, "arms") != 0;
    auto whose = [&](const std::string& name) -> Beyond* { const auto at = idOf.find(name); if (at != idOf.end()) for (auto& b : *all) if (b.id == at->second) return &b; return nullptr; };
    // Its army: men by the kind of division, as strong as it was.
    std::map<std::string, int> men;
    if (Table k; k.read(folder + "/division_types.tsv", why)) for (size_t i = 0; i < k.rows.size(); ++i) men[k.at(i, "type")] = k.number(i, "men");
    if (Table u; u.read(folder + "/units_" + year + ".tsv", why)) {
        std::map<std::string, bool> over;                       // staffs that have somebody under them
        for (size_t i = 0; i < u.rows.size(); ++i) over[u.at(i, "parent")] = true;
        for (size_t i = 0; i < u.rows.size(); ++i) if (Beyond* b = whose(u.at(i, "nation"))) {
            const std::string level = u.at(i, "level");
            const auto k = men.find(u.at(i, "type"));
            const int share = u.at(i, "strength_pct").empty() ? 100 : u.number(i, "strength_pct"), n = k != men.end() ? k->second * share / 100 : 0;
            if (level == "division" || (n >= 8000 && level != "brigade")) ++b->divisions; else if (level == "brigade" || level == "battalion") ++b->brigades;
            else if (!n && (level == "corps" || level == "army") && !over.count(u.at(i, "id"))) ++b->divisions, b->men += 10000;      // a staff of which the table knows no divisions. Ours
            b->men += n;
        }
    } else notes.push_back("the world: " + why);
    if (Table s; s.read(folder + "/ships_" + year + ".tsv", why)) for (size_t i = 0; i < s.rows.size(); ++i) if (Beyond* b = whose(s.at(i, "nation"))) {
        const std::string k = s.at(i, "kind");
        const int at = k == "battleship" ? 0 : k == "aircraft carrier" ? 1 : k.ends_with("cruiser") ? 2 : k == "destroyer" || k == "torpedo boat" ? 3 : k == "submarine" ? 4 : 5;
        ++b->ships[at], b->tons += s.number(i, "tons");
    }
    if (Table a; a.read(folder + "/air_units_" + year + ".tsv", why)) for (size_t i = 0; i < a.rows.size(); ++i) if (Beyond* b = whose(a.at(i, "nation"))) b->planes = int16_t(b->planes + a.number(i, "strength"));
    // Whose land touches whose: by the globe's borders, for whoever holds the land in the end.
    if (world.globe) {
        const auto& g = *world.globe;
        const int e = late ? 1 : 0;
        std::vector<int> power(g.realms.size(), -1);
        for (size_t r = 1; r < g.realms.size(); ++r) if ((power[r] = d.power(g.realms[r].id)) < 0) power[r] = d.power(g.realms[g.realms[r].holder[e]].id);
        for (auto& l : g.borders) {
            const int x = power[g.areas[l.one].holder[e]], y = power[g.areas[l.other].holder[e]];
            for (auto [p, o] : {std::pair{x, y}, {y, x}}) if (p >= 0 && o >= 0 && p != o && d.far(p)) (*all)[size_t(p) - d.first].near |= states::bit(o);
        }
    }
    c.afar = std::move(all);
    auto laws = std::make_shared<std::vector<Law>>();
    if (Table l; l.read(folder + "/states/laws.tsv", why)) for (size_t i = 0; i < l.rows.size(); ++i) {
        Law w;
        if ((w.power = int8_t(d.power(l.at(i, "power")))) < 0 || !d.far(w.power)) continue;
        w.id = l.at(i, "id"), w.kind = l.at(i, "kind"), w.text = l.at(i, "text"), w.effect = l.at(i, "effect");
        calendar::read(l.at(i, "day").c_str(), w.from);
        if (!l.at(i, "until").empty()) calendar::read(l.at(i, "until").c_str(), w.until);
        w.act = int16_t(d.row(l.at(i, "act"))), w.ends = int16_t(d.row(l.at(i, "ends")));
        if ((w.act < 0 && !l.at(i, "act").empty()) || (w.ends < 0 && !l.at(i, "ends").empty())) notes.push_back(l.where(i) + "no such act");
        if (std::string bad; !states::parse(d, l.at(i, "needs"), w.needs, bad)) continue;              // it hangs on something that is passed over here
        laws->push_back(std::move(w));
    } else notes.push_back("the world: " + why);
    c.laws = std::move(laws);
}

// The wars that are fought already on the first day, and who stands by whom: once the numbers of all are known.
void Campaign::dawn() {
    if (!afar || !cabinets) return;
    const auto& d = *cabinets.data;
    auto number = [&](int p) { return p >= 0 && size_t(p) < cabinets.nation.size() ? cabinets.nation[size_t(p)] : uint8_t(0); };
    for (auto& f : d.done) if (f.fact.starts_with("war:")) {
        const size_t dash = f.fact.find('-');
        const uint8_t a = number(d.power(f.fact.substr(4, dash - 4))), b = dash == std::string::npos ? uint8_t(0) : number(d.power(f.fact.substr(dash + 1)));
        if (!a || !b || a == b) continue;
        for (auto [me, him] : {std::pair{a, b}, {b, a}}) { Nation& n = nations[me]; if (!n.foes) n.warSince = f.day * 24; n.foes.add(him), n.friends.drop(him); }
    }
    stand();
    first_ = std::make_shared<const std::vector<Nation>>(nations.begin() + kFar, nations.end());
}
// Allies are those who have given each other their word, and those who fight the same enemy when one has the other's: of these pairs one at least lies beyond the chart.
void Campaign::stand() {
    if (!afar) return;
    const auto& s = cabinets.states;
    for (auto& b : *afar) if (const uint8_t n = b.nation; n && !nations[n].fallen) for (size_t q = 0; q < cabinets.nation.size(); ++q) if (const uint8_t o = cabinets.nation[q]; o && o != n && !nations[o].fallen && !enemies(n, o) && !friends(n, o)) {
        const int p = cabinets.power[n], x = int(q), mine = s.pledged(p, x, -1), his = s.pledged(x, p, -1);
        if ((mine >= 12 && his >= 12) || ((mine >= 12 || his >= 12) && (nations[n].foes & nations[o].foes))) nations[n].friends.add(o), nations[o].friends.add(n);
    }
}
bool Campaign::holds(const Law& l) const {
    const auto& s = cabinets.states;
    const int today = hour / 24;
    if (l.act >= 0 ? s.doneOn(l.act) < 0 : today < l.from || !s.holds(l.needs)) return false;
    return l.ends >= 0 ? s.doneOn(l.ends) < 0 : l.act >= 0 || today < l.until;
}
// What its laws say of arms for that one. "arms:none" is meant for whoever is at war; "arms:none to JP" for him alone.
Campaign::Trade Campaign::armsLaw(uint8_t from, uint8_t to, std::string* why) const {
    Trade t = Trade::Free;
    const int p = cabinets ? cabinets.power[from] : -1, o = cabinets ? cabinets.power[to] : -1;
    if (!laws || p < 0 || o < 0) return t;
    const std::string him = cabinets.data->powers[size_t(o)].id;
    for (auto& l : *laws) if (l.power == p && holds(l)) for (auto& part : states::split(l.effect, ';')) {
        const size_t colon = part.find(':');
        if (colon == std::string::npos) continue;
        const std::string what = part.substr(part.find_first_not_of(' '), colon - part.find_first_not_of(' ')), rule = part.substr(colon + 1);
        const size_t only = rule.find(" to ");
        const bool named = only != std::string::npos;
        if (what != "arms" || (named && rule.find(him, only) == std::string::npos) || (!named && !nations[to].foes)) continue;
        const Trade is = rule.starts_with("none") ? Trade::Never : rule.starts_with("cash") ? Trade::Cash : rule.starts_with("on credit") ? Trade::Credit : Trade::Free;
        // The later law stands above the earlier one, and what is said of one country above what is said of all.
        t = is;
        if (why) *why = l.text;
    }
    return t;
}
// The dominions' divisions have come to the war by history's calendar and sail and fight under Britain's staffs: by their names one sees whose they are, and they come only if their country is in it.
uint8_t Campaign::raisedBy(const Unit& u) const {
    static const std::pair<const char*, const char*> names[] = {{"Canadian", "CA"}, {"Australian", "AU"}, {"New Zealand", "NZ"}, {"Indian", "IND"}, {"South African", "ZA"}};
    if (afar && !asleep) for (auto& [word, id] : names) if (u.name.find(word) != std::string::npos) for (auto& b : *afar) if (b.id == id) return b.nation;
    return 0;
}
// Whose wars and peaces are a dominion's and a puppet's: the power it looks to first, and which has given it its word. 0: it has nobody over it.
uint8_t Campaign::leader(uint8_t n) const {
    const Beyond* b = beyondOf(n);
    if (!b || (b->kind != "dominion" && b->kind != "colony" && b->kind != "puppet") || !cabinets || cabinets.power[n] < 0) return 0;
    const auto& l = cabinets.data->powers[size_t(cabinets.power[n])].leans;
    return l.empty() ? uint8_t(0) : cabinets.nation[size_t(l[0])];
}
// Days a freighter needs between the two, and how much of what sails arrives: thousandths. By the great circle from capital to capital, a third longer than that, at nine knots.
int Campaign::voyage(uint8_t a, uint8_t b) const {
    auto place = [&](uint8_t n, double& lon, double& lat) {
        if (const Beyond* w = beyondOf(n)) { lon = w->lon, lat = w->lat; return true; }
        const int c = seat(n);
        if (c < 0) return false;
        map::unproject(ground->mapX(c), ground->mapY(c), lon, lat);
        return true;
    };
    double x0, y0, x1, y1;
    if (!place(a, x0, y0) || !place(b, x1, y1)) return 0;
    const double r = 3.14159265358979 / 180, h = std::sin((y1 - y0) * r / 2) * std::sin((y1 - y0) * r / 2) + std::cos(y0 * r) * std::cos(y1 * r) * std::sin((x1 - x0) * r / 2) * std::sin((x1 - x0) * r / 2);
    return 5 + int(std::lround(2 * 6371 * std::asin(std::sqrt(std::min(1.0, h))) * 1.33 / 400));
}
int settle(const map::Globe& globe, int day, Ground& g, const Campaign& c) {
    const int e = day >= calendar::dayOf(1939, 6, 24) ? 1 : 0;      // the nearer of the two days of the globe's table, as readAfield() has it
    std::vector<int> number(globe.realms.size(), -1);
    // A general without a government in our tables rules a part of the country he belongs to.
    auto of = [&](uint16_t realm) {
        int& n = number[realm];
        if (n < 0) {
            n = realm ? landOf(c, globe, realm, e, true) : 0;
            if (!n && realm && !globe.realms[realm].group.empty()) if (const uint16_t top = globe.realm(globe.realms[realm].group)) n = landOf(c, globe, top, e, true);
        }
        return uint8_t(n);
    };
    int none = 0;
    g.held.clear();
    for (size_t q = size_t(g.sheets[1].row) * size_t(g.w); q < g.size(); ++q) {
        g.home[q] = 0;
        const uint16_t a = g.earth16[q];
        if (!g.land[q]) continue;
        if (a && a < globe.areas.size()) {
            g.home[q] = of(globe.areas[a].owner[e]);
            if (const uint8_t him = of(globe.areas[a].holder[e]); him && him != g.home[q]) g.held.push_back({int32_t(q), him});
        }
        none += !g.home[q];
    }
    for (City& t : g.cities) if (g.sheet(t.cell)) t.country = g.home[size_t(t.cell)];
    return none;
}

int lay(Campaign& c, const Ground& other, const map::Globe& globe, int day, const std::string& folder, std::vector<std::string>& notes, int* lost) {
    auto g = beside(*c.ground, other, lost);
    const int none = settle(globe, day, *g, c);
    if (c.farLand) {
        std::vector<int16_t> of(globe.areas.size(), -1);
        for (size_t k = 0; k < c.farLand->pieces.size(); ++k) for (uint16_t a : c.farLand->pieces[k].areas) if (a < of.size()) of[a] = int16_t(k);
        const size_t first = size_t(g->sheets[1].row) * size_t(g->w);
        g->pieces.assign(g->size() - first, -1);
        for (size_t q = first; q < g->size(); ++q) if (const uint16_t a = g->earth16[q]; a && a < of.size()) g->pieces[q - first] = of[a];
    }
    c.europe = c.ground, c.atlas = g;
    if (!folder.empty()) readArrays(folder, c, notes);
    seat(*g, c);
    return none;
}
}  // namespace campaign
