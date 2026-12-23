#include "stage.hpp"
#include "campaign/fights.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdlib>
#include <unordered_map>
#include <unordered_set>

namespace app {
namespace {
constexpr double kNear = 42e3;                                  // no closer, no companies: the divisions' counters say it all
constexpr size_t kMost = 28;                                    // divisions at a time
constexpr int kAhead = 10;                                      // minutes worked out in advance
uint32_t mix(uint32_t h) { h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
bool machines(const sim::CompanyType& t) { return t.vehicles[0].vehicle >= 0; }
}  // namespace

void Stage::init(map::World& world, const battlefield::Layout& layout, Game& g) {
    chart_ = std::make_unique<deploy::Chart>(world), layout_ = &layout;
    g.outfits.clear();
    static constexpr std::pair<const char*, sim::Branch> names[] = {{"Rifle", sim::Branch::Rifle}, {"Cavalry", sim::Branch::Cavalry}, {"MotorRifle", sim::Branch::MotorRifle}, {"MachineGun", sim::Branch::MachineGun}, {"AntiTank", sim::Branch::AntiTank}, {"AntiAir", sim::Branch::AntiTank},
        {"Artillery", sim::Branch::Artillery}, {"Tank", sim::Branch::Tank}, {"ArmouredCar", sim::Branch::ArmouredCar}, {"Tankette", sim::Branch::Tankette}, {"Engineer", sim::Branch::Engineer}, {"Train", sim::Branch::Train}};
    for (auto& k : layout.kinds) {
        Outfit o{k.name, k.weapons, k.vehicles, sim::Branch::Rifle, k.men, k.nation, k.service};
        for (auto& [n, b] : names) if (k.branch == n) o.branch = b;
        g.outfits.push_back(std::move(o));
    }
    behind_.init(world, *chart_, layout, g);
    quit_ = false;                                              // it may be the second war of this evening
    thread_ = std::thread([this] { work(); });
}
void Stage::stop() {
    behind_.stop();
    { std::lock_guard lock(mutex_); quit_ = true; }
    wake_.notify_all();
    if (thread_.joinable()) thread_.join();
    chart_.reset(), layout_ = nullptr;
}
void Stage::dress(Stand& s, const battlefield::Tie& t, const campaign::Campaign& c) const {
    const size_t n = s.now->companies.size();
    s.ids.assign(n, -1), s.outfits.assign(n, -1), s.nations.assign(n, 0);
    for (auto& h : t.shares) if (h.unit >= 0 && size_t(h.unit) < c.units.size()) {
        std::vector<std::string> notes;
        const deploy::Roll r = deploy::unfold(*layout_, c, h.unit, notes);
        for (size_t k = 0; k < h.companies.size(); ++k) if (const int i = h.companies[k]; i >= 0 && size_t(i) < n) {
            s.nations[size_t(i)] = c.units[size_t(h.unit)].nation;
            if (k >= h.numbers.size()) continue;                // a battle made by hand
            const int number = h.numbers[k];
            if (number < 0) continue;
            s.ids[size_t(i)] = h.troop >= 0 ? (Stand::kTroops + h.troop) * Stand::kIds + number : h.unit * Stand::kIds + number;
            // Tanks burn by the kinds the battle knows, so they are drawn as those.
            if (h.troop < 0 && size_t(number) < r.companies.size() && !machines(sim::types[s.now->companies[size_t(i)].type])) s.outfits[size_t(i)] = int16_t(r.companies[size_t(number)].kind);
        }
    }
}
void Stage::clear(Game& g) {
    behind_.clear();
    std::lock_guard lock(mutex_);
    for (auto& s : shows_) s->over = true;
    shows_.clear(), rails_.clear(), fought_.clear(), hour_ = -1;
    g.transports.clear();
    std::erase_if(g.stands, [](const Stand& s) { return !s.fought; });
}

// The battalions a division has from its corps and army.
static std::vector<int> lent(const campaign::Campaign& c, int unit) {
    std::vector<int> v;
    for (size_t i = 0; i < c.troops.size(); ++i) if (c.troops[i].with == unit && c.troops[i].men > 0 && c.hour >= c.troops[i].there) v.push_back(int(i));
    return v;
}

// The same stand with some of its companies only, frozen as it is.
template <class F> static Stand part(const Stand& f, int key, F stays) {
    Stand s = f;
    auto now = std::make_shared<sim::Battle>(*f.now);
    for (size_t i = 0; i < now->companies.size(); ++i) {
        sim::Company& m = now->companies[i];
        if (!stays(i)) m.state = sim::State::Gone;
        else if (m.state == sim::State::Left) m.state = sim::State::Ready;
        m.fired = m.moving = false, m.path.clear();
    }
    auto before = std::make_shared<sim::Battle>(*now);
    --before->tick;
    s.key = key, s.before = std::move(before), s.now = std::move(now), s.between = 1, s.fought = false;
    return s;
}
// A division's companies out of a battle, standing where it has just left them. The battle may be over, or go on without them.
static Stand leaver(const Stand& f, const campaign::Campaign& c, int unit) {
    return part(f, unit | 1 << 23, [&](size_t i) {
        const int32_t id = i < f.ids.size() ? f.ids[i] : -1, who = id / Stand::kIds, troop = who - Stand::kTroops;
        return id >= 0 && (who == unit || (troop >= 0 && size_t(troop) < c.troops.size() && c.troops[size_t(troop)].with == unit));
    });
}

std::shared_ptr<Stage::Show> Stage::open(const campaign::Campaign& c, int unit, bool away) {
    const campaign::Unit& u = c.units[size_t(unit)];
    auto s = std::make_shared<Show>();
    std::vector<std::string> notes;
    s->unit = unit, s->type = u.type, s->away = away, s->ground = c.ground, s->roll = deploy::unfold(*layout_, c, unit, notes), s->lent = lent(c, unit);
    const auto ours = battlefield::camps(c)[c.player] ? sim::Side::Poland : sim::Side::Germany;
    s->side = u.nation == c.player || c.friends(u.nation, c.player) ? ours : ours == sim::Side::Germany ? sim::Side::Poland : sim::Side::Germany;
    s->stand.key = unit, s->stand.name = u.name;
    for (size_t k = 0; k < s->roll.companies.size(); ++k) {
        const deploy::Company& m = s->roll.companies[k];
        s->stand.ids.push_back(m.troop >= 0 ? (Stand::kTroops + m.troop) * Stand::kIds + m.number : unit * Stand::kIds + int(k)), s->stand.outfits.push_back(int16_t(m.kind)), s->stand.nations.push_back(u.nation);
    }
    return s;
}

void Stage::update(View& v, Game& g, const campaign::Campaign& c, const std::function<int(int)>& known, const std::function<bool(int)>& fights) {
    if (!chart_) return;
    const double minutes = g.minutes();
    const int tick = int(std::floor(minutes));
    const auto& gr = *c.ground;
    // Who is near: by where the theatre has them.
    struct Near { double d; int unit; };
    std::vector<Near> near;
    if (v.camera.dist < kNear) {
        const double reach = v.camera.dist * 1.3 + 12e3;
        for (size_t i = 0; i < c.units.size(); ++i) {
            const campaign::Unit& u = c.units[i];
            if (u.gone_() || u.cell < 0 || u.been.empty() || u.train == campaign::Rail::Riding || u.state == campaign::State::OnShip) continue;
            double x = gr.mapX(u.cell), y = gr.mapY(u.cell);
            if (u.next >= 0) x += (gr.mapX(u.next) - x) * u.gone / 1000, y += (gr.mapY(u.next) - y) * u.gone / 1000;
            double d = std::hypot(x - v.camera.x, y - v.camera.y);
            // In peace its regiments lie in towns of their own, up to a day's march away.
            if (u.been.back().kind == campaign::Post::Garrison) if (const auto it = layout_->quarters.find(u.id); it != layout_->quarters.end()) for (auto& q : it->second) d = std::min(d, std::hypot(q.x - v.camera.x, q.y - v.camera.y));
            if (d < reach) near.push_back({d, int(i)});
        }
        std::sort(near.begin(), near.end(), [](const Near& a, const Near& b) { return a.d != b.d ? a.d < b.d : a.unit < b.unit; });
        if (near.size() > kMost) near.resize(kMost);
    }
    // Trains are spread along a hundred kilometres of line: a division counts if any square it has passed is near.
    std::vector<std::shared_ptr<Rail>> rails;
    if (v.camera.dist < 15e3) for (size_t i = 0; i < c.units.size(); ++i) {
        const campaign::Unit& u = c.units[i];
        if (u.train < campaign::Rail::Loading || u.gone_() || known(int(i)) < 600) continue;
        bool here = false;
        for (auto& p : u.been) here |= std::hypot(gr.mapX(p.cell) - v.camera.x, gr.mapY(p.cell) - v.camera.y) < 35e3;
        if (!here) continue;
        std::shared_ptr<Rail> r;
        for (auto& o : rails_) if (o->unit.id == u.id) r = o;
        if (!r) r = std::make_shared<Rail>();
        if (hour_ != c.hour || r->unit.id.empty()) { std::lock_guard lock(mutex_); r->unit = u, r->motor = c.types[size_t(u.type)].motorised, r->armour = c.types[size_t(u.type)].tanks > 40; }
        rails.push_back(std::move(r));
    }
    // Which divisions a stand has companies of.
    auto holds = [](const Stand& s, int unit) { return std::any_of(s.ids.begin(), s.ids.end(), [&](int32_t id) { return id >= 0 && id / Stand::kIds == unit; }); };
    std::vector<std::shared_ptr<Show>> next;
    int opened = 0;
    for (auto& n : near) {
        const bool away = fights(n.unit);
        const std::vector<int> with = lent(c, n.unit);
        std::shared_ptr<Show> s, was;                           // the same picture going on; or another one of the same division
        for (auto& o : shows_) if (o->unit == n.unit) {
            if (!s && o->type == c.units[size_t(n.unit)].type && o->away == away && o->lent == with) s = o;
            else was = o;
        }
        if (!s) {
            if (opened >= 8 && !was) { g.loading = true; continue; }    // the others in the next frames
            s = open(c, n.unit, away), ++opened;
            // Until this one can be seen the division stays as it was: as it stood here, or in the battle it comes out of.
            if (was) s->former = was->former;
            if (was && was->stand.now) s->former = {was->stand}, s->former[0].between = 1;
            if (!away) for (auto& f : fought_) if (holds(f, n.unit)) { s->former.push_back(leaver(f, c, n.unit)); break; }
        }
        s->unwanted = 0, next.push_back(std::move(s));
    }
    const size_t wanted = next.size();
    for (auto& o : shows_) if (std::none_of(next.begin(), next.end(), [&](auto& q) { return q->unit == o->unit; })) {        // stays a little, in case he comes back
        const campaign::Unit& u = c.units[size_t(o->unit)];
        if ((o->unwanted += v.dt) < 6 && !u.gone_() && u.state != campaign::State::OnShip && o->away == fights(o->unit) && u.type == o->type && next.size() < std::max(wanted, kMost) + 8) next.push_back(o);
    }
    fought_.clear();
    for (auto& s : g.stands) if (s.fought) fought_.push_back(s);
    std::erase_if(g.stands, [](const Stand& s) { return !s.fought; });
    if (!opened) g.loading = false;
    {
        std::lock_guard lock(mutex_);
        for (auto& o : shows_) if (std::find(next.begin(), next.end(), o) == next.end()) o->over = true;
        shows_ = std::move(next), hour_ = c.hour, tick_ = tick, rails_ = std::move(rails), ground_ = c.ground;
        g.transports.clear();
        for (auto& r : rails_) {
            if (r->tick < tick - 1) g.loading = true;
            for (Transport t : r->made) t.between = r->tick == tick ? float(minutes - tick) : 1.0f, g.transports.push_back(std::move(t));
        }
        for (auto& s : shows_) {
            const campaign::Unit& u = c.units[size_t(s->unit)];
            const int seen = known(s->unit);
            if (s->news.hour != c.hour || s->news.seen != seen) {
                s->news = {u, c.hour, seen, std::max(1, c.types[size_t(u.type)].men), u.assault >= 0 || u.lost > 0 || (c.war(u.nation) && c.hostileNear(u.cell, u.nation) > 0), c.types[size_t(u.type)].kind == campaign::Type::Fortress}, s->fresh = true;
            }
            s->wanted = tick, s->lookX = v.camera.x, s->lookY = v.camera.y;
            if (std::hypot(s->lookX - s->sawX, s->lookY - s->sawY) > 4000) s->leapt = !s->ready.empty() && !u.been.empty() && u.been.back().kind == campaign::Post::Garrison, s->sawX = s->lookX, s->sawY = s->lookY;
            if (s->leapt) g.loading = true;
            // The pair around this moment; what was before it is not wanted any more.
            size_t at = s->ready.size();
            for (size_t k = 0; k + 1 < s->ready.size(); ++k) if (s->ready[k].battle->tick == tick && s->ready[k + 1].battle->tick == tick + 1 && s->ready[k].scene.x == s->ready[k + 1].scene.x && s->ready[k].scene.y == s->ready[k + 1].scene.y) at = k;
            if (at < s->ready.size()) {
                if (at) s->ready.erase(s->ready.begin(), s->ready.begin() + long(at));
                s->stand.before = s->ready[0].battle, s->stand.now = s->ready[1].battle, s->stand.scene = s->ready[1].scene, s->stand.between = float(minutes - tick), s->stand.contact = s->news.contact;
            } else {
                while (s->ready.size() > 1 && s->ready.front().battle->tick < tick) s->ready.pop_front();
                s->stand.between = 1, g.loading = true;         // not ready: whoever was shown stands still
            }
            if (!s->former.empty()) {                           // its battle may still be in the making
                const bool drawn = !s->away || (s->waits += v.dt) > 15 || std::any_of(fought_.begin(), fought_.end(), [&](const Stand& f) { return holds(f, s->unit) || f.ids.empty(); });
                if (s->stand.now && drawn) s->former.clear();
                else if (drawn && s->away && !s->parted) {      // the battle has its companies; its staffs and columns are not ready yet
                    s->parted = true;
                    for (Stand& f : s->former) f = part(f, f.key, [&](size_t i) { return i < f.outfits.size() && f.outfits[i] >= 0 && !layout_->kinds[size_t(f.outfits[i])].service.empty(); });
                }
                g.stands.insert(g.stands.end(), s->former.begin(), s->former.end());
            }
            if (s->stand.now && s->former.empty()) g.stands.push_back(s->stand);
        }
    }
    wake_.notify_one();
    behind_.update(v, g, c, known);
    // WW2_STANDS: who can be seen where, for taking pictures.
    static const bool tell = std::getenv("WW2_STANDS");
    static int told = -1;
    static double toldX = 0, toldY = 0;
    if (std::hypot(v.camera.x - toldX, v.camera.y - toldY) > 4000) told = -1, toldX = v.camera.x, toldY = v.camera.y;
    if (tell) {                                                 // nobody who was here a frame ago may be missing now, unless the camera has left him or he is no more
        static std::unordered_map<int, int> had;                // [division]: fighting companies in sight
        static std::unordered_set<int> seen;
        std::unordered_map<int, int> have;
        for (const Stand& s : g.stands) for (size_t i = 0; i < s.ids.size() && i < s.now->companies.size(); ++i) if (s.ids[i] >= 0 && s.ids[i] / Stand::kIds < Stand::kTroops && !s.now->companies[i].gone() && !(s.fought ? false : i < s.outfits.size() && s.outfits[i] >= 0 && !layout_->kinds[size_t(s.outfits[i])].service.empty())) ++have[s.ids[i] / Stand::kIds];
        for (auto& [unit, n] : had) if (const campaign::Unit& u = c.units[size_t(unit)]; seen.count(unit) && std::any_of(near.begin(), near.end(), [&](const Near& q) { return q.unit == unit; }) && !u.gone_()) {
            const int now = have.count(unit) ? have[unit] : 0;
            if (now * 2 < n) printf("%02d:%02d MISSING %s: %d companies, a frame ago %d\n", tick / 60, tick % 60, u.name.c_str(), now, n);
            else if (now > n * 3 / 2 && n > 20) printf("%02d:%02d TWICE %s: %d companies, a frame ago %d\n", tick / 60, tick % 60, u.name.c_str(), now, n);
        }
        static std::string was;                                 // the stands with fighting going on
        std::string is;
        for (const Stand& s : g.stands) if (s.fought) is += " " + std::to_string(s.key - Stand::kBattle) + ":" + s.name + "(" + std::to_string(s.now->companies.size()) + ")" + (s.now.get() == g.now() ? " on the table" : "");
        if (is != was) printf("%02d:%02d battles in sight:%s\n", tick / 60, tick % 60, is.c_str()), was = is;
        seen.clear();
        for (auto& q : near) seen.insert(q.unit);
        had = std::move(have);
    }
    if (tell && !g.loading && told != tick) {
        int companies = 0, men = 0, close = 0;
        for (const Stand& s : g.stands) for (auto& m : s.now->companies) if (!m.gone()) ++companies, men += m.men, close += std::hypot(s.scene.x + m.x / 10.0 - v.camera.x, s.scene.y + m.y / 10.0 - v.camera.y) < 7200 ? m.men : 0;
        printf("%02d:%02d %zu stands, %d companies, %d men; %d men within 7 km\n", tick / 60, tick % 60, g.stands.size(), companies, men, close);
    }
    if (tell && !g.loading && told != tick) for (const Thing& t : g.things) if (t.z > 0 || t.pitch != 0) {
        double lon, lat;
        map::unproject(t.x, t.y, lon, lat), printf("%02d:%02d %.4f:%.4f %s in flight, %.0f m up\n", tick / 60, tick % 60, lon, lat, t.name.c_str(), t.z);
    }
    if (tell && !g.loading && told != tick) for (const Stand& s : g.stands) {
        for (size_t i = 0; i < s.now->companies.size(); i += s.fought ? 1000 : s.key == Stand::kLife || *std::getenv("WW2_STANDS") == 'a' ? 1 : 9) {
            const sim::Company& m = s.now->companies[i];
            double lon, lat;
            double x = s.scene.x + m.x / 10.0, y = s.scene.y + m.y / 10.0;
            for (auto& o : g.others) if (o.stand == s.key && o.mark.company == int(i)) x = o.x, y = o.y;       // as drawn
            map::unproject(x, y, lon, lat);
            printf("%02d:%02d %.4f:%.4f %s, %d men, %s%s\n", tick / 60, tick % 60, lon, lat, m.name.c_str(), m.men, m.gone() ? "gone" : m.moving ? "marching" : m.path.empty() ? "standing" : "halted", s.contact ? ", in contact" : "");
        }
    }
    if (!g.loading) told = tick;
}

// ---- The thread ------------------------------------------------------------------------------------------------
void Stage::work() {
    std::unique_lock lock(mutex_);
    while (!quit_) {
        std::shared_ptr<Rail> late;
        for (auto& r : rails_) if (r->tick != tick_) late = r;
        if (late) {
            Rail r = *late;
            const int tick = tick_;
            const auto ground = ground_;
            lock.unlock();
            trains(r, *ground, tick);
            lock.lock();
            late->made = std::move(r.made), late->tick = tick;
        }
        std::shared_ptr<Show> s;
        int most = 0;                                           // whoever lacks most; the nearer first
        for (auto& o : shows_) {
            const int have = o->ready.empty() ? o->wanted - 1000 : o->ready.back().battle->tick, lack = o->wanted + kAhead - have;
            const int end = o->ready.empty() ? 1 << 30 : 0;
            if (o->leapt && most < 2000) most = 2000, s = o;
            else if (lack > most && (end || !o->division || have < o->division->until(o->news.hour))) most = lack, s = o;
        }
        if (!s) { if (!late) wake_.wait(lock); continue; }
        if (s->fresh) s->now = s->news, s->fresh = false;
        s->atX = s->lookX, s->atY = s->lookY;
        const bool leapt = s->leapt;
        const int wanted = s->wanted;
        int last = s->ready.empty() ? -1 : s->ready.back().battle->tick;
        lock.unlock();
        std::vector<Frame> made;
        // Looking at another of its towns: the minutes worked out in advance show the first one. A day in the barracks is the same whoever comes when, so it may begin again.
        bool again = false;
        if (leapt && s->division) {
            double least = 1e18, x = 0, y = 0;
            for (auto& q : s->division->bodies()) if (const double e = std::hypot(q.at.x - s->atX, q.at.y - s->atY); q.here && e < least) least = e, x = q.at.x, y = q.at.y;
            const double side = s->battle.ground.w * s->battle.ground.cell;
            again = least < 1e18 && s->placed && (std::fabs(x - s->scene.x - side / 2) > 8000 || std::fabs(y - s->scene.y - side / 2) > 8000);
            if (again) s->division = std::make_unique<deploy::Division>(*chart_, s->ground, deploy::Roll(s->division->roll()), s->now.unit), s->last = {}, last = -1;
        }
        if (leapt && !again) { lock.lock(), s->leapt = false; continue; }
        if (!s->division) s->division = std::make_unique<deploy::Division>(*chart_, s->ground, std::move(s->roll), s->now.unit);
        s->division->hear(s->now.unit);
        auto keep = [&] { made.push_back({std::make_shared<const sim::Battle>(s->battle), s->scene}), s->last = made.back(); };
        // Whoever fell behind a fast clock goes there without showing every minute.
        int tick = last < 0 || last < wanted - 2 ? wanted : last + 1;
        for (int k = 0; k < 4 && tick <= s->division->until(s->now.hour); ++k, ++tick) {
            const scenario::Scene was = s->scene;
            minute(*s, tick);
            if (s->last.battle && s->last.battle->tick == tick - 1 && (was.x != s->scene.x || was.y != s->scene.y)) {        // the same minute on the old ground closes the old pair
                sim::Battle there = s->battle;
                there.ground = s->last.battle->ground, there.rail = s->last.battle->rail;
                for (auto& m : there.companies) m.x += int32_t((s->scene.x - was.x) * 10), m.y += int32_t((s->scene.y - was.y) * 10);
                made.push_back({std::make_shared<const sim::Battle>(std::move(there)), was});
            }
            keep();
        }
        lock.lock();
        if (leapt) s->leapt = std::hypot(s->lookX - s->atX, s->lookY - s->atY) > 4000;
        if (!s->over) {
            if (again || made.empty() || made.front().battle->tick != last + 1) s->ready.clear();
            for (auto& f : made) s->ready.push_back(std::move(f));
            if (made.empty()) wake_.wait(lock);
        }
    }
}

void Stage::trains(Rail& r, const campaign::Ground& ground, int tick) {
    r.made.clear();
    uint32_t who = 2166136261u;
    for (unsigned char k : r.unit.id) who = (who ^ k) * 16777619u;
    std::shared_ptr<const deploy::Way> last;
    std::shared_ptr<const std::vector<std::pair<double, double>>> line;
    for (auto& t : deploy::trains(*chart_, ground, r.unit, tick)) {
        if (t.line != last) {
            auto l = std::make_shared<std::vector<std::pair<double, double>>>();
            for (auto& p : t.line->p) l->push_back({p.x, p.y});
            last = t.line, line = std::move(l);
        }
        Transport o;
        o.key = int(who % 1000000) * 64 + t.number, o.name = r.unit.name, o.line = line, o.before = t.before, o.now = t.now, o.nation = r.unit.nation;
        // Most trains carry foot soldiers with their horses and wagons; the rest what its kind of division has. Invented.
        const uint32_t luck = mix(who + uint32_t(t.number)) % 10;
        o.load = r.armour ? luck < 4 ? Transport::Tanks : luck < 8 ? Transport::Lorries : Transport::Men : r.motor ? luck < 6 ? Transport::Lorries : luck < 8 ? Transport::Guns : Transport::Men : luck < 5 ? Transport::Men : luck < 8 ? Transport::Horses : Transport::Guns;
        r.made.push_back(std::move(o));
    }
}

void Stage::minute(Show& s, int tick) {
    deploy::Division& d = *s.division;
    d.to(tick);
    const deploy::Roll& r = d.roll();
    const campaign::Unit& u = s.now.unit;
    sim::Battle& b = s.battle;
    // The ground lies around the middle of those in the field, and moves on with them in steps.
    double x = 0, y = 0, n = 0;
    const bool peace = d.post().kind == campaign::Post::Garrison;
    if (peace) {                                                // of a division in several towns only the one he is looking at
        double least = 1e18;
        for (auto& q : d.bodies()) if (const double e = std::hypot(q.at.x - s.atX, q.at.y - s.atY); q.here && e < least) least = e, x = q.at.x, y = q.at.y, n = 1;
    } else for (auto& q : d.bodies()) if (q.here) x += q.at.x, y += q.at.y, ++n;
    if (n) x /= n, y /= n;
    else x = s.ground->mapX(u.cell), y = s.ground->mapY(u.cell);
    const double side = b.ground.w * b.ground.cell;
    if (!s.placed || std::fabs(x - s.scene.x - side / 2) > 8000 || std::fabs(y - s.scene.y - side / 2) > 8000) chart_->ground(x, y, 3, b.ground, s.scene), b.rail = chart_->trainLine(b.ground, s.scene);
    if (!s.placed) {
        s.placed = true;
        for (auto& g : r.groups) {
            sim::Battalion t;
            t.name = g.name + " " + u.name, t.side = s.side;
            b.battalions.push_back(std::move(t));
        }
        for (auto& c : r.companies) b.add(sim::types[c.type].name, c.name, c.group, 0, 0, u.experience, 0);
        b.seed = uint64_t(s.unit) + 1;
    }
    b.tick = tick;
    const campaign::Post& p = d.post();
    const bool line = p.kind == campaign::Post::Line || p.kind == campaign::Post::Assault;
    const float have = std::clamp(float(u.men) / float(s.now.paper), 0.02f, 1.0f), armour = r.tanks ? std::clamp(float(u.tanks) / float(r.tanks), 0.0f, 1.0f) : 1.0f;
    std::vector<deploy::Point> way;
    for (size_t i = 0; i < b.companies.size(); ++i) {
        sim::Company& m = b.companies[i];
        const deploy::Company& c = r.companies[i];
        const deploy::Division::Body& q = d.bodies()[i];
        const sim::CompanyType& t = sim::types[m.type];
        const uint32_t luck = mix(uint32_t(s.unit) * 977 + uint32_t(i) + 1), roll = mix(luck ^ uint32_t(tick) * 2654435761u);
        if (!q.here || (peace && std::hypot(q.at.x - x, q.at.y - y) > 16e3) || (b.rail.empty() && t.branch == sim::Branch::Train) || (s.away && c.fights)) { m.state = sim::State::Gone, m.moving = m.fired = false, m.path.clear(); continue; }
        const bool back = m.state == sim::State::Gone || m.men == 0 || !b.companies[i].updated;
        m.state = sim::State::Ready, m.updated = tick;
        const int32_t wasX = m.x, wasY = m.y;
        m.x = int32_t(std::lround((q.at.x - s.scene.x) * 10)), m.y = int32_t(std::lround((q.at.y - s.scene.y) * 10));
        m.faceX = int32_t(q.face.x * 1000), m.faceY = int32_t(q.face.y * 1000);
        m.moving = q.moving, m.order = q.drill && q.moving ? sim::Order::Assault : q.moving || q.column ? sim::Order::Move : sim::Order::Hold;
        m.path.clear(), m.goalX = m.x, m.goalY = m.y;
        if (q.moving || q.column) {
            d.ahead(int(i), 2500, way);
            for (size_t k = way.size(); k-- > 0;) m.path.push_back(int32_t(std::lround(way[k].x - s.scene.x))), m.path.push_back(int32_t(std::lround(way[k].y - s.scene.y)));
            if (!m.path.empty()) m.goalX = m.path[0] * 10, m.goalY = m.path[1] * 10;
        }
        m.dug = int16_t(!q.settled ? 0 : r.origin == u.cell && size_t(c.group) < r.stations.size() && r.stations[size_t(c.group)].line ? std::max<int>(u.dug, 800) : line ? int(u.dug) : 0), m.cohesion = u.cohesion, m.fatigue = u.fatigue, m.seen = int16_t(s.now.seen);
        // Works and wire, as he would have them in a battle: looked for where he comes to stand, and once an hour, for days of digging bring wire.
        if (!m.dug || p.kind == campaign::Post::Assault) m.works = m.wire = 0, m.posts = 0;
        else if (back || m.x != wasX || m.y != wasY || int(luck % 60) == tick % 60) {
            const auto job = r.groups[size_t(c.group)].job;
            m.works = 0, m.posts = 0, m.wire = m.dug >= 950 && (job == deploy::Group::Line || job == deploy::Group::Machine) ? 1000 : 0;
            if (c.troop < 0) deploy::behindWalls(m, r, s.now.fortress, r.groups[size_t(c.group)], q.at);
        }
        if (m.works) m.dug = std::max<int16_t>(m.dug, 900);
        // The hour's losses show one company after the other.
        if (back || int(luck % 60) == tick % 60) {
            const int men = c.kind >= 0 ? layout_->kinds[size_t(c.kind)].men : t.men;
            m.men = m.start = q.men > 0 ? int16_t(std::min(q.men, men)) : int16_t(std::max(4.0f, std::round(float(men) * (c.troop >= 0 ? c.strength : have))));       // what a battle left of it, until it has been made up
            int kinds[sim::kKinds] = {};
            if (c.kind >= 0) {                                  // "Panzer II:5,Panzer III:6"
                const std::string& w = layout_->kinds[size_t(c.kind)].vehicles;
                size_t at = 0;
                for (int k = 0; k < sim::kKinds && (at = w.find(':', at)) != std::string::npos; ++k, ++at) kinds[k] = std::atoi(w.c_str() + at + 1);
            } else for (int k = 0; k < sim::kKinds; ++k) kinds[k] = t.vehicles[k].vehicle >= 0 ? t.vehicles[k].count : 0;
            const float share = t.branch == sim::Branch::Tank || t.branch == sim::Branch::Tankette ? c.troop >= 0 ? 1 : armour : 1;
            for (int k = 0; k < sim::kKinds; ++k) m.running[k] = int16_t(std::lround(float(kinds[k]) * share));
            deploy::running(c, m.running);
        }
        // Indoors nobody can see them; src/units shows of a company without men only its sign.
        if (peace && q.out <= 0) m.men = 0, std::fill(std::begin(m.running), std::end(m.running), int16_t(0));
        // Only until every fight is fought by companies: those in touch with the enemy fire as often as the theatre's hour went.
        m.fired = m.aimed = false, m.suppression = 0;
        if (!s.now.contact || !line || !q.settled) continue;
        const auto job = r.groups[size_t(c.group)].job;
        const float often = u.assault >= 0 ? 0.4f : u.lost > 0 ? 0.3f : 0.03f;
        m.suppression = int16_t(often * 300);
        if (!c.fights || machines(t) != (job == deploy::Group::Tanks) || float(roll >> 8) / 16777216.0f > often) continue;
        const double far = t.branch == sim::Branch::Artillery ? 5200 : 700, across = (double(roll & 255) / 255 - 0.5) * 600;
        m.fired = m.aimed = true, m.aimX = int32_t(m.x / 10 + q.face.x * far - q.face.y * across), m.aimY = int32_t(m.y / 10 + q.face.y * far + q.face.x * across);
        for (auto& a : m.ammo) a = int16_t(a > 1 ? a - 1 : 900);
    }
}
}  // namespace app
