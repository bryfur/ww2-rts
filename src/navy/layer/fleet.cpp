// The fleets on the map: which ships are near the camera, squadrons as counters from far, their way, and a paper for the one that is chosen.
#include "app/game.hpp"
#include "campaign/campaign.hpp"
#include "hulls.hpp"
#include "sea.hpp"
#include "ui/paint.hpp"
#include <SDL3/SDL.h>
#include <cmath>

namespace app {
namespace {
using namespace navy;
class Fleet : public Layer {
public:
    void init(View& v, Game&) override { hulls_.init(v); }
    void update(View& v, Game& g) override { gather(v, g), hulls_.update(v, g); }
    void draw(View& v, Game& g) override { hulls_.draw(v, g); }
    void under(View& v, Game& g) override { counters(v, g); }
    void overlay(View& v, Game& g) override { paper(v, g); }
    void begin(Game& g) override { g.squadron = -1, orders_.clear(); }
    // Chosen with a click; what a click elsewhere with the right button may mean is then listed on the paper, to be given with another. All of
    // this, and paper(), goes when the interface has its own.
    bool event(const SDL_Event& e, View& v, Game& g) override {
        if (e.type == SDL_EVENT_KEY_DOWN && e.key.key == SDLK_ESCAPE && g.squadron >= 0 && !g.sheet) { if (orders_.empty()) g.squadron = -1; orders_.clear(); return true; }
        if (!g.war || !g.war->sea || g.sheet || g.front || (e.type != SDL_EVENT_MOUSE_BUTTON_DOWN)) return false;
        const float x = e.button.x, y = e.button.y;
        if (g.squadron >= 0) for (size_t i = 0; i < lines_.size(); ++i) if (lines_[i].has(x, y) && e.button.button == SDL_BUTTON_LEFT) {
            if (i < orders_.size()) { if (orders_[i].ok) giveSea(g, g.squadron, orders_[i]), orders_.clear(); }
            else releaseSea(g, g.squadron);
            return true;
        }
        if (g.squadron >= 0 && sheet_.has(x, y)) return true;
        if (e.button.button == SDL_BUTTON_RIGHT && g.squadron >= 0) {
            double mx, my;
            if (v.pick(x, y, mx, my)) orders_ = seaOrders(g, g.squadron, mx, my);
            return !orders_.empty();
        }
        if (e.button.button != SDL_BUTTON_LEFT) return false;
        for (size_t i = g.seaCounters.size(); i-- > 0;) if (const auto& c = g.seaCounters[i]; x >= c.x0 && x < c.x1 && y >= c.y0 && y < c.y1) {
            size_t next = 0;                                    // the next one of a stack, each time it is clicked
            for (size_t k = 0; k < c.squadrons.size(); ++k) if (c.squadrons[k] == g.squadron) next = (k + 1) % c.squadrons.size();
            g.squadron = c.squadrons[next], g.formations.clear(), orders_.clear();
            return true;
        }
        if (v.camera.dist < 45000) for (const Vessel& s : g.vessels) if (float sx, sy; s.key >= 0 && v.project(s.x, s.y, 5, sx, sy) && std::hypot(sx - x, sy - y) < 16 * v.scale) if (const int q = g.war->sea.ships[size_t(s.key)].squadron; q >= 0) { g.squadron = q, g.formations.clear(), orders_.clear(); return true; }
        g.squadron = -1, orders_.clear();
        return false;
    }
    void shutdown(Gpu& gpu) override { hulls_.shutdown(gpu); }
private:
    // The second of the hour that is laid out in the war's state.
    static double second(const Game& g) { return std::clamp(g.minutes() * 60 - g.war->sea.hour * 3600.0, 0.0, 3599.9); }
    bool shows(const Game& g, int squadron) const {             // ours and our friends'; a foreign one while somebody sees it
        const Navy& n = g.war->sea;
        const Squadron& q = n.squadrons[size_t(squadron)];
        if (g.everything || g.war->friends(g.nation, q.nation)) return true;
        const auto& known = n.known[g.nation];
        if (size_t(squadron) >= known.size()) return false;
        const Sight& f = known[size_t(squadron)];
        return f.hour >= n.hour - 1 && !(f.flags & Sight::Peace);
    }
    void gather(View& v, Game& g) {
        g.vessels.clear();
        if (!g.war || !g.war->sea || v.camera.dist > Hulls::kReach) return;
        const Navy& n = g.war->sea;
        const double t = second(g), reach = v.camera.dist * 2.5 + 8000;
        for (int i = 0; i < int(n.ships.size()); ++i) {
            const Ship& s = n.ships[size_t(i)];
            if (!n.there(i)) continue;
            if (s.squadron >= 0 && !s.gone() && !shows(g, s.squadron)) continue;
            if (s.squadron < 0 && !s.gone() && !g.everything && !g.war->friends(g.nation, s.nation) && g.war->war(s.nation)) continue;
            const Pose p = n.at(i, t);
            if (std::fabs(p.x - v.camera.x) > reach || std::fabs(p.y - v.camera.y) > reach) continue;
            Vessel o;
            o.key = i, o.name = s.name, o.nation = s.nation, o.x = p.x, o.y = p.y, o.heading = p.heading, o.speed = p.speed, o.moored = p.moored;
            if (s.look >= 0) { const Model& m = n.book->models[size_t(s.look)]; o.model = find(v, m.name), o.length = m.length; }
            else o.length = float(n.book->classes[size_t(s.type)].length);
            const double d = std::hypot(p.x - v.camera.x, p.y - v.camera.y) + v.camera.dist;
            o.size = float(std::clamp(d * Camera::pixel(v.h) * 16 / o.length, 1.0, 5.0));       // never less than some sixteen pixels long
            o.harm = 1 - float(s.hull) / 1000, o.list = float(s.flood) / 1000 * 0.12f * (i % 2 ? 1 : -1);
            o.fire = float(std::clamp((s.burns - g.minutes()) / 25, 0.0, 1.0));
            for (const Blow& b : n.blows) if (b.ship == i && b.what == Blow::Fire && t > b.second) o.fire = 1;
            double down = s.gone() ? (n.hour - s.endHour) * 3600.0 + t - s.endSecond : 0;
            for (const Blow& b : n.blows) if (b.ship == i && b.what == Blow::Sunk && t > b.second) down = t - b.second;
            if (down > 0 && (s.gone() ? s.state == navy::State::Sunk || s.state == navy::State::Scuttled : true)) {
                o.sunk = float(std::clamp(down / 900, 0.0, 1.0)), o.list += o.sunk * 0.9f * (i % 2 ? 1 : -1), o.harm = 1;
                if (o.sunk >= 1 && !s.shallow) continue;
            }
            g.vessels.push_back(std::move(o));
        }
        // Trade: under way on its routes, whoever may be looking. An enemy's ships are not told from others at sight.
        if (v.camera.dist > 45000) return;
        trade_.clear(), n.merchants({int32_t(v.camera.x), int32_t(v.camera.y)}, std::min(reach, 40000.0), t, trade_);
        for (const Merchant& m : trade_) {
            Vessel o;
            o.nation = m.flag, o.x = m.x, o.y = m.y, o.heading = m.heading, o.speed = m.speed, o.name = "merchant ship " + std::to_string(m.route) + "." + std::to_string(m.number) + (m.back ? "b" : "");
            if (m.look >= 0) { const Model& k = n.book->models[size_t(m.look)]; o.model = find(v, k.name), o.length = k.length; }
            const double d = std::hypot(m.x - v.camera.x, m.y - v.camera.y) + v.camera.dist;
            o.size = float(std::clamp(d * Camera::pixel(v.h) * 12 / o.length, 1.0, 5.0));
            g.vessels.push_back(std::move(o));
        }
    }
    static float ramp(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }
    // One counter for whatever would lie on one spot of the screen: a flotilla from near, a harbour full, a fleet from far.
    void counters(View& v, Game& g) {
        g.seaCounters.clear();
        if (!g.war || !g.war->sea) return;
        const Navy& n = g.war->sea;
        const float dist = float(v.camera.dist), S = v.scale, near = ramp(30e3f, 46e3f, dist);
        if (near <= 0.01f && g.squadron < 0) return;
        const double t = second(g);
        struct Piece { std::vector<int> who; float x, y; double strong; uint8_t nation; Kind kind; bool moving = false, vague = false, calm = false, port = false; float way = 0, alpha = 1; int ships = 0; };
        std::vector<Piece> all;
        for (int k = 0; k < int(n.squadrons.size()); ++k) {
            const Squadron& q = n.squadrons[size_t(k)];
            if (q.ships.empty() || q.station >= 0) continue;
            const bool friends = g.everything || g.war->friends(g.nation, q.nation), calm = !g.war->war(q.nation);
            Sight f;
            Pose p;
            if (friends) p = n.lead(k, t), f.kind = uint8_t(q.kind), f.ships = uint8_t(n.fit(q)), f.hour = n.hour;
            else {
                if (g.nation >= n.known.size() || size_t(k) >= n.known[g.nation].size() || (f = n.known[g.nation][size_t(k)]).hour < 0) continue;
                const int age = n.hour - f.hour;
                if (!(f.flags & (Sight::Port | Sight::Peace)) && age > 48) continue;
                p.x = f.at.x, p.y = f.at.y, p.heading = float(f.heading) * 0.0174533f, p.speed = f.heading >= 0 && age < 6 ? 1.0f : 0.0f;
            }
            if (!f.ships) continue;
            const Kind kind = Kind(f.kind);
            // Boats and single submarines only when one looks near; what belongs to a country at peace not from far away.
            const bool small = kind >= Kind::FastBoat && kind != Kind::CoastShip, chosen = k == g.squadron;
            float a = chosen ? 1 : calm ? 1 - ramp(180e3f, 260e3f, dist) : small ? 1 - ramp(330e3f, 430e3f, dist) : kind == Kind::Submarine || kind == Kind::TorpedoBoat ? 1 - ramp(700e3f, 900e3f, dist) : 1 - ramp(3.6e6f, 4.4e6f, dist);
            a *= std::max(near, 0.0f);
            if (a < 0.02f || std::fabs(p.x - v.camera.x) > dist * 4 + 60e3 || std::fabs(p.y - v.camera.y) > dist * 4 + 60e3) continue;
            Piece o;
            if (!v.project(p.x, p.y, 0, o.x, o.y) || o.x < -40 || o.y < -40 || o.x > v.w + 40 || o.y > v.h + 40) continue;
            o.who = {k}, o.nation = q.nation, o.kind = kind, o.strong = friends ? n.strength(q) + 0.01 : 40.0 / (1 + f.kind), o.moving = p.speed > 0.5f, o.way = p.heading, o.vague = !friends && n.hour - f.hour > 12, o.calm = calm, o.alpha = a, o.port = friends ? q.port >= 0 : (f.flags & Sight::Port) != 0, o.ships = f.ships;
            all.push_back(std::move(o));
        }
        std::stable_sort(all.begin(), all.end(), [&](const Piece& a, const Piece& b) { const bool x = a.who[0] == g.squadron, y = b.who[0] == g.squadron; return x != y ? x : a.strong > b.strong; });
        const float size = 24 * S * (0.76f + 0.24f * (1 - ramp(220e3f, 480e3f, dist)));
        std::vector<Piece> shown;
        for (Piece& p : all) {
            Piece* to = nullptr;
            for (Piece& o : shown) if (o.nation == p.nation && std::fabs(o.x - p.x) < size * 1.5f && std::fabs(o.y - p.y) < size * 1.15f) { to = &o; break; }
            if (to) to->who.push_back(p.who[0]), to->ships += p.ships, to->alpha = std::max(to->alpha, p.alpha), to->port |= p.port;
            else shown.push_back(std::move(p));
        }
        // Out of the way of one another and of the land's counters and names: a few steps, then as it is.
        std::vector<ui::Rect> taken;
        for (auto& c : g.counters) taken.push_back({c.x0, c.y0, c.x1, c.y1});
        const float hw = size * 0.71f, hh = size * 0.5f;
        std::vector<std::pair<float, float>> foot;
        for (Piece& p : shown) {
            foot.push_back({p.x, p.y});
            static const float dx[] = {0, 1, -1, 0, 0, 1, -1, 1, -1}, dy[] = {0, 0, 0, -1, 1, -1, -1, 1, 1};
            const auto clear = [&](float x, float y) { for (auto& r : taken) if (x + hw > r.x0 && x - hw < r.x1 && y + hh > r.y0 && y - hh < r.y1) return false; return true; };
            float bx = p.x, by = p.y;
            for (int ring = 0; ring < 3; ++ring) { bool ok = false; for (int d = ring ? 1 : 0; d < (ring ? 9 : 1) && !ok; ++d) if (const float x = p.x + dx[d] * float(ring) * size * 1.5f, y = p.y + dy[d] * float(ring) * size * 1.15f; clear(x, y)) bx = x, by = y, ok = true; if (ok) break; }
            p.x = bx, p.y = by, taken.push_back({bx - hw, by - hh, bx + hw, by + hh});
        }
        if (g.squadron >= 0) course(v, g, n);
        for (size_t i = shown.size(); i-- > 0;) {               // the greatest on top
            const Piece& p = shown[i];
            card(v, g, p.x, p.y, foot[i], size, p.kind, p.nation, p.alpha * (p.calm ? 0.75f : 1), p.moving && p.who.size() == 1, p.way, p.vague, std::find(p.who.begin(), p.who.end(), g.squadron) != p.who.end(), int(p.who.size()));
            std::string name;
            if (p.port && p.who.size() > 1) { const Squadron& q = n.squadrons[size_t(p.who[0])]; name = q.port >= 0 ? n.book->ports[size_t(q.port)].name : ""; }
            else if (dist < 900e3f || p.kind <= Kind::Cruiser) name = seaPaper(g, p.who[0]).title;
            if (p.calm && dist > 120e3f) name.clear();
            if (name.size() > 26) name.clear();
            const Text::Style st{11.5f * S, ui::alpha(0xff14110eu, p.alpha), ui::alpha(0xd8ecf2f5u, p.alpha)};
            if (!name.empty()) {
                const float w = v.text.width(name, st), x = p.x + hw + 5 * S, y = p.y + 4 * S;
                bool free = true;
                for (auto& r : taken) free &= !(x + w > r.x0 && x < r.x1 && y > r.y0 && y - 12 * S < r.y1);
                if (free || std::find(p.who.begin(), p.who.end(), g.squadron) != p.who.end()) v.text.add(x, y, name, st), taken.push_back({x, y - 12 * S, x + w, y});
            }
            if (p.alpha > 0.4f) g.seaCounters.push_back({p.who[0], p.who, p.x - hw, p.y - hh, p.x + hw, p.y + hh});
        }
    }
    static uint32_t cloth(const std::string& s) {               // the ground of the land counters
        return s == "Germany" ? 0xff4b5548u : s == "Poland" ? 0xff2d24b8u : s == "Soviet Union" ? 0xff24247au : s == "France" ? 0xff8a4a2cu : s == "United Kingdom" ? 0xff3f6c8cu : s == "Italy" ? 0xff4a6e3au : 0xff5e6468u;
    }
    // A card like those of the troops, with the shape of a ship on water instead of a sign: hull, and what stands on it.
    void card(View& v, const Game& g, float x, float y, std::pair<float, float> foot, float size, Kind kind, uint8_t nation, float a, bool moving, float way, bool vague, bool chosen, int stack) {
        Text& t = v.text;
        const float hw = size * 0.71f, hh = size * 0.5f, b = std::max(1.0f, size * 0.05f);
        const uint32_t dark = ui::alpha(0xff1a1e21u, a), ivory = ui::alpha(0xffd4ebf2u, a), fill = ui::alpha(g.shade(cloth(g.war->sea.book->nations[nation])), a);
        if (std::hypot(foot.first - x, foot.second - y) > size * 0.6f) t.line(foot.first, foot.second, x, y, b, ui::alpha(dark, 0.6f)), t.disc(foot.first, foot.second, b * 2, ivory, dark);
        if (moving) {                                           // the course, drawn as it looks from here
            const float c = std::cos(way - float(v.camera.yaw) * -1), s = -std::sin(way + float(v.camera.yaw)), reach = 1 / std::max(std::fabs(c) / (hw + b), std::fabs(s) / (hh + b));
            t.line(x + c * reach, y + s * reach, x + c * (reach + size * 0.34f), y + s * (reach + size * 0.34f), size * 0.42f, 0, {dark}), t.line(x + c * reach, y + s * reach, x + c * (reach + size * 0.26f), y + s * (reach + size * 0.26f), size * 0.30f, 0, {ivory});
        }
        for (int k = std::min(stack - 1, 2); k > 0; --k) { const float o = float(k) * size * 0.09f; t.box(x - hw + o - b, y - hh + o - b, x + hw + o + b, y + hh + o + b, dark), t.box(x - hw + o, y - hh + o, x + hw + o, y + hh + o, ivory), t.box(x - hw + o + b, y - hh + o + b, x + hw + o - b, y + hh + o - b, fill); }
        if (chosen) t.box(x - hw - 3 * b, y - hh - 3 * b, x + hw + 3 * b, y + hh + 3 * b, ui::alpha(0xff40d1ffu, a));
        t.box(x - hw - b, y - hh - b, x + hw + b, y + hh + b, dark), t.box(x - hw, y - hh, x + hw, y + hh, ivory), t.box(x - hw + 1.3f * b, y - hh + 1.3f * b, x + hw - 1.3f * b, y + hh - 1.3f * b, fill);
        if (vague) for (int k = 0; k < 4; ++k) t.line(x - hw * 0.9f + float(k) * hw * 0.5f, y + hh * 0.8f, x - hw * 0.4f + float(k) * hw * 0.5f, y - hh * 0.8f, b, ui::alpha(dark, 0.35f));
        // The shape: in shares of the card's height.
        auto bar = [&](float x0, float y0, float x1, float y1) { t.box(x + x0 * size, y + y0 * size, x + x1 * size, y + y1 * size, ivory); };
        auto hull = [&](float half, float deck, float draught) { t.line(x - (half + 0.05f) * size, y + (deck + draught / 2) * size, x + (half + 0.05f) * size, y + (deck + draught / 2) * size, draught * size, draught * size, {ivory}); t.line(x + half * size, y + (deck + draught * 0.35f) * size, x + (half + 0.16f) * size, y + deck * size, draught * 0.7f * size, 0, {ivory}); };
        const float sea = 0.17f;
        switch (kind) {
        case Kind::Battleship: case Kind::CoastShip: hull(0.44f, sea - 0.13f, 0.14f), bar(-0.13f, -0.10f, 0.13f, 0.05f), bar(-0.05f, -0.27f, 0.04f, -0.10f), bar(0.20f, -0.05f, 0.33f, 0.05f), bar(-0.33f, -0.05f, -0.20f, 0.05f), bar(0.30f, -0.03f, 0.46f, 0.0f), bar(-0.46f, -0.03f, -0.30f, 0.0f); break;
        case Kind::Carrier: hull(0.40f, sea - 0.10f, 0.11f), bar(-0.52f, -0.02f, 0.52f, 0.04f), bar(0.06f, -0.22f, 0.18f, -0.02f); break;
        case Kind::Cruiser: hull(0.42f, sea - 0.10f, 0.11f), bar(-0.10f, -0.08f, 0.12f, 0.07f), bar(0.0f, -0.22f, 0.05f, -0.08f), bar(-0.20f, -0.12f, -0.14f, 0.07f), bar(0.20f, 0.0f, 0.36f, 0.05f), bar(-0.36f, 0.0f, -0.24f, 0.05f); break;
        case Kind::Submarine: hull(0.40f, sea - 0.06f, 0.07f), bar(-0.08f, -0.04f, 0.08f, 0.11f), bar(0.0f, -0.17f, 0.03f, -0.04f); break;
        case Kind::FastBoat: hull(0.26f, sea - 0.07f, 0.08f), bar(-0.08f, 0.0f, 0.07f, 0.10f); break;
        case Kind::Minesweeper: case Kind::Minelayer: hull(0.32f, sea - 0.09f, 0.10f), bar(0.02f, -0.06f, 0.16f, 0.08f), t.disc(x - 0.22f * size, y - 0.10f * size, 0.075f * size, ivory, 0), t.line(x - 0.22f * size, y - 0.24f * size, x - 0.22f * size, y + 0.03f * size, b, ivory), t.line(x - 0.36f * size, y - 0.10f * size, x - 0.08f * size, y - 0.10f * size, b, ivory); break;
        case Kind::Auxiliary: case Kind::Merchant: hull(0.36f, sea - 0.11f, 0.12f), bar(-0.12f, -0.05f, 0.10f, 0.06f), bar(-0.04f, -0.18f, 0.03f, -0.05f); break;
        default: hull(0.38f, sea - 0.08f, 0.09f), bar(0.04f, -0.05f, 0.15f, 0.09f), bar(-0.06f, -0.10f, 0.0f, 0.09f), bar(-0.16f, -0.08f, -0.10f, 0.09f), bar(0.22f, 0.03f, 0.32f, 0.08f); break;
        }
        for (int k = -3; k <= 3; ++k) { const float u = x + float(k) * size * 0.18f, w = y + 0.27f * size; t.line(u - size * 0.09f, w, u, w + size * 0.05f, b * 0.9f, ui::alpha(ivory, 0.7f)), t.line(u, w + size * 0.05f, u + size * 0.09f, w, b * 0.9f, ui::alpha(ivory, 0.7f)); }
        if (stack > 1) {
            const std::string many = std::to_string(stack);
            const Text::Style st{size * 0.42f, dark, 0, 0, Text::Sign};
            const float w = t.width(many, st) + 5 * v.scale, x0 = x + hw - w * 0.6f, y0 = y + hh - size * 0.22f;
            t.box(x0 - b, y0 - b, x0 + w + b, y0 + size * 0.44f + b, dark), t.box(x0, y0, x0 + w, y0 + size * 0.44f, ivory), t.add(x0 + 2.5f * v.scale, y0 + size * 0.37f, many, st);
        }
    }
    void course(View& v, const Game& g, const Navy& n) {        // the way of the chosen one, if it is ours
        const Squadron& q = n.squadrons[size_t(g.squadron)];
        if (!g.everything && !g.war->friends(g.nation, q.nation)) return;
        ui::Paint p(v);
        std::vector<ui::Spot> way;
        for (Point o : n.ahead(g.squadron)) way.push_back({double(o.x), double(o.y)});
        const SeaOrder* plan = orders_.empty() ? nullptr : &orders_[0];
        if (way.size() > 1) { Text::Pen pen{ui::alpha(ui::kBlue, 0.75f), ui::alpha(ui::kHalo, 0.6f), 2 * p.s, 9 * p.s}; p.stroke(line(p, way), 2.4f * p.s, 2.4f * p.s, pen); }
        if (plan && plan->ok && plan->way.size() > 1) { way.clear(); for (auto [x, y] : plan->way) way.push_back({x, y}); Text::Pen pen{ui::kBlue, ui::alpha(ui::kHalo, 0.7f), 2 * p.s, 0, true}; p.arrow(line(p, way), 3 * p.s, 3 * p.s, 14 * p.s, pen); }
        if (q.task.reach > 0 && q.sea()) { Text::Pen pen{ui::alpha(ui::kBlue, 0.5f), 0, 0, 7 * p.s}; p.stroke(p.ring({double(q.task.at.x), double(q.task.at.y)}, q.task.reach, q.task.reach), 1.6f * p.s, 1.6f * p.s, pen); }
    }
    static std::vector<ui::Pixel> line(const ui::Paint& p, const std::vector<ui::Spot>& way) { std::vector<ui::Pixel> out; for (auto& s : way) out.push_back(p.at(s)); return out; }

    // A plain paper for the chosen squadron, until the interface makes its own.
    void paper(View& v, Game& g) {
        if (g.trace && g.war) for (auto& c : g.seaCounters) { std::string who = g.war->sea.squadrons[size_t(c.squadron)].name; for (char& k : who) if (k == ' ') k = '_'; g.targets.push_back({"sea:" + who, (c.x0 + c.x1) / 2, (c.y0 + c.y1) / 2}); }
        lines_.clear(), sheet_ = {};
        if (g.squadron < 0 || g.sheet || !g.war || size_t(g.squadron) >= g.war->sea.squadrons.size()) return;
        const SeaPaper q = seaPaper(g, g.squadron);
        if (q.title.empty()) { g.squadron = -1; return; }
        ui::Paint p(v);
        const float s = p.s, w = 330 * s, x0 = 12 * s, x = x0 + 16 * s;
        const int most = std::min<int>(int(q.ships.size()), 9);
        std::vector<std::string> text;
        for (const std::string& k : {q.doing, q.why, q.next, q.last}) if (!k.empty()) for (auto& l : p.wrap(k, 12, w - 34 * s)) text.push_back(l);
        const float h = (78 + float(text.size()) * 16 + float(most) * 30 + (orders_.empty() ? 0 : 26 + float(orders_.size()) * 21) + (q.ours && q.held ? 26 : 0) + (q.ours ? 22 : 0) + 14) * s;
        const float y0 = std::max(90 * s, v.h - h - 90 * s);
        sheet_ = {x0, y0, x0 + w, y0 + h}, p.sheet(sheet_, 21);
        float y = y0 + 30 * s;
        p.sign(x, y, q.title, 17), y += 19 * s;
        p.type(x, y, q.sub, 11, ui::kFaint), y += 8 * s, v.text.line(x, y, x0 + w - 16 * s, y, s, ui::kRule), y += 17 * s;
        for (auto& l : text) p.type(x, y, l, 12), y += 16 * s;
        y += 8 * s;
        for (int i = 0; i < most; ++i) {
            const auto& l = q.ships[size_t(i)];
            p.type(x, y, l.name, 12), p.type(x0 + w - 16 * s, y, l.state, 11, l.hull < 0.5f ? ui::kRed : ui::kFaint, ui::Right), y += 5 * s;
            const float gw = (w - 62 * s) / 4;
            const float all[4] = {l.hull, l.guns, l.fuel, l.shells};
            for (int k = 0; k < 4; ++k) p.gauge({x + float(k) * (gw + 10 * s), y, x + float(k) * (gw + 10 * s) + gw, y + 5 * s}, all[k], k == 0 ? ui::kInk : ui::kBlue);
            y += 25 * s;
        }
        if (int(q.ships.size()) > most) p.type(x, y - 6 * s, "and " + std::to_string(q.ships.size() - size_t(most)) + " more", 11, ui::kFaint);
        if (!orders_.empty()) {
            p.sign(x, y + 6 * s, "Orders for that place", 12, ui::kFaint), y += 24 * s;
            for (auto& o : orders_) {
                const ui::Rect r{x - 6 * s, y - 14 * s, x0 + w - 10 * s, y + 6 * s};
                if (o.ok) v.text.box(r.x0, r.y0, r.x1, r.y1, ui::kWash);
                p.type(x, y, o.text, 12, o.ok ? ui::kBlue : ui::kFaint), p.type(x0 + w - 16 * s, y, o.ok ? std::to_string(o.arrives + o.hours) + " h" : o.no, 11, o.ok ? ui::kInk : ui::kRed, ui::Right);
                if (g.trace) g.targets.push_back({"sea:order" + std::to_string(lines_.size()), r.x0 + 20 * s, (r.y0 + r.y1) / 2});
                lines_.push_back(r), y += 21 * s;
            }
        }
        if (q.ours) { if (q.held) { const ui::Rect r{x - 6 * s, y - 14 * s, x + 170 * s, y + 6 * s}; while (lines_.size() < orders_.size()) lines_.push_back({}); v.text.box(r.x0, r.y0, r.x1, r.y1, ui::kWash), p.type(x, y, "Back to its command", 12, ui::kBlue), lines_.push_back(r), g.targets.push_back({"sea:release", r.x0 + 20 * s, (r.y0 + r.y1) / 2}), y += 22 * s; } p.type(x, y, "Right click on the map: orders", 11, ui::kFaint); }
        g.targets.push_back({"sea:paper", x0 + 20, y0 + 20});
    }
    std::vector<SeaOrder> orders_;
    std::vector<ui::Rect> lines_;
    ui::Rect sheet_{};
    std::vector<Merchant> trade_;
    int find(View& v, const std::string& name) {
        for (auto& [n, i] : models_) if (n == name) return i;
        models_.push_back({name, v.models.find(name)});
        return models_.back().second;
    }
    std::vector<std::pair<std::string, int>> models_;
    Hulls hulls_;
};
}  // namespace
std::unique_ptr<Layer> makeFleet() { return std::make_unique<Fleet>(); }
}  // namespace app
