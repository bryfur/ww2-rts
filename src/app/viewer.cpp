// Shows models made in Blender on the game's own ground and in its light, without the war:
//   out/ww2 --view Pz4,T26 --shot a.png:60 --shot b.png:250:30     (pictures: file, distance, turn, tilt)
//   out/ww2 --view 'Pz4/aim=40/pitch=10/drive=5,Howitzer105/stow=1,GermanRifle/clip=March/count=100'     (a window)
// Names may end in *; "all" is everything. After a name: yaw, aim, pitch (degrees), stow, recoil, burnt, dirt, hatch (0..1), roll (metres),
// drive (metres a second), steer, nose, lean (degrees), clip and phase, scale, cloth (how light: 1 as it is), gap (metres), count (a block of so many),
// with (what he holds: PolishTownMan/clip=PushCart/with=Prop_Handcart).
// crew=NAME (GermanBare): that man at each of its places crew_* and seat_*, in the movement the place names; on the ground those he stands on, not on the mount, as in the game.
// bank (degrees to its left) and high (metres above the ground): an aircraft in a turn, to see it from below.
// dx, dy (metres): where the middle of the circle lies, dx=-R: it starts where the camera looks.
// east, north (metres): where it stands, counted from where the camera looks; count then stands or marches one behind the other, gap metres apart, files=2 in so many files side metres apart,
// and stray=0.3: each so far out of line. A column in a street: 'GermanTruck/yaw=90/east=0/north=2/count=6/gap=9'. Of yaw, 0 is east and 90 north.
// road=1: along the road nearest to where the camera looks instead (2: any street or track), `ahead` metres along it and `across` to its left, the column following its bends; its heading is printed, for the camera.
// mix=4: every man another of the first so many variants (GermanRifle, GermanRifle.1 ...), and each in one of the variants of the movement, at a moment of his own.
// circle=R: it drives round a circle of that radius at `drive`, on the ground and on its springs; tow=NAME: with that behind it.
#include "game.hpp"
#include "render/models.hpp"
#include "units/rides.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace app {
namespace {
struct Item { int model; int count = 1; float yaw = -2.4f, aim = 0, pitch = 0, stow = 0, recoil = 0, burnt = 0, dirt = 0, hatch = 0, fade = 0, roll = 0, drive = 0, phase = 0, scale = 1, cloth = 1, gap = 1.5f; int clip = -1, held = -1, crew = -1, tow = -1; double x = 0, y = 0; float steer = 0, nose = 0, lean = 0, circle = 0, bank = 0, high = 0, dx = 0, dy = 0; std::string lost; bool placed = false; int files = 1; float side = 1, stray = 0, ahead = 0, across = 0; int road = 0, mix = 1; };

class Viewer : public Layer {
public:
    explicit Viewer(const std::string& what) : what_(what) {}
    void init(View& v, Game&) override {
        const render::Pack& p = v.models.pack();
        std::stringstream list(what_);
        for (std::string one; std::getline(list, one, ',');) {
            std::stringstream words(one);
            std::string name, w, clip;
            std::getline(words, name, '/');
            Item i{};
            bool yaw = false;
            while (std::getline(words, w, '/')) {
                const size_t e = w.find('=');
                const std::string k = w.substr(0, e), a = e == std::string::npos ? "1" : w.substr(e + 1);
                const float f = float(std::atof(a.c_str())), r = f * 0.0174533f;
                if (k == "yaw") i.yaw = r, yaw = true;
                else if (k == "aim") i.aim = r;
                else if (k == "pitch") i.pitch = r;
                else if (k == "stow") i.stow = f;
                else if (k == "recoil") i.recoil = f;
                else if (k == "burnt") i.burnt = f;
                else if (k == "dirt") i.dirt = f;
                else if (k == "lean") i.pitch = r;
                else if (k == "fade") i.fade = f;
                else if (k == "lost") i.lost = a;
                else if (k == "hatch") i.hatch = f;
                else if (k == "roll") i.roll = f;
                else if (k == "drive") i.drive = f;
                else if (k == "steer") i.steer = r;
                else if (k == "nose") i.nose = r;
                else if (k == "lean") i.lean = r;
                else if (k == "circle") i.circle = f;
                else if (k == "dx") i.dx = f;
                else if (k == "dy") i.dy = f;
                else if (k == "bank") i.bank = r;
                else if (k == "high") i.high = f;
                else if (k == "east") i.x = f, i.placed = true;
                else if (k == "north") i.y = f, i.placed = true;
                else if (k == "road") i.road = int(f), i.placed = true;
                else if (k == "ahead") i.ahead = f;
                else if (k == "across") i.across = f;
                else if (k == "mix") i.mix = std::max(1, int(f));
                else if (k == "files") i.files = std::max(1, int(f));
                else if (k == "side") i.side = f;
                else if (k == "stray") i.stray = f;
                else if (k == "tow") i.tow = p.find(a);
                else if (k == "phase") i.phase = f;
                else if (k == "scale") i.scale = f;
                else if (k == "cloth") i.cloth = f;
                else if (k == "gap") i.gap = f;
                else if (k == "count") i.count = std::max(1, int(f));
                else if (k == "clip") clip = a;
                else if (k == "crew") i.crew = p.find(a);
                else if (k == "with") { for (size_t m = 0; m < p.models.size(); ++m) if (a == p.text(p.models[m].name)) i.held = int(m); }
                else fprintf(stderr, "--view: what is %s?\n", k.c_str());
            }
            bool any = false;
            for (size_t m = 0; m < p.models.size(); ++m) {
                const std::string n = p.text(p.models[m].name);
                if (name != "all" && name != n && !(name.back() == '*' && n.rfind(name.substr(0, name.size() - 1), 0) == 0)) continue;
                Item q = i;
                q.scale *= p.sizes[m];
                q.model = int(m), any = true;
                const render::Pack::Model& s = p.models[m];
                if (!yaw && (s.kind == render::Pack::House || s.kind == render::Pack::Tree)) q.yaw = 0;
                if (s.skeleton != 0xffff) q.clip = p.clip(s.skeleton, clip.empty() ? s.kind == render::Pack::Horse ? "HorseStand" : "Stand" : clip.c_str());
                if (s.skeleton != 0xffff && q.clip < 0) q.clip = int(p.skeletons[s.skeleton].clip), fprintf(stderr, "--view: %s has no movement %s\n", n.c_str(), clip.c_str());
                items_.push_back(q);
            }
            if (!any) fprintf(stderr, "--view: no model %s\n", name.c_str());
        }
        // Rows that together are about twice as wide as deep; whoever is alone stands in the middle.
        auto reach = [&](const Item& i) {
            const auto& f = p.models[size_t(i.model)].foot;
            return std::max(f[3] - f[0], f[4] - f[1]) * i.scale + i.gap + 2 * i.circle;
        };
        auto side = [&](const Item& i) { return reach(i) * std::ceil(std::sqrt(float(i.count))); };
        float area = 0, x = 0, y = 0, deep = 0;
        std::stable_partition(items_.begin(), items_.end(), [](auto& i) { return !i.placed; });
        const size_t free_ = size_t(std::count_if(items_.begin(), items_.end(), [](auto& i) { return !i.placed; }));
        for (size_t k = 0; k < free_; ++k) area += side(items_[k]) * side(items_[k]);
        const float wide = std::max(std::sqrt(area * 2), 1.0f);
        size_t row = 0;
        auto close = [&](size_t end) { for (; row < end; ++row) items_[row].x -= x / 2, items_[row].y -= deep / 2; y -= deep, x = deep = 0; };
        for (size_t k = 0; k < free_; ++k) {
            const float s = side(items_[k]);
            if (x > 0 && x + s > wide * 1.05f) close(k);
            items_[k].x = x + s / 2, items_[k].y = y, x += s, deep = std::max(deep, s);
        }
        close(free_);
        for (size_t k = 0; k < free_; ++k) items_[k].y -= y / 2;
    }
    void update(View& v, Game&) override {
        const render::Pack& p = v.models.pack();
        double ex, ey, ez;
        v.camera.eye(ex, ey, ez);
        if (!placed_) placed_ = true, x_ = v.camera.x, y_ = v.camera.y;
        for (const Item& i : items_) {
            if (i.circle > 0) { rides(v, i); continue; }
            const auto& f = p.models[size_t(i.model)].foot;
            const float step = std::max(f[3] - f[0], f[4] - f[1]) * i.scale + i.gap;
            const int n = int(std::ceil(std::sqrt(float(i.count))));
            for (int k = 0; k < i.count; ++k) {
                double x = x_ + i.x + (k % n - (n - 1) * 0.5) * step, y = y_ + i.y + (k / n - (n - 1) * 0.5) * step;
                float turn = 0, yaw = i.yaw;
                if (i.placed) {
                    auto chance = [&](int q) { uint32_t h = uint32_t(k * 7 + q) * 0x9e3779b1u ^ uint32_t(i.model) * 0x85ebca6bu; h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 13; return float(h & 0xffff) / 32768 - 1; };
                    const float back = -float(k / i.files) * (i.files > 1 || i.gap != 1.5f ? i.gap : step) + chance(1) * i.stray, out = (float(k % i.files) - float(i.files - 1) * 0.5f) * i.side + chance(2) * i.stray;
                    if (i.road) {
                        double rx, ry;
                        float to;
                        if (!along(v, i.road, i.ahead + back, rx, ry, to)) continue;
                        yaw = to + turn_(i), x = rx - (i.across + out) * std::sin(to), y = ry + (i.across + out) * std::cos(to), turn = chance(3) * std::min(i.stray, 1.0f) * 0.15f;
                    } else x = x_ + i.x + back * std::cos(i.yaw) - out * std::sin(i.yaw), y = y_ + i.y + back * std::sin(i.yaw) + out * std::cos(i.yaw), turn = chance(3) * std::min(i.stray, 1.0f) * 0.15f;
                }
                render::Models::Instance o{};
                o.at = {float(x - ex), float(y - ey), groundOf(v, i, x, y) - float(ez)};
                if (i.high > 0) o.at.z += i.high;
                if (i.bank != 0) o.up = units::leanOf(-std::sin(i.yaw) * std::sin(i.bank), std::cos(i.yaw) * std::sin(i.bank));       // to its left
                o.yaw = yaw + turn, o.scale = i.scale, o.tint = o.paint = 0x00808080, o.model = uint32_t(i.model);
                o.paint = uint32_t(std::clamp(i.cloth * 128, 0.0f, 255.0f)) * 0x010101u;
                o.roll = i.roll + i.drive * float(std::fmod(v.time, 600));
                o.aim = int16_t(std::clamp(i.aim / 3.14159265f, -1.0f, 1.0f) * 32767), o.pitch = int16_t(std::clamp(i.pitch / 3.14159265f, -1.0f, 1.0f) * 32767);
                o.recoil = uint8_t(i.recoil * 255), o.stow = uint8_t(i.stow * 255), o.burnt = uint8_t(i.burnt * 255), o.use = uint8_t(uint8_t(i.dirt * 15) | uint8_t(i.hatch * 15) << 4);
                if (i.mix > 1 && k % i.mix) if (const int other = p.find(std::string(p.text(p.models[size_t(i.model)].name)) + "." + std::to_string(k % i.mix)); other >= 0) o.model = uint32_t(other);
                if (p.models[o.model].skeleton == 0xffff) o.pose = render::Models::rides(i.steer, i.nose, i.lean, 0);
                if (i.clip >= 0) {
                    const auto& c = p.clips[size_t(i.clip)];
                    int clip = i.clip;
                    float phase = i.phase + float(k) * 0.37f * float(i.count > 1);
                    if (i.mix > 1) {
                        uint32_t h = uint32_t(k + 1) * 0x9e3779b1u;
                        h ^= h >> 15, h *= 0x2c1b3c6du, h ^= h >> 13;
                        phase = float(h & 0xffff) / 65536;
                        int n = 1;
                        const auto variant = [&](int q) { return p.clip(p.models[o.model].skeleton, std::string(p.text(c.name)) + "." + std::to_string(q)); };
                        while (n < 8 && variant(n) >= 0) ++n;
                        if (const int q = int(h >> 16) % n; q) clip = variant(q);
                    }
                    const auto& does = p.clips[size_t(clip)];
                    o.pose = v.models.step(clip, phase + (i.drive > 0 || does.loop ? float(std::fmod(v.time, 600)) / std::max(0.2f, does.seconds) : 0));
                }
                if (!i.lost.empty()) o.lost = p.under(i.model, p.part(i.model, i.lost));
                if (i.clip >= 0 && i.fade > 0) o.pose2 = v.models.step(int(p.skeletons[p.models[size_t(i.model)].skeleton].clip), 0), o.recoil = uint8_t(i.fade * 255);        // half way to its first movement
                const float far = std::sqrt(o.at.x * o.at.x + o.at.y * o.at.y + o.at.z * o.at.z);
                v.models.add(o, far);
                if (i.held >= 0) {
                    o.model = uint32_t(i.held);
                    if (p.models[o.model].skeleton == 0xffff) o.pose = render::Models::rides(0, 0, 0, 0);       // a bicycle has no step of the man's movement, it would nod and sink by it
                    v.models.add(o, far);
                }
                if (i.crew >= 0) serve(v, i, o);
            }
        }
    }
private:
    static float turn_(const Item& i) { return i.yaw == -2.4f ? 0 : i.yaw; }        // on a road yaw counts from its direction
    // The road, put together from its pieces in both directions from the place nearest to where the camera looks; `s` metres along it.
    bool along(View& v, int which, float s, double& x, double& y, float& heading) {
        auto& way = ways_[which];
        if (way.empty()) {
            const auto all = v.world.roads(x_ - 3000, y_ - 3000, x_ + 3000, y_ + 3000, which > 1 ? map::RoadClass::Track : map::RoadClass::Secondary);
            using P = std::pair<double, double>;
            std::vector<std::vector<P>> lines;
            for (auto& l : all) { std::vector<P> q; for (size_t k = 0; k < l.size(); ++k) q.push_back({l.xy[2 * k], l.xy[2 * k + 1]}); if (q.size() > 1) lines.push_back(std::move(q)); }
            double best = 1e18;
            size_t first = 0, at = 0;
            for (size_t i = 0; i < lines.size(); ++i) for (size_t k = 0; k + 1 < lines[i].size(); ++k) if (const double d = std::hypot((lines[i][k].first + lines[i][k + 1].first) / 2 - x_, (lines[i][k].second + lines[i][k + 1].second) / 2 - y_); d < best) best = d, first = i, at = k;
            if (lines.empty()) { fprintf(stderr, "--view: no road there\n"); return false; }
            std::vector<bool> used(lines.size());
            way = lines[first], used[first] = true;
            const P middle = way[at];
            for (int side = 0; side < 2; ++side) {
                for (int n = 0; n < 60; ++n) {
                    const P end = way.back(), before = way[way.size() - 2];
                    const double hx = end.first - before.first, hy = end.second - before.second, h = std::max(0.01, std::hypot(hx, hy));
                    double straight = 0.3;
                    int next = -1;
                    bool back = false;
                    for (size_t i = 0; i < lines.size(); ++i) if (!used[i]) for (const bool b : {false, true}) {
                        const auto& l = lines[i];
                        const P a = b ? l.back() : l[0], c = b ? l[l.size() - 2] : l[1];
                        if (std::hypot(a.first - end.first, a.second - end.second) > 2) continue;
                        const double gx = c.first - a.first, gy = c.second - a.second, g = std::max(0.01, std::hypot(gx, gy));
                        if (const double dot = (gx * hx + gy * hy) / g / h; dot > straight) straight = dot, next = int(i), back = b;
                    }
                    if (next < 0) break;
                    used[size_t(next)] = true;
                    auto l = lines[size_t(next)];
                    if (back) std::reverse(l.begin(), l.end());
                    way.insert(way.end(), l.begin() + 1, l.end());
                }
                std::reverse(way.begin(), way.end());
            }
            zero_[which] = 0;
            double gone = 0;
            for (size_t k = 0; k + 1 < way.size(); gone += std::hypot(way[k + 1].first - way[k].first, way[k + 1].second - way[k].second), ++k) if (way[k] == middle) zero_[which] = gone;
        }
        double left = zero_[which] + double(s);
        for (size_t k = 0; k + 1 < way.size(); ++k) {
            const double dx = way[k + 1].first - way[k].first, dy = way[k + 1].second - way[k].second, l = std::hypot(dx, dy);
            if (left > l && k + 2 < way.size()) { left -= l; continue; }
            if (left < 0 || l < 1e-6) return false;
            x = way[k].first + dx * left / l, y = way[k].second + dy * left / l, heading = float(std::atan2(dy, dx));
            if (!said_[which] && s == 0) {
                said_[which] = true;
                double lon, lat;
                map::unproject(x, y, lon, lat);
                printf("the road is at %.5f:%.5f and runs towards %.0f as a camera counts\n", lon, lat, 90 - double(heading) * 57.29578);
            }
            return left <= l;
        }
        return false;
    }
    std::vector<std::pair<double, double>> ways_[3];
    double zero_[3] = {};
    bool said_[3] = {};
    // The men at a gun: where it stands and points now, each in the movement his place names; without one he stands and looks on.
    void serve(View& v, const Item& i, const render::Models::Instance& gun) {
        const render::Pack& p = v.models.pack();
        const auto& of = p.models[size_t(i.model)];
        const uint16_t bones = p.models[size_t(i.crew)].skeleton;
        if (bones == 0xffff) return;
        for (uint32_t q = 0; q < of.places; ++q) {
            const std::string name = p.text(p.places[of.place + q].name), does = p.text(p.tasks[of.place + q]);
            const bool seat = name.rfind("seat_", 0) == 0;
            if (!seat && name.rfind("crew_", 0) != 0) continue;
            float at[3], ahead[3];
            if (!p.place(i.model, name, {.aim = i.aim, .pitch = i.pitch, .stow = i.stow}, at, ahead)) continue;
            render::Models::Instance o{};
            const float c = std::cos(gun.yaw), s = std::sin(gun.yaw), k = gun.scale;
            o.at = {gun.at.x + (at[0] * c - at[1] * s) * k, gun.at.y + (at[0] * s + at[1] * c) * k, gun.at.z + at[2] * k};
            if (seat) o.at.z -= (does.rfind("SitWait", 0) == 0 ? 0.38f : 0.0f) * k;       // the place is the seat; this movement counts from the ground (as in units/figures.cpp)
            o.yaw = gun.yaw + std::atan2(ahead[1], ahead[0]), o.scale = k * p.sizes[size_t(i.crew)], o.tint = o.paint = 0x00808080, o.model = uint32_t(i.crew);
            int clip = p.clip(bones, does.empty() ? "Kneel" : does.c_str());
            if (clip < 0) fprintf(stderr, "--view: %s: no movement %s\n", name.c_str(), does.c_str()), clip = int(p.skeletons[bones].clip);
            const float phase = i.phase + 0.23f * float(q);
            o.pose = v.models.step(clip, phase + float(std::fmod(v.time, 600)) / std::max(0.5f, p.clips[size_t(clip)].seconds));
            const float far = std::sqrt(o.at.x * o.at.x + o.at.y * o.at.y + o.at.z * o.at.z);
            v.models.add(o, far);
            if (const int round = does.rfind("Load", 0) == 0 ? p.find("Prop_Shell") : -1; round >= 0) o.model = uint32_t(round), v.models.add(o, far);
        }
    }
    static float groundOf(View& v, const Item& i, double x, double y) {
        const float z = v.terrain.groundAt(x, y) * v.terrain.frame.exag;
        return v.models.pack().models[size_t(i.model)].kind == render::Pack::Ship ? std::max(z, 0.0f) : z;       // a ship lies at the height of the sea
    }
    // Round and round; every ten seconds it stops for three, and a tank fires twice while it stands.
    void rides(View& v, const Item& i) {
        const render::Pack& p = v.models.pack();
        double ex, ey, ez;
        v.camera.eye(ex, ey, ez);
        const double cx = x_ + i.x + double(i.dx), cy = y_ + i.y + double(i.dy);
        const float speed = std::max(i.drive, 1.0f), size = i.scale;
        auto gone = [&](double t) {                             // metres after t seconds
            const double turn = std::floor(t / 10), u = t - turn * 10;
            return float((turn + double(physics::eased(float(u) / 7, 0.2f, 0.12f))) * 7) * speed;
        };
        auto at = [&](float s) { const float a = s / i.circle; return physics::Pose{std::cos(a) * i.circle, std::sin(a) * i.circle, a + 1.5707963f}; };
        const physics::Height ground = [&](float x, float y) { return v.terrain.groundAt(cx + double(x), cy + double(y)) * v.terrain.frame.exag; };
        const physics::Chassis& c = units::chassisOf(p, i.model);
        const double t = v.time, u = t - std::floor(t / 10) * 10, before = t - u;
        const float even = 7 * speed / 7 / (1 - 0.16f);
        const physics::Push pushes[] = {{float(u), 1.4f, even / 1.4f, 0}, {float(u) - 6.16f, 0.84f, -even / 0.84f, 0}, {float(u) + 3.84f, 0.84f, before > 0 ? -even / 0.84f : 0, 0}};
        const float kick = c.tracks && !c.steers ? physics::kickOf(0.05f, 400, 6.8f, c.tonnes) : 0, aim = i.aim;
        const physics::Kick kicks[] = {{float(u) - 7.8f, -kick * std::cos(aim), -kick * std::sin(aim)}, {float(u) - 9, -kick * std::cos(aim), -kick * std::sin(aim)}};
        auto put = [&](int model, const physics::Pose& q, const physics::Ride& r, float roll, float stow) {
            render::Models::Instance o{};
            o.at = {float(cx + double(q.x) - ex), float(cy + double(q.y) - ey), r.stand.z - float(ez)}, o.yaw = q.yaw, o.scale = size, o.tint = o.paint = 0x00808080, o.model = uint32_t(model);
            o.up = units::leanOf(r.stand.nx, r.stand.ny), o.roll = roll / size, o.pose = units::ridesOf(r), o.stow = uint8_t(stow * 255);
            o.aim = int16_t(aim / 3.14159265f * 32767);
            for (auto& k : kicks) if (kick > 0 && k.ago > 0 && k.ago < 0.6f) o.recoil = uint8_t(255 * std::max(0.0f, 1 - k.ago / 0.5f));
            v.models.add(o, std::sqrt(o.at.x * o.at.x + o.at.y * o.at.y + o.at.z * o.at.z));
        };
        const physics::Ride r = physics::rideOf(c, [&](float ago) { return at(gone(t - double(ago))); }, size, ground, pushes, kicks, true);
        const physics::Pose now = at(gone(t));
        put(i.model, now, r, gone(t), i.stow);
        if (i.tow < 0) return;
        const physics::Chassis& g = units::chassisOf(p, i.tow, true);
        const float pole = std::fabs(g.hitch) * size;
        auto hung = [&](float ago) {
            const physics::Pose h = physics::hookOf(c, at(gone(t - double(ago))), size);
            return physics::drawn(g, at(gone(t - double(ago)) + c.hitch * size - pole), h.x, h.y, size);
        };
        const physics::Ride b = physics::rideOf(g, hung, size, ground, {}, {}, true);
        physics::Pose q = hung(0);
        q.yaw += 3.14159265f;                                   // a gun hangs on its trail, muzzle to the rear
        put(i.tow, q, b, -gone(t), 1);
    }
    std::string what_;
    std::vector<Item> items_;
    bool placed_ = false;
    double x_ = 0, y_ = 0;
};
}  // namespace
std::unique_ptr<Layer> makeViewer(const std::string& what) { return std::make_unique<Viewer>(what); }
}  // namespace app
