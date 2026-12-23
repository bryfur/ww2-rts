#include "behind.hpp"
#include <algorithm>
#include <cmath>
#include <unordered_map>
#include <utility>

namespace app {
namespace {
constexpr double kNear = 14e3, kReach = 7600, kThings = 6000;                   // the camera's distance; how far round it anybody is shown: src/units draws nobody beyond 7.2 km
}

void Behind::init(map::World& world, deploy::Chart& chart, const battlefield::Layout& layout, Game& g) {
    quit_ = false, world_ = &world, chart_ = &chart, layout_ = &layout, outfit_ = int(g.outfits.size());
    for (auto& f : deploy::folk) g.outfits.push_back({f.name, f.weapons, f.vehicles, sim::Branch::Rifle, f.men, 0, f.service});
    // On an airfield stand three or four light guns and not a whole company with its lorries.
    guns_.assign(layout.kinds.size(), 0);
    for (size_t k = 0; k < layout.kinds.size(); ++k) if (const auto& q = layout.kinds[k]; q.branch == "AntiAir" && q.weapons.find(',') != std::string::npos) {
        const std::string gun = q.weapons.substr(q.weapons.find(',') + 1);
        guns_[k] = int(g.outfits.size()), g.outfits.push_back({q.name, "rifles:12," + gun.substr(0, gun.find(':')) + ":4", "lorry:4", sim::Branch::Artillery, 40, q.nation, ""});
    }
    thread_ = std::thread([this] { work(); });
}
void Behind::stop() {
    { std::lock_guard lock(mutex_); quit_ = true; }
    wake_.notify_all();
    if (thread_.joinable()) thread_.join();
    chart_ = nullptr, layout_ = nullptr;
}
void Behind::clear() {
    std::lock_guard lock(mutex_);
    news_.reset(), camps_.reset(), ready_.clear(), fresh_ = anew_ = true, leapt_ = false, wanted_ = -1, hour_ = -1, x_ = 1e18, losses_ = {}, stand_ = {}, laid_.reset();
    if (world_ && lies_) lies_.reset(), world_->setPlots(nullptr);
}

void Behind::update(View& v, Game& g, const campaign::Campaign& c, const std::function<int(int)>& known) {
    if (!chart_) return;
    const bool hour = hour_ != c.hour;
    hour_ = c.hour;
    g.things.clear(), g.elsewhere.clear();
    if (v.camera.dist > kNear) {                                // nobody could be seen
        std::lock_guard lock(mutex_);
        wanted_ = -1, ready_.clear(), stand_ = {}, x_ = 1e18;
        return;
    }
    const double minutes = g.minutes();
    const int tick = int(std::floor(minutes));
    const bool moved = std::hypot(v.camera.x - x_, v.camera.y - y_) > 4000;
    std::shared_ptr<const deploy::Glimpse> news;                // only taken down here: who goes where is worked out by the thread
    if (hour || moved) news = std::make_shared<const deploy::Glimpse>(deploy::glimpse(c, losses_, v.camera.x, v.camera.y, known, g.everything, layout_)), x_ = v.camera.x, y_ = v.camera.y;
    std::lock_guard lock(mutex_);
    if (laid_ != lies_) world_->setPlots(lies_ = laid_), g.loading = true;
    if (news) news_ = std::move(news), fresh_ = true, leapt_ |= moved;
    ground_ = c.ground, player_ = c.player, ours_ = g.player, friends_ = c.nations[c.player].friends, wanted_ = tick, atX_ = v.camera.x, atY_ = v.camera.y;
    size_t at = ready_.size();
    for (size_t k = 0; k + 1 < ready_.size(); ++k) if (ready_[k].battle->tick == tick && ready_[k + 1].battle->tick == tick + 1 && ready_[k].made == ready_[k + 1].made) at = k;
    if (at < ready_.size()) {
        ready_.erase(ready_.begin(), ready_.begin() + long(at));
        const Frame &a = ready_[0], &b = ready_[1];
        stand_.key = Stand::kLife, stand_.before = a.battle, stand_.now = b.battle, stand_.scene = b.scene, stand_.ids = b.ids, stand_.outfits = b.outfits, stand_.nations = b.nations;
        stand_.between = float(minutes - tick);
    } else {
        stand_.between = stand_.now ? float(std::clamp(minutes - (stand_.now->tick - 1), 0.0, 1.0)) : 1.0f, g.loading = true;       // whoever was shown finishes his minute and stands still
        while (ready_.size() > 1 && ready_.front().battle->tick < tick - 1) ready_.pop_front();
    }
    if (leapt_ || serving_) g.loading = true;                   // those shown are of another place
    if (stand_.now) g.stands.push_back(stand_);
    if (camps_) {
        g.elsewhere = camps_->elsewhere;
        auto close = [&](deploy::Point p) { return std::fabs(p.x - v.camera.x) < kThings && std::fabs(p.y - v.camera.y) < kThings; };
        for (auto& t : camps_->things) if (close(t.at)) g.things.push_back({t.id, t.at.x, t.at.y, t.yaw, 0, 0, 0, t.name, t.nation});
        deploy::Flown f;
        for (auto& p : camps_->planes) if (deploy::where(p, minutes * 60, f) && close(f.at)) g.things.push_back({p.id, f.at.x, f.at.y, f.yaw, f.z, f.pitch, f.roll, p.name, p.nation});
    }
    wake_.notify_one();
}

void Behind::work() {
    std::shared_ptr<const deploy::Camps> camps;
    const deploy::Camps none;
    std::unique_lock lock(mutex_);
    while (!quit_) {
        const int last = ready_.empty() ? -1 : ready_.back().battle->tick;
        // The minutes of an hour are worked out when the war has come to it: later ones might know of other columns.
        const int next = leapt_ || last < 0 || last < wanted_ - 2 || last > wanted_ + kAhead + 2 ? wanted_ : last + 1;
        if (wanted_ < 0 || !ground_ || (next > wanted_ + kAhead && !anew_ && !leapt_)) { wake_.wait(lock); continue; }
        const bool fresh = fresh_, anew = anew_ || !rear_;
        const auto news = news_;
        const auto ground = ground_;
        const double x = atX_, y = atY_;
        fresh_ = anew_ = false, serving_ = std::exchange(leapt_, false);
        lock.unlock();
        if (anew) rear_ = std::make_unique<deploy::Rear>(*chart_, ground), past_.clear(), plots_.clear(), planned_.reset();
        while (!past_.empty() && past_.front().first < next - 2) past_.pop_front();
        for (auto& [minute, was] : past_) if (minute == next) { rear_ = std::make_unique<deploy::Rear>(*was); break; }
        while (!past_.empty() && past_.back().first >= next) past_.pop_back();
        if ((fresh || anew) && news) {
            auto streams = deploy::behind(*news, *layout_, kReach + 9000);
            camps = std::make_shared<const deploy::Camps>(deploy::camps(*chart_, *news, *layout_, streams, world_->bases, kReach));
            // What has been mown stays so, whoever leaves; a meadow may have to become larger.
            bool other = false;
            for (auto& p : camps->plots) {
                auto it = std::find_if(plots_.begin(), plots_.end(), [&](auto& q) { return q.x == p.x && q.y == p.y && q.kind == p.kind; });
                if (it == plots_.end()) plots_.push_back(p), other = true;
                else if (it->along < p.along) *it = p, other = true;
            }
            if (other) planned_ = world_->plan(plots_, planned_);
            rear_->hear(std::move(streams), next);
        }
        minute(next, x, y, camps ? *camps : none);
        past_.emplace_back(next, std::make_unique<deploy::Rear>(*rear_));
        Frame f{std::make_shared<const sim::Battle>(battle_), scene_, made_, {}, {}, {}};
        for (auto& q : slots_) f.ids.push_back(-1 - made_), f.outfits.push_back(int16_t(q.look < 0 ? outfit_ : outfitOf(q.look))), f.nations.push_back(uint8_t(q.look < 0 ? 0 : q.look % 256));
        lock.lock();
        serving_ = false;
        if (wanted_ < 0 || anew_) continue;
        camps_ = camps, laid_ = planned_;
        if (!ready_.empty() && ready_.back().battle->tick != next - 1) ready_.clear();
        const int before = ready_.empty() ? -1 : ready_.back().made;
        ready_.push_back(std::move(f));
        // Dealt out anew: this minute closes nothing, so the next pair begins with it, and the last picture stands for a moment.
        if (before >= 0 && before != made_) { Frame g = std::move(ready_.back()); ready_.clear(), ready_.push_back(std::move(g)); }
    }
}

void Behind::minute(int tick, double x, double y, const deploy::Camps& camps) {
    rear_->to(tick), rear_->place(x, y, kReach);
    std::vector<const deploy::Rear::Party*> all;
    for (auto& p : rear_->parties()) if (p.here) all.push_back(&p);
    // Those at work in one place are parties that go nowhere.
    static const auto work = std::make_shared<const deploy::Stream>();
    std::vector<deploy::Rear::Party> fixed;
    fixed.reserve(camps.crews.size());
    for (auto& q : camps.crews) if (std::hypot(q.at.x - x, q.at.y - y) < kReach) {
        deploy::Rear::Party p;
        p.id = q.id, p.stream = work, p.folk = q.folk, p.kind = q.kind, p.nation = q.nation, p.wait = 1, p.here = true, p.at = q.at, p.face = q.face;
        fixed.push_back(std::move(p)), all.push_back(&fixed.back());
    }
    // If they are too many, always the same ones are left out.
    if (all.size() > size_t(kSlots) * 4 / 5) {
        std::nth_element(all.begin(), all.begin() + kSlots * 4 / 5, all.end(), [](auto* a, auto* b) { return a->id * 0x9e3779b97f4a7c15ull < b->id * 0x9e3779b97f4a7c15ull; });
        all.resize(size_t(kSlots) * 4 / 5);
    }
    sim::Battle& b = battle_;
    auto look = [](const deploy::Rear::Party& p) { return (p.kind < 0 ? int(p.folk) : deploy::kFolk + p.kind) * 256 + p.nation; };
    auto called = [&](int l) -> std::string { return l / 256 < deploy::kFolk ? deploy::folk[l / 256].name : layout_->kinds[size_t(l / 256 - deploy::kFolk)].name; };
    std::unordered_map<uint64_t, int> has;
    for (size_t i = 0; i < slots_.size(); ++i) if (slots_[i].id) has[slots_[i].id] = int(i);
    std::vector<const deploy::Rear::Party*> who(slots_.size(), nullptr);
    std::vector<const deploy::Rear::Party*> without;
    for (auto* p : all) if (auto it = has.find(p->id); it != has.end()) who[size_t(it->second)] = p; else without.push_back(p);
    const double side = b.ground.w * b.ground.cell;
    bool deal = slots_.empty() || std::fabs(x - scene_.x - side / 2) > 4400 || std::fabs(y - scene_.y - side / 2) > 4400;
    if (deal) chart_->ground(x, y, 3, b.ground, scene_), b.rail.clear();
    for (size_t i = 0; i < slots_.size(); ++i) if (!who[i] && slots_[i].id) slots_[i].id = 0, slots_[i].free = tick + 2;
    if (!deal) for (auto* p : without) {
        size_t i = 0;
        while (i < slots_.size() && (slots_[i].id || slots_[i].look != look(*p) || slots_[i].free > tick)) ++i;
        if (i == slots_.size()) { deal = true; break; }
        slots_[i].id = p->id, who[i] = p;
    }
    if (deal) {
        // One place for each group, by what they are, and some to spare; what each is stays the same until the next time.
        std::map<int, int> count;
        for (auto* p : all) ++count[look(*p)];
        slots_.clear(), who.clear();
        for (auto& [k, n] : count) for (int i = 0; i < n + std::max(4, n / 4); ++i) slots_.push_back({0, k, 0}), who.push_back(nullptr);
        while (slots_.size() < 8) slots_.push_back({}), who.push_back(nullptr);
        for (auto* p : all) for (size_t i = 0; i < slots_.size(); ++i) if (!slots_[i].id && slots_[i].look == look(*p)) { slots_[i].id = p->id, who[i] = p; break; }
        b.companies.clear(), b.battalions.assign(slots_.size(), {}), ++made_;     // each by itself: rear.cpp keeps them apart, and src/units looks at every pair of a battalion
        static const int type = [] { for (int i = 0; i < sim::typeCount(); ++i) if (sim::types[i].branch == sim::Branch::Rifle) return i; return 0; }();
        for (size_t i = 0; i < slots_.size(); ++i) {
            const Slot& s = slots_[i];
            b.battalions[i].name = s.look < 0 ? "" : called(s.look);
            b.add(sim::types[type].name, b.battalions[i].name, int(i), 0, 0, 500, 0);
        }
        b.seed = 7;
    }
    b.tick = tick;
    std::vector<deploy::Point> way;
    for (size_t i = 0; i < slots_.size(); ++i) {
        sim::Company& m = b.companies[i];
        const auto* p = who[i];
        if (!p) { m.state = sim::State::Gone, m.moving = m.fired = false, m.path.clear(); continue; }
        const bool ours = p->nation == player_ || (friends_ >> p->nation & 1) || p->stream->kind == deploy::Stream::Refugees || p->stream->kind == deploy::Stream::Prisoners;
        m.side = ours ? ours_ : ours_ == sim::Side::Germany ? sim::Side::Poland : sim::Side::Germany, m.seen = 1000;
        m.state = sim::State::Ready, m.updated = tick, m.men = m.start = int16_t(p->kind < 0 ? deploy::folk[p->folk].men : guns_[size_t(p->kind)] ? 40 : layout_->kinds[size_t(p->kind)].men), m.cohesion = 1000, m.fatigue = 0, m.fired = m.aimed = false;
        m.x = int32_t(std::lround((p->at.x - scene_.x) * 10)), m.y = int32_t(std::lround((p->at.y - scene_.y) * 10));
        m.faceX = int32_t(p->face.x * 1000), m.faceY = int32_t(p->face.y * 1000);
        m.moving = p->moving, m.order = p->down || p->stream == work ? sim::Order::Hold : sim::Order::Move, m.suppression = p->down ? 900 : 0;
        m.dug = p->kind < 0 ? 0 : 600;                          // guns stand ready, everybody else is at rest
        m.path.clear(), m.goalX = m.x, m.goalY = m.y;
        if (!p->down && p->wait <= 0) {
            rear_->ahead(*p, 2000, way);
            for (size_t k = way.size(); k-- > 0;) m.path.push_back(int32_t(std::lround(way[k].x - scene_.x))), m.path.push_back(int32_t(std::lround(way[k].y - scene_.y)));
            if (!m.path.empty()) m.goalX = m.path[0] * 10, m.goalY = m.path[1] * 10;
        }
    }
}
}  // namespace app
