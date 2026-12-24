// What a government orders beyond words and treaties, as a step of a path (docs/paths.md, src/states/paths.cpp) or an answer to a question: training, staff work, field works along a border,
// more divisions for an ally over the sea. The orders come as states::What::Order; here they are carried out on the map.
#include "campaign.hpp"
#include "map/world.hpp"
#include <cstdlib>
#include "chancellery.hpp"
#include <algorithm>
#include <cstdlib>

namespace campaign {
namespace {
constexpr int kSkilled = 750;                                   // experience beyond which no school teaches more. Ours; quiet.cpp teaches as far as 700
}

void Campaign::ordered(const states::Act& a) {
    const uint8_t me = a.by >= 0 ? cabinets.nation[size_t(a.by)] : uint8_t(0), other = a.about >= 0 ? cabinets.nation[size_t(a.about)] : uint8_t(0);
    if (!me) return;
    if (a.text.starts_with("within:")) { sways(me, a.text.substr(7), a.row); return; }
    if (a.text == "strength") {                                 // who is kept with the colours, or sent home
        if (!war(me)) for (Unit& u : units) if (u.nation == me && !u.gone_() && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress) {
            const int32_t whole = types[size_t(u.type)].men * a.row / 100;       // of its establishment: Unit::start is what it had on the first day of the war
            nations[me].start += whole - u.start, u.men = std::max(1, int32_t(int64_t(u.men) * whole / std::max(1, u.start))), u.start = whole;
            if (u.peace > 0) u.peace = u.men;
        }
    } else if (a.text.starts_with("troops:")) {                        // the nearest divisions that can go there, as if he had sent them: station.cpp. Their neighbours see them by themselves
        char* end = nullptr;
        const double lon = std::strtod(a.text.c_str() + 7, &end), lat = std::strtod(end, nullptr);
        double x, y;
        map::project(lon, lat, x, y);
        const int cell = ground->cellAt(x, y);
        if (cell < 0 || me != player) return;
        std::vector<std::pair<double, int>> all;
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == me && !u.gone_() && types[size_t(u.type)].kind != Type::Fortress && !types[size_t(u.type)].local && types[size_t(u.type)].men >= 9000)
            if (const int at = u.bound >= 0 ? u.bound : u.camp >= 0 ? u.camp : u.cell; ground->apart(at, cell) > 2 && considerStation(int(i), cell)) all.push_back({ground->metres(at, cell), int(i)});
        std::sort(all.begin(), all.end());
        std::vector<int> who;
        for (auto& [far, i] : all) if (int(who.size()) < a.row) who.push_back(i);
        const auto where = lodgings(who, cell);
        for (size_t i = 0; i < who.size(); ++i) station(who[i], where[i], 24 * int(i / 4));
    } else if (a.text.starts_with("goods:") || a.text == "gold") {     // of a letter: what somebody sends, or is sent, at once
        Country* b = books(me);
        if (!b) return;
        if (a.text == "gold") { b->economy.gain(int64_t(a.row) * 1000); return; }
        static const char* const good[nation::kMats] = {"coal", "ore", "steel", "copper", "aluminium", "rubber", "explosive", "avgas", "petrol", "diesel", "fueloil", "grain"};        // as in the tables of src/nation
        for (int m = 0; m < nation::kMats; ++m) if (a.text.substr(6) == good[m]) b->economy.seize(nation::Mat(m), std::max<int64_t>(int64_t(a.row) * 1000000, -b->economy.stock(nation::Mat(m)) / 2));
    } else if (a.text == "drill") {
        for (Unit& u : units) if (u.nation == me && !u.gone_() && !types[size_t(u.type)].local && u.experience < kSkilled) u.experience = int16_t(std::clamp(u.experience + a.row, 100, std::max<int>(kSkilled, u.experience)));
    } else if (a.text == "staff") {
        staffs_[me] = int16_t(std::clamp(staffs_[me] * a.row / 100, 40, 200));
        if (!books(me) || !books(me)->planHours) nations[me].planHours = int8_t(std::clamp(nations[me].planHours * a.row / 100, 3, 100));        // where an economy counts officers it sets the hours itself, by this and by them
    } else if (a.text == "works" && other) {
        for (int c : ground->landCells) if (law[size_t(c)] == me && owner[size_t(c)] == me) {
            bool at_ = false;
            for (int d = 0; d < 8 && !at_; ++d) if (const int q = ground->step(c, d); q >= 0) at_ = law[size_t(q)] == other;
            if (!at_) continue;
            auto it = std::lower_bound(earth.begin(), earth.end(), c, [](const Earth& e, int x) { return e.cell < x; });
            if (it == earth.end() || it->cell != c) it = earth.insert(it, {c, me, 0});
            it->nation = me, it->made = int16_t(std::clamp<int>(std::max<int>(it->made, a.row), 0, 1000));
        }
    } else if (a.text == "send" && other) {
        for (Sends& s : sends_) if (s.nation == me && s.host == other) { s.many = int16_t(std::min(60, s.many + a.row)); return; }
        sends_.push_back({me, other, int16_t(a.row)});
    }
}
bool Campaign::pathed() const {
    return (!calms && !earth.empty()) || !sends_.empty() || std::any_of(std::begin(staffs_), std::end(staffs_), [](int16_t s) { return s != 100; }) || (cabinets && cabinets.states.walked());
}
}  // namespace campaign
