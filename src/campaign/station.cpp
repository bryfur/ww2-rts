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
    std::vector<uint8_t> out;
    if (!cabinets || cabinets.power[n] < 0 || ground->area.size() != ground->size()) return out;
    for (size_t q = 0; q < cabinets.data->table; ++q) if (const auto& k = cabinets.data->questions[q]; k.claimant == cabinets.power[n] && k.target < 0 && k.form == states::Question::March) {
        states::Facts held;
        std::string wrong;
        if (states::parse(*cabinets.data, "held:" + k.id, held, wrong) && !cabinets.states.holds(held)) out.insert(out.end(), cabinets.gives[q].begin(), cabinets.gives[q].end());
    }
    return out;
}
bool Campaign::autumn() const {
    const calendar::Date d = calendar::dateOf(hour / 24);
    return d.month == 9 || (d.month == 8 && d.day >= 10);
}

bool Campaign::harvest(uint8_t n) const {
    const calendar::Date d = calendar::dateOf(hour / 24);
    return d.month == 8 && d.day == 10 && hour % 24 == 8 && !war(n) && std::any_of(units.begin(), units.end(), [&](const Unit& u) { return u.nation == n && !u.gone_() && cadre(u) && u.drilled != d.year; });
}

Reply Campaign::considerStation(int i, int cell, bool exercise) const {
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
    if (!cadre(u) && u.state != State::Ready) return no(Answer::Mobilising);
    if (!passes(u.nation, owner[size_t(cell)])) return no(Answer::Neutral);
    if (const auto shut = forbidden(u.nation); cell != u.cell && !shut.empty() && std::find(shut.begin(), shut.end(), ground->area[size_t(cell)]) != shut.end()) return no(Answer::Treaty);
    if (exercise && (!cadre(u) || !autumn())) return no(Answer::NotNow);
    if (exercise && u.drilled == calendar::dateOf(hour / 24).year) return no(Answer::Drilled);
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
            return r.march = int(to + from) + trainsFor(u) + int(r.way.size()) * 8 / 26, r;             // half of them to load, half to empty: two trains an hour
        }
    }
    const float h = walk(u.cell, cell, &r.way);
    if (h < 0) return no(Answer::NoWay);
    if (h > kMarch) return no(Answer::NoRail);
    return r.march = int(h), r;
}

Reply Campaign::station(int i, int cell, int wait, bool exercise) {
    Reply r = considerStation(i, cell, exercise);
    if (!r) return r;
    Unit& u = units[size_t(i)];
    if (!cadre(u)) {                                            // called up: it goes as in war, and what it was given is where it lives afterwards
        u.nextTarget = -1, u.held = false;
    }
    if (u.train == Rail::Marching) u.train = Rail::None, u.path.clear();
    u.lodged = false;
    for (int h = u.hq, n = 0; h >= 0 && n < 8; h = hqs[size_t(h)].parent, ++n) u.lodged |= painted(hqs[size_t(h)]);         // its army keeps its front without it
    u.post = -1, u.spare = false, u.nextTarget = -1;
    u.exercise = exercise ? Unit::Going : Unit::NoExercise;
    if (!exercise && cell == u.camp && !u.afoot && u.cell == cell) { u.bound = -1; return r; }        // it stays where it is
    u.bound = cell, u.leaves = hour + r.arrives + wait;
    if (u.afoot) u.path.clear(), u.target = u.cell;
    stirred_ = true;
    return r;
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

void Campaign::setOut(int i) {
    Unit& u = units[size_t(i)];
    if (u.state != State::Mobilising || !u.home) return;
    u.afoot = true, u.home = false, u.state = State::Ready, u.mission = Mission::Reserve, u.target = u.cell, u.nextTarget = -1, u.next = u.assault = -1, u.path.clear(), u.dug = 0;
}
void Campaign::travel(int i, int cell) {
    Unit& u = units[size_t(i)];
    if (ground->apart(u.cell, cell) > kWalk && entrain(i, cell)) return;
    u.mission = Mission::Reserve, u.target = cell, u.path.clear(), u.next = -1;
}
// Into barracks, or what there is.
void Campaign::settle(int i) {
    Unit& u = units[size_t(i)];
    if (u.bound >= 0) {
        if (ground->apart(u.cell, u.bound) <= 1 && u.cell != u.bound) put(i, u.bound);
        if (u.district < 0) u.district = u.camp;
        const bool walls = barracksAt(u.cell) || u.cell == u.district;
        u.camp = u.cell, u.bound = -1, u.tents = !walls;
        if (u.camp == u.district) u.district = -1, u.tents = false;
        if (u.district >= 0) say(Event::Note, u.nation, u.cell, 1, u.name + " has its garrison " + (walls ? "" : "in tents and requisitioned houses ") + (place(u.cell)[0] >= 'a' ? "" : walls ? "in " : "at ") + place(u.cell) + " now", true).unit = i;
    } else if (u.camp >= 0 && ground->apart(u.cell, u.camp) <= 1 && u.cell != u.camp) put(i, u.camp);
    u.next = u.assault = -1, u.path.clear(), u.target = u.cell, u.nextTarget = -1, u.leaves = 0, u.exercise = Unit::NoExercise;
    if (u.afoot && u.ready >= kNever && u.peace > 0) u.men = std::min(u.men, u.peace);          // at home the last reservist is discharged
    if (u.afoot) u.afoot = false, u.state = State::Mobilising, u.home = true, u.mission = Mission::Stand, u.dug = 0;         // and if they have been called meanwhile, they are waiting there
}

// Every hour: whoever is to go sets out, whoever has arrived moves in, whoever has no front any more goes back, and reservists reach those who are out.
void Campaign::stationed() {
    for (size_t k = 0; k < units.size(); ++k) {
        Unit& u = units[k];
        const int i = int(k);
        if (u.gone_() || (!u.afoot && u.bound < 0)) continue;
        if (u.afoot && (u.state == State::Mobilising || u.home)) { u.afoot = false, u.leaves = 0; continue; }          // it is being turned into something else, or sent on leave
        const bool posted = u.post >= 0 || u.spare;
        if (u.afoot && u.ready >= kNever && u.leaves && hour >= u.leaves && u.bound < 0 && u.exercise == Unit::NoExercise && !war(u.nation) && (posted || u.men > u.peace)) {       // the reservists of a crisis leave two weeks after it: terms.cpp
            u.men = std::min(u.men, u.peace);
            if (posted) u.leaves = 0;                           // whatever it sets out for later has an hour of its own
        }
        // War: nobody moves house. Whoever is on the way gets off where he is wanted, and those who are due come to him there.
        const bool stands = u.train == Rail::None && u.inField() && u.state != State::Away;
        if (u.afoot && stands && hour >= u.ready && (u.post >= 0 || u.spare || u.exercise == Unit::AtIt || war(u.nation))) { u.exercise = Unit::NoExercise, u.men = war(u.nation) ? std::max(u.men, std::min(u.start, u.men + std::max(0, u.start - u.peace))) : u.start, u.afoot = false, u.leaves = 0; continue; }
        if (war(u.nation)) { u.bound = -1, u.exercise = Unit::NoExercise, u.leaves = u.afoot ? u.leaves : 0; continue; }
        if (u.bound >= 0 && hour < u.leaves) continue;
        if (!stands || u.nextTarget >= 0) continue;
        if (u.state == State::Mobilising) { if (u.home) setOut(i), travel(i, u.bound); else u.bound = -1; continue; }
        if (u.exercise == Unit::AtIt && u.post < 0 && !u.spare) {               // marches, bridges, an attack by the whole division: what no barracks square teaches
            if (hour % 24 == 12 && u.experience < kLearnt) u.experience = int16_t(std::min(kLearnt, u.experience + kLearns));
            if (hour < u.leaves) continue;
            u.exercise = Unit::NoExercise, u.leaves = 0, u.lodged = false;             // and back to its army's front, if there is one
        }
        if (u.post >= 0 || u.spare || u.next >= 0 || !u.path.empty()) continue;
        const int to = u.bound >= 0 ? u.bound : u.camp;
        if (!u.leaves) u.leaves = hour;
        if (to < 0 || !passes(u.nation, owner[size_t(to)])) { u.bound = u.cell, settle(i); continue; }           // that town is another country's by now
        const int far = ground->apart(u.cell, to);
        if (u.exercise == Unit::Going && (far <= 1 || (u.target == u.cell && far <= 5 && hour > u.leaves + 48))) {
            u.exercise = Unit::AtIt, u.bound = -1, u.leaves = hour + kExercise, u.drilled = int16_t(calendar::dateOf(hour / 24).year);
            continue;
        }
        if (u.exercise == Unit::Going && hour > u.leaves + 40 * 24) { u.exercise = Unit::NoExercise, u.bound = -1, u.leaves = 0; continue; }           // it never got there
        if (far <= 1 || (u.target == u.cell && far <= 5 && hour > u.leaves + 48) || hour > u.leaves + 40 * 24) { settle(i); continue; }      // or as near as it could get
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
    if (!player) return out;
    uint64_t beside = 0;
    for (int c : ground->landCells) if (owner[size_t(c)] == player) for (int d = 0; d < 8; ++d) if (const int q = ground->step(c, d); q >= 0 && ground->land[size_t(q)] && owner[size_t(q)]) beside |= 1ull << owner[size_t(q)];
    // Only whom he has put somewhere himself: what the general staff gathers for a claim is his government's doing, and States counts that in its own way.
    std::vector<uint8_t> his(units.size());
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == player) his[i] = u.afoot || u.district >= 0 || u.post >= 0 || u.spare || u.held;
    for (auto& d : deployments) if (d.nation == player) for (int32_t h : d.hqs) if (size_t(h) < under_.size()) for (int i : under_[size_t(h)]) his[size_t(i)] = 0;
    for (auto& [who, cell] : more) if (who >= 0 && size_t(who) < his.size()) his[size_t(who)] = 1;
    std::vector<int> waves_(kNations);
    for (auto& w : waves) ++waves_[w.nation];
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
    if (!player || !cabinets) return;
    const std::vector<Witness> all = witnesses({});
    for (Cover& k : covers) k.size = 0;
    for (auto& w : all) {
        auto it = std::find_if(covers.begin(), covers.end(), [&](const Cover& k) { return k.nation == w.nation; });
        if (it == covers.end()) covers.push_back({w.nation}), it = covers.end() - 1;
        it->size = w.now;
        if (w.covers) it->gone = -1, it->since = it->since < 0 ? hour : it->since;
        else if (it->gone < 0) it->gone = hour;
        if (it->seen < 0 && cabinets.power[w.nation] >= 0 && !war(w.nation)) {          // he is told when they have noticed, and what it does
            it->seen = hour;
            say(Event::Note, w.nation, -1, 2, nations[w.nation].name + " has noticed " + std::to_string(std::max(3, w.now / 10)) + " divisions more of ours at its border: it grows more alarmed, and arms the faster").other = player;
        }
        if (w.now >= kSeen && hour / 24 % 7 == 0) if (const int p = cabinets.power[w.nation]; p >= 0) cabinets.states.sees(p, cabinets.power[player], w.now);
    }
    for (Cover& k : covers) if (!k.size && k.gone < 0) k.gone = hour;
    for (Cover& k : covers) answerMass(k);
    std::erase_if(covers, [&](const Cover& k) { return !k.size && !k.on && k.gone >= 0 && hour > k.gone + 90 * 24; });          // whoever comes back within a season is no news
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
        say(Event::Note, n, -1, 2, nations[n].name + (called(n) < 0 ? " has seen our divisions at its border and calls up its covering troops" : " has seen our divisions at its border and moves troops up to it")).other = player;
    } else if (k.gone >= 0 && hour > k.gone + kCalm) {
        k.on = false, k.since = -1;
        const bool mine = std::exchange(k.called, false);
        if (!mine || called(n) != 0 || engaged) return;         // whom its government has called up for something else stays for that
        standDown(n);
        say(Event::Note, n, -1, 1, nations[n].name + " sends the divisions at our border home again").other = player;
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
            say(Event::Front, q.nation, q.plan_.objective, 1, place(q.plan_.objective) + " is ours already: the attack that " + q.name + " had prepared is not needed", true).hq = int32_t(h);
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
        const std::string name = q.name + (up * 100 < all * kFull ? " waits no longer for its reservists and" : " has its men and");
        const Reply r = direct(int(h), d);
        say(Event::Front, q.nation, d.objective, 2, r ? name + " begins the attack you prepared, on " + place(d.objective) : hqs[h].name + " cannot begin the attack you prepared on " + place(d.objective) + ": " + words(r.answer), true).hq = int32_t(h);
    }
}
}  // namespace campaign
