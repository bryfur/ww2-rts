// What a fight breaks, on the screen. The battles and the war remember how many shells fell in each cell of 64 m and when houses there
// caught fire (sim::Battle::torn, Campaign::shelled); physics::strikesOf says where exactly, and physics::Harm what they hit. A shell that
// is seen on its way (Game::heard) does its harm when it lands; all others at once and in silence, so that the land looks the same for
// whoever comes. Draws holed and ruined houses, falling and fallen trees, pieces that fly, and houses on fire. Nothing here reaches a battle.
#include "app/game.hpp"
#include "campaign/savefile.hpp"
#include "chunks.hpp"
#include "record.hpp"
#include "physics/earth.hpp"
#include "physics/harm.hpp"
#include "physics/heap.hpp"
#include <future>
#include "render/planting.hpp"
#include <cstring>
#include <chrono>
#include <map>
#include <set>
#include <unordered_map>
#include <unordered_set>

namespace app {
namespace {
using namespace physics;
constexpr float kPi = 3.14159265f, kReach = 5500;
uint32_t scramble(uint32_t h) { h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 12, h *= 0x297a2d39u; return h ^ h >> 15; }
float chance(uint32_t h, uint32_t n) { return float(scramble(h ^ n * 0x9e3779b1u) >> 8) * (1.0f / 16777216.0f); }
uint32_t lean(float nx, float ny) {
    auto q = [](float v) { return uint32_t(uint16_t(int16_t(std::clamp(v, -1.0f, 1.0f) * 32767))); };
    return q(nx) | q(ny) << 16;
}
uint32_t tone(float r, float g, float b) { auto q = [](float v) { return uint32_t(std::clamp(v * 127.5f, 0.0f, 255.0f)); }; return q(r) | q(g) << 8 | q(b) << 16; }
// As in shaders/models.glsl.
constexpr float kDyes[16][3] = {{1, 1, 1}, {1.02f, 1.0f, .94f}, {1.03f, .97f, .84f}, {.94f, .93f, .90f}, {1, 1, 1}, {.90f, .87f, .80f}, {1.04f, .95f, .78f}, {.88f, .95f, 1.03f},
    {1, 1, 1}, {.96f, .94f, .86f}, {1.04f, .90f, .80f}, {.86f, .85f, .83f}, {1.0f, .99f, .95f}, {.84f, .82f, .76f}, {1.0f, .96f, .87f}, {.92f, .96f, .90f}};

class Breaking : public Layer {
public:
    void init(View& v, Game& g) override {
        chunks_.init(v), pave(v.world);
        on_ = v.terrain.planting() && !v.models.pack().models.empty() && !std::getenv("WW2_WHOLE");
        harm_.air = [&g](double at, double x, double y) {
            if (!g.weather || !g.weather->ready()) return Harm::Air{};
            const map::Sky s = g.weather->at(at / 3600, x, y);
            return Harm::Air{s.windX, s.windY, s.rain, s.snow};
        };
        if (on_) v.terrain.worn = [this](uint32_t x, uint32_t y, std::vector<map::Thing>& t) { harm_.wear(x, y, t); };
    }
    void begin(Game&) override { harm_.clear(), looks_.clear(), done_.clear(), blows_.clear(), cells_.clear(), coming_.clear(), landing_.clear(), seen_ = {}, dug_.clear(), todo_.clear(), again_.clear(), trials_.clear(), ruts_.clear(), rutted_.clear(), dugX_ = 1e18, emptied_ = true, another_ = true; }
    void save(Game&, savefile::File& f) override { if (on_) f.parts.push_back({"broken", harm_.save()}); }
    bool load(Game& g, const savefile::File& f) override {
        begin(g), last_ = g.minutes() * 60, heardTo_ = last_;
        if (const savefile::Part* p = f.find("broken")) harm_.load(p->bytes);          // a war can go on without its ruins
        return true;
    }
    void update(View& v, Game& g) override {
        g.embers.clear(), chunks_.begin(v);
        if (on_) hear(v, g), record(v, g), work(v, g), leave(v, g), bridges(v, g), dig(v, g), things(v, g);
        chunks_.end(v);
    }
    void shadow(View& v, Game&) override { chunks_.draw(v, true); }
    void draw(View& v, Game&) override { chunks_.draw(v, false); }
    void shutdown(Gpu& gpu) override { if (leaving_.valid()) leaving_.wait(); chunks_.shutdown(gpu); }

private:
    Harm harm_;
    Chunks chunks_;
    bool on_ = false;
    double last_ = 0;                                           // seconds of the game
    std::set<std::pair<int, int>> done_;                        // beats whose shots are in: key of the stand, its end
    struct Blow { double at, x, y; float kilos; };
    std::deque<Blow> blows_;                                    // the last bursts, for the earth they throw up
    bool shelled_ = false, emptied_ = false;

    void hear(View& v, Game& g) {
        const double now = g.minutes() * 60;
        if (now < last_ - 60) begin(g);                         // another war, or an earlier day of this one
        last_ = now;
        auto burst = [&](double at, double x, double y, float kilos) { harm_.burst({at, x, y, kilos}), blows_.push_back({at, x, y, kilos}); };
        // One of the record comes down in the picture.
        auto lands = [&](const Mark& m, double at) {
            if (!coming_.erase(m.key())) return;                // too far off to matter, or it has been done with
            Strike to[5];
            const int n = strikesOf(m, to);
            for (int k = 0; k < n; ++k) {
                harm_.burst({at, to[k].x, to[k].y, to[k].kilos, idOf(m) + uint32_t(k) * 7919}), blows_.push_back({at, to[k].x, to[k].y, to[k].kilos});
            }
            landing_[m.key()] = at;
        };
        for (const auto& h : g.heard) {
            if (h.until && done_.insert({h.key, h.until}).second)
                for (const sound::Shot& s : h.shots) if (s.mark) lands(s.mark, h.from + double(s.at) + double(s.flight));
            for (const sound::Raid& r : h.raids) for (size_t k = 0; k < r.marks.size(); ++k) if (r.since(int(k), g.reel) >= 0) lands(r.marks[k], now);
        }
        for (const auto& t : g.tracks) {
            harm_.press({t.at, t.x0, t.y0, t.x1, t.y1, t.half, t.tonnes});
            if (!t.road && v.camera.dist < 2500 && std::hypot(t.x0 - v.camera.x, t.y0 - v.camera.y) < 700) ruts_.push_back(t);
        }
        g.tracks.clear();
        // To look at it: WW2_SHELL=LONGITUDE:LATITUDE:RADIUS:SHELLS:KILOGRAMS lets so many fall there over half a minute.
        static const char* const trial = std::getenv("WW2_SHELL");
        if (trial && !shelled_ && v.camera.dist < (trial[0] == '0' ? 100 : 1000)) {        // once somebody looks closely; 0:0: there, from 100 m
            double lon = 0, lat = 0, radius = 60, x, y;
            float kilos = 1.4f;
            int many = 40;
            std::sscanf(trial, "%lf:%lf:%lf:%d:%f", &lon, &lat, &radius, &many, &kilos);
            map::project(lon, lat, x, y), shelled_ = true;
            if (lon == 0) x = v.camera.x, y = v.camera.y;
            for (int i = 0; i < many; ++i) { const double a = 6.2832 * double(chance(uint32_t(i), 1)), r = radius * std::sqrt(double(chance(uint32_t(i), 2))); burst(now + 2 + 28.0 * i / many, x + std::cos(a) * r, y + std::sin(a) * r, kilos), trials_.push_back(blows_.back()); }
        }
        while (!blows_.empty() && (blows_.size() > 3000 || blows_.front().at < now - 90 * 60)) blows_.pop_front();
        while (done_.size() > 4000) done_.erase(done_.begin());
    }
    // ---- The record ----------------------------------------------------------------------------------------------
    // How many shells of each kind have been dealt with in a cell: done to its houses, or on their way in the picture.
    struct Cell { int done[4] = {}; int32_t lit = -1; };
    std::unordered_map<uint64_t, Cell> cells_;                  // cy << 32 | cx
    std::unordered_map<uint64_t, double> coming_;               // Mark::key of those fired in this minute: if no picture lets them land by then, they have
    std::unordered_map<uint64_t, double> landing_;              // and those it did let: when they do
    std::unordered_set<uint64_t> dug_;                          // cells whose craters are in the earth
    std::vector<std::pair<double, uint64_t>> todo_;             // and those that are to be, the nearest last
    std::vector<uint64_t> again_;                               // something new in them
    std::vector<Blow> trials_;
    static constexpr uint64_t kRuts = uint64_t(1) << 61, kFloor = uint64_t(1) << 60;
    std::unordered_map<uint64_t, std::pair<uint64_t, std::vector<Dig>>> floors_;       // of ruins, by cell, and the tile they are of
    std::unordered_set<uint64_t> laid_;
    std::vector<Game::Track> ruts_;                             // vehicles on their way
    std::deque<uint64_t> rutted_;                               // owners in the earth, the oldest first
    double dugX_ = 1e18, dugY_ = 0;
    bool fresh_ = false;
    struct Seen { double x = 1e18, y = 0; int hour = -1; uint64_t beats = 0; } seen_;       // when the record was last read
    struct Sum { int n[4] = {}, base[4] = {}; int32_t lit = -1; };
    std::unordered_map<uint64_t, Sum> sums_;
    static constexpr double kNear = 5600;                        // metres round the eye
    static Mark markOf(uint64_t cell, int kind, int n) { Mark m; m.cx = int32_t(uint32_t(cell)), m.cy = int32_t(cell >> 32), m.kind = uint8_t(kind), m.n = uint16_t(std::min(n, 65535)); return m; }
    static uint64_t unkey(uint64_t k, int& kind, int& n) { kind = int(k >> 16 & 15), n = int(k & 0xffff); return (k >> 20 & 0xfffff) << 32 | k >> 40; }

    // Is this battle still one of its own? When it is over its cells are the war's, and its stand may be there a moment longer.
    static bool open(const Game& g, const Stand& s) {
        const int id = s.key - Stand::kBattle;
        if (!g.war || id > g.war->sectors) return true;
        return std::any_of(g.war->units.begin(), g.war->units.end(), [&](const campaign::Unit& u) { return u.state == campaign::State::Away && u.sector == id; });
    }
    void quietly(const Mark& m) {
        Strike to[5];
        const int n = strikesOf(m, to);
        for (int k = 0; k < n; ++k) harm_.past({last_ - 1000, to[k].x, to[k].y, to[k].kilos, idOf(m) + uint32_t(k) * 7919});
    }
    // A crater, a third as deep as it is wide [from memory of field manuals: a quarter to a third].
    // False: the houses round there are not known yet, and beside a wall it is shallower, or the house would stand on air.
    bool pit(std::vector<Dig>& digs, const Strike& s, float r, uint32_t id) {
        if (r <= 0) return true;
        if (paved(s.x, s.y, r)) return true;
        float gap = 9;
        if (!harm_.gap(s.x, s.y, gap)) return false;
        if (harm_.wet(s.x, s.y)) return true;
        const float deep = std::clamp((gap - 0.2f * r) / (1.1f * r), 0.0f, 1.0f);
        digs.push_back({.x = s.x, .y = s.y, .r = r, .depth = r * 0.62f * deep, .rim = r * 0.13f * deep, .soot = 0.25f, .id = id});
        return true;
    }
    // On the quays of a harbour, which are of stone. By square kilometres, for there are thousands.
    std::unordered_map<uint64_t, std::vector<uint32_t>> quays_;
    const map::World* world_ = nullptr;
    static uint64_t kilometre(double x, double y) { return uint64_t(uint32_t(int32_t(std::floor(y / 1000)))) << 32 | uint32_t(int32_t(std::floor(x / 1000))); }
    void pave(const map::World& w) {
        world_ = &w;
        for (size_t i = 0; i < w.fixtures.size(); ++i) if (const auto& f = w.fixtures[i]; !f.on) {
            const double reach = double(std::max(f.length, f.across)) / 2 + 8;
            for (double y = std::floor((f.y - reach) / 1000); y <= std::floor((f.y + reach) / 1000); ++y) for (double x = std::floor((f.x - reach) / 1000); x <= std::floor((f.x + reach) / 1000); ++x) quays_[kilometre(x * 1000 + 1, y * 1000 + 1)].push_back(uint32_t(i));
        }
    }
    bool paved(double x, double y, float r) const {
        const auto it = quays_.find(kilometre(x, y));
        if (it == quays_.end()) return false;
        return std::any_of(it->second.begin(), it->second.end(), [&](uint32_t i) {
            const auto& f = world_->fixtures[i];
            const float dx = float(x - f.x), dy = float(y - f.y), c = std::cos(f.turn), s = std::sin(f.turn);
            return std::fabs(dx * c + dy * s) < f.length / 2 + r && std::fabs(dy * c - dx * s) < f.across / 2 + r;
        });
    }
    bool pit(std::vector<Dig>& digs, const Mark& m) {
        Strike to[5];
        bool known = true;
        for (int q = 0, all = strikesOf(m, to); q < all; ++q) known &= pit(digs, to[q], craterOf(m, q, to[q].kilos), idOf(m) + uint32_t(q));
        return known;
    }
    static double farOf(uint64_t cell, double x, double y) { return std::hypot(cornerOf(int32_t(uint32_t(cell)), false) + 32 - x, cornerOf(int32_t(cell >> 32), true) + 32 - y); }
    // The craters of the cells round the camera go into the earth, the nearest first, for a millisecond a frame; those of shells on their way when they land.
    void dig(View& v, const Game& g) {
        Earth& earth = v.terrain.earth;
        if (std::exchange(emptied_, false)) earth.clear();
        for (auto it = landing_.begin(); it != landing_.end();) {
            if (it->second > last_) { ++it; continue; }
            int kind, n;
            const uint64_t cell = unkey(it->first, kind, n);
            it = landing_.erase(it), again_.push_back(cell);
        }
        for (auto it = trials_.begin(); it != trials_.end();) {
            std::vector<Dig> d;
            if (it->at > last_ || !pit(d, {it->x, it->y, it->kilos}, 0.8f * std::cbrt(it->kilos / 1.4f), 0)) { ++it; continue; }
            for (auto& q : d) earth.add(~0ull, q);
            it = trials_.erase(it);
        }
        // Where vehicles have left the road: two strips of crushed grass, and ruts where it is soft. Only the picture remembers them, and not for ever.
        const float soft = v.terrain.fair ? 0 : std::clamp(v.terrain.sky.mud, 0.0f, 1.0f);
        std::erase_if(ruts_, [&](const Game::Track& t) {
            if (t.at > last_) return false;
            const double dx = t.x1 - t.x0, dy = t.y1 - t.y0, l = std::hypot(dx, dy);
            if (l < 0.3) return true;
            const uint64_t owner = kRuts | uint64_t(uint32_t(cellOf(t.x0, true))) << 20 | uint32_t(cellOf(t.y0, true));
            if (!earth.has(owner)) rutted_.push_back(owner);
            for (const double side : {-1.0, 1.0}) {
                Dig d{.x = (t.x0 + t.x1) / 2 - dy / l * side * double(t.apart), .y = (t.y0 + t.y1) / 2 + dx / l * side * double(t.apart), .ax = float(dx / 2), .ay = float(dy / 2)};
                d.r = t.chains ? 0.22f : 0.14f, d.depth = soft * (t.chains ? 0.18f : 0.14f), d.rim = soft * 0.05f, d.bare = (t.chains ? 0.50f : 0.32f) + 0.4f * soft;
                earth.add(owner, d);
            }
            return true;
        });
        while (rutted_.size() > 260) earth.set(rutted_.front(), {}), rutted_.pop_front();
        const double reach = earth.side() * 2 + 100, x = v.camera.x, y = v.camera.y;
        if (std::hypot(x - dugX_, y - dugY_) > 60 || fresh_) {
            dugX_ = x, dugY_ = y, fresh_ = false, todo_.clear();
            for (auto it = dug_.begin(); it != dug_.end();) if (farOf(*it, x, y) > reach + 200) earth.set(*it, {}), it = dug_.erase(it); else ++it;
            for (auto it = laid_.begin(); it != laid_.end();) if (!floors_.count(*it)) earth.set(*it, {}), it = laid_.erase(it); else ++it;
            for (const auto& [owner, f] : floors_) {
                const Dig& d = f.second[0];
                if (std::hypot(d.x - x, d.y - y) < reach) earth.set(owner, f.second), laid_.insert(owner); else if (laid_.erase(owner)) earth.set(owner, {});
            }
            for (const auto& [cell, c] : cells_) if (!dug_.count(cell)) if (const double d = farOf(cell, x, y); d < reach) todo_.push_back({d, cell});
            std::sort(todo_.begin(), todo_.end(), std::greater<>());
        }
        std::sort(again_.begin(), again_.end()), again_.erase(std::unique(again_.begin(), again_.end()), again_.end());
        for (const uint64_t cell : again_) if (farOf(cell, x, y) < reach) todo_.push_back({0, cell});
        again_.clear();
        const auto begun = std::chrono::steady_clock::now();
        std::vector<std::pair<double, uint64_t>> wait;
        while (!todo_.empty() && (g.patient || std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - begun).count() < 1)) {
            const uint64_t cell = todo_.back().second;
            const Cell& c = cells_[cell];
            std::vector<Dig> digs;
            bool known = true;
            for (int k = 0; k < 4; ++k) for (int n = 0; n < c.done[k]; ++n)
                if (const Mark m = markOf(cell, k, n); !coming_.count(m.key()) && !landing_.count(m.key())) known &= pit(digs, m);
            if (!known) wait.push_back(todo_.back());
            else earth.set(cell, std::move(digs)), dug_.insert(cell);
            todo_.pop_back();
        }
        todo_.insert(todo_.begin(), wait.begin(), wait.end());
    }
    void record(View& v, Game& g) {
        double ex, ey, ez;
        v.camera.eye(ex, ey, ez);
        for (auto it = coming_.begin(); it != coming_.end();) {
            if (it->second > last_) { ++it; continue; }
            int kind, n;
            const uint64_t cell = unkey(it->first, kind, n);
            quietly(markOf(cell, kind, n)), it = coming_.erase(it), again_.push_back(cell);
        }
        if (v.camera.dist > 14000) { seen_ = {}; return; }
        uint64_t beats = 0;
        for (const Stand& s : g.stands) if (s.fought && s.now) beats = beats * 1000003 + uint64_t(s.now->seconds()) * 31 + uint64_t(s.key);
        const int hour = g.war ? g.war->hour : 0;
        const bool moved = std::hypot(ex - seen_.x, ey - seen_.y) > 200;
        if (!moved && hour == seen_.hour && beats == seen_.beats) return;
        seen_ = {moved ? ex : seen_.x, moved ? ey : seen_.y, hour, beats};
        ex = seen_.x, ey = seen_.y;

        // What fell round here, all together.
        sums_.clear();
        const int32_t x0 = cellOf(ex - kNear, false), x1 = cellOf(ex + kNear, false), y0 = cellOf(ey - kNear, true), y1 = cellOf(ey + kNear, true);
        auto in = [&](int32_t cx, int32_t cy) { return cx >= x0 && cx <= x1 && cy >= y0 && cy <= y1; };
        auto name = [](int32_t cx, int32_t cy) { return uint64_t(uint32_t(cy)) << 32 | uint32_t(cx); };
        auto fire = [](Sum& s, int32_t lit) { if (lit >= 0) s.lit = s.lit < 0 ? lit : std::min(s.lit, lit); };
        if (g.war) {
            const campaign::Campaign& c = *g.war;
            constexpr int side = campaign::Campaign::Shelled::kSide;
            std::set<int> squares;
            for (const int32_t y : {y0, (y0 + y1) / 2, y1}) for (const int32_t x : {x0, (x0 + x1) / 2, x1}) { int at; if (const int s = squareOf(c, x, y, at); s >= 0) squares.insert(s); }
            const auto ox = int32_t(std::lround((c.ground->x0 - map::kX0) / kMarkCell)), oy = int32_t(std::lround((c.ground->y0 - map::kY0) / kMarkCell));
            for (const int s : squares) if (const auto* all = c.shelledAt(s)) for (const auto& p : *all) {
                const int32_t cx = ox + s % c.ground->w * side + p.at % side, cy = oy + s / c.ground->w * side + p.at / side;
                if (!in(cx, cy)) continue;
                Sum& t = sums_[name(cx, cy)];
                for (int k = 0; k < 4; ++k) t.n[k] = t.base[k] = p.count[k];
                fire(t, p.lit);
            }
        }
        for (const Stand& s : g.stands) if (s.fought && s.now && !s.now->torn.empty() && open(g, s)) {
            const auto ox = int32_t(std::lround((s.scene.x - map::kX0) / kMarkCell)), oy = int32_t(std::lround((s.scene.y - map::kY0) / kMarkCell));
            const auto& torn = s.now->torn;
            for (auto t = std::lower_bound(torn.begin(), torn.end(), y0 - oy, [](const sim::Torn& a, int32_t y) { return a.y < y; }); t != torn.end() && t->y + oy <= y1; ++t) {
                if (!in(ox + t->x, oy + t->y)) continue;
                Sum& q = sums_[name(ox + t->x, oy + t->y)];
                for (int k = 0; k < 4; ++k) q.n[k] += t->count[k];
                fire(q, t->lit);
            }
            // Those of this minute come down in the picture, if somebody draws one.
            for (const sim::Burst& b : s.now->bursts) if (in(ox + b.x, oy + b.y)) {
                const uint64_t cell = name(ox + b.x, oy + b.y);
                const int n = b.number + sums_[cell].base[b.kind];
                if (const auto c = cells_.find(cell); b.when + 100 > last_ && (c == cells_.end() || c->second.done[b.kind] <= n)) coming_[markOf(cell, b.kind, n).key()] = b.when + 100;
            }
        }
        for (const auto& [cell, t] : sums_) {
            Cell& c = cells_[cell];
            bool more = false;
            for (int k = 0; k < 4; ++k) for (; c.done[k] < std::min(t.n[k], 65536); ++c.done[k]) if (const Mark m = markOf(cell, k, c.done[k]); !coming_.count(m.key())) quietly(m), more = true;
            if (t.lit >= 0 && (c.lit < 0 || t.lit < c.lit)) c.lit = t.lit, harm_.burn({t.lit * 60.0, cornerOf(int32_t(uint32_t(cell)), false) + 32, cornerOf(int32_t(cell >> 32), true) + 32, 32});
            if (more) again_.push_back(cell);
        }
    }
    void work(View& v, Game& g) {
        map::World& w = v.world;
        harm_.step(last_, [&w](uint32_t x, uint32_t y) { auto t = std::make_unique<map::Tile>();
            w.load(map::kThings, x, y, *t);
            std::vector<uint8_t> water(size_t(map::kCells) * map::kCells);
            for (size_t j = 0; j < size_t(map::kCells); ++j) for (size_t i = 0; i < size_t(map::kCells); ++i) water[j * map::kCells + i] = (t->cover[((j + 1) * map::kCoverN + i + 1) * 2] & 15) == map::Water;
            return Harm::Land(std::move(t->things), std::move(water));
        }, g.patient);
        for (size_t i = looks_.size(); i < harm_.all().size(); ++i) { looks_.push_back(find(v, harm_.all()[i])); if (looks_.back().whole < 0) harm_.undrawn(i); }
        for (const uint64_t k : harm_.changed()) v.terrain.reworn(k), stale_.insert(k);
        // For the ear: what has given way since the last picture.
        for (auto& h : g.heard) std::erase_if(h.breaks, [&](auto& b) { return b.at < last_ - 60; });
        for (const auto& f : harm_.falls()) {
            if (f.at <= heardTo_ || f.at > last_) continue;
            const Broken& b = harm_.all()[f.which];
            const auto k = map::kindOf(b.thing);
            const map::KindInfo& info = map::kindInfo(k);
            sound::Break o{info.plant ? sound::Break::Tree : k == map::Fence ? sound::Break::Fence : k == map::Wall ? sound::Break::Wall : b.state & Ruin ? sound::Break::Wall : sound::Break::Roof, last_ + 0.02 * g.reel.stretch(last_), 0, 0, info.plant ? 12 * float(b.thing.scale) / 128 : std::max(3.0f, info.foot.x)};
            Game::Heard* best = nullptr;                        // on the ground it lies on
            for (auto& h : g.heard) if (b.x >= h.x && b.y >= h.y && (!best || (h.until && b.x - h.x < b.x - best->x))) best = &h;
            if (best) o.x = float(b.x - best->x), o.y = float(b.y - best->y), best->breaks.push_back(o);
        }
        heardTo_ = last_;
    }
    double heardTo_ = 0;

    // ---- What is left, for whoever walks there -------------------------------------------------------------------
    struct Piece { Broken b; int ruin, whole; float scale; };
    struct Tile { uint64_t key; std::shared_ptr<const Left> now; };
    std::set<uint64_t> stale_;                                  // tiles in which something changed
    std::future<Tile> leaving_;
    std::unordered_map<int, std::shared_ptr<const Heap>> heaps_;       // by model; only the thread that works out a tile touches them
    uint64_t turns_ = 0;
    bool another_ = false;
    std::shared_ptr<const Heap> heapOf(const render::Pack& p, int model) {
        auto& h = heaps_[model];
        if (h) return h;
        const auto& m = p.models[size_t(model)];
        const auto& l = p.levels[m.level];
        size_t c = 0;
        while (c + 1 < p.chunks.size() && !(uint32_t(l.vertex) >= p.chunks[c].vertex && uint32_t(l.vertex) < p.chunks[c].vertex + p.chunks[c].vertices)) ++c;
        std::vector<render::Pack::Vertex> v(p.chunks[c].vertices);
        std::vector<uint16_t> i(p.chunks[c].indices);
        std::vector<float> corners;
        if (p.read(render::Pack::Vertices, uint32_t(c), v.data()) && p.read(render::Pack::Indices, uint32_t(c), i.data()))
            for (uint32_t k = 0; k < l.indices; ++k) for (int a = 0; a < 3; ++a) corners.push_back(m.lo[a] + m.ext[a] * float(v[size_t(uint32_t(l.vertex) - p.chunks[c].vertex) + i[l.index - p.chunks[c].index + k]].p[a]) / 65535);
        return h = std::make_shared<Heap>(physics::heapOf(corners));
    }
    void leave(View& v, Game& g) {
        if (std::exchange(another_, false)) { if (leaving_.valid()) leaving_.get(); g.left.clear(), floors_.clear(), laid_.clear(); }
        if (leaving_.valid() && (g.patient || leaving_.wait_for(std::chrono::seconds(0)) == std::future_status::ready)) {
            Tile t = leaving_.get();
            auto& had = g.left[t.key];
            // Only what matters to those who walk there: a hole in a roof does not.
            if (!had || had->gone != t.now->gone || had->ruins.size() != t.now->ruins.size()) {
                had = t.now;
                // Nothing grows on the floor of a house: laid bare as under a track, by cells of 64 m.
                std::erase_if(floors_, [&](const auto& f) { return f.second.first == t.key; });
                const double side = map::tileSize(map::kThings), ox = map::kX0 + double(uint32_t(t.key)) * side, oy = map::kY0 + double(t.key >> 32) * side;
                for (const auto& r : had->ruins) {
                    const float l = float(r.heap->w) * Heap::kCell * 0.5f * r.scale - 1.2f, w = float(r.heap->h) * Heap::kCell * 0.5f * r.scale - 1.2f, half = std::min(l, w), on = std::max(l, w) - half;
                    if (half < 0.5f) continue;
                    const bool along = l >= w;
                    const double x = ox + double(r.x), y = oy + double(r.y);
                    floors_[kFloor | uint64_t(uint32_t(cellOf(x, false))) << 20 | uint32_t(cellOf(y, true))].first = t.key;
                    floors_[kFloor | uint64_t(uint32_t(cellOf(x, false))) << 20 | uint32_t(cellOf(y, true))].second.push_back({.x = x, .y = y, .ax = on * (along ? r.c : -r.s), .ay = on * (along ? r.s : r.c), .r = half * 0.55f, .depth = 0, .rim = 0, .bare = 1});
                }
                fresh_ = true;
            }
        }
        if (stale_.empty() || leaving_.valid()) return;
        const uint64_t k = *stale_.begin();
        stale_.erase(stale_.begin());
        std::vector<Piece> all;
        for (const uint32_t i : harm_.in(k)) if (const Broken& b = harm_.all()[i]; b.state & (Ruin | Flat) && b.sure && looks_[i].whole >= 0) all.push_back({b, looks_[i].ruin, looks_[i].whole, float(b.thing.scale) / 128 * looks_[i].fit * (b.state & Ruin ? looks_[i].ruinFit : 1)});
        const render::Pack& pack = v.models.pack();
        leaving_ = std::async(std::launch::async, [this, &pack, k, all = std::move(all), turn = ++turns_] {
            auto out = std::make_shared<Left>();
            out->turn = turn;
            const auto side = float(map::tileSize(map::kThings));
            for (const Piece& p : all) {
                const map::Thing& t = p.b.thing;
                const float x = float(t.x) / 65535 * side, y = float(t.y) / 65535 * side, turned = float(t.turn) * (2 * kPi / 256);
                if (p.b.state & Ruin && !(p.b.state & Flat)) {
                    if (p.ruin < 0) continue;                   // drawn as the house, sunk: it is still in the way
                    if (const auto h = heapOf(pack, p.ruin); h->w) out->ruins.push_back({x, y, std::cos(turned), std::sin(turned), p.scale, h}); else continue;
                }
                out->gone.push_back({t.x, t.y, t.kind});
                const float tall = pack.models[size_t(p.whole)].foot[5] * p.scale;
                if (map::kindInfo(map::kindOf(t)).plant && tall > 5) out->trunks.push_back({x, y, p.b.turn, tall});
            }
            std::sort(out->gone.begin(), out->gone.end());
            return Tile{k, out};
        });
    }

    // Bridges that go down now. The world knows them as blown already; until its picture of that is ready they are drawn from here.
    struct Down { map::Bridge b; double at; float lasts; uint32_t wet; };       // wet: which of the spans that fall do so into water
    std::vector<Down> down_;
    double spoken_ = 0;
    bool tried_ = false;
    void bridges(View& v, Game& g) {
        // To look at it: WW2_BLOW=LONGITUDE:LATITUDE blows the bridge nearest to that place once somebody looks closely.
        static const char* const trial = std::getenv("WW2_BLOW");
        if (trial && !tried_ && !g.paused && v.camera.dist < 2500) {
            double lon = 0, lat = 0, x, y, best = 1500;
            uint64_t id = 0;
            std::sscanf(trial, "%lf:%lf", &lon, &lat), map::project(lon, lat, x, y), tried_ = true;
            for (const map::Bridge& b : v.world.bridges(x - 1500, y - 1500, x + 1500, y + 1500, 15)) if (const double d = std::hypot(b.x - x, b.y - y); d < best) best = d, id = b.id;
            if (id) g.blown.push_back({id, last_ + 2}), v.world.setBridge(id, map::BridgeState::Blown);
            printf(id ? "WW2_BLOW: a bridge goes in two seconds of the game\n" : "WW2_BLOW: no bridge near there\n");
        }
        for (const Game::Blown& o : std::exchange(g.blown, {})) {
            Down d{};
            if (!v.world.bridge(o.id, d.b)) continue;
            d.at = o.at, d.lasts = 1.25f * std::sqrt(2 * std::max(d.b.deck - d.b.below, 1.0f) / 9.81f);
            const int n = d.b.spans, lost = std::max(1, n / 3), l0 = (n - lost) / 2;
            for (int i = 0; i < std::min(lost, 32); ++i) {
                const double along = double(d.b.length) * ((l0 + i + 0.5) / n - 0.5);
                d.wet |= uint32_t(v.world.cover(d.b.x + std::cos(double(d.b.turn)) * along, d.b.y + std::sin(double(d.b.turn)) * along) == map::Water) << i;
            }
            down_.push_back(d);
        }
        auto& falling = v.terrain.bridges().falling;
        falling.clear();
        std::erase_if(down_, [&](const Down& d) { return g.reel.since(d.at) > double(d.lasts) + 6 && v.terrain.bridges().shows(v.world.bridgeChanges()); });
        for (const Down& d : down_) {
            const map::Bridge& b = d.b;
            const auto age = float(g.reel.since(d.at));
            falling.push_back({b.id, std::clamp((age - 0.15f) / d.lasts, 0.0f, 1.0f)});
            if (age < 0 || age > 50) continue;
            // The spans that go: as makeBridge() has them.
            const int n = b.spans, lost = std::max(1, n / 3), l0 = (n - lost) / 2;
            const float span = b.length / float(n), c = std::cos(b.turn), s = std::sin(b.turn), high = b.deck - v.terrain.groundAt(b.x, b.y), wide = b.width / 2 + 0.5f;
            auto at = [&](float along) { return std::pair{b.x + double(c * along), b.y + double(s * along)}; };
            const bool stone = b.type == map::BridgeType::StoneArch || b.type == map::BridgeType::Slab || b.type == map::BridgeType::Concrete, timber = b.type == map::BridgeType::Timber;
            for (int i = l0; i <= l0 + lost; ++i) {             // charges on the piers and in the middle of a single span
                const auto [x, y] = at(-b.length / 2 + span * (lost == 1 ? float(l0) + 0.2f + 0.6f * float(i - l0) : float(i)));
                const auto id = uint32_t(b.id * 2654435761u) + uint32_t(i);
                const float late = age - 0.09f * float(i - l0);
                if (late < 0) continue;
                if (late < 8) g.embers.push_back({x, y, high, 2.6f, 1, late, id, Game::Ember::Burst});
                if (late < 14) g.embers.push_back({x, y, high * 0.5f, wide * 1.6f + 3, 1, late, id + 99, Game::Ember::Dust});
                const Chunks::Burst p{x, y, b.turn, 2.5f, wide, std::max(high - 1.5f, 0.0f), high + 1, 0, kPi, 14, late, id};
                chunks_.add(v, p, timber ? Chunks::Beam : stone ? Chunks::Brick : Chunks::Girder, timber ? 26 : stone ? 60 : 30);
                chunks_.add(v, p, timber ? Chunks::Board : Chunks::Clod, 30);
            }
            for (int i = l0; i < l0 + lost; ++i) if (const float wet = age - 0.15f - d.lasts * 0.92f; wet > 0 && wet < 9) {
                const auto [x, y] = at(-b.length / 2 + span * (float(i) + 0.5f));
                const auto id = uint32_t(b.id * 2654435761u) + 500 + uint32_t(i);
                if (d.wet >> std::min(i - l0, 31) & 1) chunks_.add(v, {x, y, b.turn, span * 0.42f, wide + 1, 0, 0.6f, 0, kPi, 7.5f, wet, id}, Chunks::Splash, 220);
                g.embers.push_back({x, y, 1, std::min(span * 0.3f, 12.0f), 0.8f, wet, id, Game::Ember::Dust});
            }
            if (d.at > spoken_ && d.at <= last_ && !g.heard.empty()) spoken_ = d.at, g.heard[0].breaks.push_back({sound::Break::Bridge, d.at, float(b.x - g.heard[0].x), float(b.y - g.heard[0].y), b.length});
        }
    }
    // Which models stand for a broken thing: as it was, and what it can become. -1: there is none.
    struct Look { int whole = -1, holed = -1, half = -1, burning = -1, ruin = -1, flat = -1, torn = -1; bool sawn = false; float fit = 1, ruinFit = 1; };      // sawn: a trunk with its middle at the origin; else it is thrown, foot at the origin, crown ahead
    std::vector<Look> looks_;
    std::unordered_map<std::string, std::vector<int>> kin_;     // models by name: a pack is long
    Look find(View& v, const Broken& b) {
        const render::Pack& p = v.models.pack();
        Look l;
        l.whole = v.terrain.planting()->modelOf(b.thing, b.many, l.fit);
        if (l.whole < 0) return l;
        const std::string name = p.text(p.models[size_t(l.whole)].name);
        const size_t cut = name.rfind('_');
        const std::string stem = name.substr(0, cut), number = cut == std::string::npos ? "" : name.substr(cut);
        auto any = [&](const std::string& s) {                  // of the same number if there is one, else any
            auto [it, fresh] = kin_.try_emplace(s + number);
            if (fresh) {
                if (const int m = p.find(s + number); m >= 0) it->second = {m};
                else for (int i = 1; i < 12; ++i) if (const int o = p.find(s + "_" + std::to_string(i)); o >= 0) it->second.push_back(o);
            }
            return it->second.empty() ? -1 : it->second[b.id % it->second.size()];
        };
        const map::KindInfo& info = map::kindInfo(map::kindOf(b.thing));
        if (info.plant) {
            const std::string tree = name.substr(0, name.find('_'));
            const bool needles = tree == "Pine" || tree == "Spruce" || tree == "Fir" || tree == "Larch";
            for (const std::string& t : {tree, std::string(needles ? "Pine" : "Oak")}) { if (l.torn < 0) l.torn = any(t + "_torn"); if (l.flat < 0) l.flat = any(t + "_thrown"); }
            if (l.flat < 0) l.flat = any((needles ? "Pine" : "Oak") + std::string("_felled")), l.sawn = l.flat >= 0;
            return l;
        }
        l.holed = any(stem + "_Holed"), l.half = any(stem + "_Half"), l.burning = any(stem + "_Burning"), l.ruin = any(stem + "_Ruin"), l.flat = any(stem + "_Flat");
        if (map::kindOf(b.thing) == map::Stook) l.flat = any("Stook_Crushed");          // knocked over, or driven through
        if (l.ruin < 0) l.ruin = any(std::string(info.name) + "_Polish_Ruin");
        if (l.ruin < 0) {                                       // nobody has made one yet: another's, as long as this house was. Of timber on the farms, of brick in towns
            const auto k = map::kindOf(b.thing);
            const bool farm = k == map::Barn || k == map::Stable || k == map::Shed || k == map::PostMill;
            if (farm || info.foot.x > 9) l.ruin = any(farm ? "Cottage_Polish_Ruin" : "TownHouse_Polish_Ruin");
            if (l.ruin >= 0) { const auto &w = p.models[size_t(l.whole)], &m = p.models[size_t(l.ruin)]; l.ruinFit = std::clamp((w.foot[3] - w.foot[0]) / std::max(m.foot[3] - m.foot[0], 1.0f), 0.5f, 2.0f); }
        }
        return l;
    }

    void things(View& v, Game& g) {
        const std::vector<Broken>& all = harm_.all();
        double ex, ey, ez;
        v.camera.eye(ex, ey, ez);
        const float exag = v.terrain.frame.exag;
        for (size_t i = 0; i < all.size(); ++i) {
            const Broken& b = all[i];
            const Look& l = looks_[i];
            const auto dx = float(b.x - ex), dy = float(b.y - ey), z = b.thing.z * exag - float(ez), d = std::sqrt(dx * dx + dy * dy + z * z);
            if (d > kReach || l.whole < 0 || !b.sure) continue;
            const map::Thing& t = b.thing;
            // Sheaves and hay: a shell right among them leaves nothing, one near by or a vehicle what lies about.
            const bool straw = map::kindOf(t) == map::Stook || map::kindOf(t) == map::Haycock || map::kindOf(t) == map::Hayrack;
            if (const float now = v.terrain.frame.season * 16; straw && (now < float(t.region) || now >= float(t.style))) continue;          // not yet set up, or carted off: as in models_vertex.glsl
            if (straw && b.state && (l.flat < 0 || (!b.pressed && b.borne > 4))) continue;
            const bool plant = map::kindInfo(map::kindOf(t)).plant;
            const auto age = float(g.reel.since(b.at));         // on the screen
            const float k = float(t.tint) / 255, frac = k * 7.3f - std::floor(k * 7.3f), scale = float(t.scale) / 128;
            render::Models::Instance o{};
            o.at = {dx, dy, z}, o.yaw = float(t.turn) * (2 * kPi / 256), o.scale = scale * l.fit, o.tint = o.paint = 0x00808080, o.model = uint32_t(l.whole);
            if (plant) o.scale *= 0.88f + 0.26f * frac, o.tint = tone(0.84f + 0.30f * k, 0.90f + 0.18f * k, 0.92f + 0.04f * k);
            else { const float* c = kDyes[t.tint & 15]; const float q = 0.93f + 0.14f * (k * 3.7f - std::floor(k * 3.7f)); o.paint = tone(c[0] * q, c[1] * q, c[2] * q); }
            const float burnt = b.lit > 0 && last_ > b.lit ? float(std::clamp((last_ - b.lit) / std::max(1.0, b.out - b.lit), 0.0, 1.0)) : 0;
            if (b.state) plant ? drawTree(v, g, b, l, o, d, age) : drawHouse(v, g, b, l, o, d, age, burnt);
            if (b.lit > 0 && last_ >= b.lit && last_ < b.out && !plant) {
                const map::Footprint f = map::footprint(map::kindOf(t));
                const float tall = v.models.pack().models[size_t(l.whole)].foot[5] * o.scale;
                const float strong = std::min(1.0f, burnt * 8) * std::min(1.0f, (1 - burnt) * 3);
                g.embers.push_back({b.x, b.y, tall * (0.75f - 0.5f * burnt), (straw ? 1.5f : std::max(f.x, 5.0f)) * scale, strong, float(g.reel.since(b.lit)), b.id, Game::Ember::House});
            }
        }
        flying(v, g);
    }
    void drawTree(View& v, Game& g, const Broken& b, const Look& l, render::Models::Instance o, float d, float age) {
        if (b.state & Flat) {
            // It tips about its foot, slowly at first, and then lies.
            const float tall = v.models.pack().models[size_t(l.whole)].foot[5] * o.scale, lasts = 1.0f + 0.10f * tall;
            const float a = std::min(age / lasts, 1.0f), over = 1.32f * a * a * (0.35f + 0.65f * a);
            if (a < 1 || l.flat < 0) {
                o.up = lean(std::cos(b.turn) * std::sin(over), std::sin(b.turn) * std::sin(over));
                v.models.add(o, d);
                return;
            }
            const auto& m = v.models.pack().models[size_t(l.flat)];
            o.model = uint32_t(l.flat), o.yaw = b.turn, o.scale = std::clamp(tall / std::max(3.0f, l.sawn ? m.foot[3] - m.foot[0] : m.foot[3]), 0.2f, 1.8f);
            if (l.sawn) o.at.x += std::cos(b.turn) * tall / 2, o.at.y += std::sin(b.turn) * tall / 2;
            v.models.add(o, d);
            if (const float past = age - lasts; past < 6) g.embers.push_back({b.x + std::cos(b.turn) * double(tall) * 0.6, b.y + std::sin(b.turn) * double(tall) * 0.6, 0.4f, tall * 0.35f, 1, past, b.id, Game::Ember::Dust});
            return;
        }
        if (l.torn >= 0) o.model = uint32_t(l.torn);
        v.models.add(o, d);
    }
    void drawHouse(View& v, Game&, const Broken& b, const Look& l, render::Models::Instance o, float d, float age, float burnt) {
        auto put = [&](int model, bool holes, float much) {
            render::Models::Instance q = o;
            q.model = uint32_t(model), q.use = uint8_t(std::clamp(much, 0.0f, 1.0f) * 15);
            q.burnt = uint8_t(std::clamp(burnt * 2.5f, 0.0f, 0.85f) * 255);
            v.models.add(q, d, holes);
        };
        if (b.state & Flat) {
            if (l.flat >= 0) { o.yaw += std::cos(b.turn - o.yaw + kPi / 2) < 0 ? kPi : 0; put(l.flat, false, 0); return; }       // it lies to its right side: turned about, to its left
            const float a = std::min(age / 0.5f, 1.0f), over = 1.33f * a * a;
            o.up = lean(std::cos(b.turn) * std::sin(over), std::sin(b.turn) * std::sin(over));
            put(l.whole, false, 0);
            return;
        }
        if (b.state & Ruin) {
            // Roof and walls go down in a cloud, and what is left stands.
            const float lasts = 1.5f, a = std::min(age / lasts, 1.0f), tall = v.models.pack().models[size_t(l.whole)].foot[5] * o.scale;
            const float black = burnt;
            burnt = std::min(burnt, 0.22f);
            if (l.ruin >= 0) { const float was = o.scale; o.scale *= l.ruinFit, put(l.ruin, false, 0), o.scale = was; }
            burnt = black;
            if (a < 1 || l.ruin < 0) { o.at.z -= tall * (l.ruin < 0 ? 0.55f : 0.9f) * a * a; put(l.whole, true, 0.75f + 0.25f * a); }
            return;
        }
        if (burnt > 0.12f && l.burning >= 0) put(l.burning, burnt > 0.6f, burnt - 0.5f);
        else if (b.borne > 0.62f && l.half >= 0 && burnt < 0.12f) put(l.half, false, 0);
        else if (b.borne > 0.2f && l.holed >= 0 && burnt < 0.12f) put(l.holed, false, 0);
        else put(l.whole, true, std::max(0.20f + 0.75f * b.borne, burnt * 1.1f));
    }

    // Pieces: of whatever gave way last, and earth out of the craters.
    void flying(View& v, Game& g) {
        const auto& all = harm_.all();
        const float times = float(g.reel.times());
        for (const auto& f : harm_.falls()) {
            const auto age = float(g.reel.since(f.at));
            if (age < 0 || age > 50) continue;
            const Broken& b = all[f.which];
            const map::ThingKind k = map::kindOf(b.thing);
            const map::KindInfo& info = map::kindInfo(k);
            const Look& l = looks_[f.which];
            const float scale = float(b.thing.scale) / 128, tall = l.whole >= 0 ? v.models.pack().models[size_t(l.whole)].foot[5] * scale * l.fit : 4, hard = std::clamp(b.fast, 0.2f, 1.2f);
            Chunks::Burst p{b.x, b.y, float(b.thing.turn) * (2 * kPi / 256), std::max(info.foot.x, 0.4f) * 0.42f * scale, std::max(info.foot.y, 0.4f) * 0.42f * scale, tall * 0.3f, tall * 0.8f, b.turn, 1.1f, 4 + 5 * hard, age, b.id ^ uint32_t(int64_t(f.at * 8))};
            const float busy = times > 5 ? 0.5f : 1;
            auto some = [&](Chunks::Sort s, float n) { chunks_.add(v, p, s, int(n * busy + 0.5f)); };
            if (info.plant) {
                p.l = p.w = 0.3f, p.low = tall * 0.25f, p.high = tall * 0.6f;
                some(Chunks::Board, 7);
                p.l = p.w = tall * 0.16f, p.low = tall * 0.5f, p.high = tall, p.fast *= 0.5f, p.spread = 3;
                some(Chunks::Branch, b.state & Torn ? 9.0f : 5.0f), some(Chunks::Leaf, 30);
            } else if (k == map::Stook || k == map::Haycock || k == map::Hayrack) p.l = p.w = 0.8f, p.low = 0.2f, p.high = 1.4f, some(Chunks::Straw, 16);
            else if (k == map::Fence || k == map::Yard || k == map::Shed || k == map::Rick) some(k == map::Rick ? Chunks::Straw : Chunks::Board, 12);
            else if (k == map::Wall || k == map::Well || k == map::Cross) some(Chunks::Brick, 14);
            else {
                const bool farm = k == map::Cottage || k == map::Barn || k == map::Stable || k == map::PostMill;      // straw and timber; the towns tiles and brick
                const float much = b.state & Ruin && f.at == b.at ? 3.0f : 1.0f;
                p.spread = 1.6f;
                some(farm ? Chunks::Straw : Chunks::Tile, 14 * much), some(Chunks::Board, 6 * much), some(Chunks::Beam, 3 * much);
                p.low = 0.5f, some(Chunks::Brick, (farm ? 6.0f : 16.0f) * much);
                if (much > 1 && age < 14) g.embers.push_back({b.x, b.y, 1.5f, info.foot.x * 0.7f * scale, 1, age, b.id, Game::Ember::Dust});
                else if (age < 7) g.embers.push_back({b.x, b.y, tall * 0.6f, 2.5f + 2 * hard, 1, age, b.id + 1, Game::Ember::Dust});
            }
        }
        size_t n = 0;
        for (auto b = blows_.rbegin(); b != blows_.rend() && n < 400; ++b, ++n) {
            const auto age = float(g.reel.since(b->at));
            if (age < 0 || age > 14) continue;
            const float s = std::cbrt(b->kilos / 1.4f);
            if (shelled_ && age < 7) g.embers.push_back({b->x, b->y, 0, s, 1, age, uint32_t(n), Game::Ember::Burst});     // nobody else knows of these
            chunks_.add(v, {b->x, b->y, 0, 0.5f * s, 0.5f * s, 0.1f, 0.4f, 0, kPi, 11 * std::pow(s, 0.45f), age, scramble(uint32_t(int64_t(b->x * 8)) ^ uint32_t(int64_t(b->y * 8)) * 31u)}, Chunks::Clod, int(22 * std::min(s, 3.0f)));
        }
        (void)chance;
    }
};
}  // namespace
std::unique_ptr<Layer> makePhysics() { return std::make_unique<Breaking>(); }
}  // namespace app
