// Shows models made in Blender on the game's own ground and in its light, without the war:
//   out/ww2 --view Pz4,T26 --shot a.png:60 --shot b.png:250:30     (pictures: file, distance, turn, tilt)
//   out/ww2 --view 'Pz4/aim=40/pitch=10/drive=5,Howitzer105/stow=1,GermanRifle/clip=March/count=100'     (a window)
// Names may end in *; "all" is everything. After a name: yaw, aim, pitch (degrees), stow, recoil, burnt, dirt, hatch (0..1), roll (metres),
// drive (metres a second), clip and phase, scale, gap (metres), count (a block of so many),
// with (what he holds: PolishTownMan/clip=PushCart/with=Prop_Handcart).
#include "game.hpp"
#include "render/models.hpp"
#include <cstdio>
#include <cstdlib>
#include <sstream>

namespace app {
namespace {
struct Item { int model; int count = 1; float yaw = -2.4f, aim = 0, pitch = 0, stow = 0, recoil = 0, burnt = 0, dirt = 0, hatch = 0, fade = 0, roll = 0, drive = 0, phase = 0, scale = 1, gap = 1.5f; int clip = -1, held = -1; double x = 0, y = 0; std::string lost; };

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
                else if (k == "phase") i.phase = f;
                else if (k == "scale") i.scale = f;
                else if (k == "gap") i.gap = f;
                else if (k == "count") i.count = std::max(1, int(f));
                else if (k == "clip") clip = a;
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
            return std::max(f[3] - f[0], f[4] - f[1]) * i.scale + i.gap;
        };
        auto side = [&](const Item& i) { return reach(i) * std::ceil(std::sqrt(float(i.count))); };
        float area = 0, x = 0, y = 0, deep = 0;
        for (auto& i : items_) area += side(i) * side(i);
        const float wide = std::max(std::sqrt(area * 2), 1.0f);
        size_t row = 0;
        auto close = [&](size_t end) { for (; row < end; ++row) items_[row].x -= x / 2, items_[row].y -= deep / 2; y -= deep, x = deep = 0; };
        for (size_t k = 0; k < items_.size(); ++k) {
            const float s = side(items_[k]);
            if (x > 0 && x + s > wide * 1.05f) close(k);
            items_[k].x = x + s / 2, items_[k].y = y, x += s, deep = std::max(deep, s);
        }
        close(items_.size());
        for (auto& i : items_) i.y -= y / 2;
    }
    void update(View& v, Game&) override {
        const render::Pack& p = v.models.pack();
        double ex, ey, ez;
        v.camera.eye(ex, ey, ez);
        if (!placed_) placed_ = true, x_ = v.camera.x, y_ = v.camera.y;
        for (const Item& i : items_) {
            const auto& f = p.models[size_t(i.model)].foot;
            const float step = std::max(f[3] - f[0], f[4] - f[1]) * i.scale + i.gap;
            const int n = int(std::ceil(std::sqrt(float(i.count))));
            for (int k = 0; k < i.count; ++k) {
                const double x = x_ + i.x + (k % n - (n - 1) * 0.5) * step, y = y_ + i.y + (k / n - (n - 1) * 0.5) * step;
                render::Models::Instance o{};
                o.at = {float(x - ex), float(y - ey), v.terrain.groundAt(x, y) * v.terrain.frame.exag - float(ez)};
                o.yaw = i.yaw, o.scale = i.scale, o.tint = o.paint = 0x00808080, o.model = uint32_t(i.model);
                o.roll = i.roll + i.drive * float(std::fmod(v.time, 600));
                o.aim = int16_t(std::clamp(i.aim / 3.14159265f, -1.0f, 1.0f) * 32767), o.pitch = int16_t(std::clamp(i.pitch / 3.14159265f, -1.0f, 1.0f) * 32767);
                o.recoil = uint8_t(i.recoil * 255), o.stow = uint8_t(i.stow * 255), o.burnt = uint8_t(i.burnt * 255), o.use = uint8_t(uint8_t(i.dirt * 15) | uint8_t(i.hatch * 15) << 4);
                if (i.clip >= 0) {
                    const auto& c = p.clips[size_t(i.clip)];
                    o.pose = v.models.step(i.clip, i.phase + float(k) * 0.37f * float(i.count > 1) + (i.drive > 0 || c.loop ? float(std::fmod(v.time, 600)) / std::max(0.2f, c.seconds) : 0));
                }
                if (!i.lost.empty()) o.lost = p.under(i.model, p.part(i.model, i.lost));
                if (i.clip >= 0 && i.fade > 0) o.pose2 = v.models.step(int(p.skeletons[p.models[size_t(i.model)].skeleton].clip), 0), o.recoil = uint8_t(i.fade * 255);        // half way to its first movement
                const float far = std::sqrt(o.at.x * o.at.x + o.at.y * o.at.y + o.at.z * o.at.z);
                v.models.add(o, far);
                if (i.held >= 0) o.model = uint32_t(i.held), v.models.add(o, far);
            }
        }
    }
private:
    std::string what_;
    std::vector<Item> items_;
    bool placed_ = false;
    double x_ = 0, y_ = 0;
};
}  // namespace
std::unique_ptr<Layer> makeViewer(const std::string& what) { return std::make_unique<Viewer>(what); }
}  // namespace app
