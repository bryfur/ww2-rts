// The war on the map: who holds the land, the front, divisions, corps and armies, where they are going, and on request
// their supply. Draws what the player's side knows of the enemy, not what is true (F7 shows the truth, for testing).
//   F6 supply   F7 everything   left click on a counter: details   right click: orders to it   Backspace: back to its staff
#include "app/game.hpp"
#include "campaign/campaign.hpp"
#include <SDL3/SDL.h>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <unordered_map>
#include "campaign_counter_frag.h"
#include "campaign_counter_vert.h"
#include "campaign_line_frag.h"
#include "campaign_line_vert.h"

namespace app {
namespace {
using namespace campaign;

float ramp(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }
uint32_t fade(uint32_t c, float a) { return (c & 0xffffff) | uint32_t(float(c >> 24) * std::clamp(a, 0.0f, 1.0f)) << 24; }
constexpr uint32_t kOurs = 0xffa85a28u, kTheirs = 0xff2a28b4u;                      // 0xAABBGGRR: blue and red, as on staff maps
constexpr float kWide = 1.42f;

class Theatre : public Layer {
public:
    void init(View& v, Game& g) override;
    bool event(const SDL_Event& e, View& v, Game& g) override;
    void update(View& v, Game& g) override;
    void overlay(View& v, Game& g) override;
    void shutdown(Gpu& gpu) override;

private:
    struct Piece { float x, y, fx, fy, size, alpha; uint32_t fill, look; float strength, supply, heading, pad; };
    struct Corner { float x, y, u, w; uint32_t a, b; float soft; uint32_t kind; };
    struct Line { std::vector<float> xy; bool ring = false, third = false; };  // map metres; the hostile side is on its left
    struct Shown {                                              // one counter
        int key;                                                // unit, or headquarters + kStaff
        double x, y;
        float sx = 0, sy = 0, px = 0, py = 0, alpha = 1;
        Piece piece{};
        std::string label;
        std::vector<int> units;
    };
    struct Memory { float ox = 0, oy = 0; bool fresh = true; };
    static constexpr int kStaff = 1 << 20;

    void owners(View& v);
    void fronts();
    void counters(View& v, Game& g);
    void arrows(View& v);
    void ribbon(const std::vector<std::pair<float, float>>& p, float half, uint32_t a, uint32_t b, uint32_t kind, bool taper = false);
    void flush(View& v);
    void card(View& v, const Shown& s);
    uint32_t fill(uint8_t nation) const;
    bool project(View& v, double x, double y, float& sx, float& sy) const { return v.project(x, y, v.terrain.groundAt(x, y), sx, sy); }
    std::string shortName(const std::string& n) const;

    std::unique_ptr<Campaign> war_;
    std::shared_ptr<Ground> ground_;
    std::vector<uint8_t> drawn_;                                // owners already on the map's texture
    std::vector<uint8_t> original_;                             // the map's own kilometre grid is World::owner, 1939
    std::vector<Line> lines_;
    std::vector<Corner> corners_;
    std::vector<Shown> shown_;
    std::unordered_map<int, Memory> memory_;
    int version_ = -1;
    uint8_t player_ = 0;
    bool all_ = false, supply_ = false;
    int selected_ = -1, hovered_ = -1;
    float mx_ = -1, my_ = -1;
    VkPipelineLayout layout_ = VK_NULL_HANDLE;
    VkPipeline counter_ = VK_NULL_HANDLE, line_ = VK_NULL_HANDLE;
};

void Theatre::init(View& v, Game&) {
    layout_ = v.gpu.layout(16);
    PipelineInfo p{campaign_counter_vert, campaign_counter_frag, layout_, v.gpu.target.format};
    p.write = false, p.blend = true;
    counter_ = v.gpu.pipeline(p);
    p.vert = campaign_line_vert, p.frag = campaign_line_frag;
    line_ = v.gpu.pipeline(p);
    all_ = std::getenv("WW2_SEE_ALL") != nullptr, supply_ = std::getenv("WW2_SUPPLY") != nullptr;

    std::string error;
    ground_ = readGround(v.world, error);
    auto war = std::make_unique<Campaign>();
    std::vector<std::string> notes;
    if (!ground_ || !readStart(findFiles("."), v.world, ground_, *war, error, notes)) { fprintf(stderr, "no campaign: %s\n", error.c_str()); return; }
    if (const char* s = std::getenv("WW2_SEED")) war->seed = strtoull(s, nullptr, 10);
    war_ = std::move(war);
    drawn_ = ground_->home;
    for (size_t i = 0; i < war_->nations.size(); ++i) if (war_->nations[i].name == "Germany") player_ = uint8_t(i);
}

void Theatre::shutdown(Gpu& gpu) {
    if (!layout_) return;
    vkDestroyPipeline(gpu.device, counter_, nullptr), vkDestroyPipeline(gpu.device, line_, nullptr), vkDestroyPipelineLayout(gpu.device, layout_, nullptr);
    layout_ = VK_NULL_HANDLE;
}

bool Theatre::event(const SDL_Event& e, View& v, Game&) {
    if (!war_) return false;
    if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat) {
        if (e.key.key == SDLK_F6) return supply_ = !supply_, true;
        if (e.key.key == SDLK_F7) return all_ = !all_, true;
        if (e.key.key == SDLK_BACKSPACE && selected_ >= 0 && selected_ < kStaff) return war_->release(selected_), true;
    }
    int ww = 1, wh = 1;
    if (SDL_Window* w = SDL_GetWindowFromEvent(&e)) SDL_GetWindowSize(w, &ww, &wh);
    if (e.type == SDL_EVENT_MOUSE_MOTION) mx_ = e.motion.x * v.w / float(ww), my_ = e.motion.y * v.h / float(wh);
    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_LEFT) {
        selected_ = hovered_;
        return hovered_ >= 0;
    }
    if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && e.button.button == SDL_BUTTON_RIGHT && selected_ >= 0 && selected_ < kStaff) {
        const Unit& u = war_->units[size_t(selected_)];
        double x, y;
        if (!war_->friends(player_, u.nation) || !v.pick(mx_, my_, x, y)) return false;
        int c = ground_->cellAt(x, y);
        if (c < 0) return false;
        return war_->order(selected_, war_->enemies(u.nation, war_->owner[size_t(c)]) ? Mission::Attack : Mission::Withdraw, c);
    }
    return false;
}

void Theatre::update(View& v, Game& g) {
    g.war = war_.get();
    if (!war_) return;
    // Catch up with the clock: at once when far behind (a screenshot, a long jump), a slice of a frame at a time otherwise.
    const int due = int(g.minutes() / 60);
    const bool jump = due - war_->hour > 24;
    auto until = std::chrono::steady_clock::now() + std::chrono::milliseconds(10);
    while (war_->hour < due && (jump || std::chrono::steady_clock::now() < until)) war_->step();
    if (version_ != war_->version || version_ < 0) version_ = war_->version, owners(v), fronts();
}

// ---- Whose land -----------------------------------------------------------------------------------------------
// The map keeps owners by the kilometre, the war by 8 km. Conquered squares are drawn with soft edges, and never spill
// over a border of 1939 that has not been crossed.
void Theatre::owners(View& v) {
    const Ground& g = *ground_;
    const int side = int(v.world.ownerSide), k = kCell / 1000;
    const int bx = int((g.x0 - map::kX0) / 1000), by = int((g.y0 - map::kY0) / 1000);
    int x0 = g.w, y0 = g.h, x1 = -1, y1 = -1;
    for (int c : g.landCells) if (war_->owner[size_t(c)] != drawn_[size_t(c)]) x0 = std::min(x0, g.x(c)), x1 = std::max(x1, g.x(c)), y0 = std::min(y0, g.y(c)), y1 = std::max(y1, g.y(c));
    if (version_ == 0 || x1 < 0) {                              // the first time: Danzig, which the campaign counts as German
        if (x1 < 0 && version_ > 0) return;
        x0 = y0 = 1 << 20, x1 = y1 = -1;
        for (int y = 0; y < g.h * k; ++y) for (int x = 0; x < g.w * k; ++x) {
            uint8_t o = v.world.owner[size_t(y + by) * size_t(side) + size_t(x + bx)];
            if (o && o != 255 && o < war_->nations.size() && war_->nations[o].name == "Danzig") x0 = std::min(x0, x / k), x1 = std::max(x1, x / k), y0 = std::min(y0, y / k), y1 = std::max(y1, y / k);
        }
        if (x1 < 0) return;
    }
    x0 = std::max(1, x0 - 1), y0 = std::max(1, y0 - 1), x1 = std::min(g.w - 2, x1 + 1), y1 = std::min(g.h - 2, y1 + 1);
    drawn_ = war_->owner;
    const int w = (x1 - x0 + 1) * k, h = (y1 - y0 + 1) * k;
    std::vector<uint8_t> out(size_t(w) * size_t(h));
    for (int j = 0; j < h; ++j) for (int i = 0; i < w; ++i) {
        const int kx = x0 * k + i, ky = y0 * k + j;
        uint8_t was = v.world.owner[size_t(ky + by) * size_t(side) + size_t(kx + bx)];
        uint8_t& o = out[size_t(j) * size_t(w) + size_t(i)];
        o = was;
        if (!was || was == 255 || was >= war_->nations.size()) continue;
        if (war_->nations[was].name == "Danzig") was = player_, o = was;
        if (!war_->nations[was].foes && was != player_) continue;
        // The four squares around this kilometre vote with their nearness.
        float fx = (float(kx) + 0.5f) / float(k) - 0.5f, fy = (float(ky) + 0.5f) / float(k) - 0.5f;
        int cx = int(std::floor(fx)), cy = int(std::floor(fy));
        fx -= float(cx), fy -= float(cy);
        uint8_t who[4]; float vote[4] = {};
        int n = 0;
        for (int q = 0; q < 4; ++q) {
            int c = (cy + (q >> 1)) * g.w + cx + (q & 1);
            float s = (q & 1 ? fx : 1 - fx) * (q >> 1 ? fy : 1 - fy);
            if (!g.land[size_t(c)]) continue;
            uint8_t a = g.home[size_t(c)] == war_->owner[size_t(c)] ? was : war_->owner[size_t(c)];
            if (g.home[size_t(c)] != was && g.home[size_t(c)] == war_->owner[size_t(c)]) s *= 0.2f;      // the land beyond the border says little
            int f = 0;
            while (f < n && who[f] != a) ++f;
            if (f == n) who[n++] = a;
            vote[f] += s;
        }
        int best = -1;
        for (int f = 0; f < n; ++f) if (best < 0 || vote[f] > vote[best]) best = f;
        if (best >= 0 && (who[best] == was || war_->enemies(was, who[best]) || war_->nations[was].fallen)) o = who[best];
    }
    v.terrain.own(uint32_t(x0 * k + bx), uint32_t(y0 * k + by), uint32_t(w), uint32_t(h), out.data());
}

// ---- The front -----------------------------------------------------------------------------------------------
// Between hostile squares: a level line of "ours minus theirs", smoothed a little, then rounded.
void Theatre::fronts() {
    lines_.clear();
    const Ground& g = *ground_;
    const Campaign& c = *war_;
    int x0 = g.w, y0 = g.h, x1 = 0, y1 = 0;
    std::vector<int8_t> side(g.size(), 0);                      // 1 ours, -1 against us, 0 neither
    for (int q : g.landCells) {
        uint8_t o = c.owner[size_t(q)];
        if (!c.war(o)) continue;
        side[size_t(q)] = c.friends(player_, o) ? 1 : c.enemies(player_, o) ? -1 : 0;
        // The Soviet Union's own front against Poland is on the map as well.
        if (!side[size_t(q)]) side[size_t(q)] = 2;
        x0 = std::min(x0, g.x(q)), x1 = std::max(x1, g.x(q)), y0 = std::min(y0, g.y(q)), y1 = std::max(y1, g.y(q));
    }
    auto at = [&](int x, int y) { return x < 0 || y < 0 || x >= g.w || y >= g.h ? int8_t(0) : side[size_t(y * g.w + x)]; };
    for (int pass = 0; pass < 2; ++pass) {                      // 0: we against them; 1: the third party against them
        const int8_t us = pass ? 2 : 1;
        auto value = [&](int x, int y, bool& ok) {              // at a square's centre
            int8_t s = at(x, y);
            ok = s == us || s == -1;
            if (!ok) return 0.0f;
            float sum = 0, w = 0;
            for (int j = -1; j <= 1; ++j) for (int i = -1; i <= 1; ++i) {
                int8_t t = at(x + i, y + j);
                if (t != us && t != -1) continue;
                float k = i || j ? (i && j ? 0.35f : 0.6f) : 2.6f;
                sum += t == us ? k : -k, w += k;
            }
            return sum / w;
        };
        struct Piece { float ax, ay, bx, by; };
        std::vector<Piece> pieces;
        for (int y = y0 - 1; y <= y1; ++y) for (int x = x0 - 1; x <= x1; ++x) {
            if (at(x, y) == at(x + 1, y) && at(x, y) == at(x, y + 1) && at(x, y) == at(x + 1, y + 1)) continue;
            bool ok[4];
            float f[4] = {value(x, y, ok[0]), value(x + 1, y, ok[1]), value(x + 1, y + 1, ok[2]), value(x, y + 1, ok[3])};
            // On a coast or beside a neutral the missing corner takes its neighbours' mean, so that lines reach the shore.
            int known = ok[0] + ok[1] + ok[2] + ok[3];
            if (known < 2) continue;
            for (int i = 0; i < 4; ++i) if (!ok[i]) { float s = 0; int n = 0; for (int d : {1, 3}) if (ok[(i + d) & 3]) s += f[(i + d) & 3], ++n; f[i] = n ? s / float(n) : 0.01f; }
            static const float cx[4] = {0, 1, 1, 0}, cy[4] = {0, 0, 1, 1};
            float hx[4], hy[4]; int n = 0; bool up[4];
            for (int e = 0; e < 4; ++e) {
                int a = e, b = (e + 1) & 3;
                if ((f[a] > 0) == (f[b] > 0)) continue;
                float t = f[a] / (f[a] - f[b]);
                hx[n] = float(x) + cx[a] + (cx[b] - cx[a]) * t, hy[n] = float(y) + cy[a] + (cy[b] - cy[a]) * t, up[n] = f[a] > 0, ++n;
            }
            // Leaving through an edge from ours to theirs, going round the square, keeps our land on the right.
            for (int i = 0; i + 1 < n; i += 2) {
                int a = i, b = i + 1;
                if (!up[a]) std::swap(a, b);
                pieces.push_back({hx[a], hy[a], hx[b], hy[b]});
            }
        }
        // Join them end to end.
        auto key = [](float x, float y) { return int64_t(std::lround(x * 1024)) << 32 | uint32_t(std::lround(y * 1024)); };
        std::unordered_map<int64_t, int> starts, ends;
        for (size_t i = 0; i < pieces.size(); ++i) starts[key(pieces[i].ax, pieces[i].ay)] = int(i), ends[key(pieces[i].bx, pieces[i].by)] = int(i);
        std::vector<uint8_t> used(pieces.size());
        for (size_t i = 0; i < pieces.size(); ++i) {
            if (used[i]) continue;
            size_t first = i;
            for (int guard = 0; guard < 20000; ++guard) {
                auto it = ends.find(key(pieces[first].ax, pieces[first].ay));
                if (it == ends.end() || used[size_t(it->second)] || size_t(it->second) == i) break;
                first = size_t(it->second);
            }
            std::vector<std::pair<float, float>> p{{pieces[first].ax, pieces[first].ay}};
            for (size_t k = first;;) {
                used[k] = 1, p.push_back({pieces[k].bx, pieces[k].by});
                auto it = starts.find(key(pieces[k].bx, pieces[k].by));
                if (it == starts.end() || used[size_t(it->second)]) break;
                k = size_t(it->second);
            }
            Line l;
            l.third = pass;
            l.ring = p.size() > 3 && std::hypot(p.front().first - p.back().first, p.front().second - p.back().second) < 0.01f;
            float along = 0;                                    // scraps between two squares say nothing
            for (size_t k = 0; k + 1 < p.size(); ++k) along += std::hypot(p[k + 1].first - p[k].first, p[k + 1].second - p[k].second);
            if (along < (l.ring ? 4.5f : 2.5f)) continue;
            for (int round = 0; round < 3; ++round) {           // cut the corners
                std::vector<std::pair<float, float>> q;
                if (!l.ring) q.push_back(p.front());
                for (size_t k = 0; k + 1 < p.size(); ++k) {
                    auto [ax, ay] = p[k]; auto [bx, by] = p[k + 1];
                    q.push_back({ax * 0.75f + bx * 0.25f, ay * 0.75f + by * 0.25f}), q.push_back({ax * 0.25f + bx * 0.75f, ay * 0.25f + by * 0.75f});
                }
                q.push_back(l.ring ? q.front() : p.back());
                p = std::move(q);
            }
            for (auto [x, y] : p) l.xy.push_back(float(g.x0 + (double(x) + 0.5) * kCell)), l.xy.push_back(float(g.y0 + (double(y) + 0.5) * kCell));
            lines_.push_back(std::move(l));
        }
    }
}

// A band along points on the screen. `u` runs from 0 to 1 along it, `w` from -1 to 1 across.
void Theatre::ribbon(const std::vector<std::pair<float, float>>& p, float half, uint32_t a, uint32_t b, uint32_t kind, bool taper) {
    const size_t n = p.size();
    if (n < 2) return;
    std::vector<std::pair<float, float>> normal(n);
    for (size_t i = 0; i < n; ++i) {
        auto s = p[i ? i - 1 : 0], t = p[std::min(i + 1, n - 1)];
        float dx = t.first - s.first, dy = t.second - s.second, l = std::max(1e-3f, std::hypot(dx, dy));
        normal[i] = {-dy / l, dx / l};
    }
    for (size_t i = 0; i + 1 < n; ++i) {
        float u0 = float(i) / float(n - 1), u1 = float(i + 1) / float(n - 1), h0 = taper ? half * (0.35f + 0.65f * u0) : half, h1 = taper ? half * (0.35f + 0.65f * u1) : half;
        auto put = [&](size_t k, float s, float u, float h) { corners_.push_back({p[k].first + normal[k].first * s * h, p[k].second + normal[k].second * s * h, u, s, a, b, h, kind}); };
        put(i, -1, u0, h0), put(i, 1, u0, h0), put(i + 1, -1, u1, h1), put(i + 1, -1, u1, h1), put(i, 1, u0, h0), put(i + 1, 1, u1, h1);
    }
}
void Theatre::flush(View& v) {
    if (corners_.empty()) return;
    Slice s = v.gpu.alloc(corners_.size() * sizeof(Corner));
    std::memcpy(s.map, corners_.data(), corners_.size() * sizeof(Corner));
    struct { VkDeviceAddress at; float w, h; } push{s.address, v.w, v.h};
    vkCmdBindPipeline(v.gpu.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, line_);
    vkCmdPushConstants(v.gpu.cmd, layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof push, &push);
    vkCmdDraw(v.gpu.cmd, uint32_t(corners_.size()), 1, 0, 0);
    corners_.clear();
}

// ---- Counters ------------------------------------------------------------------------------------------------
uint32_t Theatre::fill(uint8_t n) const {
    const std::string& s = war_->nations[n].name;
    if (s == "Germany") return 0xff4b5548u;                     // the units layer's field grey and Polish red
    if (s == "Poland") return 0xff2d24b8u;
    if (s == "Soviet Union") return 0xff24247au;
    if (s == "France") return 0xff8a4a2cu;
    if (s == "United Kingdom") return 0xff3f6c8cu;
    if (s == "Slovakia") return 0xff7a6a50u;
    if (s == "Italy") return 0xff4a6e3au;
    return 0xff5e6468u;
}
std::string Theatre::shortName(const std::string& n) const {
    size_t d = 0;
    while (d < n.size() && std::isdigit(static_cast<unsigned char>(n[d]))) ++d;
    if (d) return n.substr(0, d);
    std::string o = n;
    for (const char* w : {"Independent Operational Group ", "Operational Group ", "Field Army ", "Army ", "Corps ", "Group ", "Frontier Guard Command "}) if (o.rfind(w, 0) == 0) { o = o.substr(std::strlen(w)); break; }
    size_t cut = std::string::npos;
    for (const char* w : {" Cavalry", " Corps", " Army", " Brigade", " Mountain", " Division", " garrison", " Armoured", " Infantry", " Motor"}) cut = std::min(cut, o.find(w));
    return o.substr(0, cut);
}

void Theatre::counters(View& v, Game& g) {
    const Campaign& c = *war_;
    const Ground& gr = *ground_;
    const float dist = float(v.camera.dist), S = v.scale;
    shown_.clear();
    // How high up each size is drawn: divisions to about 550 km, corps to 1,300 km, armies above.
    const float divisions = 1 - ramp(480e3f, 620e3f, dist), corps = ramp(480e3f, 620e3f, dist) * (1 - ramp(1150e3f, 1450e3f, dist)), armies = ramp(1150e3f, 1450e3f, dist) * (1 - ramp(4.2e6f, 5.0e6f, dist));
    const auto& reports = c.known[player_];
    struct Place { bool shown = false, vague = false; double x = 0, y = 0; float alpha = 1; };
    std::vector<Place> place(c.units.size());
    for (size_t i = 0; i < c.units.size(); ++i) {
        const Unit& u = c.units[i];
        if (u.gone_()) continue;
        Place& p = place[i];
        int cell = u.cell;
        if (!all_ && c.enemies(player_, u.nation)) {
            if (i >= reports.size() || reports[i].cell < 0) continue;
            cell = reports[i].cell, p.vague = c.hour - reports[i].hour > 9, p.alpha = 1 - 0.6f * ramp(12, 60, float(c.hour - reports[i].hour));
        }
        p.x = gr.mapX(cell), p.y = gr.mapY(cell), p.shown = true;
        if (cell == u.cell && u.next >= 0) { double f = double(u.gone) / 1000; p.x += (gr.mapX(u.next) - p.x) * f, p.y += (gr.mapY(u.next) - p.y) * f; }
    }
    auto kindOf = [&](const Unit& u) -> uint32_t {
        switch (c.types[size_t(u.type)].kind) { case Type::Cavalry: return 1; case Type::Mountain: return 2; case Type::Motor: return 3; case Type::Panzer: return 4; case Type::Fortress: return 5; default: return 0; }
    };
    if (divisions > 0.01f) {
        std::unordered_map<int64_t, size_t> square;             // several on one square share a stack
        for (size_t i = 0; i < c.units.size(); ++i) {
            const Unit& u = c.units[i];
            if (!place[i].shown) continue;
            float a = divisions * place[i].alpha;
            // Close up, the companies of the battle that is being fought take over.
            if (g.now()) a *= std::max(ramp(float(Game::kHandOverNear), float(Game::kHandOverFar), dist), ramp(30e3f, 45e3f, float(std::hypot(place[i].x - g.scene.x - 11000, place[i].y - g.scene.y - 11000))));
            if (a < 0.01f) continue;
            int64_t key = int64_t(gr.cellAt(place[i].x, place[i].y)) << 8 | u.nation;
            if (auto it = square.find(key); it != square.end() && u.next < 0) { shown_[it->second].units.push_back(int(i)); continue; }
            Shown s{int(i), place[i].x, place[i].y};
            s.alpha = a, s.units = {int(i)}, square[key] = shown_.size();
            shown_.push_back(std::move(s));
        }
        for (Shown& s : shown_) {
            const Unit& u = c.units[size_t(s.key)];
            const Type& t = c.types[size_t(u.type)];
            const bool vague = place[size_t(s.key)].vague;
            uint32_t state = vague ? 0 : u.state == State::OnTrain || u.train >= Rail::Loading ? 5 : u.cut >= 24 ? 4 : u.state == State::Routed ? 3 : u.state == State::Withdrawing ? 2 : c.war(u.nation) && u.cohesion < 560 && u.state == State::Ready ? 1 : 0;
            float hx = 0;
            const int to = u.next >= 0 ? u.next : -1;
            bool moving = to >= 0 && !vague && c.war(u.nation);
            if (moving) { float ax, ay, bx, by; if (project(v, gr.mapX(u.cell), gr.mapY(u.cell), ax, ay) && project(v, gr.mapX(to), gr.mapY(to), bx, by)) hx = std::atan2(by - ay, bx - ax); }
            const bool big = t.men >= 9000 || t.name.find("ivision") != std::string::npos;
            s.piece.look = kindOf(u) | (big ? 2u : 1u) << 8 | state << 12 | uint32_t(vague) << 18 | uint32_t(moving) << 19 | uint32_t(supply_) << 20 | uint32_t(!c.war(u.nation)) << 21 | uint32_t(std::min<size_t>(2, s.units.size() - 1)) << 24;
            s.piece.strength = float(u.men) / float(std::max(1, u.start)) * (0.4f + 0.6f * float(u.cohesion) / 1000), s.piece.supply = float(c.stores(u)) / 1000, s.piece.heading = hx;
            s.piece.size = 25 * S * (0.72f + 0.28f * (1 - ramp(220e3f, 480e3f, dist)));
            if (dist < 380e3f || !c.war(u.nation)) s.label = shortName(u.name);
            if (!c.war(u.nation)) s.alpha *= 0.7f, s.piece.size *= 0.85f, s.label = dist < 250e3f ? s.label : "";
        }
    }
    auto staffs = [&](int level, float alpha) {
        std::unordered_map<int, size_t> at;
        for (size_t i = 0; i < c.units.size(); ++i) {
            const Unit& u = c.units[i];
            if (!place[i].shown) continue;
            int h = u.hq;                                       // the corps, or the army over it; divisions held by an army show as that army's group
            while (h >= 0 && c.hqs[size_t(h)].level < level && c.hqs[size_t(h)].parent >= 0 && c.hqs[size_t(c.hqs[size_t(h)].parent)].level <= level) h = c.hqs[size_t(h)].parent;
            if (h < 0) continue;
            if (c.hqs[size_t(h)].level > 2 && c.war(u.nation)) continue;
            auto [it, fresh] = at.try_emplace(h, shown_.size());
            if (fresh) shown_.push_back({kStaff + h, 0, 0});
            shown_[it->second].units.push_back(int(i));
        }
        for (auto& [h, k] : at) {
            Shown& s = shown_[k];
            const Hq& q = c.hqs[size_t(h)];
            double w = 0; float men = 0, start = 0, sup = 0, coh = 0; int votes[7] = {}, vague = 0, moving = 0;
            for (int i : s.units) {
                const Unit& u = c.units[size_t(i)];
                double m = std::max(1.0f, c.power(u, false));
                s.x += place[size_t(i)].x * m, s.y += place[size_t(i)].y * m, w += m;
                men += float(u.men), start += float(u.start), sup += float(c.stores(u)) * float(m), coh += float(u.cohesion) * float(m), ++votes[kindOf(u)], vague += place[size_t(i)].vague, moving += u.next >= 0;
            }
            s.x /= w, s.y /= w;
            // On its strongest division's ground rather than in the empty middle.
            double best = 1e18, bx = s.x, by = s.y;
            for (int i : s.units) if (double d = std::hypot(place[size_t(i)].x - s.x, place[size_t(i)].y - s.y); d < best) best = d, bx = place[size_t(i)].x, by = place[size_t(i)].y;
            s.x = s.x * 0.5 + bx * 0.5, s.y = s.y * 0.5 + by * 0.5;
            int kind = int(std::max_element(votes, votes + 6) - votes);
            if ((votes[4] + votes[3]) * 2 >= int(s.units.size())) kind = votes[4] ? 4 : 3;
            const bool calm = !c.war(q.nation), dim = vague * 2 > int(s.units.size());
            s.piece.look = uint32_t(kind) | uint32_t(q.level + 2) << 8 | uint32_t(dim) << 18 | uint32_t(supply_) << 20 | uint32_t(calm) << 21;
            s.piece.strength = men / std::max(1.0f, start) * (0.4f + 0.6f * coh / float(w) / 1000), s.piece.supply = sup / float(w) / 1000;
            s.piece.size = (level == 2 ? 27.0f : 24.0f) * S, s.alpha = alpha * (calm ? 0.75f : 1);
            if (!calm || dist < 1.6e6f) s.label = shortName(q.name);         // from far up, only those at war are named
            if (s.label.size() > 22) s.label.clear();
        }
    };
    if (corps > 0.01f) staffs(1, corps);
    if (armies > 0.01f) staffs(2, armies);

    // To the screen, then apart: counters push each other aside a little and keep a pin on their true place.
    size_t n = 0;
    for (Shown& s : shown_) {
        // Low down one looks far over the land: without a limit half of Europe's armies would line the horizon.
        s.alpha *= 1 - ramp(3 * dist + 12e3f, 5 * dist + 25e3f, float(std::hypot(s.x - v.camera.x, s.y - v.camera.y)));
        if (s.alpha < 0.01f) continue;
        if (!project(v, s.x, s.y, s.sx, s.sy) || s.sx < -80 || s.sy < -80 || s.sx > v.w + 80 || s.sy > v.h + 80) continue;
        Memory& m = memory_[s.key];
        s.px = s.sx + m.ox, s.py = s.sy + m.oy;
        if (m.fresh) s.py = s.sy;
        if (&s != &shown_[n]) shown_[n] = std::move(s);
        ++n;
    }
    shown_.resize(n);
    const int rounds = memory_.empty() ? 40 : 14;
    std::vector<std::vector<int>> grid;
    const float cell = 90 * S;
    const int gw = int(v.w / cell) + 4, gh = int(v.h / cell) + 4;
    for (int round = 0; round < rounds; ++round) {
        grid.assign(size_t(gw * gh), {});
        auto slot = [&](const Shown& s) { return std::clamp(int(s.py / cell) + 2, 0, gh - 1) * gw + std::clamp(int(s.px / cell) + 2, 0, gw - 1); };
        for (size_t i = 0; i < n; ++i) grid[size_t(slot(shown_[i]))].push_back(int(i));
        for (size_t i = 0; i < n; ++i) {
            Shown& a = shown_[i];
            int at = slot(a);
            for (int dy = -1; dy <= 1; ++dy) for (int dx = -1; dx <= 1; ++dx) {
                int k = at + dy * gw + dx;
                if (k < 0 || k >= gw * gh) continue;
                for (int j : grid[size_t(k)]) if (j > int(i)) {
                    Shown& b = shown_[size_t(j)];
                    float w = (a.piece.size + b.piece.size) * 0.5f * (kWide + 0.12f), h = (a.piece.size + b.piece.size) * 0.5f * 1.34f;
                    float ox = w - std::fabs(a.px - b.px), oy = h - std::fabs(a.py - b.py);
                    if (ox <= 0 || oy <= 0) continue;
                    if (ox / w < oy / h) { float s = (a.px < b.px || (a.px == b.px && i % 2) ? -1.0f : 1.0f) * ox * 0.26f; a.px += s, b.px -= s; }
                    else { float s = (a.py < b.py ? -1.0f : 1.0f) * oy * 0.26f; a.py += s, b.py -= s; }
                }
            }
            a.px += (a.sx - a.px) * 0.05f, a.py += (a.sy - a.py) * 0.05f;
            float ox = a.px - a.sx, oy = a.py - a.sy, l = std::hypot(ox, oy), most = 70 * S;
            if (l > most) a.px = a.sx + ox / l * most, a.py = a.sy + oy / l * most;
        }
    }
    const float follow = std::min(1.0f, v.dt * 9);
    std::unordered_map<int, Memory> next;
    for (Shown& s : shown_) {
        Memory m = memory_[s.key];
        float ox = s.px - s.sx, oy = s.py - s.sy;
        if (m.fresh) m.ox = ox, m.oy = oy, m.fresh = false;
        else m.ox += (ox - m.ox) * follow, m.oy += (oy - m.oy) * follow;
        s.px = s.sx + m.ox, s.py = s.sy + m.oy;
        next[s.key] = m;
    }
    memory_ = std::move(next);

    hovered_ = -1;
    for (const Shown& s : shown_) if (std::fabs(mx_ - s.px) < s.piece.size * 0.72f && std::fabs(my_ - s.py) < s.piece.size * 0.5f) hovered_ = s.key;
    std::sort(shown_.begin(), shown_.end(), [&](const Shown& a, const Shown& b) {        // whoever is at war, and nearer, on top
        bool wa = !(a.piece.look >> 21 & 1), wb = !(b.piece.look >> 21 & 1);
        return wa != wb ? wb : a.py != b.py ? a.py < b.py : a.key < b.key;
    });
    std::vector<Piece> pieces;
    for (Shown& s : shown_) {
        Piece& p = s.piece;
        p.x = s.px, p.y = s.py, p.fx = s.sx, p.fy = s.sy, p.alpha = s.alpha, p.fill = fill(s.key >= kStaff ? c.hqs[size_t(s.key - kStaff)].nation : c.units[size_t(s.key)].nation);
        p.look |= uint32_t(s.key == selected_) << 16 | uint32_t(s.key == hovered_) << 17;
        pieces.push_back(p);
    }
    if (!pieces.empty()) {
        Slice s = v.gpu.alloc(pieces.size() * sizeof(Piece));
        std::memcpy(s.map, pieces.data(), pieces.size() * sizeof(Piece));
        struct { VkDeviceAddress at; float w, h; } push{s.address, v.w, v.h};
        vkCmdBindPipeline(v.gpu.cmd, VK_PIPELINE_BIND_POINT_GRAPHICS, counter_);
        vkCmdPushConstants(v.gpu.cmd, layout_, VK_SHADER_STAGE_VERTEX_BIT | VK_SHADER_STAGE_FRAGMENT_BIT, 0, sizeof push, &push);
        vkCmdDraw(v.gpu.cmd, 6, uint32_t(pieces.size()) * 2, 0, 0);
    }
    for (const Shown& s : shown_) if (!s.label.empty()) {
        Text::Style st{11.5f * S, fade(0xff14110eu, s.alpha), fade(0xd8ecf2f5u, s.alpha)};
        v.text.add(s.px + s.piece.size * 0.76f, s.py + 4 * S, s.label, st);
    }
}

// ---- Where they are going ------------------------------------------------------------------------------------
void Theatre::arrows(View& v) {
    const Campaign& c = *war_;
    const Ground& g = *ground_;
    const float dist = float(v.camera.dist);
    const float a = ramp(110e3f, 220e3f, dist) * (1 - ramp(2.4e6f, 3.4e6f, dist));
    if (a < 0.01f) return;
    for (size_t h = 0; h < c.hqs.size(); ++h) {
        const Hq& q = c.hqs[h];
        if (q.level < 1 || q.level > 2 || !c.war(q.nation) || c.nations[q.nation].fallen || q.objective < 0) continue;
        const bool ours = c.friends(player_, q.nation), third = !ours && !c.enemies(player_, q.nation);
        if (!ours && !third && !all_) continue;                 // the enemy's plans are his own
        if (q.stance != Stance::Attack && q.plan != Hq::Strike && q.plan != Hq::FallBack) continue;
        if (q.plan == Hq::Halt || q.plan == Hq::Line || q.plan == Hq::None) continue;
        // Its divisions on the attack: from their middle towards the objective, no further than three days would take them.
        double x = 0, y = 0; int n = 0;
        bool corps = false;
        for (size_t i = 0; i < c.units.size(); ++i) {
            const Unit& u = c.units[i];
            if (u.hq != int(h) || !u.inField() || u.held || (u.mission != Mission::Attack && u.mission != Mission::Withdraw)) continue;
            x += g.mapX(u.cell), y += g.mapY(u.cell), ++n;
        }
        for (const Hq& k : c.hqs) corps |= k.parent == int(h);
        if (n < 2 || (q.level == 2 && corps && dist < 1.3e6f && n < 3)) continue;
        x /= n, y /= n;
        double tx = g.mapX(q.objective), ty = g.mapY(q.objective), dx = tx - x, dy = ty - y, l = std::hypot(dx, dy);
        const double most = std::clamp(double(dist) * 0.16, 40e3, 130e3);
        if (l < 14e3) continue;
        if (l > most) dx *= most / l, dy *= most / l, l = most;
        std::vector<std::pair<float, float>> p;
        const double bend = (h % 2 ? 0.09 : -0.09);
        for (int i = 0; i <= 14; ++i) {
            double f = 0.10 + 0.90 * i / 14, s = 4 * f * (1 - f) * bend;
            float sx, sy;
            if (!project(v, x + dx * f - dy * s, y + dy * f + dx * s, sx, sy)) { p.clear(); break; }
            p.push_back({sx, sy});
        }
        if (p.size() < 5) continue;
        const float S = v.scale, half = 6.0f * S;
        float hx = p.back().first - p[p.size() - 3].first, hy = p.back().second - p[p.size() - 3].second, hl = std::max(1e-3f, std::hypot(hx, hy));
        hx /= hl, hy /= hl;
        const uint32_t body = fade(ours ? kOurs : third ? 0xff24247au : kTheirs, 0.78f * a), rim = fade(0xffe8f0f4u, 0.7f * a);
        ribbon(p, half, body, rim, 2, true);
        const auto [ex, ey] = p.back();                         // the head: rim first, then the colour
        for (int k = 0; k < 2; ++k) {
            const float w = (k ? 12.0f : 14.5f) * S, f = (k ? 17.0f : 20.0f) * S, b = k ? 0.0f : 1.6f * S;
            const uint32_t col = k ? body : rim;
            auto put = [&](float x_, float y_) { corners_.push_back({x_, y_, 1, 0, col, col, 100, 0}); };
            put(ex - hy * w - hx * b, ey + hx * w - hy * b), put(ex + hy * w - hx * b, ey - hx * w - hy * b), put(ex + hx * f, ey + hy * f);
        }
    }
}

// Details of the counter under the pointer, or of the chosen one.
void Theatre::card(View& v, const Shown& s) {
    const Campaign& c = *war_;
    const float S = v.scale;
    std::vector<std::string> l;
    char b[160];
    auto add = [&] { l.push_back(b); };
    static const char* mission[] = {"standing", "holding", "attacking", "in reserve", "withdrawing", "making for the border"};
    static const char* plan[] = {"no plan yet", "driving on its objective", "closing a pocket", "pressing on a broad front", "halted to rest and refill", "holding its line", "striking back", "falling back", "making for the border"};
    if (s.key >= kStaff) {
        const Hq& q = c.hqs[size_t(s.key - kStaff)];
        l.push_back(q.name);
        if (!q.commander.empty()) l.push_back(q.commander);
        int men = 0, tanks = 0;
        for (int i : s.units) men += c.units[size_t(i)].men, tanks += c.units[size_t(i)].tanks;
        snprintf(b, sizeof b, "%zu divisions, %d men, %d tanks", s.units.size(), men / 100 * 100, tanks), add();
        if (c.war(q.nation) && (c.friends(player_, q.nation) || all_)) l.push_back(plan[q.plan]);
    } else for (size_t k = 0; k < std::min<size_t>(3, s.units.size()); ++k) {
        const Unit& u = c.units[size_t(s.units[k])];
        const bool ours = !c.enemies(player_, u.nation) || all_;
        l.push_back(u.name);
        if (!ours) { l.push_back(c.nations[u.nation].name + ", as last reported"); continue; }
        l.push_back(std::to_string(u.men) + " men, " + (u.tanks ? std::to_string(u.tanks) + " tanks, " : "") + std::to_string(u.guns) + " guns");
        if (!c.war(u.nation)) { l.push_back(u.state == State::Mobilising ? "mobilising" : c.nations[u.nation].name + ", neutral"); continue; }
        snprintf(b, sizeof b, "cohesion %d %%, fatigue %d %%", u.cohesion / 10, u.fatigue / 10), add();
        snprintf(b, sizeof b, "food %d %%, shells %d %%, fuel %d %%", u.supply / 10, u.ammo / 10, u.fuel / 10), add();
        l.push_back(u.state == State::Mobilising ? "mobilising" : u.train != Rail::None ? "moving by rail" : u.state == State::Routed ? "in flight" : u.state == State::Withdrawing ? "giving way" : mission[int(u.mission)]);
        if (u.cut >= 24) l.back() += ", surrounded for " + std::to_string(u.cut / 24) + (u.cut >= 48 ? " days" : " day");
        if (u.held) l.back() += ", under your orders";
    }
    Text::Style big{15 * S, 0xfff0f4f6u}, small{12.5f * S, 0xe0d8dfe4u};
    float w = 0;
    for (auto& t : l) w = std::max(w, v.text.width(t, big));
    float x = std::min(s.px + 26 * S, v.w - w - 34 * S), y = std::min(s.py + 20 * S, v.h - float(l.size()) * 18 * S - 30 * S);
    v.text.box(x, y, x + w + 22 * S, y + float(l.size()) * 18 * S + 12 * S, 0xd8201c18u);
    for (size_t i = 0; i < l.size(); ++i) v.text.add(x + 11 * S, y + (20 + 18 * float(i)) * S, l[i], i ? small : big);
}

void Theatre::overlay(View& v, Game& g) {
    if (!war_) return;
    const Campaign& c = *war_;
    const float dist = float(v.camera.dist), S = v.scale;
    if (supply_) {                                              // how much supply reaches the ground our side holds, and the working railways
        for (int q : ground_->landCells) {
            if (!c.friends(player_, c.owner[size_t(q)]) || !c.war(c.owner[size_t(q)])) continue;
            double x = ground_->mapX(q), y = ground_->mapY(q);
            if (std::hypot(x - v.camera.x, y - v.camera.y) > dist * 1.6) continue;
            float px[4], py[4];
            bool ok = true;
            static const int dx[4] = {-1, 1, -1, 1}, dy[4] = {-1, -1, 1, 1};
            for (int k = 0; k < 4 && ok; ++k) ok = project(v, x + dx[k] * kCell / 2, y + dy[k] * kCell / 2, px[k], py[k]);
            if (!ok || px[0] > v.w || px[3] < 0 || py[3] > v.h || py[0] < 0) continue;
            float f = float(c.flow[size_t(q)]) / 100;
            const bool rail = ground_->rail[size_t(q)] && c.track[size_t(q)] >= 100 && c.haul[size_t(q)] == 0;
            uint32_t r = uint32_t(200 * (1 - f) + 60 * f), gr = uint32_t(60 * (1 - f) + 165 * f);
            uint32_t col = (rail ? 0x66000000u : 0x40000000u) | 0x00300000u | gr << 8 | r;
            for (int k : {0, 1, 2, 2, 1, 3}) corners_.push_back({px[k], py[k], 0, 0, col, col, 1, 3});
        }
        flush(v);
    }
    // The front. Thin from far away, and gone close up, where a line would claim more than anybody knows.
    const float a = ramp(12e3f, 40e3f, dist);
    if (a > 0.01f) for (const Line& l : lines_) {
        std::vector<std::pair<float, float>> p;
        auto end = [&] { if (p.size() > 1) ribbon(p, (dist > 1.6e6f ? 6.5f : 9.0f) * S, fade(l.third ? 0xff24247au : kOurs, a), fade(kTheirs, a), 1); p.clear(); };
        for (size_t i = 0; i + 1 < l.xy.size(); i += 2) {
            float x, y;
            if (!project(v, l.xy[i], l.xy[i + 1], x, y) || x < -300 || y < -300 || x > v.w + 300 || y > v.h + 300) { end(); continue; }
            if (p.empty() || std::hypot(x - p.back().first, y - p.back().second) > 2.5f * S || i + 3 >= l.xy.size()) p.push_back({x, y});
        }
        end();
    }
    arrows(v);
    flush(v);
    v.text.draw(v.w, v.h);                                      // names go under the counters
    counters(v, g);
    g.campaignHover = hovered_ >= 0, g.campaignSelected = selected_ >= 0;       // the interface lets such clicks through
    for (const Shown& s : shown_) if (s.key == hovered_ || (hovered_ < 0 && s.key == selected_)) card(v, s);
    v.text.draw(v.w, v.h);
}
}  // namespace

std::unique_ptr<Layer> makeCampaign() { return std::make_unique<Theatre>(); }
}  // namespace app
