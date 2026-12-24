// The player's army in peace (docs/campaign.md, "His army in peace"). A division of 1936 is a third or two thirds of itself and lies in its barracks: State::Mobilising
// and Unit::home. He can give it another garrison, and lay armies along a border as covering troops: then it is `afoot`, out with the men it has, and its reservists come
// to it when they are called, the later the farther it is from where they live. An attack he signs in peace is kept and begins with that war. And the neighbours see what he
// puts at their borders. Nothing here happens before he has moved somebody, so a war without a player is what it was.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>
#include <utility>

namespace campaign {
namespace {
// Ours, all of them.
constexpr int kWalk = 8;                                        // squares: no train for less, 64 km are two or three days on foot
constexpr int kMarch = 12 * 24;                                 // hours: nobody walks for longer to another garrison
constexpr int kNear = 10;                                       // squares behind a border, 80 km: who lies there is at that border, for whoever looks from the other side
constexpr int kSeen = 30;                                       // tenths of divisions from elsewhere: three are news abroad, fewer are exercises
constexpr int kAnswer = 60;                                     // and with six, or
constexpr int kShare = 5;                                       // a fifth of what he could have himself in thirty days, he covers his border. Both together
constexpr int kLooks = 7 * 24, kCalm = 21 * 24;                 // for so long; and he sends his people home after so long without
constexpr int kMen = 15000;                                     // as states.cpp counts a division
constexpr int kFull = 55, kPatience = 25 * 24;                  // per cent of a prepared attack's divisions that have their men; after so many hours of war it begins without the rest
}  // namespace

bool Campaign::barracksAt(int cell) const {
    for (auto& u : units) for (int c : {u.camp, u.district}) if (c >= 0 && u.peace > 0 && (c != u.camp || !u.tents) && ground->apart(c, cell) <= 1) return true;
    return false;
}
// From their homes to the depot takes them as long as ever; from there on by train, with a night for handing out rifles and changing trains.
int Campaign::behind(const Unit& u, int cell) const {
    const int from = u.district >= 0 ? u.district : u.camp;
    if (from < 0 || cell < 0 || ground->apart(from, cell) <= 4) return 0;
    return 12 + int(ground->metres(from, cell) / 25e3);         // as ride() has it
}

std::vector<uint8_t> Campaign::forbidden(uint8_t n) const {
    std::vector<uint8_t> out;                                   // in a war no treaty keeps anybody from his own border
    if (war(n) || !cabinets || cabinets.power[n] < 0 || ground->area.size() != ground->size()) return out;
    for (size_t q = 0; q < cabinets.data->table; ++q) if (const auto& k = cabinets.data->questions[q]; k.claimant == cabinets.power[n] && k.target < 0 && k.form == states::Question::March) {
        states::Facts held;
        std::string wrong;
        if (states::parse(*cabinets.data, "held:" + k.id, held, wrong) && !cabinets.states.holds(held) && cabinets.states.crisis(int(q)).stage != states::States::Marched && cabinets.states.crisis(int(q)).stage != states::States::Fighting) out.insert(out.end(), cabinets.gives[q].begin(), cabinets.gives[q].end());
    }
    // Nor where a peace treaty leaves no soldiers of its own.
    for (auto& t : affairs.treaties) if (t.over < 0) for (auto& x : t.draft) if (x.kind == peace::Article::Empty && x.by == cabinets.power[n]) out.push_back(areaOf(x.land));
    return out;
}
Reply Campaign::considerStation(int i, int cell) const {
    Reply r;
    auto no = [&](Answer a) { r.answer = a; return r; };
    if (i < 0 || size_t(i) >= units.size() || units[size_t(i)].gone_()) return no(Answer::Gone);
    const Unit& u = units[size_t(i)];
    const Type& t = types[size_t(u.type)];
    if (u.nation != player) return no(Answer::Foreign);
    if (war(u.nation)) return no(Answer::NotNow);
    if (u.train != Rail::None && u.train != Rail::Marching) return no(Answer::OnTrain);
    if (u.state == State::OnShip) return no(Answer::OnShip);
    if (cell < 0 || size_t(cell) >= ground->size() || !ground->land[size_t(cell)]) return no(Answer::Water);
    if (cell != u.cell && t.kind == Type::Fortress) return no(Answer::Fortress);
    if (cell != u.cell && t.local) return no(Answer::Local);
    if ((!cadre(u) && u.state != State::Ready) || turning(u)) return no(Answer::Mobilising);
    if (!passes(u.nation, owner[size_t(cell)])) return no(Answer::Neutral);
    if (const auto shut = forbidden(u.nation); cell != u.cell && cell != u.camp && cell != u.district && !shut.empty() && std::find(shut.begin(), shut.end(), ground->area[size_t(cell)]) != shut.end()) return no(Answer::Treaty);
    r.arrives = std::max<int>(1, (nations[u.nation].planHours + 1) / 2);
    if (cell == u.cell) return r;
    auto walk = [&](int from, int to, std::vector<int32_t>* way) {              // hours, with the nights
        if (from == to) return 0.0f;
        Unit there = u;
        there.cell = from, there.state = State::Ready;
        if (!route(there, to, true) || there.path.empty() || there.path.front() != to) return -1.0f;
        float h = 0;
        int at_ = from;
        for (size_t k = there.path.size(); k-- > 0;) { h += std::max(0.0f, cost(there, at_, ground->direction(at_, there.path[k]))), at_ = there.path[k]; if (way) way->push_back(at_); }
        return h * 1.05f;                                       // 0.65 of it in fifteen hours of light
    };
    int a = -1, b = -1;
    std::vector<int32_t> line;
    if (ground->apart(u.cell, cell) > kWalk && train(u, cell, nullptr, a, b, line) == Answer::Yes) {
        const float to = walk(u.cell, a, nullptr), from = walk(b, cell, nullptr);
        if (to >= 0 && from >= 0) {
            std::reverse(line.begin(), line.end());
            r.way = std::move(line), r.way.push_back(cell);
            r.rail = true;
            return r.march = int(to + from) + trainsFor(u) + int(r.way.size()) * 8 / 26, r;             // half of them to load, half to empty: two trains an hour
        }
    }
    const float h = walk(u.cell, cell, &r.way);
    if (h < 0) return no(Answer::NoWay);
    if (h > kMarch) return no(Answer::NoRail);
    return r.march = int(h), r;
}

Reply Campaign::station(int i, int cell, int wait) {
    Reply r = considerStation(i, cell);
    if (r) live(i, Life::ToGarrison, cell, hour + r.arrives + wait);
    return r;
}

// What it is, and where it belongs. In peace a division of his is one of these: in barracks (home); on a front (post or spare); on the way to a garrison (bound); on the way
// back to its own (none of them). Beside that: with the men of peace, or whole.
void Campaign::live(int i, Life how, int cell, int at) {
    Unit& u = units[size_t(i)];
    const bool barracks_ = u.home && u.state == State::Mobilising;
    switch (how) {
    case Life::SetsOut:                                         // out of its barracks with the men it has
        if (!barracks_) break;
        u.afoot = true, u.home = false, u.state = State::Ready, u.mission = Mission::Reserve, u.target = u.cell, u.nextTarget = -1, u.next = u.assault = -1, u.path.clear(), u.dug = 0;
        break;
    case Life::Joins: u.lodged = false; break;                  // its army has a new front, for all of it
    case Life::ToFront:                                         // man() takes it, whatever else it was about. Reservists of a crisis that are with it still go on their day
        u.bound = -1, u.leaves = 0, u.lodged = false;
        live(i, Life::SetsOut);
        break;
    case Life::ToGarrison:                                      // his order: `cell` is where it lives from its arrival on, and `at` the hour it sets out. A front its army holds does without it
        if (u.train == Rail::Marching) u.train = Rail::None, u.path.clear();
        u.post = -1, u.spare = false, u.held = false, u.lodged = false;
        for (int h = u.hq, n = 0; h >= 0 && n < 8; h = hqs[size_t(h)].parent, ++n) u.lodged |= ordered(hqs[size_t(h)]);
        if (u.train == Rail::None) u.nextTarget = -1;
        if (barracks_ && cell == u.camp && cell == u.cell) { u.bound = -1, u.leaves = 0; break; }                   // it stays where it is
        u.bound = cell, u.leaves = at;
        if (u.train == Rail::None && !barracks_) u.path.clear(), u.target = u.cell;
        break;
    case Life::Filled:                                          // called up, and its men have come to it
        u.men = war(u.nation) ? std::max(u.men, std::min(u.start, u.men + std::max(0, u.start - u.peace))) : u.start, u.afoot = false, u.parts = 0;
        break;
    case Life::StoodDown: u.ready = kNever, u.afoot = true, u.parts = at; break;           // on a front of his: the reservists go home at that hour, the others stay
    case Life::Parted: u.men = std::min(u.men, u.peace), u.parts = 0; break;
    case Life::Settles:                                         // its new garrison, or its own again; `at`: from so many squares off it is there
        if (u.bound >= 0) {
            if (ground->apart(u.cell, u.bound) <= at && u.cell != u.bound) put(i, u.bound);
            if (u.district < 0) u.district = u.camp;
            const bool walls = barracksAt(u.cell) || u.cell == u.district;
            u.camp = u.cell, u.bound = -1, u.tents = !walls;
            if (u.camp == u.district) u.district = -1, u.tents = false;
            if (u.district >= 0 && !exercising(i)) say(Event::Note, u.nation, u.cell, 1, u.name + " is now garrisoned " + (place(u.cell)[0] >= 'a' ? "" : walls ? "in " : "at ") + place(u.cell) + (walls ? "" : ", in tents and requisitioned houses"), true).unit = i;
        } else if (u.camp >= 0 && ground->apart(u.cell, u.camp) <= at && u.cell != u.camp) put(i, u.camp);
        u.next = u.assault = -1, u.path.clear(), u.target = u.cell, u.nextTarget = -1, u.leaves = 0;
        if (!u.afoot) break;                                    // called up: it stands there
        if (u.ready >= kNever) live(i, Life::Parted);           // at home the last reservist is discharged
        u.afoot = false, u.state = State::Mobilising, u.home = true, u.mission = Mission::Stand, u.dug = 0;              // and if they have been called meanwhile, they are waiting there
        break;
    case Life::AtWar: u.bound = -1, u.leaves = 0, u.lodged = false; break;                  // nobody moves house
    case Life::Turned:                                          // its staff makes it into something else, or it has been sent on leave: that is done in its own garrison
        u.afoot = false, u.bound = -1, u.leaves = u.parts = 0, u.post = -1, u.spare = false;
        if (war(u.nation)) break;
        u.home |= u.peace > 0;
        if (u.camp >= 0 && u.cell != u.camp && passes(u.nation, owner[size_t(u.camp)])) put(i, u.camp), u.target = u.cell;
        break;
    }
    stirred_ |= u.afoot || u.bound >= 0;
}

std::vector<int32_t> Campaign::lodgings(const std::vector<int>& who, int cell) const {
    std::vector<int32_t> out(who.size(), -1);
    if (cell < 0 || !ground->land[size_t(cell)]) return out;
    if (who.size() == 1) return {cell};                         // one goes where he points
    const Ground& g = *ground;
    const std::vector<uint8_t> shut = forbidden(player);
    struct Place { double far; int32_t cell; int room; };
    std::vector<Place> all;
    for (int y = -8; y <= 8; ++y) for (int x = -8; x <= 8; ++x) {
        const int qx = g.x(cell) + x, qy = g.y(cell) + y;
        if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
        const int c = qy * g.w + qx;
        if (!g.land[size_t(c)] || !passes(player, owner[size_t(c)]) || (!shut.empty() && std::find(shut.begin(), shut.end(), g.area[size_t(c)]) != shut.end())) continue;
        const int k = g.city[size_t(c)], people = k >= 0 ? g.cities[size_t(k)].people : 0;
        all.push_back({g.metres(c, cell) + (barracksAt(c) ? 0 : people >= 15 ? 12e3 : 25e3), c, people >= 100 ? 3 : people >= 15 ? 2 : 1});
    }
    for (auto& p : all) for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == player && !u.gone_() && std::find(who.begin(), who.end(), int(i)) == who.end() && (u.bound >= 0 ? u.bound : u.camp >= 0 ? u.camp : u.cell) == p.cell) --p.room;
    std::sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.far != b.far ? a.far < b.far : a.cell < b.cell; });
    size_t k = 0;
    for (auto& o : out) {
        while (k < all.size() && all[k].room <= 0) ++k;
        if (k == all.size()) { o = cell; continue; }
        o = all[k].cell, --all[k].room;
    }
    return out;
}

void Campaign::travel(int i, int cell) {
    Unit& u = units[size_t(i)];
    // Where the station is crowded no train gets away: after four days it goes on foot for three, and tries again.
    if (ground->apart(u.cell, cell) > kWalk && (hour - u.leaves) / 24 % 7 < 4 && entrain(i, cell)) return;
    u.mission = Mission::Reserve, u.target = cell, u.path.clear(), u.next = -1;
}
// Every hour: whoever is to go sets out, whoever has arrived moves in, whoever has no front any more goes back, and reservists reach those who are out or leave them.
void Campaign::stationed() {
    for (size_t k = 0; k < units.size(); ++k) {
        Unit& u = units[k];
        const int i = int(k);
        if (u.gone_() || (!u.afoot && u.bound < 0)) continue;
        if (u.afoot && (u.state == State::Mobilising || u.home)) { live(i, Life::Turned); continue; }
        const bool stands = u.train == Rail::None && u.inField() && u.state != State::Away, posted = u.post >= 0 || u.spare;
        if (u.parts && hour >= u.parts && u.ready >= kNever && !war(u.nation)) live(i, Life::Parted);
        // On the way to a garrison they come to it when it is there: who is called up waits for it.
        if (u.afoot && stands && hour >= u.ready && (posted || war(u.nation))) { live(i, Life::Filled); continue; }
        if (war(u.nation)) { live(i, Life::AtWar); continue; }
        if (u.bound >= 0 && hour < u.leaves) continue;
        if (!stands || u.nextTarget >= 0) continue;
        if (u.state == State::Mobilising) { if (u.home) live(i, Life::SetsOut), travel(i, u.bound); else live(i, Life::AtWar); continue; }
        const bool long_ = u.leaves && hour > u.leaves + 40 * 24;             // by then everybody has come home somehow, on lorries or by ordinary trains
        if (posted) continue;
        const int to = u.bound >= 0 ? u.bound : u.camp;
        if (!u.leaves && u.bound < 0 && (u.next >= 0 || !u.path.empty())) { u.leaves = hour, travel(i, to < 0 ? u.cell : to); continue; }           // it was marching to a post that is no longer its own: it turns round
        if (!long_ && (u.next >= 0 || !u.path.empty())) {       // on foot. With a long way before it, it asks for a train again every morning
            if (hour % 24 == 6 && to >= 0 && ground->apart(u.cell, to) > 2 * kWalk) entrain(i, to);
            continue;
        }
        if (!u.leaves) u.leaves = hour;                         // the way home begins
        if (to < 0 || !passes(u.nation, owner[size_t(to)])) { u.bound = u.cell, live(i, Life::Settles, -1, 1); continue; }           // that town is another country's by now
        const int far = ground->apart(u.cell, to);
        if (far <= 1 || (far <= 5 && u.target == u.cell && hour > u.leaves + 48) || long_) { live(i, Life::Settles, -1, long_ ? 1 << 20 : 5); continue; }      // others fill the square: there is room in its barracks
        travel(i, to);
    }
}

// ---- What an army is worth on a front --------------------------------------------------------------------------------
std::vector<uint8_t> Campaign::landOf(uint8_t n, const std::vector<int32_t>& from) const {
    std::vector<uint8_t> out(ground->size());
    std::vector<int32_t> queue;
    for (int32_t c : from) if (!out[size_t(c)]) out[size_t(c)] = 1, queue.push_back(c);
    for (size_t k = 0; k < queue.size(); ++k) for (int d = 0; d < 8; ++d) if (const int q = ground->step(queue[k], d); q >= 0 && !out[size_t(q)] && ground->land[size_t(q)] && passes(n, owner[size_t(q)])) out[size_t(q)] = 1, queue.push_back(q);
    return out;
}
float Campaign::battalions(const std::vector<int>& staffs, int upTo, const std::vector<int32_t>& line, bool now) const {
    const std::vector<uint8_t> land = line.empty() || staffs.empty() ? std::vector<uint8_t>{} : landOf(hqs[size_t(staffs[0])].nation, line);
    float n = 0;
    std::vector<uint8_t> in(units.size());
    for (int h : staffs) if (h >= 0 && size_t(h) < under_.size()) for (int i : under_[size_t(h)]) if (land.empty() || land[size_t(units[size_t(i)].cell)]) in[size_t(i)] = 1;
    for (size_t i = 0; i < units.size(); ++i) if (in[i]) {
        const Unit& u = units[i];
        const Type& t = types[size_t(u.type)];
        if (!u.inField() || u.held || t.local || u.dismissed || (now && u.lodged)) continue;
        const float all = t.battalions > 0 ? float(t.battalions) : float(u.start) / 900;
        n += u.wave >= 0 && u.wave <= upTo ? all : all * float(u.men) / float(std::max(1, u.start));
    }
    if (upTo >= 0) for (size_t k = 0; k < growth.size(); ++k) if (const Growth& g = growth[k]; g.unit.nation == player && g.wave >= 0 && g.wave <= upTo && (k >= grown.size() || grown[k] == -1))         // and those that are only lists of names
        for (size_t i = 0; i < units.size(); ++i) if (in[i] && units[i].id == g.from) { n += types[size_t(g.unit.type)].battalions > 0 ? float(types[size_t(g.unit.type)].battalions) : float(g.unit.start) / 900; break; }
    return n;
}

// ---- What the neighbours see -----------------------------------------------------------------------------------------
// Those who come from elsewhere: a garrison that has always been near the border provokes nobody, and in a trench there it is still the same men.
std::vector<Campaign::Witness> Campaign::witnesses(const std::vector<std::pair<int, int32_t>>& more) const {
    std::vector<Witness> out;
    if (!player || war(player)) return out;                     // in a war it is the war they look at
    // Only whom he has put somewhere himself: what the general staff gathers for a claim is his government's doing, and States counts that in its own way.
    std::vector<uint8_t> his(units.size());
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == player) his[i] = u.afoot || u.post >= 0 || u.spare || u.held || (u.district >= 0 && ground->apart(u.cell, u.camp) <= 2);
    for (auto& d : deployments) if (d.nation == player) for (int32_t h : d.hqs) if (size_t(h) < under_.size()) for (int i : under_[size_t(h)]) his[size_t(i)] = 0;
    for (auto& [who, cell] : more) if (who >= 0 && size_t(who) < his.size()) his[size_t(who)] = 1;
    if (std::none_of(his.begin(), his.end(), [](uint8_t h) { return h; })) return out;
    std::vector<int> waves_(kNations);
    for (auto& w : waves) ++waves_[w.nation];
    uint64_t beside = 0;
    for (int c : ground->landCells) if (owner[size_t(c)] == player) for (int d = 0; d < 8; ++d) if (const int q = ground->step(c, d); q >= 0 && ground->land[size_t(q)] && owner[size_t(q)]) beside |= 1ull << owner[size_t(q)];
    std::vector<int16_t> deep;
    for (int o = 1; o < kNations; ++o) if ((beside >> o & 1) && o != player && !friends(player, uint8_t(o)) && !enemies(player, uint8_t(o)) && !nations[size_t(o)].fallen) {
        borderWith(player, 1ull << o, deep);
        int64_t now = 0, then = 0;
        for (size_t i = 0; i < units.size(); ++i) {
            const Unit& u = units[i];
            if (!his[i] || u.gone_()) continue;
            const int from = u.district >= 0 ? u.district : u.camp >= 0 ? u.camp : u.cell;
            if (deep[size_t(from)] >= 0) continue;
            const bool there = u.inField() && u.train == Rail::None && deep[size_t(u.cell)] >= 0;
            bool goes = there;
            for (auto& [who, cell] : more) if (who == int(i)) goes = cell >= 0 && deep[size_t(cell)] >= 0;
            now += there ? u.men : 0, then += goes ? u.men : 0;
        }
        Witness w;
        w.nation = uint8_t(o), w.now = int(now * 10 / kMen), w.then = int(then * 10 / kMen);
        const int p = cabinets ? cabinets.power[o] : -1;
        w.covers = p >= 0 && !war(uint8_t(o)) && waves_[size_t(o)] > 1 && w.then >= kAnswer && view().side[p].day30 >= 20 && w.then * kShare >= view().side[p].day30;
        if (w.then >= kSeen || w.now >= kSeen) out.push_back(w);
    }
    return out;
}

// Every morning. It raises the alarm of that government, which arms the faster and is the firmer in a crisis with us, and is forgotten slowly: src/states.
void Campaign::noticed() {
    if (!player || !cabinets || cabinets.power[player] < 0) return;
    if (war(player)) return;                                    // whoever has covered his border against us does not disarm beside a war of ours: all stays as it was
    const std::vector<Witness> all = witnesses({});
    for (Cover& k : covers) k.size = 0;
    for (auto& w : all) {
        auto it = std::find_if(covers.begin(), covers.end(), [&](const Cover& k) { return k.nation == w.nation; });
        if (it == covers.end()) covers.push_back({w.nation}), it = covers.end() - 1;
        it->size = w.now, it->last = hour;
        if (w.covers) it->gone = -1, it->since = it->since < 0 ? hour : it->since;
        else if (it->gone < 0) it->gone = hour;
        const int p = cabinets.power[w.nation];
        if (p < 0 || war(w.nation) || w.now < kSeen) continue;
        const bool first = it->seen < 0;
        if (!first && hour / 24 % 7) continue;
        const bool rose = cabinets.states.sees(p, cabinets.power[player], w.now);           // on the first day, and then once a week
        if (!first) continue;
        it->seen = hour;                                        // he is told when they have noticed, and what it does
        say(Event::Note, w.nation, -1, 2, nations[w.nation].name + " has noticed " + std::to_string(std::max(3, w.now / 10)) + " more of our divisions at its border. It is " + (rose ? "more alarmed and " : "") + "arming faster").other = player;
    }
    for (Cover& k : covers) if (!k.size && k.gone < 0) k.gone = hour;
    for (Cover& k : covers) answerMass(k);
    // The treaty holds again, for a government has given way: whom he had sent there comes out.
    if (const auto shut = forbidden(player); !shut.empty()) {
        auto in = [&](int32_t c) { return c >= 0 && std::find(shut.begin(), shut.end(), ground->area[size_t(c)]) != shut.end(); };
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == player && !u.gone_() && (in(u.bound) || (u.district >= 0 && u.bound < 0 && in(u.camp))) && !in(u.district)) station(int(i), u.district >= 0 ? u.district : u.camp);
        for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.nation == player && painted(q)) {
            bool there = false;
            for (auto& p : stretch(player, q.running)) for (int32_t c : p) there |= in(c);
            if (there) releaseHq(int(h)), say(Event::Front, player, q.cell, 2, q.name + " has to leave its front: a treaty allows no troops there", true).hq = int32_t(h);
        }
    }
    std::erase_if(covers, [&](const Cover& k) { return !k.size && !k.on && hour > k.last + 90 * 24; });          // whoever comes back within a season is no news
}
void Campaign::answerMass(Cover& k) {
    const uint8_t n = k.nation;
    if (war(n) || nations[n].fallen) { k.on = false; return; }
    // Has its government called men up for a crisis of its own? Those it sends home itself when that is over.
    bool engaged = false;
    if (const int p = cabinets.power[n]; p >= 0) for (size_t q = 0; q < cabinets.data->questions.size(); ++q) if (const auto& c = cabinets.states.crisis(int(q)); c.stage > states::States::Quiet && c.stage < states::States::Settled) engaged |= c.did[p] >= 2 || (c.claimant == p && c.called);
    if (!k.on) {
        if (k.gone >= 0) { k.since = -1; return; }
        if (k.since < 0 || hour < k.since + kLooks) return;
        k.on = true, k.called = false;
        say(Event::Note, n, -1, 2, nations[n].name + (called(n) < 0 ? " has seen our divisions at its border and is calling up its border troops" : " has seen our divisions at its border and is moving troops towards it")).other = player;
    } else if (k.gone >= 0 && hour > k.gone + kCalm) {
        k.on = false, k.since = -1;
        const bool mine = std::exchange(k.called, false);
        if (!mine || called(n) != 0 || engaged) return;         // whom its government has called up for something else stays for that
        standDown(n);
        say(Event::Note, n, -1, 1, nations[n].name + " withdraws its divisions from our border").other = player;
        return;
    }
    if (k.gone < 0 && called(n) < 0) callUp(n, 0), k.called = true;           // also when somebody else has sent them home while we still stand there
    // As many as he sees, spread along that border: those of his that are under arms, the nearest first.
    std::vector<int32_t> line;
    for (auto& p : border(n, 1ull << player).pieces) line.insert(line.end(), p.begin(), p.end());
    if (line.empty()) return;
    const int most = std::clamp(k.size / 10, 1, 24);
    std::vector<uint8_t> goes(units.size());
    for (int q = 0; q < most; ++q) {
        const int32_t to = line[size_t(q * 2 + 1) * line.size() / size_t(2 * most)];
        int best = -1;
        double far = 400e3;
        for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == n && !goes[i] && u.state == State::Ready && !u.dismissed && !types[size_t(u.type)].local && types[size_t(u.type)].kind != Type::Fortress) {
            const double d = ground->metres(u.train != Rail::None || !u.path.empty() ? u.target : u.cell, to);
            if (d < far) far = d, best = int(i);
        }
        if (best < 0) break;
        goes[size_t(best)] = 1;
        Unit& u = units[size_t(best)];
        if (u.train != Rail::None || !u.path.empty() || u.next >= 0 || u.nextTarget >= 0 || ground->apart(u.cell, to) <= 2) continue;
        if (ground->apart(u.cell, to) <= kWalk || !entrain(best, to)) send(u, Mission::Hold, to, 0);
    }
}

// ---- Attacks prepared in peace -----------------------------------------------------------------------------------------
void Campaign::begins() {
    for (size_t h = 0; h < hqs.size(); ++h) if (Hq& q = hqs[h]; q.prepared) {
        const uint8_t o = owner[size_t(q.plan_.objective)];
        if (!war(q.nation)) continue;
        if (friends(q.nation, o) || nations[o].fallen) {          // its covering troops, or somebody else, have been quicker
            q.prepared = false;
            say(Event::Front, q.nation, q.plan_.objective, 1, (friends(q.nation, o) ? place(q.plan_.objective) + " is already ours, and the attack that " + q.name + " had prepared is cancelled" : nations[o].name + " is no longer fighting, and the attack that " + q.name + " had prepared on " + place(q.plan_.objective) + " is cancelled"), true).hq = int32_t(h);
            continue;
        }
        if (!enemies(q.nation, o)) { q.planSince = -1; continue; }                // another war
        if (q.planSince < 0) q.planSince = hour;
        if (waits && q.asked < 0) q.asked = hour;               // it knows what to do: no question
        int64_t all = 0, up = 0;
        for (int i : under_[h]) if (const Unit& u = units[size_t(i)]; !u.held && types[size_t(u.type)].kind != Type::Fortress && !types[size_t(u.type)].local) all += u.start, up += u.state == State::Ready && !u.afoot ? u.start : 0;
        if (!up || (up * 100 < all * kFull && hour < q.planSince + kPatience)) continue;
        const Directive d = q.plan_;
        q.prepared = false;
        const std::string name = q.name, late = up * 100 < all * kFull ? ", without waiting for the last of its reservists" : "";
        const Reply r = direct(int(h), d);
        say(Event::Front, q.nation, d.objective, 2, r ? name + " begins the attack you prepared on " + place(d.objective) + late : hqs[h].name + " cannot begin the attack you prepared on " + place(d.objective) + ": " + words(r.answer), true).hq = int32_t(h);
    }
}
}  // namespace campaign
