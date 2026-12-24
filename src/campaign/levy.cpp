// What both halves of a country at war with itself raise, and what others bring them: docs/civil-war.md. Neither has books of its own (a country that has them keeps them: src/nation); what it has lies in
// its chest. Men come out of the people on the land it holds, the same small share of them every month; guns out of its works and from others; the columns of the first days grow into divisions.
#include "campaign.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
constexpr int kMonth = 30;
constexpr size_t kMost = 72;                                    // formations of a side: about as many divisions as each had at the end in Spain (data/oob/spain_armies.tsv: 57 and 70)
constexpr int kRipens = 5;                                      // columns of a side that become divisions in a week, at most. Ours
constexpr int kFlown = 10;                                      // men that a transport aircraft fit to fly brings over in a day, on the average of weeks: twenty Ju 52 took 13,500 men with their guns over the strait in ten weeks
constexpr int kSafe = 120;                                      // thousandths of ships or men that a staff will lose on a crossing; its own country waits on the other side. Ours
constexpr int kNearby = 10;                                     // squares, 80 km: two days for a column on lorries
constexpr int kLoose = 105;                                     // days until its columns are armies under one command: the Republic's decree is of October 1936, Franco's of the same weeks
constexpr int kWeeks = 6;                                       // so long an offensive lasts: from Jarama to Catalonia it was three weeks to four months. Ours
constexpr int kShells = 1500;                                   // guns of a side for each army more that can attack in the same weeks: until the spring of 1938 it was one great attack at a time on either side. Ours
constexpr int kAgain = 30;                                      // days until a town that has lost its militia finds men for another. Ours
constexpr int kCarts = 40;                                      // kilometres of road from the railway to where a division can have its base
constexpr int kStranded = 60;                                   // days after the split before anybody can have lost that way: his troops may still be on their way over
constexpr int kStays = 60;                                      // days after the war before the first go home: Spain began in the summer of 1939
constexpr int kPeace = 100;                                     // of ten thousand people, soldiers in peace: Spain went from about a million men to 250,000 by the beginning of 1940
constexpr int kLeaves = 24;                                     // one formation in so many goes in a week, at least two. Ours: Spain needed half a year
constexpr int kRaises = 60;                                     // hours a new column drills before anybody sends it anywhere. Ours
std::string th(int n) { const int t = n % 100, o = n % 10; return std::to_string(n) + (t >= 11 && t <= 13 ? "th" : o == 1 ? "st" : o == 2 ? "nd" : o == 3 ? "rd" : "th"); }
int part(int32_t& rest, int64_t thousandths) { const int64_t v = rest + thousandths; rest = int32_t(v % 1000); return int(v / 1000); }
}  // namespace

// Once a day. The end is looked for at every hour that somebody may have fallen in.
void Campaign::rifts() {
    if (schisms && hour % 24 == 6 && cabinets) for (auto& r : *schisms) if (std::none_of(splits.begin(), splits.end(), [&](auto& s) { return s.id == r.id; })) {
        const int row = cabinets.data->row(r.act);
        if (riseOn >= 0 && hour / 24 >= riseOn && row >= 0 && (riseId.empty() ? &r == schisms->data() : r.id == riseId)) cabinets.states.befall(row);
        // Before it comes its government hears of it: reports without a proof, each once and each on a day of its own.
        if (row >= 0 && cabinets.states.doneOn(row) < 0) for (size_t k = 0; k < r.signs.size(); ++k) if (hour / 24 >= r.signs[k].from && hour / 24 < r.signs[k].from + 60 && unit(int(k), 284) < 0.2f) {
            uint8_t n = 0;
            for (int i = 1; i < kFar; ++i) if (nations[size_t(i)].name == r.country) n = uint8_t(i);
            if (!n || std::any_of(events.begin(), events.end(), [&](auto& e) { return e.nation == n && e.text == r.signs[k].text; })) continue;
            say(Event::Secret, n, -1, 2, r.signs[k].text, true);
            break;
        }
        if (row < 0 || cabinets.states.doneOn(row) < start / 24) continue;           // it has not come, or lies behind us
        uint8_t n = 0;
        for (int i = 1; i < kFar; ++i) if (nations[size_t(i)].name == r.country) n = uint8_t(i);
        std::string why;
        if (riseOn < 0 && r.chance < 100 && unit(int(&r - schisms->data()), 285) * 100 >= float(r.chance)) continue;        // in this one everybody obeys whoever gives the orders
        if (n && split(n, &r, r.text, &why) < 0 && cabinets.states.doneOn(row) == hour / 24) say(Event::Note, n, -1, 1, nations[n].name + " stays one country in this war: " + why);
    }
    for (size_t k = 0; k < splits.size(); ++k) if (splits[k].runs() && hour % 6 == 0) {
        const bool a = nations[splits[k].half[0]].fallen, b = nations[splits[k].half[1]].fallen;
        if (a || b) unite(k, a);
    }
    if (hour % 24 == 5) levies();
    if (hour % 24 == 5) for (const Split& s : splits) if (!s.runs()) goesHome(s); else stranded(s);
    if (!lifts.empty() && hour % 24 == 9) flights_();
}

void Campaign::levies() {
    for (size_t k = 0; k < splits.size(); ++k) if (Split& s = splits[k]; s.runs() && hour / 24 > s.since) {
        const Schism* row = rowOf(s);
        helped(s);
        for (int side : {0, 1}) {
            const uint8_t n = s.half[side];
            if (books(n)) continue;                             // its economy does it
            Split::Chest& q = s.chest[side];
            q.men += part(q.men_, peopleOf(n) * (row ? row->levy : 3) / kMonth);
            q.guns += part(q.guns_, int64_t(row ? row->arms[side] : 5) * 1000 / kMonth);
            if (row && (hour / 24 - s.since) % 7 == 3 + side) ripen(s, side), raiseNew(s, side), feeds(s, side), turns(s, side);
            crossings(s, side);
        }
        // What lies in the depots goes to those who lack it, the emptiest first.
        for (int side : {0, 1}) if (!books(s.half[side])) {
            Split::Chest& q = s.chest[side];
            std::vector<std::pair<int, int>> lack;
            for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == s.half[side] && !u.gone_() && u.inField()) if (const int g = types[size_t(u.type)].guns; g > u.guns && u.cut < 24) lack.push_back({u.guns * 100 / g, int(i)});
            std::sort(lack.begin(), lack.end());
            for (auto& [full, i] : lack) { if (q.guns < 4) break; const int give = std::min<int>({4, q.guns, types[size_t(units[size_t(i)].type)].guns - units[size_t(i)].guns}); units[size_t(i)].guns = int16_t(units[size_t(i)].guns + give), q.guns -= give; }
        }
    }
}

// The same for whoever governs it, in words: what lies there, what comes in a month and what it is for.
std::vector<std::string> Campaign::inStore(uint8_t n) const {
    std::vector<std::string> l;
    const Split* s = splitOf(n);
    if (!s || books(n)) return l;
    const Schism* row = rowOf(*s);
    const int side = s->side(n), days = hour / 24 - s->since;
    const Split::Chest& q = s->chest[side];
    auto many = [](int64_t v, int64_t step) { std::string t = std::to_string(v / step * step); for (int i = int(t.size()) - 3; i > 0; i -= 3) t.insert(size_t(i), ","); return t; };
    l.push_back((q.men >= 100 ? many(q.men, 100) + " men wait for a unit" : std::string("Nobody waits for a unit")) + (q.guns > 0 ? ", " + many(q.guns, 1) + (q.guns == 1 ? " gun" : " guns") + " for a crew." : ", and there are no guns left."));
    const int guns = row ? row->arms[side] : 5;
    l.push_back("About " + many(peopleOf(n) * (row ? row->levy : 3) / 1000, 100) + " men join up in a month. " + (guns ? "Our works make " + std::to_string(guns) + (guns == 1 ? " gun" : " guns") + " in that time." : "We make no guns ourselves."));
    const Schism::Kind* what = nullptr;
    if (row) for (auto& k : row->kinds) if (k.side == side && k.from >= 0 && days >= k.from && (!what || k.from > what->from)) what = &k;
    if (what) l.push_back("What we raise now has " + many(what->design.men, 100) + " men and " + std::to_string(what->design.guns) + " guns.");
    if (row && cabinets) {
        std::string from;
        for (auto& x : row->stream) if (x.side == side && x.guns + x.aircraft > 0) {
            const int r = cabinets.data->row(x.act), d = r < 0 ? -1 : cabinets.states.doneOn(r), today = hour / 24, no = x.unless.empty() ? -1 : cabinets.data->row(x.unless);
            if (d < s->since || today < d + x.after || today >= d + x.after + x.months * kMonth || (no >= 0 && cabinets.states.doneOn(no) >= s->since)) continue;
            from += (from.empty() ? "" : "; ") + (x.guns ? std::to_string(x.guns) + " guns" : std::string()) + (x.guns && x.aircraft ? " and " : "") + (x.aircraft ? std::to_string(x.aircraft) + " aircraft" : std::string()) + " a month from " + x.giver + (x.gold ? ", for " + std::to_string(x.gold) + " tonnes of gold" : std::string());
        }
        if (!from.empty()) l.push_back("From abroad: " + from + ".");
    }
    l.push_back(q.gold > 0 ? "The bank holds " + many(q.gold, 1) + " tonnes of gold." : "We have no gold: what comes from abroad comes on credit.");
    return l;
}

// The columns of the first weeks all go for themselves. Once there are armies there are shells for one of them at a time, or for two where many guns come in: the others hold until it has had its weeks.
void Campaign::turns(const Split& s, int side) {
    const uint8_t n = s.half[side];
    const int days = hour / 24 - s.since;
    if (days < kLoose || (n == player && waits)) return;
    if (const int week = (days - kLoose) / 7; week % kWeeks && days - kLoose >= 7) return;
    int guns = 0;
    for (auto& u : units) if (u.nation == n && !u.gone_()) guns += u.guns;
    std::vector<std::pair<float, int>> all;
    for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.nation == n && q.level == 2 && q.cell >= 0 && !q.held && !q.runs) {
        float own = 0;
        for (int i : under_[h]) own += power(units[size_t(i)], true);
        const float there = expected(n, q.cell, 14);
        if (own > 0 && there > 0) all.push_back({-own / there, int(h)});
    }
    std::sort(all.begin(), all.end());
    for (size_t k = 0; k < all.size(); ++k) {
        Hq& q = hqs[size_t(all[k].second)];
        const Stance to = int(k) < 1 + guns / kShells ? Stance::Attack : Stance::Hold;
        if (q.stance != to) q.stance = to, q.legs.clear(), q.leg = 0, q.plan = to == Stance::Hold ? Hq::Line : Hq::None, q.objective = -1, q.options.clear(), q.until = hour;
    }
}

// A column lives on the town behind it, and goes so far from that and no further: leash(). As it gets on, once a week, another one takes that over: the nearest that its side holds.
void Campaign::feeds(const Split& s, int side) {
    const Schism* row = rowOf(s);
    const uint8_t n = s.half[side];
    for (Unit& u : units) if (u.nation == n && !u.gone_() && u.inField() && u.cut == 0 && leash(u)) {
        if (types[size_t(u.type)].men >= Schism::kDivision) { if (haul[size_t(u.cell)] >= 0 && haul[size_t(u.cell)] <= kCarts) u.camp = u.cell; continue; }
        double near = u.camp >= 0 && owner[size_t(u.camp)] == n ? ground->metres(u.cell, u.camp) - 1 : 1e18;
        const bool rides = types[size_t(u.type)].speed >= Schism::kLorries;         // the others live among people of their own: a town that was theirs from the first day
        for (auto& t : row->towns) if (owner[size_t(t.cell)] == n && (rides || law[size_t(t.cell)] == n) && ground->byLand(t.cell, u.cell)) if (const double m = ground->metres(u.cell, t.cell); m < near) near = m, u.camp = t.cell;
    }
}

// Where nobody but its own people can hold a town they do: police, unions, parties, whoever has a rifle, when the enemy is a day or two away.
void Campaign::militias() {
    for (Split& s : splits) if (s.runs()) for (int side : {0, 1}) {
        const uint8_t n = s.half[side];
        const Schism* row = rowOf(s);
        const int share = (row ? row->militia : 10) + s.chest[side].militia, type = formOf(s, side, "garrison");
        if (type < 0 || share <= 0) continue;
        for (auto& c : ground->cities) if (c.people >= 40 && !c.suburb && owner[size_t(c.cell)] == n && s.side(country(c)) >= 0) {
            bool near = false;
            for (auto& f : seen_[n]) near |= ground->apart(f.first, c.cell) <= kNearby;
            if (!near) continue;
            // In a town that it has taken half as many as in one of its own: those who waited for it, and police.
            const bool taken = country(c) != n;
            const std::string id = (taken ? "watch:" : "militia:") + c.name;
            // One at a time, and once it has been beaten not before another month is over.
            if (std::any_of(units.begin(), units.end(), [&](const Unit& u) { return u.id == id && (!u.gone_() || hour < u.endHour + kAgain * 24); })) continue;
            Split::Chest& q = s.chest[side];
            Unit u;
            u.id = id, u.name = (taken ? "Guard of " : "Militia of ") + english(c.name), u.type = int16_t(type), u.nation = n, u.cell = u.target = u.camp = c.cell, u.mission = Mission::Hold;
            u.men = std::max(500, c.people * share / (taken ? 2 : 1)), u.start = u.men, u.guns = int16_t(std::min(q.guns, 4)), u.experience = 200, u.dug = 400, u.cohesion = 850, u.ready = hour, u.detached = hour + 3650 * 24;
            double far = 1e18;
            for (size_t h = 0; h < hqs.size(); ++h) if (hqs[h].nation == n && hqs[h].level == 2 && hqs[h].cell >= 0) if (const double m = ground->metres(hqs[h].cell, c.cell) + (ground->byLand(hqs[h].cell, c.cell) ? 0 : 1e6); m < far) far = m, u.hq = int16_t(h);
            q.guns -= u.guns, nations[n].start += u.men;
            enlist(std::move(u));
            say(Event::Garrison, n, c.cell, 1, english(c.name) + (taken ? " gets a guard of its new masters" : " takes up arms"));
        }
    }
}

// A large town of its own that is not the front, another one each time.
int Campaign::placeFor(const Split& s, int side) const {
    const uint8_t n = s.half[side];
    std::vector<const City*> all;
    for (auto& t : ground->cities) if (owner[size_t(t.cell)] == n && !t.suburb && t.people >= 40 && hostileNear(t.cell, n) == 0) all.push_back(&t);
    // Not across the sea from where it is fought.
    if (!ground->mass.empty()) { const int m = theatreMass(s); if (std::any_of(all.begin(), all.end(), [&](auto* t) { return ground->piece(t->cell) == m; })) std::erase_if(all, [&](auto* t) { return ground->piece(t->cell) != m; }); }
    if (all.empty()) return -1;
    std::stable_sort(all.begin(), all.end(), [](auto* x, auto* y) { return x->people > y->people; });
    return room(all[size_t(s.chest[side].raised) % std::min<size_t>(all.size(), 8)]->cell, n);
}

// Whoever is new belongs to the high command, which sends him to the army that needs him most, by rail: reserves(), command.cpp. Across the sea from it the nearest staff there has him.
int Campaign::highest(uint8_t n, int cell) const {
    int top = -1, near = -1;
    double far = 1e18;
    for (size_t h = 0; h < hqs.size(); ++h) if (const Hq& q = hqs[h]; q.nation == n && q.cell >= 0) {
        if (q.level >= 3 && q.parent < 0 && top < 0 && ground->byLand(q.cell, cell)) top = int(h);
        if (q.level == 2) if (const double m = ground->metres(q.cell, cell) + (ground->byLand(q.cell, cell) ? 0 : 1e6); m < far) far = m, near = int(h);
    }
    return top >= 0 ? top : near;
}

// A new column out of the depots.
void Campaign::raiseNew(Split& s, int side) {
    const Schism* row = rowOf(s);
    const uint8_t n = s.half[side];
    Split::Chest& q = s.chest[side];
    size_t many = 0;
    for (auto& u : units) many += u.nation == n && !u.gone_() && types[size_t(u.type)].kind != Type::Fortress;
    const int days = hour / 24 - s.since;
    const Schism::Kind* what = nullptr;
    for (auto& k : row->kinds) if (k.side == side && k.from >= 0 && days >= k.from && (!what || k.from > what->from)) what = &k;
    for (int tries = 0; what && many < kMost && q.men >= what->design.men * 3 / 2 && tries < 4; ++tries, ++many) {
        const int type = formOf(s, side, what->id), cell = placeFor(s, side);
        if (type < 0 || cell < 0) return;
        const Type& t = types[size_t(type)];
        Unit u;
        std::string name;
        int seen = 0;
        for (auto& [kind, one] : row->names[side]) if (kind == what->id && seen++ == q.named) { name = one, ++q.named; break; }
        if (name.empty()) name = th(++q.numbers) + " " + (t.name == "Column" ? "Volunteer Column" : t.name == "Mixed brigade" ? "Mixed Brigade" : t.name);
        u.id = "split:" + s.id + ":new" + std::to_string(side) + "." + std::to_string(++q.raised), u.name = name, u.nation = n, u.type = int16_t(type), u.start = t.men, u.men = std::min(t.men, q.men);
        u.guns = int16_t(std::min<int>(t.guns, q.guns)), u.experience = int16_t(what->skill), u.cell = u.target = u.camp = cell, u.state = State::Mobilising, u.ready = hour + kRaises, u.mission = Mission::Hold, u.cohesion = 850;
        u.hq = int16_t(highest(n, cell));
        q.men -= u.men, q.guns -= u.guns, nations[n].start += u.start;
        const int at_ = u.cell;
        units.push_back(std::move(u));
        for (auto& k : known) if (!k.empty()) k.resize(units.size());
        put(int(units.size()) - 1, at_);
        say(Event::Arrives, n, at_, 0, name + " is raised " + beside(at_), true).unit = int(units.size()) - 1;
        rebuild();
    }
}

// Whoever has nothing left on the land where the capital lies has lost, whatever he still has over the sea: nobody can come from there, and nobody else will take his part.
void Campaign::stranded(const Split& s) {
    int home_ = -1;
    for (auto& q : ground->cities) if (q.capital && s.side(country(q)) >= 0) home_ = ground->piece(q.cell);
    if (home_ < 0 || hour / 24 - s.since < kStranded) return;
    int64_t men[2] = {};
    bool towns[2] = {};
    for (auto& u : units) if (const int k = s.side(u.nation); k >= 0 && !u.gone_() && u.cell >= 0 && types[size_t(u.type)].kind != Type::Fortress && ground->piece(u.cell) == home_) men[k] += u.men;
    for (auto& q : ground->cities) if (const int k = s.side(owner[size_t(q.cell)]); k >= 0 && q.people >= 40 && ground->piece(q.cell) == home_) towns[k] = true;
    for (int k : {0, 1}) if (const uint8_t n = s.half[k]; !towns[k] && men[k] * 50 < men[1 - k] && !nations[n].fallen) { stops(n, false, false, nations[n].name + " has no town and no army left on the mainland. What is over the sea gives up."); return; }
}
void Campaign::goesHome(const Split& s) {
    const uint8_t n = s.half[0];
    const int today = hour / 24;
    if (nations[n].foes || nations[n].fallen || books(n)) return;
    int from = s.over + kStays;
    if (n == player && !waits) {
        const Schism* row = rowOf(s);
        const int act = row && !row->home.empty() && cabinets ? cabinets.data->row(row->home) : -1;
        if (act >= 0 && (from = cabinets.states.doneOn(act)) < s.over) return;
    }
    if (today < from || (today - from) % 7) return;
    int64_t men = 0;
    std::vector<int> all;
    for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == n && !u.gone_() && u.state != State::Away) men += u.men, types[size_t(u.type)].kind != Type::Fortress ? all.push_back(int(i)) : void();
    const int64_t most = std::max<int64_t>(20000, peopleOf(n) * kPeace / 10000);
    if (men <= most) return;
    std::stable_sort(all.begin(), all.end(), [&](int x, int y) { return units[size_t(x)].experience < units[size_t(y)].experience; });
    int left = std::max(2, int(all.size()) / kLeaves);
    for (int i : all) {
        Unit& u = units[size_t(i)];
        if (!left-- || men - u.men < most * 9 / 10) break;
        men -= u.men, nations[n].start -= u.start, disband(u);
    }
    if (today == from) say(Event::Note, n, seat(n), 1, nations[n].name + " sends its war army home, a few divisions a week");
}

// The columns that have been there longest get a staff, more battalions and guns, and a number.
void Campaign::ripen(Split& s, int side) {
    const Schism* row = rowOf(s);
    const uint8_t n = s.half[side];
    Split::Chest& q = s.chest[side];
    const int days = hour / 24 - s.since;
    int done = 0;
    for (size_t i = 0; i < units.size() && done < kRipens; ++i) {
        Unit& u = units[i];
        if (u.nation != n || u.gone_() || !u.inField() || u.state == State::Away || u.state == State::Mobilising || u.assault >= 0 || u.cut > 0 || u.train != Rail::None) continue;
        const int own = types[size_t(u.type)].own - s.kinds;
        if (s.kinds < 0 || own < 0 || size_t(own) >= row->kinds.size()) continue;
        const Schism::Kind& k = row->kinds[size_t(own)];
        if (k.becomes.empty() || days < k.after) continue;
        const int type = formOf(s, side, k.becomes);
        if (type < 0) continue;
        const Type& t = types[size_t(type)];
        const int wants = std::max(0, t.men * 8 / 10 - u.men);
        if (q.men < wants) return;                              // they come next week, or the week after
        const int men = std::min(q.men, t.men - u.men), guns = std::min<int>(q.guns, std::max(0, t.guns - u.guns));
        int skill = 300;
        for (auto& o : row->kinds) if (o.side == side && o.id == k.becomes) skill = o.skill;
        u.experience = int16_t((int64_t(u.experience) * u.men + int64_t(std::min<int>(skill, u.experience)) * men) / std::max(1, u.men + men));
        nations[n].start += t.men - u.start, q.men -= men, q.guns -= guns;
        u.type = int16_t(type), u.men += men, u.start = t.men, u.guns = int16_t(u.guns + guns);
        const std::string was = u.name, now = th(++q.divisions) + " " + t.name;
        u.name = now, ++done;
        say(Event::Note, n, u.cell, 0, "The " + was + " is now the " + now, true).unit = int(i);
    }
}

// ---- Over the sea ---------------------------------------------------------------------------------------------------------
int64_t Campaign::aloft(uint8_t n) const {
    int64_t men = 0;
    for (auto& w : wings) if (w.nation == n && w.role == Role::Transport) men += w.ready * kFlown;
    return men;
}
// The piece of land that hangs together on which most of this war is: where both have squares, and the weaker of the two the most.
int Campaign::theatreMass(const Split& s) const {
    std::vector<std::pair<int, int>> count(3 * 65536);
    for (int c : ground->landCells) if (const uint8_t o = owner[size_t(c)]; o == s.half[0]) ++count[size_t(ground->piece(c))].first; else if (o == s.half[1]) ++count[size_t(ground->piece(c))].second;
    auto both = [&](size_t m) { return std::min(count[m].first, count[m].second); };         // a corner of a desert that somebody forgot does not make it a front
    int best = -1;
    for (size_t m = 0; m < count.size(); ++m) if (both(m) && (best < 0 || both(m) > both(size_t(best)))) best = int(m);
    return best;
}
// Whoever stands on a piece of land where no enemy is, while the war is on another one, goes there: by ship if the way is safe, else by air, one after another.
void Campaign::crossings(Split& s, int side) {
    const uint8_t n = s.half[side], foe = s.half[1 - side];
    if (n == player && waits) return;                           // his to order: Move, over the sea. By air: flyOver()
    if (ground->mass.empty() || hour / 24 % 2) return;
    std::vector<uint8_t> fought(3 * 65536);
    for (const Unit& u : units) if (u.nation == foe && !u.gone_() && u.cell >= 0) fought[size_t(ground->piece(u.cell))] = 1;
    const int main_ = theatreMass(s);
    if (main_ < 0) return;
    std::vector<int> order;                                     // the best first
    for (size_t i = 0; i < units.size(); ++i) if (units[i].nation == n && !units[i].gone_()) order.push_back(int(i));
    std::stable_sort(order.begin(), order.end(), [&](int x, int y) { return units[size_t(x)].experience > units[size_t(y)].experience; });
    int asked = 0;
    for (int i : order) {
        if (asked >= 3) break;
        const Unit& u = units[size_t(i)];
        if (u.state != State::Ready || !u.inField() || u.held || u.train != Rail::None || types[size_t(u.type)].kind == Type::Fortress || fought[size_t(ground->piece(u.cell))] || (sea && sea.voyage(i)) || waitsFor(i) >= 0) continue;
        if (std::any_of(lifts.begin(), lifts.end(), [&](auto& l) { return l.unit == i; })) continue;
        ++asked;
        // The nearest harbour of ours over there.
        int quay = -1;
        double far = 1e18;
        if (sea) for (auto& p : sea.book->ports) if (!p.station) if (const int c = ground->cellAt(p.at.x, p.at.y); c >= 0) for (int d = -1; d < 8; ++d) if (const int o = d < 0 ? c : ground->step(c, d); o >= 0 && ground->land[size_t(o)] && owner[size_t(o)] == n && ground->piece(o) == main_ && !hostileNear(o, n)) if (const double m = ground->metres(u.cell, o); m < far) far = m, quay = o;
        if (quay >= 0) if (const auto r = considerVoyage(i, quay, true); r.ok && r.risk <= kSafe && r.men <= kSafe) { if (orderVoyage(i, quay, true).ok) { say(Event::Sea, n, u.cell, 1, u.name + " goes on board for " + place(quay), true).unit = i; continue; } }
        if (aloft(n) <= 0) continue;
        int field = -1;
        far = 1e18;
        for (auto& f : ground->fields) if (f.cell >= 0 && owner[size_t(f.cell)] == n && ground->piece(f.cell) == main_ && !hostileNear(f.cell, n)) if (const double m = ground->metres(u.cell, f.cell); m < far) far = m, field = f.cell;
        if (field < 0 || far > 500e3) continue;
        if (std::none_of(events.begin(), events.end(), [&](auto& e) { return e.nation == n && e.text.starts_with("Transport aircraft begin"); })) say(Event::Note, n, u.cell, 2, "Transport aircraft begin to carry " + u.name + " over the sea to " + place(field)).unit = i;
        lifts.push_back({i, field, 0, hour / 24});
    }
}
// Day by day, the first in the row until all of it is over. A third of it takes the field over there, and the rest follows: then Lift::men counts, below 0, who is still to come.
void Campaign::flights_() {
    for (int m = 1; m < kFar; ++m) {
        const auto n = uint8_t(m);
        int64_t men = 0;
        for (auto& l : lifts) if (units[size_t(l.unit)].nation == n) { men = aloft(n); break; }
        for (auto& l : lifts) if (Unit& u = units[size_t(l.unit)]; u.nation == n && men > 0) {
            if (u.gone_() || (l.men >= 0 && owner[size_t(l.to)] != n)) { l.unit = -1; continue; }
            if (l.men < 0) {
                const int go = int(std::min<int64_t>(men, -l.men));
                u.men += go, l.men += go, men -= go;
                if (l.men == 0) l.unit = -1;
                continue;
            }
            const int go = int(std::min<int64_t>(men, u.men - l.men));
            l.men += go, men -= go;
            if (l.men < u.men / 3) continue;
            const int cell = room(l.to, n);
            if (cell < 0) continue;
            put(l.unit, cell);
            Unit& w = units[size_t(l.unit)];
            const int rest = w.men - l.men;
            w.men = l.men, l.men = -rest;
            w.camp = cell, w.target = cell, w.next = w.assault = w.nextTarget = -1, w.path.clear(), w.mission = Mission::Hold, w.dug = 0, w.detached = 0;
            if (w.hq >= 0) hqs[size_t(w.hq)].cell = cell, hqs[size_t(w.hq)].stance = Stance::Attack, hqs[size_t(w.hq)].until = hour;      // the staff goes with the first of them
            say(Event::Arrives, n, cell, 1, "The first of " + w.name + " have come over the sea by air, and stand " + beside(cell)).unit = l.unit;
            if (!rest) l.unit = -1;
        }
        std::erase_if(lifts, [](auto& l) { return l.unit < 0; });
    }
}

// ---- What others bring ----------------------------------------------------------------------------------------------------
// The foreign units of the tables, each so many days after the act of its government has come true in this war; what they lose is made good out of the monthly stream.
void Campaign::helped(Split& s) {
    const Schism* row = rowOf(s);
    if (!row || !cabinets) return;
    s.aided.resize(row->aid.size(), -1), s.foreign.resize(row->aid.size(), -1);
    const int today = hour / 24;
    auto since = [&](const std::string& act) { const int r = cabinets.data->row(act), d = r < 0 ? -1 : cabinets.states.doneOn(r); return d < s.since ? -1 : d; };
    auto ended = [&](const std::string& act, const std::string& giver) { for (auto& x : row->stream) if (x.act == act && x.giver == giver && !x.unless.empty() && since(x.unless) >= 0) return true; return false; };       // that government has called its own home
    auto number = [&](const std::string& name) { for (int i = 1; i < kNations; ++i) if (nations[size_t(i)].name == name) return uint8_t(i); return uint8_t(0); };
    for (size_t k = 0; k < row->aid.size(); ++k) {
        const Schism::Aid& x = row->aid[k];
        const uint8_t n = s.half[x.side];
        const int from = since(x.act);
        if (s.aided[k] >= 0 && (today >= s.aided[k] + x.stays || ended(x.act, x.giver)) && s.foreign[k] >= 0) {           // home again; what it flew and fired stays where it is a wing no more
            if (x.wing) wings[size_t(s.foreign[k])].planes = wings[size_t(s.foreign[k])].ready = 0; else if (Unit& u = units[size_t(s.foreign[k])]; !u.gone_() && u.state != State::Away) { nations[n].start -= u.start; disband(u); }
            s.aided[k] = -2, s.foreign[k] = -1;
            continue;
        }
        if (s.aided[k] != -1 || from < 0 || today < from + x.after || ended(x.act, x.giver)) continue;
        const uint8_t giver = number(x.giver);
        int cell = owner[size_t(x.cell)] == n ? x.cell : -1;
        if (x.wing) {
            const int field = safeField(n, x.cell, false);
            if (field < 0) continue;
            Wing w;
            w.name = x.name, w.plane = x.plane, w.nation = n, w.role = x.role, w.planes = w.start = x.planes, w.ready = int16_t(x.planes * 85 / 100), w.quality = x.role == Role::Transport ? 100 : 95, w.reach = x.role == Role::Transport ? 600 : x.role == Role::Bomber ? 500 : 320, w.cell = field;
            for (size_t q = 0; q < airHqs.size(); ++q) if (airHqs[q].nation == n && (w.air < 0 || airHqs[q].parent < 0)) w.air = int16_t(q);
            s.foreign[k] = int32_t(wings.size()), wings.push_back(std::move(w)), cell = field;
        } else if (x.men >= 1500 && x.tanks * 40 < x.men) {
            if (cell < 0) cell = placeFor(s, x.side);
            const int at_ = cell < 0 ? -1 : room(cell, n), type = formOf(s, x.side, x.men >= 5000 ? "division" : x.side ? "army" : "brigade");
            if (at_ < 0 || type < 0) continue;
            Unit u;
            u.id = "split:" + s.id + ":aid" + std::to_string(k), u.name = x.name, u.nation = n, u.type = int16_t(type), u.start = u.men = x.men, u.guns = x.guns, u.tanks = x.tanks, u.experience = 430, u.cell = u.target = at_, u.state = State::Ready, u.ready = hour, u.mission = Mission::Hold;
            u.hq = int16_t(highest(n, at_));
            nations[n].start += u.start, s.foreign[k] = int32_t(units.size()), units.push_back(std::move(u));
            for (auto& q : known) if (!q.empty()) q.resize(units.size());
            put(int(units.size()) - 1, at_), rebuild();
        } else {                                                // tanks and guns go to those who fight before the capital, or nearest to the enemy's
            s.chest[x.side].guns += x.guns;
            std::vector<std::pair<double, int>> near;
            const int goal = seat(s.half[0]);
            for (size_t i = 0; i < units.size(); ++i) if (const Unit& u = units[i]; u.nation == n && !u.gone_() && u.inField() && types[size_t(u.type)].kind != Type::Fortress && u.cut == 0) near.push_back({goal >= 0 ? ground->metres(goal, u.cell) : 0.0, int(i)});
            std::sort(near.begin(), near.end());
            for (size_t i = 0; i < near.size() && i < 3; ++i) units[size_t(near[i].second)].tanks = int16_t(units[size_t(near[i].second)].tanks + x.tanks / std::min<int>(3, int(near.size())));
            if (cell < 0 && !near.empty()) cell = units[size_t(near[0].second)].cell;
        }
        s.aided[k] = today;
        const std::string what = x.wing ? std::to_string(x.planes) + " aircraft" : x.tanks ? std::to_string(x.tanks) + " tanks" : std::to_string(x.men / 100 * 100) + " men";
        // Everybody hears of it but not where it stands: the governments that sent them denied it.
        auto& e = say(Event::Arrives, n, cell, giver == player || n == player ? 2 : 1, x.name + " has come to " + nations[n].name + ": " + what + (x.giver == "International Brigades" ? ", volunteers from many countries" : " from " + (x.giver == "Soviet Union" ? "the " : std::string()) + x.giver));
        e.other = giver;
    }
    for (auto& x : row->stream) {
        const int from = since(x.act);
        if (from < 0 || today < from + x.after || today >= from + x.after + x.months * kMonth || ended(x.act, x.giver)) continue;
        Split::Chest& q = s.chest[x.side];
        const int day = today - from - x.after;
        if (x.gold > 0) { const int pays = x.gold * (day + 1) / kMonth - x.gold * day / kMonth; if (q.gold < std::max(1, pays)) continue; q.gold -= pays; }
        q.guns += x.guns * (day + 1) / kMonth - x.guns * day / kMonth;
        for (int planes = x.aircraft * (day + 1) / kMonth - x.aircraft * day / kMonth; planes > 0; --planes) {
            int most = -1;                                      // the emptiest of its groups, else of the country's own
            for (int pass = 0; pass < 2 && most < 0; ++pass) for (size_t i = 0; i < wings.size(); ++i) if (const Wing& w = wings[i]; w.nation == s.half[x.side] && w.start > 0 && w.planes > 0 && w.planes < w.start) {
                bool his = false;
                for (size_t a = 0; a < s.foreign.size(); ++a) his |= row->aid[a].wing && s.foreign[a] == int32_t(i) && row->aid[a].giver == x.giver;
                if ((pass == 1 || his) && (most < 0 || w.planes * wings[size_t(most)].start < wings[size_t(most)].planes * w.start)) most = int(i);
            }
            if (most < 0) break;
            ++wings[size_t(most)].planes, ++wings[size_t(most)].ready;
        }
    }
}
}  // namespace campaign
