// Somebody next door is attacked by an enemy of ours and calls us: how far do our armies go to meet him? The great decision of May 1940, put to the player on the first morning: stay behind the frontier, or go to
// one of the lines of data/campaign/inward.tsv. Which armies go, how long they take and how near the enemy is are reckoned on that morning; the paper says so, and nothing is hidden behind an answer.
// Nobody but the player goes in by this: for the computer the rule was tried twice and left out (docs/enemy.md, "Tried and left out"). A war nobody plays does not come here.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>
#include <numeric>

namespace campaign {
namespace {
// All ours.
constexpr int kAfter = 1, kStill = 5 * 24;                      // hours after the attack at which the paper comes, and until when it still makes sense
constexpr int kWaits = 24;                                      // hours the staff waits for his word
constexpr int kBeside = 16;                                     // squares, 128 km: an army that lies so near his border is one of those that could go
constexpr float kBusy = 0.5f;                                   // times what an army has, known within 24 km of it: then it has an enemy of its own
constexpr double kLegs = 16000;                                 // metres between two places of a line
}

int Campaign::silently() const {
    if (!cabinets || !courses) return 0;
    for (size_t i = 0; i < inward.ways.size(); ++i) {
        const Course& k = (*courses)[size_t(inward.ways[i].course)];
        for (auto& paper : *courses) if (paper.nation == k.nation && paper.host == k.host && paper.word == "-") for (size_t q = 0; q < cabinets.data->matters.size(); ++q) if (const auto& m = cabinets.data->matters[q]; !m.letter && m.power == cabinets.power[player] && m.topic == paper.question) {
            const int said = cabinets.states.answered(int(q));
            if (k.answer && k.answer == (said >= 0 ? said : m.star) + 1) return int(i);
        }
    }
    return 0;
}

// Each army that goes gets its piece of the line, as long as its share of the divisions, in the order in which they lie beside one another.
std::vector<Directive> Campaign::shares(const Course& k, const std::vector<int32_t>& list) const {
    std::vector<std::pair<double, double>> all;
    for (size_t i = 0; i + 1 < k.line.size(); ++i) {
        const auto [ax, ay] = k.line[i];
        const auto [bx, by] = k.line[i + 1];
        const int n = std::max(1, int(std::hypot(bx - ax, by - ay) / kLegs + 0.5));
        for (int j = i ? 1 : 0; j <= n; ++j) all.push_back({ax + (bx - ax) * j / n, ay + (by - ay) * j / n});
    }
    std::vector<int32_t> cells;
    for (auto& [x, y] : all) if (const int c = ground->cellAt(x, y); c >= 0 && ground->land[size_t(c)] && passes(player, owner[size_t(c)]) && (cells.empty() || cells.back() != c)) cells.push_back(c);       // what he holds already is passed by
    std::vector<Directive> out(list.size());
    if (cells.size() < 2) return out;
    std::vector<double> weight;
    for (int32_t h : list) weight.push_back(std::max(1, calm(h).divisions));
    const double sum = std::accumulate(weight.begin(), weight.end(), 0.0);
    double from = 0;
    for (size_t i = 0; i < list.size(); ++i) {
        const double to = from + weight[i] / sum;
        size_t a = std::min(cells.size() - 2, size_t(from * double(cells.size() - 1) + 0.5)), b = std::clamp(size_t(to * double(cells.size() - 1) + 0.5), a + 1, cells.size() - 1);
        out[i].stance = Stance::Hold, out[i].line.assign(cells.begin() + long(a), cells.begin() + long(b) + 1);
        from = to;
    }
    return out;
}

void Campaign::inwards() {
    if (inward.since > 0) {
        if (inward.said < 0 && (hour >= inward.until || nations[inward.host].fallen)) nations[inward.host].fallen ? void(inward.said = 0) : void(goesIn(silently()));
        return;
    }
    if (!war(player) || nations[player].fallen) return;
    for (auto& paper : *courses) {
        const uint8_t host = paper.host;
        if (paper.nation != player || paper.word != "-" || !friends(player, host) || nations[host].fallen || nations[host].warSince < 0 || hour < nations[host].warSince + kAfter || hour > nations[host].warSince + kStill) continue;
        if (!(nations[host].foes & nations[player].foes)) continue;
        // The armies that lie along his border, and have nobody before them.
        std::vector<int32_t> seam;
        for (int c : ground->landCells) if (owner[size_t(c)] == player) for (int d = 0; d < 8; d += 2) if (const int q = ground->step(c, d); q >= 0 && law[size_t(q)] == host) { seam.push_back(c); break; }
        if (seam.empty()) continue;
        struct Army { int32_t hq; int divisions, cell; double x, y; };
        std::vector<Army> beside;
        for (size_t h = 0; h < hqs.size(); ++h) if (hqs[h].nation == player && hqs[h].level == 2 && expedition(int(h)) < 0) {
            Army a{int32_t(h), 0, -1, 0, 0};
            float own = 0, foe = 0;
            for (int i : under_[h]) if (const Unit& u = units[size_t(i)]; u.inField() && u.cell >= 0 && types[size_t(u.type)].kind != Type::Fortress && types[size_t(u.type)].men >= 9000) ++a.divisions, a.x += ground->mapX(u.cell), a.y += ground->mapY(u.cell), own += power(u, false), foe = std::max(foe, expected(player, u.cell, 3));
            if (!a.divisions) continue;
            a.x /= a.divisions, a.y /= a.divisions, a.cell = ground->cellAt(a.x, a.y);
            if (a.cell < 0 || foe > kBusy * own || std::none_of(seam.begin(), seam.end(), [&](int32_t c) { return ground->apart(c, a.cell) <= kBeside; })) continue;
            beside.push_back(a);
        }
        if (beside.empty()) continue;
        Inward in;
        in.host = host, in.since = hour, in.until = hour + kWaits;
        for (auto& a : beside) in.divisions = int16_t(in.divisions + a.divisions);
        for (size_t row = 0; row < courses->size(); ++row) {
            const Course& k = (*courses)[row];
            if (k.nation != player || k.host != host || k.word == "-") continue;
            if (k.with && (nations[k.with].fallen || !friends(player, k.with) || !(nations[k.with].foes & nations[player].foes))) continue;
            Inward::Way w;
            w.course = int16_t(row);
            if (k.share) {
                // The nearest to that line, until as many go as the course asks for; and along it in the order in which they lie.
                auto far = [&](const Army& a) { double d = 1e18; for (auto& [x, y] : k.line) d = std::min(d, std::hypot(x - a.x, y - a.y)); return d; };
                std::vector<Army> go = beside;
                std::stable_sort(go.begin(), go.end(), [&](auto& a, auto& b) { return far(a) < far(b); });
                size_t many = 0;
                int n = 0;
                while (many < go.size() && (!many || (n + go[many].divisions / 2) * 100 < k.share * in.divisions)) n += go[many++].divisions;
                go.resize(many);
                const double lx = k.line.back().first - k.line.front().first, ly = k.line.back().second - k.line.front().second;
                std::stable_sort(go.begin(), go.end(), [&](auto& a, auto& b) { return a.x * lx + a.y * ly < b.x * lx + b.y * ly; });
                for (auto& a : go) w.hqs.push_back(a.hq);
                const auto each = shares(k, w.hqs);
                int first = 1 << 20, last = 0;
                for (size_t i = 0; i < w.hqs.size(); ++i) if (!each[i].line.empty()) {
                    const int goal = each[i].line[each[i].line.size() / 2];
                    for (int u : under_[size_t(w.hqs[i])]) if (types[size_t(units[size_t(u)].type)].men >= 9000) if (const Reply r = consider(u, Mission::Hold, goal); r) ++w.divisions, first = std::min(first, r.arrives + r.march), last = std::max(last, r.arrives + r.march);
                }
                if (!w.divisions) continue;                     // no way there any more: it is not offered
                w.first = int16_t(std::max(1, (first + 23) / 24)), w.last = int16_t(std::max(1, (last + 23) / 24));
                double near = 1e18;
                for (auto& s : seen_[player]) if (enemies(player, law[size_t(s.first)]) || law[size_t(s.first)] == host || law[size_t(s.first)] == k.with) for (auto& [x, y] : k.line) near = std::min(near, std::hypot(ground->mapX(s.first) - x, ground->mapY(s.first) - y));
                w.foe = near < 300e3 ? int16_t(std::max(5, int(near / 5000 + 0.5) * 5)) : int16_t(0);
            }
            in.ways.push_back(std::move(w));
        }
        if (in.ways.size() < 2) continue;                       // nothing to choose
        inward = std::move(in);
        return;
    }
}

bool Campaign::goesIn(int which) {
    if (inward.since <= 0 || inward.said >= 0 || which < 0 || size_t(which) >= inward.ways.size()) return false;
    inward.said = int8_t(which);
    const Inward::Way w = inward.ways[size_t(which)];
    const Course& k = (*courses)[size_t(w.course)];
    const std::string land = nations[inward.host].name == "Netherlands" ? "the Netherlands" : nations[inward.host].name;
    if (w.hqs.empty()) return say(Event::Line, player, seat(inward.host), 2, "Our armies stay on our side of the border with " + land, true), true;
    const auto each = shares(k, w.hqs);
    int went = 0;
    for (size_t i = 0; i < w.hqs.size(); ++i) if (!each[i].line.empty() && direct(w.hqs[i], each[i])) ++went, say(Event::Line, player, each[i].line[each[i].line.size() / 2], 2, hqs[size_t(w.hqs[i])].name + " marches into " + land + ", to hold " + (place(each[i].line.front()) == place(each[i].line.back()) ? "" : "from " + place(each[i].line.front()) + " to ") + place(each[i].line.back()), true).hq = w.hqs[i];
    return went > 0;
}
}  // namespace campaign
