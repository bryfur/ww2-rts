// How a war can end, and what governments keep in mind of what was signed. The table itself is src/peace; here is who offers what to whom, and what a treaty changes between them.
#include "states.hpp"
#include <algorithm>

namespace states {
namespace { constexpr Bits bit(int p) { return p < 0 ? 0 : Bits(1) << p; } }

// By what is so, not by name: whoever would never ask gets nothing, nor does he whose whole country is wanted; a demand that came to war ends with what was demanded, once the stronger one, if he is three
// times as strong, has given up thinking that he can have everything; an enemy whose ships and empire could go on fighting beside somebody the victor cannot reach gets an armistice; the others lay down their arms.
Data::Ending States::ending(int loser, int victor) const {
    using E = Data::Ending;
    E e;
    e.victor = victor, e.loser = loser;
    if (const auto* r = data->rift(loser, victor)) { e.kind = E::Arms, e.price = r->price; return e; }          // both want the whole of it: there is nothing to sign
    if (!last_.ruled) {
        for (auto& r : data->endings) if ((r.victor < 0 || r.victor == victor) && (r.loser < 0 || r.loser == loser)) { if (r.kind == E::Title && crises_[size_t(r.question)].stage != Fighting) break; return r; }
        return e;
    }
    for (auto& r : data->endings) if (r.loser == loser && !r.bound.empty()) e.bound = r.bound, e.less = r.less;           // the word not to make peace alone
    if ((last_.silent & bit(loser)) || (last_.whole[victor] & bit(loser))) return e;
    for (size_t q = 0; q < data->table; ++q) if (const Crisis& c = crises_[q]; c.stage == Fighting && c.claimant == victor && data->questions[q].target == loser && data->questions[q].form == Question::Demand) {
        e.kind = E::Title, e.question = int(q), e.price = 60, e.after = last_.side[victor].day30 >= 3 * last_.side[loser].day30 ? 60 : 0;
        return e;
    }
    bool beyond = false;                                        // somebody whom he fights and has no border with
    for (int o = 0; o < int(data->powers.size()); ++o) beyond |= o != loser && (last_.side[victor].foes & bit(o)) && !last_.side[o].beaten && !(last_.near[victor] & bit(o));
    if (beyond && (last_.overseas & bit(loser)) && !(last_.one[loser] >= 0 && !last_.side[last_.one[loser]].beaten)) e.kind = E::Truce, e.price = 45;
    else e.kind = E::Arms, e.price = 30;
    return e;
}
int States::endingOf(int loser, int victor) const {             // a row of terms.tsv of that kind: what is saved of it
    const Data::Ending e = ending(loser, victor);
    if (!last_.ruled && !data->rift(loser, victor)) { for (size_t k = 0; k < data->endings.size(); ++k) if (const auto& r = data->endings[k]; (r.victor < 0 || r.victor == victor) && (r.loser < 0 || r.loser == loser)) return r.kind == Data::Ending::Title && crises_[size_t(r.question)].stage != Fighting ? -1 : int(k); return -1; }
    for (size_t k = 0; k < data->endings.size(); ++k) if (data->endings[k].kind == e.kind) return int(k);
    return -1;
}

void States::agreed(const Signing& a) {
    if (a.chair < 0 || a.chair >= kPowers) return;
    const int n = std::min(int(data->powers.size()), kPowers);
    auto over = [&](int x, int y) { last_.side[x].foes &= ~bit(y), last_.side[y].foes &= ~bit(x); };
    for (int x = 0; x < n; ++x) if (a.first & bit(x)) for (int y = 0; y < n; ++y) if (a.second & bit(y)) {
        if (last_.side[x].foes & bit(y)) over(x, y);
        std::erase_if(treaties_, [&](auto& t) { return t.kind == 4 && ((t.a == x && t.b == y) || (t.a == y && t.b == x)); });
        treaties_.push_back({4, int8_t(x), int8_t(y), last_.day});
        for (size_t q = 0; q < crises_.size(); ++q) if (Crisis& c = crises_[q]; (c.stage == Fighting || c.stage == Marched) && ((c.claimant == x && data->questions[q].target == y) || (c.claimant == y && data->questions[q].target == x))) {
            const bool given = std::find(a.given.begin(), a.given.end(), int(q)) != a.given.end();
            c.stage = given ? Settled : Dropped, c.moved = last_.day, c.from = last_.day + 365;
            if (given) event("fought:" + data->questions[q].id, c.claimant); else ++c.warned;
        }
    }
    // An armistice ends his war with everybody.
    if (a.armistice) for (int y = 0; y < n; ++y) if ((a.first & bit(a.chair) ? a.second : a.first) & bit(y)) { for (int o = 0; o < n; ++o) if (last_.side[y].foes & bit(o)) over(y, o); last_.side[y].beaten = true; }
    std::erase_if(pleas_, [&](const Plea& x) { return (a.first | a.second) & bit(x.by); });
    // It is remembered: by whoever lost by it for a long time, by the others as what was taken from him.
    for (int p = 0; p < n; ++p) if ((a.first | a.second) & bit(p)) {
        const int cost = a.cost[p];
        const Bits others = a.first & bit(p) ? a.second : a.first;
        for (int o = 0; o < n; ++o) if (others & bit(o)) alarm_[p][o] = int16_t(std::clamp(alarm_[p][o] + (cost >= 200 ? cost / (o == a.chair ? 4 : 8) : cost >= 60 ? 0 : -60), 0, 800));
        if (cost >= 200) {
            will_[p] = int16_t(will_[p] + std::min(150, cost / 5));
            for (int o = 0; o < n; ++o) if (!((a.first | a.second) & bit(o)) && o != p) alarm_[o][a.chair] = int16_t(std::min(800, alarm_[o][a.chair] + std::min(80, cost / 10)));
        }
        if (a.governs[p] >= 0) governs_[p] = a.governs[p];
        if (a.governs[p] >= 0 || (a.elects & bit(p))) {          // another government: whoever feared the old one is less on his guard
            replaced_[p] = last_.day;
            for (int o = 0; o < n; ++o) if (o != p) alarm_[o][p] = int16_t(alarm_[o][p] * 6 / 10);
        }
        if (a.lonely & bit(p)) for (int o = 0; o < n; ++o) if (o != p && !(others & bit(o))) word_[p][o] = 0, released_[p] |= bit(o), std::erase_if(treaties_, [&](auto& t) { return t.kind == 3 && ((t.a == p && t.b == o) || (t.a == o && t.b == p)); });
        if (a.lonely & bit(p)) for (int o = 0; o < n; ++o) if (others & bit(o)) treaties_.push_back({0, int8_t(p), int8_t(o), last_.day});
    }
}
}  // namespace states
