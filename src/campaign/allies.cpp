// Troops for an ally over the sea. A government at war weighs once a day how many divisions go to an ally's land: which are ready and trained, what has to stay at home, what it has promised, how the ally
// fares, and how many ships and harbours can carry and feed them. They go by the voyages of sea.cpp, stand there under a staff of their own on a stretch of the ally's front (front.cpp), and come home when
// they are cut off, when the ally gives up, or when there is peace. No date brings anybody. docs/campaign.md, "Troops for an ally over the sea"; which numbers are ours is said there too.
#include "campaign.hpp"
#include <algorithm>
#include <functional>
#include <cmath>

namespace campaign {
bool walled(const Campaign&, uint8_t nation, navy::Point, const std::function<int(navy::Point)>& quay);         // landing.cpp
namespace {
constexpr int kBar = 60, kBarPressed = 45;                      // per cent of its men a division has that is fit to go; and when the ally's front breaks
constexpr int kSchooled = 500;                                  // Unit::experience of whoever goes
constexpr int kKeeps = 40, kKeepsPressed = 20;                  // tenths of divisions that guard the country while nobody stands across the water: who is trained counts whole, who is under arms and not trained
constexpr int kRaw = 3, kForming = 5;                           // a third, who has only been called up a fifth. Fitted to the autumn of 1939, when all four that were ready went
constexpr int kAcross = 80;                                     // and so many more once the enemy holds the coast across it; and more for each division he has there
constexpr int kNarrow = 20;                                     // squares, 160 km: across the water
constexpr int kNear = 40;                                       // squares, 320 km: whoever stands so near an ally's land stands against him
constexpr int kPlan = 320;                                      // tenths of divisions for an ally with the strongest word: the 32 of the plan of February 1940
constexpr int kBase = 6, kFirst = 6;                            // days in which the depots, lorries and railwaymen for one more division are landed; and before the first. Fitted to October 1939
constexpr int kReady = 4, kSlow = 28;                           // for so many divisions they lie ready in peace; for each one more they come out of the works in so many days. Fitted to the winter of 1939
constexpr int kBare = 30;                                       // tenths of divisions that go without them when the ally's front breaks
constexpr int kFeeds = 10;                                      // tenths of a division for each size of a harbour
constexpr int kRisk = 25, kRiskPressed = 120;                   // thousandths of the men who may be lost on the way: more, and nobody sails; and when the ally's front breaks
constexpr int kLand = 15;                                       // thousandths of an ally's land in the enemy's hands: his front breaks
constexpr int kLoads = 2;                                       // divisions a day that are sent to the quays
constexpr int kStrikes = 72;                                    // hours a blow of its staff's own lasts at the most before the stretch is manned again
constexpr int kColumn = 2;                                      // divisions at sea or on the way to the quays at a time, for a land of its own
constexpr int kQuay = 500;                                      // tons a day: a harbour where a division is landed with all it has
constexpr float kEats = 150;                                    // tons a day of one more in a fight
constexpr int kStale = 45 * 24;                                // hours after which the player's yes is no longer taken for one, if nobody has sailed on it
constexpr int kPatience = 45 * 24;                              // hours after which whoever finds no ship in peace has come home somehow
int size(const Type& t) { return t.men >= 9000 ? 10 : 3; }      // tenths of a division
std::string people(const std::string& n) {
    static const std::pair<const char*, const char*> all[] = {{"United Kingdom", "British"}, {"France", "French"}, {"Germany", "German"}, {"Italy", "Italian"}, {"Soviet Union", "Soviet"}, {"Poland", "Polish"}, {"Spain", "Spanish"}};
    for (auto& [a, b] : all) if (n == a) return b;
    return n;
}
std::string the(const std::string& n) { return n.starts_with("United ") || n.starts_with("Soviet ") || n == "Netherlands" ? "the " + n : n; }
std::string roman(int n) { static const char* const r[] = {"I", "II", "III", "IV", "V", "VI", "VII", "VIII", "IX", "X", "XI", "XII"}; return n >= 1 && n <= 12 ? r[n - 1] : std::to_string(n); }
}  // namespace

int Campaign::seat(uint8_t n) const {
    // A government that has left its capital for another town while its country is at war with itself.
    if (const Split* s = splits.empty() ? nullptr : splitOf(n); s && n == s->half[0] && cabinets) if (const Schism* r = rowOf(*s); r && !r->leaves.empty())
        if (const int act = cabinets.data->row(r->leaves); act >= 0 && cabinets.states.doneOn(act) >= s->since) for (auto& t : r->towns) if (t.name == r->seatState && owner[size_t(t.cell)] == n) return t.cell;
    for (auto& q : ground->cities) if (q.capital && country(q) == n) return q.cell;
    // The other half of a state has no capital on the map: the seat its table names, or its largest town.
    if (const Split* s = splits.empty() ? nullptr : splitOf(n)) {
        if (const Schism* r = rowOf(*s)) for (auto& t : r->towns) if (t.name == (n == s->half[1] ? r->seat : r->seatState)) return t.cell;
        if (const Schism* r = rowOf(*s)) for (auto& q : ground->cities) if (n == s->half[1] && !q.suburb && english(q.name) == r->seat && country(q) == n) return q.cell;
        const City* best = nullptr;
        for (auto& q : ground->cities) if (country(q) == n && (!best || q.people > best->people)) best = &q;
        if (best) return best->cell;
    }
    return -1;
}
int Campaign::expedition(int h) const {
    for (int k = 0; h >= 0 && k < 6; h = hqs[size_t(h)].parent, ++k) for (size_t i = 0; i < overseas.size(); ++i) if (overseas[i].hq == h) return int(i);
    return -1;
}

// Whoever stands in an ally's land over the sea, whatever staff he is under: which of `overseas` that is, -1. At home, and on board, nobody is a guest.
int Campaign::guest(const Unit& u) const {
    if (u.gone_() || u.state == State::OnShip || law[size_t(u.cell)] == u.nation) return -1;
    if (const int k = expedition(u.hq); k >= 0) return k;
    if (types[size_t(u.type)].kind == Type::Fortress || types[size_t(u.type)].local) return -1;
    // By land alone Alexandria hangs together with Calais, through Turkey: whoever stands in the desert is no guest of somebody in Europe. Three divisions in Egypt kept those at home from France.
    auto far = [&](int a, int b) { return ground->south() && ground->desert[size_t(a)] != ground->desert[size_t(b)]; };
    for (size_t k = 0; k < overseas.size(); ++k) if (const Overseas& f = overseas[k]; f.nation == u.nation && f.begun() && f.place >= 0 && ground->byLand(u.cell, f.place) && !far(u.cell, f.place) && (seat(u.nation) < 0 || !ground->byLand(u.cell, seat(u.nation)))) return int(k);
    return -1;
}
// What the depots over there carry after so many days, tenths of divisions.
int Campaign::depots(int days, bool pressed) const {
    const int soon = std::clamp((days - kFirst) / kBase, 0, kReady);
    return (soon + (soon == kReady ? std::min(3000, (days - kFirst - kReady * kBase) / kSlow) : 0)) * 10 + (pressed && days > kFirst ? kBare : 0);
}

// ---- What it weighs -----------------------------------------------------------------------------------------------
Campaign::Weighed Campaign::weighAlly(uint8_t n, uint8_t host) const {
    Weighed w;
    const Ground& g = *ground;
    const int home = seat(n), his = seat(host);
    auto no = [&](Overseas::Why y) { w.why = y; return w; };
    if (!sea || home < 0 || his < 0 || !friends(n, host) || !war(n) || !war(host) || nations[n].fallen || nations[host].fallen || !(nations[n].foes & nations[host].foes)) return no(Overseas::Peace);
    if (g.sheet(home) || g.sheet(his)) return no(Overseas::ByLand);       // nobody goes to Asia's chart over the sea yet: docs/asia.md, row H
    const std::vector<uint8_t> mine = landOf(n, {home});
    if (mine[size_t(his)]) return no(Overseas::ByLand);
    Nations foes;
    int word = 0;
    for (int o : at_war_) if (enemies(n, uint8_t(o)) && enemies(host, uint8_t(o)) && !nations[size_t(o)].fallen) {
        foes.add(o);
        word = std::max(word, !cabinets ? 15 : cabinets.power[n] < 0 || cabinets.power[host] < 0 ? 0 : cabinets.states.word(cabinets.power[n], cabinets.power[host], cabinets.power[o]));
    }
    if (!foes) return no(Overseas::Peace);
    w.word = word;
    // The ground, once over: where the enemy is near the ally's land, near our own, and how much of the ally's he has.
    std::vector<uint8_t> toHim(g.size()), toUs(g.size());
    std::vector<uint8_t> closeBy(g.size());                     // of his coast: whoever would have to come over the water himself
    int whole = 0, taken = 0;
    auto around = [&](std::vector<uint8_t>& in, int c, int r) { for (int y = std::max(0, g.y(c) - r); y <= std::min(g.h - 1, g.y(c) + r); ++y) std::fill_n(in.begin() + long(y * g.w + std::max(0, g.x(c) - r)), size_t(std::min(g.w - 1, g.x(c) + r) - std::max(0, g.x(c) - r) + 1), uint8_t(1)); };
    for (int c : g.landCells) {
        if (law[size_t(c)] == host) { ++whole, taken += enemies(host, owner[size_t(c)]); if (g.x(c) % 4 == 0 && g.y(c) % 4 == 0) around(toHim, c, kNear); if (g.x(c) % 2 == 0 && g.y(c) % 2 == 0) around(closeBy, c, kNarrow); }
        if (mine[size_t(c)] && law[size_t(c)] == n && g.x(c) % 2 == 0 && g.y(c) % 2 == 0) around(toUs, c, kNarrow);
    }
    int across = 0, land = 0, forming = 0;                                   // his divisions by our own land over water; and with a border between us
    bool coast = false;
    for (int c : g.landCells) if (toUs[size_t(c)] && enemies(n, owner[size_t(c)])) { coast = true; if (mine[size_t(c)]) land = 1; for (int d = 0; d < 8 && !land; ++d) if (const int q = g.step(c, d); q >= 0 && mine[size_t(q)]) land = 1; }
    double foe = 0, ours = 0;
    // Where a front runs or could: what hangs together with his capital over his friends' land and the enemy's. Whoever stands elsewhere would have to come over the water, or through a neutral country.
    std::vector<uint8_t> front(g.size());
    {
        std::vector<int32_t> queue{int32_t(his)};
        front[size_t(his)] = 1;
        for (size_t k = 0; k < queue.size(); ++k) for (int d = 0; d < 8; ++d) if (const int q = g.step(queue[k], d); q >= 0 && !front[size_t(q)] && g.land[size_t(q)] && (friends(host, owner[size_t(q)]) || foes.has(owner[size_t(q)]))) front[size_t(q)] = 1, queue.push_back(q);
    }
    std::vector<uint8_t> there = landOf(host, {his});
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; !u.gone_() && u.state != State::Mobilising) {
        const Type& t = types[size_t(u.type)];
        if (foes.has(u.nation) || u.nation == n) continue;
        if (t.local) continue;
        if (u.inField() && there[size_t(u.cell)] && friends(host, u.nation)) ours += potential(u);
    }
    for (auto& q : believed(n, true)) if (foes.has(q.nation)) foe += q.whole / 10.0 * (!front[size_t(q.cell)] ? closeBy[size_t(q.cell)] ? 0.3 : 0.0 : toHim[size_t(q.cell)] ? 1.0 : 0.4), across += toUs[size_t(q.cell)] ? q.size : 0;
    w.lost = !friends(host, owner[size_t(his)]) || taken * 3 > whole;
    w.pressed = taken * 1000 > whole * kLand;
    const double need = std::clamp(foe / std::max(1.0, ours), 0.2, 1.5);
    w.need = int(std::lround(need * 100));
    w.want = int16_t(std::lround(kPlan * std::min(word, 20) / 20 * need));
    int sent = 0;                                               // its government has resolved to do more for him: paths.cpp
    for (auto& s : sends_) if (s.nation == n && s.host == host) sent = s.many * 10;
    w.want = int16_t(w.want + sent);
    if (word < 10 || foe <= 0) w.want = 0;
    // How many stay, and how many the other fronts leave for him, is the supreme command's to say.
    const Book* b = bookOf(n);
    int shore = 0, share_ = 1 << 20;
    bool held = false;
    if (b) for (auto& t : b->theatres) {
        if (t.kind == command::Kind::Shore) shore += int(int64_t(t.line.needs) * 10 / b->unit);
        if (t.kind == command::Kind::Abroad && t.foe == host) share_ = int(int64_t(t.line.wants - t.now + b->unit / 2) * 10 / b->unit), held = !t.line.worth;
    }
    const int keeps = b ? b->keeps : kKeeps;
    w.keep = int16_t((w.pressed ? std::min(keeps, std::max(keeps / 2, kKeepsPressed)) : keeps) + (coast ? shore ? shore : kAcross + across / 2 : 0));
    w.keep = int16_t(std::max(0, w.keep - sent / 2));           // and to keep less at home for it
    if (land) w.keep = int16_t(std::min(30000.0, w.keep + across * 1.5));
    // Who is there, on his way, and who could go.
    const Overseas* old = force(n, host);
    const int bar = w.pressed || (old && old->promised > 0) ? kBarPressed : kBar;
    std::vector<std::pair<int64_t, int>> list;
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == n && !u.gone_()) {
        const Type& t = types[size_t(u.type)];
        if (u.state == State::Mobilising && u.ready < kNever && !t.local && t.kind != Type::Fortress && mine[size_t(u.cell)]) { forming += size(t); if (u.experience >= kSchooled && u.ready < hour + 30 * 24 && size(t) >= 10) w.soon.push_back(int(i)); }
        const int at = guest(u);
        const bool told = old && std::find(old->bound.begin(), old->bound.end(), int32_t(i)) != old->bound.end();
        if (u.state == State::OnShip && expedition(u.hq) >= 0) continue;           // on the way home
        if (at >= 0) { if (&overseas[size_t(at)] == old) w.there = int16_t(w.there + size(t)); continue; }
        if (told) { w.coming = int16_t(w.coming + size(t)); continue; }
        if (t.local || t.kind == Type::Fortress || u.state != State::Ready || u.train != Rail::None || u.home || !mine[size_t(u.cell)] || std::any_of(overseas.begin(), overseas.end(), [&](auto& f) { return std::find(f.bound.begin(), f.bound.end(), int32_t(i)) != f.bound.end(); })) continue;
        const int full = u.men * 100 / std::max(1, t.men);
        if (full < bar || u.experience < kSchooled || turning(u)) { w.raw = int16_t(w.raw + size(t)); continue; }
        w.home = int16_t(w.home + size(t));
        if (u.held || u.assault >= 0 || (sea && sea.voyage(int(i))) || waitsFor(int(i)) >= 0) continue;
        list.push_back({-(int64_t(u.experience / 20) * 1000 + std::min(100, full) * 4 - u.ready / 24 % 100000 / 400), int(i)});
    }
    w.keep = int16_t(std::max(0, w.keep - w.raw / (b && !b->open ? 1 : kRaw) - forming / (b && !b->open ? 2 : kForming) - (old && !coast ? old->extra : 0)));       // what it has lent for a quiet coast it needs itself when that is one no more
    w.coast = coast;
    w.forming = int16_t(std::min(forming, 30000));
    std::stable_sort(list.begin(), list.end());
    for (auto& l : list) w.fit.push_back(l.second);
    // What the harbours that hang together with his capital can feed.
    // From home; and not into a sea behind narrows that the enemy commands: no British division lands at Gdynia.
    const int of = home < 0 ? -1 : sea.book->basin({int32_t(ground->mapX(home)), int32_t(ground->mapY(home))});
    for (auto& p : sea.book->ports) if (!p.station && p.size >= 2 && !p.lane.empty() && (sea.book->basin(p.at) == of || !walled(*this, n, p.at, [this](navy::Point q) { return quayOf(q); }))) if (const int c = quayOf(p.at); c >= 0 && there[size_t(c)] && friends(host, owner[size_t(c)])) w.harbours = int16_t(w.harbours + p.size * kFeeds);
    const int days = old && old->begun() ? (hour - old->since) / 24 : 0;
    w.base = int16_t(depots(days, w.pressed));
    const int have = w.there + w.coming;
    w.more = int16_t(std::clamp(std::min({w.want - have, w.home - w.keep, share_}), 0, 30000) / 10);
    w.why = w.lost ? Overseas::Lost : w.want <= have ? Overseas::Enough : w.harbours <= have ? Overseas::Harbours : w.home < w.keep + 10 ? (w.home < 10 && w.raw + forming >= 10 ? Overseas::Untrained : Overseas::Keeps) : share_ < 10 ? held ? Overseas::Enough : Overseas::Keeps : Overseas::Sends;
    if (w.why != Overseas::Sends) w.more = 0;
    return w;
}

int Campaign::quayOf(navy::Point p) const {
    const int c = ground->cellAt(p.x, p.y);
    return c < 0 ? -1 : ground->land[size_t(c)] ? c : coast_.empty() ? -1 : coast_[size_t(c)];
}

// ---- Where they stand -----------------------------------------------------------------------------------------------
// A stretch of the ally's front or, before there is one, of the open border by which the enemy could come: the nearest to our own country where he has little himself and no works. As long as they are many.
// Whom they could have before them: enemies of both, and neutral countries beside those.
void Campaign::sides(const Overseas& f, Nations& foes, Nations& open) const {
    const Ground& g = *ground;
    for (int o : at_war_) if (enemies(f.nation, uint8_t(o)) && enemies(f.host, uint8_t(o)) && !nations[size_t(o)].fallen) foes.add(o);
    std::vector<uint8_t> beside(kNations);
    for (int c : g.landCells) if (const uint8_t o = owner[size_t(c)]; o && !foes.has(o) && !beside[o]) for (int d = 0; d < 8; d += 2) if (const int q = g.step(c, d); q >= 0 && g.land[size_t(q)] && foes.has(owner[size_t(q)])) beside[o] = 1;
    for (int o = 1; o < here(); ++o) if (beside[size_t(o)] && !friends(f.host, uint8_t(o)) && !friends(f.nation, uint8_t(o))) open.add(o);
}
bool Campaign::choosePlace(Overseas& f, int many) const {
    const Ground& g = *ground;
    const int home = seat(f.nation);
    Nations foes, open;
    sides(f, foes, open);
    const int len = std::clamp(many * 2, 2, 24);
    double best = 1e18;
    for (const Nations& whom_ : {foes, open}) if (whom_) for (auto& p : border(f.nation, whom_).pieces) for (size_t k = 0; k < p.size(); k += 2) {
        const int c = p[k];
        if (owner[size_t(c)] != f.host) continue;
        int own = 0;
        for (int y = -3; y <= 3; ++y) for (int x = -3; x <= 3; ++x) if (const int qx = g.x(c) + x, qy = g.y(c) + y; qx >= 0 && qy >= 0 && qx < g.w && qy < g.h) for (int i : at(qy * g.w + qx)) own += units[size_t(i)].nation != f.nation && friends(f.host, units[size_t(i)].nation);
        const double v = g.metres(c, home) / 1000 + 12 * own + 2 * fort(c);
        if (v >= best) continue;
        size_t a = k >= size_t(len / 2) ? k - size_t(len / 2) : 0, b = std::min(p.size() - 1, a + size_t(len));
        a = b >= size_t(len) ? b - size_t(len) : 0;
        if (a == b) continue;
        best = v, f.against = whom_, f.from = p[a], f.to = p[b];
    }
    f.place = best < 1e17 ? f.from : seat(f.host);
    if (best > 1e17) f.against = {}, f.from = f.to = -1;
    return f.place >= 0;
}

// The staff over there holds that stretch from now on: as an army whose front has been painted, so that it goes with it. front.cpp
void Campaign::manStretch(Overseas& f) {
    Hq& q = hqs[size_t(f.hq)];
    Directive d;
    d.stance = Stance::Hold, d.against = f.against, d.from = f.from, d.to = f.to;
    q.order = q.running = d, q.runs = bool(f.against), q.orderIn = -1, q.stance = Stance::Hold, q.plan = Hq::None, q.objective = -1, q.until = hour, q.options.clear(), q.legs.clear(), q.leg = 0;
}
void Campaign::leaveStretch(Overseas& f) {
    Hq& q = hqs[size_t(f.hq)];
    quit(f.hq);
    q.legs.clear(), q.leg = 0;                                  // the goal of an attack they joined is no line to fall back to
    q.runs = q.held = false, q.running = q.order = {}, q.orderIn = -1, q.stance = Stance::Hold, q.plan = Hq::None, q.objective = -1, q.until = hour;
    for (int i : under_[size_t(f.hq)]) if (Unit& u = units[size_t(i)]; u.post >= 0 || u.spare) u.post = -1, u.spare = false;
}

// ---- Its staffs -------------------------------------------------------------------------------------------------------
int Campaign::forceStaff(Overseas& f) {
    if (f.hq >= 0) return f.hq;
    std::string name = people(nations[f.nation].name) + " Expeditionary Force";
    for (auto& o : overseas) if (&o != &f && o.nation == f.nation && o.hq >= 0 && hqs[size_t(o.hq)].name == name && !under_[size_t(o.hq)].empty()) name = people(nations[f.nation].name) + " Force in " + the(nations[f.host].name);
    for (size_t h = 0; h < hqs.size(); ++h) if (hqs[h].nation == f.nation && hqs[h].level == 2 && hqs[h].name == name && under_[h].empty() && expedition(int(h)) < 0) f.hq = int32_t(h);
    if (f.hq < 0) {
        Hq q;
        q.id = "force:" + std::to_string(hqs.size()), q.name = name, q.nation = f.nation, q.level = 2;
        f.hq = int32_t(hqs.size()), hqs.push_back(std::move(q));
    }
    Hq& q = hqs[size_t(f.hq)];
    q.parent = -1, q.cell = f.place, q.stance = Stance::Hold, q.until = hour;
    under_.resize(hqs.size());
    return f.hq;
}
// Two divisions to a corps until there are three corps, then three.
int Campaign::corpsFor(const Overseas& f) {
    std::vector<std::pair<int, int>> all;                       // staff, divisions
    for (size_t h = 0; h < hqs.size(); ++h) if (hqs[h].level == 1 && hqs[h].parent == f.hq) { int n = 0; for (auto& u : units) n += !u.gone_() && u.hq == int(h) && types[size_t(u.type)].men >= 9000; all.push_back({n, int(h)}); }
    const int most = all.size() < 3 ? 2 : 3;
    for (auto& [n, h] : all) if (n < most) return h;
    const std::string name = roman(int(all.size()) + 1) + " Corps";
    int h = -1;
    for (size_t k = 0; k < hqs.size(); ++k) if (hqs[k].nation == f.nation && hqs[k].level == 1 && hqs[k].name == name && hqs[k].parent < 0 && under_[k].empty()) h = int(k);
    if (h < 0) {
        Hq q;
        q.id = "force:" + std::to_string(hqs.size()), q.name = name, q.nation = f.nation, q.level = 1;
        h = int(hqs.size()), hqs.push_back(std::move(q)), under_.resize(hqs.size());
    }
    hqs[size_t(h)].parent = int16_t(f.hq), hqs[size_t(h)].cell = f.place, hqs[size_t(h)].stance = Stance::Hold;
    return h;
}

// ---- Every six hours ---------------------------------------------------------------------------------------------------
void Campaign::allies() {
    if (!sea || !overSea || hour % 6 != 2) return;
    if (hour % 24 == 8) reinforce();
    for (Overseas& f : overseas) tidyPlayers(f);
    if (hour % 24 == 8) resolveAllies();
    for (size_t k = 0; k < overseas.size(); ++k) if (overseas[k].plea && hour >= overseas[k].due) answerAlly(overseas[k]);
    for (size_t k = 0; k < overseas.size(); ++k) { ashoreThere(overseas[k]); leadThere(overseas[k]); keepWord(overseas[k]); }
    std::erase_if(overseas, [&](const Overseas& f) { return f.over && f.bound.empty() && (f.hq < 0 || under_[size_t(f.hq)].empty()); });
}

// ---- Troops for a land that goes with it --------------------------------------------------------------------------------
// Libya, Egypt. Whoever fights from there over the sea sends what his supreme command misses there: from home, one division after the other, as ships and quays allow, and never more than can live there.
// The player sends his own himself.
void Campaign::reinforce() {
    if (bound.empty()) return;
    const Ground& g = *ground;
    for (int i : std::vector<int>(at_war_)) {
        const auto n = uint8_t(i);
        const Book* b = bookOf(n);
        const int home_ = seat(n);
        if (!bound[n] || nations[n].fallen || !b || home_ < 0) continue;
        // Who has come over goes to the army that stands there.
        for (size_t k = 0; k < units.size(); ++k) if (Unit& u = units[k]; u.nation == n && u.inField() && u.state == State::Ready && g.desert[size_t(u.cell)] && !u.held && u.hq >= 0) {
            auto there = [&](int h) { return h >= 0 && hqs[size_t(h)].cell >= 0; };
            if (const int a = ends(u.hq); a >= 0 && there(a) && g.desert[size_t(hqs[size_t(a)].cell)]) continue;
            int best = -1;
            for (size_t h = 0; h < hqs.size(); ++h) if (hqs[h].nation == n && hqs[h].level == 2 && there(int(h)) && g.desert[size_t(hqs[h].cell)] && (best < 0 || g.apart(hqs[h].cell, u.cell) < g.apart(hqs[size_t(best)].cell, u.cell))) best = int(h);
            if (best >= 0) hand({int(k)}, {}, best);
        }
        if (n == player) continue;
        const std::vector<uint8_t> mine = landOf(n, {home_});   // what can be reached from home without a ship, through nobody else's land
        for (auto& t : b->theatres) {
            if (t.kind != command::Kind::Front || t.middle() < 0 || !g.desert[size_t(t.middle())] || mine[size_t(t.middle())]) continue;
            int coming = 0;
            for (auto& [u, c] : voyageTo_) coming += units[size_t(u)].nation == n && g.desert[size_t(c)];
            if (coming >= kColumn || (t.line.wants - t.now) * 2 < b->unit) continue;
            // What is landed there feeds so many and no more.
            const std::vector<uint8_t> land = landOf(n, {t.middle()});
            float tons = 0, eat = 0;
            std::vector<int> quays;
            for (auto& q : g.harbours) if (land[size_t(q.cell)] && q.tons > 0 && !hostileNear(q.cell, n)) {
                tons += float(q.tons) * float(convoys(n)) / 1000;
                if (q.tons >= kQuay) quays.push_back(q.cell);
            }
            for (auto& u : units) if (!u.gone_() && u.inField() && friends(n, u.nation) && land[size_t(u.cell)] && g.desert[size_t(u.cell)]) eat += tonsOf(u);
            if (quays.empty() || eat + float(coming + 1) * kEats > tons) continue;
            int best = -1;
            int64_t worth_ = 0;
            for (size_t k = 0; k < units.size(); ++k) if (const Unit& u = units[k]; u.nation == n && u.inField() && u.state == State::Ready && u.train == Rail::None && !u.held && u.assault < 0 && mine[size_t(u.cell)] && theatreOf(u) == 0) {
                const Type& y = types[size_t(u.type)];
                if (y.local || y.men < 7000 || (y.kind != Type::Infantry && y.kind != Type::Motor && y.kind != Type::Panzer) || u.men * 100 < y.men * kBar || u.experience < kSchooled || sea.voyage(int(k)) || expedition(u.hq) >= 0) continue;
                const int64_t v = 1000 + u.experience + (y.trucks > 300 ? 400 : 0) - (y.men > 12000 ? 200 : 0);
                if (v > worth_) worth_ = v, best = int(k);
            }
            if (best < 0) continue;
            int quay = -1;                                      // the nearest to the front, but rather a longer road on land than the bottom of the sea
            double far = 1e18;
            for (int q : quays) if (const auto r = considerVoyage(best, q, true); r.ok && r.men <= kRiskPressed) if (const double v = g.metres(q, t.middle()) + r.men * 20e3; v < far) far = v, quay = q;
            if (quay < 0 || !orderVoyage(best, quay, true).ok) continue;
            told({best}, t.middle());
            say(Event::Arrives, n, quay, 0, units[size_t(best)].name + " sails for " + place(quay), true);
        }
    }
}
// Of what is sent to such a land over the sea, thousandths that arrive: the convoys of data/oob/sea_routes.tsv, and what the enemy leaves of them.
int Campaign::convoys(uint8_t n) const {
    int64_t all = 0, ships = 0;
    if (sea && sea.book) for (auto& r : sea.book->routes) if (r.kind == navy::Route::Supply && r.nations[0] == n && r.ends[1] >= 0 && !r.id.ends_with("~")) {
        const auto& p = sea.book->ports[size_t(r.ends[1])].at;
        int c = ground->cellAt(p.x, p.y);
        for (int d = 0; d < 8 && c >= 0 && !ground->land[size_t(c)]; ++d) if (const int q = ground->step(c, d); q >= 0 && ground->land[size_t(q)]) c = q;
        if (c < 0 || !ground->south() || !ground->desert[size_t(c)]) continue;
        if (const int f = sea.flow(r.id); f >= 0) all += int64_t(f) * std::max(1, r.ships), ships += std::max(1, r.ships);
    }
    return ships ? int(all / ships) : 1000;
}

// The hour in which the next of its divisions that could go is trained, -1: none is under way.
int32_t Campaign::nextReady(uint8_t n) const {
    int32_t next = -1;
    for (auto& u : units) if (const Type& t = types[size_t(u.type)]; u.nation == n && u.state == State::Mobilising && u.ready > hour && u.ready < kNever && t.men >= 9000 && !t.local && t.kind != Type::Fortress && u.start * 100 >= t.men * kBar && u.experience >= kSchooled && (next < 0 || u.ready < next)) next = u.ready;
    return next;
}

// Who begins, who sends more, and who is told why not.
void Campaign::resolveAllies() {
    for (int i : at_war_) if (const auto n = uint8_t(i); !nations[n].fallen) {
    struct Host { uint8_t who; Weighed w; };
    std::vector<Host> hosts;                                    // whoever needs it most, by our word, is asked about first
    for (int o : at_war_) if (o != i && friends(n, uint8_t(o)) && !nations[size_t(o)].fallen && !(cabinets ? cabinets.power[n] < 0 || cabinets.power[size_t(o)] < 0 : nations[n].start < 100000 || nations[size_t(o)].start < 100000)) {
        const Overseas* f = force(n, uint8_t(o));
        if (f ? f->over || f->leaves || (!f->begun() && hour / 24 % 3) : hour / 24 % 3 != 0) continue;                    // whether to begin at all it asks every third day
        if (Weighed w = weighAlly(n, uint8_t(o)); w.why != Overseas::ByLand && w.why != Overseas::Peace) hosts.push_back({uint8_t(o), std::move(w)});
    }
    std::stable_sort(hosts.begin(), hosts.end(), [](const Host& a, const Host& b) { return a.w.want > b.w.want; });
    bool sent = false;                                          // to another one today: then it is weighed anew
    for (auto& [who, first] : hosts) {
        const uint8_t host = who;
        size_t k = 0;
        while (k < overseas.size() && !(overseas[k].nation == n && overseas[k].host == host)) ++k;
        const bool fresh = k == overseas.size() || !overseas[k].begun();      // nothing sent yet, though there may have been words
        const Weighed w = sent ? weighAlly(n, host) : std::move(first);
        // To an ally whose land hangs together with another's where they are already, those go who are there.
        if (fresh && std::any_of(overseas.begin(), overseas.end(), [&](const Overseas& o_) { return o_.nation == n && o_.host != host && o_.begun() && !o_.over && seat(o_.host) >= 0 && seat(host) >= 0 && landOf(n, {seat(host)})[size_t(seat(o_.host))]; })) continue;
        if (fresh && w.why != Overseas::Sends && w.why != Overseas::Untrained) continue;
        if (fresh) {
            Overseas f = k < overseas.size() ? overseas[k] : Overseas{};
            f.nation = n, f.host = host;
            if (w.want < 10 || w.harbours < 10 || !choosePlace(f, 2)) continue;
            // Can ships get there at all? Whoever would go first is asked, or for want of him anybody.
            int probe = w.fit.empty() ? -1 : w.fit[0];
            for (size_t j = 0; j < units.size() && probe < 0; ++j) if (units[j].nation == n && units[j].state == State::Ready && units[j].assault < 0 && units[j].train == Rail::None) probe = int(j);
            if (probe < 0) continue;
            if (!chooseQuay(f, probe)) continue;
            const auto r = considerVoyage(probe, f.quay, true);
            if (r.way.empty() || r.men > (w.pressed ? kRiskPressed : kRisk)) continue;
            f.why = w.why;
            if (n != player) f.since = hour;
            if (k < overseas.size()) overseas[k] = f; else overseas.push_back(f);
            if (n == player) { askPlayer(overseas[k], w); continue; }
            const bool told = std::any_of(events.begin(), events.end(), [&](const Event& e) { return e.what == Event::Arrives && e.nation == n && e.other == host && e.weight == 2; });
            const auto& port = sea.book->ports[size_t(r.to)];
            if (!told) say(Event::Arrives, n, quayOf(port.at) >= 0 ? quayOf(port.at) : f.place, 2, city(n) + " sends an Expeditionary Force to " + the(nations[host].name) + " by " + port.name + (w.fit.empty() && nextReady(n) < 0 ? std::string(". The depots go first, the divisions follow as they are trained") : ". The depots go first, the first division about " + dateOf((std::max(hour + (kFirst + kBase) * 24, w.fit.empty() ? nextReady(n) : hour) + r.lands) / 24)), true).other = host;
            continue;
        }
        if (n == player) askPlayer(overseas[k], w);
        const size_t had = overseas[k].bound.size();
        sendMore(overseas[k], w), sent |= overseas[k].bound.size() != had;
    } }
}

// The harbour they come by: any of the ally's from which the front can be reached, by what the admirals say of the way there, and only then by how far it is. The British of 1939 went to Cherbourg.
bool Campaign::chooseQuay(Overseas& f, int unit) const {
    if (f.quay >= 0 && friends(f.host, owner[size_t(f.quay)]) && hour < f.chosen + 30 * 24) return true;
    const std::vector<uint8_t> there = landOf(f.host, {f.place});
    const int home = seat(f.nation);
    std::vector<std::pair<double, int>> all;
    for (auto& p : sea.book->ports) if (!p.station && p.size >= 2 && !p.lane.empty()) if (const int c = quayOf(p.at); c >= 0 && there[size_t(c)] && friends(f.host, owner[size_t(c)])) all.push_back({ground->metres(c, f.place) + ground->metres(c, home) - p.size * 40e3, c});
    std::sort(all.begin(), all.end());
    if (all.size() > 8) all.resize(8);
    double best = 1e18;
    f.quay = -1;
    for (auto& [far, c] : all) { const auto r = considerVoyage(unit, c, true); if (!r.way.empty()) if (const double v = far + r.men * 40e3; v < best) best = v, f.quay = c; }
    f.chosen = hour;
    return f.quay >= 0;
}

void Campaign::sendMore(Overseas& f, const Weighed& w) {
    Overseas::Why why = w.why;
    int more = w.more;
    if (f.nation == player && f.agreed > 0) { more = f.agreed; if (why == Overseas::Keeps || why == Overseas::Enough) why = Overseas::Sends; }        // how many stay at home he has said himself
    int left = std::min<int>({more, kLoads, (std::min<int>(w.base, w.harbours) - w.there - w.coming) / 10});
    const bool full = why == Overseas::Sends && w.base < w.harbours && w.base - w.there - w.coming < 10;       // the depots are what is short
    if (f.nation == player) left = std::min<int>(left, f.agreed);
    bool went = false;
    if (why == Overseas::Sends) for (int i : w.fit) {
        const bool small = size(types[size_t(units[size_t(i)].type)]) < 10;
        if (left <= 0) break;
        if (small && f.nation == player) continue;              // no paper has named it
        if (!chooseQuay(f, i)) { why = Overseas::Dangerous; continue; }
        const auto r = considerVoyage(i, f.quay, true);
        if (!r.ok) { if (r.no == "the ships are on other voyages") { why = Overseas::Ships; break; } if (r.no == "there is no way there by sea") why = Overseas::Dangerous; continue; }        // the others have something of their own to do today
        if (r.men > (w.pressed ? kRiskPressed : kRisk)) { why = Overseas::Dangerous; continue; }
        if (!orderVoyage(i, f.quay, true).ok) continue;
        why = Overseas::Sends, went = true;
        f.bound.push_back(i), f.lands.push_back(hour + r.lands), f.given.push_back(!small && (f.agreed > 0 || f.promised > 0)), told({i}, -1, f.host);
        if (small) continue;
        --left;
        if (f.agreed > 0) --f.agreed, f.agreedAt = hour;
        if (f.promised > 0) --f.promised;
    }
    if (went) why = Overseas::Sends;
    else if (full) why = Overseas::Depots;
    else if (why == Overseas::Sends && left > 0) why = Overseas::Busy;
    if (f.nation == player) {                                   // what he has signed for and cannot sail he hears, once for each reason
        f.why = why;
        if (went) f.told = Overseas::Sends;
        else if (f.agreed > 0 && why != Overseas::Sends && why != Overseas::Depots && !(why == Overseas::Untrained && !w.soon.empty()) && why != f.told) f.told = why, say(Event::Word, player, f.place, 1, "Our divisions for " + the(nations[f.host].name) + " are not sailing for now: " + words(why), true).other = f.host;
        return;
    }
    // Said when it matters: that nobody else is to come, and why, once there are some; the same reason not twice.
    f.why = why;
    const bool stops = why != Overseas::Sends && why != Overseas::Ships && why != Overseas::Untrained && why != Overseas::Depots && why != Overseas::Busy;
    if (stops && why != f.told && w.there + w.coming > 0 && hour > f.saidAt + 14 * 24) f.told = why, f.saidAt = hour, say(Event::Arrives, f.nation, hqs[size_t(forceStaff(f))].cell, 1, city(f.nation) + " is sending no more divisions to " + the(nations[f.host].name) + " for now: " + words(why), true).other = f.host;
    if (why == Overseas::Sends) f.told = Overseas::Sends;
}

const char* words(Overseas::Why w) {
    static const char* const t[] = {"they sail as soon as they are ready", "there is no war to share", "they can go by land", "the front needs no more", "the harbours cannot supply any more", "the rest are needed at home", "the others are not trained yet", "all the ships are at sea", "the crossing is too dangerous", "the front there is lost", "the depots over there are not ready for more", "those who could go are busy elsewhere"};
    return t[size_t(w) < std::size(t) ? size_t(w) : 0];
}

std::string Campaign::city(uint8_t n) const {
    if (!splits.empty() && splitOf(n)) if (const int c = seat(n); c >= 0) return place(c);
    for (auto& q : ground->cities) if (q.capital && country(q) == n) return english(q.name);
    return nations[n].name;
}

// ---- What the ally asks ------------------------------------------------------------------------------------------------
bool Campaign::mayBeg(uint8_t ally, Overseas::Plea what, std::string* why) const {
    auto no = [&](const std::string& t) { if (why) *why = t; return false; };
    if (!player || !overSea || !sea || !ally || ally >= kNations || ally == player || !friends(player, ally) || !(nations[ally].foes & nations[player].foes) || nations[ally].fallen || nations[player].fallen || seat(ally) < 0) return no("There is no ally to ask.");
    if (what != Overseas::More && what != Overseas::Place) return no("That cannot be asked.");
    const Overseas* f = force(ally, player);
    if (what == Overseas::Place && (!f || f->hq < 0 || under_[size_t(f->hq)].empty())) return no("They have no troops here.");
    if (cabinets && cabinets.power[ally] < 0) return no("There is no ally to ask.");
    if (what == Overseas::More && invaded(ally, 0)) return no("It is fighting for its own land.");           // Warsaw has no divisions for France
    if (const Overseas* mine = force(player, ally); what == Overseas::More && mine && !invaded(player, 0) && (mine->begun() || mine->agreed > 0)) return no("Our own troops go to it, not its troops to us.");       // London was to ask Paris for divisions all winter
    if (!f) { const Overseas::Why w = weighAlly(ally, player).why; return w == Overseas::ByLand || w == Overseas::Peace ? no("There is no ally to ask.") : true; }
    if (f->plea) return no(city(ally) + " still has our last request.");
    if (f->leaves || f->over) return no("They are on their way home.");
    if (what == Overseas::More && hour < f->again[what] && (f->broken[what] || !weighAlly(ally, player).pressed)) return no(city(ally) + " answered that on " + dateOf(f->heard[what] / 24) + " and has not changed its mind.");
    if (what == Overseas::Place && hour < f->again[what]) return no(city(ally) + " will not move its army twice in two weeks.");
    return true;
}
bool Campaign::beg(uint8_t ally, Overseas::Plea what, int first, int last, std::string* why) {
    if (!mayBeg(ally, what, why)) return false;
    if (what == Overseas::Place && (first < 0 || last < 0 || size_t(first) >= ground->size() || size_t(last) >= ground->size())) { if (why) *why = "Choose a place on our border or front."; return false; }
    if (!force(ally, player)) {
        Overseas f;
        f.nation = ally, f.host = player, f.place = seat(player), overseas.push_back(f);
    }
    for (Overseas& f : overseas) if (f.nation == ally && f.host == player) f.plea = what, f.due = hour + 48, f.first = first, f.last = last;
    return true;
}

std::vector<int32_t> Campaign::around(uint8_t ally, int cell) const {
    const Overseas* f = force(ally, player);
    if (!f || cell < 0 || size_t(cell) >= ground->size()) return {};
    const Ground& g = *ground;
    Nations whom_;                                         // every border of ours that is no friend's
    for (int c : g.landCells) if (owner[size_t(c)] == player) for (int d = 0; d < 8; d += 2) if (const int q = g.step(c, d); q >= 0 && g.land[size_t(q)] && owner[size_t(q)] && !friends(player, owner[size_t(q)])) whom_.add(owner[size_t(q)]);
    const auto pieces = border(ally, whom_).pieces;
    double best = 60e3;                                         // he has to point at a border
    size_t p = 0, k = 0;
    for (size_t a = 0; a < pieces.size(); ++a) for (size_t b = 0; b < pieces[a].size(); ++b) if (owner[size_t(pieces[a][b])] == player) if (const double m = g.metres(pieces[a][b], cell); m < best) best = m, p = a, k = b;
    if (best >= 60e3) return {};
    const auto& l = pieces[p];
    const size_t len = size_t(std::clamp(std::max<int>(1, f->many) * 2, 2, 24)), a = k >= len / 2 ? k - len / 2 : 0, b = std::min(l.size() - 1, a + len);
    return a == b ? std::vector<int32_t>{} : std::vector<int32_t>{l[a], l[b]};
}

void Campaign::answerAlly(Overseas& f) {
    const uint8_t what = f.plea, n = f.nation;
    const Weighed w = weighAlly(n, f.host);
    std::string t = city(n);
    f.plea = Overseas::Nothing, f.heard[what] = hour, f.again[what] = hour + (what == Overseas::Place ? 14 : kAgain) * 24, f.broken[what] = w.pressed;
    if (what == Overseas::More) {
        // What it lends beyond its own plan, at its own risk: three divisions at most, out of what guards its own coast.
        int fit = 0;
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == n && u.state == State::Ready && expedition(u.hq) < 0 && std::find(f.bound.begin(), f.bound.end(), int32_t(i)) == f.bound.end()) {
            const Type& k = types[size_t(u.type)];
            fit += !k.local && k.kind != Type::Fortress && k.men >= 9000 && u.men * 100 >= k.men * kBarPressed && u.experience >= kSchooled;
        }
        const int32_t next = nextReady(n);
        // Two divisions stay in any case, reckoned from what it would keep without having lent anybody. It names no more than its depots over there will carry on the day it names.
        const int floor_ = std::max(0, w.keep + (w.coast ? 0 : int(f.extra)) - kKeepsPressed) / 10, owed = f.promised;
        const int spare_ = std::max(0, fit - floor_ - owed), room_ = std::max(0, (std::min(w.want, w.harbours) - w.there - w.coming) / 10 - owed), most = std::min({spare_, room_, 3});
        const int age = f.begun() ? (hour - f.since) / 24 : -3;
        int give = most;
        while (give > 0 && (depots(age + 30 + 5 * give - 6, w.pressed) - w.there - w.coming) / 10 - owed < give) --give;          // six days to the quay and over
        int32_t when = -1;                                      // the day on which there will be room for one more
        for (int d = 0; d < 400 && when < 0; ++d) if ((depots(age + d, w.pressed) - w.there - w.coming) / 10 - owed >= 1) when = hour / 24 + d;
        if (w.why == Overseas::Peace) t += " sends nobody: we no longer fight the same war.";
        else if (w.why == Overseas::ByLand) t += " sends nobody by sea: its army can reach us by land now.";
        else if (w.lost) t += " sends no more: the front is lost.";
        else if (w.word < 10) t += " sends nobody: it has promised us nothing.";
        else if (give <= 0) {
            if (room_ <= 0) t += w.harbours <= w.want ? " says no: our harbours cannot supply any more." : " says no: it thinks our front needs no more.";
            else if (most > 0) { t += " says no: its depots here cannot supply any more" + (when > 0 ? " before " + dateOf(when) : std::string()) + "."; if (when > 0) f.again[what] = std::min(f.again[what], when * 24); }
            else if (w.home < 10 && next >= 0) t += (w.there + w.coming >= 10 ? " says no: every trained division is with us already. The next will be ready about " : " says no: none of its divisions is trained yet. The first will be ready about ") + dateOf(next / 24) + ".", f.again[what] = std::min(f.again[what], next);
            else t += " says no: the rest are needed at home.";
        } else {
            const int more = std::max(0, give * 10 - std::max(0, w.home - w.keep - owed * 10));
            f.promised = int16_t(owed + give), f.extra = int16_t(std::min(400, f.extra + more)), f.by = std::max(f.by, hour + (30 + 5 * give) * 24);
            t += std::string(give < 3 ? " says yes, in part: " : " says yes: ") + std::to_string(give) + (give == 1 ? " more division sails" : " more divisions sail") + " by " + dateOf(f.by / 24) + (more ? ", taken from the defence of its own coast." : ".") + (owed ? " " + std::to_string(owed) + " promised before " + (owed == 1 ? "is" : "are") + " still to come." : "");
        }
    } else {
        const Ground& g = *ground;
        double far = 1e18;
        for (auto& p : sea.book->ports) if (!p.station && p.size >= 3) if (const int c = quayOf(p.at); c >= 0 && owner[size_t(c)] == f.host) far = std::min(far, g.metres(c, f.first));
        const int most = std::max(3, f.many * 3);
        Overseas o = f;
        Nations whom_;
        for (int c : g.landCells) if (owner[size_t(c)] == f.host && (g.apart(c, f.first) <= 12 || g.apart(c, f.last) <= 12)) for (int d = 0; d < 8; d += 2) if (const int q = g.step(c, d); q >= 0 && g.land[size_t(q)] && owner[size_t(q)] && !friends(f.host, owner[size_t(q)])) whom_.add(owner[size_t(q)]);
        o.against = whom_, o.from = f.first, o.to = f.last;
        Directive d;
        d.stance = Stance::Hold, d.against = o.against, d.from = o.from, d.to = o.to;
        std::vector<int32_t> l;
        if (whom_) for (auto& p : stretch(n, d)) l.insert(l.end(), p.begin(), p.end());
        if (f.hq < 0 || w.lost) t += " says no: its army there has other worries now.";
        else if (l.size() < 2) t += " says no: there is no front there any more.";
        else if (far > 450e3) t += " says no: " + place(f.first) + " is " + std::to_string(int(far / 1000 / 10) * 10) + " km from the nearest harbour, and it will not take its army so far from its ships.";
        else {
            const bool part = int(l.size()) > most;
            o.from = l.front(), o.to = l.back();
            if (part) {                                         // as much of it as they can hold, from the end he began at
                if (g.apart(l.front(), f.first) <= g.apart(l.back(), f.first)) o.to = l[size_t(most)]; else o.from = l[l.size() - 1 - size_t(most)];
            }
            f.against = o.against, f.from = o.from, f.to = o.to, f.place = o.from, f.asked = true, f.strikes = -1;
            leaveStretch(f), manStretch(f);
            t += std::string(part ? " says yes, in part: the " : " says yes: the ") + hqs[size_t(f.hq)].name + " takes over the front from " + place(f.from) + " to " + place(f.to) + (part ? ". It has too few divisions for all of it." : ".");
        }
    }
    f.said = t;
    say(Event::Word, n, what == Overseas::Place ? f.first : f.place, 2, t, true).other = f.host;
}

// The player's own country is asked: a paper on his desk (chancellery.cpp). Every two months, and when the ally's front breaks.
void Campaign::askPlayer(Overseas& f, const Weighed& w) {
    if (f.wants > 0 && (hour >= f.until || w.why != Overseas::Sends)) f.wants = 0;
    if (f.wants > 0 || f.agreed > 0 || w.why != Overseas::Sends || w.more < 1 || (hour < f.wantedAt + kAgain * 24 && !(w.pressed && !f.wantedBroken))) return;
    f.wants = int16_t(std::min<int>(w.more, 4)), f.until = hour + 7 * 24, f.wantedAt = hour, f.wantedBroken = w.pressed;
}
bool Campaign::agree(uint8_t host, bool yes) {
    for (Overseas& f : overseas) if (f.nation == player && f.host == host && f.wants > 0) {
        if (yes) { f.agreed = f.wants, f.agreedAt = hour, f.told = Overseas::Sends; if (!f.begun()) f.since = hour; }
        f.wants = 0;
        return true;
    }
    return false;
}

int Campaign::maySend(uint8_t ally, Overseas* there) const {
    if (!player || !overSea || !sea || !ally || ally >= kNations || ally == player) return 0;
    const Overseas* f = force(player, ally);
    if (f && (f->wants > 0 || f->agreed > 0 || f->leaves || f->over)) return 0;       // it has asked already, or they are on their way
    // Only where a front runs or could run by land: nobody sends divisions to an island that nobody can reach.
    if (const Book* b = bookOf(ally); b && std::none_of(b->theatres.begin(), b->theatres.end(), [&](const Theatre& t) { return t.kind == command::Kind::Front || t.kind == command::Kind::Gate; })) return 0;
    const Weighed w = weighAlly(player, ally);
    if (w.why == Overseas::Peace || w.why == Overseas::ByLand || w.why == Overseas::Lost || w.why == Overseas::Harbours) return 0;
    int n = 0, first = -1;                                      // first: whoever could sail today, to be asked about the way
    for (int i : w.fit) { first = first < 0 ? i : first; if (size(types[size_t(units[size_t(i)].type)]) >= 10) ++n; }
    n += int(w.soon.size());                                    // he promises them today, and they sail when they are ready
    if (!n) return 0;
    Overseas to = f ? *f : Overseas{};
    to.nation = player, to.host = ally;
    for (size_t j = 0; j < units.size() && first < 0; ++j) if (units[j].nation == player && units[j].state == State::Ready && units[j].assault < 0 && units[j].train == Rail::None) first = int(j);
    if (!to.begun() && (!choosePlace(to, 2) || (first >= 0 && !chooseQuay(to, first)))) return 0;
    if (there) *there = to;
    return std::min(n, 6);
}
bool Campaign::sendTo(uint8_t ally, int many) {
    Overseas to;
    if (many < 1 || maySend(ally, &to) < many) return false;
    to.agreed = int16_t(many), to.agreedAt = hour, to.told = Overseas::Sends;
    if (!to.begun()) to.since = hour;
    for (Overseas& f : overseas) if (f.nation == player && f.host == ally) return f = to, true;
    return overseas.push_back(to), true;
}

bool Campaign::keepHome(uint8_t ally) {                          // those that have not sailed yet
    for (Overseas& f : overseas) if (f.nation == player && f.host == ally && f.agreed > 0) return f.agreed = 0, f.wantedAt = hour, true;
    return false;
}
// The day on which the depots over there can take the k-th division more.
int Campaign::depotDay(const Overseas& f, const Weighed& w, int k) const {
    const int from = f.begun() ? f.since : hour, need = w.there + w.coming + 10 * (k + (f.nation == player ? f.agreed : 0));
    for (int d = (hour - from) / 24; d < 400; ++d) if (depots(d, w.pressed) >= need) return from / 24 + d;
    return hour / 24 + 400;
}

// A word that was given and cannot be kept is not passed over.
void Campaign::keepWord(Overseas& f) {
    if (f.promised <= 0) return;
    const int his = seat(f.host);
    const bool lost = his < 0 || !friends(f.host, owner[size_t(his)]);
    if (hour <= f.by && !lost) return;
    say(Event::Word, f.nation, f.place, 2, city(f.nation) + " cannot keep its word: " + std::to_string(f.promised) + (f.promised == 1 ? " promised division will not come: " : " promised divisions will not come: ") + words(lost ? Overseas::Lost : f.why == Overseas::Sends ? Overseas::Busy : f.why), true).other = f.host;
    f.extra = int16_t(std::max(0, f.extra - f.promised * 10)), f.promised = 0, f.by = -1;
}

// A paper goes when its day has come, or the ally or the war it was about is gone; and so does what he has agreed to, with a word.
void Campaign::tidyPlayers(Overseas& f) {
    if (f.nation != player) return;
    const bool over = f.leaves || f.over || nations[f.host].fallen || nations[player].fallen || !war(player) || !war(f.host) || !friends(player, f.host) || !(nations[player].foes & nations[f.host].foes);
    if (f.wants > 0 && (over || hour >= f.until)) f.wants = 0;
    if (f.agreed > 0 && (over || hour >= f.agreedAt + kStale)) {
        say(Event::Word, player, f.place, 1, std::to_string(f.agreed) + (f.agreed == 1 ? " division" : " divisions") + " for " + the(nations[f.host].name) + (f.agreed == 1 ? " stays" : " stay") + " at home after all: " + (over ? "we no longer fight the same war" : words(f.why)), true).other = f.host;
        f.agreed = 0, f.wantedAt = hour - (kAgain - 14) * 24;   // he may be asked again in two weeks
    }
}

// What of their supplies the harbours let through that hang together with where they stand: all of it, or so much as those are large enough for. Without any they live on what the ally can spare.
float Campaign::landed(const Overseas& f) const {
    if (f.hq < 0 || !sea || hqs[size_t(f.hq)].cell < 0) return 1;
    int need = 0, quays = 0;
    for (const Unit& u : units) if (u.nation == f.nation && guest(u) == int(&f - overseas.data())) need += size(types[size_t(u.type)]);
    if (!need) return 1;
    const std::vector<uint8_t> there = landOf(f.nation, {hqs[size_t(f.hq)].cell});
    for (auto& p : sea.book->ports) if (!p.station && p.size >= 2 && !p.lane.empty()) if (const int c = quayOf(p.at); c >= 0 && there[size_t(c)] && friends(f.nation, owner[size_t(c)])) quays += p.size * kFeeds;
    return std::clamp(float(quays) / float(need), 0.25f, 1.0f);
}

// Whoever has landed there comes under the staff; whoever has turned back is at home again and may be chosen another day.
void Campaign::ashoreThere(Overseas& f) {
    if (f.bound.empty()) return;
    const uint8_t n_ = f.nation;
    const int home = seat(f.nation);
    const std::vector<uint8_t> mine = home >= 0 ? landOf(f.nation, {home}) : std::vector<uint8_t>(ground->size());
    for (size_t k = 0; k < f.bound.size();) {
        const int i = f.bound[k];
        Unit& u = units[size_t(i)];
        bool elsewhere = false;                                 // the player has sent it to another place meanwhile
        for (auto& [who, cell] : voyageTo_) if (who == i && cell >= 0) elsewhere = !ground->byLand(cell, f.place) && !mine[size_t(cell)];
        if (!elsewhere && !u.gone_() && (u.state == State::OnShip || sea.voyage(i))) { ++k; continue; }
        const bool given = f.given[k];
        f.bound.erase(f.bound.begin() + long(k)), f.lands.erase(f.lands.begin() + long(k)), f.given.erase(f.given.begin() + long(k));
        // Turned back: what was given for it is owed again. One that is lost has been sent.
        if (!elsewhere && !u.gone_() && mine[size_t(u.cell)] && given && !f.leaves) { if (n_ == player) ++f.agreed; else if (f.host == player) ++f.promised, f.by = std::max(f.by, hour + 14 * 24); }
        if (elsewhere || u.gone_() || mine[size_t(u.cell)] || !ground->byLand(u.cell, f.place)) continue;
        const bool first = f.hq < 0 || under_[size_t(f.hq)].empty();
        forceStaff(f);
        const int c = types[size_t(u.type)].men >= 9000 ? corpsFor(f) : f.hq;
        if (u.origin < 0) u.origin = u.hq;
        u.hq = int16_t(c), u.held = u.told = u.nextTold = false, u.post = -1, u.spare = false;
        for (int h = c, n = 0; h >= 0 && n < 6; h = hqs[size_t(h)].parent, ++n) under_[size_t(h)].push_back(i);
        if (!f.against && ground->apart(u.cell, f.place) > 8 && !entrain(i, f.place)) send(u, Mission::Withdraw, f.place, 0);
        int in = 0;
        std::string who;
        for (int j : under_[size_t(c)]) if (types[size_t(units[size_t(j)].type)].men >= 9000) ++in, who += (who.empty() ? "" : " and ") + units[size_t(j)].name;
        if (first) {
            Event& e = say(Event::Arrives, f.nation, u.cell, 2, "The " + hqs[size_t(f.hq)].name + " is ashore in " + the(nations[f.host].name) + ": " + u.name + " has landed", true);
            e.other = f.host, e.unit = i;                       // the unit: how the interface knows it from the news that a force is sent
        }
        else if (c != f.hq && in == 2 && !(f.corps >> c % 64 & 1)) f.corps |= 1ull << c % 64, say(Event::Arrives, f.nation, u.cell, 1, "The " + people(nations[f.nation].name) + " " + hqs[size_t(c)].name + " has arrived: " + who, true).other = f.host;
    }
}

void Campaign::leadThere(Overseas& f) {
    const uint8_t n = f.nation;
    // What the player has asked and was promised ends with it, and he is told: nobody waits for an answer that cannot come.
    auto ends = [&] {
        if (f.host == player && (f.plea || f.promised > 0)) say(Event::Word, n, f.place, 1, city(n) + " sends nobody any more: " + (f.promised > 0 ? "what it promised will not come." : "it does not answer our last request."), true).other = f.host;
        f.promised = 0, f.plea = Overseas::Nothing;
    };
    if (f.hq < 0) { f.over |= nations[n].fallen || nations[f.host].fallen || !war(n) || !war(f.host) || !friends(n, f.host); if (f.over) { ends(); for (int32_t i : std::vector<int32_t>(f.bound)) stopVoyage(i); } return; }
    std::vector<int> mine;
    int cut = 0, field = 0;
    for (int i : under_[size_t(f.hq)]) if (const Unit& u = units[size_t(i)]; !u.gone_()) mine.push_back(i), field += u.inField(), cut += u.inField() && u.cut >= 12;
    // It goes home: the ally has given up, or there is peace; or it is cut off from him; or the enemy is at home.
    const int home = seat(n);
    auto end = [&]() -> std::string {
        if (nations[n].fallen) return "";
        if (n == player && war(n)) return "";                   // he decides that himself
        if (nations[f.host].fallen) return nations[f.host].name + " has stopped fighting";
        if (!war(n)) return "the war is over";
        if (!friends(n, f.host) || !(nations[n].foes & nations[f.host].foes)) return nations[f.host].name + " is at peace";
        bool foe = false;
        for (int o : at_war_) foe |= enemies(n, uint8_t(o)) && enemies(f.host, uint8_t(o)) && !nations[size_t(o)].fallen;
        if (!foe) return "the enemy is beaten";
        if (field && cut * 2 > field) return "it is cut off";
        if (home >= 0) for (auto& u : units) if (u.inField() && enemies(n, u.nation) && law[size_t(u.cell)] == n && ground->byLand(u.cell, home) && !ground->byLand(hqs[size_t(f.hq)].cell, home)) return "the enemy has landed at home";       // whoever holds that square by now
        return "";
    };
    if (!f.leaves) if (const std::string why = end(); !why.empty()) {
        f.leaves = true, f.left = hour;
        for (int32_t i : std::vector<int32_t>(f.bound)) stopVoyage(i);
        f.goal = f.strikes = -1;
        ends();
        if (n != player) leaveStretch(f);
        if (!mine.empty()) say(Event::Arrives, n, hqs[size_t(f.hq)].cell, 3, "The " + hqs[size_t(f.hq)].name + " goes home: " + why, true).other = f.host;
    }
    // When it is all over everybody goes, also those he has put under staffs of his own.
    if (f.leaves && !war(n)) for (size_t i = 0; i < units.size(); ++i) if (units[i].nation == n && guest(units[i]) == int(&f - overseas.data()) && std::find(mine.begin(), mine.end(), int(i)) == mine.end()) mine.push_back(int(i));
    if (f.leaves) return goHomeOver(f, mine);
    if (mine.empty()) return;
    if (n == player) {                                          // the stretch the ally asked for, as an order he has signed with the paper; from then on it is his army like any other
        if (!f.many && choosePlace(f, 2 * int(mine.size())) && f.against) { Directive d; d.stance = Stance::Hold, d.against = f.against, d.from = f.from, d.to = f.to, direct(f.hq, d); }
        f.many = std::max<int16_t>(1, f.many);
        return;
    }
    Hq& q = hqs[size_t(f.hq)];
    int many = 0;
    for (int i : mine) many += size(types[size_t(units[size_t(i)].type)]);
    many = std::max(1, many / 10);
    // A blow of its staff's own: while that lasts it is led like any army that holds. defend() finds it by the same odds.
    if (f.strikes >= 0) { if (hour < f.strikes + kStrikes && (q.plan == Hq::Strike || q.plan == Hq::Drive || q.plan == Hq::Broad || hour < f.strikes + 12)) return; f.strikes = -1, manStretch(f); return; }
    // An army of the ally's attacks beside them: they go with it as long as it goes, if they are strong enough.
    if (const int goal = beside(f); goal >= 0) {
        if (f.goal != goal) {
            leaveStretch(f);
            Hq& k = hqs[size_t(f.hq)];
            k.stance = Stance::Attack, k.legs = {{place(goal), goal, -1}}, k.leg = 0, f.goal = goal, f.strikes = -1;
            say(Event::Strikes, n, goal, 1, "The " + k.name + " attacks beside the " + people(nations[f.host].name) + ", towards " + place(goal), true).other = f.host;
        }
        return;
    }
    if (f.goal >= 0) { f.goal = -1, manStretch(f); return; }
    if (painted(q) && hour > nations[n].warSince + 16) {
        for (auto& s : seen_[n]) if (!enemies(n, law[size_t(s.first)]) && fort(s.first) <= 30) {
            float with = 0;
            int count = 0;
            for (int i : mine) if (const Unit& u = units[size_t(i)]; u.inField() && u.train == Rail::None && u.cohesion > 650 && stores(u) > 250 && ground->apart(u.cell, s.first) <= 5) with += power(u, true), ++count;
            const float there = expected(n, s.first, 1) * 1.35f + 0.35f * (expected(n, s.first, 4) - expected(n, s.first, 1));
            if (count < 2 || with <= float(nations[n].boldness) / 100 * wary(f.hq) * there) continue;
            leaveStretch(f), f.strikes = hour;
            return;
        }
    }
    // The stretch: longer with every division, chosen anew when it is no more.
    // A country that has made peace is nobody to guard against; one that has come in on their side still lies before them.
    if (f.against) {
        Nations foes, open;
        sides(f, foes, open);
        Nations still;
        for (int o = 1; o < here(); ++o) if (f.against.has(o) && ((foes | open).has(o) || (friends(n, uint8_t(o)) && war(uint8_t(o))))) still.add(o);
        if (still != f.against) { f.against = still; if (still) manStretch(f); else f.from = f.to = -1; return; }
    }
    const bool gone = f.against && !painted(q);
    if (many != f.many || gone || !f.against) {
        if (gone && f.asked) f.asked = false, say(Event::Word, n, q.cell, 2, "The front that the " + q.name + " was asked to hold no longer exists; its commander chooses another place", true).other = f.host;
        const Nations before = f.against;
        if (gone) f.against = {}, f.from = f.to = -1;
        if (Overseas t = f; (gone || !f.against || (!f.asked && many > f.many)) && choosePlace(t, many)) f.against = t.against, f.from = t.from, f.to = t.to, f.place = t.place;
        if (f.against || before || f.many != many) manStretch(f);          // with nobody to stand before it holds where it is, and looks again
        f.many = int16_t(many);
    }
    if (painted(q)) f.from = q.running.from, f.to = q.running.to;   // they go with the front
}

// Which harbour at home they make for: the way there, and what bombers make of it.
int Campaign::homeQuay(uint8_t n, int unit) const {
    const int home = seat(n);
    const std::vector<uint8_t> own = landOf(n, {home});
    std::vector<std::pair<double, int>> all;
    for (auto& p : sea.book->ports) if (!p.station && p.size >= 2 && !p.lane.empty()) if (const int c = quayOf(p.at); c >= 0 && own[size_t(c)] && friends(n, owner[size_t(c)])) all.push_back({ground->metres(c, units[size_t(unit)].cell), c});
    std::sort(all.begin(), all.end());
    if (all.size() > 6) all.resize(6);
    double best = 1e18;
    int to = -1;
    for (auto& [far, c] : all) if (const auto r = considerVoyage(unit, c); !r.way.empty()) if (const double v = far + r.men * 3e3; v < best) best = v, to = c;
    return to >= 0 ? to : home;
}

// The goal of an attack that an army of the ally's makes within 100 km of them, and that they can join: -1 none.
int Campaign::beside(const Overseas& f) const {
    const Hq& q = hqs[size_t(f.hq)];
    if (q.cell < 0) return -1;
    float own = 0, heart = 0;
    int count = 0;
    for (int i : under_[size_t(f.hq)]) if (const Unit& u = units[size_t(i)]; u.inField() && u.train == Rail::None && ground->apart(u.cell, q.cell) <= 14) own += power(u, true), heart += float(u.cohesion), ++count;
    if (count < 2 || heart / float(count) < 600) return -1;
    int best = -1;
    // Its government has resolved an attack of its own there (offensive.cpp): the place that was chosen, then the next great one within reach.
    for (auto& r : resolves) if (r.nation == f.nation && r.row < 0 && r.begun >= 0) {
        if (r.place >= 0 && enemies(f.nation, owner[size_t(r.place)]) && ground->apart(r.place, q.cell) <= 25) return r.place;
        for (auto& t : ground->cities) if (t.people >= 30 && enemies(f.nation, owner[size_t(t.cell)]) && ground->apart(t.cell, q.cell) <= 25 && ground->byLand(t.cell, q.cell) && (best < 0 || t.cell == f.goal || (best != f.goal && ground->metres(t.cell, q.cell) < ground->metres(best, q.cell)))) best = t.cell;
        if (best >= 0) return best;
    }
    for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& o = hqs[h]; o.nation == f.host && o.level <= 2 && o.cell >= 0 && ground->apart(o.cell, q.cell) <= 12 && !under_[h].empty()) {
        const int goal = o.phase == Hq::Goes ? o.running.objective : !o.phase && o.stance == Stance::Attack && o.plan == Hq::Drive ? o.objective : -1;
        if (goal < 0 || !enemies(f.nation, owner[size_t(goal)]) || ground->apart(goal, q.cell) > 25 || own < 1.3f * expected(f.nation, q.cell, 6)) continue;
        if (best < 0 || goal == f.goal || (best != f.goal && ground->apart(goal, q.cell) < ground->apart(best, q.cell))) best = goal;
    }
    return best;
}

// By ship from the nearest harbour they can reach. While they wait for ships they hold where they are; whoever finds none in peace has come home somehow in the end.
void Campaign::goHomeOver(Overseas& f, const std::vector<int>& mine) {
    const uint8_t n = f.nation;
    const int home = seat(n);
    bool foe = false;
    for (int o : at_war_) foe |= enemies(n, uint8_t(o)) && enemies(f.host, uint8_t(o)) && !nations[size_t(o)].fallen;
    const bool back = foe && !nations[n].fallen && war(n) && war(f.host) && !nations[f.host].fallen && friends(n, f.host);
    const std::vector<uint8_t> own = home >= 0 ? landOf(n, {home}) : std::vector<uint8_t>(ground->size());
    std::vector<int> go;
    for (int i : mine) {
        Unit& u = units[size_t(i)];
        const bool there = u.state != State::OnShip && !sea.voyage(i) && own[size_t(u.cell)];
        if (u.state == State::OnShip && !nations[n].fallen) continue;
        if (there || nations[n].fallen) {                       // at home: its old staff has it again
            if (expedition(u.hq) >= 0) u.hq = u.origin >= 0 && hqs[size_t(u.origin)].nation == n ? u.origin : int16_t(-1), u.origin = -1;
            continue;
        }
        if (sea.voyage(i)) { u.detached = hour + 48; continue; }
        if (waitsFor(i) >= 0) continue;
        if (!foe && hour > f.left + kPatience && u.inField()) if (const int c = home >= 0 ? room(home, n) : -1; c >= 0) { put(i, c), u.target = c, u.mission = Mission::Hold, u.path.clear(), u.nextTarget = -1; continue; }
        go.push_back(i);
    }
    if (!go.empty() && home >= 0) if (const int c = homeQuay(n, go[0]); c >= 0) orderVoyages(go, c);
    for (int i : go) if (sea.voyage(i)) units[size_t(i)].detached = hour + 48;
    bool left = false;
    for (int i : mine) left |= guest(units[size_t(i)]) >= 0;
    for (int i : mine) for (int h = units[size_t(i)].hq, k = 0; h >= 0 && k < 6; h = hqs[size_t(h)].parent, ++k) left |= h == f.hq;
    rebuild();
    if (left) return;
    // Nobody is there any more. Where the ally still fights they may come again, from the beginning.
    Hq& q = hqs[size_t(f.hq)];
    q.stance = Stance::Stand, q.plan = Hq::None, q.objective = -1;
    if (!back) { f.over = true; return; }
    const int32_t hq = f.hq;
    const uint8_t host = f.host;
    const std::vector<int32_t> bound = f.bound, lands = f.lands;
    const std::vector<uint8_t> given = f.given;
    f = {}, f.nation = n, f.host = host, f.hq = hq, f.since = hour, f.bound = bound, f.lands = lands, f.given = given, f.place = seat(host);
    choosePlace(f, 2);
}
}  // namespace campaign
