// Armies go where they are needed next. When a front has gone quiet, for its enemy has fallen, its armies are taken by rail to the border of the
// enemy that is left, or of the country that is to be attacked: a general staff prepares that for months. Germany took some forty divisions from
// Poland to the west in October 1939. They stand behind the border and attack nobody until it is war with the one they were assembled against.
// And who attacks at all. The countries in plans.tsv begin with intentions of their own (Nation::plans). For all others one rule: the armies of whoever
// marches into another country attack, as many as it takes; those that guard its other borders hold, and so does everybody who is attacked or who
// declares war for somebody else's sake.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
constexpr int kLoad = 4;                                        // divisions a day that begin to load, of one country: two or three through lines with 60 trains a day each. Ours
constexpr int kDays = 5;                                        // from the first train that loads to the last that is empty, over some 1,000 km. Ours, as ride() has it
constexpr int kDeep = 10;                                       // squares behind the border, 80 km, where they lie
constexpr int kFar = 40;                                        // squares
constexpr int kAhead = 240;                                     // days ahead of an attack that is planned
constexpr int kArmy = 8;                                        // divisions an army of the field has, about: from five to twelve in 1939

// What it is when everybody has been called up: before a war most divisions are a third of themselves.
float whole(const Unit& u) { return (float(u.start) / 1000 + float(u.guns) * 0.11f + float(u.tanks) * 0.04f) * (0.5f + float(u.experience) / 1000); }
}  // namespace

// Squares of its own (or a friend's) land at the border of those countries, and how far each other one lies behind it.
std::vector<int> Campaign::borderWith(uint8_t n, Nations whom, std::vector<int16_t>& behind) const {
    const Ground& g = *ground;
    std::vector<int> out;
    behind.assign(g.size(), -1);
    for (int c : g.landCells) if (friends(n, owner[size_t(c)]) && !nobodys(c)) for (int d = 0; d < 8; ++d) if (const int q = g.step(c, d); q >= 0 && g.land[size_t(q)] && whom.has(owner[size_t(q)])) { out.push_back(c), behind[size_t(c)] = 0; break; }
    std::vector<int> line = out;
    for (size_t k = 0; k < line.size(); ++k) if (const int c = line[k]; behind[size_t(c)] < kDeep) for (int d = 0; d < 8; ++d)
        if (const int q = g.step(c, d); q >= 0 && g.land[size_t(q)] && behind[size_t(q)] < 0 && friends(n, owner[size_t(q)])) behind[size_t(q)] = int16_t(behind[size_t(c)] + 1), line.push_back(q);
    return out;
}

// Who may be missed where he is, the book says (supreme.cpp, lets()). Of those:
// Armies with nobody left to fight where they are: no enemy country that still stands within three hundred kilometres. Those nearest first; as many as
// it takes to be two and a half times as strong as everybody they would meet, or all.
std::vector<int32_t> Campaign::spare(uint8_t n, Nations whom, const std::vector<int>& border) const {
    const Ground& g = *ground;
    const bool planned = nations[n].plans;
    std::map<int, int32_t> gone;
    std::vector<std::pair<int, int32_t>> all;
    for (size_t h = 0; h < hqs.size(); ++h) {
        const Hq& q = hqs[h];
        if (q.nation != n || q.held || q.cell < 0 || q.level > 2 || expedition(int(h)) >= 0 || (planned && (q.stance != Stance::Attack || expected(n, q.cell, 15) > 0)) || under_[h].empty()) continue;
        bool army = false, quiet = true;                        // a corps goes with its army
        for (int p = q.parent; p >= 0; p = hqs[size_t(p)].parent) army |= hqs[size_t(p)].level == 2;
        if (q.level == 1 && army) continue;
        for (int c : g.landCells) if (const uint8_t o = owner[size_t(c)]; quiet && enemies(n, o) && !nations[o].fallen && (planned || !whom.has(o))) quiet = g.apart(c, q.cell) > kFar;
        if (!quiet) continue;
        int far = 9999;
        for (int c : border) far = std::min(far, g.apart(c, q.cell));
        all.push_back({far, int32_t(h)});
    }
    std::sort(all.begin(), all.end());
    if (!planned) {
        // Somebody has to stay at the borders of those who would come in for the one attacked, and of its other enemies: the armies nearest to
        // them, but no more than half of all there are.
        float all_ = 0, foe = 0, own = 0, kept = 0;
        std::vector<float> has(kNations), of(hqs.size());
        for (int o = 1; o < here(); ++o) if (!friends(n, uint8_t(o)) && !nations[size_t(o)].name.empty()) has[size_t(o)] = float(force_(n, uint8_t(o)).whole) / 10;
        for (int o = 1; o < here(); ++o) if (whom.has(o)) foe += has[size_t(o)];
        for (auto [far, h] : all) { for (int i : under_[size_t(h)]) of[size_t(h)] += whole(units[size_t(i)]); all_ += of[size_t(h)]; }
        Nations others = nations[n].foes & ~whom;
        for (int o = 1; o < here(); ++o) if (whom.has(o)) for (uint8_t p : wouldFight(n, uint8_t(o))) others.add(p);
        std::vector<uint8_t> stays(hqs.size());
        std::vector<int16_t> behind;
        for (int o = 1; o < here(); ++o) if ((others & ~whom).has(o) && !nations[size_t(o)].fallen && !friends(n, uint8_t(o))) {
            const std::vector<int> there = borderWith(n, Nations{o}, behind);
            for (float at = 0; !there.empty() && at < guard * has[size_t(o)];) {
                int best = -1, near = 9999;
                for (auto [far, h] : all) if (!stays[size_t(h)]) { int d = 9999; for (int c : there) d = std::min(d, g.apart(c, hqs[size_t(h)].cell)); if (d < near) near = d, best = h; }
                if (best < 0 || kept + of[size_t(best)] > all_ / 2) break;
                stays[size_t(best)] = 1, at += of[size_t(best)], kept += of[size_t(best)];
            }
        }
        std::vector<int32_t> out;
        for (auto& d : deployments) if (d.nation == n) for (int32_t h : d.hqs) own += of[size_t(h)], stays[size_t(h)] = 1;
        for (auto [far, h] : all) if (!stays[size_t(h)] && own <= enough * foe && lets(n, h, whom, gone)) own += of[size_t(h)], out.push_back(h);
        return out;
    }
    float foe = 0, own = 0;
    for (int o = 1; o < here(); ++o) if (whom.has(o) || (enemies(n, uint8_t(o)) && !nations[size_t(o)].fallen)) foe += float(force_(n, uint8_t(o)).strength) / 10;
    for (auto& d : deployments) if (d.nation == n) for (int32_t h : d.hqs) for (int i : under_[size_t(h)]) own += power(units[size_t(i)], true);
    std::vector<int32_t> out;
    for (auto [far, h] : all) {
        if (own > 2.5f * foe) break;
        if (!lets(n, h, whom, gone)) continue;
        for (int i : under_[size_t(h)]) own += power(units[size_t(i)], true);
        out.push_back(h);
    }
    return out;
}

// Where they stand goes by how strong the country beyond is for each square of the border; three times that where it is to be attacked. thrust: what is fast goes as near to that place as it can.
void Campaign::posts(Deployment& d, Nations foes, int thrust, std::vector<uint8_t>& faces) const {
    const Ground& g = *ground;
    const uint8_t n = d.nation;
    std::vector<int16_t> behind;
    const std::vector<int> all = borderWith(n, d.against | foes, behind);
    faces.assign(d.hqs.size(), 0);
    if (all.empty()) return;
    std::vector<float> strong(kNations), need(all.size()), stands(all.size());
    std::vector<int> wide(kNations);
    std::vector<uint8_t> whose(all.size());
    for (int o = 1; o < here(); ++o) if (((d.against | foes).has(o))) strong[size_t(o)] = float(force_(n, uint8_t(o)).strength) / 10;
    for (size_t k = 0; k < all.size(); ++k) for (int e = 0; e < 8; ++e) if (const int q = g.step(all[k], e); q >= 0) if (const uint8_t o = owner[size_t(q)]; g.land[size_t(q)] && ((d.against | foes).has(o)) && (!whose[k] || d.against.has(o))) whose[k] = o;
    for (uint8_t o : whose) ++wide[o];
    // Through somebody at another: that one's armies come to meet him there, so they count as well.
    float beyond_ = 0;
    if (thrust >= 0) for (int o = 1; o < here(); ++o) if (foes.has(o) && !d.against.has(o)) beyond_ += strong[size_t(o)];
    int gap_ = 0;
    for (uint8_t o : whose) gap_ += d.against.has(o);
    for (size_t k = 0; k < all.size(); ++k) need[k] = d.against.has(whose[k]) ? 3 * ((strong[whose[k]] + 5) / float(std::max(6, wide[whose[k]])) + beyond_ / float(std::max(6, gap_))) : (strong[whose[k]] + 5) / float(std::max(6, wide[whose[k]]));
    auto put = [&](int cell, float strength) { for (size_t k = 0; k < all.size(); ++k) if (g.apart(all[k], cell) <= 6) stands[k] += strength; };
    std::vector<uint8_t> goes(units.size());
    for (int32_t h : d.hqs) for (int i : under_[size_t(h)]) goes[size_t(i)] = 1;
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; !goes[i] && u.inField() && friends(n, u.nation) && behind[size_t(u.cell)] >= 0) put(u.cell, power(u, true));
    for (size_t a = 0; a < d.hqs.size(); ++a) {
        const int32_t h = d.hqs[a];
        float own = 0, fast = 0;
        for (int i : under_[size_t(h)]) { const float p = power(units[size_t(i)], true); own += p, fast += types[size_t(units[size_t(i)].type)].motorised ? p : 0; }
        if (a < d.place.size()) {
            put(d.place[a], own);
            for (size_t k = 0; k < all.size(); ++k) if (all[k] == d.place[a]) faces[a] = whose[k];
            continue;
        }
        // Where a line leads that is open from where it stands now.
        std::vector<uint8_t> line(g.size());
        std::vector<int> queue;
        for (int y = -6; y <= 6; ++y) for (int x = -6; x <= 6; ++x) if (const int qx = g.x(hqs[size_t(h)].cell) + x, qy = g.y(hqs[size_t(h)].cell) + y; qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) if (const int c = qy * g.w + qx; g.rail[size_t(c)] && track[size_t(c)] >= 100 && friends(n, owner[size_t(c)]) && !hostileNear(c, n)) line[size_t(c)] = 1, queue.push_back(c);
        for (size_t i = 0; i < queue.size(); ++i) for (int e = 0; e < 8; ++e) if (g.rail[size_t(queue[i])] >> e & 1) if (const int c = g.step(queue[i], e); c >= 0 && !line[size_t(c)] && track[size_t(c)] >= 100 && friends(n, owner[size_t(c)]) && !hostileNear(c, n)) line[size_t(c)] = 1, queue.push_back(c);
        std::vector<uint8_t> there(all.size());
        for (size_t k = 0; k < all.size(); ++k) for (int y = -4; y <= 4 && !there[k]; ++y) for (int x = -4; x <= 4 && !there[k]; ++x) if (const int qx = g.x(all[k]) + x, qy = g.y(all[k]) + y; qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) there[k] = line[size_t(qy * g.w + qx)];
        for (size_t k = 0; k < all.size(); ++k) if (!there[k]) need[k] = std::min(need[k], 1e-3f);
        size_t best = 0;
        auto worth = [&](size_t k) { return need[k] / (20 + stands[k]) / (1 + float(g.apart(all[k], hqs[size_t(h)].cell)) / 100); };          // the nearer of two that are alike
        for (size_t k = 1; k < all.size(); ++k) if (worth(k) > worth(best)) best = k;
        if (thrust >= 0 && fast > 0.3f * own) {
            size_t near = all.size();
            for (size_t k = 0; k < all.size(); ++k) if (there[k] && d.against.has(whose[k]) && (near == all.size() || g.metres(all[k], thrust) < g.metres(all[near], thrust))) near = k;
            if (near < all.size()) best = near;
        }
        put(all[best], own), d.place.push_back(all[best]), faces[a] = whose[best];
    }
}

bool Campaign::assemble(Nations against, int32_t when, uint8_t n) {
    if (!n) n = player;
    if (!n || !against || nations[n].fallen) return false;
    auto resolve = [&](const Deployment& d) { return std::any_of(resolves.begin(), resolves.end(), [&](auto& r) { return r.nation == d.nation && r.hour == d.hour && r.against == d.against; }); };
    Deployment* mine = nullptr;
    for (auto& d : deployments) if (d.nation == n && !resolve(d)) mine = &d;            // what has been resolved has armies of its own: gather()
    Nations foes;
    for (int o : at_war_) if (enemies(n, uint8_t(o)) && !nations[size_t(o)].fallen) foes.add(o);
    std::vector<int16_t> behind;
    const std::vector<int> aim = borderWith(n, against, behind), all = borderWith(n, against | foes, behind);
    Deployment d;
    if (mine) d = *mine;
    const bool other = bool(against & ~d.against & ~foes);            // somebody else is to be attacked: they are shared out anew
    if (other) d.place.clear();
    d.hour = when, d.nation = n, d.against = against;
    for (int32_t h : spare(n, against, aim.empty() ? all : aim)) if (std::find(d.hqs.begin(), d.hqs.end(), h) == d.hqs.end()) d.hqs.push_back(h);
    if (d.hqs.empty() || all.empty()) return false;
    if (const size_t had = d.place.size(); had < d.hqs.size()) {
        std::vector<uint8_t> faces;
        posts(d, foes, -1, faces);
        for (size_t a = had; a < d.hqs.size(); ++a) {
            const int32_t h = d.hqs[a];
            told(under_[size_t(h)], d.place[a]);
            // Until it is war with those over there they hold; what they had set out to do is done.
            for (size_t c = 0; c < hqs.size(); ++c) if (Hq& q = hqs[c]; (int32_t(c) == h || q.parent == h) && !q.held)
                q.stance = Stance::Hold, q.legs.clear(), q.leg = 0, q.plan = Hq::Line, q.objective = -1, q.options.clear(), q.until = hour;
            say(Event::Note, n, hqs[size_t(h)].cell, 1, hqs[size_t(h)].name + " goes by rail to the border of " + nations[faces[a]].name, true).hq = h;
        }
    }
    if (mine) *mine = std::move(d); else deployments.push_back(std::move(d));
    return true;
}

void Campaign::halt(Nations against, uint8_t n) {
    if (!n) n = player;
    std::erase_if(deployments, [&](const Deployment& d) { return d.nation == n && d.against == against; });
}

// Once a day: what is planned, whose war has begun, and who loads today.
void Campaign::assemblies() {
    for (int i = 1; i < here(); ++i) {
        const auto n = uint8_t(i);
        const bool planned = nations[n].plans;
        if ((planned && !war(n)) || nations[n].fallen) continue;
        int32_t when = -1;
        Nations whom;
        // Its government has put a claim and called up reservists for it: the staffs do not wait for the day of the attack.
        if (!planned && cabinets && cabinets.power[n] >= 0) for (size_t q : cabinets.data->asked) {
            const auto& k = cabinets.states.crisis(int(q));
            const int target = cabinets.data->questions[q].target;
            if (k.claimant != cabinets.power[n] || !k.called || target < 0 || k.stage < states::States::Asked || k.stage > states::States::Conference) continue;
            if (const uint8_t o = cabinets.nation[size_t(target)]; o && o != n && !enemies(n, o)) whom.add(o), when = k.due * 24;
        }
        for (auto& t : timeline) if (!t.done && t.nation == n && t.what == Turn::Enter && t.against && t.choice >= 0 && t.hour > hour && t.hour < hour + kAhead * 24 && !enemies(n, t.against) && std::none_of(resolves.begin(), resolves.end(), [&](auto& r) { return r.nation == n && r.against.has(t.against); }))
            whom.add(t.against), when = when < 0 ? t.hour : std::min(when, t.hour);
        bool over = false;                                      // one of its wars is
        for (int o : at_war_) over |= enemies(n, uint8_t(o)) && nations[size_t(o)].fallen;
        if (!whom && over) for (int o : at_war_) if (enemies(n, uint8_t(o)) && !nations[size_t(o)].fallen) whom.add(o);
        // One war after the other: as long as an army of its own still attacks somebody who stands, all stay with that.
        for (auto& q : hqs) if (whom && q.nation == n && q.level == 2 && q.stance == Stance::Attack && q.cell >= 0)
            for (int c : ground->landCells) if (const uint8_t o = owner[size_t(c)]; enemies(n, o) && !nations[o].fallen && ground->apart(c, q.cell) <= kFar) { whom = {}; break; }
        if (whom) assemble(whom, when, n);
        else if (!planned && !war(n)) std::erase_if(deployments, [&](const Deployment& d) {     // called off: they stand as in peace again
            if (d.nation != n) return false;
            for (size_t c = 0; c < hqs.size(); ++c) for (int32_t h : d.hqs) if ((int32_t(c) == h || hqs[c].parent == h) && !hqs[c].held) hqs[c].stance = Stance::Stand;
            return true;
        });
    }
    std::erase_if(deployments, [&](Deployment& d) {
        // An army is let go when it is war with a country at whose border it stands and with which there was none.
        std::vector<int16_t> behind;
        for (size_t k = d.hqs.size(); k-- > 0;) {
            bool begun = false;
            for (int y = -kDeep; y <= kDeep && !begun; ++y) for (int x = -kDeep; x <= kDeep && !begun; ++x) {
                const int qx = ground->x(d.place[k]) + x, qy = ground->y(d.place[k]) + y;
                if (qx < 0 || qy < 0 || qx >= ground->w || qy >= ground->h) continue;
                const uint8_t o = law[size_t(qy * ground->w + qx)];
                begun = enemies(d.nation, o) && nations[o].warSince >= 0 && nations[o].warSince > hour - 48;
            }
            if (!begun) continue;
            for (size_t c = 0; c < hqs.size(); ++c) if (Hq& q = hqs[c]; (int32_t(c) == d.hqs[k] || q.parent == d.hqs[k]) && !q.held) {
                q.stance = Stance::Attack, q.until = hour;
                if (q.asked < hour - 24) q.leave = Hq::Unsaid, q.wants = Hq::Nothing, q.asked = -1;      // what he said on the eve holds
            }
            d.hqs.erase(d.hqs.begin() + long(k)), d.place.erase(d.place.begin() + long(k));
        }
        return d.hqs.empty() || nations[d.nation].fallen;
    });
    // Those with a day load first; all of one country share its trains.
    std::vector<int> today(kNations);
    for (const bool dated : {true, false}) for (auto& d : deployments) if ((d.hour >= 0) == dated) deploy(d, today[d.nation]);
}

void Campaign::outbreak(uint8_t by, uint8_t against, bool attacks) {
    // War is itself the order to call up everybody, for him who thought he could do with what he had and for him who was surprised.
    // But nobody calls up everybody against a country an ocean away that has no soldier here.
    if (std::max(by, against) >= here()) return;
    for (uint8_t n : {by, against}) if (!nations[n].fallen) if (const auto all = std::count_if(waves.begin(), waves.end(), [&](const Wave& w) { return w.nation == n; }); all && called(n) + 1 < all) callUp(n, int(all) - 1);
    for (uint8_t n : {by, against}) if (!nations[n].plans) for (Hq& q : hqs) if (q.nation == n && q.stance == Stance::Stand && !q.held) q.stance = Stance::Hold, q.until = hour;
    if (!attacks || nations[by].plans || nations[against].fallen) return;
    // Resolved and gathered for: those go, by the way that was resolved, and nobody else (resolve.cpp). The first of several countries lets them all go.
    for (Resolve& r : resolves) if (r.nation == by && r.against.has(against)) { if (r.begun < 0) r.begun = hour, release(Resolve(r)); return; }
    std::vector<int16_t> behind;
    const std::vector<int> border = borderWith(by, Nations{against}, behind);
    if (border.empty()) return;                                 // over the sea nobody marches
    std::vector<int32_t> go = spare(by, Nations{against}, border);
    std::erase_if(deployments, [&](const Deployment& d) { if (d.nation != by || !d.against.has(against)) return false; go.insert(go.end(), d.hqs.begin(), d.hqs.end()); return true; });
    for (int32_t h : go) for (size_t c = 0; c < hqs.size(); ++c) if (Hq& q = hqs[c]; (int32_t(c) == h || q.parent == h) && !q.held) {
        q.stance = Stance::Attack, q.legs.clear(), q.leg = 0, q.plan = Hq::None, q.objective = -1, q.options.clear(), q.until = hour;
        if (q.asked < hour - 24) q.leave = Hq::Unsaid, q.wants = Hq::Nothing, q.asked = -1;      // another war for this army: it asks anew, unless he has told it on the eve what to do
    }
}

// Armies for the field. In peace some countries have one staff over all their divisions; in a war every general staff forms armies of those that stand
// near one another. Which ones they would have been is not in the files, so they have numbers only, from west to east or from north to south. Ours.
void Campaign::fieldArmies() {
    const Ground& g = *ground;
    struct Piece { int cell, divisions, corps, unit; };
    for (size_t h = 0, old = hqs.size(); h < old; ++h) {
        if (hqs[h].level < 2 || nations[hqs[h].nation].plans) continue;
        std::vector<Piece> all;
        std::vector<int> armies;
        auto below = [&](int hq, auto&& self) -> int { int n = 0; for (auto& u : units) n += u.hq == hq && u.start >= 9000; for (size_t k = 0; k < old; ++k) if (hqs[k].parent == hq) n += self(int(k), self); return n; };
        for (size_t k = 0; k < old; ++k) if (hqs[k].parent == int(h) && hqs[k].cell >= 0) { if (hqs[k].level == 2) armies.push_back(int(k)); else if (hqs[k].level == 1) all.push_back({hqs[k].cell, std::max(1, below(int(k), below)), int(k), -1}); }
        for (size_t i = 0; i < units.size(); ++i) if (units[i].hq == int(h) && units[i].cell >= 0) all.push_back({units[i].cell, units[i].start >= 9000 ? 1 : 0, -1, int(i)});
        auto give = [&](const Piece& p, int hq) { if (p.corps >= 0) hqs[size_t(p.corps)].parent = int16_t(hq); else units[size_t(p.unit)].hq = int16_t(hq); };
        if (!armies.empty()) {                                  // what hangs beside its armies goes to the nearest
            for (auto& p : all) give(p, *std::min_element(armies.begin(), armies.end(), [&](int a, int b) { return g.metres(hqs[size_t(a)].cell, p.cell) < g.metres(hqs[size_t(b)].cell, p.cell); }));
            continue;
        }
        int sum = 0, number = 0;
        for (auto& p : all) sum += p.divisions;
        if (all.empty() || (hqs[h].level == 2 && sum <= kArmy * 3 / 2)) continue;
        // Halved across the longer way until each half is an army.
        auto part = [&](std::vector<Piece> some, int n, auto&& self) -> void {
            if (n > kArmy * 3 / 2 && some.size() > 1) {
                auto [a, b] = std::minmax_element(some.begin(), some.end(), [&](auto& p, auto& q) { return g.x(p.cell) < g.x(q.cell); });
                auto [c, d] = std::minmax_element(some.begin(), some.end(), [&](auto& p, auto& q) { return g.y(p.cell) < g.y(q.cell); });
                const bool across = g.x(b->cell) - g.x(a->cell) >= g.y(d->cell) - g.y(c->cell);
                std::stable_sort(some.begin(), some.end(), [&](auto& p, auto& q) { return across ? g.x(p.cell) < g.x(q.cell) : g.y(p.cell) > g.y(q.cell); });
                size_t k = 0;
                int first = 0;
                while (k + 1 < some.size() && (!k || first * 2 < n)) first += some[k++].divisions;
                self({some.begin(), some.begin() + long(k)}, first, self), self({some.begin() + long(k), some.end()}, n - first, self);
                return;
            }
            double x = 0, y = 0;
            for (auto& p : some) x += g.x(p.cell), y += g.y(p.cell);
            x /= double(some.size()), y /= double(some.size());
            Hq q;
            ++number;
            q.id = hqs[h].id + ".field" + std::to_string(number), q.name = std::to_string(number) + (number % 10 == 1 && number != 11 ? "st" : number % 10 == 2 && number != 12 ? "nd" : number % 10 == 3 && number != 13 ? "rd" : "th") + " Field Army";
            q.nation = hqs[h].nation, q.level = 2, q.parent = int16_t(h);
            q.cell = std::min_element(some.begin(), some.end(), [&](auto& a, auto& b) { return std::hypot(g.x(a.cell) - x, g.y(a.cell) - y) < std::hypot(g.x(b.cell) - x, g.y(b.cell) - y); })->cell;
            for (auto& p : some) give(p, int(hqs.size()));
            hqs.push_back(std::move(q));
        };
        hqs[h].level = 3;
        part(std::move(all), sum, part);
    }
}

void Campaign::deploy(Deployment& d, int& today) {
    const Ground& g = *ground;
    Nations whom = d.against;
    for (int o : at_war_) if (enemies(d.nation, uint8_t(o)) && !nations[size_t(o)].fallen) whom.add(o);
    std::vector<int16_t> behind;
    borderWith(d.nation, whom, behind);
    std::vector<uint8_t> full(g.size());
    for (auto& u : units) if (!u.gone_() && u.state != State::Mobilising) if (const int c = u.train != Rail::None || u.mission == Mission::Withdraw ? u.target : u.cell; c >= 0) ++full[size_t(c)];
    std::vector<int32_t> net;
    for (size_t k = 0; k < d.hqs.size(); ++k) for (int i : under_[size_t(d.hqs[k])]) {
        Unit& u = units[size_t(i)];
        const Type& t = types[size_t(u.type)];
        const int place = d.place[k];                           // the older classes stay behind as occupation troops
        if (!u.inField() || u.held || u.state != State::Ready || u.train != Rail::None || t.local || t.kind == Type::Fortress || u.experience < 400 || hostileNear(u.cell, u.nation)) continue;
        if (g.apart(u.cell, place) <= kDeep + 5 && behind[size_t(u.cell)] >= 0) continue;                      // it is there
        if (u.mission == Mission::Withdraw && u.target >= 0 && u.target != u.cell && g.apart(u.target, place) <= kDeep && !u.path.empty()) { u.detached = std::max(u.detached, hour + 48); continue; }        // on the road to it
        int best = -1;
        double far = 1e18;
        for (int y = -kDeep; y <= kDeep; ++y) for (int x = -kDeep; x <= kDeep; ++x) {
            const int qx = g.x(place) + x, qy = g.y(place) + y;
            if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
            const int c = qy * g.w + qx, deep = behind[size_t(c)];
            if (deep < (t.motorised ? 3 : 1) || full[size_t(c)] >= 3 || !g.land[size_t(c)]) continue;                // fast troops farther back: they have to come through the others
            if (const double m = g.metres(c, place) + (g.rail[size_t(c)] ? 0 : 6000); m < far) far = m, best = c;
        }
        if (best < 0 || !g.byLand(u.cell, best)) continue;      // over the sea they go by allies.cpp
        if (g.apart(u.cell, best) > 8) {
            if (today >= kLoad) continue;
            if (net.empty()) net = lines(d.nation);
            if (entrain(i, best, &net)) { ++today, ++full[size_t(best)], u.detached = hour + 24 * (kDays + 3); continue; }
            if (g.apart(u.cell, best) > 60) continue;           // too far to walk; tomorrow there may be a train
        }
        ++full[size_t(best)], u.detached = hour + 48;
        send(u, Mission::Withdraw, best, 0);
    }
}

Assembly Campaign::assembly(Nations against, int32_t when, uint8_t n) const {
    if (!n) n = player;
    Assembly a;
    std::vector<int16_t> behind;
    const std::vector<int> border = borderWith(n, against, behind);
    std::vector<uint8_t> goes(units.size());
    for (int32_t h : spare(n, against, border)) for (int i : under_[size_t(h)]) goes[size_t(i)] = 1;
    for (auto& d : deployments) if (d.nation == n) for (int32_t h : d.hqs) for (int i : under_[size_t(h)]) goes[size_t(i)] = 1;
    for (size_t i = 0; i < units.size(); ++i) {
        const Unit& u = units[i];
        if (u.nation != n || !u.inField() || types[size_t(u.type)].local) continue;
        const bool there = u.train == Rail::None && behind[size_t(u.cell)] >= 0;
        a.there += there, a.riding += !there && (u.train != Rail::None || u.mission == Mission::Withdraw) && u.target >= 0 && behind[size_t(u.target)] >= 0;
        a.wanted += goes[i] || there;
    }
    const int days = (when - hour) / 24;
    a.byThen = std::min(a.wanted, a.there + (days >= kDays ? a.riding : 0) + kLoad * std::max(0, days - kDays));
    return a;
}
}  // namespace campaign
