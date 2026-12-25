// Wars beyond the chart, until a chart of their own comes (docs/powers.md, "Wars afield"). Land there is told by pieces, the globe's areas, which change hands whole; an army by its men and what they are
// worth. Once a week everybody who is at war there sees how much of his army is free: what holds down taken land and what watches a neighbour he fears is not. With it he goes for the piece that is worth
// most and costs least; the other side stands along the whole front, and the more of it there is the thinner. Nothing here has a date, and it decides nothing on the chart but what others think of him.
#include "campaign.hpp"
#include "diplomacy.hpp"
#include "calendar.hpp"
#include "map/ball.hpp"
#include "map/world.hpp"
#include "navy/net.hpp"
#include "states/table.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <map>

namespace campaign {
using states::Table;
namespace {
constexpr int kMen = 15000;                                     // of a division, as everywhere
constexpr int kFears = 100, kWatch = 250;                       // States::alarm, tenths, from which on a neighbour is watched; of the army, thousandths at most, that stand there
constexpr int kStrikes = 600;                                   // thousandths of what is free that go into attacks. Ours, as all that follows
constexpr int kEach = 90;                                       // thousands of men worth as much as Germans that are enough for an attack of their own
constexpr int kDense = 2600, kThick = 180;                      // what stands before an attack: a piece's own share of the front, so many thousandths of it, and never more than so many thousandths of the army
constexpr int kGather = 34, kGathered = 500;                    // thousandths more in every week of the attack, for the defenders come together there; and at most
constexpr int kPace = 230, kLeast = 1150;                       // thousandths of a piece of fifteen million people that fall in a week when the attackers are twice as strong; odds that a staff wants to see before it begins
constexpr int kFog = 220;                                       // thousandths by which a staff may be wrong about these odds
constexpr int kRailed = 70, kCarted = 280, kShipped = 100;      // thousandths of an attack that are lost on the way: for each piece with a railway or a river, for each without, and over the sea
constexpr int kFed = 10;                                        // tons of warships for each man that can be landed, fed and kept in arms over the sea
constexpr int kBurden = 450;                                    // thousandths of an army that may be tied down in taken land before a staff wants no more of it
constexpr int kMud = 850;                                       // what is left of it in the months of the rains
constexpr int kSliver = 130;                                    // thousands of people below which a part goes with the next
constexpr double kRange = 4.5e6;                                // metres from its harbours at which a fleet is still there with all it has
constexpr double kSail = 3.0e6;                                 // metres an army is taken to a coast that is held
constexpr int kAgain = 200;                                     // days before a staff tries again where it has been beaten back
constexpr int kCut = 400;                                       // what is left of a defence that has the enemy all around it
constexpr int kStill = 180;                                     // days without a gain of the enemy after which partisans dare it
constexpr int kBand = 2, kRaid = 12, kRest = 52;                // partisans strike all along the railways when they are so many to a thousand people of the land taken from their side; for so many weeks; and not again for so many
constexpr int kTorn = 1300;                                     // what holding that land asks for while they do
constexpr int kGuns = 1800;                                     // what a defence is worth on a coast before which its own fleet lies, thousandths
int64_t scaled(int64_t v, int64_t by) { return v * by / 1000; }
}  // namespace

// Pieces, who holds them on the first day, and what of the armies of Europe's powers stands out there.
void readAfield(const std::string& folder, const map::World& world, int day, const states::Data& d, Campaign& c, std::vector<std::string>& notes) {
    if (!world.globe || !c.afar) return;
    const map::Globe& g = *world.globe;
    const bool late = day >= calendar::dayOf(1939, 6, 24);
    const int e = late ? 1 : 0;
    std::string why;
    auto out = std::make_shared<Afield>();
    Table t;
    std::map<std::string, size_t> row;                          // by province, and by province and cuts
    if (!t.read(folder + "/pieces.tsv", why)) { notes.push_back("wars afield: " + why); return; }
    for (size_t i = 0; i < t.rows.size(); ++i) row[t.at(i, "adm1")] = i;
    auto told = [&](const std::string& unit, const std::string& key, const char* what) {       // of the part, or of its province
        if (const auto q = row.find(key == unit ? unit + "/" : key); q != row.end()) if (const std::string s = t.at(q->second, what); !s.empty() || !std::strcmp(what, "town")) return s;
        return t.at(row.at(unit), what);
    };
    auto rains = [](Piece& p, const std::string& wet) { if (wet.size() > 2) p.wet[0] = int8_t(std::atoi(wet.c_str())), p.wet[1] = int8_t(std::atoi(wet.c_str() + wet.find('-') + 1)); };
    // How large each area is, and where its middle lies: by the globe's picture of areas, ten kilometres fine at the equator.
    struct Mid { int64_t n = 0; double x = 0, y = 0, z = 0; };       // n: whole numbers, for out of it come people, and a browser reckons its cosines by itself
    std::vector<Mid> mid(g.areas.size());
    constexpr int kWide = 4096, kHigh = 2048;
    std::vector<uint8_t> picture(size_t(kWide) * kHigh * 2);
    for (auto& k : g.chunks) if (g.pictures[k.picture].name == "area" && !k.level && size_t(k.row + k.rows) * kWide * 2 <= picture.size()) {
        std::vector<uint8_t> part;
        if (g.read(k, part)) std::copy(part.begin(), part.end(), picture.begin() + ptrdiff_t(size_t(k.row) * kWide * 2));
    }
    auto areaAt = [&](int x, int y) { const size_t i = (size_t(y) * kWide + size_t(x & (kWide - 1))) * 2; return uint16_t(picture[i] | picture[i + 1] << 8); };
    std::vector<double> east(kWide), north(kWide);
    for (int x = 0; x < kWide; ++x) { const double lon = ((x + 0.5) / kWide * 360 - 180) * 0.0174532925; east[size_t(x)] = std::cos(lon), north[size_t(x)] = std::sin(lon); }
    std::vector<uint8_t> sea(g.areas.size());                   // whether open water touches it: the shallows belong to the land beside them
    for (int y = 1; y + 1 < kHigh; y += 2) {                    // every fourth place is enough
        const double lat = ((y + 0.5) / kHigh * 180 - 90) * 0.0174532925, w = std::cos(lat), up = w * std::sin(lat);
        for (int x = 0; x < kWide; x += 2) if (const uint16_t a = areaAt(x, y); a && a < mid.size()) {
            Mid& m = mid[a];
            m.n += std::llround(w * 1e6), m.x += w * w * east[size_t(x)], m.y += w * w * north[size_t(x)], m.z += up;
            if (!sea[a]) sea[a] = !areaAt(x + 1, y) || !areaAt(x - 1, y) || !areaAt(x, y + 1) || !areaAt(x, y - 1);
        }
    }
    auto country = [&](uint16_t realm) {                        // a general who rules a province of his own and has no government in our tables: the country it is part of
        if (!realm) return uint8_t(0);
        const uint8_t n = landOf(c, g, realm, e, true);
        const uint16_t top = n || g.realms[realm].group.empty() ? uint16_t(0) : g.realm(g.realms[realm].group);
        return top ? landOf(c, g, top, e, true) : n;
    };
    std::map<std::string, size_t> whole;                        // land without a row: one piece for each realm
    // The parts of a province that have no figure of their own share what is left of it by their size.
    auto keyOf = [&](size_t a) { std::string k = g.areas[a].unit; for (auto& w : g.areas[a].cuts) k += "/" + w; return k; };
    std::map<std::string, int64_t> size, left;
    std::map<std::string, int64_t> own;                           // of the areas of one part
    std::vector<uint8_t> split(g.realms.size());                // whether some of its land is told by provinces: then the rest of it, islets and slivers, is not told
    for (size_t a = 1; a < g.areas.size(); ++a) if (const std::string& u = g.areas[a].unit; row.count(u)) own[keyOf(a)] += mid[a].n, split[g.areas[a].owner[0]] = split[g.areas[a].owner[1]] = 1;
    for (size_t a = 1; a < g.areas.size(); ++a) if (const std::string& u = g.areas[a].unit; row.count(u)) if (const std::string k = keyOf(a); own.count(k)) {
        const int fixed = k == u || !row.count(k) ? 0 : t.number(row.at(k), "people");
        left.try_emplace(u, t.number(row.at(u), "people"));
        if (fixed) left[u] -= fixed; else size[u] += own[k];
        own.erase(k);
    }
    std::vector<int> pieceOf(g.areas.size(), -1);
    std::vector<Mid> of;
    for (size_t a = 1; a < g.areas.size(); ++a) {
        const auto& q = g.areas[a];
        const auto at = row.find(q.unit);
        const map::Realm& r = g.realms[q.owner[e]];
        if (!q.owner[e] || mid[a].n <= 0) continue;
        const uint8_t owner = country(q.owner[e]), holder = country(q.holder[e]);
        size_t k = out->pieces.size();
        if (at == row.end()) {                                  // only where a power beyond the chart, or a colony, lies
            if (!owner || split[q.owner[e]] || (owner < kFar && r.holder[e] == q.owner[e])) continue;
            if (const auto [w, fresh] = whole.try_emplace(r.id, k); !fresh) k = w->second;
        }
        if (k == out->pieces.size()) {
            Piece p;
            p.owner = owner, p.first = holder ? holder : owner;
            if (at == row.end()) {
                p.key = r.id, p.name = r.name[e], p.people = int32_t(r.people[e] / 1000), p.rough = 130;
                if (const auto k_ = row.find(r.id); k_ != row.end()) p.name = t.at(k_->second, "name"), p.town = t.at(k_->second, "town"), p.rough = int16_t(t.number(k_->second, "rough")), p.hub = t.at(k_->second, "hub") == "1", p.line = t.at(k_->second, "line") == "1", p.coast = t.at(k_->second, "coast") == "1", p.oil = t.at(k_->second, "oil") == "1", p.question = int16_t(d.question(t.at(k_->second, "question"))), rains(p, t.at(k_->second, "wet"));
            }
            else {
                p.key = keyOf(a), p.name = told(q.unit, p.key, "name"), p.town = told(q.unit, p.key, "town"), p.rough = int16_t(std::stoi("0" + told(q.unit, p.key, "rough")));
                p.hub = told(q.unit, p.key, "hub") == "1", p.coast = told(q.unit, p.key, "coast") == "1", p.inland = told(q.unit, p.key, "coast") == "0", p.line = told(q.unit, p.key, "line") == "1", p.oil = told(q.unit, p.key, "oil") == "1", p.question = int16_t(d.question(told(q.unit, p.key, "question")));
                rains(p, told(q.unit, p.key, "wet"));
                if (const auto k_ = row.find(p.key); p.key != q.unit && k_ != row.end()) p.people = t.number(k_->second, "people");
            }
            out->pieces.push_back(std::move(p)), of.push_back({});
        }
        Piece& p = out->pieces[k];
        p.areas.push_back(uint16_t(a)), pieceOf[a] = int(k), p.coast |= sea[a] != 0 && !p.inland;
        if (at != row.end() && (p.key == q.unit || !row.count(p.key) || !t.number(row.at(p.key), "people"))) p.people += int32_t(std::max<int64_t>(0, left[q.unit]) * mid[a].n / std::max<int64_t>(1, size[q.unit]));
        Mid& m = of[k];
        m.n += mid[a].n, m.x += mid[a].x, m.y += mid[a].y, m.z += mid[a].z;
    }
    for (size_t k = 0; k < of.size(); ++k) out->pieces[k].lon = float(std::atan2(of[k].y, of[k].x) * 57.29577951), out->pieces[k].lat = float(std::atan2(of[k].z, std::hypot(of[k].x, of[k].y)) * 57.29577951);
    for (auto& l : g.borders) if (l.one < pieceOf.size() && l.other < pieceOf.size()) {
        const int x = pieceOf[l.one], y = pieceOf[l.other];
        if (x >= 0 && y >= 0 && x != y) for (auto [p, o] : {std::pair{x, y}, {y, x}}) if (auto& b = out->pieces[size_t(p)].beside; std::find(b.begin(), b.end(), int16_t(o)) == b.end()) b.push_back(int16_t(o));
    }
    // What each is like in such a war, and how many men it has out there.
    if (Table w; w.read(folder + "/states/war.tsv", why)) for (size_t i = 0; i < w.rows.size(); ++i) {
        const int p = d.power(w.at(i, "power"));
        const uint8_t n = p >= 0 && size_t(p) < c.cabinets.nation.size() ? c.cabinets.nation[size_t(p)] : uint8_t(0);
        if (!n) continue;
        Afield::Way q;
        q.nation = n, q.worth = int16_t(w.number(i, "worth")), q.grows = w.number(i, "grows") * 1000, q.most = w.number(i, "most") * 1000, q.hold = int16_t(std::lround(std::atof(w.at(i, "hold").c_str()) * 10));
        q.called = w.number(i, "called") * 1000, q.strikes = int16_t(w.number(i, "strikes")), q.bands = w.at(i, "bands") == "1", q.store = int16_t(w.number(i, "store")), q.stop = w.at(i, "stop");
        if (const Beyond* b = c.beyondOf(n)) q.men = b->men;
        out->ways.push_back(q);
    } else notes.push_back("wars afield: " + why);
    for (auto& b : *c.afar) if (b.nation && std::none_of(out->ways.begin(), out->ways.end(), [&](auto& q) { return q.nation == b.nation; })) out->ways.push_back({.nation = b.nation, .worth = 25, .hold = 8, .strikes = 40, .grows = b.men / 10, .most = b.men * 2, .men = b.men});       // of whom nobody has said anything
    std::map<std::string, int> men;
    if (Table k; k.read(folder + "/division_types.tsv", why)) for (size_t i = 0; i < k.rows.size(); ++i) men[k.at(i, "type")] = k.number(i, "men");
    if (Table u; u.read(folder + "/units_" + (late ? "1939-09-01" : "1936-01-01") + ".tsv", why)) for (size_t i = 0; i < u.rows.size(); ++i) {
        const double lon = std::atof(u.at(i, "lon").c_str()), lat = std::atof(u.at(i, "lat").c_str());
        if (map::ball::charted(lon, lat) || lon < 60) continue;                 // Africa's garrisons keep quiet in this
        for (auto& q : out->ways) if (q.nation < kFar && c.nations[q.nation].name == u.at(i, "nation")) if (const auto k = men.find(u.at(i, "type")); k != men.end()) q.men += k->second * (u.at(i, "strength_pct").empty() ? 100 : u.number(i, "strength_pct")) / 100;
    }
    // Slivers that the cuts have left over go with the largest land of the same owner beside them.
    std::vector<int16_t> into(out->pieces.size(), -1);
    for (size_t k = 0; k < out->pieces.size(); ++k) if (Piece& p = out->pieces[k]; p.key.compare(0, 4, "CHN-") == 0 && p.people < kSliver) {
        for (int16_t o : p.beside) if (const Piece& q = out->pieces[size_t(o)]; q.owner == p.owner && q.people >= kSliver && (into[k] < 0 || q.people > out->pieces[size_t(into[k])].people)) into[k] = o;
        if (into[k] >= 0) { Piece& q = out->pieces[size_t(into[k])]; q.people += p.people, q.coast |= p.coast, q.areas.insert(q.areas.end(), p.areas.begin(), p.areas.end()); for (int16_t o : p.beside) q.beside.push_back(o); }
    }
    std::vector<int16_t> number(out->pieces.size(), -1);
    std::vector<Piece> kept;
    for (size_t k = 0; k < out->pieces.size(); ++k) if (into[k] < 0) number[k] = int16_t(kept.size()), kept.push_back(std::move(out->pieces[k]));
    for (size_t k = 0; k < number.size(); ++k) if (into[k] >= 0) number[k] = number[size_t(into[k])];
    for (size_t k = 0; k < kept.size(); ++k) {
        for (int16_t& o : kept[k].beside) o = number[size_t(o)];
        std::sort(kept[k].beside.begin(), kept[k].beside.end()), kept[k].beside.erase(std::unique(kept[k].beside.begin(), kept[k].beside.end()), kept[k].beside.end()), std::erase(kept[k].beside, int16_t(k));
    }
    out->pieces = std::move(kept);
    // In whose land the harbours of the oceans lie: the nearest land within some ninety kilometres.
    if (navy::Net net; net.read(folder + "/../navy", why)) for (auto& q : net.points) if (q.kind == navy::Net::Harbour) {
        const int cx = int(std::floor((q.lon + 180) / 360 * kWide)), cy = int((q.lat + 90) / 180 * kHigh);
        int best = -1, far = 1 << 30;
        for (int y = -10; y <= 10; ++y) for (int x = -10; x <= 10; ++x) if (cy + y >= 0 && cy + y < kHigh && x * x + y * y < far) if (const uint16_t a = areaAt(cx + x, cy + y); a && a < pieceOf.size() && pieceOf[a] >= 0) far = x * x + y * y, best = number[size_t(pieceOf[a])];
        if (best >= 0) out->quays[q.name] = int16_t(best);
    }
    out->realm.assign(kNations, 0);
    for (size_t r = 1; r < g.realms.size(); ++r) if (g.realms[r].holder[e] == r) if (const uint8_t n = country(uint16_t(r)); n && !out->realm[n]) out->realm[n] = uint16_t(r);
    c.farLand = std::move(out);
    c.farHolds.clear();
    for (auto& p : c.farLand->pieces) c.farHolds.push_back(p.first);
}

const Afield::Way* Campaign::wayOf(uint8_t n) const { if (farLand) for (auto& w : farLand->ways) if (w.nation == n) return &w; return nullptr; }
const FarHost* Campaign::farHost(uint8_t n) const { for (auto& h : farHosts) if (h.nation == n) return &h; return nullptr; }
// Taken land: what he holds that was another's on the first day of the war for it.
int64_t Campaign::farPeople(uint8_t of, uint8_t by) const { int64_t n = 0; if (farLand) for (size_t k = 0; k < farHolds.size(); ++k) if (farLand->pieces[k].owner == of && (by ? farHolds[k] == by : farHolds[k] == of || friends(of, farHolds[k]))) n += farLand->pieces[k].people; return n; }

// What an army can get to at all: land beside its own or its friends', and a coast near one of theirs, if they have the ships.
std::vector<int> Campaign::farWithin(uint8_t by, uint8_t of) const {
    std::vector<int> out;
    if (!farLand || farHolds.size() != farLand->pieces.size()) return out;
    const auto& P = farLand->pieces;
    auto his = [&](size_t k) { const uint8_t h = farHolds[k]; return h == by || (h && friends(by, h) && !nations[h].fallen); };
    const Beyond* b = beyondOf(by);
    const bool sails = b ? b->tons >= kFleet : true;            // of the great powers of the chart each has the ships
    for (size_t k = 0; k < P.size(); ++k) if (farHolds[k] == of) {
        bool gets = std::any_of(P[k].beside.begin(), P[k].beside.end(), [&](int16_t o) { return his(size_t(o)); });
        if (!gets && sails && P[k].coast) for (size_t o = 0; o < P.size() && !gets; ++o) gets = P[o].coast && his(o) && map::ball::dot(map::ball::at(double(P[k].lon), double(P[k].lat)), map::ball::at(double(P[o].lon), double(P[o].lat))) > std::cos(kSail / map::ball::kR);
        if (gets) out.push_back(int(k));
    }
    return out;
}

std::vector<std::pair<uint16_t, uint16_t>> Campaign::farTaken() const {
    std::vector<std::pair<uint16_t, uint16_t>> out;
    if (farLand && farHolds.size() == farLand->pieces.size()) for (size_t k = 0; k < farHolds.size(); ++k) if (const campaign::Piece& p = farLand->pieces[k]; farHolds[k] != p.first) for (uint16_t a : p.areas) out.push_back({a, farLand->realm[farHolds[k]]});
    std::sort(out.begin(), out.end());
    return out;
}

// What was asked for and given without a war between the two: the globe shows it, and an army that wants to go on from there can.
void Campaign::farSettled() {
    if (!farLand || farHolds.size() != farLand->pieces.size()) return;
    const auto& d = *cabinets.data;
    for (size_t k = 0; k < farHolds.size(); ++k) if (const int q = farLand->pieces[k].question; q >= 0) {
        const auto& c = cabinets.states.crisis(q);
        const uint8_t by = c.claimant >= 0 ? cabinets.nation[size_t(c.claimant)] : uint8_t(0), of = d.questions[size_t(q)].target >= 0 ? cabinets.nation[size_t(d.questions[size_t(q)].target)] : uint8_t(0);
        if ((c.stage == states::States::Settled || c.stage == states::States::Taken) && by && (farHolds[k] == of || farHolds[k] == farLand->pieces[k].owner) && farHolds[k] != by && !enemies(by, farHolds[k]) && farLand->realm[by]) farHolds[k] = by;
    }
}

void Campaign::farTold(uint8_t by, const std::string& what, int much, int until) {
    auto w = std::find_if(farWords.begin(), farWords.end(), [&](auto& o) { return o.by == by; });
    if (w == farWords.end()) farWords.push_back({.by = by}), w = farWords.end() - 1;
    if (what == "strikes") w->strikes = int16_t(std::clamp(much, 0, 300)), w->strikesTo = until;
    else if (what == "called") w->called = int16_t(std::clamp(much, 0, 300)), w->calledTo = until;
    else if (what == "halt") w->halts = until;
    else if (what == "oil") w->oil = int16_t(std::clamp(w->oil + much, -3000, 3000));
}

void Campaign::farWar() {
    if (!farLand || farHolds.size() != farLand->pieces.size() || asleep) return;
    const auto& P = farLand->pieces;
    const auto& s = cabinets.states;
    const int day = hour / 24, month = calendar::dateOf(day).month;
    // Who is at war with whom out there: one of the two at least lies beyond the chart, and both have an army that can meet.
    // A country that lies under the enemy at home, whose government sits with an ally, fights on beside that ally with what it has out there: the Indies.
    std::vector<uint8_t> all;
    auto with = [&](uint8_t a) { if (!nations[a].fallen) return a; const peace::Exile* e = a < kFar && affairs ? exileOf(a) : nullptr; return e && e->host >= 0 ? cabinets.nation[size_t(e->host)] : uint8_t(0); };
    auto foe = [&](uint8_t a, uint8_t b) { if (!a || !b || a == b) return false; const uint8_t x = with(a), y = with(b); return x && y && x != y && enemies(x, y); };
    auto meets = [&](uint8_t a, uint8_t b) { return foe(a, b) && (a >= kFar || b >= kFar); };
    for (auto& w : farLand->ways) for (auto& o : farLand->ways) if (meets(w.nation, o.nation)) { all.push_back(w.nation); break; }
    std::erase_if(farPushes, [&](auto& p) { return std::find(all.begin(), all.end(), p.by) == all.end() || !foe(p.by, farHolds[size_t(p.piece)]) || (p.over() && day - p.since > kAgain); });
    if (std::none_of(all.begin(), all.end(), [](uint8_t n) { return n >= kFar; })) return;
    // Land that lies on the squares of a chart that is awake is fought for there. Only what comes over the sea is still reckoned here.
    std::vector<uint8_t> drawn(P.size());
    if (awake()) for (int16_t k : ground->pieces) if (k >= 0) drawn[size_t(k)] = 1;
    auto marched = [&](uint8_t n, size_t k) { return drawn[k] && std::any_of(P[k].beside.begin(), P[k].beside.end(), [&](int16_t o) { const uint8_t h = farHolds[size_t(o)]; return h && (h == n || friends(n, h)); }); };
    std::erase_if(farPushes, [&](auto& p) { return marched(p.by, size_t(p.piece)); });
    auto name = [&](uint8_t n) { const int p = cabinets.power[n]; return p >= 0 ? s.The(p) : nations[n].name; };
    auto his = [&](uint8_t n, uint8_t h) { return h == n || (h && friends(n, h)) || (h && with(h) && with(n) && (with(h) == with(n) || friends(with(n), with(h)))); };
    // The armies: made when the war comes to them, and growing while it lasts, fast at first and ever slower.
    for (uint8_t n : all) if (!farHost(n)) { FarHost h; h.nation = n, h.men = h.band = wayOf(n)->men, h.calls = since() < 14 * 24 ? 0 : wayOf(n)->called; farHosts.push_back(h); }
    if (awake()) for (FarHost& h : farHosts) {                  // whoever stands on the squares is counted there
        int64_t men = 0;
        for (auto& u : units) if (u.nation == h.nation && !u.gone_() && ground->sheet(u.cell)) men += u.men;
        if (men) h.men = int32_t(std::min<int64_t>(men, 1 << 30));
    }
    if (awake()) musters();
    struct Force { int64_t whole = 0, free = 0, tons = 0, men = 0, holds = 0; const Afield::Way* way = nullptr; int strikes = 100; bool halts = false; };
    std::map<uint8_t, Force> force;
    for (FarHost& h : farHosts) if (const Afield::Way* w = std::find(all.begin(), all.end(), h.nation) != all.end() ? wayOf(h.nation) : nullptr) {
        const uint8_t n = h.nation;
        const bool counted = awake() && arrays && std::any_of(units.begin(), units.end(), [&](auto& u) { return u.nation == h.nation && !u.gone_() && ground->sheet(u.cell); });       // his men come to him by musters()
        const FarWord& word = farWord(n);
        const int called = day < word.calledTo ? word.called : 100;       // per cent
        const int come = std::min(h.calls, w->called / 8 + 1);      // within eight weeks
        if (!counted) h.men += int32_t(int64_t(come) * called / 100), h.calls -= come * std::min(called, 100) / 100;       // who is not called now can be called later
        const int64_t room = std::max<int64_t>(0, w->most - h.men);
        if (!counted) h.men += int32_t(std::min<int64_t>(room, int64_t(w->grows) * called / 100 / 52 * std::min<int64_t>(1000, room * 2000 / std::max(1, w->most)) / 1000 + h.owed / 8)), h.owed -= int32_t(h.owed / 8);
        Force f;
        f.way = w, f.strikes = day < word.strikesTo ? word.strikes : 100, f.halts = day < word.halts, f.whole = int64_t(h.men) * w->worth / 100;
        int64_t holds = 0, watch = 0;
        const bool torn = std::any_of(farHosts.begin(), farHosts.end(), [&](const FarHost& q) { return q.raid > day && foe(n, q.nation); });
        for (size_t k = 0; k < P.size(); ++k) if (farHolds[k] == n && P[k].owner != n && foe(n, P[k].owner)) holds += int64_t(P[k].people) * w->hold / 10;
        if (torn) holds = scaled(holds, kTorn);
        f.men = h.men, f.holds = holds;
        if (const int p = cabinets.power[n]; p >= 0) for (size_t q = 0; q < cabinets.nation.size(); ++q) if (const uint8_t o = cabinets.nation[q]; o && o != n && !foe(n, o) && !his(n, o) && !nations[o].fallen && s.view().near[p].has(int(q)) && s.alarm(p, int(q)) >= kFears)
            watch = std::max(watch, std::min<int64_t>(scaled(f.whole, kWatch), int64_t(s.view().side[q].day30) * kMen / 10 / 3));
        f.free = std::max<int64_t>(0, f.whole - holds * w->worth / 100 - watch);
        if (const Beyond* b = beyondOf(n)) { for (auto& q : sea.ships) if (q.nation == n && !q.gone() && q.state != navy::State::Building) f.tons += q.tons; if (!sea.book || sea.book->afar.ships.empty()) f.tons = b->tons; }
        else { int64_t out = 0; for (auto& q : sea.ships) if (q.nation == n && !q.gone()) { f.tons += q.tons / 6; if (q.squadron >= 0 && sea.squadrons[size_t(q.squadron)].station >= 0) out += q.tons; } f.tons = std::max(f.tons, out); }       // of a fleet at home a part is out there. Ours
        force[n] = f;
    }
    // Who stands together there: a friend's army helps where it can march to. Pieces that hang together, for each side; and who holds land in each lot of them.
    struct Lots { std::vector<int16_t> of; std::vector<Nations> who, whose; };      // whose: by right
    std::map<uint8_t, Lots> lots;
    auto lot = [&](uint8_t h) -> const Lots& {
        const auto [at, fresh] = lots.try_emplace(h);
        Lots& l = at->second;
        if (!fresh) return l;
        l.of.assign(P.size(), -1);
        for (size_t k = 0; k < P.size(); ++k) if (l.of[k] < 0 && his(h, farHolds[k])) {
            std::vector<size_t> open{k};
            l.of[k] = int16_t(l.who.size()), l.who.emplace_back(), l.whose.emplace_back();
            for (size_t i = 0; i < open.size(); ++i) { l.who.back().add(farHolds[open[i]]), l.whose.back().add(P[open[i]].owner); for (int16_t o : P[open[i]].beside) if (l.of[size_t(o)] < 0 && his(h, farHolds[size_t(o)])) l.of[size_t(o)] = l.of[k], open.push_back(size_t(o)); }
        }
        return l;
    };
    auto stands = [&](size_t k) { int64_t v = 0; const Lots& l = lot(farHolds[k]); for (auto& [o, f] : force) if (o == farHolds[k] || (l.of[k] >= 0 && l.who[size_t(l.of[k])].has(o))) v += f.free; return v; };
    // A front is as long as the land along it is peopled: each piece of it has its share.
    auto share = [&](size_t k) { return int64_t(2000 + std::min(9000, P[k].people / 3) + (P[k].hub ? 2000 : 0)); };
    std::map<uint8_t, int64_t> front;
    for (uint8_t n : all) { int64_t v = 0; for (size_t k = 0; k < P.size(); ++k) if (his(n, farHolds[k]) && std::any_of(P[k].beside.begin(), P[k].beside.end(), [&](int16_t o) { return foe(n, farHolds[size_t(o)]); })) v += share(k); front[n] = std::max<int64_t>(v, 12000); }
    // Warships before a coast: all that a country has, if a great harbour of its own is near; a third, if they have to come from far.
    std::map<uint8_t, std::vector<size_t>> harbours;
    auto near = [&](size_t a, size_t b, double metres) { return map::ball::dot(map::ball::at(double(P[a].lon), double(P[a].lat)), map::ball::at(double(P[b].lon), double(P[b].lat))) > std::cos(metres / map::ball::kR); };
    auto ships = [&](uint8_t n, size_t k) {
        const auto [at, fresh] = harbours.try_emplace(n);
        if (fresh) { int home = -1; for (size_t i = 0; i < P.size(); ++i) if (P[i].owner == n && farHolds[i] == n && P[i].coast) { if (P[i].hub) at->second.push_back(i); if (home < 0 || P[i].people > P[size_t(home)].people) home = int(i); } if (home >= 0) at->second.push_back(size_t(home)); }
        const auto f = force.find(n);
        // By where they are, once ships out there have names and places.
        if (f != force.end() && sea.book && !sea.book->afar.ships.empty() && f->second.tons) return std::min(f->second.tons, int64_t(sea.tonsNear(n, map::ball::at(double(P[k].lon), double(P[k].lat)), kRange)));
        return f == force.end() ? int64_t(0) : std::any_of(at->second.begin(), at->second.end(), [&](size_t i) { return near(i, k, kRange); }) ? f->second.tons : f->second.tons / 3;
    };
    auto rules = [&](uint8_t n, size_t k) { int64_t mine = 0, others = 0; for (auto& [o, f] : force) if (his(n, o)) mine += ships(o, k); else if (foe(n, o)) others += ships(o, k); return mine >= kFleet && mine * 2 > others * 3; };        // whether the sea there is his
    auto before = [&](size_t k, int weeks) {                    // what stands before an attack on it
        const uint8_t h = farHolds[k];
        const int64_t free = stands(k), part = std::min<int64_t>(kThick, share(k) * kDense / (front.count(h) ? front[h] : 12000));
        const bool cut = !P[k].beside.empty() && std::none_of(P[k].beside.begin(), P[k].beside.end(), [&](int16_t o) { return his(h, farHolds[size_t(o)]); });
        return std::max<int64_t>(2000, scaled(scaled(free, cut ? part * kCut / 1000 : part), 1000 + (cut ? 0 : std::min(kGathered, weeks * kGather))) * P[k].rough / 100 * (P[k].coast && rules(h, k) ? kGuns : 1000) / 1000);
    };
    auto mud = [&](size_t k) { const auto& w = P[k].wet; return w[0] && (w[0] <= w[1] ? month >= w[0] && month <= w[1] : month >= w[0] || month <= w[1]) ? kMud : 1000; };
    // How much of an attack arrives in each piece, thousandths: from the land where he has men by what he and his friends hold, with railways and rivers or without; from the ships on any coast, if he has them.
    std::map<uint8_t, std::vector<int16_t>> ways;
    auto stood = [&](uint8_t n, size_t k) { const Lots& l = lot(n); return l.of[k] >= 0 && l.who[size_t(l.of[k])].has(n); };        // whether he holds something there, or could march there from it
    auto way = [&](uint8_t n) -> const std::vector<int16_t>& {
        const auto [at, fresh] = ways.try_emplace(n);
        std::vector<int16_t>& out = at->second;
        if (!fresh) return out;
        std::vector<int16_t> open;
        out.assign(P.size(), 0);
        for (size_t k = 0; k < P.size(); ++k) if (his(n, P[k].owner) && stood(n, k)) out[k] = 1000, open.push_back(int16_t(k)); else if (force[n].tons >= kFleet && P[k].coast) out[k] = int16_t(1000 - kShipped), open.push_back(int16_t(k));
        for (size_t i = 0; i < open.size(); ++i) {              // few pieces, and each is set right once or twice
            const size_t k = size_t(open[i]);
            if (!his(n, farHolds[k])) continue;                 // it gets there, and no further
            for (int16_t o : P[k].beside) if (const int v = out[k] - (P[size_t(o)].line ? kRailed : kCarted); v > out[size_t(o)]) out[size_t(o)] = int16_t(v), open.push_back(o);
        }
        return out;
    };
    auto byLand = [&](uint8_t n, size_t k) { return std::any_of(P[k].beside.begin(), P[k].beside.end(), [&](int16_t o) { return stood(n, size_t(o)); }); };
    auto shipped = [&](uint8_t n, size_t k) { return n >= kFar && std::none_of(P[k].beside.begin(), P[k].beside.end(), [&](int16_t o) { const Lots& l = lot(n); return l.of[size_t(o)] >= 0 && l.whose[size_t(l.of[size_t(o)])].has(n); }); };        // no land of his own hangs together with it: his army there comes in ships
    // A war over the sea, against somebody who has a fleet himself, is waged beside the one on land, and by as many as the ships can feed.
    auto abroad_ = [&](uint8_t n, size_t k) { if (byLand(n, k)) return false; int64_t t = 0; for (auto& [o, f] : force) if (his(farHolds[k], o)) t += f.tons; return t >= kFleet; };
    auto thrust = [&](uint8_t n, size_t k, int parts) {
        const Force& f = force[n];
        int64_t v = scaled(f.free, kStrikes) * f.strikes / 100 / std::max(1, parts);
        if (shipped(n, k)) v = std::min(v, f.tons / kFed * f.way->worth / 100 / std::max(1, parts));
        return scaled(scaled(v * f.way->strikes / 100, way(n)[k]), mud(k));
    };
    for (uint8_t n : all) {
        const Force& f = force[n];
        if (f.halts) {                                          // they stop where they stand, and what they had half taken is the enemy's again
            for (auto& p : farPushes) if (p.by == n && !p.over()) {
                const size_t k = size_t(p.piece);
                if (p.town) say(Event::Note, n, -1, 1, name(n) + " gives up " + P[k].town).other = farHolds[k];
                p.done = FarPush::kOver, p.since = day;
            }
            continue;
        }
        int mine = 0, sails = 0;
        for (auto& p : farPushes) if (p.by == n && !p.over()) ++(abroad_(n, size_t(p.piece)) ? sails : mine);
        const int most = std::clamp(int(f.free * f.way->strikes / 100 / (kEach * 1000)) + (f.free >= 25000), 0, 2);
        const int fleets = f.tons >= kFleet && f.free >= 25000 ? 2 : 0;
        if (mine >= most && sails >= fleets) continue;
        // Where to: beside what he or a friend holds, or a coast, if he has the sea.
        int best = -1, top = 0;
        std::vector<uint8_t> goal(P.size());
        for (uint8_t h : all) if (meets(n, h)) for (int k : farWithin(n, h)) if (!marched(n, size_t(k))) goal[size_t(k)] = 1;
        for (size_t k = 0; k < P.size(); ++k) if (const uint8_t h = farHolds[k]; goal[k] && h && meets(n, h) && std::none_of(farPushes.begin(), farPushes.end(), [&](auto& p) { return size_t(p.piece) == k && (p.by == n || !p.over()); })) {
            const bool beside = byLand(n, k), sea_ = abroad_(n, k);
            if (sea_ ? sails >= fleets : mine >= most) continue;
            const bool over = !beside && P[k].coast && f.tons >= kFleet && rules(n, k);
            if (!beside && !over) continue;
            if (!his(n, P[k].owner) && (f.holds + int64_t(P[k].people) * f.way->hold / 10) * 1000 > f.men * kBurden) continue;          // it could not be held down
            // What his staff reckons with, and it may be wrong: about the enemy, about the way there, and about who will come to help.
            const int64_t odds = thrust(n, k, sea_ ? fleets : most) * (1000 - kFog + int(unit(int(k) + n * 512, 611, day / 28) * 2 * kFog)) / before(k, 0);
            if (odds < kLeast) continue;
            const int v = 100 + (P[k].hub ? 150 : 0) + std::min(200, P[k].people / 100) + int(std::min<int64_t>(200, odds / 10)) + way(n)[k] / 5 - (over && !sea_ ? 260 : 0) + (P[k].oil && f.way->store ? 300 : 0) + int(unit(int(k), 610, day) * 60);
            if (v > top) top = v, best = int(k);
        }
        if (best < 0) continue;
        farPushes.push_back({int16_t(best), n, false, day, 0});
        say(Event::Note, n, -1, 0, name(n) + " attacks towards " + (P[size_t(best)].town.empty() ? P[size_t(best)].name : P[size_t(best)].town)).other = farHolds[size_t(best)];
    }
    auto lose = [&](uint8_t who, int64_t worth) { for (FarHost& q : farHosts) if (q.nation == who) { const auto n = int32_t(std::min<int64_t>(q.men / 5, worth * 100 / std::max<int>(1, force[who].way ? force[who].way->worth : 100))); q.men -= n, q.lost += n, q.owed += n; } };
    // The week's fighting.
    std::vector<size_t> fell;
    for (auto& p : farPushes) if (!p.over()) {
        const size_t k = size_t(p.piece);
        const uint8_t h = farHolds[k];
        int same = 0;
        for (auto& q : farPushes) same += q.by == p.by && !q.over() && abroad_(q.by, size_t(q.piece)) == abroad_(p.by, k);
        const int64_t mine = thrust(p.by, k, same), them = before(k, (day - p.since) / 7), odds = mine * 1000 / them;
        const int64_t need = std::clamp<int64_t>(int64_t(P[k].people) * 1000 / 15000, 300, 1500);
        p.done += int32_t(std::clamp<int64_t>((odds - 1000) * kPace / 1000 * 1000 / need, -90, 190));
        // Of who attacks, and of who defends by the odds, killed, wounded and taken. Of the ill nothing is said. Ours
        lose(p.by, std::min(them, mine * 2) * 7 / 1000);
        const int64_t own = std::min(mine, them * 3) * 9 / 1000, whole = std::max<int64_t>(1, stands(k));
        const Lots& l = lot(h);
        for (auto& [o, f] : force) if (o == h || l.who[size_t(l.of[k])].has(o)) lose(o, own * f.free / whole);
        const std::string& town = P[k].town;
        if (!p.town && p.done >= 500 && p.done < 1000 && !town.empty()) p.town = true, say(Event::Note, p.by, -1, 1, name(p.by) + " takes " + town).other = h;
        if (p.done >= 1000) fell.push_back(k);
        else if (p.done <= -120 || (p.town && p.done < 300) || (!p.town && day - p.since > 200)) {      // beaten back
            say(Event::Note, h, -1, 1, town.empty() || !p.town ? name(p.by) + "'s attack on " + (town.empty() ? P[k].name : town) + " is beaten off" : "The troops of " + name(P[k].owner == h ? h : farHolds[k]) + " are back in " + town).other = p.by;
            p.done = FarPush::kOver, p.since = day;
        } else if (p.town && day - p.since > 300) say(Event::Note, p.by, -1, 1, name(p.by) + " gives up " + town).other = h, p.done = FarPush::kOver, p.since = day;       // it cost more to hold than it was worth
    }
    for (size_t k : fell) {
        const auto at = std::find_if(farPushes.begin(), farPushes.end(), [&](auto& p) { return size_t(p.piece) == k && p.done >= 1000; });
        const uint8_t by = at->by, from = farHolds[k];
        const bool back = his(by, P[k].owner);
        farHolds[k] = back ? P[k].owner : by;
        if (drawn[k]) spread(int(k), from);
        for (FarHost& q : farHosts) if (q.nation == by) q.took = day;
        say(Event::Note, by, -1, at->town ? 0 : 1, name(by) + (back ? " takes back " : at->town ? " holds all of " : " takes ") + (at->town || P[k].town.empty() ? P[k].name : P[k].town)).other = from;
    }
    std::erase_if(farPushes, [&](auto& p) { return p.done >= 1000; });
    // Behind the front: when partisans have become many, they strike all along the railways at once.
    for (FarHost& h : farHosts) if (force.count(h.nation) && force[h.nation].way->bands) {
        std::map<uint8_t, int64_t> under;                       // people of his side's land, by who has taken it
        for (size_t k = 0; k < P.size(); ++k) if (his(h.nation, P[k].owner) && foe(h.nation, farHolds[k])) under[farHolds[k]] += P[k].people;
        for (auto& [o, people] : under) {
            if (h.raid > day) { lose(h.nation, force[h.nation].whole * 14 / 1000), lose(o, std::min(force[h.nation].whole * 6 / 1000, force[o].whole * 4 / 1000)); continue; }
            if (int64_t(h.men) < people * kBand || int64_t(h.men) * 10 < int64_t(h.band) * 13 || day - h.raid < kRest * 7 || !farHost(o) || day - farHost(o)->took < kStill) continue;
            h.raid = day + kRaid * 7, h.band = h.men;
            say(Event::Note, h.nation, -1, 1, name(h.nation) + "'s partisans strike at once along " + name(o) + "'s railways and mines, hundreds of miles behind the front").other = o;
        }
    }
    // Once a month, how it stands.
    // Of China all its generals together, told once.
    auto general = [&](uint8_t n) { const Beyond* b = beyondOf(n); return b && (b->kind == "warlord" || b->kind == "rebel"); };
    if (calendar::dateOf(day - 7).month != month) for (uint8_t n : all) if (n >= kFar && (!general(n) || std::none_of(all.begin(), all.end(), [&](uint8_t o) { return !general(o) && o >= kFar && his(n, o); }))) {
        int64_t whole = 0, gone = 0;
        uint8_t by = 0;
        bool lands = false;                                     // whether they are generals of his: their land lies beside his own
        for (auto& p : P) if (!general(n) && p.owner == n) for (int16_t o : p.beside) lands |= general(P[size_t(o)].owner) && his(n, P[size_t(o)].owner);
        for (size_t k = 0; k < P.size(); ++k) if (P[k].owner == n || (lands && general(P[k].owner) && his(n, P[k].owner))) { whole += P[k].people; if (foe(n, farHolds[k])) gone += P[k].people, by = farHolds[k]; }
        if (gone * 100 < whole || !by) continue;
        std::vector<std::string> at;
        for (auto& p : farPushes) if (const campaign::Piece& q = P[size_t(p.piece)]; !p.over() && his(by, p.by) && (q.owner == n || (lands && general(q.owner)))) at.push_back(q.town.empty() ? q.name : q.town);
        std::string where;
        for (size_t i = 0; i < at.size(); ++i) where += (!i ? "; fighting for " : i + 1 == at.size() ? " and " : ", ") + at[i];
        const int p = cabinets.power[n];
        say(Event::Note, n, -1, 0, "The war in " + (p >= 0 ? s.the(p) : nations[n].name) + ": " + std::to_string((gone + 500) / 1000) + " of " + std::to_string((whole + 500) / 1000) + " million people live under " + name(by) + (where.empty() ? "; the front stands still" : where)).other = by;
    }
}

// For tests and pictures, WW2_AFIELD: so many weeks of it before the war begins, on the first day; in 1936 as if Japan had gone to war with China on the day it did.
void Campaign::farAhead(int weeks) {
    if (!farLand) return;
    const int was = hour;
    auto id = [&](const char* s) { for (auto& b : *afar) if (b.id == s) return b.nation; return uint8_t(0); };
    const uint8_t jp = id("JP"), cn = id("CN");
    if (jp && cn && !enemies(jp, cn)) {
        std::vector<uint8_t> one{cn};
        for (auto& b : *afar) if (b.nation && farLand->realm[b.nation]) for (auto& p : farLand->pieces) if (p.owner == b.nation && p.key.compare(0, 4, "CHN-") == 0 && b.id != "MCK" && b.id != "JP" && b.id != "TIB" && b.id != "SIK") { if (b.nation != cn) one.push_back(b.nation); break; }
        for (uint8_t a : one) { nations[jp].foes.add(a), nations[a].foes.add(jp); for (uint8_t b : one) if (a != b) nations[a].friends.add(b); }
        hour = calendar::dayOf(1937, 7, 9) * 24;
    }
    for (int w = 0; w < weeks; ++w) hour += 7 * 24, farWar();
    for (auto& p : farPushes) p.since -= (hour - was) / 24;
    for (auto& h : farHosts) h.raid -= (hour - was) / 24, h.took -= (hour - was) / 24;
    hour = was;
}
}  // namespace campaign
