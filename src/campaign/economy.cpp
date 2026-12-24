// The campaign and the war economy behind it (src/nation). Every evening the fronts report what they used and lost; the
// economy answers with what left its depots some days before, with weapons, men and new divisions. What the player signs on
// the economy's sheet reaches the front this way, and a lost battle or province reaches the works.
#include "campaign.hpp"
#include "map/world.hpp"
#include "nation/build.hpp"
#include <algorithm>
#include <deque>

namespace campaign {
using namespace nation;

namespace {
// Where the war of each neighbour is fought, for the shares between fronts, seen from Germany. Everything else is the east.
Front frontAgainst(const std::string& n) {
    for (const char* w : {"France", "Belgium", "Netherlands", "Luxembourg", "Luxemburg", "United Kingdom", "Ireland", "Spain", "Portugal"}) if (n == w) return West;
    for (const char* w : {"Denmark", "Norway", "Sweden", "Finland", "Iceland"}) if (n == w) return North;
    for (const char* w : {"Italy", "Yugoslavia", "Greece", "Bulgaria", "Albania", "Turkey", "Switzerland"}) if (n == w) return South;
    return East;
}
// Seen from anywhere else: by the compass between the capitals, a little in favour of north and south, for the fronts of Europe run that way less often.
Front frontBetween(double x, double y) { return std::abs(x) * 0.8 > std::abs(y) ? x > 0 ? East : West : y > 0 ? North : South; }
bool tank(int k) { return k >= LightTank && k <= TankHunter; }
bool gun(int k) { return k == FieldGun || k == HeavyHowitzer; }
int role(int k) { return k == Fighter || k == Heavyfighter ? int(Role::Fighter) : k == Bomber ? int(Role::Bomber) : k == DiveBomber ? int(Role::Dive) : k == OtherPlane ? int(Role::Recon) : -1; }
std::string month(int m) {
    static const char* const names[] = {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December"};
    return std::string(names[nation::dateOfMonth(m).month - 1]) + " " + std::to_string(nation::dateOfMonth(m).year);
}
constexpr int kDays = 8;                                        // of usual use the depots at the railheads aim to hold. Invented
constexpr int kFresh = 350;                                    // experience of men from the depots, where a division of 1939 has 500. Invented
constexpr int kRear = 6;                                        // squares from the nearest enemy ground where a division can be made up again: some 50 km. Invented
constexpr int64_t kIdle = 16;                                   // kilograms of fuel a day for each lorry of a division that stands still. Invented
}  // namespace

void Campaign::muster(Country& home) {
    const Ground& g = *ground;
    // Each square of Germany belongs to the front of the nearest neighbour.
    auto& front = home.front;
    front.assign(g.size(), 255);
    std::vector<uint8_t> of(nations.size(), East);
    int capital = -1;
    for (auto& q : g.cities) if (q.capital && q.country == home.nation) capital = q.cell;
    for (size_t n = 1; n < nations.size(); ++n) if (home.id == "DE") of[n] = uint8_t(frontAgainst(nations[n].name));
        else for (auto& q : g.cities) if (q.capital && q.country == n && capital >= 0) of[n] = uint8_t(frontBetween(g.mapX(q.cell) - g.mapX(capital), g.mapY(q.cell) - g.mapY(capital)));
    std::deque<int> next;
    for (int c : g.landCells) if (uint8_t h = law[size_t(c)]; h && h != home.nation) front[size_t(c)] = of[h], next.push_back(c);
    while (!next.empty()) {
        const int c = next.front();
        next.pop_front();
        for (int d = 0; d < 8; d += 2) if (int q = g.step(c, d); q >= 0 && front[size_t(q)] == 255) front[size_t(q)] = front[size_t(c)], next.push_back(q);
    }
    for (auto& f : front) if (f == 255) f = Home;
    if (g.south()) for (int c : g.landCells) if (g.desert[size_t(c)]) front[size_t(c)] = South;        // whatever is fought with there comes out of that front's depots

    Economy& e = home.economy;
    e.policy = home.files->start, e.begin(home.files->data);
    home.taken.assign(home.files->events.size(), 0), home.since.assign(home.regions.size(), -1);
    std::vector<uint8_t> used(e.formations().size());
    // Divisions the plan knows by name are themselves; the others are taken in turn.
    for (auto& u : units) if (u.nation == home.nation) for (size_t i = 0; i < used.size() && u.formation < 0; ++i)
        if (const int p = e.formations()[i].plan; !used[i] && p >= 0) if (const std::string& id = home.files->data->plan[size_t(p)].id; id == u.id || id == u.id + "m") used[i] = 1, u.formation = int16_t(i);
    for (auto& u : units) if (u.nation == home.nation) {
        for (size_t i = 0; i < used.size() && u.formation < 0; ++i)
            for (int k : home.kinds[size_t(u.type)]) if (!used[i] && e.formations()[i].type == k) { used[i] = 1, u.formation = int16_t(i); break; }
        home.countedGuns += u.guns;
        // What was loaded in August: half of what the divisions carry, over again.
        auto& d = home.depot[home.frontOf(u.cell)];
        const Type& t = types[size_t(u.type)];
        const int64_t shells = shellLoad(t) / 2;
        for (int c = 0; c < kShells; ++c) d.shells[c] += shells * kParts[c] / 1000;
        d.fuel += fuelLoad(t) / 2, d.dayShells += shells / kDays, d.dayFuel += fuelLoad(t) / 2 / kDays;
    }
    for (auto& w : wings) if (w.role != Role::Transport && w.nation == home.nation) {
        const int64_t day = w.planes * home.files->data->get("avgas_per_sortie");
        home.depot[home.frontOf(w.cell)].avgas += day * kDays, home.depot[home.frontOf(w.cell)].dayAvgas += day;
        home.countedPlanes[int(w.role)] += w.planes;
    }
}

bool Campaign::fights(uint8_t nation, const std::string& land) const {
    for (size_t n = 0; n < nations.size(); ++n) if (nations[n].name == land) return enemies(nation, uint8_t(n)) && !nations[n].fallen;
    return false;
}

void Campaign::account(Country& home) {
    Economy& e = home.economy;
    const Data& data = *home.files->data;
    if (e.today() != hour / 24) return;                         // it began on the same morning
    if (home.following) nation::decide(*home.files, e); else nation::lapse(*home.files, e);
    // Too few officers: every order takes longer from staff to staff, a quarter where there are 70 in a hundred. Ours.
    if (home.planHours && e.officers() > 0) nations[home.nation].planHours = int8_t(std::min<int64_t>(100, home.planHours * staffs_[home.nation] / 100 * (1000 + std::clamp<int64_t>((900 - e.led()) * 5 / 4, 0, 500)) / 1000));

    // Which regions are held, and what is taken with them. Bombing, trade and the rest follow the calendar.
    for (size_t r = 0; r < home.regions.size(); ++r) {
        int64_t ours = 0;
        // In a land whose people do not work for him less comes out than history's figures have, which know a quiet occupation: occupied.cpp.
        for (int c : home.regions[r]) if (friends(home.nation, owner[size_t(c)])) { const peace::Hold* h = affairs.holds.empty() || law[size_t(c)] == owner[size_t(c)] ? nullptr : holdOf(law[size_t(c)], owner[size_t(c)]); ours += h ? std::min(1000, h->works + 200) : 1000; }
        if (home.regions[r].empty()) continue;
        e.hold(int(r), int(ours / int64_t(home.regions[r].size())));
        if (home.since[r] < 0 && e.held(int(r)) >= 700) home.since[r] = e.today();
    }
    // Loot is carried off over weeks: as many days after a country falls as in history after its first row.
    std::vector<int> first(home.regions.size(), -1);
    for (auto& c : home.files->events) if (!c.needs.empty()) if (int r = data.region(c.needs); first[size_t(r)] < 0) first[size_t(r)] = c.day;
    for (size_t i = 0; i < home.taken.size(); ++i) {
        auto& c = home.files->events[i];
        if (home.taken[i] || c.key.rfind("cause.", 0) == 0 || c.key.rfind("need.", 0) == 0 || c.key.rfind("away.", 0) == 0 || c.key.rfind("region.", 0) == 0 || c.key == "recall") continue;
        bool now = c.day <= e.today();
        // What comes of a war comes with that war: a blockade as soon as it is declared, bombs on their day if it is still fought then.
        if (!c.war.empty()) {
            const bool at = fights(home.nation, c.war);
            if (c.key.rfind("bomb.", 0) == 0) { if (now && !at) home.taken[i] = 1; now = now && at; }
            else now = at;
        }
        if (c.key.rfind("route.", 0) == 0) if (const int r = data.route(c.key.substr(6)); r >= 0 && data.routes[size_t(r)].blockade && e.sailed(r)) { home.taken[i] = now; continue; }        // the navies keep the blockade now
        if (c.key == "war" && c.war.empty()) now = bool(nations[home.nation].foes);      // the reserve is called up when there is a war, or somebody has called it before. A row that names a country: only a war with that one is a great war
        if (c.key == "war" && !e.peace()) now = false;
        if (!c.needs.empty()) {
            const int r = data.region(c.needs), since = home.since[size_t(r)];
            now = since >= 0 && e.held(r) >= 700 && e.today() - since >= c.day - first[size_t(r)];
        }
        const bool calm = e.peace();
        if (now) nation::happen(c, e), home.taken[i] = 1;
        if (calm && !e.peace()) {                               // the districts' own divisions have their men out of the same reserve
            int64_t men = 0;
            for (auto& u : units) if (u.nation == home.nation && !u.gone_() && u.formation < 0 && !u.peace && u.wave >= 0) men += u.start;
            e.draft(men);
        }
    }

    // What the army's plan waits for: what the governments know to be so; without governments, what is held.
    for (size_t i = 0; i < data.causes.size(); ++i) if (const std::string& w = data.causes[i].word; e.known(int(i)) < 0 && w != "augustprogramme" && w != "level:DE-3") {
        states::Facts fact;
        std::string wrong;
        if (cabinets && states::parse(*cabinets.data, w, fact, wrong)) { if (cabinets.states.holds(fact)) e.learn(int(i)); continue; }
        static const std::pair<const char*, const char*> lands[] = {{"held:austria", "austria"}, {"held:sudetenland", "sudeten"}, {"held:prague", "bohemia"}};
        for (auto& [word, land] : lands) if (const int r = data.region(land); w == word && r >= 0 && e.held(r) >= 700) e.learn(int(i));
    }

    // Losses and wishes, by front.
    Demand d;
    const Demand coming = e.onTheWay();
    int64_t weight[kFronts] = {}, load[kFronts] = {}, tankful[kFronts] = {}, fallen = 0, all = 0;
    int32_t guns = 0;
    int64_t tolls = 0, away = 0;
    for (auto& u : units) if (u.nation == home.nation) tolls += u.toll;
    // Prisoners, interned and scattered men are gone for good; of the others one in three is dead, two are wounded.
    const Nation& k = nations[home.nation];
    const int64_t gonePart = std::clamp<int64_t>(k.prisoners + k.interned + k.scattered - home.countedTaken, 0, tolls);
    home.countedTaken = k.prisoners + k.interned + k.scattered;
    for (auto& u : units) if (u.nation == home.nation) {
        const int f = home.frontOf(u.cell);
        const int64_t taken = tolls ? u.toll * gonePart / tolls : 0, dead = taken + (u.toll - taken) / 3;
        d.front[f].dead += dead, d.front[f].hurt += u.toll - dead, fallen += u.toll, weight[f] += u.toll;
        u.toll = 0;
        if (u.gone_()) {
            if (u.formation >= 0) e.lose(u.formation), u.formation = -1;
            continue;
        }
        const Type& t = types[size_t(u.type)];
        guns += u.guns, weight[f] += 20, ++all;
        if (resting(int(&u - units.data()))) {                  // the economy fills it up at home, in its own time
            u.ready = hour + 24 * std::max(4, e.daysLeft(u.formation));
            continue;
        }
        if (u.state == State::OnTrain && cadre(u)) d.front[f].trains += wagons(u);
        if (u.home || u.afoot) { away += u.start - u.men; continue; }      // on leave: nobody is missing, and nothing is burnt
        d.front[f].men += u.start - u.men;
        load[f] += shellLoad(t) / 2, tankful[f] += fuelLoad(t) / 2;
        if (u.state == State::OnTrain) d.front[f].trains += 600;
        if (u.cut || u.state == State::OnTrain || u.state == State::OnShip || u.state == State::Away) continue;          // out of the depot's reach
        auto& q = home.depot[f];
        const int64_t burnt = std::min(q.fuel, t.trucks * kIdle);
        q.fuel -= burnt, q.usedFuel += t.trucks * kIdle;
        for (int c = 0; c < kShells; ++c) q.shells[c] -= std::min<int64_t>(q.shells[c], kParts[c]);           // a tonne a day in outposts and training
        q.usedShells += 1000;
    }
    if (e.peace()) {                                            // who stands beside the peace strength came out of the reserve; new divisions have their recruits from the economy
        int64_t called = 0;
        for (auto& u : units) if (u.nation == home.nation && !u.gone_() && u.wave >= 0 && u.ready < kNever) called += std::max(0, u.men - u.peace);
        // What history called back for a small war or a crisis is there as well: these men fill the divisions, whoever else has been called.
        e.recall(std::max(called, nation::recalls(*home.files, e.today(), [&](const std::string& land) { return fights(home.nation, land); })));
    }
    if (e.peace()) away = 0;                                    // in garrison: that a division has two thirds of its men is the economy's reckoning too
    e.furlough(away - home.onLeave), home.onLeave = away;
    int32_t squadrons[4] = {}, short_ = 0;
    for (auto& w : wings) if (w.role != Role::Transport && w.nation == home.nation) squadrons[int(w.role)] += w.planes, short_ += w.role == Role::Recon ? w.start - w.planes : 0;
    // Tanks, guns, then aircraft by Role.
    int64_t have[6] = {}, gone[6] = {k.tanksLost - home.countedTanks, std::max(0, home.countedGuns - guns)};
    for (int r = 0; r < 4; ++r) gone[2 + r] = std::max(0, home.countedPlanes[r] - squadrons[r]);
    home.countedTanks = k.tanksLost;
    auto group = [&](int k) { return tank(k) ? 0 : gun(k) ? 1 : role(k) >= 0 ? 2 + role(k) : -1; };
    for (size_t i = 0; i < data.designs.size(); ++i) if (int k = group(data.designs[i].kind); k >= 0) have[k] += e.fielded(int(i));
    int busiest = Home;
    for (int f = 0; f < kFronts; ++f) if (weight[f] > weight[busiest]) busiest = f;
    for (size_t i = 0; i < data.designs.size(); ++i) {
        const int kind = data.designs[i].kind, k = group(kind);
        // Rifles, lorries and the rest go with the men; a lorry in two thousand breaks down for good every day. Ours.
        const int64_t part = kind <= FlakHeavy || kind == Carrier || kind == Tractor || kind == Truck ? fallen * 700 / std::max<int64_t>(1, e.field()) : 0;
        int64_t n = k >= 0 ? e.fielded(int(i)) * gone[k] * 1000 / std::max<int64_t>(1, have[k]) : e.fielded(int(i)) * part / 1000;
        if (kind == Truck || kind == Tractor) n += e.fielded(int(i)) / 2000;
        d.front[busiest].lost[i] = n;
    }
    nation::ask(e, d, weight);
    // Reconnaissance aircraft are among "trainers and others" there: only what is missing is asked for.
    int64_t underWay = home.planes[int(Role::Recon)];
    for (auto& f : coming.front) underWay += f.want[OtherPlane];
    d.front[busiest].want[OtherPlane] = std::max<int64_t>(0, int64_t(short_) * 1000 - underWay) / 4;
    for (int f = 0; f < kFronts; ++f) {
        auto& q = home.depot[f];
        auto& o = d.front[f];
        q.dayShells += (q.usedShells - q.dayShells) / 6, q.dayFuel += (q.usedFuel - q.dayFuel) / 6, q.dayAvgas += (q.usedAvgas - q.dayAvgas) / 6;
        const int64_t shells = std::max(load[f], q.dayShells * kDays), fuel = std::max(tankful[f], q.dayFuel * kDays);
        int64_t fuelComing = coming.front[f].fuel[1] + coming.front[f].fuel[2];
        for (int c = 0; c < kShells; ++c) o.shells[c] = std::max<int64_t>(0, (shells + q.usedShells * 3) * kParts[c] / 1000 - q.shells[c] - coming.front[f].shells[c]) / 2;
        const int64_t f1 = std::max<int64_t>(0, fuel + q.usedFuel * 3 - q.fuel - fuelComing) / 2;
        o.fuel[0] = std::max<int64_t>(0, q.dayAvgas * (kDays + 3) - q.avgas - coming.front[f].fuel[0]) / 2, o.fuel[1] = f1 * 78 / 100, o.fuel[2] = f1 - o.fuel[1];
        o.men = std::max<int64_t>(0, o.men - q.men - coming.front[f].men);
        o.trains += int32_t(data.get("trains_usual", 1500) * weight[f] / std::max<int64_t>(1, all * 20 + fallen));
        q.usedShells = q.usedFuel = q.usedAvgas = 0;
    }

    const bool garrisons = e.peace() && !nations[home.nation].foes;           // not in a small war that does not end the peace of its economy: then the depots feed a front
    if (garrisons) d = nation::usual(e, d);                     // the recruits go to their garrisons, the map need not carry them
    Demand far;                                                 // a war beyond the map takes its share, and none of that comes to a depot here
    nation::beyond(*home.files, e, far);
    for (int f = 0; f < kFronts; ++f) {
        auto &a = d.front[f], &b = far.front[f];
        for (int c = 0; c < kShells; ++c) a.shells[c] += b.shells[c];
        for (int k = 0; k < 3; ++k) a.fuel[k] += b.fuel[k];
        for (int i = 0; i < kDesigns; ++i) a.lost[i] += b.lost[i], a.broken[i] += b.broken[i];
        a.dead += b.dead, a.hurt += b.hurt, a.trains += b.trains;
    }
    Supply s = e.day(d);
    for (int f = 0; f < kFronts; ++f) {
        for (int c = 0; c < kShells; ++c) s.front[f].shells[c] = std::max<int64_t>(0, s.front[f].shells[c] - far.front[f].shells[c]);
        for (int k = 0; k < 3; ++k) s.front[f].fuel[k] = std::max<int64_t>(0, s.front[f].fuel[k] - far.front[f].fuel[k]);
    }
    // The men for new divisions come out of those that know their trade, no more than one in twenty of any.
    int64_t named = 0;
    for (auto& g : s.given) for (auto& u : units) if (u.nation == home.nation && u.formation == g.formation && u.men > 0) {
        const int64_t n = std::min<int64_t>(u.men / 10, g.men);
        u.experience = int16_t(u.experience - u.experience * n * 2 / u.men), u.men -= int32_t(n), named += n;
    }
    if (s.cadre > named) {
        int64_t all = 0;
        auto gives = [&](const Unit& u) { return u.nation == home.nation && u.formation >= 0 && u.inField() && u.state == State::Ready && u.experience >= 450 && u.men * 10 > u.start * 7 && !u.afoot; };
        for (auto& u : units) if (gives(u)) all += u.men;
        for (auto& u : units) if (gives(u)) {
            const int64_t n = std::min<int64_t>(u.men / 20, (s.cadre - named) * u.men / all);
            u.experience = int16_t(u.experience - u.experience * n * 2 / u.men), u.men -= int32_t(n);      // the best go: it loses twice their share
        }
    }
    home.metres = s.railMetres;
    auto lately = [](auto& usual, auto today) { usual = std::decay_t<decltype(usual)>(usual + (today - usual) / 8); };
    for (int f = 0; f < kFronts; ++f) {
        auto& u = home.asked.front[f];
        auto& t = d.front[f];
        for (int c = 0; c < kShells; ++c) lately(u.shells[c], t.shells[c]);
        for (int k = 0; k < 3; ++k) lately(u.fuel[k], t.fuel[k]);
        for (int k = 0; k < kKinds; ++k) lately(u.want[k], t.want[k]);
        for (int i = 0; i < kDesigns; ++i) lately(u.lost[i], t.lost[i]);
        lately(u.men, t.men), lately(u.dead, t.dead), lately(u.hurt, t.hurt), lately(u.trains, t.trains);
    }
    for (int f = 0; f < kFronts; ++f) {
        auto& q = home.depot[f];
        for (int c = 0; c < kShells; ++c) q.shells[c] += s.front[f].shells[c];
        q.fuel += s.front[f].fuel[1] + s.front[f].fuel[2], q.avgas += s.front[f].fuel[0], q.men += garrisons ? 0 : s.front[f].men;
        for (size_t i = 0; i < data.designs.size(); ++i) {
            const int k = data.designs[i].kind;
            if (tank(k)) home.tanks += s.front[f].pieces[i];
            else if (gun(k)) home.guns += s.front[f].pieces[i];
            else if (int r = role(k); r >= 0) home.planes[r] += s.front[f].pieces[i];
        }
    }
    std::vector<int32_t> again;
    for (int f : home.waiting) if (!recruit(home, f, e.formations()[size_t(f)].quality)) again.push_back(f);
    for (auto& a : s.ready) if (!recruit(home, a.formation, a.quality)) again.push_back(a.formation);
    home.waiting = std::move(again);

    // Weapons go to those who are short of them and out of the fight. Broken up at home, a division leaves the map.
    for (auto& u : units) if (u.nation == home.nation && !u.gone_()) {
        const bool quiet = (u.inField() || (u.home && u.state == State::Mobilising)) && u.state != State::Away && !(war(u.nation) && hostileNear(u.cell, u.nation) > 0);
        // What becomes of the divisions given up in history is written in the changes: they go on their day, not before.
        const bool leaves = [&] { for (size_t i = 0; i < changes.size(); ++i) if (changes[i].id == u.id && changes[i].what >= Change::Into && changes[i].what != Change::Furlough && (i >= changed.size() || !changed[i])) return true; return false; }();
        if (quiet && !leaves && u.formation >= 0 && e.formations()[size_t(u.formation)].stage == Formation::Gone) {
            say(Event::Done, u.nation, u.cell, 1, u.name + " has been broken up; its men and weapons go to other divisions", true).unit = int(&u - units.data());
            u.men = 0, u.tanks = u.broken = u.guns = 0, u.endCell = u.cell, u.endHour = hour, u.formation = -1;
            put(int(&u - units.data()), -1);
            u.state = State::Disbanded, u.next = u.assault = -1, u.path.clear(), u.train = Rail::None;
            continue;
        }
        const Type& t = types[size_t(u.type)];
        if (!quiet || u.cut || u.home || u.afoot || u.state == State::Mobilising) continue;
        const int wantTanks = t.tanks * u.start / std::max(1, t.men) - u.tanks - u.broken, wantGuns = t.guns * u.start / std::max(1, t.men) - u.guns;
        const int newTanks = int(std::clamp<int64_t>(std::min<int64_t>(wantTanks, home.tanks / 1000), 0, t.tanks / 10 + 1)), newGuns = int(std::clamp<int64_t>(std::min<int64_t>(wantGuns, home.guns / 1000), 0, t.guns / 10 + 1));
        u.tanks = int16_t(u.tanks + newTanks), u.guns = int16_t(u.guns + newGuns);
        home.tanks -= newTanks * 1000, home.guns -= newGuns * 1000;
    }
    for (auto& w : wings) if (w.role != Role::Transport && w.nation == home.nation && w.planes < w.start) {
        int64_t& pool = home.planes[int(w.role)];
        const int n = int(std::min<int64_t>({pool / 1000, w.start - w.planes, w.start / 10 + 1}));
        w.planes = int16_t(w.planes + n), w.ready = int16_t(w.ready + n), pool -= n * 1000;
    }
    home.countedGuns = 0;
    std::fill(std::begin(home.countedPlanes), std::end(home.countedPlanes), 0);
    for (auto& w : wings) if (w.role != Role::Transport && w.nation == home.nation) home.countedPlanes[int(w.role)] += w.planes;
    // The steel conference of the quarter: who comes away with least of what he asked, and what that means.
    if (nation::quarterBegins(e.today())) {
        const nation::Conference c = nation::conference(e, e.policy);
        int64_t asked = 0;
        int worst = -1;
        for (int o = 0; o < nation::kOffices; ++o) {
            asked += c.office[o].asks;
            if (o <= nation::OfRailway && c.office[o].without.rfind("Fewer", 0) == 0 && (worst < 0 || c.office[o].gets * c.office[worst].asks < c.office[worst].gets * c.office[o].asks)) worst = o;
        }
        say(Event::Note, home.nation, -1, 1, "Steel for the coming quarter: " + nation::kilotonnes(asked) + " thousand tonnes a month requested, " + nation::kilotonnes(c.steel) + " available." + (worst < 0 ? "" : std::string(" ") + nation::kOfficeName[worst] + ": " + c.office[worst].without) + " Economy, Allotment has the details", true);
    }
    // The record of a month that is over is on the economy's sheet; the diary says so.
    if (nation::dateOf(e.today()).day == 1) if (const int m = monthOf(e.today()) - 1; !nation::record(data, m).empty()) say(Event::Note, home.nation, -1, 1, [&] { for (auto* f : nation::record(data, m)) if (f->own) return "What " + data.names.land + " did in "; return std::string("What was done in "); }() + month(m) + " behind the fronts: the record is on the page Report of the war economy (E)", true);
    for (auto& u : units) if (u.nation == home.nation) home.countedGuns += u.guns;
}

// A division as the economy has built it. The pattern it was built after is the one that stands in the field.
void Campaign::equip(const Country& home, Unit& u, const Formation& f) const {
    const std::string& name = home.files->data->patterns[size_t(f.pattern)].name;
    if (!name.empty() && types[size_t(u.type)].id != name) for (size_t i = 0; i < types.size(); ++i) if (types[i].nation == u.nation && types[i].id == name) {
        auto& k = home.kinds[i];
        if (std::find(k.begin(), k.end(), f.type) != k.end()) u.type = int16_t(i);
        break;
    }
    const Type& t = types[size_t(u.type)];
    const nation::Pattern& k = home.files->data->patterns[size_t(f.pattern)];
    int64_t tanks = 0, guns = 0, need = 0;
    for (int i = 0; i < kKinds; ++i) tanks += tank(i) ? f.have[i] : 0, guns += gun(i) ? f.have[i] : 0, need += gun(i) ? k.need[i] * 1000 : 0;
    u.start = t.men, u.men = int32_t(int64_t(t.men) * f.men / std::max(1, k.men));
    u.tanks = int16_t(std::min<int64_t>(t.tanks, tanks / 1000)), u.guns = int16_t(t.guns * guns / std::max<int64_t>(1, need)), u.broken = 0;
}

bool Campaign::barracks(int i) const {
    const Unit& u = units[size_t(i)];
    const Country* k = books(u.nation);
    return k && k->economy.peace() && !u.gone_() && u.home && !u.afoot && u.peace > 0 && u.state == State::Mobilising && u.ready >= kNever && u.formation >= 0 && k->economy.formations()[size_t(u.formation)].stage == Formation::Field;
}
bool Campaign::resting(int i) const {
    const Unit& u = units[size_t(i)];
    const Country* k = books(u.nation);
    return k && !u.gone_() && u.state == State::Mobilising && !u.home && u.formation >= 0 && k->economy.formations()[size_t(u.formation)].stage == Formation::Refit;
}
bool Campaign::turning(const Unit& u) const {
    const Country* k = books(u.nation);
    return k && u.formation >= 0 && k->economy.formations()[size_t(u.formation)].stage == Formation::Refit;
}
Reply Campaign::considerRest(int i) const {
    Reply r;
    auto no = [&](Answer a) { r.answer = a; return r; };
    if (i < 0 || size_t(i) >= units.size() || units[size_t(i)].gone_()) return no(Answer::Gone);
    const Unit& u = units[size_t(i)];
    const Country* k = books(u.nation);
    if (!k || u.formation < 0 || (player && !friends(player, u.nation))) return no(Answer::Foreign);
    if (u.state == State::Mobilising || (u.afoot && !war(u.nation))) return no(Answer::Mobilising);         // out in peace with the men of peace it is no more ready than in its barracks
    if (u.state == State::Away || u.assault >= 0) return no(Answer::InBattle);
    if (u.train != Rail::None) return no(Answer::OnTrain);
    if (k->economy.formations()[size_t(u.formation)].stage != Formation::Field) return no(Answer::NotNow);
    if (!u.inField() || u.cut > 0 || hostileNear(u.cell, u.nation)) return no(Answer::TooNear);
    const Ground& g = *ground;
    bool station = false;
    for (int y = -kRear; y <= kRear; ++y) for (int x = -kRear; x <= kRear; ++x) {
        const int qx = g.x(u.cell) + x, qy = g.y(u.cell) + y;
        if (qx < 0 || qy < 0 || qx >= g.w || qy >= g.h) continue;
        const size_t q = size_t(qy * g.w + qx);
        if (g.land[q] && owner[q] && against(u.nation, owner[q]) && !nations[owner[q]].fallen) return no(Answer::TooNear);
        station |= std::max(std::abs(x), std::abs(y)) <= 2 && g.rail[q] && track[q] >= 100 && friends(u.nation, owner[q]);
    }
    if (!station) return no(Answer::NoStation);
    // Three weeks for one that is whole, six for one of which nothing is left: Economy::refit().
    r.march = 24 * (42 - 21 * std::clamp(u.men, 0, u.start) / std::max(1, u.start));
    return r;
}
Reply Campaign::rest(int i) {
    Reply r = considerRest(i);
    if (!r) return r;
    Unit& u = units[size_t(i)];
    const Type& t = types[size_t(u.type)];
    auto part = [](int64_t have, int64_t full) { return full > 0 ? int(std::clamp<int64_t>(have * 1000 / full, 0, 1000)) : 1000; };
    books(u.nation)->economy.refit(u.formation, part(u.men, u.start), part(u.guns, t.guns), part(u.tanks + u.broken, t.tanks));
    u.next = u.assault = -1, u.gone = 0, u.path.clear(), u.nextTarget = -1, u.target = u.cell, u.mission = Mission::Stand;
    u.state = State::Mobilising, u.ready = hour + r.march;
    say(Event::Note, u.nation, u.cell, 0, u.name + " has left the line and is taking in replacements", true).unit = i;
    return r;
}

// A division is formed. It takes the name history gave the next one of its kind; when those run out it is a new one.
bool Campaign::recruit(Country& home, int formation, int quality) {
    const Formation& f = home.economy.formations()[size_t(formation)];
    if (f.stage != Formation::Field) return true;
    auto fits = [&](const Unit& u) { auto& k = home.kinds[size_t(u.type)]; return u.nation == home.nation && std::find(k.begin(), k.end(), f.type) != k.end(); };
    auto report = [&](int i) {
        const Unit& u = units[size_t(i)];
        say(Event::Arrives, home.nation, u.cell, 1, u.name + " is ready for action" + (quality < 800 ? ", but short of weapons or training" : ""), true).unit = i;
    };
    for (auto& u : units) if (u.nation == home.nation && u.formation == formation) {       // rebuilt at home, or a division turned into another kind; every country counts its own from 0
        const Work* his = home.economy.workOf(formation);
        const bool drawn = !home.files->data->patterns[size_t(f.pattern)].title.empty() && types[size_t(u.type)].id != home.files->data->patterns[size_t(f.pattern)].name;
        if ((!fits(u) || drawn) && his && his->kind == Work::Turn && his->what == f.type) {          // he has turned it into another kind himself: the name of the day
            const std::string was = u.name;
            for (size_t i = 0; i < types.size(); ++i) if (types[i].nation == u.nation && types[i].own < 0 && std::find(home.kinds[i].begin(), home.kinds[i].end(), f.type) != home.kinds[i].end()) { u.type = int16_t(i); break; }
            u.name = nation::unitName(*home.files->data, *his);
            say(Event::Done, u.nation, u.cell, 1, was + " is now the " + u.name, true).unit = int(&u - units.data());
        }
        if (!fits(u)) return true;                              // it still bears its old name: the change of name brings the rest
        const int32_t old = u.men, before = u.start;
        equip(home, u, f);
        if (his) u.men = std::min(u.men, u.start), u.guns = int16_t(std::min<int>(u.guns, types[size_t(u.type)].guns));
        // Those who came are fresh from the depots: the more of them, the less it has seen.
        if (u.men > old && old > 0) u.experience = int16_t((int64_t(u.experience) * old + int64_t(std::min<int>(u.experience, kFresh)) * (u.men - old)) / u.men);
        u.cohesion = 1000, u.fatigue = 0, nations[u.nation].start += u.start - before;
        const int i = int(&u - units.data());
        if (his && u.peace > 0 && u.ready >= kNever && !war(u.nation)) {         // he turned it in a crisis that is over: it is one of peace again, and goes home
            u.state = State::Mobilising, u.home = true, u.men = std::min(u.men, u.peace);
            if (u.camp >= 0 && ground->apart(u.cell, u.camp) > 1) live(i, Life::SetsOut);
            return true;
        }
        u.state = State::Ready, u.ready = hour;
        report(i);
        return true;
    }
    int best = -1;
    joined.resize(later.size());
    const nation::Planned* known = f.plan >= 0 ? &home.files->data->plan[size_t(f.plan)] : nullptr;
    const Work* his = home.economy.workOf(formation);           // his own: it takes nobody's place
    for (size_t i = 0; home.raises && !known && !his && i < later.size(); ++i) if (fits(later[i]) && !joined[i] && (best < 0 || later[i].ready < later[size_t(best)].ready)) best = int(i);
    Unit u;
    if (best >= 0) u = later[size_t(best)];
    else {
        for (size_t i = 0; i < types.size() && !fits(u); ++i) if (types[i].own < 0) u.nation = types[i].nation, u.type = int16_t(i);
        if (!fits(u)) return true;                              // flak, corps troops: the map does not show them
        u.id = "raised:" + std::to_string(formation), u.name = home.files->data->types[size_t(f.type)].name + " (new " + std::to_string(f.number) + ")", u.dug = 0;
        for (auto& c : ground->cities) if (c.country == home.nation && (u.cell < 0 || c.capital)) u.cell = c.cell;
        if (his) {
            u.name = nation::unitName(*home.files->data, *his);
            if (his->place >= 0) u.cell = his->place;
        }
        if (known) {                                            // it has a name and a garrison town
            u.id = known->id, u.name = known->name;
            double x, y;
            if (known->lat != 0) if (map::project(known->lon, known->lat, x, y); ground->cellAt(x, y) >= 0) u.cell = ground->cellAt(x, y);
        }
    }
    // Its depot, or the capital when that is lost; with neither it waits.
    u.cell = room(u.cell, u.nation);
    if (u.cell < 0 || !friends(u.nation, owner[size_t(u.cell)])) {
        u.cell = -1;
        for (auto& q : ground->cities) if (q.capital && q.country == u.nation && friends(u.nation, owner[size_t(q.cell)])) u.cell = room(q.cell, u.nation);
    }
    if (u.cell < 0 || !friends(u.nation, owner[size_t(u.cell)])) return false;
    equip(home, u, f);
    const int weeks = std::max(1, home.files->data->types[size_t(f.type)].weeks);
    u.formation = int16_t(formation);
    u.experience = int16_t(u.experience * std::clamp(400 + 600 * f.trained / (weeks * 7), 400, 1000) / 1000);
    u.target = u.cell, u.ready = hour, u.state = State::Ready;
    nations[u.nation].start += u.start;
    // The brigades it is made of are no more: the cavalry of 1936 becomes the light divisions.
    if (known) for (auto& id : known->made) for (size_t i = 0; i < units.size(); ++i) if (Unit& o = units[i]; o.id == id && !o.gone_() && o.nation == u.nation && o.formation < 0) {
        say(Event::Done, o.nation, o.cell, 1, "The " + u.name + " has been formed from the " + o.name, true).unit = int(i);
        nations[o.nation].start -= o.start, o.men = 0, o.tanks = o.broken = o.guns = 0, o.endCell = o.cell, o.endHour = hour;
        put(int(i), -1);
        o.state = State::Disbanded, o.next = o.assault = -1, o.path.clear(), o.train = Rail::None;
    }
    if (best >= 0) joined[size_t(best)] = 1;
    if (home.economy.peace()) u.wave = 0, u.camp = u.cell, u.peace = u.men, u.state = State::Mobilising, u.ready = kNever, u.home = true;       // in peace: into its garrison
    else if (known && home.files->data->types[size_t(f.type)].wave) u.state = State::Mobilising, u.ready = hour + 24 * known->called;          // its men are on their way to it
    enlist(std::move(u));
    if (waits && units.back().state == State::Ready) newly(units.back());
    report(int(units.size()) - 1);
    return true;
}

// ---- His programmes ------------------------------------------------------------------------------------------
std::string Campaign::townAt(int cell) const { for (auto& c : ground->cities) if (c.cell == cell) return english(c.name); return ""; }
std::vector<int> Campaign::depots(uint8_t nation) const {
    std::vector<const City*> all;
    std::vector<int32_t> taken;                                 // land of others: nobody there is asked to serve in a new division of ours
    if (const Country* k = books(nation)) for (size_t r = 0; r < k->regions.size(); ++r) if (!k->files->data->regions[r].taken.empty()) taken.insert(taken.end(), k->regions[r].begin(), k->regions[r].end());
    auto foreign = [&](int cell) { return std::any_of(taken.begin(), taken.end(), [&](int t) { return std::abs(ground->x(t) - ground->x(cell)) <= 8 && std::abs(ground->y(t) - ground->y(cell)) <= 8; }); };
    int capital = -1;
    for (auto& c : ground->cities) if (c.country == nation && c.capital) capital = c.cell;
    auto far = [&](int cell) { return capital >= 0 && std::hypot(ground->mapX(cell) - ground->mapX(capital), ground->mapY(cell) - ground->mapY(capital)) > 900e3; };          // the mother country, not Algeria
    for (auto& c : ground->cities) if (c.country == nation && !c.capital && c.people >= 60 && !foreign(c.cell) && !far(c.cell) && friends(nation, owner[size_t(c.cell)]) && !hostileNear(c.cell, nation)) all.push_back(&c);
    std::stable_sort(all.begin(), all.end(), [](auto* a, auto* b) { return a->people > b->people; });
    if (all.size() > 24) all.resize(24);
    std::vector<int> out, used;
    if (const Country* k = books(nation)) for (auto& w : k->economy.works()) if (w.kind == nation::Work::Raise) used.push_back(w.place);
    for (auto* c : all) if (std::find(used.begin(), used.end(), c->cell) == used.end()) out.push_back(c->cell);
    for (auto* c : all) if (std::find(used.begin(), used.end(), c->cell) != used.end()) out.push_back(c->cell);
    return out;
}
int Campaign::number(uint8_t nation, const nation::Work& of) const {
    const Country* k = books(nation);
    if (!k) return 0;
    const std::string noun = nation::noun(*k->files->data, of);
    std::vector<int> used;
    auto look = [&](const std::string& name, uint8_t of) { if (of == nation && name.find(noun) != std::string::npos) if (const int n = std::atoi(name.c_str())) used.push_back(n); };
    for (auto& u : units) look(u.name, u.nation);
    for (auto& u : later) look(u.name, u.nation);
    for (auto& p : k->files->data->plan) look(p.name, nation);      // those the plan of the peace years has yet to raise
    for (auto& w : k->economy.works()) if (w.kind <= nation::Work::Turn && nation::noun(*k->files->data, w) == noun) used.push_back(w.number);
    int n = 1;
    while (std::find(used.begin(), used.end(), n) != used.end()) ++n;
    return n;
}
std::vector<nation::Work> Campaign::turnable(uint8_t nation, int design) const {
    std::vector<nation::Work> out;
    const Country* k = books(nation);
    if (!k) return out;
    const auto& e = k->economy;
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == nation && !u.gone_() && u.formation >= 0 && (barracks(int(i)) || considerRest(int(i)))) {
        bool own = false;                                       // what the calendar has in mind for it comes on its day
        for (size_t c = 0; c < changes.size() && !own; ++c) own = changes[c].id == u.id && (c >= changed.size() || !changed[c]);
        if (own) continue;
        if (design >= 0) {
            const Design& q = designs[size_t(design)];
            const int is = e.formations()[size_t(u.formation)].type;
            const auto may = nation::turnsInto(*k->files->data, is, e.today());
            bool like = is == q.what || std::find(may.begin(), may.end(), int(q.what)) != may.end();
            for (size_t t = 0; t < types.size() && !like; ++t) like = types[t].id == q.base && types[t].nation == nation && std::find(k->kinds[t].begin(), k->kinds[t].end(), is) != k->kinds[t].end();
            if (!like || types[size_t(u.type)].own == design) continue;
            nation::Work w;
            w.kind = nation::Work::Turn, w.what = q.what, w.amount = 1 + patternOf(design), w.formation = u.formation, w.place = u.cell, w.number = std::atoi(u.name.c_str());
            // It keeps its number, if none of the new kind has it.
            const std::string noun = nation::noun(*k->files->data, w);
            for (auto& o : units) if (o.nation == nation && w.number && o.name.find(noun) != std::string::npos && std::atoi(o.name.c_str()) == w.number) w.number = 0;
            for (auto& o : e.works()) if (o.kind <= nation::Work::Turn && nation::noun(*k->files->data, o) == noun && o.number == w.number) w.number = 0;
            out.push_back(w);
            continue;
        }
        for (int t : nation::turnsInto(*k->files->data, e.formations()[size_t(u.formation)].type, e.today())) {
            nation::Work w;
            w.kind = nation::Work::Turn, w.what = t, w.formation = u.formation, w.place = u.cell;
            out.push_back(w);
        }
    }
    return out;
}
int Campaign::build(uint8_t nation, nation::Work w) {
    Country* k = books(nation);
    if (!k || (w.kind != nation::Work::Pieces && w.kind != nation::Work::Store && k->economy.running() >= nation::kPlaces)) return -1;
    if (w.kind <= nation::Work::Turn && w.number <= 0) w.number = number(nation, w);
    if (w.kind == nation::Work::Raise && w.place < 0) if (const auto d = depots(nation); !d.empty()) w.place = d[0];
    if (w.kind == nation::Work::Turn) {
        int unit = -1;
        for (size_t i = 0; i < units.size(); ++i) if (units[i].nation == nation && !units[i].gone_() && units[i].formation == w.formation) unit = int(i);
        if (unit < 0) return -1;
        if (barracks(unit)) k->economy.recast(w.formation);         // it stays where it is, and learns there
        else if (!rest(unit)) return -1;
    }
    return k->economy.start(w);
}

// What the economy does when a division ends by its own side's order. Its men and weapons go back to the depots, unless it
// lives on in one the economy has turned it into: the light divisions of 1939. Those stay light until that has been ordered.
bool Campaign::ends(Unit& u, const Change& c) {
    Country& home = *books(u.nation);
    if (u.formation >= 0) {
        const Formation& f = home.economy.formations()[size_t(u.formation)];
        const int next = home.files->data->types[size_t(f.type)].becomes;
        for (size_t i = 0; i < later.size(); ++i) if (c.what == Change::Into && std::find(c.into.begin(), c.into.end(), later[i].id) != c.into.end() && raised(later[i])) {
            auto& k = home.kinds[size_t(later[i].type)];
            if (std::find(k.begin(), k.end(), int16_t(next)) != k.end()) return false;
            if (joined.size() > i && joined[i]) continue;
            auto& old = home.kinds[size_t(u.type)];
            if (std::find(k.begin(), k.end(), f.type) == k.end() || std::find(old.begin(), old.end(), f.type) != old.end()) continue;
            heirs_.push_back({int(i), u.formation}), u.formation = -1;
            break;
        }
        if (u.formation >= 0) home.economy.disband(u.formation), u.formation = -1;
    }
    home.countedGuns -= u.guns;
    return true;
}
void Campaign::inherit() {
    for (auto [i, formation] : heirs_) {
        const Formation& f = home.economy.formations()[size_t(formation)];
        Unit u = later[size_t(i)];
        const int cell = room(u.cell, u.nation);
        if (cell < 0) { home.waiting.push_back(formation); continue; }
        u.formation = int16_t(formation), u.cell = u.target = cell;
        equip(home, u, f);
        u.state = f.stage == Formation::Field ? State::Ready : State::Mobilising, u.ready = f.stage == Formation::Field ? hour : hour + 24 * 365;
        joined[size_t(i)] = 1, nations[u.nation].start += u.start, home.countedGuns += u.guns;
        const std::string news = u.name + " has been formed from a light division";
        enlist(std::move(u));
        say(Event::Done, home.nation, cell, 1, news, true).unit = int(units.size()) - 1;
    }
    heirs_.clear();
}
}  // namespace campaign
