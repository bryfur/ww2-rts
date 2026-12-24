// Manoeuvres in peace: the divisions nearest to a place the player points at come there by rail and on foot, train together for three weeks and go home again. They learn what a
// quiet front would teach them (quiet.cpp, learning()) and use up shells; the neighbours see them as they see any others at their borders (station.cpp), and a war that comes
// meanwhile finds them far from their depots. Nobody is sent twice within ten months. Only the player holds any, so a war without one is what it was.
#include "campaign.hpp"
#include <algorithm>

namespace campaign {
namespace {
// Ours, all of them.
constexpr size_t kCome = 6;                                     // divisions
constexpr int kFar = 60;                                        // squares: nobody comes from farther off, 480 km
constexpr int kTrains = 21 * 24, kPatience = 14 * 24;           // hours: so long they train, and so long the first wait for the last
constexpr float kTeachesMore = 1.8f;                            // times what the same weeks behind a quiet front teach: a whole corps moves, and nobody shoots back
constexpr int kAgain = 300 * 24, kPause = 45 * 24;              // before a division goes again, and before there are any again
std::string spelt(size_t n) { static const char* const w[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight"}; return n < 9 ? w[n] : std::to_string(n); }
std::string about(const std::string& p) { return p.empty() ? "there" : p[0] >= 'a' && p[0] <= 'z' ? p : "near " + p; }
}  // namespace

std::vector<int> Campaign::exercisers(int cell) const {
    std::vector<int> out;
    if (!player || war(player) || cell < 0 || size_t(cell) >= ground->size() || !ground->land[size_t(cell)] || !passes(player, owner[size_t(cell)])) return out;
    std::vector<std::pair<int, int>> all;
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        const Type& t = types[size_t(u.type)];
        if (u.nation != player || u.gone_() || !cadre(u) || t.local || t.kind == Type::Fortress || t.men < 5000 || u.men < 2000 || u.bound >= 0 || u.post >= 0 || u.spare || u.held || u.train != Rail::None || ground->apart(u.cell, cell) > kFar) continue;
        if (std::any_of(drilled.begin(), drilled.end(), [&](const Drilled& d) { return d.unit == int32_t(i) && hour < d.hour + kAgain; })) continue;
        all.push_back({ground->apart(u.cell, cell), int(i)});
    }
    std::sort(all.begin(), all.end());
    for (auto& [far, i] : all) if (out.size() < kCome && considerStation(i, cell)) out.push_back(i);
    return out;
}
bool Campaign::mayExercise(std::string* why) const {
    auto no = [&](const char* w) { if (why) *why = w; return false; };
    if (!player || war(player)) return no("Not while we are at war.");
    if (!exercises.empty()) return no("There are manoeuvres already.");
    if (std::count_if(units.begin(), units.end(), [&](const Unit& u) { return u.nation == player && !u.gone_() && cadre(u); }) < 6) return no("The army is not on its peace footing.");       // mobilised, or getting ready for it
    if (exercised >= 0 && hour < exercised + kPause) return no("The last manoeuvres are only just over.");
    return true;
}
bool Campaign::exercise(int cell, std::string* why) {
    if (!mayExercise(why)) return false;
    Exercise e;
    e.cell = cell, e.since = hour;
    const std::vector<int> who = exercisers(cell);
    if (who.size() < 2) { if (why) *why = "Too few divisions can come there."; return false; }
    const auto where = lodgings(who, cell);
    for (size_t k = 0; k < who.size(); ++k) if (where[k] >= 0 && station(who[k], where[k])) e.units.push_back(int32_t(who[k])), e.skill.push_back(units[size_t(who[k])].experience), drilled.push_back({int32_t(who[k]), hour});
    if (e.units.empty()) { if (why) *why = "Nobody can come there."; return false; }
    std::erase_if(drilled, [&](const Drilled& d) { return hour >= d.hour + kAgain; });
    say(Event::Note, player, cell, 1, "The manoeuvres " + about(place(cell)) + " have been ordered: " + spelt(e.units.size()) + " divisions set out", true);
    exercises.push_back(std::move(e));
    return true;
}
bool Campaign::exercising(int i) const { return std::any_of(exercises.begin(), exercises.end(), [&](auto& e) { return std::find(e.units.begin(), e.units.end(), int32_t(i)) != e.units.end(); }); }

// Every morning at seven.
void Campaign::exercisesDay() {
    if (war(player)) { exercises.clear(); return; }             // whoever is there goes to the war from there
    for (Exercise& e : exercises) {
        auto there = [&](const Unit& u) { return !u.gone_() && u.bound < 0 && u.train == Rail::None && ground->apart(u.cell, e.cell) <= 10; };
        const auto n = std::count_if(e.units.begin(), e.units.end(), [&](int32_t i) { return there(units[size_t(i)]); });
        if (!e.until) {
            if (size_t(n) < e.units.size() && hour < e.since + kPatience) continue;
            e.until = hour + kTrains;
            int64_t men = 0;
            for (int32_t i : e.units) if (there(units[size_t(i)])) men += units[size_t(i)].men;
            say(Event::Note, player, e.cell, 1, "The manoeuvres " + about(place(e.cell)) + " begin: " + spelt(size_t(n)) + " divisions, " + std::to_string(men / 1000) + ",000 men", true);
        }
        for (int32_t i : e.units) if (Unit& u = units[size_t(i)]; there(u)) {
            u.experience = int16_t(u.experience + draw(kTeachesMore * learning(u, Duty::Train), i, 263));
            if (u.ammo > 400) u.ammo = int16_t(std::max(400, u.ammo - 12));
        }
        if (hour < e.until) continue;
        // Over: they go home, and he is told what it was good for.
        int best = -1, all = 0, most = -1, worst = -1, least = 1 << 20;
        for (size_t k = 0; k < e.units.size(); ++k) {
            const Unit& u = units[size_t(e.units[k])];
            if (u.gone_()) continue;
            const int better = int(100000 * (int64_t(u.experience) - e.skill[k]) / (500 + e.skill[k]));      // thousandths of a per cent of what it is worth in a fight
            all += better;
            if (u.experience > most) most = u.experience, best = e.units[k];
            if (u.experience < least) least = u.experience, worst = e.units[k];
            if (u.bound < 0 && u.district >= 0) station(e.units[k], u.district);
        }
        auto name = [&](int i) { const std::string& s = units[size_t(i)].name; return s.substr(0, s.find(" (")); };
        const int tenths = all / int(e.units.size()) / 100;
        std::string s = "The manoeuvres " + about(place(e.cell)) + " are over. The " + spelt(e.units.size()) + " divisions fight " + std::to_string(tenths / 10) + "." + std::to_string(tenths % 10) + " % better than before";
        if (best >= 0 && worst >= 0 && best != worst) s += ". " + name(best) + " did best, " + name(worst) + " worst";
        say(Event::Note, player, e.cell, 2, s, true);
        e.cell = -1, exercised = hour;
    }
    std::erase_if(exercises, [](const Exercise& e) { return e.cell < 0; });
}
}  // namespace campaign
