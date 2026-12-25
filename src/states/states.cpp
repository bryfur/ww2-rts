// How governments decide: docs/prewar.md, section 5. Points in tenths throughout.
#include "states.hpp"
#include "phrase.hpp"
#include <algorithm>
#include <cstring>
#include <map>
#include <type_traits>

namespace states {
namespace {
// 1 / (1 + e^((60 - urge) / 5)) for whole points of urge from 0 on, in millionths: the chance in a week, and the chance a day that comes to
// the same over seven. Written down, so that every machine draws alike.
constexpr int kWeekly[111] = {
    6, 8, 9, 11, 14, 17, 20, 25, 30, 37, 45, 55, 68, 83, 101, 123, 151, 184, 225, 275, 335, 410, 500, 611, 746, 911, 1113, 1359, 1659, 2025,
    2473, 3018, 3684, 4496, 5486, 6693, 8163, 9952, 12128, 14774, 17986, 21881, 26597, 32295, 39166, 47426, 57324, 69138, 83173, 99750, 119203, 141851, 167982, 197816, 231475, 268941, 310026, 354344, 401312, 450166,
    500000, 549834, 598688, 645656, 689974, 731059, 768525, 802184, 832018, 858149, 880797, 900250, 916827, 930862, 942676, 952574, 960834, 967705, 973403, 978119, 982014, 985226, 987872, 990048, 991837, 993307, 994514, 995504, 996316, 996982,
    997527, 997975, 998341, 998641, 998887, 999089, 999254, 999389, 999500, 999590, 999665, 999725, 999775, 999816, 999849, 999877, 999899, 999917, 999932, 999945, 999955};
constexpr int kDaily[111] = {
    1, 1, 1, 2, 2, 2, 3, 4, 4, 5, 6, 8, 10, 12, 14, 18, 22, 26, 32, 39, 48, 59, 71, 87, 107, 130, 159, 194, 237, 290,
    354, 432, 527, 644, 786, 959, 1170, 1428, 1742, 2124, 2589, 3156, 3844, 4679, 5691, 6917, 8398, 10183, 12329, 14900, 17969, 21617, 25929, 30998, 36913, 43765, 51634, 60585, 70667, 81899,
    94276, 107760, 122283, 137752, 154054, 171061, 188638, 206648, 224962, 243458, 262026, 280571, 299010, 317275, 335309, 353067, 370513, 387621, 404371, 420748, 436744, 452354, 467576, 482410, 496859, 510928, 524621, 537945, 550908, 563516,
    575777, 587700, 599292, 610562, 621518, 632168, 642521, 652583, 662364, 671870, 681109, 690088, 698815, 707297, 715540, 723552, 731338, 738904, 746258, 753405, 760351};
// What its supreme command answers ("can we?", View::can) weighs so much. All ours. Of its army that fights already on other fronts: from an eighth on, 40 points when three fifths of it do. Of the summer that is
// missing when the campaign takes longer than what is left once the troops stand there: a point for each hundredth, 30 at most.
constexpr int kBusy = 125, kBusyAll = 600, kBusyMost = 400, kLateMost = 300;
int busy(int bound) { return std::clamp(bound - kBusy, 0, kBusyAll - kBusy) * kBusyMost / (kBusyAll - kBusy); }
constexpr int kLess[71] = {
    1000000, 904837, 818731, 740818, 670320, 606531, 548812, 496585, 449329, 406570, 367879, 332871, 301194, 272532, 246597, 223130, 201897, 182684, 165299, 149569, 135335, 122456, 110803, 100259, 90718, 82085, 74274, 67206, 60810, 55023,
    49787, 45049, 40762, 36883, 33373, 30197, 27324, 24724, 22371, 20242, 18316, 16573, 14996, 13569, 12277, 11109, 10052, 9095, 8230, 7447, 6738, 6097, 5517, 4992, 4517, 4087, 3698, 3346, 3028, 2739,
    2479, 2243, 2029, 1836, 1662, 1503, 1360, 1231, 1114, 1008, 912};      // e^(-d / 10) in millionths

uint64_t mix(uint64_t h) { h ^= h >> 30, h *= 0xbf58476d1ce4e5b9ull, h ^= h >> 27, h *= 0x94d049bb133111ebull; return h ^ h >> 31; }
int between(const int* t, int tenths) {
    const int u = std::clamp(tenths, 0, 1099), i = u / 10;
    return t[i] + (t[i + 1] - t[i]) * (u % 10) / 10;
}
// 100 times the logarithm to the base of two of a / b.
int log2of(int64_t a, int64_t b) {
    a = std::max<int64_t>(1, a), b = std::max<int64_t>(1, b);
    int whole = 0;
    while (a >= 2 * b) b *= 2, ++whole;
    while (a < b) a *= 2, --whole;
    int64_t x = (a << 20) / b, part = 0;                        // 1 to 2, twenty bits behind the point
    for (int i = 0; i < 10; ++i) { x = x * x >> 20; part *= 2; if (x >= int64_t(2) << 20) x >>= 1, ++part; }
    return whole * 100 + int(part * 100 / 1024);
}
// The day a great claim sets is one on which an army can march there: not between the autumn mud and spring. It is brought forward to the end of the
// harvest when there is still time to get ready, and else put off to May.
// Whether an army can march and has summer enough before it, tenths: 10 points when the ground is dry and fourteen weeks are left to the autumn mud, 15 off in winter.
constexpr int kStands = 300;                                    // days from its last gain on, after which a war that stands still presses its government: a point for each twenty days, twenty at most. Ours
int summer(int day, const Months& m) {
    const calendar::Date d = calendar::dateOf(day);
    const int now = day - calendar::dayOf(d.year, 1, 1);
    if (now < m.thaw || now > m.mud) return -150;
    if (now < m.dry) return -150 + 250 * (now - m.thaw) / std::max(1, m.dry - m.thaw);
    return std::min(100, 250 * (m.mud - now) / 98 - 150);
}
constexpr int kSafe = 5, kLast = 7, kHarvest = 33, kSpring = 14;        // days after the ground has dried, and before the autumn mud, between which a day set for a claim is left as it is; the end of the harvest; and the day in spring to which it is put off. Ours
int campaigning(int today, int days, const Months& m) {
    const int due = today + days;
    if (days < 60) return due;
    const calendar::Date d = calendar::dateOf(due), now = calendar::dateOf(today);
    const int year = calendar::dayOf(d.year, 1, 1), at = due - year;
    if (at >= m.dry + kSafe && at < m.mud - kLast) return due;
    const int harvest = calendar::dayOf(now.year, 1, 1) + m.mud - kHarvest;        // of this year
    if (today < harvest && harvest - today >= days / 3) return harvest;
    return (at >= m.mud - kLast ? calendar::dayOf(d.year + 1, 1, 1) : year) + m.dry + kSpring;
}
constexpr int kDeed[4] = {0, 100, 250, 350};
constexpr int kLetDown = 180;                                   // days in which nobody believes the word of one who has just let somebody down. Ours
constexpr int kNewClaim = 730;                                  // days after an agreement in which another claim is a second one. Ours
constexpr int kDreads = 600;                                    // of a general war: from here on it calls a conference
enum Stand : uint8_t { Nothing, Protests, Covers, CallsUp, Mobilises, Fights };
uint8_t rung(int firm, bool force) { return firm >= kWar && force ? Fights : firm >= kGeneral ? Mobilises : firm >= kPartial ? CallsUp : firm >= kCover ? Covers : firm >= kProtest ? Protests : Nothing; }
template <class V> int find(const V& v, const std::string& id) { if (!id.empty()) for (size_t i = 0; i < v.size(); ++i) if (v[i].id == id) return int(i); return -1; }
}  // namespace

int less(int points) { return kLess[std::clamp(points, 0, 70)]; }
int Data::power(const std::string& id) const { return find(powers, id); }
int Data::question(const std::string& id) const { return find(questions, id); }
int Data::row(const std::string& id) const { return find(acts, id); }
int Data::offer(const std::string& id) const { return find(offers, id); }

// ---- Chance: what a government is like, drawn once for each world and once more for each crisis. Never by the day. -----------
uint32_t States::roll(int who, int purpose, int k) const {
    return uint32_t(mix(mix(seed_ * 0x9e3779b97f4a7c15ull + uint64_t(uint32_t(who)) * 977 + uint64_t(uint32_t(purpose)) * 0x100000001b3ull) ^ uint64_t(uint32_t(k)) * 0xd6e8feb86659fd93ull) >> 32);
}
int States::spread(int who, int purpose, int k, int size) const {
    int sum = -6138;                                            // twelve even draws make a bell; its width is 1024
    for (int i = 0; i < 12; ++i) sum += int(roll(who, purpose * 16 + i, k) >> 22);
    return size * sum / 1024;
}

// ---- What is so ------------------------------------------------------------------------------------------------------
bool States::holds(const Fact& f, const View& v) const {
    auto crisis = [&]() -> const Crisis& { return crises_[size_t(f.a)]; };
    auto side = [&]() -> const Side& { return v.side[f.a]; };
    switch (f.kind) {
    case Fact::Done: return done_[size_t(f.a)] >= 0;
    case Fact::Chosen: return chosen_[size_t(f.a)] >= 0;
    case Fact::Open: return crisis().stage >= Talks && crisis().stage < Settled;
    case Fact::Tried: return crisis().opened >= 0 && (crisis().stage < Talks || crisis().stage >= Settled);
    case Fact::Settled: return crisis().stage == Settled;
    case Fact::Held: return crisis().stage == Settled || crisis().stage == Taken || v.held.has(f.a);
    case Fact::Fought: return crisis().fought;
    case Fact::Dropped: return crisis().stage == Dropped;
    case Fact::War: return side().foes.has(f.b);
    case Fact::AtWar: return bool(side().foes);
    case Fact::Beaten: return side().beaten;
    case Fact::Losing: return side().beaten || (side().foes && (side().lost >= 333 || !side().capital));
    case Fact::Lost: return side().beaten || side().lost >= f.b * 10;
    case Fact::Broken: return broken_[f.a] != 0;
    case Fact::Word: return promised(f.a, f.b, -1) > 0;
    case Fact::Level: return int(side().level) >= f.b;
    case Fact::Short: return side().purse <= 3;
    case Fact::Season: { const int m = calendar::dateOf(v.day).month; return m >= f.a && m <= f.b; }
    case Fact::From: return v.day >= f.a;
    case Fact::Inside: for (size_t i = 0; i < data->rifts.size(); ++i) if (!data->rifts[i].over && (data->rifts[i].of == f.a || data->rifted(i) == f.a)) return true; return false;
    case Fact::Anew: return replaced_[f.a] >= 0 || successor(f.a) || std::any_of(data->done.begin(), data->done.end(), [&](auto& b) { return b.fact == "anew:" + data->powers[size_t(f.a)].id; });
    case Fact::Siege: return side().siege;
    case Fact::Exile: return side().beaten && side().away;
    case Fact::Bread: return side().bread < f.b;                // of whoever keeps no books nobody knows it: a hundred
    case Fact::Trains: return side().trains < f.b;
    case Fact::Petrol: return side().petrol < f.b;
    case Fact::Army: return side().day30 >= f.b * 10;
    case Fact::Wary: return alarm_[f.a][f.b % kPowers] >= f.b / kPowers * 10;
    case Fact::Stands: return v.stands[f.b].has(f.a);
    case Fact::Since: { const int d = done_[size_t(f.a)]; return d >= 0 && v.day - d >= 30 * f.b; }
    case Fact::Said: return f.b ? answered(f.a) + 1 == f.b : answered(f.a) >= 0;
    }
    return false;
}
bool States::holds(const Facts& l, const View& v) const {
    bool one = false;                                           // of those joined by |, one has to hold
    for (auto& f : l) { one |= holds(f, v) != f.no; if (f.either) continue; if (!one) return false; one = false; }
    return true;
}
int States::since(const std::string& fact) const {
    if (int r = data->row(fact); r >= 0) return done_[size_t(r)];
    if (int o = data->offer(fact); o >= 0) return chosen_[size_t(o)];
    return -1;
}

// ---- Judging somebody's move ---------------------------------------------------------------------------------------------
int States::seen(int by, int of) const {
    if (data->far(of) && !data->far(by)) return data->powers[size_t(of)].weight + last_.side[of].here;           // its army is not here: what its fleet, its money and its factories add, and those of its divisions that have come
    const int day30 = last_.seen[by][of] ? last_.seen[by][of] : last_.side[of].day30 * (by == of ? 100 : data->powers[size_t(by)].sees) / 100;
    return int(int64_t(day30) * (1000 - std::min<int>(900, last_.side[of].lost)) / 1000) + data->powers[size_t(of)].weight;
}
// Its own staff's sum: 15 for an equal, 10 more when he is twice as strong. `with`: who would fight on its side; half of them counts.
int States::fear(int by, int of, Bits with) const {
    int64_t theirs = seen(by, of), ours = seen(by, by), busy = 0;
    for (int p = 0; p < int(data->powers.size()); ++p) if (p != by) {
        if (with.has(p)) ours += seen(by, p) / 2;
        else if (last_.side[of].foes.has(p) && !last_.side[p].beaten) busy += seen(by, p) / 2;
    }
    return std::clamp(150 + log2of(std::max(theirs - busy, theirs * 4 / 10), ours), -50, 350);
}
int States::promised(int by, int to, int against) const {
    if (by != to && backed_[by] >= 0 && last_.day - backed_[by] < kLetDown) return 0;
    if (by != to && slow_[by] >= 0 && last_.day - slow_[by] < kLetDown) return pledged(by, to, against) * 3 / 4;
    return pledged(by, to, against);
}
// Whoever goes to war with France because Germany is at war with it stands beside Germany, whatever its word was worth a day before: Italy fought on in the summer of 1940 with "nobody else at war on our side", and guarded its border with Germany.
bool States::joined(int p, int with, int against) const {
    for (size_t r = 0; r < data->acts.size(); ++r) if (const Row& a = data->acts[r]; a.power == p && a.what == Row::Join && done_[r] >= 0 && std::find(a.about.begin(), a.about.end(), against) != a.about.end())
        for (auto& f : a.needs) if (f.kind == Fact::War && !f.no) for (int x : a.about) if ((f.a == with && f.b == x) || (f.b == with && f.a == x)) return true;       // at whose side: he fights one of those whom the row names. "war:IT-GB" in the row of 1941 makes no friend of Britain
    return false;
}
int States::pledged(int by, int to, int against) const {
    int most = wordAgainst_[by][to] < 0 || against < 0 || wordAgainst_[by][to] == against ? word_[by][to] : 0;
    if (released_[by].has(to)) return most;
    for (auto& p : data->promises) if (p.by == by && p.to == to && (p.against < 0 || against < 0 || p.against == against) && (p.needs < 0 || holds(data->conditions[size_t(p.needs)], last_))) most = std::max(most, p.size);
    return most;
}
int States::stake(int power, int question) const {
    const auto& k = data->questions[size_t(question)];
    int more = 0;
    for (auto& w : stakes_) if (w.of == power && w.what == question) more += w.size;
    return std::max(0, (k.stake[power] ? k.stake[power] * 10 : k.target == power ? 500 : 0) + more * 10);
}
int States::trouble(int p) const {
    int sum = 0;
    for (auto& t : data->troubles) if (t.power == p && last_.day >= t.from && last_.day < t.until && holds(t.needs, last_)) sum += t.size * 10;
    return sum + (last_.side[p].purse <= 1 ? 30 : 0);
}
Sum States::sum(int p, int q, const Crisis& c, int deed, const uint8_t* stands, bool quiet) const {
    const Question& k = data->questions[size_t(q)];
    const Power& me = data->powers[size_t(p)];
    const int by = c.claimant >= 0 ? c.claimant : k.claimant;
    Sum s;
    if (by < 0 || by == p) return s;
    s.will = will_[p] - (p == k.target ? 0 : (me.will - me.abroad) * 10), s.stake = stake(p, q), s.alarm = alarm_[p][by], s.deed = kDeed[deed];
    // Its word. Who is asked himself stands on what others have promised him: half of it, and no more than an alliance.
    // Friends who are losing a war themselves, or have lost it, help nobody; who is busy with another war helps half.
    if (p == k.target) { for (int a : me.leans) if (const Side& f = last_.side[a]; !f.beaten && !(f.foes && (f.lost >= 333 || !f.capital))) s.word += promised(a, p, by) * (f.foes & ~bit(by) ? 3 : 5); s.word = std::min(s.word, 200); }
    else if (k.target >= 0) s.word = promised(p, k.target, by) * 10;
    else s.word = k.word[p] * 10;                               // nobody lives there: what it has signed
    for (auto& w : data->promises) if (w.size < 0 && w.by == p && w.to == by && (w.needs < 0 || holds(data->conditions[size_t(w.needs)], last_))) s.word += w.size * 10;        // it has bound itself to keep out of what he does
    // The power it looks to. Who has promised nothing and has little at stake is not bound by another's courage, until that one fights.
    Bits with;
    int best = -999;
    bool backed = false;
    for (int a : me.leans) if (!last_.side[a].beaten && a != by) {
        if (last_.side[a].foes.has(by)) best = std::max(best, 250), with |= bit(a), backed = true;
        else if (p == k.target || s.word > 0 || s.stake >= 200) {        // nobody believes in the other's courage before he has seen it; and against force only one who fights is company
            const int enough = deed >= 2 ? Fights : Mobilises;
            best = std::max(best, stands[a] >= enough ? 150 : stands[a] >= enough - 1 ? 0 : -150);
            if (stands[a] >= enough) with |= bit(a), backed = true;
        }
    }
    s.company = best == -999 ? 0 : best;
    if (std::find(me.leans.begin(), me.leans.end(), by) != me.leans.end()) s.company = -300;      // it is its own friend who does this
    if (p == k.target && c.pressed && !backed) s.company = -250;
    if (k.target >= 0 && p != k.target && (k.form != Question::Demand || c.stage == Agreed) && deed <= 1 && s.company < 250 && !last_.side[k.target].foes.has(by)) s.company = std::min(s.company, -150);      // the victim has given in: nobody asks for help
    s.fear = fear(p, by, with);
    s.trouble = trouble(p);
    for (int o = 0; o < int(data->powers.size()); ++o) if (last_.side[p].foes.has(o) && o != by && !last_.side[o].beaten) s.trouble += data->far(o) && !data->far(p) ? data->powers[size_t(o)].weight >= 200 ? 100 : 0 : last_.side[o].day30 * 2 >= last_.side[p].day30 ? 200 : 100;        // another war; over an ocean only with a great power
    if (k.target >= 0 && p != k.target && warned(p, by, k.target)) s.word += 80;        // it has said so before everybody
    for (auto& t : treaties_) if (t.kind == 0 && ((t.a == p && t.b == by) || (t.a == by && t.b == p)) && p != k.target && !(k.target >= 0 && promised(p, k.target, by) >= 12)) s.word -= 60;       // and signed not to attack him; but a word given to the one he goes for stands above that
    if (!quiet) s.temper = spread(p, 1, 0, 70) + spread(p, 2, q * 4096 + (c.opened & 4095), 40);
    return s;
}
Sum States::sum(int p, int q) const { const Crisis& c = crises_[size_t(q)]; return sum(p, q, c, c.deed, c.first, false); }

// Twice: first everybody by what he has seen the others do so far, then by what they would do on that. `first` keeps the one for the sums.
void States::judge(int q, const Crisis& c, int deed, bool quiet, uint8_t* first, uint8_t* stands, int* firm) const {
    for (int pass = 0; pass < 2; ++pass) for (int p = 0; p < int(data->powers.size()); ++p) {
        const bool asked = p != c.claimant && !last_.side[p].beaten && stake(p, q) > 0;
        const int f = !asked ? 0 : p == player && p == data->questions[size_t(q)].target && (c.mine & 7) >= 4 ? (c.mine & 7) == 4 ? kFight : 0 : sum(p, q, c, deed, pass ? first : c.stand, quiet).firm();       // what he has answered himself is no guess
        (pass ? stands : first)[p] = !asked ? uint8_t(Nothing) : last_.side[p].foes.has(c.claimant) ? uint8_t(Fights) : p == player && (c.mine & 7) == 3 ? std::min<uint8_t>(Protests, rung(f, deed >= 2)) : p == player && c.limit ? std::min<uint8_t>(uint8_t(c.limit - 1), rung(f, deed >= 2)) : rung(f, deed >= 2);
        // Over an ocean nobody goes to a war of others for what he has at stake there: only for a word he has given, or when it has come to him.
        if (asked && c.claimant >= 0 && (data->far(p) != data->far(c.claimant) || (data->far(p) && colony(q))) && p != data->questions[size_t(q)].target && !last_.side[p].foes.has(c.claimant) && !vouched(p, q, c.claimant)) (pass ? stands : first)[p] = std::min<uint8_t>((pass ? stands : first)[p], Protests);
        if (!treaties_.empty() && c.claimant >= 0 && p != data->questions[size_t(q)].target && atPeace(p, c.claimant)) (pass ? stands : first)[p] = std::min<uint8_t>((pass ? stands : first)[p], Protests);
        if (p == player && asked && (pass ? stands : first)[p] < c.floor) (pass ? stands : first)[p] = c.floor;
        if (pass && firm) firm[p] = f;
    }
}
// Everything about it that can be seen from outside. While this does not change, nobody changes his mind.
uint32_t States::news(int q) const {
    const Crisis& c = crises_[size_t(q)];
    const int t = data->questions[size_t(q)].target;
    uint64_t h = mix(uint64_t(c.deed) + 16 * uint64_t(c.pressed) + 256 * uint64_t(c.warned) + 4096 * uint64_t(c.host + 1) + 1);
    for (int p = 0; p < int(data->powers.size()); ++p) if (stake(p, q) > 0 || p == c.claimant)
        h = mix(h * 31 + uint64_t(last_.side[p].level) + 8 * last_.side[p].foes.folded() + (uint64_t(t >= 0 ? promised(p, t, c.claimant) : 0) << 40) + (uint64_t(last_.side[p].beaten) << 48));
    return uint32_t(h) | 1;
}

// ---- The claimant's side -------------------------------------------------------------------------------------------------
int States::expected(int p, int q, int deed, bool pressed, const View& v) {
    last_ = v;
    Crisis c = crises_[size_t(q)];
    c.claimant = int8_t(data->questions[size_t(q)].claimant), c.pressed = pressed, c.stage = data->questions[size_t(q)].form == Question::Demand ? Talks : Marched;
    std::fill(std::begin(c.stand), std::end(c.stand), uint8_t(Nothing));
    uint8_t first[kPowers] = {}, stands[kPowers] = {};
    int firm[kPowers] = {};
    judge(q, c, deed, true, first, stands, firm);
    return firm[p];
}
// What is to be expected if he went at it now: where the target will not fight, the others see a march and no war.
void States::expect(int q, const Crisis& c, bool asking, uint8_t* first, uint8_t* stands, int* firms) const {
    const int t = data->questions[size_t(q)].target;
    if (asking && data->questions[size_t(q)].form == Question::Demand) { judge(q, c, 0, true, first, stands, firms); return; }        // a demand is not a war yet
    if (t >= 0) judge(q, c, 2, true, first, stands, firms);
    if (t < 0 || firms[t] < kFight) { const int was = t < 0 ? 0 : firms[t]; judge(q, c, std::max<int>(1, c.deed == 2 ? 1 : c.deed), true, first, stands, firms); if (t >= 0) firms[t] = was; }
}
// The strongest of those who would come in if he went at it now, as his diplomats report them: nobody's temper is known beforehand, but
// who has called up is seen.
int States::risk(int by, int q, bool asking) const {
    const Crisis& now = crises_[size_t(q)];
    const bool on = now.claimant == by && now.stage >= Talks && now.stage < Settled;
    Crisis c = now;
    c.claimant = int8_t(by), c.pressed = 0;
    if (!on) std::fill(std::begin(c.stand), std::end(c.stand), uint8_t(Nothing));
    uint8_t first[kPowers] = {}, stands[kPowers] = {};
    int firms[kPowers] = {};
    expect(q, c, asking, first, stands, firms);
    int worst = 0;
    for (int p = 0; p < int(data->powers.size()); ++p) if (p != by && p != data->questions[size_t(q)].target && counts(by, p) && stake(p, q) > 0 && !last_.side[p].beaten && !last_.side[p].foes.has(by)) {
        if (p == player && on && now.limit == 2) continue;      // it has said that it stays out of it
        int firm = firms[p];
        if (const int t = data->questions[size_t(q)].target; t >= 0 && warned(p, by, t)) firm = std::max(firm, (last_.side[p].level >= Level::Partial ? kWar + 50 : kGeneral + 50) - 70 * hollow_[p]);       // it has said what it will do. How much that counts hangs on whether men stand behind it, and on what it did after the last one
        if (on && now.stand[p] >= CallsUp) firm = std::max(firm, now.stand[p] >= Mobilises ? kWar + 50 : kWar - 50);
        const int64_t weight = std::min<int64_t>(1000, int64_t(seen(by, p)) * 1000 / std::max(1, seen(by, by)));
        worst = std::max(worst, int(std::clamp(firm - 500, 0, 400) * weight / 1000));
    }
    return worst;
}
// Every warning that did not come true makes the next one count a fifth less. Hitler in August 1939: "I saw them at Munich."
int States::heeds(int by, int risk) const {
    risk = risk * data->powers[size_t(by)].bold / 10;
    for (auto& c : crises_) if (c.claimant == by && !c.fought && (c.stage == Settled || c.stage == Taken)) risk = risk * 4 / 5;
    return risk;
}
bool States::vouched(int p, int q, int by) const { const int t = data->questions[size_t(q)].target; return t >= 0 && p != t && promised(p, t, by) >= 12; }
// What he would need against what he has: the defender and a third, and for his other borders as much as half of those it concerns; a quarter of those he fights
// already, since the troops against them stand there. But an attack that is made to get at somebody it is at war with, through a neutral country, meets him whole.
int States::unready(int by, int q, Bits whole) const {
    const int t = data->questions[size_t(q)].target;
    if (t < 0) return 0;
    int64_t need = int64_t(seen(by, t)) * 13 / 10;
    for (int p = 0; p < int(data->powers.size()); ++p) if (p != by && p != t && !last_.side[p].beaten && counts(by, p)) need += int64_t(seen(by, p)) * (whole.has(p) ? 40 : last_.side[by].foes.has(p) ? 10 : std::min(20, stake(p, q) / 10)) / 40;
    return std::clamp(log2of(need, int64_t(last_.side[by].day30) * (1000 - std::min<int>(900, last_.side[by].lost)) / 1000), 0, 300);
}
int States::nerve(int q, bool offered) const {
    const Crisis& c = crises_[size_t(q)];
    const int by = c.claimant;
    return will_[by] + (offered ? 0 : data->questions[size_t(q)].want * 10) + spread(by, 1, 0, 70) + spread(by, 3, q * 4096 + (c.opened & 4095), 60) - heeds(by, risk(by, q, false)) - unready(by, q);
}

// ---- What an event does to the others -----------------------------------------------------------------------------------------
void States::event(const std::string& id, int about) {
    Bits had;
    for (int pass = 0; pass < 2; ++pass) for (auto& s : data->shifts) if (s.event == id && (s.power >= 0) == (pass == 0)) for (int p = 0; p < int(data->powers.size()); ++p) {
        if (s.power >= 0 ? s.power != p : (had.has(p) || p == about)) continue;
        if (!pass) had |= bit(p);
        const int of = s.about >= 0 ? s.about : about;
        const bool away = s.power < 0 && data->far(p);          // what everybody is alarmed at weighs a third as much over an ocean
        if (of >= 0 && of != p) alarm_[p][of] = int16_t(std::min(800, alarm_[p][of] + s.alarm * 10 / (away && !data->far(of) ? 3 : 1)));
        if (!away) will_[p] = int16_t(will_[p] + s.will * 10), dread_[p] = int16_t(std::max(0, dread_[p] + s.dread * 10));
    }
}
// A title inside a sentence.
static std::string low(std::string t) { if (t.rfind("The ", 0) == 0 || t.rfind("Bases ", 0) == 0 || t.rfind("A ", 0) == 0) t[0] = char(t[0] - 'A' + 'a'); return t; }
// "the Soviet Union" in a sentence, "The Soviet Union" where it begins.
std::string States::the(int p) const {
    const std::string& n = data->powers[size_t(p)].name;
    return n == "Soviet Union" || n == "United Kingdom" || n == "Netherlands" || n == "United States" || n == "Philippines" || n == "Dominican Republic" ? "the " + n : n;
}
std::string States::The(int p) const { std::string t = the(p); t[0] = char(std::toupper(static_cast<unsigned char>(t[0]))); return t; }
std::string States::does(int p, const std::string& rest) const { return p == player ? "We" + phrase::ours(rest) : The(p) + rest; }
std::string States::told(const std::string& text) const {
    if (player < 0) return text;
    std::string t = phrase::toUs(text, the(player));
    return data->powers[size_t(player)].id != "GB" ? t : phrase::toUs(t, "Britain");
}
void States::act(What w, int by, int about, int q, int r, std::string text, int due) {
    Act a;
    a.day = last_.day, a.by = int8_t(by), a.about = int8_t(about), a.what = w, a.question = int16_t(q), a.row = int16_t(r), a.due = due, a.text = std::move(text);
    out_.push_back(std::move(a));
}
void States::war(int by, int against, int q, const std::string& text) {
    if (by < 0 || against < 0 || last_.side[by].foes.has(against) || last_.side[by].beaten || last_.side[against].beaten) return;
    last_.side[by].foes |= bit(against), last_.side[against].foes |= bit(by);
    act(What::War, by, against, q, -1, text);
}

// ---- A crisis, day by day. One mechanism for all of them. --------------------------------------------------------------------------
void States::open(int q, int by, int r) {
    const Question& k = data->questions[size_t(q)];
    Crisis& c = crises_[size_t(q)];
    if ((c.stage >= Talks && c.stage <= Taken) || (k.target >= 0 && last_.side[k.target].beaten && !(data->far(by) && !data->far(k.target) && k.form != Question::Attack))) return;           // a colony whose master is beaten is still there
    const uint8_t fought = c.fought;
    c = Crisis{}, c.fought = fought, c.claimant = int8_t(by), c.opened = c.moved = last_.day, c.pressed = k.target >= 0 && alone_.has(k.target);
    if (k.form == Question::Demand && signed_[by] >= 0 && last_.day - signed_[by] < kNewClaim) event("newclaim:" + data->powers[size_t(by)].id, by);
    const std::string who = The(by);
    if (k.form == Question::Demand) {
        c.stage = Talks, c.due = campaigning(last_.day, k.days, k.target >= 0 ? months[size_t(k.target)] : Months{});
        event("demand:" + k.id, by);
        act(What::Demand, by, k.target, q, r, does(by, " makes a demand") + (k.target >= 0 ? " on " + us(k.target) : "") + ": " + low(k.title), c.due);
        return;
    }
    c.stage = Marched, c.deed = 1, c.due = last_.day + 12;
    act(What::March, by, k.target, q, r, k.form == Question::March ? does(by, " marches into ") + low(k.title) : does(by, " attacks ") + us(k.target), c.due);
    go(q);                                                      // whoever is walked over answers at once
}
void States::yield(int q) {
    const Question& k = data->questions[size_t(q)];
    Crisis& c = crises_[size_t(q)];
    c.stage = Settled, c.moved = last_.day;
    if (k.signs) signed_[c.claimant] = last_.day;
    if (k.target >= 0) for (int p = 0; p < int(data->powers.size()); ++p) if (p != c.claimant && c.stand[p] < Mobilises && vouched(p, q, c.claimant)) backed_[p] = last_.day, released_[p] |= bit(k.target), word_[p][k.target] = 0;       // it had promised more: an alliance that was not kept is none
    act(What::Settle, c.claimant, k.target, q, -1, (c.claimant == player ? "We get what we demanded " : The(c.claimant) + " gets what it demanded ") + (c.fought ? "in the peace treaty" : c.host >= 0 ? "from the conference" : "without a fight") + ": " + low(k.title));
    event((c.fought ? "fought:" : "settled:") + k.id, c.claimant), event("held:" + k.id, c.claimant);
}
void States::taken(int q) {
    const Question& k = data->questions[size_t(q)];
    Crisis& c = crises_[size_t(q)];
    c.stage = Taken, c.moved = last_.day;
    act(What::Settle, c.claimant, k.target, q, -1, does(c.claimant, k.form == Question::Demand ? c.claimant == player ? " have taken what we demanded: " : " has taken what it demanded: " : c.fought ? " has conquered " : " has occupied ") + low(k.title));
    event((c.fought ? "fought:" : "march:") + k.id, c.claimant), event("held:" + k.id, c.claimant);
    // An agreement over the same country, with other powers' names under it, is worth nothing now.
    for (size_t o = 0; o < crises_.size(); ++o) if (int(o) != q && k.target >= 0 && data->questions[o].target == k.target && data->questions[o].signs && crises_[o].stage == Settled && crises_[o].claimant == c.claimant && signed_[c.claimant] >= 0) {
        ++broken_[c.claimant], signed_[c.claimant] = -1;
        event("broken:" + data->powers[size_t(c.claimant)].id, c.claimant);
        break;
    }
}
// What the others see has changed: they judge again, and what they do is seen in its turn.
void States::look(int q) {
    Crisis& c = crises_[size_t(q)];
    const int by = c.claimant, n = int(data->powers.size());
    if (player >= 0 && by != player && data->questions[size_t(q)].target != player && c.stage >= Talks && c.stage < Fighting && !last_.side[player].foes && data->powers[size_t(player)].id != "DE") {
        // Germany's papers stay what they were: this was never asked in its name.
        const auto& k = data->questions[size_t(q)];
        if (!c.brief && (stake(player, q) >= 120 || vouched(player, q, by) || (k.target < 0 && k.word[player] > 0))) c.brief = 1;
        if (c.brief == 1 && (last_.day >= c.opened + 3 || c.rise)) c.brief = 2;
    }
    if (c.rise && last_.day >= c.riseDue) c.did[player] = c.rise, act(c.rise >= Mobilises ? What::General : What::Partial, player, by, q, -1, says(player, q)), c.rise = 0;
    const uint32_t now = news(q);
    if (now == c.news) return;
    c.news = now;
    uint8_t stands[kPowers] = {};
    judge(q, c, c.deed, false, c.first, stands, nullptr);
    std::copy(std::begin(stands), std::end(stands), c.stand);
    // It does no more than answers what it sees: reservists against reservists, the whole army when a day is named or troops march.
    const uint8_t most = c.deed ? Fights : last_.side[by].level >= Level::Partial ? CallsUp : Covers;
    static constexpr What what[] = {What::Protest, What::Protest, What::Cover, What::Partial, What::General, What::General};
    std::vector<Speech> said;                                   // of this morning: whoever does the same for the same reason does it "as well"
    auto tell = [&](int p) {
        const Speech t = speech(p, q, sum(p, q), c);
        const auto like = std::find_if(said.begin(), said.end(), [&](const Speech& o) { return o.does == t.does; });
        const bool same = like != said.end() && like->why == t.why;
        said.push_back(t);
        return same ? (p == player ? "We" + phrase::ours(t.does) : The(p) + t.does) + " as well." : words(p, t);
    };
    for (int p = 0; p < n; ++p) if (const uint8_t does = std::min(c.stand[p], most); does > c.did[p]) {
        // Calling men up is his to sign, as long as nobody shoots yet and they are not under arms already.
        if (does > Protests && data->far(p) != data->far(by) && !last_.side[p].foes.has(by)) continue;      // over an ocean nobody mans a border
        // For a country that is beaten, or that it is at war with itself, nobody mans a border either: Moscow did, for Danzig, two weeks after its own armies had marched into Poland.
        if (const int t = data->questions[size_t(q)].target; does > Protests && t >= 0 && t != p && ((c.fought && last_.side[t].beaten) || last_.side[p].foes.has(t)) && !last_.side[p].foes.has(by)) continue;
        if (p == player && does >= CallsUp && c.stage < Fighting && !last_.side[p].foes) {
            if (int(last_.side[p].level) >= (does >= Mobilises ? int(Level::General) : int(Level::Partial))) c.did[p] = does;
            else if (c.rise < std::min<uint8_t>(does, Mobilises)) c.rise = std::min<uint8_t>(does, Mobilises), c.riseDue = last_.day + 2;
            continue;
        }
        c.did[p] = does;
        if (p == player && summoned(q)) continue;               // what we say to a demand on ourselves lies on his desk as well
        if (p == player && does >= Fights) continue;            // whether we fight lies on his desk this morning: nobody tells the world before he has signed
        if (!last_.side[p].foes.has(by) && (!last_.side[p].foes || does <= Covers)) act(what[does], p, by, q, -1, tell(p));       // who is at war has called up already
    }
}
bool States::fights(int q, int deed) {                          // would the target, if this were done to it now?
    Crisis& c = crises_[size_t(q)];
    const int t = data->questions[size_t(q)].target;
    if (t < 0) return false;
    uint8_t first[kPowers] = {}, stands[kPowers] = {};
    int firm[kPowers] = {};
    judge(q, c, deed, false, first, stands, firm);
    std::copy(std::begin(first), std::end(first), c.first);
    return firm[t] >= kFight;
}
bool States::prevails(int q) const {
    const int by = crises_[size_t(q)].claimant, t = data->questions[size_t(q)].target;
    int64_t theirs = last_.side[t].beaten ? 0 : seen(by, t);
    for (int p = 0; p < int(data->powers.size()); ++p) if (p != by && p != t && !last_.side[p].beaten && (stake(p, q) >= 200 || vouched(p, q, by))) theirs += seen(by, p) / 2;
    // What the fighting there has shown weighs a little: a fifth more or less at most. Ours
    if (const auto b = last_.bled.find(q); b != last_.bled.end()) theirs += theirs * std::clamp(b->second, -100, 100) / 500;
    return int64_t(seen(by, by)) * std::min(20, data->questions[size_t(q)].want) / 100 > theirs;         // nobody throws in more of his army than the thing is worth to him; a fifth at most
}
void States::strike(int q, int deed) {                          // force, with or without a fight. Where nobody resists the others see a march, not a war
    Crisis& c = crises_[size_t(q)];
    const Question& k_ = data->questions[size_t(q)];
    const int t = k_.target, by = c.claimant;
    if (skirmish(q)) {
        c.moved = last_.day, c.deed = uint8_t(deed), c.stage = Marched, c.called = 1, c.warned = 2, c.due = last_.day + 20 + int(roll(by, 12, q * 4096 + (c.opened & 4095)) % 90);
        if (k_.form == Question::Demand) act(What::March, by, t, q, -1, does(by, " sends its troops in: ") + low(k_.title));
        look(q);
        return;
    }
    const bool war_ = fights(q, deed) || (t >= 0 && last_.side[t].foes);        // a country at war already is not asked again
    c.moved = last_.day, c.deed = uint8_t(war_ ? deed : 1);
    if (war_) c.limit = c.rise = 0;                             // now there is shooting, and he is asked anew
    if (war_) c.stage = Fighting, c.fought = 1, war(by, t, q, The(by) + " attacks " + us(t) + (k_.form == Question::Demand ? over(q) : ""));
    else act(What::Yield, t, by, q, -1, does(t, " does not resist") + (t == player && c.mine == 5 ? std::string() : because(t, q))), c.stage = Marched, c.due = last_.day + 12;
    look(q);
}
// It is over: everybody who called his men up for it sends them home, unless he is at war.
void States::home(int q) {
    const Question& k = data->questions[size_t(q)];
    const Crisis& c = crises_[size_t(q)];
    for (int p = 0; p < int(data->powers.size()); ++p) if (c.did[p] >= Covers && !last_.side[p].foes && !(p == k.target && c.stage == Taken)) act(What::StandDown, p, c.claimant, q, -1, does(p, " sends its reservists home"));
    if (!last_.side[c.claimant].foes && (c.called || k.form != Question::Demand)) act(What::StandDown, c.claimant, k.target, q, -1, does(c.claimant, " sends its reservists home"));
}
// The one way in which a claim is let go, whether the staff thinks better of it or the player does. The alarm stays, and grows a little; the claim comes back after some months.
void States::callOff(int q) {
    const Question& k = data->questions[size_t(q)];
    Crisis& c = crises_[size_t(q)];
    const int by = c.claimant;
    for (int p = 0; p < int(data->powers.size()); ++p) if (p != by && stake(p, q) > 0) alarm_[p][by] = int16_t(alarm_[p][by] + 20);
    act(What::CallOff, by, k.target, q, -1, does(by, k.form == Question::March ? " withdraws its troops from " : " drops its claim for now: ") + low(k.title));
    home(q);
    c.stage = Dropped, c.moved = last_.day, c.from = last_.day + 120 + int(roll(by, 9, q * 4096 + (c.opened & 4095)) % 150);
}
void States::go(int q) {
    const Question& k = data->questions[size_t(q)];
    Crisis& c = crises_[size_t(q)];
    const int by = c.claimant, t = k.target, today = last_.day, n = int(data->powers.size());
    auto name = [&](int p) { return The(p); };
    auto home = [&] { this->home(q); };
    auto rest = [&](int days) { home(), c.stage = Dropped, c.moved = today, c.from = today + days; };
    auto callOff = [&] { this->callOff(q); };
    auto look = [&] { this->look(q); if (player >= 0 && player != by && player != t) mine(q); };
    auto fights = [&](int deed) { return this->fights(q, deed); };
    auto strike = [&](int deed) { this->strike(q, deed); };
    const bool answered = t >= 0 && t == player && (c.mine & 7) >= 4;
    auto why = [&] { return answered ? std::string() : because(t, q); };        // of what he has signed himself he knows the reasons
    if (c.stage >= Talks && c.stage < Settled && last_.side[by].beaten) { rest(9999); return; }
    switch (c.stage) {
    case Talks: {
        if (last_.side[t].beaten && !colony(q)) { rest(9999); return; }
        const int left = c.due - today;
        if (k.days > 10 && c.called < 1 && left <= k.days / 3 + 4) c.called = 1, act(What::Partial, by, t, q, -1, does(by, " calls up reservists, for exercises, it says"), c.due);
        if (k.days > 10 && c.called < 2 && left <= 6) c.called = 2, act(What::General, by, t, q, -1, does(by, " mobilises"), c.due);
        if (left <= 10 && !c.deed) c.deed = 1;
        look();
        const bool late = (answered && !c.warned) || left <= std::max(1, k.days / 2);
        if (late && !fights(c.deed)) { act(What::Yield, t, by, q, -1, does(t, " gives way") + why()), c.stage = Agreed, c.moved = today; if (t == player) c.mine = 0; return; }
        if (late && !c.warned) c.warned = 1, act(What::Refuse, t, by, q, -1, does(t, " refuses") + why());
        // Somebody who dreads a general war sees two others make ready for it, and offers his table.
        // Beyond Europe there is no such table: Geneva had talked about Manchuria for two years, and Japan had walked out.
        if (c.host < 0 && c.warned && !data->far(by) && left <= std::max(8, k.days / 4)) for (int p = 0; p < n; ++p) {
            if (p == by || p == t || data->far(p) || dread_[p] < kDreads || last_.side[p].foes || stake(p, q) == 0 || (c.stand[p] >= Mobilises && !(p == player && c.table == 3))) { if (p == player && c.table == 1) c.table = 0; continue; }      // who has mobilised offers no table by himself; but what the player has signed is sent
            if (p == player && c.table != 3) {                  // his to offer
                if (c.table == 2) continue;
                if (!c.table && left > 2) { c.table = 1, c.tableDue = today + 2; return; }
                if (c.table == 1 && today < c.tableDue) return;
            }
            if (t == player) c.mine = 0;                        // the terms are others now, and he is asked again
            c.host = int8_t(p), c.order = 0, c.stage = Conference, c.moved = today, c.deed = 0, c.pressed = !data->powers[size_t(t)].leans.empty();
            for (int a : data->powers[size_t(t)].leans) c.pressed &= c.stand[a] < Mobilises;       // do those it leans on stand by it?
            act(What::Confer, p, by, q, -1, does(p, " invites the powers to a conference about ") + low(k.title));
            return;
        }
        if (left > 0) return;
        if (chosen(q, Choice::Day, nerve(q, false) >= kFight) && (!colony(q) || last_.side[t].beaten)) strike(2); else callOff();      // nobody goes to war with a great power over a demand on its colony
        return;
    }
    case Conference:
        look();
        if (today - c.moved < 5 && !answered) return;
        if (!fights(c.deed)) act(What::Yield, t, by, q, -1, does(t, " accepts the terms of the conference") + why()), c.stage = Agreed, c.mine = t == player ? 0 : c.mine;
        else act(What::Refuse, t, by, q, -1, does(t, " rejects the terms of the conference") + why()), c.stage = Talks, c.due = std::max(c.due, today + 5);
        c.moved = today;
        return;
    case Agreed:
        look();
        if (today - c.moved < 2) return;
        if (c.host >= 0 && chosen(q, Choice::Offer, nerve(q, true) >= kFight)) strike(3); else yield(q), home();       // a conference gives less than he asked for
        return;
    case Marched:
        if (skirmish(q) && c.called) {
            look();
            // Whoever loses men for nothing gives way sooner: by a fifth of the days that were left at most. Ours
            const auto b = last_.bled.find(q);
            const int sooner = b == last_.bled.end() ? 0 : (c.due - c.moved) * std::clamp(b->second, 0, 100) / 500;
            if (today < c.due - sooner) return;
            if (prevails(q)) { taken(q), home(); return; }
            act(What::CallOff, by, t, q, -1, does(by, by == player ? " are beaten back: " : " is beaten back: ") + low(k.title)), home();
            c.stage = Dropped, c.moved = today, c.from = today + 270 + int(roll(by, 13, q * 4096 + (c.opened & 4095)) % 200);
            return;
        }
        if (t >= 0 && !c.called && (today == c.opened || (t == player && today == c.opened + 1))) {
            if (t == player && today == c.opened && !last_.side[t].foes && !fights(2)) { look(); return; }         // his government would let them walk in: he has until tomorrow
            c.called = 1, strike(2);
            return;
        }
        look();
        // Somebody has mobilised and named a day. Back, or on?
        for (int p = 0; p < n && !c.warned; ++p) if (p != t && data->far(p) == data->far(by) && (p == player ? c.did[p] : c.stand[p]) >= Mobilises && !last_.side[p].foes.has(by)) {        // of the player's state what it has done, not what it is ready for: he may still say no
            c.warned = 1, c.due = today + 4, c.moved = today;
            act(What::Refuse, p, by, q, -1, does(p, " demands that ") + (by == player ? "we withdraw our troops" : the(by) + " withdraw its troops"), c.due);
        }
        if (today < c.due) return;
        if (c.warned == 1) {
            if (!chosen(q, Choice::Back, nerve(q, false) >= kFight)) { callOff(); return; }
            c.warned = 2, c.deed = uint8_t(std::min(3, c.deed + 1)), c.due = today + 6, look();          // he ignores the day
        }
        for (int p = 0; p < n; ++p) if (p != by && p != player && c.stand[p] == Fights && !last_.side[p].foes.has(by)) c.fought = 1, war(p, by, q, name(p) + " declares war on " + us(by) + because(p, q));
        if (c.fought) { c.stage = Fighting, c.moved = today; return; }
        if (today >= c.due) taken(q), home();
        return;
    case Fighting: {
        look();
        const int gone = today - c.moved;
        if (gone >= 2) for (int p = 0; p < n; ++p) if (p != by && p != t && p != player && c.stand[p] == Fights && !last_.side[p].foes.has(by)) war(p, by, q, name(p) + " declares war on " + us(by) + because(p, q));
        if (gone == 10) for (int p = 0; p < n; ++p) if (p != by && vouched(p, q, by) && !last_.side[p].foes.has(by) && !(p == player && (c.mine & 7) == 1)) backed_[p] = today;
        if ((t >= 0 && last_.side[t].beaten) || last_.held.has(q)) taken(q);
        else if ((t >= 0 && !last_.side[by].foes.has(t) && gone > 2)) event("fought:" + k.id, by), c.stage = Dropped, c.moved = today, c.from = today + 365;       // peace without it
        return;
    }
    default: return;
    }
}

// ---- Acts of its own -------------------------------------------------------------------------------------------------------------------
int States::chance(int urge) const { return between(kWeekly, urge); }
Urge States::urge(int r) const {
    const Row& a = data->acts[size_t(r)];
    const Side& me = last_.side[a.power];
    const int n = int(data->powers.size());
    Urge u;
    u.aim = a.aim * 10;
    for (auto& w : urges_) if (w.what == r) u.aim += w.size * 10;
    const Outlook& o = last_.outlook[a.power];
    bool open_ = false;                                         // an offensive its staff has weighed
    if (a.what == Row::Claim) {
        const int q = a.about[0], t = data->questions[size_t(q)].target;
        // Its want: the thing itself, half as strong when it is only reasoned about; what it has claimed aloud before; currency running out; and the others catching up.
        u.want = data->questions[size_t(q)].want * 5 + (crises_[size_t(q)].stage == Dropped ? 80 : 0) + std::clamp((8 - int(me.purse)) * 12, 0, 80);
        int catching = 0;
        bool alone = t >= 0;
        for (int p = 0; p < n; ++p) if (p != a.power && !last_.side[p].beaten && counts(a.power, p)) {
            if (data->powers[size_t(p)].weight + last_.side[p].day30 > me.day30 / 2) catching = std::max(catching, pace(p) - 100);
            alone &= p == t || !vouched(p, q, a.power);
        }
        u.want += std::clamp(catching * 3, 0, 80);
        const int last = gained(a.power);                       // and impatience, which grows from one gain to the next
        u.want += std::min(100, data->powers[size_t(a.power)].haste * 10 * (last_.day - last) / 365);
        u.chance = (alone ? 40 : 0) + (t >= 0 && last_.side[t].foes ? std::min(400, last_.side[t].lost * 6 / 10 + (last_.side[t].capital ? 0 : 60)) : 0);
        u.fear = heeds(a.power, risk(a.power, q, true));
        Bits whole;                                         // the war without which nobody would do this
        for (auto& f : a.needs) if (f.kind == Fact::War && !f.no) for (int p : {int(f.a), int(f.b)}) if (p >= 0 && p != a.power && (f.a == a.power || f.b == a.power)) whole |= bit(p);
        u.unready = unready(a.power, q, whole);
        if (o.foe >= 0 && whole.has(o.foe)) {
            // Against somebody it is at war with there is no calendar but the seasons. What counts is what its staff says: the odds that way, and that the other way is not better;
            // the state of its own divisions; the summer that is left; and whether the odds will be better or worse in five months.
            const int odds = o.around, other = o.through;
            open_ = true;
            u.chance = std::clamp(2 * odds, -400, 200) - (other > odds ? 400 : 0), u.unready = std::clamp(1000 - int(o.ready), 0, 1000) / 2, u.time = -std::clamp(int(o.time), -80, 80), u.ground = summer(last_.day, months[size_t(o.foe)]);
            u.time += pressure(last);
        }
        // One thing at a time. But who has taken a neutral country only to get at his enemy is not held back by it when he goes at that enemy, as he is not while it
        // still fights: whoever took Norway in April could go west in May.
        for (size_t o = 0; o < crises_.size(); ++o) if (const Crisis& c = crises_[o]; c.claimant == a.power && std::find(a.about.begin(), a.about.end(), int(o)) == a.about.end()) {
            if (c.stage >= Talks && c.stage < Settled && c.stage != Fighting) u.burden = std::max(u.burden, 250);
            else if (c.moved >= 0 && c.stage >= Settled && !(whole && data->attack(int(o)))) u.burden = std::max(u.burden, 200 * std::max(0, 90 - (last_.day - c.moved)) / 90);
        }
        const bool war = std::any_of(a.needs.begin(), a.needs.end(), [](const Fact& f) { return f.kind == Fact::War || f.kind == Fact::AtWar || f.kind == Fact::Beaten || f.kind == Fact::Losing; });
        if (me.foes && !war) u.burden += 250;
        // Can we? An open attack, and any claim while there is a war, asks the supreme command first (src/campaign/supreme.cpp). A demand in peace goes by what others would do, as before.
        const bool attack_ = data->questions[size_t(q)].form == Question::Attack;
        if (attack_ || me.foes) {
            int late = 0, weak = 0, bound = 0;
            bool cannot = false;                                // a war that cannot be waged is not declared
            for (int x : a.about) if (const int o = data->questions[size_t(x)].target; o >= 0 && !last_.side[o].beaten) if (const Can* c = last_.answer(a.power, o)) {
                weak = std::max(weak, std::clamp(-int(c->odds), 0, 400)), bound = std::max(bound, int(c->bound));
                if (c->days > 0 && attack_) late = std::max(late, std::clamp((100 - (int(c->left) - std::max(int(c->gather), a.lead)) * 100 / c->days) * 10, 0, kLateMost));
                if (attack_ && !open_) u.unready = std::max(u.unready, std::clamp(1000 - int(c->ready), 0, 1000) / 2);
                cannot |= attack_ && c->odds == Can::kNoWay;
            }
            // The war that it is made for is not one that holds it back.
            for (int p = 0; p < n; ++p) if (open_ && whole.has(p)) if (const Can* c = last_.answer(a.power, p)) bound = std::min(bound, int(c->bound));
            u.burden += busy(bound);
            if (!open_) u.unready = std::max(u.unready, weak), u.ground -= late;
            if (cannot) u.unready = std::max(u.unready, 2000);
        }
        if (t >= 0) for (auto& w : treaties_) if (w.kind == 0 && ((w.a == a.power && w.b == t) || (w.b == a.power && w.a == t))) u.burden += 60 * data->powers[size_t(a.power)].bold / 10 / (1 + 2 * broken_[a.power]);        // its own signature stands against it: for whoever has broken one it counts for little
    }
    if (a.what == Row::Vouch) {                                 // it gives its word out of alarm, a step beyond that when he who is to have it is being asked for something
        for (int o = 0; o < n; ++o) if (o != a.power && o != a.about[0] && !last_.side[o].beaten && (counts(a.power, o) || data->far(a.about[0]))) u.want = std::max(u.want, int(alarm_[a.power][o]) * 12 / 10);
        for (size_t q = 0; q < crises_.size(); ++q) if (data->questions[q].target == a.about[0] && crises_[q].stage >= Talks && crises_[q].stage < Settled) u.chance = 80;
    }
    if (a.what == Row::Join) if (const Can* c = last_.answer(a.power, a.about[0])) u.burden += busy(c->bound);        // whoever fights for his life somewhere joins nobody's war elsewhere
    if (open_) return u;
    // A leaning towards history: twelve points at most, near its month, and only while the world looks as it did then.
    int hold = 0;
    for (auto& f : a.like) hold += holds(f, last_) != f.no;
    const int share = a.like.empty() ? 1000 : hold * 1000 / int(a.like.size()), away = std::abs(last_.day - calendar::dayOf(calendar::dateOfMonth(a.month)) - 14);
    u.leaning = int(int64_t(120) * share / 1000 * share / 1000 * std::max(0, 274 - away) / 274 * leaning / 100);
    return u;
}
int States::pressure(int last) const { return std::clamp((last_.day - last - kStands) / 2, 0, 200); }          // a war in which nothing happens is one that the blockade wins
int States::gained(int p) const {
    int last = begins_;
    for (auto& c : crises_) if (c.claimant == p && (c.stage == Settled || c.stage == Taken)) last = std::max(last, c.moved);
    return last;
}
// An attack on somebody it is at war with, over a border or a front they share. The same sum for every government; what differs is its row in powers.tsv.
Urge States::offensive(const Push& a) const {
    Urge u;
    const Power& me = data->powers[size_t(a.by)];
    const Side& own = last_.side[a.by];
    const int last = gained(a.by);
    u.aim = me.attack * 10;
    u.want = data->questions[size_t(data->on(a.foe))].want * 5 + std::min(100, me.haste * 10 * (last_.day - last) / 365) + std::clamp((8 - int(own.purse)) * 12, 0, 80);
    int catching = 0;
    for (int p = 0; p < int(data->powers.size()); ++p) if (own.foes.has(p) && !last_.side[p].beaten && data->powers[size_t(p)].weight + last_.side[p].day30 > own.day30 / 2) catching = std::max(catching, pace(p) - 100);
    u.want += std::clamp(catching * 3, 0, 80) + a.own + a.relief + a.claim + a.asked;
    const int odds = a.odds;                                    // who is told little of a risk hears little of bad odds
    u.chance = odds < 0 ? std::max(-400, 2 * odds) * me.bold / 10 : std::min(300, 2 * odds);
    u.unready = std::clamp(1000 - int(a.ready), 0, 1000) / 2 + std::clamp(1000 - int(a.fed), 0, 1000) / (a.desert ? 2 : 5);
    u.burden = a.stormed + a.elsewhere + a.bare + (a.around ? 400 : 0) + std::clamp((int(a.needs) - int(a.lasts)) * 10, 0, 150);
    u.time = -std::clamp(int(a.time), -80, 80) + std::clamp(int(a.window), 0, 150);
    int ours = 0, theirs = 0;                                   // who has the sea and the money can wait; the other cannot for ever
    for (int p = 0; p < int(data->powers.size()); ++p) if (!last_.side[p].beaten) { if (p == a.by || last_.side[p].foes.has(a.foe)) ours += data->powers[size_t(p)].weight; else if (own.foes.has(p)) theirs += data->powers[size_t(p)].weight; }
    if (theirs > ours) u.time += pressure(last);
    const Months& m = months[size_t(a.foe)];
    u.ground = a.desert ? 0 : summer(last_.day, m);
    if (u.ground < 0 && u.ground > -150) {                      // a short way needs no whole summer, once the ground is dry
        const calendar::Date d = calendar::dateOf(last_.day);
        const int now = last_.day - calendar::dayOf(d.year, 1, 1);
        if (now >= m.dry && m.mud - now >= 14 + 3 * a.needs) u.ground = 0;
    }
    if (a.frost >= 0) u.ground = std::max(u.ground, -int(a.frost));          // over frozen ground, rivers and marshes a short blow can be struck in winter
    u.ground = std::min(u.ground, 100 - 4 * int(a.bog));        // whatever the calendar says: where columns stick today nobody attacks. A quarter slower costs a good summer's day, two thirds as much as winter
    return u;
}
bool States::dares(int p, int foe, int urge) const { return int(roll(p, 700 + foe, last_.day - begins_) % 1000000) < between(kWeekly, urge); }
// An offensive at somebody its state is at war with, through others, that its staff has weighed.
bool States::aims(const Row& a) const {
    const int foe = last_.outlook[a.power].foe;
    if (foe < 0) return false;
    return a.what == Row::Claim && std::any_of(a.needs.begin(), a.needs.end(), [&](const Fact& f) { return f.kind == Fact::War && !f.no && ((f.a == a.power && f.b == foe) || (f.b == a.power && f.a == foe)); });
}
// Whom a state that joins a war has against it on this day: of those whom its row names, who still fights one at whose side it goes to war. The needs of the row say who that is: "war:DE-FR".
std::vector<int> States::joinsAgainst(const Row& a) const {
    Bits side;
    for (auto& f : a.needs) if (f.kind == Fact::War && !f.no) for (int x : a.about) { if (f.a == x) side |= bit(f.b); if (f.b == x) side |= bit(f.a); }
    std::vector<int> l;
    for (int x : a.about) if (!last_.side[x].beaten && (last_.side[x].foes & side)) l.push_back(x);
    return l;
}
// On the day itself: one of them is enough, though the other may have been beaten since; what else the row needs has to hold as before.
bool States::stillJoins(const Row& a) const {
    if (holds(a.needs, last_)) return true;
    const auto named = [&](int p) { return std::find(a.about.begin(), a.about.end(), p) != a.about.end(); };
    Facts rest;
    for (auto& f : a.needs) if (!((f.kind == Fact::War && (named(f.a) || named(f.b))) || ((f.kind == Fact::AtWar || f.kind == Fact::Losing || f.kind == Fact::Lost || f.kind == Fact::Beaten) && named(f.a)))) rest.push_back(f);
    return a.about.size() > 1 && !joinsAgainst(a).empty() && holds(rest, last_);
}
void States::row(int r) {
    const Row& a = data->acts[size_t(r)];
    if (a.step >= 0) return;
    if ((replaced_[a.power] >= 0 && (a.what == Row::Claim || a.what == Row::Join)) || (a.told && ended(a.power) >= 0)) return;       // those who did such things do not govern any more
    if (a.told || a.dated) {                                               // a crime of the state: no urge and no chance, but its day. Nobody orders, hastens or prevents it, and it is missing from no world in which that state exists
        if (done_[size_t(r)] < 0 && !last_.side[a.power].beaten && holds(a.needs, last_)) carry(r);
        return;
    }
    int& asked = asked_[size_t(r)];
    if (last_.side[a.power].beaten || last_.day < wait_[size_t(r)]) return;
    if (asked >= 0) {                                           // it is being prepared; if nobody says no, it is done
        if (!(a.what == Row::Join ? stillJoins(a) : holds(a.needs, last_))) {          // the world has gone on; who has begun it himself, or was about to go to war, is told so
            if (a.power == player && (signed_for_[size_t(r)] == 2 || a.what == Row::Join)) act(What::Told, player, -1, -1, -1, "Overtaken by events: " + a.text);
            asked = -1;
        } else if (last_.day >= asked) asked = -1, carry(r);
        return;
    }
    if (a.what == Row::Claim) {
        const Crisis& c = crises_[size_t(a.about[0])];
        if ((c.stage != Quiet && c.stage != Dropped) || last_.day < c.from) return;
    } else if (done_[size_t(r)] >= 0) return;
    if (aims(a) && last_.outlook[a.power].busy) return;         // one attack on the same enemy at a time, whichever way
    const bool back = again_[size_t(r)] && holds(a.needs, last_);        // put off to this day, and that was promised
    again_[size_t(r)] = 0;
    if (!back) if (a.own || !holds(a.needs, last_) || int(roll(a.power, 40 + a.dice, last_.day - begins_) % 1000000) >= between(kDaily, urge(r).all())) return;
    const int lead = leadOf(r);
    if (lead <= 0) { carry(r); return; }
    const bool claims = a.what == Row::Claim;
    signed_for_[size_t(r)] = 0;
    asked = last_.day + lead, picks_[size_t(r)] = -1;                                 // it takes so long to prepare; meanwhile it lies on the player's desk, if it is his state
    if (a.power == player) act(What::Ask, a.power, claims ? data->questions[size_t(a.about[0])].target : a.about.empty() ? -1 : a.about[0], claims ? a.about[0] : -1, r, a.text, asked);
}
int States::leadOf(int r) const { const Row& a = data->acts[size_t(r)]; return a.lead > 0 || a.power != player || a.told ? a.lead : a.desk; }
std::vector<int> States::may() const {
    std::vector<int> l;
    if (player >= 0 && !last_.side[player].beaten) for (size_t i = 0; i < data->acts.size(); ++i) {
        const Row& a = data->acts[i];
        if (a.power != player || a.step >= 0 || a.told || (a.needsBooks && !books) || leadOf(int(i)) <= 0 || asked_[i] >= 0 || !holds(a.needs, last_)) continue;
        if (a.what == Row::Claim) { if (const Crisis& c = crises_[size_t(a.about[0])]; data->questions[size_t(a.about[0])].form == Question::Attack || (c.stage != Quiet && c.stage != Dropped)) continue; } else if (done_[i] >= 0) continue;
        l.push_back(int(i));
    }
    return l;
}
bool States::undertake(int r) {
    const auto l = may();
    if (std::find(l.begin(), l.end(), r) == l.end()) return false;
    asked_[size_t(r)] = last_.day + leadOf(r), wait_[size_t(r)] = 0, again_[size_t(r)] = 0, signed_for_[size_t(r)] = 2, picks_[size_t(r)] = -1;
    return true;
}
std::vector<std::pair<int, uint8_t>> States::steps() const {
    std::vector<std::pair<int, uint8_t>> l;
    if (player >= 0 && !last_.side[player].foes && !last_.side[player].beaten) for (size_t i = 0; i < crises_.size(); ++i) {
        const Crisis& c = crises_[i];
        if (c.claimant < 0 || c.claimant == player || data->questions[i].target == player || c.stage < Talks || c.stage >= Fighting || c.rise || stake(player, int(i)) <= 0) continue;
        if (last_.side[player].level < Level::Partial && c.floor < CallsUp) l.push_back({int(i), uint8_t(CallsUp)});
        if (last_.side[player].level < Level::General && c.floor < Mobilises) l.push_back({int(i), uint8_t(Mobilises)});
    }
    return l;
}
bool States::step(int q, uint8_t to) {
    const auto l = steps();
    if (std::find(l.begin(), l.end(), std::pair<int, uint8_t>(q, to)) == l.end()) return false;
    Crisis& c = crises_[size_t(q)];
    c.floor = to, c.limit = 0, c.brief = 2, c.did[player] = std::max(c.did[player], to), c.stand[player] = std::max(c.stand[player], to), c.news = 0;
    act(to >= Mobilises ? What::General : What::Partial, player, c.claimant, q, -1, std::string("We") + (to >= Mobilises ? " mobilise" : " call up reservists") + over(q));
    return true;
}
void States::carry(int r) {
    const Row& a = data->acts[size_t(r)];
    const std::string who = The(a.power);
    done_[size_t(r)] = last_.day;
    if (a.what != Row::Choose) event(a.id, a.power);
    switch (a.what) {
    case Row::Mark: act(a.step >= 0 ? What::Step : What::Told, a.power, -1, -1, r, told(signed_for_[size_t(r)] == 3 && !a.middleText.empty() ? a.middleText : a.text), a.step >= 0); if ((a.power == player && signed_for_[size_t(r)] != 3) || a.step >= 0) for (auto& e : a.effects) effect(e, a.power); break;         // done in another way: that has had its effects already
    case Row::Claim: for (int q : a.about) open(q, a.power, r); break;
    case Row::Vouch: word_[a.power][a.about[0]] = int16_t(a.size), wordAgainst_[a.power][a.about[0]] = int8_t(a.against), act(What::Vouch, a.power, a.about[0], -1, r, told(a.text)); break;
    case Row::Join: {                                           // and with those who fight beside it and have given it their word
        auto l = joinsAgainst(a);
        if (l.empty()) l = a.about;                             // an answer that goes to war there and then, whatever the others do
        const std::string text = l.size() == a.about.size() ? a.text : does(a.power, " declares war on ") + us(l[0]);          // "on France and Britain", and only one of them still fights
        for (int x : l) war(a.power, x, -1, x == l[0] || l.size() == a.about.size() ? text :        // one sentence that names them all, and one line in the diary
            who + " is now at war with " + us(x) + " as well");
        // Whoever stands in that war already beside one of them goes by its word (pledged): what others think of its word (promised) is for wars that are still to come.
        for (int p = 0; p < int(data->powers.size()); ++p) if (p != a.power && std::any_of(l.begin(), l.end(), [&](int x) { return p != x && (last_.side[p].foes & last_.side[x].foes & ~bit(a.power)) && pledged(p, x, -1) >= 12; })) war(a.power, p, -1, who + " is now at war with " + us(p) + " as well");
        break;
    }
    case Row::Choose:
        if (const int o = picks_[size_t(r)] >= 0 ? picks_[size_t(r)] : would(r); o >= 0) {
            const Offer& f = data->offers[size_t(o)];
            for (size_t k = 0; k < chosen_.size(); ++k) if (data->offers[k].id == f.id) chosen_[k] = last_.day;     // the same offer can lie on two tables
            // What is secret in it nobody else is told.
            const size_t secret = a.power == player || f.text.find(the(player < 0 ? a.power : player)) != std::string::npos ? std::string::npos : f.text.find(", which");
            act(What::Told, a.power, -1, -1, r, f.text.starts_with("No ") ? does(a.power, " signs nothing with anybody") : does(a.power, " signs ") + told(char(f.text[0] | 32) + f.text.substr(1, secret == std::string::npos ? secret : secret - 1))), event(f.id, a.power);
        }
        break;
    }
}
std::vector<int> States::offers(int r) const {
    std::vector<int> l;
    for (size_t o = 0; o < data->offers.size(); ++o) if (data->offers[o].row == r) l.push_back(int(o));
    return l;
}
void States::choose(int r, int offer) { if (r >= 0 && size_t(r) < picks_.size() && asked_[size_t(r)] >= 0) for (int o : offers(r)) if (o == offer) picks_[size_t(r)] = o; }
int States::pointsOf(int o) const {
    int p = data->offers[size_t(o)].points + extra_[size_t(o)];
    for (auto& [when, more] : data->offers[size_t(o)].more) if (holds(when, last_)) p += more;
    return p;
}
int States::would(int r) const {
    std::vector<std::pair<int, int>> table;                     // offer, points
    int top = -10000;
    for (int o : offers(r)) {
        const int p = pointsOf(o);
        table.push_back({o, p}), top = std::max(top, p);
    }
    int64_t all = 0;
    for (auto& [o, p] : table) all += kLess[std::min(70, top - p)];
    int64_t at = int64_t(roll(data->acts[size_t(r)].power, 40 + data->acts[size_t(r)].dice, 1 << 20)) * all >> 32;
    for (auto& [o, p] : table) if ((at -= kLess[std::min(70, top - p)]) < 0) return o;
    return -1;
}

// ---- The morning --------------------------------------------------------------------------------------------------------------------------
int States::calm(int by, int of) const {                        // tenths: the alarm it began with, and never forgets
    for (auto& [o, size] : data->powers[size_t(by)].wary) if (o == of) return size * 10;
    return 50;
}
// As many of them as it could have itself in thirty days are worth 25 points, and it comes to believe that by a point and a half a week. Ours.
void States::startle(int by, int of, int points) { if (by >= 0 && of >= 0 && by != of) alarm_[by][of] = int16_t(std::clamp(alarm_[by][of] + points * 10, 0, 800)); }
bool States::sees(int by, int of, int size) {
    if (by < 0 || of < 0 || by == of) return false;
    const int most = std::min(800, calm(by, of) + std::min(250, 250 * size / std::max(10, last_.side[by].day30)));
    if (alarm_[by][of] >= most) return false;
    alarm_[by][of] = int16_t(std::min(most, alarm_[by][of] + 15));
    return true;
}
std::vector<Act> States::morning(const View& v) {
    const int n = int(data->powers.size());
    // Whose capital has fallen or whose army is a third gone, and who is beaten, since yesterday: news for those far away (data/world/states/shifts.tsv).
    std::vector<std::string> fell;
    auto losing = [](const Side& s) { return s.beaten || (s.foes && (s.lost >= 333 || !s.capital)); };
    if (data->beyond > data->first && last_.day == v.day - 1) for (int p = 0; p < n; ++p) { if (losing(v.side[p]) && !losing(last_.side[p])) fell.push_back("losing:"); else if (v.side[p].beaten && !last_.side[p].beaten) fell.push_back("beaten:"); else continue; fell.back() += data->powers[size_t(p)].id; }
    last_ = v;
    for (auto& f : fell) event(f, -1);
    if (calendar::dateOf(v.day).day == 1) for (int p = 0; p < n; ++p) for (int o = 0; o < n; ++o) if (alarm_[p][o] > calm(p, o)) alarm_[p][o] = int16_t(std::max(calm(p, o), alarm_[p][o] - 5));      // half a point a month
    for (size_t q = 0; q < crises_.size(); ++q) go(int(q));
    ends();
    dealing();
    for (size_t r = 0; r < data->acts.size(); ++r) row(int(r));
    std::erase_if(boosts_, [&](const Boost& b) { return last_.day >= b.until; });
    for (auto& [day, e] : std::vector<std::pair<int32_t, Effect>>(later_)) if (last_.day >= day) effect(e, e.by);
    std::erase_if(later_, [&](auto& x) { return last_.day >= x.first; });
    paths();
    matters();
    return std::move(out_);
}

// ---- The question of the quarter ---------------------------------------------------------------------------------------------------------
void States::effect(const Effect& e, int by) {
    if (by < 0) return;
    if (e.in) { Effect later = e; later.in = 0, later.by = by; later_.push_back({last_.day + Effect::days(e.in), later}); return; }
    using E = Effect;
    const int until = last_.day + (e.quarters ? Effect::days(e.quarters) : 100000);
    switch (e.kind) {
    case E::Pace: boosts_.push_back({int8_t(e.a), int16_t(e.value), until}); break;
    case E::Word: word_[by][e.a] = int16_t(std::max<int>(word_[by][e.a], e.value)), wordAgainst_[by][e.a] = int8_t(e.against); break;        // given anew after a breach it counts again, and only it: the old treaty stays dead
    case E::Press: alone_ |= bit(e.a); for (size_t q = 0; q < crises_.size(); ++q) if (data->questions[q].target == e.a && crises_[q].stage >= Talks && crises_[q].stage < Agreed) crises_[q].pressed = 1, crises_[q].news = 0; break;
    case E::Alarm: for (int p = 0; p < int(data->powers.size()); ++p) if (p != by && (e.a < 0 || e.a == p)) alarm_[p][by] = int16_t(std::clamp(alarm_[p][by] + e.value * 10, 0, 800)); break;
    case E::Guard: for (int p = 0; p < int(data->powers.size()); ++p) if (p != by && (e.a < 0 || e.a == p)) alarm_[by][p] = int16_t(std::clamp(alarm_[by][p] + e.value * 10, 0, 800)); break;
    case E::Will: will_[by] = int16_t(will_[by] + e.value * 10); break;
    case E::Offer: for (size_t o = 0; o < extra_.size(); ++o) if (data->offers[o].id == data->offers[size_t(e.a)].id) extra_[o] = int16_t(extra_[o] + e.value); break;        // the same offer lies on two tables
    case E::Done: if (done_[size_t(e.a)] < 0) carry(e.a); break;
    case E::Call: act(e.value >= 3 ? What::General : e.value == 2 ? What::Partial : What::Cover, by, -1, -1, -1, does(by, e.value >= 3 ? " mobilises" : e.value == 2 ? " calls up reservists" : " mans its border")); break;
    case E::Dial: act(What::Decree, by, -1, -1, e.value, e.key, e.quarters ? until : INT32_MAX); break;        // row: the value, text: the dial
    case E::Drill: act(What::Order, by, -1, -1, e.value, "drill"); break;
    case E::Staff: act(What::Order, by, -1, -1, e.value, "staff"); break;
    case E::Works: act(What::Order, by, e.a, -1, e.value, "works"); break;
    case E::Send: act(What::Order, by, e.a, -1, e.value, "send"); break;
    case E::Stake: stakes_.push_back({int8_t(by), -1, int16_t(e.a), int16_t(e.value), {}}); break;
    case E::Rest: wait_[size_t(e.a)] = last_.day + 100000; if (asked_[size_t(e.a)] >= 0 && !own(e.a)) asked_[size_t(e.a)] = -1; break;
    case E::Urge: urges_.push_back({int8_t(by), -1, int16_t(e.a), int16_t(e.value), {}}); break;
    case E::Favour: favours_.push_back({int8_t(by), int8_t(e.a), 0, int16_t(e.value), e.key}); break;
    case E::Drop: if (const Crisis& c = crises_[size_t(e.a)]; c.claimant == by && c.stage >= Talks && c.stage < Settled && c.stage != Fighting) callOff(e.a); break;
    case E::Firm: will_[e.a] = int16_t(will_[e.a] + e.value * 10); break;
    case E::Pledge: word_[e.a][by] = int16_t(std::max<int>(word_[e.a][by], e.value)), wordAgainst_[e.a][by] = int8_t(e.against), released_[e.a] &= ~bit(by); break;
    case E::Renounce: if (pledged(by, e.a, -1) > 0 || pact(by, e.a)) renounce(by, e.a); break;
    case E::War: if (e.a != by) war(by, e.a, -1, does(by, " declares war on ") + us(e.a)), attacked(by, e.a); break;
    case E::Anew: broken_[by] = hollow_[by] = 0, backed_[by] = slow_[by] = -1; break;
    case E::Within: act(What::Order, by, -1, -1, e.value, "within:" + e.key); break;
    case E::Goods: act(What::Order, by, -1, -1, e.value, "goods:" + e.key); break;
    case E::Gold: act(What::Order, by, -1, -1, e.value, "gold"); break;
    case E::Strength: act(What::Order, by, -1, -1, e.value, "strength"); break;
    case E::Troops: act(What::Order, by, -1, -1, e.value, "troops:" + e.key); break;
    case E::Dig: act(What::Order, by, -1, -1, e.value, "dig:" + e.key); break;
    case E::Raise: act(What::Order, by, -1, -1, 1, "raise:" + e.key); break;
    case E::Landmark: act(What::Order, by, -1, -1, 1, "landmark:" + e.key); break;
    case E::Study: act(What::Order, by, -1, -1, e.value, "study:" + e.key); break;
    case E::Afield: act(What::Order, by, -1, -1, e.value, "afield:" + e.key, e.quarters ? until : -1); break;       // row: how much, due: until when
    case E::Again: if (const int m = data->letter(e.key); m >= 0 && settled_[size_t(m)] && settled_[size_t(m)] != kLeft) settled_[size_t(m)] |= kAgain; break;
    case E::Wait: case E::Instead: case E::kKinds: break;
    }
}
void States::middle(int r) {
    if (r < 0 || size_t(r) >= asked_.size() || asked_[size_t(r)] < 0) return;
    const auto l = data->acts[size_t(r)].middleBooks && !books ? std::vector<Effect>{} : data->acts[size_t(r)].middle;
    int days = l.empty() ? 90 : 0;
    bool instead = false;
    for (auto& e : l) if (e.kind == Effect::Wait) days = e.value; else if (e.kind == Effect::Instead) instead = true; else effect(e, player);
    if (days) answer(r, Reply::Later, days);
    else if (instead) asked_[size_t(r)] = -1, wait_[size_t(r)] = last_.day + 100000;        // this and not that
    else signed_for_[size_t(r)] = 3;                            // the act, done in this way
}
void States::settle(int m, int answer) {
    if (player >= 0 && m == matter_ && m >= 0 && answer < 0) { settled_[size_t(m)] = kLeft, matter_ = matterDue_ = -1; return; }          // left as it is
    if (player < 0 || m != matter_ || m < 0 || size_t(answer) >= data->matters[size_t(m)].answers.size() || !offered(m, answer)) return;
    settled_[size_t(m)] = uint8_t(answer + 1), matter_ = matterDue_ = -1;
    const auto& q = data->matters[size_t(m)];
    const auto& a = q.answers[size_t(answer)];
    act(What::Told, player, -1, -1, -1, a.told.empty() ? q.topic + ": " + a.word : a.told);
    for (auto& e : a.effects) effect(e, player);
    if (q.letter && q.again) { Effect e; e.kind = Effect::Again, e.key = q.id, e.a = 0, e.in = -30 * q.again, effect(e, player); }
}
constexpr int kHurries = 85, kHurry = 2;                        // points from which a letter does not wait its turn, and the days between two of these. Ours
constexpr int kPresses = 70;                                    // points from which a letter goes before a question of the cabinet, always; below them six times in ten. Ours
bool States::askable(int m) const {                             // without books the answers that turn dials are not there: is a question left?
    const auto& l = data->matters[size_t(m)].answers;
    int n = 0, real = 0;
    for (size_t a = 0; a < l.size(); ++a) if (offered(m, int(a))) ++n, real += !l[a].effects.empty();
    return real > 0 && n + (data->matters[size_t(m)].star < 0) > 1;
}
void States::matters() {
    if (player < 0) return;
    const int today = last_.day;
    if (matter_ >= 0) { if (today >= matterDue_) { settle(matter_, data->matters[size_t(matter_)].star); return; } else if (!holds(data->matters[size_t(matter_)].needs, last_)) matter_ = matterDue_ = -1; return; }
    for (size_t r = 0; r < asked_.size(); ++r) if (asked_[r] >= 0 && !signed_for_[r] && data->acts[r].power == player) lastAsked_ = std::max(lastAsked_, today);        // something else lies there; what he has signed or begun himself only waits for its day
    if (last_.side[player].beaten && !last_.side[player].away) return;          // to a government abroad people go on writing
    // A war that is resolved this morning begins before the next dawn, and nobody writes about it today: Paris would be lost in a fortnight, said the Air Marshal, and not a shot had been fired.
    for (auto& a : out_) if (a.what == What::War && a.day == today) return;
    // While a demand of his own comes to a head nobody else's business comes, but whoever writes about that demand does.
    bool claims = false;
    for (size_t q = 0; q < crises_.size(); ++q) if (const Crisis& c = crises_[q]; c.stage >= Talks && c.stage < Fighting && c.claimant == player && !(data->far(player) && data->questions[q].limited == 1 && data->questions[q].form == Question::March)) claims |= c.stage > Talks || c.due - today <= 30;          // the last month. Ours. A hill on a border that some division has taken by itself is no such demand
    for (auto& c : crises_) if (c.stage >= Talks && c.stage < Fighting && (c.rise || c.table == 1 || c.brief == 1)) return; else if (c.stage >= Marched && c.stage <= Fighting && (c.mine & 7) == 1) return;
    const int since = today - lastAsked_, luck = int(roll(player, 930, lastAsked_) % 100);
    // Within two quarters of its own; and drawn forward by one, when nothing has been asked for eighty days.
    int best = -1;
    const auto& open = data->opening[player];
    const bool early = today - begins_ < open.days;
    if (since >= (early ? std::min(14, open.least) : 14) && !claims) for (size_t i = 0; i < data->matters.size(); ++i) if (const auto& m = data->matters[i]; !m.letter && his(m) && m.from + 91 > begins_ && !settled_[i] && today >= m.from - (since >= 80 ? 91 : 0) && today < m.from + 3 * 91 && holds(m.needs, last_) && askable(int(i)))
        if (best < 0 || m.from < data->matters[size_t(best)].from) best = int(i);
    // Whoever is courted has letters between the questions of his own cabinet: one paper at a time, the next after eight to sixteen days or as its file says, in a great week after two, and of the letters the one that presses most.
    int letter = -1, presses = 0;
    static const Data::Post first{2, 4};                        // whoever has just sat down has his first paper within the week
    const auto& post = early && lastAsked_ == begins_ && whole(player) < 0 ? first : whole(player) >= 0 ? data->risen[whole(player)] : last_.side[player].beaten ? data->abroad[player] : early ? open : last_.side[player].foes ? data->fights[player] : data->post[player];
    if (since >= kHurry) for (size_t i = 0; i < data->matters.size(); ++i) if (const auto& m = data->matters[i]; m.letter && his(m) && !closed(int(i)) && (m.by < 0 || m.by == player || !last_.side[m.by].beaten) && (!claims || std::any_of(m.needs.begin(), m.needs.end(), [&](const Fact& f) { return f.kind == Fact::Open && !f.no && crises_[size_t(f.a)].claimant == player; })) && holds(m.needs, last_) && askable(int(i))) {
        int w = m.weight + int(roll(player, m.dice, lastAsked_) % 10);
        for (auto& [when, points] : m.more) if (holds(when, last_)) w += points;
        if ((since >= post.least + luck % (post.most - post.least + 1) || w >= kHurries) && (letter < 0 || w > presses)) letter = int(i), presses = w;
    }
    if (letter >= 0 && (best < 0 || presses >= kPresses || luck < 60)) best = letter;
    if (best < 0) return;
    const auto& m = data->matters[size_t(best)];
    matter_ = best, matterDue_ = today + m.days, lastAsked_ = today;
    for (auto& e : m.comes) effect(e, player);
}
void States::answer(int r, Reply reply, int days) {
    if (r < 0 || size_t(r) >= asked_.size() || asked_[size_t(r)] < 0) return;
    if (reply == Reply::Go) signed_for_[size_t(r)] = 1;         // it is done on its own day: signing early does not make the preparation shorter
    if (reply == Reply::Later) asked_[size_t(r)] = -1, wait_[size_t(r)] = last_.day + std::max(7, days), again_[size_t(r)] = 1;
    if (reply == Reply::No && data->acts[size_t(r)].power == player && !data->acts[size_t(r)].refuse.empty()) { asked_[size_t(r)] = -1, wait_[size_t(r)] = last_.day + 100000; for (auto& e : data->acts[size_t(r)].refuse) effect(e, player); return; }
    if (reply == Reply::No) asked_[size_t(r)] = -1, wait_[size_t(r)] = last_.day + 120 + int(roll(data->acts[size_t(r)].power, 10, r * 4096 + (last_.day & 4095)) % 150);
}
std::vector<States::Paper> States::prepares(int p) const {
    std::vector<Paper> out;
    for (size_t i = 0; i < asked_.size(); ++i) if (asked_[i] >= 0 && data->acts[i].power == p && data->acts[i].what == Row::Claim) out.push_back({int(i), asked_[i]});
    return out;
}
std::vector<States::Paper> States::asks() const {
    std::vector<Paper> out;
    if (player >= 0) for (size_t i = 0; i < asked_.size(); ++i) if (asked_[i] >= 0 && signed_for_[i] != 1 && signed_for_[i] != 3 && data->acts[i].power == player) out.push_back({int(i), asked_[i]});
    return out;
}
void States::set(int q, int32_t day) { if (Crisis& c = crises_[size_t(q)]; c.stage == Talks) c.due = std::max(day, last_.day + 3); }
void States::drop(int q) { if (const Crisis& c = crises_[size_t(q)]; c.stage >= Talks && c.stage < Settled && c.stage != Fighting) callOff(q); }
void States::force(int q) {
    Crisis& c = crises_[size_t(q)];
    if (c.stage < Talks || c.stage > Agreed) return;
    const int deed = c.stage == Agreed ? 3 : 2;
    c.stage = Marched, c.moved = last_.day, c.called = 1, c.due = last_.day + 12;
    strike(q, deed);
}
// What the player has ordered about his state's next step, or what it would do by itself. An order is good for one step.
bool States::chosen(int q, Choice::Kind kind, bool force) {
    Crisis& c = crises_[size_t(q)];
    if (c.order && (c.order - 1) / 2 == kind) force = c.order & 1;
    c.order = 0;
    return force;
}
// Somebody else has attacked, or stays where he has marched in spite of a day named, and the player's own government would go to war over it. It is asked
// of him on the day it comes to that, and done on the day on which it would have been done without him: two days after the first shot. Silence is yes.
// Before that and after it he can order either by himself, as long as the war or the march lasts.
void States::mine(int q) {
    Crisis& c = crises_[size_t(q)];
    const int today = last_.day, by = c.claimant;
    if (last_.side[player].beaten || last_.side[player].foes.has(by)) return;
    const bool now = c.stage == Fighting || (c.stage == Marched && c.warned == 2);
    const uint8_t late = c.mine & 8, said = c.mine & 7;
    if (said == 0 && now && c.stand[player] == Fights) c.mine = uint8_t(1 | late), c.mineDue = std::max(c.moved + 2, today + 1);
    else if (said == 1 && c.stand[player] < Fights) c.mine = late;                                                 // his government thinks better of it itself
    if ((c.mine & 7) == 1 || (c.mine & 7) == 2) if (today >= c.mineDue && c.stage >= Marched && c.stage <= Fighting) {
        c.fought = 1, war(player, by, q, The(player) + " declares war on " + the(by) + because(player, q)), c.mine = late;
        if (c.stage == Marched) c.stage = Fighting, c.moved = today;
    }
}
void States::letDown(int p, int q) {
    const int t = data->questions[size_t(q)].target, by = crises_[size_t(q)].claimant;
    if (t < 0 || !vouched(p, q, by)) return;
    backed_[p] = last_.day, released_[p] |= bit(t), word_[p][t] = 0;
    act(What::Refuse, p, t, q, -1, p == player ? "We break our word and do not go to war for " + the(t) : The(p) + " breaks its word and does not go to war for " + us(t));
}
void States::wait(int q) {
    Crisis& c = crises_[size_t(q)];
    if ((c.mine & 7) != 1 || (c.mine & 8)) return;
    c.mine |= 8, c.mineDue += 3;
    if (vouched(player, q, c.claimant)) slow_[player] = last_.day;
}
// A demand on the player's own country waits for his answer. Silence is what his government would say, on the day on which it would have said it.
bool States::summoned(int q) const {
    const Crisis& c = crises_[size_t(q)];
    if (player < 0 || data->questions[size_t(q)].target != player || c.claimant < 0 || (c.mine & 7) >= 4 || last_.side[player].beaten || last_.side[player].foes.has(c.claimant)) return false;
    return (c.stage == Talks && !c.warned) || c.stage == Conference || (c.stage == Marched && !c.called && last_.day == c.opened);
}
std::vector<States::Choice> States::choices() const {
    std::vector<Choice> out;
    if (player >= 0) for (size_t i = 0; i < crises_.size(); ++i) if (const Crisis& c = crises_[i]; (c.mine & 7) == 1 && c.stage >= Marched && c.stage <= Fighting) {
        Choice x;
        x.question = int(i), x.kind = Choice::Stand, x.with = c.claimant, x.due = c.mineDue, x.force = true;
        out.push_back(x);
    }
    if (player >= 0) for (size_t i = 0; i < crises_.size(); ++i) if (const Crisis& c = crises_[i]; summoned(int(i))) {
        const int q = int(i), days = data->questions[i].days;
        Choice x;
        x.question = q, x.kind = Choice::Answer, x.with = c.claimant, x.due = c.stage == Talks ? c.due - std::max(1, days / 2) : c.stage == Conference ? c.moved + 5 : c.opened + 1;
        uint8_t first[kPowers] = {}, stands[kPowers] = {};
        int firm[kPowers] = {};
        judge(q, c, c.stage == Marched ? 2 : std::max<int>(1, c.deed), false, first, stands, firm);
        x.force = firm[player] >= kFight;
        out.push_back(x);
    }
    if (player >= 0) for (size_t i = 0; i < crises_.size(); ++i) if (const Crisis& c = crises_[i]; c.claimant == player) {
        const int q = int(i);
        Choice x;
        x.question = q, x.due = c.due;
        if (c.stage == Talks && c.due - last_.day <= 5) x.kind = Choice::Day, x.with = int8_t(data->questions[i].target);
        else if (c.stage == Agreed && c.host >= 0) x.kind = Choice::Offer, x.with = c.host, x.due = c.moved + 2;
        else if (c.stage == Marched && c.warned == 1) {
            x.kind = Choice::Back;
            for (int p = 0; p < int(data->powers.size()) && x.with < 0; ++p) if (p != data->questions[i].target && c.stand[p] >= Mobilises && !last_.side[p].foes.has(player)) x.with = int8_t(p);
        } else continue;
        if (c.order && (c.order - 1) / 2 == x.kind) continue;                                  // decided, and off his desk
        x.force = nerve(q, x.kind == Choice::Offer) >= kFight;
        out.push_back(x);
    }
    if (player >= 0) for (size_t i = 0; i < crises_.size(); ++i) if (const Crisis& c = crises_[i]; c.stage >= Talks && c.stage < Fighting) {
        Choice x;
        x.question = int(i), x.with = c.claimant, x.force = true;
        if (c.brief == 1 && !c.rise) x.kind = Choice::Case, x.due = c.opened + 3, x.rung = std::min<uint8_t>(c.stand[player], Covers), x.force = false, out.push_back(x), x.force = true;
        if (c.rise) x.kind = Choice::Raise, x.due = c.riseDue, x.rung = c.rise, out.push_back(x);
        if (c.table == 1 && c.stage == Talks) x.kind = Choice::Host, x.due = c.tableDue, x.rung = 0, out.push_back(x);
    }
    for (auto& p : pleas_) if (!p.order) {
        Choice x;
        x.kind = p.by == player ? Choice::Sue : Choice::Terms, x.with = p.by == player ? p.to : p.by, x.force = p.by == player, x.due = p.due, x.question = data->endings[p.ending].kind == Data::Ending::Title ? std::max(0, ending(p.by, p.to).question) : data->on(p.by);        // Sue: force means ask
        out.push_back(x);
    }
    return out;
}
void States::order(int q, Choice::Kind kind, bool force) {
    if (kind == Choice::Terms || kind == Choice::Sue) {
        for (auto& x : choices()) if (x.question == q && x.kind == kind) for (auto& p : pleas_) if (p.by == (kind == Choice::Sue ? player : x.with)) p.order = force == (kind == Choice::Terms) ? 1 : 2;
        return;
    }
    if (kind == Choice::Answer) { if (summoned(q)) crises_[size_t(q)].mine = force ? 4 : 5, crises_[size_t(q)].news = 0; return; }
    if (kind == Choice::Case) { if (crises_[size_t(q)].brief == 1) crises_[size_t(q)].brief = 2; return; }       // to go further there is step()
    if (kind == Choice::Raise || kind == Choice::Host) {        // yes is done at once, no holds from now on: he goes no further than the border
        Crisis& c = crises_[size_t(q)];
        if (player < 0 || c.claimant == player || c.stage < Talks || c.stage >= Fighting) return;
        if (kind == Choice::Host && c.table == 1) c.table = force ? 3 : 2;
        if (kind == Choice::Raise && c.rise && force) c.did[player] = c.rise, act(c.rise >= Mobilises ? What::General : What::Partial, player, c.claimant, q, -1, says(player, q)), c.rise = 0;
        else if (kind == Choice::Raise && c.rise) c.limit = uint8_t(std::max<uint8_t>(c.did[player], Covers) + 1), c.stand[player] = std::min<uint8_t>(c.stand[player], uint8_t(c.limit - 1)), c.rise = 0, c.news = 0;        // he stays where he is, and is not asked for less instead
        return;
    }
    if (kind == Choice::Stand) {
        Crisis& c = crises_[size_t(q)];
        if (player < 0 || c.claimant < 0 || c.claimant == player || data->questions[size_t(q)].target == player || c.stage < Marched || c.stage > Fighting || last_.side[player].foes.has(c.claimant) || (c.mine & 7) == (force ? 2 : 3)) return;
        if ((c.mine & 7) != 1) c.mineDue = last_.day + 1;       // of his own accord: tomorrow
        c.mine = uint8_t((c.mine & 8) | (force ? 2 : 3));
        if (!force) letDown(player, q), c.stand[player] = std::min(c.stand[player], c.did[player]);
        c.news = 0;                                             // the others look again
        return;
    }
    for (auto& x : choices()) if (x.question == q && x.kind == kind) crises_[size_t(q)].order = uint8_t(1 + 2 * kind + !force);
}
int32_t States::daySet(int q, int32_t from) const { const auto& k = data->questions[size_t(q)]; return campaigning(from, k.days, k.target >= 0 ? months[size_t(k.target)] : Months{}); }
bool States::claim(int q) {
    if (player < 0 || data->questions[size_t(q)].claimant != player) return false;
    for (auto& a : data->acts) if (a.what == Row::Claim && a.about[0] == q && !holds(a.needs, last_)) return false;
    open(q, player, -1);
    return crises_[size_t(q)].opened == last_.day;
}
void States::attacked(int by, int target) {
    if (by < 0 || target < 0) return;
    int q = data->on(target);
    for (size_t i : data->asked) if (crises_[i].claimant == by && data->questions[i].target == target && crises_[i].stage >= Talks && crises_[i].stage < Settled) q = int(i);
    Crisis& c = crises_[size_t(q)];
    if (c.stage == Fighting && c.claimant == by) return;
    const int deed = c.stage == Agreed && c.claimant == by ? 3 : 2;
    if (c.claimant != by || c.stage >= Settled || c.stage == Quiet) c = Crisis{}, c.claimant = int8_t(by), c.opened = last_.day;
    c.stage = Fighting, c.deed = uint8_t(deed), c.fought = 1, c.moved = last_.day;
    last_.side[by].foes |= bit(target), last_.side[target].foes |= bit(by);
}
void States::refused(int by, int target) {
    for (size_t q = 0; q < crises_.size(); ++q) if (crises_[q].claimant == by && data->questions[q].target == target && crises_[q].stage >= Talks && crises_[q].stage < Fighting) {
        Crisis& c = crises_[q];
        c.stage = Dropped, c.moved = last_.day, c.from = last_.day + 9999;
    }
}
std::vector<int> States::wouldFight(int by, int target) const {
    int q = data->on(target);
    for (size_t i : data->asked) if (crises_[i].claimant == by && data->questions[i].target == target && crises_[i].stage >= Talks && crises_[i].stage < Settled) q = int(i);
    Crisis c = crises_[size_t(q)];
    if (c.claimant != by) c = Crisis{};
    c.claimant = int8_t(by);
    uint8_t first[kPowers] = {}, stands[kPowers] = {};
    judge(q, c, 2, true, first, stands, nullptr);
    std::vector<int> out;
    for (int p = 0; p < int(data->powers.size()); ++p) if (p != target && stands[p] == Fights && !last_.side[p].foes.has(by)) out.push_back(p);
    return out;
}
bool States::resists(int p, int against) const {
    if (data->powers[size_t(p)].weight >= 200) return true;     // the sea and a great fleet lie between: nobody marches in within hours, however tired of war the country is. Britain of 1936 gave itself up to Italy here
    int q = data->on(p);
    for (size_t i : data->asked) if (crises_[i].claimant == against && data->questions[i].target == p && crises_[i].stage >= Talks && crises_[i].stage < Settled) q = int(i);
    Crisis c = crises_[size_t(q)];
    if (c.claimant != against) c = Crisis{}, c.claimant = int8_t(against), c.opened = last_.day;
    uint8_t first[kPowers] = {}, stands[kPowers] = {};
    int firm[kPowers] = {};
    judge(q, c, 2, false, first, stands, firm);
    return firm[p] >= kFight;
}

// ---- How a war ends --------------------------------------------------------------------------------------------------------------------------
// Whoever is beaten in the field and still has a government asks for terms, if there are any to be had. What it weighs is what it weighed when it was
// attacked, and against that what the war has cost: six points for every tenth of its army, twelve for the capital. No die is thrown: its losses are the news.
Sum States::endures(int p, int against) const {
    Crisis c;
    c.claimant = int8_t(against), c.opened = atWar_[p];
    const uint8_t alone[kPowers] = {};                          // only who fights is company now
    Sum s = sum(p, data->on(p), c, 2, alone, false);
    if (data->rift(p, against)) s.trouble = 0;                  // the war it is in is this one
    s.alarm = s.deed = 0;                                       // that he cannot be trusted and has used force was a reason to take up arms; it is none for thinking that they still help
    return s;
}
int States::worn(int p) const { const Side& s = last_.side[p]; return s.lost * 6 / 10 + (s.capital ? 0 : 120); }
// A government whose capital is lost goes on from land the enemy cannot reach soon, as long as there is such land and an army that stands; for weeks by itself, and as long as friends stand beside it.
// Held against: Norway, whose king and government went north on 9 April 1940 and fought on for two months while British, French and Polish troops were there; the Netherlands, five days, with no such land; the
// Belgian army, eighteen days; Yugoslavia, eleven; Greece, three weeks with a British corps. Sizes ours.
int States::stays(int p) const {
    const Side& me = last_.side[p];
    if (me.refuge < 120 || me.lost >= 700) return 0;
    const int alone = std::max(0, std::min(180, 60 + me.refuge / 4) - 5 * std::max(0, atWar_[p] >= 0 ? last_.day - atWar_[p] : 0));
    return me.help >= 10 ? std::max(alone, 100) + std::min(200, 100 + me.help * 2) : alone;
}
std::string States::plight(int p, int against) const {
    const Side& s = last_.side[p];
    std::vector<std::string> t = {s.lost >= 600 ? "most of its army is lost" : s.lost >= 400 ? "half its army is lost" : s.lost >= 250 ? "a third of its army is lost" : "its army is exhausted"};
    if (!s.capital) t.push_back("its capital has fallen");
    bool help = false;
    for (int o = 0; o < int(data->powers.size()); ++o) help |= o != p && last_.side[o].foes.has(against) && !last_.side[o].beaten;
    if (!help) t.push_back("nobody has come to its help");
    return phrase::listed(t) + ".";
}
void States::conclude(int by, int to, const Data::Ending& e) {
    using E = Data::Ending;
    const std::string why = ": " + plight(by, to);
    auto over = [&](int a, int b) { last_.side[a].foes &= ~bit(b), last_.side[b].foes &= ~bit(a); };
    if (tables && e.kind != E::Arms) {                          // they sit down, and what comes of it comes back by agreed()
        pled_[by] = last_.day + 14;
        act(What::Seek, by, to, e.kind == E::Title ? e.question : data->on(by), -1, does(by, " asks ") + us(to) + " for terms" + why);
        return;
    }
    if (e.kind == E::Title) { act(What::Yield, by, to, e.question, -1, does(by, " accepts the peace terms") + (to == player ? " we offered" : " of " + the(to)) + why), over(by, to), yield(e.question), home(e.question); return; }
    if (e.kind == E::Truce) {
        act(What::Truce, by, to, data->on(by), -1, does(by, " signs an armistice with ") + us(to) + why);
        for (int o = 0; o < int(data->powers.size()); ++o) if (last_.side[by].foes.has(o)) over(by, o);
    } else act(What::LayDown, by, to, data->on(by), -1, (by == player ? "Our army" : "The army of " + the(by)) + " lays down its arms" + why);
    last_.side[by].beaten = true;
}
void States::ends() {
    using E = Data::Ending;
    const int n = int(data->powers.size()), today = last_.day;
    for (int p = 0; p < n; ++p) atWar_[p] = !last_.side[p].foes || last_.side[p].beaten ? -1 : atWar_[p] < 0 ? today : atWar_[p];
    std::vector<Plea> left;
    for (const Plea& x : pleas_) {
        if (last_.side[x.by].beaten || !last_.side[x.by].foes.has(x.to)) continue;
        if (today < x.due && x.order != 1) { left.push_back(x); continue; }
        if (x.order == 1) {
            pled_[x.by] = today + 14;
            if (x.by == player) act(What::Told, player, x.to, -1, -1, "We fight on"); else act(What::Refuse, x.to, x.by, data->on(x.by), -1, does(x.to, " refuses to grant terms") + ", and " + the(x.by) + " fights on");
        } else { E e = ending(x.by, x.to); if (e.kind == E::Nothing) continue; conclude(x.by, x.to, e); }
    }
    pleas_ = std::move(left);
    for (int p = 0; p < n; ++p) if (const Side& me = last_.side[p]; !me.beaten && atWar_[p] >= 0 && today >= pled_[p]) {
        if (std::any_of(pleas_.begin(), pleas_.end(), [&](const Plea& x) { return x.by == p; })) continue;
        int him = -1;                                           // the strongest of its enemies: with him it has to come to terms
        for (int o = 0; o < n; ++o) if (me.foes.has(o) && !last_.side[o].beaten && (him < 0 || (data->far(o) != data->far(him) ? data->far(o) == data->far(p) : last_.side[o].day30 > last_.side[him].day30))) him = o;
        if (him < 0) continue;
        if (last_.one[p] >= 0 && !last_.side[last_.one[p]].beaten) continue;      // one half of a state asks nobody for terms
        const int k = endingOf(p, him);
        if (k < 0) continue;
        const E e = ending(p, him);
        if (e.kind == E::Nothing || today - atWar_[p] < e.after || worn(p) < 60 || !me.land) continue;       // nobody asks while no enemy stands in his country
        if (endures(p, him).firm() - worn(p) + (e.kind == E::Arms ? stays(p) : 0) >= (e.price - (!e.bound.empty() && holds(e.bound, last_) ? e.less : 0)) * 10) continue;
        if (p == player) { pleas_.push_back({today + 3, int8_t(p), int8_t(him), uint8_t(k), 0}); continue; }        // his own government would ask: it is his to sign
        if (him != player) { conclude(p, him, e); continue; }
        pleas_.push_back({today + 3, int8_t(p), int8_t(him), uint8_t(k), 0});
        act(What::Plea, p, him, e.kind == E::Title ? e.question : data->on(p), -1, does(p, him == player ? " asks us for terms: " : " asks for terms: ") + plight(p, him), today + 3);
    }
}
int States::pace(int p) const {
    int alarm = 0;
    for (int o = 0; o < int(data->powers.size()); ++o) if (o != p && counts(p, o)) alarm = std::max<int>(alarm, alarm_[p][o]);
    return std::clamp(std::clamp(75 + alarm * 3 / 20 + 20 * last_.border[p] / std::max(10, last_.side[p].day30), 70, 150) + more(p), 50, 200);
}
int States::more(int p) const {
    int n = 0;
    for (auto& b : boosts_) if (b.power == p && last_.day < b.until) n += b.percent;
    return n;
}

// ---- In words -------------------------------------------------------------------------------------------------------------------------------
std::string States::says(int p, int q) const { return words(p, speech(p, q, sum(p, q), crises_[size_t(q)])); }
// The reasons alone, for a sentence that has said already what it does.
std::string States::because(int p, int q) const { const std::string t = says(p, q); const size_t at = t.find(": "); return at == std::string::npos ? "." : t.substr(at); }
std::string States::over(int q) const { const Question& k = data->questions[size_t(q)]; return k.form == Question::Attack ? "" : " over " + low(k.title); }
States::Report States::report(int p, int q) const {
    const Crisis& c = crises_[size_t(q)];
    Sum s = sum(p, q, c, c.deed, c.first, true);
    Report r;
    r.stand = std::max(c.did[p], rung(s.firm(), c.deed >= 2));  // what it has done can be seen
    int near = 10000;                                           // how far its temper would have to carry it to another stand
    for (int step : {kProtest, kCover, kPartial, kGeneral, kFight, kWar}) near = std::min(near, std::abs(s.firm() - step));
    r.sure = near >= 120 || last_.side[p].foes.has(c.claimant) ? Report::Certain : near >= 60 ? Report::Likely : Report::Guess;
    const Speech t = speech(p, q, s, c, r.sure);
    r.text = words(p, t), r.does = t.does, r.why = t.why;
    return r;
}
States::Report States::forecast(int p, int q, bool force) const {
    const Question& k = data->questions[size_t(q)];
    Crisis c = crises_[size_t(q)];
    if (c.stage < Talks || c.stage >= Settled) c = Crisis{};
    c.claimant = int8_t(player >= 0 ? player : k.claimant), c.pressed = 0;
    uint8_t first[kPowers] = {}, stands[kPowers] = {};
    int firms[kPowers] = {};
    const bool asking = !force && k.form == Question::Demand;
    expect(q, c, asking, first, stands, firms);
    c.deed = uint8_t(asking ? 0 : k.target < 0 || firms[k.target] < kFight ? 1 : 2);
    std::copy(std::begin(stands), std::end(stands), c.stand);
    Report r;
    r.stand = p == k.target ? uint8_t(rung(firms[p], true)) : stands[p];
    int near = 10000;
    for (int step : {kProtest, kCover, kPartial, kGeneral, kFight, kWar}) near = std::min(near, std::abs(firms[p] - step));
    r.sure = near >= 120 ? Report::Certain : near >= 60 ? Report::Likely : Report::Guess;
    const Speech t = speech(p, q, sum(p, q, c, c.deed, first, true), c, r.sure, true);
    r.text = words(p, t), r.does = t.does, r.why = t.why;
    return r;
}
States::Speech States::speech(int p, int q, const Sum& s, const Crisis& c, int sure, bool ahead) const {
    const Question& k = data->questions[size_t(q)];
    const Power& self = data->powers[size_t(p)];
    const int by = c.claimant >= 0 ? c.claimant : k.claimant;
    // Whoever lies beyond an ocean and has given no word there has no border to man and nobody to call up for it: "The United States may man its border" stood in the paper of 1 September 1939.
    const int firm = data->far(p) && (by < 0 || !data->far(by) || colony(q)) && s.word <= 0 && p != k.target && !last_.side[p].foes.has(by) ? std::min(s.firm(), kCover - 1) : s.firm();
    if (by < 0) return {" is not asked", {}};
    const std::string him = us(by), victim = k.target >= 0 && k.target != p ? us(k.target) : "";
    const bool fighting = last_.side[p].foes.has(by), mine = p == k.target;
    // "will fight", "will probably fight", "may fight": nobody abroad knows its temper.
    auto may = [&](const std::string& what) { return (sure == Report::Certain ? " will " : sure == Report::Likely ? " will probably " : " may ") + what; };
    auto now = [&](const char* does, const std::string& what) { return ahead || sure != Report::Certain ? may(what) : std::string(does); };
    Speech t;
    t.does = fighting ? " is at war with " + him : firm >= kWar && c.deed >= 2 ? may("fight") + (victim.empty() ? "" : " for " + victim)
        : mine ? firm >= kFight ? (sure == Report::Certain ? " will not give way" : sure == Report::Likely ? " will probably not give way" : " may hold out") : (sure == Report::Certain ? " will not fight" : sure == Report::Likely ? " will probably give way" : " may give way")
        : firm >= kGeneral ? c.did[p] >= Mobilises ? " is mobilising" + (victim.empty() ? "" : " to support " + victim) : victim.empty() ? now(" stands firm", "stand firm") : now((" stands by " + victim).c_str(), "stand by " + victim)
        : firm >= kPartial ? c.did[p] >= CallsUp ? std::string(" is calling up reservists") : " has not made up its mind"
        : firm >= kCover ? c.did[p] >= Covers ? std::string(" is manning its border") : may("man its border")
        : firm >= kProtest ? ahead ? std::string(" will protest") : " protests" : ahead ? std::string(" will look on") : " looks on";
    std::string worry = "another war";
    for (auto& w : data->troubles) if (w.power == p && last_.day >= w.from && last_.day < w.until && holds(w.needs, last_)) { worry = w.text; break; }
    std::vector<std::pair<int, std::string>> l;                 // what drives it, or what holds it back; what is said already is no reason
    int friend_ = -1;                                           // whom it looks to: the first of them who still stands
    for (int a : self.leans) if (a != by && !last_.side[a].beaten) { friend_ = a; break; }
    const std::string ally = friend_ < 0 ? "" : the(friend_), alone = friend_ < 0 ? "nobody who could help is left" : ally + " will not move";
    if (firm >= (mine ? kFight : kCover)) l = {{s.stake, mine ? "it is defending its own land" : s.stake >= 250 ? "its own border is at stake" : "it does not want " + him + " to grow stronger"}, {s.word > 0 ? s.word + 10000 : 0, mine ? "it has the word of its friends" : victim.empty() ? "it gave its word" : "it gave " + victim + " its word"}, {fighting ? 0 : s.alarm, "it no longer trusts " + him}, {s.company, (friend_ < 0 ? "" : friend_ == player ? (s.company >= 250 ? "we are fighting at its side" : "we stand beside it") : ally + (s.company >= 250 ? " is fighting at its side" : " stands beside it"))}, {fighting ? 0 : s.deed / 2, him == "us" ? "we have used force" : him + " has used force"}, {s.will / 2, "it is determined to fight"}};
    else l = {{-s.company, s.company <= -250 ? "its friends are pressing it to give way" : alone}, {s.fear, "its generals think " + him + " too strong"}, {s.trouble, "it is held back by " + worry}, {250 - s.stake, "its own land is not at stake"}};
    std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.first > b.first; });
    if (l[0].first > 0) t.why.push_back(l[0].second);
    if (l[1].first > 60) t.why.push_back(l[1].second);
    return t;
}
std::string States::words(int p, const Speech& t) const {
    // What follows is why it does no more than that: "The United States protests: its own land is not at stake" gave the reason for the wrong half.
    const std::string more = t.does == " protests" && !t.why.empty() ? p != player ? " and does no more" : " and do no more" : "";
    if (p != player) return The(p) + t.does + more + (t.why.empty() ? "" : ": " + phrase::reasons(t.why)) + ".";
    std::vector<std::string> why;
    for (auto& w : t.why) why.push_back(phrase::our(w));
    return "We" + phrase::ours(t.does) + more + (why.empty() ? "" : ": " + phrase::reasons(why)) + ".";
}
static std::string points(int tenths) { const int a = std::abs(tenths); return std::string(tenths < 0 ? "-" : "") + std::to_string(a / 10) + (a % 10 ? "." + std::to_string(a % 10) : ""); }
std::string States::why(int p, int q) const {
    const Sum s = sum(p, q);
    return data->powers[size_t(p)].id + " " + data->questions[size_t(q)].id + ": will " + points(s.will) + ", stake " + points(s.stake) + ", word " + points(s.word) + ", alarm " + points(s.alarm) + ", deed " + points(s.deed) + ", company " + points(s.company)
        + ", fear " + points(-s.fear) + ", trouble " + points(-s.trouble) + ", temper " + points(s.temper) + " = " + points(s.firm());
}
std::string States::whyRow(int r) const {
    const Urge u = urge(r);
    std::string t = data->acts[size_t(r)].id + ": aim " + points(u.aim) + ", want " + points(u.want) + ", chance " + points(u.chance) + ", fear " + points(-u.fear) + ", unready " + points(-u.unready) + ", burden " + points(-u.burden) + (u.ground || u.time ? ", summer " + points(u.ground) + ", time " + points(u.time) : "") + ", leaning " + points(u.leaning) + " = " + points(u.all())
        + (holds(data->acts[size_t(r)].needs, last_) ? ", in a week " + std::to_string(chance(u.all()) / 10000) + " %" : ", not possible yet");
    if (data->acts[size_t(r)].what == Row::Claim) {
        const int q = data->acts[size_t(r)].about[0], by = data->acts[size_t(r)].power;
        Crisis c = crises_[size_t(q)];
        c.claimant = int8_t(by), c.pressed = 0;
        uint8_t first[kPowers] = {}, stands[kPowers] = {};
        int firms[kPowers] = {};
        if (c.stage < Talks || c.stage >= Settled) std::fill(std::begin(c.stand), std::end(c.stand), uint8_t(Nothing));
        expect(q, c, true, first, stands, firms);
        t += "; expected:";
        for (int p = 0; p < int(data->powers.size()); ++p) if (p != by && stake(p, q) > 0) t += " " + data->powers[size_t(p)].id + " " + points(firms[p]);
    }
    return t;
}

// ---- Beginning, and to bytes and back -----------------------------------------------------------------------------------------------------------
void States::begin(std::shared_ptr<const Data> d, int day, uint64_t seed) {
    const int who = player, lean = leaning;
    const bool keeps = keepsTo;
    *this = States{};
    player = who, leaning = lean, keepsTo = keeps, data = std::move(d), begins_ = day, seed_ = seed, last_.day = day;
    lastAsked_ = day, done_.assign(data->acts.size(), -1), asked_ = done_, signed_for_.assign(data->acts.size(), 0), again_.assign(data->acts.size(), 0), picks_.assign(data->acts.size(), -1), settled_.assign(data->matters.size(), 0), extra_.assign(data->offers.size(), 0), wait_.assign(data->acts.size(), 0), chosen_.assign(data->offers.size(), -1), crises_.assign(data->questions.size(), {});
    forgetPaths();
    std::fill(std::begin(backed_), std::end(backed_), -1), std::fill(&wordAgainst_[0][0], &wordAgainst_[0][0] + kPowers * kPowers, int8_t(-1)), std::fill(std::begin(slow_), std::end(slow_), -1), std::fill(std::begin(signed_), std::end(signed_), -1), std::fill(std::begin(atWar_), std::end(atWar_), -1);
    const int n = int(data->powers.size());
    for (int p = 0; p < n; ++p) {
        will_[p] = int16_t(data->powers[size_t(p)].will * 10), dread_[p] = int16_t(data->powers[size_t(p)].dread * 10);
        for (int o = 0; o < n; ++o) alarm_[p][o] = int16_t(calm(p, o));
    }
    // What has happened already has left its marks, in its order, and they have faded since.
    int at = data->done.empty() ? day : data->done.front().day;
    auto fade = [&](int until) { for (; at < until; ++at) if (calendar::dateOf(at).day == 1) for (int p = 0; p < n; ++p) for (int o = 0; o < n; ++o) if (alarm_[p][o] > calm(p, o)) alarm_[p][o] = int16_t(std::max(calm(p, o), alarm_[p][o] - 5)); };
    for (auto& b : data->done) {
        fade(b.day);
        const size_t colon = b.fact.find(':');
        const std::string what = b.fact.substr(0, colon), of = colon == std::string::npos ? "" : b.fact.substr(colon + 1);
        if (colon == std::string::npos) {
            if (int r = data->row(b.fact); r >= 0) {
                const Row& a = data->acts[size_t(r)];
                done_[size_t(r)] = b.day;
                if (a.what == Row::Vouch) word_[a.power][a.about[0]] = int16_t(a.size), wordAgainst_[a.power][a.about[0]] = int8_t(a.against);
                if (a.what != Row::Choose) event(a.id, a.power);
            } else for (size_t k = 0; k < chosen_.size(); ++k) if (data->offers[k].id == b.fact) chosen_[k] = b.day;
        } else if (what == "war" || what == "losing" || what == "beaten") {          // whoever runs the war says so in the view
        } else if (what == "broken") { const int p = data->power(of); ++broken_[p], signed_[p] = -1, event(b.fact, p); }
        else if (int q = data->question(of); q >= 0) {
            Crisis& c = crises_[size_t(q)];
            const Question& k = data->questions[size_t(q)];
            c.claimant = int8_t(k.claimant), c.opened = c.moved = b.day;
            if (what == "held") c.stage = Taken, event("march:" + of, c.claimant), event(b.fact, c.claimant);
            if (what == "settled") { c.stage = Settled; if (k.signs) signed_[c.claimant] = b.day; event(b.fact, c.claimant); }
            if (what == "fought") c.stage = Taken, c.fought = 1, event(b.fact, c.claimant);
            if (what == "dropped") c.stage = Dropped, c.from = b.day + 365;
            if (what == "open") c.stage = Talks, c.deed = 1, c.called = 2, c.warned = 1, c.due = std::max(day, b.day + k.days), event("demand:" + of, c.claimant);
        }
    }
    fade(day);
}
namespace {
struct Writer { static constexpr bool reading = false; int version = 3; Seats powers; std::vector<uint8_t> out; bool ok = true; void raw(void* p, size_t n) { auto* b = static_cast<const uint8_t*>(p); out.insert(out.end(), b, b + n); } };
struct Reader { static constexpr bool reading = true; const uint8_t *p, *end; int version = 3; Seats powers; bool ok = true; void raw(void* q, size_t n) { if (size_t(end - p) < n) { ok = false; return; } std::memcpy(q, p, n), p += n; } };
template <class A, int N, class T> void one(A& a, Set<N, T>& s, int old) {      // old: the bytes such a set had until there were more than 32 powers
    if (a.version >= 4) { for (int i = 0; i < s.kWords; ++i) { uint64_t w = s.word(i); a.raw(&w, sizeof w); if constexpr (A::reading) s.word(i, w); } return; }
    uint64_t w = s.word(0);
    a.raw(&w, size_t(old));
    if constexpr (A::reading) s = {}, s.word(0, w);
}
template <class A, class T> void one(A& a, T& v) { static_assert(std::is_trivially_copyable_v<T> && std::has_unique_object_representations_v<T>); a.raw(&v, sizeof v); }
constexpr char kMagic[8] = {'W', 'W', '2', 'S', 'T', 'A', 'T', 'C'};       // B: until 23 December 2026, without the names of the rows. C: with 32 powers at most. E: more, with their names. D: some state has split, and its other half stands behind the powers of the tables; then it goes on like E
template <class A> void rift_(A& a, Data::Rift& r) {
    for (std::string* s : {&r.id, &r.name, &r.leader}) { auto n = uint32_t(s->size()); one(a, n); if (n > 200) { a.ok = false; return; } s->resize(n), a.raw(s->data(), n); }
    auto over = uint8_t(r.over | r.won << 1 | r.regime << 2);
    one(a, r.of), one(a, r.since), one(a, r.will), one(a, r.stays), one(a, r.price), one(a, over), one(a, r.ended), r.over = over & 1, r.won = over >> 1 & 1, r.regime = over >> 2 & 1;
}
uint32_t nameOf(const std::string& s) { uint32_t h = 2166136261u; for (char c : s) h = (h ^ uint8_t(c)) * 16777619u; return h; }
}  // namespace
// The rows of the tables are counted in a saved war, and the tables grow. So their names are saved with it: here, as numbers.
std::vector<uint32_t> States::rowsNamed(int which) const {
    std::vector<uint32_t> l;
    if (which == 0) for (auto& a : data->acts) l.push_back(nameOf(a.id));
    if (which == 1) for (auto& o : data->offers) l.push_back(nameOf(data->acts[size_t(o.row)].id + ":" + o.id));
    if (which == 2) for (auto& m : data->matters) l.push_back(nameOf(m.id));
    if (which == 3) for (auto& p : data->paths) l.push_back(nameOf(p.id));
    if (which == 4) for (auto& s : data->steps) l.push_back(nameOf(s.id));
    return l;
}
// Where each of the rows of a saved war stands today, -1: it is gone. A war of before that day had these rows and no others, in today's order.
std::vector<int> States::rowsOf(const std::vector<uint32_t>& saved, int which, bool names) const {
    std::vector<int> at;
    if (names) {
        std::map<uint32_t, int> now;
        const auto l = rowsNamed(which);
        for (size_t i = 0; i < l.size(); ++i) now[l[i]] = int(i);
        for (uint32_t n : saved) { const auto k = now.find(n); at.push_back(k == now.end() ? -1 : k->second); }
        return at;
    }
    const int de = data->power("DE"), fr = data->power("FR");
    auto old = [&](const Row& a) { return a.step < 0 && !(a.army && data->start >= "1939") && (a.army || a.dice < 1000 || a.power == de || a.power == fr); };          // 1000 and more: out of a folder of data/countries
    if (which == 0) for (size_t i = 0; i < data->acts.size(); ++i) if (old(data->acts[i])) at.push_back(int(i));
    if (which == 1) for (size_t i = 0; i < data->offers.size(); ++i) if (old(data->acts[size_t(data->offers[i].row)])) at.push_back(int(i));
    if (which == 2) for (size_t i = 0; i < data->matters.size(); ++i) if (const auto& m = data->matters[i]; m.power == fr && m.topic != "What the manoeuvres showed" && m.topic != "Young lieutenants" && m.topic != "Motorcycles or pigeons") at.push_back(int(i));
    return at;
}
template <class A> void States::visit(A& a) {
    auto list = [&](auto& v) { auto n = uint32_t(v.size()); one(a, n); if constexpr (A::reading) { if (n > 100000) { a.ok = false; return; } v.resize(n); } for (auto& e : v) one(a, e); };        // of as many rows as the tables had then: load() puts them where they stand now
    one(a, player), one(a, leaning), one(a, begins_), one(a, seed_), list(done_), list(chosen_), list(asked_), list(wait_), list(signed_for_), list(again_), list(picks_);
    auto row = [&](auto* v) { for (int p : a.powers) one(a, v[p]); };
    auto square = [&](auto (&v)[kPowers][kPowers]) { for (int p : a.powers) row(v[p]); };
    auto sets = [&](Bits* v) { for (int p : a.powers) one(a, v[p], 4); };
    for (size_t q = 0; q < (a.version < 4 ? data->table + data->first : crises_.size()); ++q) {
        Crisis& c = crises_[q];
        uint8_t small[] = {uint8_t(c.stage), c.deed, uint8_t(c.claimant), uint8_t(c.host), c.pressed, c.warned, c.fought, c.called, c.order, c.mine, c.rise, c.limit, c.table, c.floor, c.brief};
        one(a, small), one(a, c.opened), one(a, c.due), one(a, c.moved), one(a, c.from), one(a, c.news), row(c.stand), row(c.first), row(c.did);
        a.ok &= small[0] <= Dropped && small[1] < 4;
        c.stage = Stage(small[0]), c.deed = small[1] & 3, c.claimant = int8_t(small[2]), c.host = int8_t(small[3]), c.pressed = small[4], c.warned = small[5], c.fought = small[6], c.called = small[7], c.order = small[8], c.mine = small[9], c.rise = small[10], c.limit = small[11], c.table = small[12], c.floor = small[13], c.brief = small[14], one(a, c.mineDue), one(a, c.riseDue), one(a, c.tableDue);
    }
    square(alarm_), row(will_), row(dread_), square(word_), square(wordAgainst_), row(backed_), row(slow_), one(a, matter_), one(a, matterDue_), one(a, lastAsked_), one(a, books), one(a, alone_, 4), list(settled_), list(extra_), sets(released_), row(broken_), row(signed_), row(atWar_), row(pled_);
    auto fast = uint32_t(boosts_.size());
    one(a, fast);
    if (fast > 1000) { a.ok = false; return; }
    boosts_.resize(fast);
    for (Boost& b : boosts_) one(a, b.power), one(a, b.percent), one(a, b.until);
    auto coming = uint32_t(later_.size());
    one(a, coming);
    if (coming > 1000) { a.ok = false; return; }
    later_.resize(coming);
    for (auto& [day, e] : later_) {
        auto kind = uint8_t(e.kind);
        auto length = uint32_t(e.key.size());
        one(a, day), one(a, kind), one(a, e.a), one(a, e.against), one(a, e.value), one(a, e.quarters);
        if (a.version >= 3) one(a, e.by); else e.by = player;
        one(a, length);
        if (length > 200 || kind >= Effect::kKinds) { a.ok = false; return; }
        e.kind = Effect::Kind(kind), e.key.resize(length), a.raw(e.key.data(), length);
    }
    a.ok &= matter_ >= -1 && matter_ < int(settled_.size());
    auto many = uint32_t(pleas_.size());
    one(a, many);
    if (many > uint32_t(kPowers)) { a.ok = false; return; }
    pleas_.resize(many);
    for (Plea& x : pleas_) one(a, x.due), one(a, x.by), one(a, x.to), one(a, x.ending), one(a, x.order), a.ok &= x.by >= 0 && x.to >= 0 && x.by < kPowers && x.to < kPowers && x.ending < data->endings.size();
    // What has been ordered since the morning and is handed over at the next.
    auto acts = uint32_t(out_.size());
    one(a, acts);
    if (acts > 1000) { a.ok = false; return; }
    out_.resize(acts);
    for (Act& x : out_) {
        uint8_t small[] = {uint8_t(x.by), uint8_t(x.about), uint8_t(x.what)};
        auto length = uint32_t(x.text.size());
        one(a, x.day), one(a, small), one(a, x.question), one(a, x.row), one(a, x.due), one(a, length);
        if (length > 10000) { a.ok = false; return; }
        x.text.resize(length), a.raw(x.text.data(), length);
        x.by = int8_t(small[0]), x.about = int8_t(small[1]), x.what = What(small[2]);
        a.ok &= x.what <= What::Step && (x.what == What::Decree || x.what == What::Order || x.row < int(done_.size())) && x.by >= -1 && x.by < kPowers && x.about >= -1 && x.about < kPowers && x.question >= -1 && x.question < int(crises_.size()) && (x.row >= -1 || x.what == What::Decree || x.what == What::Order);        // an order's `row` is how much: gold that goes is below nothing
    }
    // The last view: a question may be asked about it before the next morning.
    one(a, last_.day), one(a, last_.held, 8), row(last_.border), square(last_.seen);
    for (int p : a.powers) { Side& s = last_.side[p]; uint8_t small[] = {uint8_t(s.level), uint8_t(s.capital), uint8_t(s.beaten)}; one(a, s.day30), one(a, small), one(a, s.foes, 4), one(a, s.lost), one(a, s.land), one(a, s.purse), s.level = Level(small[0] & 3), s.capital = small[1], s.beaten = small[2]; }
}
std::vector<uint8_t> States::save() const {
    Writer w;
    w.out.insert(w.out.end(), kMagic, kMagic + 8);
    if (!data->rifts.empty()) {                                 // D: first who they are
        w.out.back() = 'D';
        auto n = uint32_t(data->rifts.size());
        one(w, n);
        for (auto r : data->rifts) rift_(w, r);
    }
    if (data->own() > 32 || !data->rifts.empty()) {
        if (data->rifts.empty()) w.out.back() = 'E';
        w.version = 4, w.powers = width();
        auto n = uint32_t(data->own()), m = uint32_t(data->questions.size());
        one(w, n);
        for (uint32_t i = 0; i < n; ++i) { uint32_t x = nameOf(data->powers[i].id); one(w, x); }
        one(w, m);
        for (auto& q : data->questions) { uint32_t x = nameOf(q.id); one(w, x); }
    }
    for (int k : {0, 1, 2}) { auto l = rowsNamed(k); auto n = uint32_t(l.size()); one(w, n); for (auto& x : l) one(w, x); }
    const_cast<States*>(this)->visit(w);                        // a Writer changes nothing
    return std::move(w.out);
}
bool States::load(const std::vector<uint8_t>& b, std::shared_ptr<const Data> d, std::string* why) {
    auto later = [&](const char* what) { if (why) *why = std::string("it was saved by a later edition of the game, which knows ") + what + " that this one does not have"; return false; };
    if (b.size() < 8 || std::memcmp(b.data(), kMagic, 7) || !d) return false;
    Reader r{b.data() + 8, b.data() + b.size(), b[7] == 'D' || b[7] == 'E' ? 4 : b[7] == 'C' ? 3 : b[7] == 'B' ? 2 : 0};
    if (!r.version) return false;
    if (b[7] == 'D') {
        uint32_t count = 0;
        one(r, count);
        if (count > uint32_t(kPowers)) return false;
        for (; count; --count) { Data::Rift x; rift_(r, x); if (!r.ok || !(d = divided(*d, x))) return false; }
    }
    States n;
    n.begin(d, 0, 1);
    const States fresh = n;
    std::vector<size_t> since;
    if (r.version >= 4) {                                       // powers and questions are counted all over a saved war: those of today must begin with those it had
        for (const bool who : {true, false}) {
            uint32_t count = 0;
            one(r, count);
            if (!r.ok || count > 100000) return false;
            const char* const news = who ? "governments" : "quarrels between governments";
            if (count > (who ? size_t(d->own()) : d->questions.size())) return later(news);
            for (uint32_t i = 0; i < count; ++i) {
                uint32_t x = 0;
                one(r, x);
                if (x == nameOf(who ? d->powers[i].id : d->questions[i].id)) continue;
                if (who || x != nameOf("")) return later(news);
                since.push_back(i);                             // nothing stood there, and today an attack on a power that has come since
            }
            if (who) r.powers = {int(count), int(d->rifts.size())}; else n.crises_.resize(count);
        }
    }
    std::vector<int> at[3];                                     // acts, offers, matters
    for (int k : {0, 1, 2}) {
        std::vector<uint32_t> names;
        if (r.version >= 3) { uint32_t count = 0; one(r, count); if (count > 100000) return false; names.resize(count); for (auto& x : names) one(r, x); }
        at[k] = n.rowsOf(names, k, r.version >= 3);
    }
    n.visit(r);
    n.crises_.resize(d->questions.size()), n.had = r.powers;
    for (size_t q : since) n.crises_[q] = fresh.crises_[q];
    if (!d->rifts.empty()) for (int p = r.powers.table; p < kHalf; ++p) n.last_.side[p].beaten = true;        // nobody sits there; whoever is new does from the next morning on
    if (!r.ok || n.done_.size() != at[0].size() || n.chosen_.size() != at[1].size() || n.settled_.size() != at[2].size()) return false;
    // Every row goes where it stands today; what is new since then stands as it does in a war that begins.
    auto put = [&](auto& v, const auto& usual, const std::vector<int>& to) { auto all = usual; for (size_t i = 0; i < v.size() && i < to.size(); ++i) if (to[i] >= 0) all[size_t(to[i])] = v[i]; if (v.size() != to.size()) r.ok = false; v = std::move(all); };
    put(n.done_, fresh.done_, at[0]), put(n.asked_, fresh.asked_, at[0]), put(n.wait_, fresh.wait_, at[0]), put(n.signed_for_, fresh.signed_for_, at[0]), put(n.again_, fresh.again_, at[0]), put(n.picks_, fresh.picks_, at[0]);
    put(n.chosen_, fresh.chosen_, at[1]), put(n.extra_, fresh.extra_, at[1]), put(n.settled_, fresh.settled_, at[2]);
    auto now = [&](auto& i, const std::vector<int>& to) { i = std::remove_reference_t<decltype(i)>(i >= 0 && size_t(i) < to.size() ? to[size_t(i)] : -1); };
    for (auto& p : n.picks_) if (p >= 0) now(p, at[1]);
    if (n.matter_ >= 0) { now(n.matter_, at[2]); if (n.matter_ < 0) n.matterDue_ = -1; }
    for (auto& [day, e] : n.later_) if (e.kind == Effect::Done || e.kind == Effect::Rest || e.kind == Effect::Urge) now(e.a, at[0]); else if (e.kind == Effect::Offer) now(e.a, at[1]);
    std::erase_if(n.later_, [](auto& x) { return x.second.a < 0 && (x.second.kind == Effect::Done || x.second.kind == Effect::Rest || x.second.kind == Effect::Urge || x.second.kind == Effect::Offer); });
    for (auto& x : n.out_) if (x.what != What::Decree && x.what != What::Order && x.row >= 0) now(x.row, at[0]);
    n.moved_ = std::move(at[0]);
    const int powers = int(d->powers.size());
    for (Crisis& c : n.crises_) r.ok &= c.claimant >= -1 && c.claimant < powers && c.host >= -1 && c.host < powers && (c.claimant >= 0 || c.stage == Quiet);
    if (!r.ok || r.p != r.end) return false;
    *this = std::move(n);
    return true;
}
uint64_t States::hash() const { uint64_t h = 1469598103934665603ull; for (uint8_t b : save()) h = (h ^ b) * 1099511628211ull; return h; }
}  // namespace states
