// The staffs of regiments, brigades and divisions. A staff knows its own troops and what they have reported of the
// enemy, plus what intelligence told it to expect; it never looks at the true state. When there is something to decide
// it draws up several plans, throws out the poor ones by rule of thumb, and plays the rest through on its own map with
// the ordinary rules of battle, as the staffs of the time did with a Kriegsspiel. One game takes it one minute, so the
// work is spread over the clock and the result does not depend on the speed of the machine.
#include "sim.hpp"
#include "staff.hpp"
#include <cmath>
#include <cstring>

namespace sim {
namespace {
constexpr int kKept = 6;
constexpr int kThink = 25, kPrepare = 60;                      // minutes a staff takes to make up its mind; for its first plan
constexpr int kRear = 30;                                       // minutes a rearguard stays when a line is given up. Ours
constexpr int kHasty = 12, kWord = 15;                          // the head of a column needs so long to see what it has met, and to pass the word
constexpr int kLead = 40;                                       // minutes the forward detachment has before the others set out. Ours
constexpr float kBound = 2500;                                  // metres: so far one goes on in one attack, at the pace of an attack; and so near one comes marching before it is one. Ours
constexpr float kMeet = 900;                                    // metres: an attack goes at somebody who is believed so near to its objective; else it is a march. Ours
constexpr int kWork = 1800;                                     // companies looked after on the staffs' maps in one minute

}  // namespace

// ---- What the staff's map shows ---------------------------------------------------------------------------------
// With whom it is at war here a staff knows before it has recognised anybody: the army with most companies on the other side.
const char* Battle::against(Side side) const {
    std::vector<std::pair<const char*, int>> armies;
    for (const Company& c : companies) if (c.side != side && c.state != State::Gone) {
        const char* n = types[c.type].nation;
        auto at = std::find_if(armies.begin(), armies.end(), [&](auto& a) { return !std::strcmp(a.first, n); });
        if (at == armies.end()) armies.push_back({n, 1}); else ++at->second;
    }
    const std::pair<const char*, int>* most = nullptr;
    for (auto& a : armies) if (!most || a.second > most->second || (a.second == most->second && std::strcmp(a.first, most->first) < 0)) most = &a;
    return most ? most->first : "";
}

std::vector<Battle::Spot> Battle::picture(const Headquarters& h) const {
    std::vector<Spot> out;
    std::vector<char> vague;                                    // for each: nobody has recognised him
    int plain = -1;                                             // an unidentified enemy is taken for his ordinary infantry
    for (const Guess& g : h.guesses) if (plain < 0 || !g.dropped) plain = plain < 0 ? g.type : plain;
    // Of which country he is one knows from those already recognised.
    const char* nation = against(h.side);
    uint32_t who = UINT32_MAX;
    for (int j : work_.known) if (const Company& c = companies[size_t(j)]; c.side != h.side && c.knownTick >= 0 && c.knownAs >= 0 && c.id < who) who = c.id, nation = types[c.knownAs].nation;
    if (who == UINT32_MAX && plain >= 0) nation = types[plain].nation;
    auto usual = [&](Usual what, const char* other) { const int t = usualType(nation, what); return t >= 0 ? t : typeByName(other); };
    if (plain < 0) plain = usual(Usual::Rifle, "German rifle company");
    // By number and not as they were found: sums of floats depend on the order, and a battle that was loaded finds them in another.
    std::vector<int> all = work_.known;
    std::sort(all.begin(), all.end(), [&](int a, int b) { return companies[size_t(a)].id < companies[size_t(b)].id; });
    for (int j : all) {
        const Company& c = companies[size_t(j)];
        if (c.side == h.side || c.knownTick < 0) continue;
        const int type = c.knownAs >= 0 ? c.knownAs : plain;
        const Branch b = types[type].branch;
        const bool hard = b == Branch::Tank || b == Branch::ArmouredCar || b == Branch::Tankette || b == Branch::Train;
        // As many as were seen: a dozen men in a guardhouse are not a company, nor is what is left of one.
        const float size = c.knownAs >= 0 && c.knownSize ? float(c.knownSize) / 10 : 0.9f;
        out.push_back({float(c.knownX) / 10, float(c.knownY) / 10, worthOf(type, 0.95f * size, 850), type, h.mission == Mission::Attack && !hard ? 500 : 0, hard, c.knownAs >= 0 ? c.knownWorks : 0, size}), vague.push_back(c.knownAs < 0);
    }
    for (const Guess& g : h.guesses) if (!g.dropped) {
        const Branch b = types[g.type].branch;
        out.push_back({float(g.x), float(g.y), worthOf(g.type, 1, 1000), g.type, g.dug, b == Branch::Tank || b == Branch::ArmouredCar || b == Branch::Tankette});
    }
    // Of whom nobody could say who he is there may be several reports: those from within 350 m of one another are taken for one company and not for one each.
    vague.resize(out.size(), 0);                                // what intelligence told us to expect is no report
    std::vector<int> alike(out.size(), 0);
    for (size_t a = 0; a < out.size(); ++a) if (vague[a]) for (size_t b = 0; b < out.size(); ++b) alike[a] += vague[b] && std::hypot(out[a].x - out[b].x, out[a].y - out[b].y) < 350;
    for (size_t a = 0; a < out.size(); ++a) if (alike[a] > 1) out[a].weight /= float(alike[a]), out[a].size /= float(alike[a]);
    // What has been reported is never all of it. Behind every four companies stands a battery, out of sight, and where he
    // attacks another company is coming up behind every three. Shares from our own division; the places are guesses.
    float ex = 0, ey = 0, guns = 0, others = 0;
    for (const Spot& s : out) if (types[s.type].branch == Branch::Artillery) ++guns; else ex += s.x, ey += s.y, ++others;
    if (others >= 3) {
        ex /= others, ey /= others;
        const float dx = ex - float(h.goalX), dy = ey - float(h.goalY), l = std::hypot(dx, dy) + 1, deep = h.mission == Mission::Hold ? 4000.0f : 1500.0f;
        const float side = h.mission == Mission::Hold ? 1.0f : -1.0f;       // away from the goal if he is the one coming
        const int battery = usual(Usual::Gun, "105 mm battery");
        for (int k = 0; k < int(others / 4 - guns + 0.5f); ++k) out.push_back({ex + side * dx / l * deep - dy / l * float(k * 400), ey + side * dy / l * deep + dx / l * float(k * 400), worthOf(battery, 1, 900), battery, 300, false});
        if (h.mission == Mission::Hold) for (int k = 0; k < int(others / 3); ++k) out.push_back({ex + dx / l * 1200 - dy / l * float(k * 350 - 500), ey + dy / l * 1200 + dx / l * float(k * 350 - 500), worthOf(plain, 1, 1000), plain, 0, false});
    }
    // In an order that does not depend on the list of companies.
    std::sort(out.begin(), out.end(), [](const Spot& a, const Spot& b) { return a.x != b.x ? a.x < b.x : a.y != b.y ? a.y < b.y : a.type < b.type; });
    return out;
}

Battle Battle::believed(Side side) const {
    Battle b;
    b.ground = ground, b.companies = companies, b.battalions = battalions, b.rail = rail, b.weather = weather, b.smokes = smokes;
    if (!bunkers.empty()) {                                     // the works are on his map; of those in which the enemy sits he knows what has been seen of the enemy
        const std::vector<Bunker> all = bunkersAs(side);
        for (size_t k = 0; k < all.size(); ++k) if (bunkers[k].holder < 0 || all[k].holder >= 0) b.bunkers.push_back(all[k]);
    }
    b.bridges = bridgesAs(side), b.span();                      // on a ground of its own from here on, if it knows less than there is
    b.tick = tick, b.begins = begins, b.seed = seed, b.without = without, b.beats = 1;                          // map games are played in whole minutes
    for (const FireTask& f : fires) if (f.side == side) b.fires.push_back(f);
    for (const Strike& s : strikes) if (s.side == side && s.tick >= tick) b.strikes.push_back(s);
    for (const Outside& g : outside) if (g.side == side) b.outside.push_back(g);       // of the enemy's ships a staff knows nothing
    // The enemy's own list goes; what is known of him comes back in as strangers.
    Headquarters any;
    any.side = side;
    for (const Headquarters& h : headquarters) if (h.side == side) { if (any.guesses.empty()) any = h; else any.guesses.insert(any.guesses.end(), h.guesses.begin(), h.guesses.end()); }
    for (Battalion& n : b.battalions) n.hq = -1;
    for (Battalion& n : b.battalions) if (n.side != side) n.companies.clear(), n.plan.clear(), n.triggers.clear(), n.task = -1;
    for (Company& c : b.companies) if (c.side != side) {
        Company empty;
        empty.id = c.id, empty.side = c.side, empty.battalion = -1, empty.type = 0, empty.state = State::Gone, empty.updated = tick;
        c = empty;
    }
    Battalion strangers;
    strangers.name = "enemy", strangers.side = side == Side::Germany ? Side::Poland : Side::Germany;
    b.battalions.push_back(strangers);
    const int n = int(b.battalions.size()) - 1;
    uint32_t id = 1u << 20;
    for (const Spot& s : picture(any)) {
        const int i = b.add(types[s.type].name, {}, n, int32_t(s.x), int32_t(s.y), 550, s.dug);
        Company& c = b.companies[size_t(i)];
        c.id = id++, c.men = int16_t(std::max(4.0f, float(c.men) * s.size)), c.updated = tick;
        if (s.works) shelter(c, s.works), c.knownWorks = c.works;
        c.knownX = c.x, c.knownY = c.y, c.knownTick = tick, c.knownAs = c.type;
    }
    if (!b.battalions[size_t(n)].companies.empty()) {
        // They look towards us, from wherever they come, and gather three kilometres behind the first of them.
        int64_t us[3] = {}, them[3] = {};
        for (const Company& c : b.companies) if (!c.gone()) { int64_t* q = c.side == side ? us : them; q[0] += c.x / 10, q[1] += c.y / 10, ++q[2]; }
        Battalion& e = b.battalions[size_t(n)];
        const float dx = us[2] ? float(us[0] / us[2] - them[0] / them[2]) : -1, dy = us[2] ? float(us[1] / us[2] - them[1] / them[2]) : 0, l = std::hypot(dx, dy) + 1;
        e.faceX = int32_t(dx / l * 1000), e.faceY = int32_t(dy / l * 1000);
        for (int i : e.companies) b.companies[size_t(i)].faceX = e.faceX, b.companies[size_t(i)].faceY = e.faceY;
        const Company& c = b.companies[size_t(e.companies[0])];
        e.rallyX = c.x / 10 - e.faceX * 3, e.rallyY = c.y / 10 - e.faceY * 3;
    }
    return b;
}

int Battle::lay(const Headquarters& h, int index, const Option& plan, int game) {
    seed = seed * 1000003 + uint64_t(since()) * 31 + uint64_t(index * 64 + game);      // the same luck for every plan
    int until = tick + 120;
    for (size_t k = 0; k < plan.tasks.size(); ++k) {
        auto& [n, t] = plan.tasks[k];
        Battalion& b = battalions[size_t(n)];
        bool first = true;
        for (size_t q = 0; q < k; ++q) first &= plan.tasks[q].first != n;
        if (first) b.plan.resize(size_t(std::max(0, std::min(b.task + 1, int(b.plan.size())))));
        b.plan.push_back(t);
        if (t.mission == Mission::Attack) until = std::max(until, std::min(t.end, t.start + 90));
    }
    fires.insert(fires.end(), plan.fires.begin(), plan.fires.end());
    if (h.mission == Mission::Hold) {                           // he is coming for the goal: that is what we must expect
        Battalion rest = std::move(battalions.back());
        battalions.pop_back();
        const std::vector<int> all = rest.companies;
        for (size_t from = 0; from < all.size(); from += 4) {
            Battalion n = rest;
            n.companies.assign(all.begin() + long(from), all.begin() + long(std::min(all.size(), from + 4)));
            int64_t x = 0, y = 0;
            for (int i : n.companies) x += companies[size_t(i)].x / 10, y += companies[size_t(i)].y / 10;
            x /= int64_t(n.companies.size()), y /= int64_t(n.companies.size());
            for (int i : n.companies) companies[size_t(i)].battalion = int(battalions.size());
            n.plan = {{tick, Mission::Attack, h.goalX, h.goalY, int32_t(x), int32_t(y), 1200, tick + 240}}, n.delay = 5;
            n.rallyX = int32_t(x), n.rallyY = int32_t(y);
            battalions.push_back(n);
        }
    }
    return std::min(until, tick + 240);
}

int Battle::toil() const {
    int shots = 0;
    for (int i : work_.active) shots += companies[size_t(i)].fired;
    return 5 + inContact() / 5 + 2 * shots;
}

float Battle::judge(int index, const Option& plan, int games) const {
    const Headquarters& h = headquarters[size_t(index)];
    const Battle base = believed(h.side);
    float sum = 0;
    for (int g = 0; g < games; ++g) {
        Battle b = base;
        const int until = b.lay(h, index, plan, g);
        const Battle before = b;
        while (b.tick < until) b.step();
        sum += b.worth(h, before);
    }
    return sum / float(std::max(1, games));
}

// As much of the games as fits into one minute. It is counted in companies looked after, not in time, so that every
// machine does the same; staffs that sit at the same time share it.
void Battle::weigh(int index) {
    Headquarters& h = headquarters[size_t(index)];
    Study& s = h.study;
    int sitting = 0;
    for (const Headquarters& o : headquarters) sitting += o.step == Headquarters::Weighing;
    for (int work = kWork / std::max(1, sitting); work > 0;) {
        if (!s.map) {
            s.option = -1;
            // Every plan once; and as long as there is time all twice, the best three four times, the best two eight times:
            // one game says little, and the plan that was only lucky must not win.
            std::stable_sort(h.options.begin(), h.options.end(), [](const Option& a, const Option& b) { return a.score - a.price > b.score - b.price; });
            static constexpr std::pair<size_t, int> rounds[] = {{99, 1}, {99, 2}, {3, 4}, {2, 8}};
            for (auto [best, games] : rounds) {
                if (games > 1 && tick >= s.due) break;
                for (size_t k = 0; k < std::min(best, h.options.size()); ++k) if (h.options[k].games < games && s.option < 0) s.option = int(k);
                if (s.option >= 0) break;
            }
            if (s.option < 0) { h.study = {}; return; }
            s.map = std::make_shared<Battle>(*s.base);
            s.until = s.map->lay(h, index, h.options[size_t(s.option)], h.options[size_t(s.option)].games);
            s.before = std::make_shared<Battle>(*s.map), work -= 300;
        }
        if (s.map.use_count() > 1) s.map = std::make_shared<Battle>(*s.map);    // a copy of this battle looks at the same map
        // The first time through a plan every view and way is new, and costs more.
        int played = 0;
        for (const Option& o : h.options) played += o.games;
        const int dear = h.options[size_t(s.option)].games ? 1 : played ? 2 : 5;
        while (work > 0 && s.map->tick < s.until) s.map->step(), work -= s.map->toil() * dear;
        if (s.map->tick < s.until) return;
        Option& o = h.options[size_t(s.option)];
        o.score = (o.score * float(o.games) + s.map->worth(h, *s.before)) / float(o.games + 1), ++o.games;
        s.map.reset(), s.before.reset();
    }
}

// How things stand compared with before, for a headquarters with this mission. A man counts 1, a vehicle 12; the goal
// is worth a battalion. These weights are ours: they are what makes a commander bold or careful.
float Battle::worth(const Headquarters& h, const Battle& before) const {
    float own = 0, his = 0;
    std::vector<float> near[2], was[2];
    auto away = [&](const Company& c) { float dx = float(c.x) / 10 - float(h.goalX), dy = float(c.y) / 10 - float(h.goalY); return std::sqrt(dx * dx + dy * dy); };
    int there[2] = {};
    for (size_t i = 0; i < companies.size(); ++i) {
        const Company &c = companies[i], &o = before.companies[i];
        const bool mine = c.side == h.side;
        float lost = float(o.men - c.men);
        for (int k = 0; k < kKinds; ++k) lost += 7.0f * float(c.broken[k] - o.broken[k]) + 14.0f * float(c.wrecked[k] - o.wrecked[k]);
        const CompanyType& t = types[c.type];
        if (t.branch == Branch::Artillery) lost += 25.0f * float(o.arms[0] - c.arms[0]);
        (mine ? own : his) += lost;
        if (t.branch == Branch::Artillery || t.branch == Branch::Train) continue;
        if (!o.gone()) was[!mine].push_back(away(o));
        if (c.gone() || c.state == State::Routed || c.state == State::Withdrawing) continue;
        near[!mine].push_back(away(c)), there[!mine] += near[!mine].back() < 600;
    }
    const int him = h.mission == Mission::Attack ? 0 : 1;       // whoever is trying to get to the goal
    auto lead = [](std::vector<float>& v) {                     // of his six foremost companies
        std::sort(v.begin(), v.end());
        float s = 0;
        for (size_t k = 0; k < 6; ++k) s += k < v.size() ? v[k] : 12000;
        return s / 6;
    };
    const float d0 = std::max(400.0f, lead(was[him])), gained = std::clamp((d0 - lead(near[him])) / d0, -1.0f, 1.0f);
    const bool taken = there[him] >= 3 && there[!him] == 0;
    const float ground = 500 * gained + 500 * float(taken);
    return h.mission == Mission::Attack ? ground + 0.8f * his - 0.9f * own : 0.8f * his - 0.9f * own - ground;
}

// ---- Drawing up plans -------------------------------------------------------------------------------------------
void Battle::attackOptions(int index, const std::vector<int>& stay) {
    Headquarters& h = headquarters[size_t(index)];
    h.options.clear();
    std::vector<int> tanks, men;
    struct Place { int battalion; float x, y, pace; };
    std::vector<Place> stand;                                   // where they are now, and metres a minute on the way up
    float cx = 0, cy = 0;
    for (int n : h.battalions) {
        const Battalion& b = battalions[size_t(n)];
        int fit = 0, x = 0, y = 0;
        if (b.held || !plans(n) || std::find(stay.begin(), stay.end(), n) != stay.end()) continue;
        for (int i : b.companies) {
            const Company& c = companies[size_t(i)];
            if (effective(c) && c.cohesion > 640 && share(c) > 0.4f && c.fatigue < 500) ++fit, x += c.x / 10, y += c.y / 10;
        }
        const Branch k = branchOf(*this, b);
        if (fit < std::min(2, int(b.companies.size())) || !fit || !(k == Branch::Tank || foot(k))) continue;      // a company sent by itself is its own battalion
        (k == Branch::Tank ? tanks : men).push_back(n), stand.push_back({n, float(x) / float(fit), float(y) / float(fit), k == Branch::Tank ? 140.0f : 75.0f});
        cx += float(x) / float(fit), cy += float(y) / float(fit);
    }
    // From the march: a division that runs into the enemy without having been given the time to prepare attacks with those who
    // are in front, a regiment and the first tanks, before he has settled. The rest come up meanwhile, for the attack that is planned.
    const bool hasty = !h.rounds && !h.plays && !h.asks && h.start - tick < 100;
    if (hasty && stand.size() > 2) {
        auto away = [&](const Place& p) { return std::hypot(p.x - float(h.goalX), p.y - float(h.goalY)); };
        std::stable_sort(stand.begin(), stand.end(), [&](const Place& p, const Place& q) { return away(p) < away(q); });
        const float first = away(stand[0]);
        size_t keep = 1;
        while (keep < stand.size() && keep < 4 && away(stand[keep]) < first + 2500) ++keep;
        stand.resize(keep), cx = cy = 0;
        for (const Place& p : stand) cx += p.x, cy += p.y;
        auto behind = [&](int n) { return std::none_of(stand.begin(), stand.end(), [&](const Place& p) { return p.battalion == n; }); };
        std::erase_if(tanks, behind), std::erase_if(men, behind);
    }
    const int able = int(tanks.size() + men.size());
    if (!able) return;
    cx /= float(able), cy /= float(able);
    const std::vector<Spot> enemy = picture(h);
    // Whom somebody has reported, and whom the orders say to expect: only they are worth an attack. The batteries and second lines the staff adds to its
    // picture by rule are to be reckoned with, and nobody marches out to storm a guess of his own.
    std::vector<std::pair<float, float>> real;
    for (int j : work_.known) if (const Company& c = companies[size_t(j)]; c.side != h.side && c.knownTick >= 0) real.push_back({float(c.knownX) / 10, float(c.knownY) / 10});
    for (const Guess& g : h.guesses) if (!g.dropped) real.push_back({float(g.x), float(g.y)});
    std::sort(real.begin(), real.end());
    auto held = [&](float x, float y) { return std::any_of(real.begin(), real.end(), [&](auto& e) { return std::hypot(e.first - x, e.second - y) < kMeet; }); };
    // What a place is worth beside whoever sits there: a way over the water or the bank, houses, a height that looks down on the land around it. Ours.
    auto matters = [&](float x, float y) {
        float v = 0;
        for (auto [wx, wy] : ground.ways()) if (std::hypot(float(wx) - x, float(wy) - y) < 500) { v += 60; break; }
        int houses = 0, sum = 0, n = 0;
        for (int k = 0; k < 9; ++k) houses += ground.coverAt(int32_t(x) + (k % 3 - 1) * 150, int32_t(y) + (k / 3 - 1) * 150) == Buildings;
        auto up = [&](float px, float py) { const int gx = int(px) / ground.cell, gy = int(py) / ground.cell; if (px < 0 || py < 0 || !ground.inside(gx, gy)) return false; sum += ground.height[ground.at(gx, gy)], ++n; return true; };
        if (houses >= 2) v += 50;
        if (up(x, y)) { const int here = sum; sum = n = 0; for (int k = 0; k < 8; ++k) up(x + 900 * std::cos(float(k) * 0.7854f), y + 900 * std::sin(float(k) * 0.7854f)); if (n && here - sum / n > 100) v += 50; }      // ten metres
        return v;
    };
    float ux = float(h.goalX) - cx, uy = float(h.goalY) - cy, len = std::hypot(ux, uy) + 1;
    ux /= len, uy /= len;

    // Where the way to the goal meets the enemy, straight on and to both sides.
    struct Axis { float x, y, fromX, fromY; const char* name; bool round; float way = 1; };      // way: how much longer it is than the straight line; -1: there is none
    std::vector<Axis> axes;
    auto form = [&](Axis& x, float dx, float dy) {
        // Form up as near as one can without being seen from what we know of, and not beside one of them behind a hedge.
        const float l = std::hypot(dx, dy) + 1;
        for (float back = 1300; ; back += 400) {
            x.fromX = x.x - dx / l * back, x.fromY = x.y - dy / l * back;
            bool seen = false;
            for (const Spot& e : enemy) seen = seen || std::hypot(e.x - x.fromX, e.y - x.fromY) < 1000 || (std::hypot(e.x - x.fromX, e.y - x.fromY) < 2200 && ground.view(int32_t(e.x), int32_t(e.y), int32_t(x.fromX), int32_t(x.fromY)) > 0);
            if (!seen || back > 3000) break;
        }
        // Water between: then one forms up on the way that leads there, thirteen hundred metres before it, and not on the wrong bank.
        std::vector<int32_t> way;
        x.way = 1;
        const auto length = [&](float fx, float fy) {
            float m = 0, px = fx, py = fy;
            if (!ground.path(int32_t(fx), int32_t(fy), int32_t(x.x), int32_t(x.y), Mover::Men, way)) return -1.0f;
            for (size_t q = way.size(); q >= 2; q -= 2) m += std::hypot(float(way[q - 2]) - px, float(way[q - 1]) - py), px = float(way[q - 2]), py = float(way[q - 1]);
            return m;
        };
        const float line = std::hypot(x.x - x.fromX, x.y - x.fromY), walk = length(x.fromX, x.fromY);
        if (walk >= 0 && walk < 1.6f * line + 400) return;
        const float whole = length(cx, cy);
        if (whole < 0) { x.way = -1; return; }                  // nobody comes there on foot
        x.way = std::max(1.0f, whole / (std::hypot(x.x - cx, x.y - cy) + 1));
        float left = whole, px = cx, py = cy;
        for (size_t q = way.size(); q >= 2 && left > 1300; q -= 2) left -= std::hypot(float(way[q - 2]) - px, float(way[q - 1]) - py), px = float(way[q - 2]), py = float(way[q - 1]);
        x.fromX = px, x.fromY = py;
    };
    const float sides[] = {0, -1300, 1300, -2600, 2600};
    const char* names[] = {"straight on", "on the right", "on the left", "wide right", "wide left"};
    for (int k = 0; k < 5; ++k) {
        const float s = sides[k];
        float along = len + 100, best = along;
        for (const Spot& e : enemy) {
            const float ex = e.x - cx, ey = e.y - cy, a = ex * ux + ey * uy, off = -ex * uy + ey * ux;
            if (std::fabs(off - s * std::clamp((len - a) / 1500, 0.0f, 1.0f)) < 750 && a > 300 && a < best) best = a;
        }
        if (best > len) continue;                               // nobody on this way: that is a march, and follow() does it
        along = std::min(best + 150, len);
        const float bend = s * std::clamp((len - along) / 1500, 0.0f, 1.0f);
        if (k && std::fabs(bend) < 600) continue;               // so near the goal that it is the same place
        Axis x{cx + ux * along - uy * bend, cy + uy * along + ux * bend, 0, 0, names[k], false};
        if (!held(x.x, x.y)) {                                  // beside the way: at him, and not past him
            float near = 1e9f;
            for (auto [ex, ey] : real) if (const float d = std::hypot(ex - x.x, ey - x.y); d < near) near = d, x.x = ex, x.y = ey;
            if (near > 2 * kMeet) continue;
        }
        form(x, x.x - cx + uy * bend * 0.5f, x.y - cy - ux * bend * 0.5f);
        if (x.way > 0) axes.push_back(x);
    }
    // And wherever else he has been seen near the front, first where it matters: a village, a crossing, a height, his guns.
    {
        struct Mark { float worth, x, y; };
        std::vector<Mark> marks;
        float first = 1e9f;
        for (auto [ex, ey] : real) if (const float a = (ex - cx) * ux + (ey - cy) * uy; a > -500) first = std::min(first, a);
        for (auto [ex, ey] : real) {
            const float a = (ex - cx) * ux + (ey - cy) * uy, off = std::fabs((ey - cy) * ux - (ex - cx) * uy);
            if (a < -500 || a > std::min(first + 2500, len + 1500) || off > 4500) continue;
            float worth = matters(ex, ey) - (a - first) / 25 - off / 60;
            for (const Spot& e : enemy) if (types[e.type].branch == Branch::Artillery && std::hypot(e.x - ex, e.y - ey) < 200) { worth += 80; break; }
            marks.push_back({worth, ex, ey});
        }
        std::stable_sort(marks.begin(), marks.end(), [](const Mark& a, const Mark& b) { return a.worth > b.worth; });
        int more = 0;
        for (const Mark& m : marks) {
            if (more >= 4) break;
            if (std::any_of(axes.begin(), axes.end(), [&](const Axis& a) { return std::hypot(a.x - m.x, a.y - m.y) < kMeet; })) continue;
            const Cover c = ground.coverAt(int32_t(m.x), int32_t(m.y));
            Axis x{m.x, m.y, 0, 0, c == Buildings ? "at the village" : c == Wood ? "at the wood" : ground.gap(int32_t(m.x), int32_t(m.y)) ? "at the crossing" : "at the men in the open", false};
            form(x, m.x - cx, m.y - cy);
            if (x.way > 0) axes.push_back(x), ++more;
        }
    }
    // And round about: over another bridge or crossing first, and from there to the goal.
    for (auto [wx, wy] : ground.ways()) {
        const float r = std::hypot(float(wx) - float(h.goalX), float(wy) - float(h.goalY)), ex = float(wx) - cx, ey = float(wy) - cy;
        if (r < 1200 || r > 6000 || ex * ux + ey * uy < 500) continue;
        Axis x{float(wx) + ux * 400, float(wy) + uy * 400, 0, 0, -ex * uy + ey * ux > 0 ? "round by the crossing on the left" : "round by the crossing on the right", true};
        if (!held(x.x, x.y)) continue;                          // free to walk over: nothing to storm there
        form(x, ux, uy);
        if (x.way > 0) axes.push_back(x);
    }
    auto attack = [&](const Axis& a, int start, int width) { return Task{start, Mission::Attack, int32_t(a.x), int32_t(a.y), int32_t(a.fromX), int32_t(a.fromY), width, std::min(h.end, start + 150), false, index}; };
    auto reserve = [&](const Axis& a, int T, int width) {       // behind the start line, not on it
        const float dx = a.fromX - a.x, dy = a.fromY - a.y, l = std::hypot(dx, dy) + 1;
        return Task{T, Mission::Reserve, int32_t(a.fromX + dx / l * 700), int32_t(a.fromY + dy / l * 700), 0, 0, width, 0, false, index};
    };
    // The riflemen take a quarter of an hour longer over the same ground than the tanks.
    const int lead = 20;
    enum Manner { Together, TanksAlone, MenFirst, MenAlone, kManners };
    const char* manners[] = {"tanks and infantry together", "tanks ahead", "infantry first, tanks through them", "infantry alone"};
    // The rule of thumb: strength against strength at each place, three to one being enough, armour and infantry together
    // being worth more than either, and the goal drawing everybody on.
    auto against = [&](float x, float y) {
        float d = 0.3f;
        for (const Spot& e : enemy) {
            const float r = std::hypot(e.x - x, e.y - y);
            if (r < 1900) d += e.weight * (r < 900 ? 1.0f : 0.4f) * (1 + float(e.dug) / 700) * (ground.coverAt(int32_t(e.x), int32_t(e.y)) == Open ? 1.0f : 1.4f);
        }
        return d;
    };
    std::vector<float> strong(battalions.size(), 0), defence;
    for (const Place& p : stand) for (int i : battalions[size_t(p.battalion)].companies) {
        const Company& c = companies[size_t(i)];
        if (effective(c)) strong[size_t(p.battalion)] += worthOf(c.type, share(c), c.cohesion);
    }
    if (axes.empty()) return;
    std::vector<float> value;
    for (const Axis& x : axes) defence.push_back(against(x.x, x.y)), value.push_back(matters(x.x, x.y));
    const bool goalHeld = held(float(h.goalX), float(h.goalY));
    const float atGoal = against(float(h.goalX), float(h.goalY));
    // Room at the front: two rifle battalions, a regiment's, side by side on one axis, some 700 m each, and no more; two tank battalions.
    // Who finds no room stands behind them and goes on to the goal. Left and right as they stand now, so that nobody crosses.
    constexpr size_t kAbreast = 2;
    constexpr int kFront = 700;
    auto left = [&](int n) { for (const Place& p : stand) if (p.battalion == n) return -(p.x - cx) * uy + (p.y - cy) * ux; return 0.0f; };
    std::sort(men.begin(), men.end(), [&](int a, int b) { const float x = left(a), y = left(b); return x != y ? x < y : a < b; });
    struct Team { std::vector<int> front, behind; };
    auto team = [&](size_t a, int second, bool other) {
        Team t;
        const float here = -(axes[a].x - cx) * uy + (axes[a].y - cy) * ux, there = second >= 0 ? -(axes[size_t(second)].x - cx) * uy + (axes[size_t(second)].y - cy) * ux : 0;
        size_t from = 0, to = men.size();
        if (second >= 0) { const size_t half = (men.size() + 1) / 2; (other == (there < here) ? to : from) = half; }
        else if (other) return t;
        std::vector<int> mine(men.begin() + long(std::min(from, men.size())), men.begin() + long(to));
        const float at = other ? there : here;
        std::stable_sort(mine.begin(), mine.end(), [&](int a, int b) { return std::fabs(left(a) - at) < std::fabs(left(b) - at); });
        for (size_t k = 0; k < mine.size(); ++k) (k < kAbreast ? t.front : t.behind).push_back(mine[k]);
        std::sort(t.front.begin(), t.front.end(), [&](int a, int b) { const float x = left(a), y = left(b); return x != y ? x < y : a < b; });
        return t;
    };
    auto promise = [&](size_t a, int m, int second, bool on, bool keep) {
        float at[3][2] = {}, all = 0;                           // first place, second place, goal; tanks, men
        for (size_t k = 0; k < tanks.size(); ++k) {
            const float w = strong[size_t(tanks[k])];
            if (m != MenAlone && !(keep && k + 1 == tanks.size())) at[second >= 0 && k % 2][0] += w, all += w;
            if (on) at[2][0] += w, all += w;
        }
        for (int o = 0; o < 2; ++o) {
            const Team t = team(a, second, o);
            for (int n : t.front) { at[o][1] += strong[size_t(n)], all += strong[size_t(n)]; if (on && t.behind.size() < 2) at[2][1] += strong[size_t(n)], all += strong[size_t(n)]; }
            if (on) for (int n : t.behind) at[2][1] += strong[size_t(n)], all += strong[size_t(n)];
        }
        float score = 0;
        for (int k = 0; k < 3; ++k) {
            const float tanks = at[k][0], foot = at[k][1], w = tanks + foot;
            if (w <= 0 || (k == 2 && !goalHeld)) continue;      // to walk on where nobody is promises nothing
            const size_t x = k == 1 ? size_t(second) : a;
            const float far = k == 2 ? 0 : std::hypot(axes[x].x - float(h.goalX), axes[x].y - float(h.goalY));
            score += (std::min(3.0f, (w + 0.5f * std::min(tanks, foot)) / (k == 2 ? atGoal : defence[x])) - 1) * 300 * w / all - far * 0.03f + (k == 2 ? 0 : value[x] * w / all);
        }
        return score;
    };
    struct Idea { size_t a; int m, second, on, T; float quick; };
    std::vector<Idea> all;
    for (size_t a = 0; a < axes.size(); ++a) for (int m = 0; m < kManners; ++m) for (int second = -1; second < int(axes.size()); ++second) for (int on = 0; on < 2; ++on) {
        // On: when the first place is taken, straight on to the goal without waiting for new orders.
        const float further = std::hypot(axes[a].x - float(h.goalX), axes[a].y - float(h.goalY));
        const bool there = further < 700, march = further > kBound;     // what lies farther is a march, and follow() does that
        const bool round = axes[a].round || (second >= 0 && axes[size_t(second)].round);
        if (on && march) continue;
        if (on != int(round) && !(round && march) && (round || second >= 0 || there || m == MenAlone)) continue;
        // Time to think, to tell, to pass on, and to come up.
        float way = 0;
        for (const Place& p : stand) way = std::max(way, axes[a].way * std::hypot(p.x - axes[a].fromX, p.y - axes[a].fromY) / p.pace);
        int T = (tick + (hasty ? kHasty + std::min(h.delay, kWord) : (h.rounds ? kThink : kPrepare) + h.delay) + 25 + int(way) + 4) / 5 * 5;
        // Too late in the day, or in the night: at first light, with all night to prepare it.
        if (const int hour = T % 1440; hour > weather.dusk - 60 || hour < weather.dawn - 10) T += (weather.dawn - 10 - hour + 1440) % 1440;
        if (T > h.end - 30) continue;
        if (second >= 0 && (size_t(second) == a || m == MenAlone || able < 4)) continue;
        if ((m != MenAlone && tanks.empty()) || (m != TanksAlone && men.empty())) continue;
        all.push_back({a, m, second, on, T, promise(a, m, second, on, second < 0 && tanks.size() > 2)});
    }
    std::stable_sort(all.begin(), all.end(), [](const Idea& a, const Idea& b) { return a.quick > b.quick; });
    // The best few in full, but not five times the same.
    for (const auto& [a, m, second, on, T, quick] : all) {
        if (h.options.size() >= size_t(kKept)) break;
        int alike = 0;
        for (const Option& p : h.options) alike += p.tasks[0].second.x == int32_t(axes[a].x) && p.tasks[0].second.y == int32_t(axes[a].y);
        if (alike >= 2) continue;
        Option o;
        o.name = std::string(manners[m]) + " " + axes[a].name + (on ? ", then on to the goal" : "") + (second >= 0 ? std::string(", a second blow ") + axes[size_t(second)].name : "");
        const bool keep = second < 0 && tanks.size() > 2;       // the last tank battalion stays in hand
        for (size_t k = 0; k < tanks.size(); ++k) {
            const Axis& x = second >= 0 && k % 2 ? axes[size_t(second)] : axes[a];
            if (m == MenAlone || (keep && k + 1 == tanks.size())) o.tasks.push_back({tanks[k], reserve(axes[a], T, 1200)});
            else o.tasks.push_back({tanks[k], attack(x, T + (m == MenFirst ? 60 : m == Together ? lead : 0) + (second < 0 && k > 1 ? 15 : 0), 1200)});
        }
        std::vector<int> stay;                                  // they have done their part when the first place is taken: fresh ones go on
        for (int other = 0; other < 2; ++other) {
            const Team t = team(a, second, other);
            const Axis& x = other ? axes[size_t(std::max(0, second))] : axes[a];
            for (size_t k = 0; k < t.front.size(); ++k) {
                Task f = attack(x, m == TanksAlone ? T + 30 : T, t.front.size() == 1 ? 1300 : kFront + 200);
                const float side = (float(k) - float(t.front.size() - 1) / 2) * float(kFront);
                f.x += int32_t(-uy * side), f.y += int32_t(ux * side), f.fromX += int32_t(-uy * side), f.fromY += int32_t(ux * side);
                f.limit = dear(*this, battalions[size_t(t.front[k])]);
                o.tasks.push_back({t.front[k], f});
                if (t.behind.size() >= 2) stay.push_back(t.front[k]);
            }
            for (int n : t.behind) o.tasks.push_back({n, reserve(x, T, 1500)});
        }
        // Were the gunners given the time? Smoke by the clock needs a plan as well.
        const bool called = T - (h.gunners >= 0 ? h.gunners : tick) < firePlan(h) && !(without & Gunnery);
        // Blind whoever could fire into the flank.
        int blinds = called ? 2 : 0;
        for (const Spot& e : enemy) {
            const float r = std::hypot(e.x - axes[a].x, e.y - axes[a].y);
            if (blinds >= 2 || r < 900 || r > 2200 || e.hard) continue;
            const float tx = (axes[a].x + axes[a].fromX) / 2 - e.x, ty = (axes[a].y + axes[a].fromY) / 2 - e.y, l = std::hypot(tx, ty) + 1;
            o.fires.push_back({h.side, T + lead - 5, T + lead + 25, int32_t(e.x + tx / l * 200), int32_t(e.y + ty / l * 200), true}), ++blinds;
        }
        o.start = T;
        if (on) for (size_t k = 0, n = o.tasks.size(); k < n; ++k) {
            Task t = o.tasks[k].second;
            if (std::find(stay.begin(), stay.end(), o.tasks[k].first) != stay.end()) continue;
            const bool spare = t.mission != Mission::Attack, foot = std::find(men.begin(), men.end(), o.tasks[k].first) != men.end();
            // From where the first blow ended, or from where the reserve stands.
            const float back = spare ? 0.0f : 200.0f;
            t.fromX = t.x - int32_t(ux * back), t.fromY = t.y - int32_t(uy * back);
            t.mission = Mission::Attack, t.x = h.goalX, t.y = h.goalY;
            t.start = T + (foot ? 80 : spare ? 95 : 100), t.end = std::min(h.end, t.start + 120), t.width = 1200, t.limit = foot ? dear(*this, battalions[size_t(o.tasks[k].first)]) : 0;
            if (!goalHeld) t = {T + (foot ? 80 : 100), Mission::Reserve, h.goalX - int32_t(ux * (spare ? 700.0f : 0.0f)), h.goalY - int32_t(uy * (spare ? 700.0f : 0.0f)), 0, 0, 1200, 0, true, index};
            if (t.start < h.end - 20) o.tasks.push_back({o.tasks[k].first, t});
        }
        if (called) for (auto& [n, t] : o.tasks) t.called = t.mission == Mission::Attack;
        o.quick = quick;
        h.options.push_back(std::move(o));
    }
}

void Battle::holdOptions(int index) {
    Headquarters& h = headquarters[size_t(index)];
    h.options.clear();
    Option stay;
    stay.name = "stay";
    h.options.push_back(stay);
    if (h.lines.empty()) return;
    const std::vector<Spot> enemy = picture(h);
    const Line& l = h.lines[size_t(std::min<int>(h.line, int(h.lines.size()) - 1))];
    // Where is he thickest close to our line?
    auto along = [](const Line& l, float x, float y, float& px, float& py) {
        const float dx = float(l.x1 - l.x0), dy = float(l.y1 - l.y0), k = std::clamp(((x - float(l.x0)) * dx + (y - float(l.y0)) * dy) / (dx * dx + dy * dy + 1), 0.0f, 1.0f);
        px = float(l.x0) + dx * k, py = float(l.y0) + dy * k;
        return std::hypot(x - px, y - py);
    };
    float bx = 0, by = 0, most = 0;
    for (const Spot& e : enemy) {
        float px, py, w = 0, d = along(l, e.x, e.y, px, py);
        if (d > 2500) continue;
        for (const Spot& f : enemy) w += f.weight * std::max(0.0f, 1 - std::hypot(e.x - f.x, e.y - f.y) / 1200);
        w *= 1.5f - d / 2500;
        if (w > most) most = w, bx = e.x, by = e.y;
    }
    if (most <= 0) return;
    float px, py;
    const float gap = along(l, bx, by, px, py);
    std::vector<int> front, back;
    for (int n : h.battalions) {
        const Battalion& b = battalions[size_t(n)];
        const Branch k = branchOf(*this, b);
        int fit = 0;
        for (int i : b.companies) fit += effective(companies[size_t(i)]);
        if (!plans(n) || !fit || k == Branch::Artillery || k == Branch::Train) continue;
        const bool spare = b.task >= 0 && size_t(b.task) < b.plan.size() && b.plan[size_t(b.task)].mission == Mission::Reserve;
        (spare ? back : front).push_back(n);
    }
    const int T = tick + kThink + h.delay;
    // A reserve goes behind the threatened place, or straight at him if he has broken in. It can be spent only once, so it
    // has a price, the last one twice that: whoever sends it off at the first alarm has nothing left when it matters.
    const float gx = float(h.goalX) - px, gy = float(h.goalY) - py, gl = std::hypot(gx, gy) + 1;
    const bool last = size_t(h.line) + 1 >= h.lines.size();
    auto price = [&](size_t spent) { return (last ? 40.0f : 110.0f) * float(spent) * (spent == back.size() ? 2.0f : 1.0f); };
    const Task block{T, Mission::Hold, int32_t(px + gx / gl * 250), int32_t(py + gy / gl * 250), 0, 0, 1300, 0, false, index};
    const Task blow{T + 15, Mission::Attack, int32_t(bx), int32_t(by), int32_t(px + gx / gl * 700), int32_t(py + gy / gl * 700), 900, T + 100, false, index};
    // A counter-attack is not there to stay in the open where it ends: an hour later it is back behind the line.
    Task home{T + 80, Mission::Withdraw, block.x, block.y, 0, 0, 1300, 0, false, index};
    if (keen) home.home = home.go = true, home.mission = Mission::Reserve;        // and a reserve again; in the wars nobody plays it stays where a failed attack left it, as before
    // By rule of thumb: he is as strong there as `most`; what do we have within reach of the place? Staying is worth
    // nothing, a reserve as much as it is needed and can turn the scale, going back only when the place cannot be held.
    float mine = 0.3f;
    for (int n : front) for (int i : battalions[size_t(n)].companies) {
        const Company& c = companies[size_t(i)];
        if (effective(c) && std::hypot(float(c.x) / 10 - px, float(c.y) / 10 - py) < 1500) mine += worthOf(c.type, share(c), c.cohesion) * (1 + float(c.dug) / 700);
    }
    const float need = most / mine;
    // Who has just come into a position has no holes, has lost its breath and does not know who is beside him: what stands within 700 m counts for two thirds then. Ours.
    float close = 0;
    for (const Spot& e : enemy) if (std::hypot(e.x - bx, e.y - by) < 700) close += e.weight * (gap < 300 ? 0.65f : 1.0f);
    auto helps = [&](std::initializer_list<int> who, bool forward) {
        float w = 0;
        for (int n : who) for (int i : battalions[size_t(n)].companies) if (effective(companies[size_t(i)])) w += worthOf(companies[size_t(i)].type, share(companies[size_t(i)]), companies[size_t(i)].cohesion);
        return forward ? 250 * std::clamp(w / (close + 0.3f) - 0.8f, -1.0f, 1.0f) : 200 * std::clamp(need - 1, -1.0f, 1.0f) * std::min(1.0f, 2 * w / (most + 0.3f));
    };
    // Nearest first.
    auto away = [&](int n) { const Company& c = companies[size_t(battalions[size_t(n)].companies[0])]; return std::hypot(float(c.x) / 10 - bx, float(c.y) / 10 - by); };
    std::stable_sort(back.begin(), back.end(), [&](int a, int b) { return away(a) < away(b); });
    for (size_t k = 0; k < back.size() && k < 2; ++k) {
        const std::string& name = battalions[size_t(back[k])].name;
        h.options.push_back({name + " closes the threatened place", {{back[k], block}}, {}, helps({back[k]}, false), 0, 0, 0, price(1)});
        if (gap < 600) h.options.push_back({name + " counter-attacks", {{back[k], blow}, {back[k], home}}, {}, helps({back[k]}, true), 0, 0, 0, price(1)});
    }
    if (back.size() > 1 && gap < 600) {
        h.options.push_back({battalions[size_t(back[0])].name + " and " + battalions[size_t(back[1])].name + " counter-attack together", {{back[0], blow}, {back[0], home}, {back[1], blow}, {back[1], home}}, {}, helps({back[0], back[1]}, true), 0, 0, 0, price(2)});
        Option all;
        all.name = "every reserve counter-attacks", all.price = price(back.size());
        for (int n : back) all.tasks.push_back({n, blow}), all.tasks.push_back({n, home});
        if (back.size() > 2) h.options.push_back(all);
    }
    if (tick < h.calm) std::erase_if(h.options, [](const Option& o) { return std::any_of(o.tasks.begin(), o.tasks.end(), [](auto& t) { return t.second.mission == Mission::Attack; }); });       // the player has broken it off
    if (!h.stands) if (Option o = nextLine(index); !o.tasks.empty()) o.price = 120, o.quick = 200 * std::clamp(need - 2.5f, -1.0f, 1.5f), h.options.push_back(std::move(o));
}

Option Battle::nextLine(int index, bool his) const {
    const Headquarters& h = headquarters[size_t(index)];
    Option o;
    o.name = "fall back to the next line";
    if (h.mission != Mission::Hold || size_t(h.line) + 1 >= h.lines.size()) return o;
    const Line &l = h.lines[size_t(h.line)], &n = h.lines[size_t(h.line) + 1];
    std::vector<int> front;
    for (int k : h.battalions) {
        const Battalion& b = battalions[size_t(k)];
        const Branch kind = branchOf(*this, b);
        int fit = 0;
        for (int i : b.companies) fit += effective(companies[size_t(i)]);
        const bool spare = b.task >= 0 && size_t(b.task) < b.plan.size() && b.plan[size_t(b.task)].mission == Mission::Reserve;
        // A line goes back whole: whom he keeps goes too, and stays his. At the player's own word also whom he has sent to hold a place; who attacks comes back to the new line by itself.
        if (!b.held && (his ? !told(k) || b.plan[size_t(std::max(0, b.task))].mission != Mission::Attack : !told(k)) && fit && kind != Branch::Artillery && kind != Branch::Train && !spare) front.push_back(k);
    }
    if (front.empty()) return o;
    // Where he presses most: whoever has him before it goes last.
    const std::vector<Spot> enemy = picture(h);
    auto along = [&](float x, float y) { const float dx = float(l.x1 - l.x0), dy = float(l.y1 - l.y0), k = std::clamp(((x - float(l.x0)) * dx + (y - float(l.y0)) * dy) / (dx * dx + dy * dy + 1), 0.0f, 1.0f); return std::hypot(x - float(l.x0) - dx * k, y - float(l.y0) - dy * k); };
    float bx = float(l.x0 + l.x1) / 2, by = float(l.y0 + l.y1) / 2, most = 0;
    for (const Spot& e : enemy) {
        const float d = along(e.x, e.y);
        if (d > 2500) continue;
        float w = 0;
        for (const Spot& f : enemy) w += f.weight * std::max(0.0f, 1 - std::hypot(e.x - f.x, e.y - f.y) / 1200);
        if (w *= 1.5f - d / 2500; w > most) most = w, bx = e.x, by = e.y;
    }
    auto away = [&](int k) { const Company& c = companies[size_t(battalions[size_t(k)].companies[0])]; return std::hypot(float(c.x) / 10 - bx, float(c.y) / 10 - by); };
    {
        // Side by side in the order they stand in now.
        std::vector<std::pair<float, int>> order;
        const float dx = float(l.x1 - l.x0), dy = float(l.y1 - l.y0);
        for (int f : front) {
            float s = 0;
            int c = 0;
            for (int i : battalions[size_t(f)].companies) if (!companies[size_t(i)].gone()) s += float(companies[size_t(i)].x) / 10 * dx + float(companies[size_t(i)].y) / 10 * dy, ++c;
            order.push_back({s / float(std::max(1, c)), f});
        }
        std::sort(order.begin(), order.end());
        // The half that has him in front of it stays half an hour longer, as a rearguard.
        std::vector<std::pair<float, int>> facing;
        for (auto& [s, f] : order) facing.push_back({away(f), f});
        std::sort(facing.begin(), facing.end());
        auto later = [&](int f) { for (size_t k = 0; k < facing.size() / 2; ++k) if (facing[k].second == f) return kRear; return 0; };
        for (size_t k = 0; k < order.size(); ++k) {
            const float u = (float(k) + 0.5f) / float(order.size());
            const float width = std::hypot(float(n.x1 - n.x0), float(n.y1 - n.y0)) / float(order.size());
            o.tasks.push_back({order[k].second, Task{tick + kThink + h.delay / 2 + later(order[k].second), Mission::Withdraw, n.x0 + int32_t(float(n.x1 - n.x0) * u), n.y0 + int32_t(float(n.y1 - n.y0) * u), 0, 0, int(width), 0, false, index}});
        }
    }
    return o;
}

// ---- The staff's day --------------------------------------------------------------------------------------------
void Battle::carryOut(int index, const Option& o) {
    Headquarters& h = headquarters[size_t(index)];
    // If the staff took longer than it thought, everything happens that much later.
    const int late = o.start ? std::max(0, tick - (o.start - 25 - 20)) : 0;
    const bool back = o.name == "fall back to the next line";
    std::vector<int> passed;
    for (size_t q = 0; q < o.tasks.size(); ++q) {
        const int n = o.tasks[q].first;
        Task t = o.tasks[q].second;
        Battalion& b = battalions[size_t(n)];
        bool first = true;
        for (size_t k = 0; k < q; ++k) first &= o.tasks[k].first != n;
        if (first && !t.his && !plans(n) && !(back && !told(n))) passed.push_back(n);  // the player's order outranks what a staff has thought of meanwhile
        if (b.held || std::find(passed.begin(), passed.end(), n) != passed.end()) continue;
        t.start += late;
        // Whatever we had ordered for later no longer holds.
        if (first) for (size_t k = b.plan.size(); k-- > size_t(b.task + 1);) if (b.plan[k].by == index || b.plan[k].start >= t.start) b.plan.erase(b.plan.begin() + long(k));
        if (t.his && !back) std::erase(h.kept, n);
        b.plan.push_back(t), b.wake = tick;
    }
    if (back && keen) homes(index);
    std::erase_if(fires, [&](const FireTask& f) { return f.side == h.side && f.start > tick && !(keen && (f.his || f.by != index)); });       // without a player as it was: those of the staff beside it too
    for (FireTask f : o.fires) f.by = index, fires.push_back(f);
    h.decided = tick, ++h.rounds;
    events.push_back({tick, h.name + ": " + o.name, -1, -1, int(h.side), h.goalX, h.goalY});
}

Option Battle::everybody(int index, int which, int32_t* at) const {
    int32_t place[3] = {which};
    Option o = everybodyAt(index, INT32_MIN, 0, {}, place);
    if (at) at[0] = place[1], at[1] = place[2];
    return o;
}
Option Battle::everybodyAt(int index, int32_t x, int32_t y, const std::vector<int>& only) const { int32_t none[3] = {}; return everybodyAt(index, x, y, only, none); }
// x INT32_MIN: it looks for the place itself, the place[0]-th, and says it in place[1] and [2].
Option Battle::everybodyAt(int index, int32_t atX, int32_t atY, const std::vector<int>& only, int32_t* place) const {
    const int which = atX == INT32_MIN ? place[0] : 0;
    const Headquarters& h = headquarters[size_t(index)];
    const bool holds = h.mission == Mission::Hold;
    Option o;
    struct Man { int n; float x, y; bool tanks; };
    std::vector<Man> all;
    float cx = 0, cy = 0;
    for (int n : h.battalions) {
        const Battalion& b = battalions[size_t(n)];
        if (!only.empty() && std::find(only.begin(), only.end(), n) == only.end()) continue;
        const Branch k = branchOf(*this, b);
        if (b.held || told(n) || !(k == Branch::Tank || foot(k)) || (b.taken >= 0 && tick - b.taken < 180) || (b.stopped >= 0 && tick - b.stopped < 300)) continue;
        bool busy = false;
        for (size_t q = size_t(std::max(0, b.task)); q < b.plan.size(); ++q) busy |= b.plan[q].mission == Mission::Attack && (int(q) > b.task ? b.plan[q].start < tick + 60 : b.phase < 3);       // one that is for later is no hindrance
        if (holds && b.task >= 0 && size_t(b.task) < b.plan.size() && b.plan[size_t(b.task)].mission != Mission::Reserve) busy = true;        // who is in the line stays in it
        if (busy) continue;
        float x = 0, y = 0;
        int fit = 0;
        for (int i : b.companies) if (const Company& c = companies[size_t(i)]; effective(c) && !c.held && c.cohesion > 640 && share(c) > 0.4f) x += float(c.x) / 10, y += float(c.y) / 10, ++fit;
        if (fit < 2) continue;
        all.push_back({n, x / float(fit), y / float(fit), k == Branch::Tank}), cx += all.back().x, cy += all.back().y;
    }
    if (all.empty()) return o;
    cx /= float(all.size()), cy /= float(all.size());
    const float gx = float(h.goalX), gy = float(h.goalY);
    float tx = 0, ty = 0, least = holds ? 2200.0f : 9000.0f;
    std::vector<std::pair<float, float>> foes;
    for (const Company& e : companies) if (e.side != h.side && e.knownTick >= 0 && tick - e.knownTick < 120 && !e.gone()) foes.push_back({float(e.knownX) / 10, float(e.knownY) / 10});
    std::sort(foes.begin(), foes.end());
    if (atX != INT32_MIN) tx = float(atX), ty = float(atY), least = 0;
    else for (auto [x, y] : foes) if (const float d = holds ? std::hypot(x - gx, y - gy) : 0.5f * std::hypot(x - gx, y - gy) + std::hypot(x - cx, y - cy); d < least) least = d, tx = x, ty = y;
    if (least >= (holds ? 2200.0f : 9000.0f)) return o;
    if (which) {
        const float ax = tx, ay = ty, most = holds ? 2200.0f : least + 4000;
        least = most;
        for (auto [x, y] : foes) if (std::hypot(x - ax, y - ay) >= 1800) if (const float d = holds ? std::hypot(x - gx, y - gy) : 0.5f * std::hypot(x - gx, y - gy) + std::hypot(x - cx, y - cy); d < least) least = d, tx = x, ty = y;
        if (least >= most) return o;
    }
    place[1] = int32_t(tx), place[2] = int32_t(ty);
    std::erase_if(all, [&](const Man& m) { return std::hypot(m.x - tx, m.y - ty) > 6000; });
    if (holds && all.size() > 2) std::stable_sort(all.begin(), all.end(), [&](const Man& p, const Man& q) { return std::hypot(p.x - tx, p.y - ty) < std::hypot(q.x - tx, q.y - ty); }), all.resize(2);
    if (all.empty()) return o;
    const float l = std::hypot(tx - cx, ty - cy) + 1, ux = (tx - cx) / l, uy = (ty - cy) / l;
    std::stable_sort(all.begin(), all.end(), [&](const Man& p, const Man& q) { return -(p.x - cx) * uy + (p.y - cy) * ux < -(q.x - cx) * uy + (q.y - cy) * ux; });
    float way = 0;
    int men = 0, k = 0;
    for (const Man& m : all) way = std::max(way, std::hypot(m.x - (tx - ux * 1200), m.y - (ty - uy * 1200)) / (m.tanks ? 140.0f : 75.0f)), men += !m.tanks;
    const int T = tick + 40 + int(way);                         // twenty-five minutes until they know, as with any order of the player's, and the way
    if (T % 1440 > weather.dusk - 30 || T % 1440 < weather.dawn - 10) return o;
    const int abreast = std::clamp(men, 1, 3);
    for (const Man& m : all) {
        const int row = m.tanks ? 0 : k / abreast;
        const float side = m.tanks ? 0 : (float(k % abreast) - float(abreast - 1) / 2) * 550, back = 1200 + 500 * float(row);
        if (!m.tanks) ++k;
        const int s = T + (m.tanks ? 10 : row * 25);
        o.tasks.push_back({m.n, Task{s, Mission::Attack, int32_t(tx - uy * side), int32_t(ty + ux * side), int32_t(tx - ux * back - uy * side), int32_t(ty - uy * back + ux * side), m.tanks ? 1200 : 700, s + 120, false, index, m.tanks ? 0 : 2 * dear(*this, battalions[size_t(m.n)]), true}});
        if (holds) { Task home{s + 125, Mission::Reserve, int32_t(gx), int32_t(gy), 0, 0, 1000, 0, true, index}; home.home = true, o.tasks.push_back({m.n, home}); }        // and back behind the line
    }
    for (auto [x, y] : foes) if (std::hypot(x - tx, y - ty) < 900) o.fires.push_back({h.side, T - 15, T + 15, int32_t(x), int32_t(y)});
    o.name = holds ? "the reserve is thrown in" : "every battalion attacks", o.start = T;
    return o;
}
std::vector<int> Battle::throwIn(int index, int32_t x, int32_t y, const std::vector<int>& only) {
    Option o = everybodyAt(index, x, y, only);
    for (auto& [n, t] : o.tasks) t.his = !t.home;                // his word: the staff plans round it
    std::vector<int> go;
    if (o.tasks.empty()) return go;
    for (auto& [n, t] : o.tasks) if (std::find(go.begin(), go.end(), n) == go.end()) go.push_back(n);
    Headquarters& h = headquarters[size_t(index)];
    h.study = {}, h.options.clear();
    if (h.step != Headquarters::Leaving) h.step = Headquarters::Watching;
    for (int n : go) std::erase(h.kept, n);
    const std::vector<FireTask> was = fires;
    carryOut(index, o);
    fires = was;
    for (FireTask f : o.fires) f.by = index, fires.push_back(f);          // what the staff had laid on for others stands
    h.look = tick + 25;
    return go;
}

// British planning times of 1942, for quick barrages by guns that were in place: 60 to 80 minutes for a regiment's, two hours for a
// division's. That all armies needed the same, and in 1939 already, is ours.
int Battle::firePlan(const Headquarters& h) const {
    int batteries = 0;
    for (int n : h.battalions) if (branchOf(*this, battalions[size_t(n)]) == Branch::Artillery) batteries += int(battalions[size_t(n)].companies.size());
    return batteries > 4 ? 120 : 70;
}

// If nobody we know of or expect stands between us and the goal there is nothing to attack: the division marches for it, two battalions
// ahead and the rest behind them, and whoever meets the enemy goes to ground and reports him. Then there will be a plan again.
bool Battle::follow(int index) {
    Headquarters& h = headquarters[size_t(index)];
    struct Man { int n; float x, y, ahead; };
    std::vector<Man> all;
    float cx = 0, cy = 0;
    for (int n : h.battalions) {
        const Battalion& b = battalions[size_t(n)];
        const Branch k = branchOf(*this, b);
        if (!plans(n) || !(k == Branch::Tank || foot(k))) continue;
        float x = 0, y = 0;
        int fit = 0;
        for (int i : b.companies) if (const Company& c = companies[size_t(i)]; effective(c) && c.cohesion > 640 && c.fatigue < 600) x += float(c.x) / 10, y += float(c.y) / 10, ++fit;
        if (fit < std::min(2, int(b.companies.size())) || !fit) continue;
        all.push_back({n, x / float(fit), y / float(fit), 0}), cx += all.back().x, cy += all.back().y;
    }
    if (all.empty()) return false;
    cx /= float(all.size()), cy /= float(all.size());
    float gx = float(h.goalX), gy = float(h.goalY), len = std::hypot(gx - cx, gy - cy);
    const float ux = (gx - cx) / (len + 1), uy = (gy - cy) / (len + 1);
    int there = 0;
    for (const Man& m : all) for (int i : battalions[size_t(m.n)].companies) if (const Company& c = companies[size_t(i)]; effective(c)) there += std::hypot(float(c.x) / 10 - gx, float(c.y) / 10 - gy) < 700;
    if ((len < 1500 && there >= 3) || tick + h.delay / 2 < h.start - 60) return false;             // there, or before the hour
    // How far is it free? Whoever is known or expected within two and a half kilometres to either side ends the march, and an attack begins there; not ten kilometres before him.
    float free = len + 1000;
    auto meets = [&](float x, float y) { x -= cx, y -= cy; if (const float along = x * ux + y * uy; along > -500 && std::fabs(x * uy - y * ux) < 2500) free = std::min(free, along); };
    for (int j : work_.known) {
        const Company& e = companies[size_t(j)];
        if (e.side != h.side && effective(e) && e.knownTick >= 0 && tick - e.knownTick <= 120) meets(float(e.knownX) / 10, float(e.knownY) / 10);
    }
    for (const Guess& g : h.guesses) if (!g.dropped) meets(float(g.x), float(g.y));      // expected there, and nobody has looked yet
    const bool all_ = free > len;                               // nobody in the way
    if (!all_) {
        float front = -1e9f;
        for (const Man& m : all) front = std::max(front, (m.x - cx) * ux + (m.y - cy) * uy);
        if (free - front < 2 * kBound) return false;
        gx = cx + ux * (free - kBound), gy = cy + uy * (free - kBound), len = free - kBound;
    }
    // Under way already: let them.
    for (int n : h.battalions) { const Battalion& b = battalions[size_t(n)]; if (b.task >= 0 && size_t(b.task) < b.plan.size() && b.plan[size_t(b.task)].go && b.plan[size_t(b.task)].by == index) for (int i : b.companies) if (companies[size_t(i)].moving) { h.look = tick + 10; return true; } }
    for (Man& m : all) m.ahead = (m.x - cx) * ux + (m.y - cy) * uy;
    std::stable_sort(all.begin(), all.end(), [](const Man& a, const Man& b) { return a.ahead > b.ahead; });
    // A forward detachment goes before a long march: whoever is there to scout, and of a division on wheels its foremost motorised battalion
    // and the engineers with it. It makes for the first bridge or crossing on the way and holds it until the others come; if there is none, for the goal.
    int wheeled = 0, marching = 0;
    for (const Man& m : all) { const Branch k = branchOf(*this, battalions[size_t(m.n)]); wheeled += k == Branch::Tank || k == Branch::MotorRifle, ++marching; }
    const bool mobile = wheeled * 2 > marching;
    std::vector<int> fore;
    if (len > 3000) {
        for (int n : h.battalions) {
            const Battalion& b = battalions[size_t(n)];
            const Branch k = branchOf(*this, b);
            if (!plans(n) || !(k == Branch::ArmouredCar || k == Branch::Tankette || (mobile && k == Branch::Engineer))) continue;
            if (std::any_of(b.companies.begin(), b.companies.end(), [&](int i) { const Company& c = companies[size_t(i)]; return effective(c) && c.cohesion > 560; })) fore.push_back(n);
        }
        // Only if there is a main body left behind it, three battalions or more; and never the engineers alone.
        const auto men = mobile ? std::find_if(all.begin(), all.end(), [&](const Man& m) { return branchOf(*this, battalions[size_t(m.n)]) == Branch::MotorRifle; }) : all.end();
        if (men != all.end() && all.size() > 3) fore.push_back(men->n), all.erase(men);
        else std::erase_if(fore, [&](int n) { return branchOf(*this, battalions[size_t(n)]) == Branch::Engineer; });
    }
    auto send = [&](int n, const Task& t) {
        Battalion& b = battalions[size_t(n)];
        for (size_t q = b.plan.size(); q-- > size_t(b.task + 1);) if (b.plan[q].by == index || b.plan[q].start >= t.start) b.plan.erase(b.plan.begin() + long(q));
        b.plan.push_back(t), b.wake = tick;
    };
    if (!fore.empty()) {
        float tx = gx, ty = gy;
        std::vector<int32_t> way;                               // the last point first
        ground.path(int32_t(cx), int32_t(cy), int32_t(gx), int32_t(gy), mobile ? Mover::Light : Mover::Men, way);
        float px = cx, py = cy;
        for (size_t q = way.size(); q >= 2 && tx == gx && ty == gy; q -= 2) {
            const float nx = float(way[q - 2]), ny = float(way[q - 1]), dx = nx - px, dy = ny - py, l2 = dx * dx + dy * dy + 1;
            float best = 2;
            for (auto [wx, wy] : ground.ways()) {
                const float along = std::clamp(((float(wx) - px) * dx + (float(wy) - py) * dy) / l2, 0.0f, 1.0f);
                if (along < best && std::hypot(float(wx) - px - dx * along, float(wy) - py - dy * along) < 200 && std::hypot(float(wx) - cx, float(wy) - cy) > 1200) best = along, tx = float(wx) + ux * 300, ty = float(wy) + uy * 300;
            }
            px = nx, py = ny;
        }
        for (size_t k = 0; k < fore.size(); ++k) {
            const float side = float((k + 1) / 2) * (k % 2 ? 300.0f : -300.0f);
            send(fore[k], Task{tick + std::min(h.delay, 30) / 3, Mission::Reserve, int32_t(tx + uy * side), int32_t(ty - ux * side), 0, 0, 700, 0, true, index});
        }
    }
    const int wait = fore.empty() ? 0 : kLead;
    for (size_t k = 0; k < all.size(); ++k) {
        const float side = k % 2 ? 450.0f : -450.0f, back = 900.0f * float(k / 2);
        // The second pair starts when the first is half an hour ahead.
        send(all[k].n, Task{tick + h.delay / 2 + wait + int(k / 2) * 15, Mission::Reserve, int32_t(gx - ux * back + uy * side), int32_t(gy - uy * back - ux * side), 0, 0, 800, 0, true, index});
    }
    h.look = tick + h.delay / 2 + wait + 30;
    events.push_back({tick, h.name + (all_ ? " follows, with no enemy in the way" : " closes up to the enemy") + (fore.empty() ? "" : ", a forward detachment ahead"), -1, -1, int(h.side), h.goalX, h.goalY});
    return true;
}

// Told to hold a line it does not stand in: a division that was still on the march when the enemy came for the place. Who is not in touch with him goes there,
// three battalions of four into the line and the rest behind it. Whoever has dug himself in or sits in works stays: he has been put where he is.
bool Battle::occupy(int index) {
    Headquarters& h = headquarters[size_t(index)];
    const Line& l = h.lines[size_t(std::min<int>(h.line, int(h.lines.size()) - 1))];
    const float dx = float(l.x1 - l.x0), dy = float(l.y1 - l.y0), len2 = dx * dx + dy * dy + 1;
    std::vector<std::pair<float, int>> all;                     // where along the line, battalion
    for (int n : h.battalions) {
        const Battalion& b = battalions[size_t(n)];
        const Branch k = branchOf(*this, b);
        if (!plans(n) || !(foot(k) || k == Branch::AntiTank || k == Branch::Engineer)) continue;
        float x = 0, y = 0;
        int fit = 0, dug = 0;
        for (int i : b.companies) if (const Company& c = companies[size_t(i)]; effective(c)) x += float(c.x) / 10, y += float(c.y) / 10, ++fit, dug += c.dug > 300 || c.works;
        if (!fit || dug * 2 > fit) continue;
        x /= float(fit), y /= float(fit);
        const float k_ = std::clamp(((x - float(l.x0)) * dx + (y - float(l.y0)) * dy) / len2, 0.0f, 1.0f), off = std::hypot(x - float(l.x0) - dx * k_, y - float(l.y0) - dy * k_);
        if (off < 2500 || off > 14000 || known(h.side, int32_t(x), int32_t(y), 2500)) continue;
        all.push_back({((x - float(l.x0)) * dx + (y - float(l.y0)) * dy) / len2, n});
    }
    if (all.empty()) return false;
    std::sort(all.begin(), all.end());
    const size_t front = all.size() < 4 ? all.size() : all.size() * 3 / 4;
    size_t in = 0;
    for (size_t k = 0; k < all.size(); ++k) {
        Battalion& b = battalions[size_t(all[k].second)];
        const bool spare = (k + 1) * front / all.size() == k * front / all.size();
        const float u = spare ? 0.5f : (float(in++) + 0.5f) / float(front);
        Task t{tick + h.delay / 3, spare ? Mission::Reserve : Mission::Hold, l.x0 + int32_t(dx * u), l.y0 + int32_t(dy * u), 0, 0, spare ? 1200 : int(std::sqrt(len2) / float(front)), 0, true, index};
        if (spare) t.x = h.goalX, t.y = h.goalY;
        b.plan.resize(size_t(std::max(0, std::min(b.task + 1, int(b.plan.size()))))), b.plan.push_back(t), b.wake = tick;
    }
    h.decided = tick, ++h.rounds, h.look = tick + 30;
    events.push_back({tick, h.name + " marches into its line", -1, -1, int(h.side), h.goalX, h.goalY});
    return true;
}

// Ninety minutes before dusk, while an answer can still come in time. A tenth of the men lost in one day, or nearly half of the
// companies in front no longer fit to fight: another day in the same place would finish them. The two limits are ours.
void Battle::evening(int index) {
    Headquarters& h = headquarters[size_t(index)];
    const int day = tick / 1440, hour = tick % 1440;
    const bool count = h.counted != day && hour >= weather.dawn - 60, judge = h.judged != day && hour >= weather.dusk - 90 && hour <= weather.dusk;
    if (!count && !judge) return;
    int men = 0, front = 0, worn = 0;
    bool near = false;
    for (int n : h.battalions) {
        const Battalion& b = battalions[size_t(n)];
        const bool first = b.task >= 0 && size_t(b.task) < b.plan.size() && b.plan[size_t(b.task)].mission == Mission::Hold;
        for (int i : b.companies) {
            const Company& c = companies[size_t(i)];
            if (c.state == State::Left) continue;
            if (!c.gone()) men += c.men, near = near || (judge && effective(c) && known(h.side, c.x / 10, c.y / 10, 1500));
            if (first && types[c.type].branch != Branch::Artillery) ++front, worn += !effective(c) || c.cohesion < 560;
        }
    }
    if (count) h.counted = day, h.morning = men, h.wish = -1;
    if (!judge) return;
    h.judged = day, h.wish = -1;
    if (h.mission != Mission::Hold || h.stands || !near || ((h.morning - men) * 10 < h.morning && worn * 20 < std::max(1, front) * 9)) return;
    h.wish = tick;                                              // whoever runs the war reads it, answers, and says so: nothing is told here that may come to nothing
}

// Everybody leaves, the reserves and the guns first, the men in front twenty minutes behind them, and every third battalion of
// those an hour later still: the rearguard.
void Battle::retire(int index, int32_t x, int32_t y) {
    Headquarters& h = headquarters[size_t(index)];
    int k = 0, ahead = 0;
    for (int n : h.battalions) {
        Battalion& b = battalions[size_t(n)];
        if (b.held || b.companies.empty() || branchOf(*this, b) == Branch::Train) continue;
        const bool front = b.task >= 0 && size_t(b.task) < b.plan.size() && b.plan[size_t(b.task)].mission != Mission::Reserve && b.plan[size_t(b.task)].mission != Mission::Support;
        // Side by side across the way they go.
        const float wx = float(x) - float(companies[size_t(b.companies[0])].x) / 10, wy = float(y) - float(companies[size_t(b.companies[0])].y) / 10, l = std::hypot(wx, wy) + 1, dx = wx / l, dy = wy / l;
        b.plan.resize(size_t(b.task + 1));
        b.triggers.clear();
        b.plan.push_back({tick + (!front ? 0 : ++ahead % 3 ? 20 : 80), Mission::Withdraw, x + int32_t(-dy * float(k % 5 - 2) * 900), y + int32_t(dx * float(k % 5 - 2) * 900), 0, 0, 900, 0, false, index}), b.wake = tick, ++k;
    }
    events.push_back({tick, h.name + " breaks away", -1, -1, int(h.side), x, y});
}

void Battle::staff(int index) {
    Headquarters& h = headquarters[size_t(index)];
    // Reports come in. Where our own men stand and see nobody, there is nobody.
    auto ours = [&](int32_t x, int32_t y, int reach) { return nearby(x * 10, y * 10, reach * 10, reach * 10, [&](int, const Quick& q) { return q.side == uint8_t(h.side) && q.flags & fEffective; }); };
    std::vector<int> stale;
    for (int j : work_.known) {
        const Company& c = companies[size_t(j)];
        if (c.side != h.side && c.knownTick >= 0 && (tick - c.knownTick > 600 || (tick - c.knownTick > 15 && ours(c.knownX / 10, c.knownY / 10, 400)))) stale.push_back(j);
    }
    for (int j : stale) forget(j);
    for (Guess& g : h.guesses) {
        if (g.dropped) continue;
        for (int j : work_.known) {
            const Company& c = companies[size_t(j)];
            if (c.side != h.side && std::abs(c.knownX / 10 - g.x) < 800 && std::abs(c.knownY / 10 - g.y) < 800) { g.dropped = true; break; }
        }
        g.dropped = g.dropped || ours(g.x, g.y, 400);
    }

    evening(index);
    if (h.step == Headquarters::Leaving) { h.look = tick + 60; return; }
    if (h.end && tick >= h.end && (h.awayX || h.awayY) && !h.asks) { retire(index, h.awayX, h.awayY), h.step = Headquarters::Leaving, h.options.clear(); return; }
    // Ordered back by the war above: no two opinions. Until the hour it holds as before.
    if (h.mission == Mission::Withdraw && tick >= h.start) { retire(index, h.goalX, h.goalY), h.step = Headquarters::Leaving, h.study = {}, h.options.clear(), h.look = tick + 30; return; }
    if (h.step == Headquarters::Weighing) {
        if (h.study.base) weigh(index);
        h.look = tick + 1;
        if (h.study.base) return;
        std::stable_sort(h.options.begin(), h.options.end(), [](const Option& a, const Option& b) { return a.score - a.price > b.score - b.price; });
        h.study = {};
        const Option& best = h.options[0];
        if (h.mission == Mission::Attack && best.score < (h.plays || h.asks ? -250 : -60)) {        // nothing looks worth it: gather and think again
            h.step = Headquarters::Watching, h.look = tick + 40;
            events.push_back({tick, h.name + " sees no good way forward and waits", -1, -1, int(h.side), h.goalX, h.goalY});
            return;
        }
        if (h.asks) {                                           // on the player's table until the staff thinks again
            h.step = Headquarters::Watching, h.decided = tick, ++h.rounds, h.look = tick + 60;
            events.push_back({tick, h.name + ": the staff proposes", -1, -1, int(h.side), h.goalX, h.goalY});
            return;
        }
        if (best.tasks.empty()) { h.step = Headquarters::Watching, h.look = tick + 25; return; }
        h.step = Headquarters::Telling, h.look = tick + (h.mission == Mission::Attack ? std::min(h.delay, std::max(10, best.start - 38 - tick)) : h.delay / 2);
        return;
    }
    if (h.step == Headquarters::Telling) {
        const Option chosen = h.options[0];
        // All whom it was for have been sent elsewhere by the player meanwhile, or kept: it thinks again, and nobody tells of what nobody does.
        if (keen && std::none_of(chosen.tasks.begin(), chosen.tasks.end(), [&](auto& t) { return plans(t.first) || chosen.name == "fall back to the next line"; })) { h.step = Headquarters::Watching, h.options.clear(), h.look = tick + 1; return; }
        if (chosen.name == "fall back to the next line") ++h.line;
        carryOut(index, chosen);
        h.step = Headquarters::Watching, h.look = tick + (h.mission == Mission::Attack ? 20 : 25);
        return;
    }

    h.look = tick + 5;
    if (h.mission == Mission::Attack) {
        if (tick < h.calm) { h.look = std::min(h.calm, tick + 30); return; }        // the player has broken it off
        if (const int sit = h.start - h.delay - kPrepare - 45; tick < sit) { h.look = sit; return; }
        // As long as somebody of ours is forming up or attacking, let him.
        bool taken = !known(h.side, h.goalX, h.goalY, 700);
        int there = 0;
        for (int n : h.battalions) {
            const Battalion& b = battalions[size_t(n)];
            for (int i : b.companies) there += effective(companies[size_t(i)]) && std::abs(companies[size_t(i)].x / 10 - h.goalX) < 600 && std::abs(companies[size_t(i)].y / 10 - h.goalY) < 600;
            if (b.held || std::none_of(b.companies.begin(), b.companies.end(), [&](int i) { return !companies[size_t(i)].gone(); })) continue;       // the player's, or nobody left
            for (size_t k = size_t(std::max(0, b.task)); k < b.plan.size(); ++k) {
                const Task& t = b.plan[k];
                if (t.by == index && t.mission == Mission::Attack && (int(k) > b.task || (b.phase < 2 && tick < (b.phase ? std::max(t.end, b.since + 110) : t.end)))) return;
            }
        }
        // Standing on the goal is not enough while the enemy sits all round it: then he is the goal, wherever he is thickest.
        // Who took the goal keeps it; the others go. Only what was seen in the last hour counts: a beaten company that has run
        // off is not worth an attack.
        struct Foe { float x, y, weight; uint32_t id; };
        std::vector<Foe> all;
        const Foe* next = nullptr;
        std::vector<int> stay;
        if (taken && there >= 3) {
            for (int j : work_.known) {
                const Company& e = companies[size_t(j)];
                if (e.side != h.side && e.knownTick >= 0 && tick - e.knownTick < 60) all.push_back({float(e.knownX) / 10, float(e.knownY) / 10, e.knownAs >= 0 ? worthOf(e.knownAs, 1, 1000) : 1.0f, e.id});
            }
            std::sort(all.begin(), all.end(), [](const Foe& a, const Foe& b) { return a.id < b.id; });
            float most = 0;
            for (const Foe& e : all) {
                if (std::hypot(e.x - float(h.goalX), e.y - float(h.goalY)) > 3500) continue;
                float w = 0;
                for (const Foe& f : all) w += f.weight * std::max(0.0f, 1 - std::hypot(e.x - f.x, e.y - f.y) / 1000);
                if (w > most) most = w, next = &e;
            }
            if (!next) { h.look = tick + 30; return; }          // done: hold it
            size_t able = 0;
            for (int n : h.battalions) {
                int at = 0, of = 0;
                for (int i : battalions[size_t(n)].companies) if (const Company& c = companies[size_t(i)]; effective(c)) ++of, at += std::abs(c.x / 10 - h.goalX) < 900 && std::abs(c.y / 10 - h.goalY) < 900;
                able += of > 1;
                if (at * 2 > of && stay.size() < 2) stay.push_back(n);
            }
            if (able <= stay.size() + 1) { h.look = tick + 30; return; }        // too few to do both
        }
        // The attack is over. If it took nothing, the troops are gathered and the guns fed before the next; after a second one
        // like it that takes hours.
        if (h.decided >= 0) {
            // Who found the way free and walked in has neither won nor lost anything: that is no attack, and nobody rests from it.
            bool gained = false, fought = false;
            for (int n : h.battalions) { const Battalion& b = battalions[size_t(n)]; if (b.tries && b.task >= 0 && size_t(b.task) < b.plan.size() && b.plan[size_t(b.task)].by == index && b.plan[size_t(b.task)].mission == Mission::Attack) fought = true, gained |= b.heart > 0; }
            // After an attack, won or lost, a division on foot digs in, feeds its guns and brings up the next regiment: some hours, more
            // if it was thrown back, and after the third time the better part of a day. Tanks go again as soon as they are filled up. Going on at once after a success was tried in eight wars
            // of fourteen days, seed by seed: 3,700 more Germans and 5,500 more Poles lost, and the front no further on.
            bool wheels = false;
            for (int n : h.battalions) wheels |= branchOf(*this, battalions[size_t(n)]) == Branch::Tank;
            h.decided = -1, h.gunners = tick;
            if (fought) h.failed = gained ? 0 : h.failed + 1;
            if (fought) h.rest = tick + (wheels ? h.failed > 1 ? 150 : h.failed ? 45 : 0 : h.failed > 2 ? 960 : h.failed > 1 ? 480 : h.failed ? 300 : 180);
        }
        // By day, if the way is free, on at once; and as long as that march meets nobody, let it go on.
        if (const int hour = tick % 1440; !next && hour > weather.dawn - 30 && hour < weather.dusk - 30 && follow(index)) return;
        // The rest is for those who attacked. While they dig in the regiments that have not been in go through them: at once if there is a success to use, an hour
        // and a half later if it failed and there are four of them to do it better, and not at all after a second failure.
        if (!h.failed || (h.failed == 1 && tick < h.rest)) {
            const auto tired = [&](const Battalion& b) { return (b.taken >= 0 && tick - b.taken < 180) || (b.stopped >= 0 && tick - b.stopped < 300); };
            int fresh = 0;
            std::vector<int> spent;
            for (int n : h.battalions) if (const Battalion& b = battalions[size_t(n)]; foot(branchOf(*this, b)) && !b.held) {
                if (tired(b)) spent.push_back(n);
                else for (int i : b.companies) if (const Company& c = companies[size_t(i)]; effective(c) && c.cohesion > 640) { ++fresh; break; }
            }
            if (tick < h.rest && (fresh < (h.failed ? 4 : 2) || (h.failed && tick < h.rest - 210))) return;
            for (int n : spent) if (std::find(stay.begin(), stay.end(), n) == stay.end()) stay.push_back(n);
        } else if (tick < h.rest) return;
        const int32_t gx = h.goalX, gy = h.goalY;
        if (next) h.goalX = int32_t(next->x), h.goalY = int32_t(next->y);
        attackOptions(index, stay);
        h.goalX = gx, h.goalY = gy;
    } else {
        if (h.decided < 0 && !h.rounds && !h.lines.empty() && occupy(index)) return;
        // Think again when he is close to the line and something has changed since the last time.
        if (h.decided >= 0 && tick - h.decided < 30) return;
        bool threat = false;
        for (const Line& l : h.lines) for (int k = 0; k <= 4 && !threat; ++k) threat = known(h.side, l.x0 + (l.x1 - l.x0) * k / 4, l.y0 + (l.y1 - l.y0) * k / 4, 1500);
        if (!threat) return;
        holdOptions(index);
    }
    if (h.options.empty() || (h.options.size() == 1 && h.options[0].tasks.empty())) { h.look = tick + 20; return; }
    if (!h.plays && !h.asks) {                                             // the rule of thumb has to do
        for (Option& o : h.options) o.score = o.quick;
        h.step = Headquarters::Weighing, h.look = tick + kThink / 2;
        return;
    }
    h.study.base = std::make_shared<Battle>(believed(h.side)), h.study.due = tick + (h.rounds || h.mission != Mission::Attack ? kThink : kPrepare);
    h.step = Headquarters::Weighing, h.look = tick + 1;
}
}  // namespace sim
