// The armies of the others in a start before the war. A division that does not stand yet is begun when what it waits for has come about (data/states,
// data/oob/decisions.tsv), as long after it as history had it, sooner or later by the pace at which its government arms: never because of a date.
// A call-up makes the divisions that are lists of names in peace, each some days after the order. Germany's come out of its economy.
#include "campaign.hpp"
#include <algorithm>

namespace campaign {
namespace {
constexpr int kCadre = 20;                                      // one man in so many of a reserve division is there on the first day. Ours
}

// It joins its army: in peace in its garrison, with the men that army keeps in peace.
bool Campaign::join(Growth& g, bool called) {
    Unit u = g.unit;
    int cell = room(u.cell, u.nation);
    if (cell < 0 || !friends(u.nation, owner[size_t(cell)])) {
        cell = -1;
        for (auto& q : ground->cities) if (q.capital && q.country == u.nation && friends(u.nation, owner[size_t(q.cell)])) cell = room(q.cell, u.nation);
    }
    if (cell < 0 || !friends(u.nation, owner[size_t(cell)])) return false;
    u.cell = u.target = u.camp = cell, u.state = State::Mobilising;
    for (auto& p : units) if (!p.gone_() && p.id == g.from) { u.hq = p.hq, u.experience = int16_t(std::min<int>(u.experience, p.experience * (called ? 8 : 9) / 10)); break; }
    const int now = this->called(u.nation);
    if (called) u.wave = int8_t(g.wave), u.peace = 0, u.men = u.start / kCadre, u.ready = hour + 24 * g.days, u.home = true;
    else {
        int64_t men = 0, full = 0;
        for (auto& p : units) if (p.nation == u.nation && !p.gone_() && p.peace) men += p.peace, full += p.start;
        u.peace = int32_t(full ? u.start * men / full : u.start * 7 / 10), u.men = u.peace, u.wave = 0, u.ready = now >= 0 || war(u.nation) ? hour + 24 * 5 : kNever, u.home = true;
    }
    nations[u.nation].start += u.start;
    enlist(std::move(u));
    return true;
}

void Campaign::grow() {
    if (growth.empty() || !cabinets) return;
    grown.resize(growth.size(), -1), hurried.resize(kNations, 0);
    // What an answer adds to somebody's pace counts from its day to its end, for divisions already begun too: the days left shrink or grow by it.
    for (int n = 1; n < kNations; ++n) if (const int p = cabinets.power[n], now = p < 0 ? 0 : cabinets.states.more(p); now != hurried[size_t(n)]) {
        for (size_t i = 0; i < growth.size(); ++i) if (growth[i].unit.nation == n && growth[i].wave < 0 && grown[i] > hour / 24) grown[i] = hour / 24 + (grown[i] - hour / 24) * std::max(50, 100 + hurried[size_t(n)]) / std::max(50, 100 + now);
        hurried[size_t(n)] = int16_t(now);
    }
    for (size_t i = 0; i < growth.size(); ++i) if (Growth& g = growth[i]; g.wave < 0 && grown[i] > -2) {
        const uint8_t n = g.unit.nation;
        if (nations[n].fallen) { grown[i] = -2; continue; }
        if (grown[i] < 0) {
            if (!cabinets.states.holds(g.needs)) continue;
            const int p = cabinets.power[n], pace = p < 0 ? 100 : std::clamp(cabinets.states.pace(p), 50, 200);
            grown[i] = hour / 24 + (g.after + g.takes) * 100 / pace;
        }
        if (hour / 24 < grown[i]) continue;
        // A division that a call-up has already made out of its cadre is that one.
        const auto there = std::find_if(units.begin(), units.end(), [&](const Unit& u) { return u.id == g.unit.id && !u.gone_(); });
        if (there != units.end()) { there->peace = there->start * 7 / 10, grown[i] = -2; continue; }
        if (join(g, false)) grown[i] = -2, say(Event::Note, n, units.back().cell, 0, nations[n].name + " has a new division: " + units.back().name).unit = int(units.size()) - 1;
    }
}

// Until its economy has reserve divisions on its lists, the player's army has what its districts could make in 1936; each new list takes the place of one of those.
int Campaign::lists(uint8_t nation) const {
    int n = 0;
    if (const Country* k = books(nation); k && k->raises) for (auto& f : k->economy.formations()) n += f.stage != nation::Formation::Gone && k->files->data->types[size_t(f.type)].wave != 0;
    return n;
}
// The divisions that only exist when the nation is called up.
void Campaign::muster(uint8_t nation, int upTo) {
    grown.resize(growth.size(), -1);
    int skip = lists(nation);
    for (size_t i = 0; i < growth.size(); ++i) if (Growth& g = growth[i]; g.unit.nation == nation && g.wave >= 0 && g.wave <= upTo && grown[i] == -1 && skip-- <= 0)
        if (std::none_of(units.begin(), units.end(), [&](const Unit& u) { return u.id == g.unit.id && !u.gone_(); }) && join(g, true)) grown[i] = -2;
}
// Home again, and nothing is left but the list.
void Campaign::disperse(Unit& u) {
    for (size_t i = 0; i < growth.size(); ++i) if (growth[i].wave >= 0 && growth[i].unit.id == u.id && i < grown.size()) grown[i] = -1;
    nations[u.nation].start -= u.start, u.men = 0, u.tanks = u.broken = u.guns = 0, u.endCell = u.cell, u.endHour = hour;
    put(int(&u - units.data()), -1);
    u.state = State::Disbanded, u.next = u.assault = -1, u.path.clear(), u.train = Rail::None, u.dismissed = 0;
}
// Men of divisions that could stand so many days after an order and are not on the map, by what they would have of their weapons: half of what a
// division is worth is its men. Ours. The player's own come out of the economy's lists, as far as there is a reserve to fill them.
int64_t Campaign::listed(uint8_t nation, int days) const {
    int64_t men = 0;
    int skip = lists(nation);
    for (size_t i = 0; i < growth.size(); ++i) if (const Growth& g = growth[i]; g.unit.nation == nation && g.wave >= 0 && g.days <= days && (i >= grown.size() || grown[i] == -1) && skip-- <= 0) men += int64_t(g.unit.start) * 9 / 10 * (50 + g.arms / 2) / 100;
    if (const Country* own = books(nation); own && own->raises && own->economy.peace()) {
        const Country& home = *own;
        const auto& d = *home.files->data;
        int64_t named = 0;
        for (auto& f : home.economy.formations()) if (f.stage == nation::Formation::Forming && f.plan >= 0 && d.types[size_t(f.type)].wave && d.plan[size_t(f.plan)].called <= days) named += d.patterns[size_t(f.pattern)].men;
        men += std::min(named * 9 / 10, home.economy.reserve()) * 7 / 8;
    }
    return men;
}
}  // namespace campaign
