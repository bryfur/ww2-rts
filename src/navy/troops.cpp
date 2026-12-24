// Troops at sea: a division in a group of steamers, loaded at one quay and landed at another or on a shore. Escorts, submarines, mines and a player's eye treat it as a
// convoy (Navy::Convoy with the route kTroops); what is its own stands here. Who goes and why is the land war's affair.
#include "calendar.hpp"
#include "navy.hpp"
#include <bit>
#include <cmath>
#include <tuple>

namespace navy {
namespace {
constexpr double kMile = 1852;
// Ours, all of them. The British Expeditionary Force brought some 160,000 men and 23,000 vehicles over in five weeks (from memory, to be checked); a division is a twelfth of that.
constexpr int kSteamer = 3500;                                  // gross register tons of a cross-channel steamer or a small freighter
constexpr double kTonsMan = 2.5, kTonsTank = 40;                // for a short voyage, with the vehicles and stores that go with each man
constexpr double kTonsLight = 0.9;                              // for men with what they carry
constexpr int kDeck = 900;                                      // men whom a destroyer or a ferry takes away from a beach
constexpr int kManHour = 450;                                   // men, with what is theirs, on or off board in an hour at a good quay
constexpr float kRescued = 0.7f, kAlone = 0.4f, kUnderGuns = 0.3f;        // of the men of a ship that sinks: with others beside her, alone, or with the enemy's warships there, who take the most prisoner
}  // namespace

const Route& Navy::line(const Convoy& c) const {
    static const Route none;
    if (c.route == kTroops) { for (auto& v : voyages) if (v.id == c.number) return v.line; return none; }
    return c.route >= 0 && c.route < int(book->routes.size()) ? book->routes[size_t(c.route)] : none;
}
int Navy::size(const Convoy& c) const {
    if (c.route == kTroops) { for (auto& v : voyages) if (v.id == c.number) return v.ships; return 0; }
    return line(c).many();
}
void Navy::draw(Voyage& v) const {
    Route& r = v.line;
    r = {};
    r.way = v.way, r.knots = v.knots, r.columns = int16_t(v.ships > 6 ? 3 : v.ships > 2 ? 2 : 1), r.convoys = 0, r.escorted = 1e9;
    for (size_t i = 0; i < r.way.size(); ++i) { r.along.push_back(r.length); if (i + 1 < r.way.size()) r.length += apart(r.way[i], r.way[i + 1]); }
    r.room.assign(r.way.size(), {});
}

Navy::Passage_ Navy::considerVoyage(const Lift& l, const Shore& s, const Passage_* like) const {
    Passage_ r;
    if (!l.nation || l.men <= 0) return r.no = "there are no troops to ship", r;
    // Who is still on the way to the quay can be told another place; the ships that wait for him count as free.
    const Voyage* old = voyage(l.cargo);
    if (old && old->leg != Voyage::Gathering) return r.no = "they are already on their way", r;
    // The harbours: ours or a friend's, not too far from where the troops stand and from where they are wanted; where bombers are near, rather another.
    auto near = [&](Point p, double most, bool danger) {
        std::vector<std::pair<double, int>> v;
        for (size_t i = 0; i < book->ports.size(); ++i) if (const Port& e = book->ports[i]; !e.station && e.size >= 2 && !e.lane.empty() && friendly(s, l.nation, int(i))) {
            double d = apart(e.at, p);
            if (d > most || !s.joined(l.nation, e.at, p)) continue;
            if (danger) for (auto& o : book->ports) if (!o.station && o.size >= 3 && s.enemies(l.nation, holder(s, o)) && apart(o.at, e.at) < 650000) { d += 250000; break; }        // ours: the British of 1939 went to Cherbourg and Brittany for fear of bombers
            if (l.storm && !danger) if (const auto [ours, his] = rules(l.nation, {e.lane.front()}, s); his > ours) d += 700000 * his / (his + ours);         // ours: a landing sets out from the sea he does not rule, though the trains run three days more
            v.push_back({d - e.size * 15000, int(i)});
        }
        std::sort(v.begin(), v.end());
        if (v.size() > 4) v.resize(4);
        return v;
    };
    const auto from = near(l.from, l.storm ? 1500000 : 400000, l.careful);           // for a landing they have weeks to come by rail
    if (from.empty()) return r.no = "there is no harbour to sail from", r;
    Point beach{};
    int quay = -1;                                              // straight into a harbour, by the way in: a landing by surprise
    std::vector<std::pair<double, int>> to;
    if (l.shore) {
        if (l.storm) for (size_t i = 0; i < book->ports.size(); ++i) if (const Port& e = book->ports[i]; !e.station && !e.lane.empty() && apart(e.at, l.to) < 9000 && (quay < 0 || e.size > book->ports[size_t(quay)].size)) quay = int(i);
        const int sq = quay >= 0 ? -1 : book->water.nearest(l.to, 4);
        if (sq < 0 && quay < 0) return r.no = "no ship can get near that place", r;
        beach = quay >= 0 ? book->ports[size_t(quay)].lane.front() : book->water.middle(sq), to.push_back({0, -1});
    } else if (to = near(l.to, 700000, true); to.empty()) return r.no = "there is no friendly harbour there", r;
    // The best pair by the way over land and, at half the price, over sea.
    std::vector<std::tuple<double, int, int>> pairs;
    for (auto& [a, f] : from) for (auto& [b, t] : to) if (f != t) pairs.push_back({a + b + 0.5 * apart(book->ports[size_t(f)].at, t < 0 ? beach : book->ports[size_t(t)].at), f, t});
    std::sort(pairs.begin(), pairs.end());
    Water::Ship a;
    a.length = 130, a.draught = 65, a.shut = shut(s, l.nation);
    const auto avoid = shun(s, l.nation, a.draught);
    a.avoid = &avoid;
    for (size_t k = 0; k < pairs.size() && k < 4 && r.way.empty(); ++k) {
        const auto [d, f, t] = pairs[k];
        if (like && like->from == f && like->to == t && !like->way.empty()) { r.from = f, r.to = t, r.way = like->way; break; }
        like = nullptr;
        const Port& p = book->ports[size_t(f)];
        auto way = book->water.way(p.lane.front(), t < 0 ? beach : book->ports[size_t(t)].lane.front(), a);
        if (way.empty()) continue;
        r.from = f, r.to = t;
        r.way.assign(p.lane.rbegin(), p.lane.rend());
        r.way.insert(r.way.end(), way.begin(), way.end());
        if (t >= 0) r.way.insert(r.way.end(), book->ports[size_t(t)].lane.begin(), book->ports[size_t(t)].lane.end());
        else if (quay >= 0) r.way.insert(r.way.end(), book->ports[size_t(quay)].lane.begin(), book->ports[size_t(quay)].lane.end());
        r.way.erase(std::unique(r.way.begin(), r.way.end()), r.way.end());
    }
    if (r.way.size() < 2) return r.way.clear(), r.no = "there is no way there by sea", r;
    if (like && !like->ok) like = nullptr;                      // it was refused before its risk was reckoned
    double length = 0;
    for (size_t i = 0; i + 1 < r.way.size(); ++i) length += apart(r.way[i], r.way[i + 1]);
    r.ships = std::clamp(int(std::lround((l.men * (l.light ? kTonsLight : kTonsMan) + l.tanks * kTonsTank) / kSteamer)), 1, 40), r.tons = r.ships * kSteamer;
    const auto hours = [&](int port) { return 8 + (l.men + l.tanks * 25) * 4 / (kManHour * std::clamp<int>(port < 0 ? 2 : book->ports[size_t(port)].size, 2, 5)); };       // a shore is slower than a poor quay
    r.sails = hours(r.from), r.lands = r.sails + int(length / kMile / 11.4) + 1 + hours(r.to);
    int used = 0;
    for (auto& v : voyages) if (v.what.nation == l.nation && &v != old) used += v.ships * kSteamer;
    const int has = shipping(l.nation);
    r.most = has / r.tons;
    if (!r.most) return r.no = "there is not enough shipping", r;
    if (like) r.risk = like->risk, r.men = like->men;
    else risk(l, r, s);
    if (used + r.tons > has) return r.no = "the ships are on other voyages", r;      // it goes later, and then at this risk
    r.ok = true;
    return r;
}

// How far the enemy has the sea at a place, 0..1: his ships there against ours. A fleet is there with all it has within a day and a half of its harbour; from further off it comes seldom, and in the whole Mediterranean the
// one at Alexandria does not close the way from Naples to Tripoli. Ours, both numbers.
std::pair<double, double> Navy::masters(uint8_t nation, Point p, const Shore& s) const {
    constexpr double kDays = 800e3, kSeldom = 300e3;
    const int b = book->basin(p);
    double theirs = 0, mine = 10;
    if (b < 0) return {mine, theirs};
    for (auto& q : squadrons) if (!q.ships.empty() && q.station < 0 && q.home >= 0 && q.kind != Kind::Submarine && book->basin(book->ports[size_t(q.home)].at) == b) {
        double& side = s.enemies(nation, q.nation) ? theirs : mine;
        if (&side == &mine && !s.allied(nation, q.nation)) continue;
        const double far = apart(book->ports[size_t(q.home)].at, p);
        side += strength(q) * (far < kDays ? 1 : std::exp(-(far - kDays) / kSeldom));
    }
    return {mine, theirs};
}
double Navy::ruled(uint8_t nation, Point p, const Shore& s) const { const auto [mine, theirs] = masters(nation, p, s); return theirs / (theirs + mine); }

// Hour by hour along the way: who can be there, and what he would sink by the same rules by which it then happens.
void Navy::risk(const Lift& l, Passage_& r, const Shore& s) const {
    double left = 1, known = 0, men = 0, aboard_ = 1;           // ships left; how likely he knows of them; men lost; the part of them that is not on land yet
    auto lose = [&](double part, float saved) { men += left * part * (1 - saved) * aboard_, left *= 1 - part; };
    std::vector<Planes> wings;
    s.bombers(wings);
    auto air = [&](Point p, int h) {
        if (dark(p, h * 3600.0)) return;
        double hit = 0;
        for (auto& g : wings) if (s.enemies(g.nation, l.nation) && apart(g.at, p) < g.reach * 1000.0 && overland(s, g.nation, g.at, p) <= kDeep) known += (1 - known) * 0.04 * 0.7 / 8, hit += 0.25 * 0.7 / 8 * (std::min<int>(g.planes, 18) / 3) * (g.dive ? 0.20 : 0.10) * g.quality / 100.0 * (1 - s.cover(l.nation, p)) / (l.storm ? 4.5 : 2.2);         // the last for the escorts' guns        // 0.7: days clear enough [ours]; one group in eight is given to the sea on a day
        lose(1 - std::exp(-known * hit / r.ships), kRescued);
    };
    const double hourly = 11.4 * kMile;
    double at = 0, next = 0;
    int h = r.sails;
    for (size_t i = 0; i + 1 < r.way.size(); ++i) {
        const Point a = r.way[i], b = r.way[i + 1];
        const double d = apart(a, b);
        for (; next < at + d; next += hourly, ++h) {
            const double t = (next - at) / std::max(1.0, d);
            const Point p{int32_t(a.x + (b.x - a.x) * t), int32_t(a.y + (b.y - a.y) * t)};
            air(p, h);
            lose((l.storm ? 0.015 : 0.005) * ruled(l.nation, p, s), kUnderGuns);        // for a landing he brings out all he has. Ours, from eight landings tried on the Shetlands: two of thirteen steamers in forty hours where the enemy rules
        }
        at += d;
    }
    // Off a shore they lie as long as the unloading takes, and whoever rules there is upon them after half a day [ours, from the same trials].
    if (l.shore) {
        const double power = std::clamp((ruled(l.nation, r.way.back(), s) - (l.storm ? 0.45 : 0.3)) / 0.4, 0.0, 1.0) * (l.storm ? 0.3 : 1);         // a landing has its own ships about it, and does not lie there for days
        for (int n = 0; h < r.lands; ++h, ++n) {
            aboard_ = double(r.lands - h) / std::max(1, r.lands - h + n);
            air(r.way.back(), h);
            if (n >= 13) lose(0.4 * power, kUnderGuns);
        }
    }
    r.risk = int(std::lround((1 - left) * 1000)), r.men = int(std::lround(men * 1000));
}

Navy::Passage_ Navy::orderVoyage(const Lift& l, const Shore& s) {
    if (was_ && wasFor_ == hour) was_ = std::make_shared<Navy>(*was_), was_->orderVoyage(l, s);       // also for this hour laid out anew: decide()
    Passage_ r = considerVoyage(l, s);
    if (!r.ok) return r;
    std::erase_if(voyages, [&](const Voyage& o) { return o.what.cargo == l.cargo; });
    Voyage v;
    v.id = ++voyage_, v.what = l, v.from = int16_t(r.from), v.to = int16_t(r.to), v.way = r.way, v.ships = int16_t(r.ships);
    v.load = int16_t(r.sails), v.unload = int16_t(8 + (l.men + l.tanks * 25) * 4 / (kManHour * std::clamp<int>(r.to < 0 ? 2 : book->ports[size_t(r.to)].size, 2, 5)));
    v.sails = v.until = 1 << 29;                                // when the troops are there
    if (l.shore) v.what.to = r.way.back();
    draw(v), voyages.push_back(std::move(v));
    return r;
}
void Navy::aboard(int32_t cargo) {
    for (auto& v : voyages) if (v.what.cargo == cargo && v.leg == Voyage::Gathering) v.leg = Voyage::Loading, v.sails = v.until = std::max(hour + v.load, v.what.leave);
}
Navy::Halt Navy::stopVoyage(int32_t cargo) {
    if (was_ && wasFor_ == hour) was_ = std::make_shared<Navy>(*was_), was_->stopVoyage(cargo);       // also for this hour laid out anew: decide()
    for (size_t i = 0; i < voyages.size(); ++i) if (Voyage& v = voyages[i]; v.what.cargo == cargo) {
        if (v.leg == Voyage::Gathering) { voyages.erase(voyages.begin() + long(i)); return Halt::Ended; }
        if (v.leg == Voyage::Loading) { landed.push_back({cargo, book->ports[size_t(v.from)].at, v.lostMen, v.lostTanks, v.taken, false, true, false}), voyages.erase(voyages.begin() + long(i)); return Halt::Ended; }
        if (v.leg != Voyage::Sailing || v.home) return Halt::Late;
        // Back the way they came: the clock is set as if they had left the other end.
        const double made_ = made({kTroops, v.id, false}, hour), pace_ = pace({kTroops, v.id, false}), left = std::max(0.0, v.line.length - made_);
        std::reverse(v.way.begin(), v.way.end()), v.home = true, v.to = v.from, v.what.shore = false, v.sails = hour - int(left / pace_ / 3600), draw(v);
        return Halt::Turned;
    }
    return Halt::None;
}

bool Navy::putBack(int32_t cargo, int32_t men, const Shore& s) {
    Voyage* v = find(cargo);
    if (!v) return false;
    const Pose p = station({kTroops, v->id, false}, v->leg == Voyage::Landing ? v->line.length : std::clamp(made({kTroops, v->id, false}, hour), 0.0, v->line.length), 0);
    const int left = std::max(1, v->ships - std::popcount(v->sunk));
    v->what.men = std::max(1, men + v->lostMen + v->taken), v->what.shore = v->what.storm = false, v->home = true, (void)left;
    if (reroute(*v, s, {int32_t(p.x), int32_t(p.y)})) return true;
    v->leg = Voyage::Sailing, v->sails = hour - int(v->line.length / pace({kTroops, v->id, false}) / 3600) + 2;       // they wait off that coast and ask again
    return false;
}
bool Navy::takeOff(const Lift& l, Point from, const Shore& s) {
    if (find(l.cargo)) return false;
    const int sq = book->water.nearest(from, 8);
    if (sq < 0) return false;
    Voyage v;
    v.id = voyage_ + 1, v.what = l, v.home = true, v.leg = Voyage::Sailing, v.sails = hour;
    v.ships = int16_t(std::clamp(l.men / kDeck + 1, 2, 40)), v.load = v.unload = 12, v.what.shore = v.what.storm = false, v.what.light = true;
    if (!reroute(v, s, book->water.middle(sq))) return false;
    v.from = v.to, v.home = false, v.what.to = book->ports[size_t(v.to)].at, ++voyage_;
    voyages.push_back(std::move(v));
    return true;
}
std::pair<double, double> Navy::rules(uint8_t nation, const std::vector<Point>& way, const Shore& s) const {
    std::pair<double, double> worst{10, 0};
    double ratio = -1;
    Point last{};
    for (size_t i = 0; i < way.size(); ++i) if (!i || i + 1 == way.size() || apart(way[i], last) > 60e3) {
        const auto [mine, theirs] = masters(nation, last = way[i], s);
        if (theirs / mine > ratio) ratio = theirs / mine, worst = {mine, theirs};
    }
    return worst;
}
const Book::Tide* Book::tide(Point p) const {
    const Tide* best = nullptr;
    double far = 600000;
    for (auto& t : tides) if (const double d = apart(t.at, p); d < far) far = d, best = &t;
    return best;
}
int Book::landing(uint8_t nation, int day, bool* calm, bool* towed) const {
    const bool own = std::any_of(craft.begin(), craft.end(), [&](auto& c) { return c.nation == nation; });
    const Craft *before = nullptr, *after = nullptr;
    for (auto& c : craft) if (c.nation == (own ? nation : uint8_t(0))) { if (c.day <= day && (!before || c.day >= before->day)) before = &c; if (c.day > day && (!after || c.day < after->day)) after = &c; }
    if (calm) *calm = before && before->calm;
    if (towed) *towed = before && calendar::dateOf(day).year >= before->towed;
    if (!before) return after ? after->men : 0;
    return after ? before->men + int(int64_t(after->men - before->men) * (day - before->day) / std::max(1, after->day - before->day)) : before->men;
}

bool Navy::reroute(Voyage& v, const Shore& s, Point here) {
    Water::Ship a;
    a.length = 130, a.draught = 65, a.shut = shut(s, v.what.nation);
    const auto avoid = shun(s, v.what.nation, a.draught);
    a.avoid = &avoid;
    for (bool home : {false, true}) {
        if (!home && (v.home || v.what.shore)) continue;        // from a shore that is lost there is no other way to the goal
        std::vector<std::pair<double, int>> some;
        for (size_t i = 0; i < book->ports.size(); ++i) if (const Port& e = book->ports[i]; !e.station && e.size >= 2 && !e.lane.empty() && friendly(s, v.what.nation, int(i))) {
            const double d = apart(e.at, here), on = apart(e.at, v.what.to);
            if (!home && (on > 700000 || !s.joined(v.what.nation, e.at, v.what.to))) continue;
            some.push_back({home ? d + (holder(s, e) == v.what.nation ? 0 : 300000) : d * 0.5 + on, int(i)});
        }
        std::sort(some.begin(), some.end());
        for (size_t k = 0; k < some.size() && k < 5; ++k) {
            const Port& e = book->ports[size_t(some[k].second)];
            auto way = book->water.way(here, e.lane.front(), a);
            if (way.empty()) continue;
            way.insert(way.end(), e.lane.begin(), e.lane.end());
            way.erase(std::unique(way.begin(), way.end()), way.end());
            if (way.size() < 2) continue;
            v.way = std::move(way), v.to = int16_t(some[k].second), v.home = home, v.what.shore = false, v.leg = Voyage::Sailing, v.sails = hour;
            v.unload = int16_t(8 + (v.what.men + v.what.tanks * 25) * 4 / (kManHour * std::clamp<int>(e.size, 2, 5)));
            draw(v);
            return true;
        }
    }
    return false;
}

bool Navy::still(Voyage& v, const Shore& s, Point here) {
    const bool shore = v.what.shore && !v.home;
    const bool from = v.leg > Voyage::Loading || friendly(s, v.what.nation, v.from);
    if (v.what.storm && !v.home && from) return true;           // whether it goes, and what it meets there, landing.cpp says
    const Shore::Coast coast = shore && v.what.storm ? Shore::Free : shore ? s.coast(v.what.nation, v.what.to, v.leg == Voyage::Landing || (v.leg == Voyage::Sailing && made({kTroops, v.id, false}, hour + 2.0) >= v.line.length)) : Shore::Free;
    const bool to = shore ? coast == Shore::Free : friendly(s, v.what.nation, v.to);
    if (from && to) return true;
    const std::string where = shore ? place(v.what.to) : book->ports[size_t(v.to)].name;
    const std::string why = !from ? book->ports[size_t(v.from)].name + " is lost" : !shore ? where + " is lost" : coast == Shore::Held ? "the enemy holds the shore " + where : "the war there is over";
    auto say = [&](const std::string& what, int weight = 2) { tell(1800, here, v.what.nation, 0, weight, v.what.name + " " + what + ": " + why, -1, -1, true); };
    if (v.leg == Voyage::Gathering) {                           // still on land: by another way, or not at all
        const Lift l = v.what;
        const int32_t cargo = l.cargo;
        const Passage_ r = coast == Shore::Free ? considerVoyage(l, s) : Passage_{};
        if (!r.ok) { say("does not sail", 1), std::erase_if(voyages, [&](const Voyage& o) { return o.what.cargo == cargo; }); return false; }
        v.from = int16_t(r.from), v.to = int16_t(r.to), v.way = r.way, draw(v);
        say("sails from " + book->ports[size_t(v.from)].name + (r.to >= 0 ? " to " + book->ports[size_t(r.to)].name : ""), 1);
        return true;
    }
    if (v.leg == Voyage::Loading && from) {                     // nobody sails there; the quay is still ours
        const int32_t cargo = v.what.cargo;
        if (!shore && reroute(v, s, book->ports[size_t(v.from)].lane.front()) && !v.home) { v.leg = Voyage::Loading, v.sails = v.until, v.way.insert(v.way.begin(), book->ports[size_t(v.from)].lane.rbegin(), book->ports[size_t(v.from)].lane.rend() - 1), draw(v), say("sails to " + book->ports[size_t(v.to)].name + " instead", 1); return true; }
        say("disembarks again", 1), landed.push_back({cargo, book->ports[size_t(v.from)].at, v.lostMen, v.lostTanks, v.taken, false, true, false});
        std::erase_if(voyages, [&](const Voyage& o) { return o.what.cargo == cargo; });
        return false;
    }
    // The ships cast off with whoever is on board. Those on land there are in the enemy's hands [ours: they are too few and too scattered to hold the place].
    if (v.leg == Voyage::Loading || v.leg == Voyage::Landing) {
        const double out = v.leg == Voyage::Loading ? double(v.sails - hour) / std::max<int>(1, v.load) : 1 - double(v.until - hour) / std::max<int>(1, v.unload), part_ = std::clamp(out, 0.0, 1.0);
        const int men = int((v.what.men - v.lostMen - v.taken) * part_), tanks = int((v.what.tanks - v.lostTanks) * part_);
        if (coast != Shore::Closed) v.taken += men, v.lostTanks += tanks;
    }
    const bool lying = v.leg == Voyage::Landing;
    if (reroute(v, s, here)) say((v.home ? "turns back to " : "goes to ") + book->ports[size_t(v.to)].name + (v.taken ? ", " + std::to_string(v.taken) + " men are left behind" : ""));
    else if (!lying) v.leg == Voyage::Loading ? (v.leg = Voyage::Sailing, v.sails = hour + 1) : ++v.sails;                                 // nobody takes them in: they wait where they are and ask again in an hour
    else v.leg = Voyage::Sailing, v.sails = hour - int(v.line.length / pace({kTroops, v.id, false}) / 3600) + 2;
    return true;
}

// Where the i-th of its steamers is: at the quay in her row, in the column at sea, at the end before the shore.
Merchant Navy::steamer(const Voyage& v, int i, double hours) const {
    Merchant m;
    const Convoy c{kTroops, v.id, false};
    const int columns = std::max<int>(1, v.line.columns), column = i % columns, row = i / columns;
    const double first = made(c, hours) - row * kAstern;
    // In harbour they lie one behind the other along the way in, which is known to be water; off a shore in the order in which they came.
    const bool in = v.leg <= Voyage::Loading || (v.leg == Voyage::Landing && !v.what.shore);
    const double along_ = 120 + i * 190.0;
    const Pose p = in ? station(c, std::clamp(v.leg <= Voyage::Loading ? along_ : v.line.length - along_, 0.0, v.line.length), 0)
                      : station(c, std::clamp(first, 0.0, std::max(0.0, v.line.length - row * 200.0)), (column - (columns - 1) * 0.5) * kColumns);
    m.route = kTroops, m.number = int(v.id * 64 + i), m.convoy = v.id, m.x = p.x, m.y = p.y, m.heading = p.heading, m.tons = kSteamer, m.flag = v.what.nation, m.look = book->steamers[i % 2];
    m.speed = v.leg == Voyage::Sailing && first > 0 && first < v.line.length - row * 200.0 ? p.speed : 0;
    return m;
}

void Navy::hit(const Merchant& m, Cause c) {
    for (auto& v : voyages) if (v.id == m.convoy) {
        const int i = m.number % 64, left = v.ships - std::popcount(v.sunk);
        if (left <= 0 || (v.sunk >> i & 1)) return;
        // Each has her share on board. Tanks and lorries go down with her; men are picked up where somebody is near.
        const int men = std::min(v.what.men / v.ships, (v.what.men - v.lostMen - v.taken) / left), tanks = (v.what.tanks - v.lostTanks) / left;
        const float saved = c == Cause::Guns ? kUnderGuns : left > 1 ? kRescued : kAlone, held = c == Cause::Guns ? kRescued - kUnderGuns : 0;       // who would have been picked up by friends is taken by the enemy
        const double left_ = v.leg == Voyage::Loading ? 1 - double(v.sails - hour) / std::max<int>(1, v.load) : double(v.until - hour) / std::max<int>(1, v.unload);
        const double aboard_ = v.leg == Voyage::Sailing ? 1 : std::clamp(left_, 0.0, 1.0);        // at a quay or off a shore the others are on land
        const int32_t on = int32_t(men * aboard_), taken = int32_t(float(on) * held), saved_ = int32_t(float(on) * saved);
        v.sunk |= 1ull << i, v.lostMen += on - taken - saved_, v.taken += taken, v.lostTanks += int32_t(tanks * aboard_);
    }
}

void Navy::voyaging(const Shore& s) {
    for (size_t k = 0; k < voyages.size(); ++k) {
        {
            const Voyage& o = voyages[k];
            const Pose p = station({kTroops, o.id, false}, std::clamp(o.leg == Voyage::Sailing ? made({kTroops, o.id, false}, hour) : o.leg == Voyage::Landing ? o.line.length : 0.0, 0.0, o.line.length), 0);
            if (!still(voyages[k], s, {int32_t(p.x), int32_t(p.y)})) { --k; continue; }
        }
        Voyage& v = voyages[k];
        const Convoy c{kTroops, v.id, false};
        const double way = v.leg == Voyage::Sailing ? made(c, hour + 0.5) : v.leg == Voyage::Landing ? v.line.length : 0;
        const Pose at_ = station(c, std::clamp(way, 0.0, v.line.length), 0);
        const Point here{int32_t(at_.x), int32_t(at_.y)};
        const bool night = dark(here, 1800);
        if (hour - v.seenHour > 24) v.seen = 0;
        // Seen by whoever is near, and from the air by day; a landing on an enemy's shore is no secret to any of them.
        if (v.open()) {
            if (v.leg == Voyage::Landing) for (uint8_t n = 1; n < kNations; ++n) if (s.enemies(n, v.what.nation)) v.seen |= 1ull << n, v.seenHour = hour;
            for (auto& q : squadrons) if (q.sea() && !q.ships.empty() && s.enemies(q.nation, v.what.nation) && apart(along(q, q.gone), here) < (night ? 5000 : 20000)) v.seen |= 1ull << q.nation, v.seenHour = hour;
            if (!night && sight(here, hour) > 6000) for (auto& g : s.planes) if (s.enemies(g.nation, v.what.nation) && apart(g.at, here) < g.reach * 1000.0 && chance(g.group, 150, v.id) < 0.04f && overland(s, g.nation, g.at, here) <= kDeep) v.seen |= 1ull << g.nation, v.seenHour = hour;
        }
        std::vector<Merchant> ships_;
        for (int i = 0; i < v.ships; ++i) if (!(v.sunk >> i & 1)) ships_.push_back(steamer(v, i, hour + 0.5));
        // Bombers, at sea or at the quay, once they know of it. Three aircraft to a ship, as against any merchant, and far more eagerly.
        double shield = v.what.light ? 0.25 : v.what.storm ? 0.35 : 0.6;        // of the escorts' guns, as in raids(), and of fighters over them; ships told off for a landing have guns of their own, and destroyers full of men are fast. Ours, held against two days: the fourteen ships for Malta of August 1942, of which nine were lost in three days to 500 aircraft, submarines and boats; off Crete on 22 May 1941 some 450 aircraft sank three warships and hurt ten [from memory]
        if (!night && v.seen && v.leg != Voyage::Gathering && !ships_.empty()) {
            double flak = 0;
            for (auto& q : squadrons) if (q.sea() && !q.ships.empty() && s.allied(q.nation, v.what.nation) && apart(along(q, q.gone), here) < 15000) for (int i : q.ships) if (ships[size_t(i)].fit()) flak += book->classes[size_t(ships[size_t(i)].type)].flak;
            shield *= (1 - s.cover(v.what.nation, here)) / (1 + flak / 60);
        }
        if (!night && v.leg != Voyage::Gathering && !ships_.empty()) for (auto& g : s.planes) {
            if (g.planes < 4 || !s.enemies(g.nation, v.what.nation) || apart(g.at, here) > g.reach * 1000.0 || !(v.seen >> g.nation & 1) || sight(here, hour) < 6000 || chance(g.group, 151, v.id) > 0.25f || overland(s, g.nation, g.at, here) > kDeep) continue;
            for (int n = 0; n < std::min<int>(g.planes, 18) / 3; ++n) {
                const Merchant& m = ships_[size_t(chance(g.group, 152, n) * float(ships_.size())) % ships_.size()];
                if (!(v.sunk >> (m.number % 64) & 1) && chance(g.group, 153, n) < (g.dive ? 0.20f : 0.10f) * float(g.quality) / 100 * float(shield)) sink(m, g.nation, Cause::Bombs, 400 + n * 60, "aircraft");
            }
        }
        // Warships that come up with it while nobody holds them off.
        if (v.open()) for (int q_ = 0; q_ < int(squadrons.size()); ++q_) if (const Squadron& q = squadrons[size_t(q_)]; q.sea() && !q.ships.empty() && q.kind != Kind::Submarine && q.kind <= Kind::FastBoat && s.enemies(q.nation, v.what.nation) && apart(along(q, q.gone), here) < 15000) {
            double guard = v.what.swift ? 9.0 * double(v.ships - std::popcount(v.sunk)) : 0;
            for (auto& o : squadrons) if (o.sea() && o.kind != Kind::Submarine && s.enemies(o.nation, q.nation) && !o.ships.empty() && apart(along(o, o.gone), here) < 20000) guard += strength(o);
            const double free = std::clamp(1.2 - guard / std::max(1.0, strength(q)), 0.0, 1.0);
            int left = std::min(4, fit(q));
            for (auto& m : ships_) if (left > 0 && !(v.sunk >> (m.number % 64) & 1) && chance(q_, 154, m.number) < 0.5 * free) sink(m, q.nation, Cause::Guns, 600 + left * 300, ships[size_t(q.ships[0])].name, q_), --left;
        }
        // The next leg.
        if (v.leg == Voyage::Loading && hour >= v.sails) v.leg = Voyage::Sailing;
        else if (v.leg == Voyage::Sailing && made(c, hour + 1.0) >= v.line.length) v.leg = Voyage::Landing, v.until = hour + 1 + v.unload;
        const bool nobody = std::popcount(v.sunk) >= v.ships, over = nobody || (v.leg == Voyage::Landing && hour >= v.until);
        if (!over) continue;
        const bool quay = nobody && v.leg == Voyage::Loading;    // the ships are gone, and most of the men still on land
        const Point end = quay ? book->ports[size_t(v.from)].at : v.what.shore ? v.what.to : v.to >= 0 ? book->ports[size_t(v.to)].at : here;
        const bool lost = nobody && v.leg == Voyage::Sailing;
        landed.push_back({v.what.cargo, lost ? here : end, v.lostMen, v.lostTanks, v.taken, v.what.shore && !quay, v.home || quay, lost});
        const std::string gone_ = (v.lostMen ? ", " + std::to_string(v.lostMen) + " men lost at sea" : "") + (v.taken ? ", " + std::to_string(v.taken) + " taken prisoner" : "");
        if (quay) tell(3500, end, v.what.nation, 0, 2, v.what.name + " has no ships left and stays at " + book->ports[size_t(v.from)].name + gone_, -1, -1, true);
        else if (!lost) tell(3500, end, v.what.nation, 0, 1, v.what.name + (v.home ? " is back at " : v.to >= 0 ? " has landed at " : " has gone ashore ") + (v.to >= 0 ? book->ports[size_t(v.to)].name : place(end)) + gone_, -1, -1, true);
        else tell(3500, here, v.what.nation, 0, 3, v.what.name + " is lost at sea" + gone_);
        voyages.erase(voyages.begin() + long(k--));
    }
}
}  // namespace navy
