// What a fight breaks, on the screen: takes every burst that is shown (Game::heard), lets physics::Harm work out what it hit, and
// draws holed and ruined houses, falling and fallen trees, pieces that fly, and houses on fire. Nothing here reaches a battle.
#include "app/game.hpp"
#include "campaign/savefile.hpp"
#include "chunks.hpp"
#include "physics/harm.hpp"
#include "render/planting.hpp"
#include <cstring>
#include <map>
#include <set>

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
// Explosive in a shell, kilograms; 0: nothing that breaks a house. From memory of the usual shells.
float kilosOf(const sound::Shot& s) {
    using sound::Arm;
    if (s.smoke) return 0;
    switch (s.arm) {
    case Arm::Gun105: return 1.4f;
    case Arm::Gun75: return 0.65f;
    case Arm::Gun75Short: return 0.45f;
    case Arm::Mortar: return 0.5f;
    case Arm::Gun37: return s.armour ? 0 : 0.03f;
    default: return 0;
    }
}
// As in shaders/models.glsl.
constexpr float kDyes[16][3] = {{1, 1, 1}, {1.02f, 1.0f, .94f}, {1.03f, .97f, .84f}, {.94f, .93f, .90f}, {1, 1, 1}, {.90f, .87f, .80f}, {1.04f, .95f, .78f}, {.88f, .95f, 1.03f},
    {1, 1, 1}, {.96f, .94f, .86f}, {1.04f, .90f, .80f}, {.86f, .85f, .83f}, {1.0f, .99f, .95f}, {.84f, .82f, .76f}, {1.0f, .96f, .87f}, {.92f, .96f, .90f}};

class Breaking : public Layer {
public:
    void init(View& v, Game&) override {
        chunks_.init(v);
        on_ = v.terrain.planting() && !v.models.pack().models.empty() && !std::getenv("WW2_WHOLE");
        if (on_) v.terrain.worn = [this](uint32_t x, uint32_t y, std::vector<map::Thing>& t) { harm_.wear(x, y, t); };
    }
    void begin(Game&) override { harm_.clear(), looks_.clear(), done_.clear(), dropped_.clear(), blows_.clear(), told_ = 0; }
    void save(Game&, savefile::File& f) override { if (on_) f.parts.push_back({"broken", harm_.save()}); }
    bool load(Game& g, const savefile::File& f) override {
        begin(g), last_ = g.minutes() * 60, heardTo_ = last_;
        if (const savefile::Part* p = f.find("broken")) harm_.load(p->bytes);          // a war can go on without its ruins
        return true;
    }
    void update(View& v, Game& g) override {
        g.embers.clear(), chunks_.begin(v);
        if (on_) hear(v, g), work(v, g), things(v, g);
        chunks_.end(v);
    }
    void shadow(View& v, Game&) override { chunks_.draw(v, true); }
    void draw(View& v, Game&) override { chunks_.draw(v, false); }
    void shutdown(Gpu& gpu) override { chunks_.shutdown(gpu); }

private:
    Harm harm_;
    Chunks chunks_;
    bool on_ = false;
    double last_ = 0;                                           // seconds of the game
    std::set<std::pair<int, int>> done_;                        // beats whose shots are in: key of the stand, its end
    std::set<std::tuple<int, int, int>> dropped_;               // bombs: tick, place, aircraft
    struct Blow { double at, x, y; float kilos; };
    std::deque<Blow> blows_;                                    // the last bursts, for the earth they throw up
    size_t told_ = 0;
    bool shelled_ = false;

    void hear(View& v, Game& g) {
        const double now = g.minutes() * 60;
        if (now < last_ - 60) begin(g);                         // another war, or an earlier day of this one
        last_ = now;
        auto burst = [&](double at, double x, double y, float kilos) { harm_.burst({at, x, y, kilos}), blows_.push_back({at, x, y, kilos}); };
        for (const auto& h : g.heard) {
            if (h.until && done_.insert({h.key, h.until}).second)
                for (const sound::Shot& s : h.shots) if (const float k = kilosOf(s); k > 0) burst(h.from + double(s.at) + double(s.flight), h.x + double(s.tx), h.y + double(s.ty), k);
            for (const sound::Raid& r : h.raids) if (r.state == sound::Raid::Hits) for (int k = 0; k < r.aircraft; ++k) {
                if (r.since(k, g.reel) < 0 || !dropped_.insert({r.tick, int(r.x * 7 + r.y), k}).second) continue;
                const sound::Point t = r.target(k);
                burst(now, h.x + double(r.x + t.x), h.y + double(r.y + t.y), 120);
                for (uint32_t q = 0; q < 4; ++q) { sound::Point o = r.small(k, q); burst(now, h.x + double(r.x + t.x + o.x), h.y + double(r.y + t.y + o.y), 23); }
            }
        }
        for (const Stand& s : g.stands) if (s.fought && s.now) for (const sim::Smoke& o : s.now->smokes)
            if (o.fixed) harm_.burn({now, double(o.until) * 60, s.scene.x + o.x, s.scene.y + o.y, float(o.radius)});
        for (const auto& t : g.tracks) harm_.press({t.at, t.x0, t.y0, t.x1, t.y1, t.half, t.tonnes});
        g.tracks.clear();
        // To look at it: WW2_SHELL=LONGITUDE:LATITUDE:RADIUS:SHELLS:KILOGRAMS lets so many fall there over half a minute.
        static const char* const trial = std::getenv("WW2_SHELL");
        if (trial && !shelled_ && v.camera.dist < 1000) {        // once somebody looks closely
            double lon = 0, lat = 0, radius = 60, x, y;
            float kilos = 1.4f;
            int many = 40;
            std::sscanf(trial, "%lf:%lf:%lf:%d:%f", &lon, &lat, &radius, &many, &kilos);
            map::project(lon, lat, x, y), shelled_ = true;
            for (int i = 0; i < many; ++i) { const double a = 6.2832 * double(chance(uint32_t(i), 1)), r = radius * std::sqrt(double(chance(uint32_t(i), 2))); burst(now + 2 + 28.0 * i / many, x + std::cos(a) * r, y + std::sin(a) * r, kilos); }
        }
        while (!blows_.empty() && (blows_.size() > 3000 || blows_.front().at < now - 90 * 60)) blows_.pop_front();
        while (done_.size() > 4000) done_.erase(done_.begin());
    }
    void work(View& v, Game& g) {
        map::World& w = v.world;
        harm_.step(last_, [&w](uint32_t x, uint32_t y) { auto t = std::make_unique<map::Tile>(); w.load(map::kThings, x, y, *t); return std::move(t->things); }, g.patient);
        for (size_t i = looks_.size(); i < harm_.all().size(); ++i) { looks_.push_back(find(v, harm_.all()[i])); if (looks_.back().whole < 0) harm_.undrawn(i); }
        for (const uint64_t k : harm_.changed()) v.terrain.reworn(k);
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

    // Which models stand for a broken thing: as it was, and what it can become. -1: there is none.
    struct Look { int whole = -1, holed = -1, half = -1, burning = -1, ruin = -1, flat = -1, torn = -1; bool sawn = false; float fit = 1; };      // sawn: a trunk with its middle at the origin; else it is thrown, foot at the origin, crown ahead
    std::vector<Look> looks_;
    Look find(View& v, const Broken& b) {
        const render::Pack& p = v.models.pack();
        Look l;
        l.whole = v.terrain.planting()->modelOf(b.thing, b.many, l.fit);
        if (l.whole < 0) return l;
        const std::string name = p.text(p.models[size_t(l.whole)].name);
        const size_t cut = name.rfind('_');
        const std::string stem = name.substr(0, cut), number = cut == std::string::npos ? "" : name.substr(cut);
        auto any = [&](const std::string& s) {                  // of the same number if there is one, else any
            if (const int m = p.find(s + number); m >= 0) return m;
            int found[12], n = 0;
            for (int i = 1; i < 12; ++i) if (const int m = p.find(s + "_" + std::to_string(i)); m >= 0) found[n++] = m;
            return n ? found[b.id % uint32_t(n)] : -1;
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
        if (l.ruin < 0) l.ruin = any(std::string(info.name) + "_Polish_Ruin");
        if (l.ruin < 0 && info.foot.x > 9) l.ruin = any("TownHouse_Polish_Ruin");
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
                g.embers.push_back({b.x, b.y, tall * (0.75f - 0.5f * burnt), std::max(f.x, 5.0f) * scale, strong, float(g.reel.since(b.lit)), b.id, Game::Ember::House});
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
            if (l.ruin >= 0) put(l.ruin, false, 0);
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
            } else if (k == map::Fence || k == map::Yard || k == map::Shed || k == map::Rick) some(k == map::Rick ? Chunks::Straw : Chunks::Board, 12);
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
