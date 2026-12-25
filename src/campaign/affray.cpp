// A fight on a border without a war (docs/asia.md): a government has sent troops over a line that another says is his, and neither has declared anything. Whoever of the two sides stands near is drawn in, and nobody else:
// no front moves, no country is anybody's enemy for it, and it ends when the governments end it (states::States: the question is settled, dropped, or becomes a war). What is lost is lost.
#include "campaign.hpp"
#include "map/world.hpp"
#include "states/table.hpp"
#include <algorithm>
#include <cmath>
#include <map>

namespace campaign {
namespace {
constexpr int kMany = 5;                                        // divisions and brigades of a side that find room there. Ours, as all that follows
constexpr double kDaily = 0.012;                                // of its men that a side loses in a day against one as strong: at Lake Khasan the Soviet side lost some four thousand of twenty in eleven days
}

void readAffrays(const std::string& folder, Campaign& c, Arrays& out) {
    states::Table t;
    std::string why;
    if (!c.cabinets || !t.read(folder + "/borderfights.tsv", why)) return;
    const auto& q = c.cabinets.data->questions;
    for (size_t i = 0; i < t.rows.size(); ++i) for (size_t k = 0; k < q.size(); ++k) if (q[k].id == t.at(i, "question")) {
        double x, y;
        map::project(1, std::atof(t.at(i, "lon").c_str()), std::atof(t.at(i, "lat").c_str()), x, y);
        if (const int cell = c.atlas->cellAt(x, y); cell >= 0) out.borders.push_back({t.at(i, "question"), t.at(i, "name"), int16_t(k), int16_t(t.number(i, "reach")), cell});
    }
}

// Once a day.
void Campaign::affrays() {
    if (!awake() || !arrays || !cabinets) return;
    const auto& d = *cabinets.data;
    for (auto& b : arrays->borders) {
        const auto& k = cabinets.states.crisis(b.question);
        const auto& q = d.questions[size_t(b.question)];
        const uint8_t by = k.claimant >= 0 ? cabinets.nation[size_t(k.claimant)] : uint8_t(0), of = q.target >= 0 ? cabinets.nation[size_t(q.target)] : uint8_t(0);
        const bool on = k.stage == states::States::Marched && by && of && !enemies(by, of);
        auto at_ = std::find_if(affray.begin(), affray.end(), [&](auto& a) { return a.question == b.id; });
        if (!on) {
            if (at_ != affray.end()) {
                say(Event::Note, by ? by : at_->by, b.cell, 1, "The guns are silent at " + b.name + ". " + nations[at_->by].name + " has lost " + std::to_string((at_->lost[0] + 50) / 100 * 100) + " men, the other side " + std::to_string((at_->lost[1] + 50) / 100 * 100)).other = at_->of;
                affray.erase(at_);
            }
            continue;
        }
        // Of each side the nearest, with whoever would fight beside it: its friends, and the troops of the power that has given its word.
        std::vector<std::pair<double, int>> near[2];
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.inField() && u.state == State::Ready && u.men > 500 && u.train == Rail::None) {
            const double m = ground->metres(u.cell, b.cell);
            if (m > b.reach * 1000.0) continue;
            const bool ours = u.nation == by || friends(u.nation, by), his = u.nation == commandOf(of) || friends(u.nation, commandOf(of)) || (command(u.nation) && cabinets.power[master(u.nation)] >= 0 && cabinets.power[master(u.nation)] != k.claimant && cabinets.states.vouched(cabinets.power[master(u.nation)], b.question, k.claimant));
            if (ours != his) near[his].push_back({m, int(i)});
        }
        for (auto& l : near) { std::sort(l.begin(), l.end()); if (l.size() > size_t(kMany)) l.resize(size_t(kMany)); }
        if (near[0].empty() || near[1].empty()) continue;
        if (at_ == affray.end()) {
            affray.push_back({b.id, by, of, hour / 24, {0, 0}}), at_ = affray.end() - 1;
            say(Event::Note, by, b.cell, 2, "Shots at " + b.name + ": " + units[size_t(near[0][0].second)].name + " against " + units[size_t(near[1][0].second)].name + ", and no war declared").other = of;
        }
        double force[2] = {};
        for (int s = 0; s < 2; ++s) for (auto& [m, i] : near[s]) force[s] += double(power(units[size_t(i)], s == 0));
        for (int s = 0; s < 2; ++s) for (auto& [m, i] : near[s]) {
            Unit& u = units[size_t(i)];
            const int lost = int(std::lround(u.men * kDaily * std::clamp(std::sqrt(force[1 - s] / std::max(1.0, force[s])), 0.5, 2.0)));
            u.men -= lost, u.toll += lost, u.lost = lost, at_->lost[s] += lost, nations[u.nation].dead += lost;
            u.cohesion = int16_t(std::max(250, u.cohesion - 25)), u.ammo = int16_t(std::max(100, u.ammo - 60)), u.experience = int16_t(std::min(900, u.experience + 3));
        }
    }
}
}  // namespace campaign
