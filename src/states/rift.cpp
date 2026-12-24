// A state that has split in two (docs/civil-war.md): one more government behind those of the table, made on that day out of the one it broke away from. It thinks by the same rules, has
// nobody's word and has given none, and nobody has reckoned with it before. When it is over there is one again; and if it is the other one that is left, the word, the treaties and the trust of the
// old one are not its own (as after a peace that puts another government in the place of the old, after.cpp).
#include "states.hpp"
#include <algorithm>
#include <cstdlib>

namespace states {
namespace {
constexpr Bits bit(int p) { return p < 0 ? 0 : Bits(1) << p; }
constexpr int kHatred = 800, kHelped = 120;                     // tenths: what the two think of each other; what a government thinks better of whoever helped it to win. Ours
}
void heir(Data& d, size_t rift);
bool roomFor(const Data& d) { return d.powers.size() < size_t(kPowers) && d.questions.size() < 64; }
std::shared_ptr<const Data> divided(const Data& d, const Data::Rift& r) {
    if (!roomFor(d) || r.of < 0 || size_t(r.of) >= d.powers.size()) return nullptr;
    auto out = std::make_shared<Data>(d);
    Power p = d.powers[size_t(r.of)];
    p.id = r.id, p.name = r.name, p.will = r.will, p.wary.clear(), p.leans.clear();
    out->powers.push_back(p);
    Question q;                                                 // an open attack on it, behind those on the others
    q.id = "on:" + r.id, q.title = r.name, q.target = int(out->powers.size()) - 1, q.form = Question::Attack, q.want = 25;
    out->questions.push_back(q);
    for (size_t at = 0; at < r.leader.size();) {                // who speaks for it
        const size_t end = std::min(r.leader.find('|', at), r.leader.size()), gap = r.leader.find(' ', at);
        if (gap != r.leader.npos && gap < end) {
            const int from = r.since + std::atoi(r.leader.c_str() + at);
            for (auto& l : out->leaders) if (l.power == q.target && l.until >= from) l.until = from - 1;
            out->leaders.push_back({q.target, from, 1 << 28, r.leader.substr(gap + 1, end - gap - 1)});
        }
        at = end + 1;
    }
    out->rifts.push_back(r);
    if (r.over && r.won) heir(*out, out->rifts.size() - 1);
    return out;
}
// After its victory the leaders of the other half are those of the state.
void heir(Data& d, size_t rift) {
    const Data::Rift& r = d.rifts[rift];
    const int p = d.rifted(rift);
    std::vector<Data::Leader> own;
    for (auto& l : d.leaders) if (l.power == p && l.until >= r.ended) own.push_back({r.of, std::max(l.from, r.ended), l.until, l.who});
    std::erase_if(d.leaders, [&](auto& l) { return l.power == r.of && l.from >= r.ended; });
    for (auto& l : d.leaders) if (l.power == r.of) l.until = std::min(l.until, r.ended - 1);
    d.leaders.insert(d.leaders.end(), own.begin(), own.end());
}
const Data::Rift* Data::rift(int a, int b) const {
    for (size_t i = 0; i < rifts.size(); ++i) if (const int p = int(powers.size() - rifts.size() + i); !rifts[i].over && ((a == p && b == rifts[i].of) || (b == p && a == rifts[i].of))) return &rifts[i];
    return nullptr;
}
const std::string& Data::home(int p) const { for (size_t i = 0; i < rifts.size(); ++i) if (rifted(i) == p) return powers[size_t(rifts[i].of)].id; return powers[size_t(p)].id; }
int Data::rifted(size_t i) const { return int(powers.size() - rifts.size() + i); }

int States::divide(const Data::Rift& r) {
    const auto d = divided(*data, r);
    if (!d) return -1;
    data = d;
    const int p = int(d->powers.size()) - 1, of = r.of;
    crises_.resize(d->questions.size());
    dread_[p] = dread_[of], will_[p] = int16_t(r.will * 10), will_[of] = int16_t(r.stays * 10);
    for (int o = 0; o < kPowers; ++o) {
        alarm_[p][o] = alarm_[of][o], alarm_[o][p] = int16_t(o < p ? calm(o, p) : 0);
        word_[p][o] = word_[o][p] = 0, wordAgainst_[p][o] = wordAgainst_[o][p] = -1;
        released_[o] &= ~bit(p);
    }
    alarm_[p][of] = alarm_[of][p] = kHatred, alarm_[p][p] = 0;
    released_[p] = 0, broken_[p] = 0, hollow_[p] = 0, slow_[p] = backed_[p] = signed_[p] = -1, atWar_[p] = atWar_[of] = last_.day, pled_[p] = 0, course_[p] = -1, governs_[p] = -1, replaced_[p] = -1;
    if (matter_ >= 0 && !holds(data->matters[size_t(matter_)].needs, last_)) matter_ = matterDue_ = -1;           // what was asked yesterday is asked of nobody now
    last_.side[p] = {}, last_.side[p].foes = bit(of), last_.side[of].foes |= bit(p);
    return p;
}

// One is left. `won`: whether it is the one that broke away.
void States::unite(size_t rift, bool won, const std::vector<int>& helpers) {
    auto d = std::make_shared<Data>(*data);
    Data::Rift& r = d->rifts[rift];
    const int p = d->rifted(rift), of = r.of, n = int(d->powers.size());
    r.over = true, r.won = won, r.ended = last_.day;
    if (won) heir(*d, rift);
    data = d;
    last_.side[of].foes &= ~bit(p), last_.side[p] = {}, last_.side[p].beaten = true;
    std::erase_if(pleas_, [&](const Plea& x) { return x.by == p || x.to == p || (x.by == of && x.to == p); });
    std::erase_if(talks_, [&](const Talk& t) { return t.deal.by == p || t.deal.to == p || t.deal.about == p || (won && !t.said && (t.deal.by == of || t.deal.to == of)); });
    std::erase_if(treaties_, [&](const Treaty& t) { return t.a == p || t.b == p || (won && (t.a == of || t.b == of)); });
    std::erase_if(warnings_, [&](const Warning& w) { return w.by == p || w.to == p || w.about == p || (won && (w.by == of || w.to == of)); });
    will_[of] = int16_t(d->powers[size_t(of)].will * 10), atWar_[of] = -1, pled_[of] = 0;
    if (won) {
        // Another state under the old name: it is bound by nothing the old one signed, nobody is bound to it, and the others look at it as they had come to look at the rebels.
        broken_[of] = hollow_[of] = 0, backed_[of] = slow_[of] = signed_[of] = -1, replaced_[of] = last_.day, course_[of] = -1;
        for (int o = 0; o < n; ++o) if (o != of && o != p) {
            word_[of][o] = word_[p][o], word_[o][of] = word_[o][p], wordAgainst_[of][o] = wordAgainst_[p][o], wordAgainst_[o][of] = wordAgainst_[o][p], released_[of] |= bit(o), released_[o] |= bit(of);
            alarm_[of][o] = alarm_[p][o], alarm_[o][of] = alarm_[o][p];
        }
        std::erase_if(favours_, [&](const Weight& w) { return w.of == of || w.to == of; });
    }
    for (int h : helpers) if (h >= 0 && h < n && h != of) alarm_[of][h] = int16_t(std::max(0, alarm_[of][h] - kHelped));
    for (int o = 0; o < kPowers; ++o) alarm_[p][o] = alarm_[o][p] = word_[p][o] = word_[o][p] = 0;
}
}  // namespace states
