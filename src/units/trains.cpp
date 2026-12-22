#include "trains.hpp"
#include "campaign/campaign.hpp"
#include "looks.hpp"
#include "packed.hpp"
#include <algorithm>
#include <cmath>

namespace units {
namespace {
constexpr float kReach = 14000;                                 // metres from the eye
uint32_t snorm2(float x, float y) {
    auto q = [](float v) { return uint32_t(uint16_t(int16_t(std::clamp(v, -1.0f, 1.0f) * 32767))); };
    return q(x) | q(y) << 16;
}
uint32_t shade(uint32_t hash, float by) { const float k = 1 + (chance(hash) - 0.5f) * by; auto q = [](float v) { return uint32_t(std::clamp(v * 127.5f, 0.0f, 255.0f)); }; return q(k) | q(k) << 8 | q(k * (1 - 0.3f * by * chance(hashOf(hash, 9)))) << 16; }
}  // namespace

void onLine(const std::vector<std::pair<double, double>>& p, const std::vector<double>& at, double s, double& x, double& y) {
    size_t i = size_t(std::upper_bound(at.begin(), at.end(), s) - at.begin());
    i = std::clamp<size_t>(i, 1, p.size() - 1);
    const double l = std::max(1e-6, at[i] - at[i - 1]), k = (s - at[i - 1]) / l;
    x = p[i - 1].first + (p[i].first - p[i - 1].first) * k, y = p[i - 1].second + (p[i].second - p[i - 1].second) * k;
}

// Some thirty wagons, as trains of the time were made up; what is in them the war says. The mixture is ours.
std::vector<Trains::Wagon> Trains::made(const app::Transport& t) {
    const Wagon covered{"covered wagon", TrainFlat, kBoxcar, false}, flat{"flat wagon", TrainFlat, kFlat, true}, wide{"long flat wagon", TrainFlat, kFlat, true};
    std::vector<Wagon> w{{"goods engine", TrainEngine, kEngine, false}};
    const uint32_t h = hashOf(uint32_t(t.key), 5);
    const int n = 25 + int(h % 11);
    for (int i = 0; i < n; ++i) {
        using T = app::Transport;
        // A company's carts go with the men; lorries, guns and tanks have a few covered wagons for their crews, behind the engine.
        const bool open = t.load == T::Men ? i >= n - 5 : t.load == T::Horses ? i >= n - 3 : i >= 5;
        w.push_back(!open ? covered : t.load == T::Lorries || t.load == T::Tanks ? wide : flat);
    }
    return w;
}

void Trains::draw(app::View& v, const app::Game& g, const Moment& m, Figures& f, Fire& smoke) {
    count = 0;
    if (v.camera.dist > kReach * 1.2 || m.people <= 0) return;
    for (auto& [of, l] : lines_) --l.used;
    const float exag = v.terrain.frame.exag;
    const int day = int(std::floor(m.t / 86400));
    for (const app::Transport& t : g.transports) {
        // The enemy's nobody sees: they run far behind his front.
        if (!seeAll() && !g.everything && t.nation != g.nation && (!g.war || !g.war->friends(g.nation, t.nation))) continue;
        if (!t.line || t.line->size() < 2) continue;
        Line_& l = lines_[t.line.get()];
        l.used = 100;
        if (l.at.empty()) {
            l.of = t.line, l.at.push_back(0);
            for (size_t i = 1; i < t.line->size(); ++i) l.at.push_back(l.at.back() + std::hypot((*t.line)[i].first - (*t.line)[i - 1].first, (*t.line)[i].second - (*t.line)[i - 1].second));
        }
        const auto& p = *t.line;
        const double head = t.before + (t.now - t.before) * double(t.between);
        double x, y;
        onLine(p, l.at, head - 130, x, y);
        const float far = std::hypot(float(x - m.ex), float(y - m.ey), float(m.ez));
        if (far > kReach + 400) continue;
        const float size = std::min(drawnSize(std::max(1.0f, far - 200)), Field::kCoupled);        // coupled: they must fit the track
        const uint32_t who = hashOf(uint32_t(t.key), 77);
        std::string country;
        for (auto& c : v.world.countries) if (c.id == t.nation) country = c.name;
        const Nation nation = likeness(country);                     // whose things stand in for theirs, if they have none
        double back = 0;
        float funnel = kSmoke, high = 4.3f;                     // of the engine: from its buffers, and above the rails
        int number = 0;
        for (Wagon w : made(t)) {
            const uint16_t its = lookOf(w.name, country, day);
            if (const float l = lengthOf(its); l > 4) w.length = l + 0.1f;
            const double middle = head - (back + double(w.length) / 2) * double(size), half = double(w.length) * 0.3 * double(size);
            back += double(w.length), ++number;
            if (Vec3 at; number == 1 && placeOn(its, hashOf(who, 1), "smoke", at)) funnel = w.length / 2 - at.x, high = at.z;
            double ax, ay, bx, by;
            onLine(p, l.at, middle + half, ax, ay), onLine(p, l.at, middle - half, bx, by);
            const double cx = (ax + bx) / 2, cy = (ay + by) / 2;
            const float d2 = std::hypot(float(cx - m.ex), float(cy - m.ey));
            if (d2 > kReach) continue;
            const float za = v.terrain.groundAt(ax, ay) * exag, zb = v.terrain.groundAt(bx, by) * exag, z = (za + zb) / 2 - float(m.ez);
            if (!m.sees(float(cx - m.ex), float(cy - m.ey), z, 40)) continue;
            const float yaw = std::atan2(float(ay - by), float(ax - bx)), rise = std::clamp((za - zb) / float(2 * half), -0.06f, 0.06f);
            const uint32_t h = hashOf(who, uint32_t(number));
            Figures::Figure a{float(cx - m.ex), float(cy - m.ey), z, yaw, snorm2(-rise * std::cos(yaw), -rise * std::sin(yaw)), 0, size * std::clamp((kReach - d2) / 3000, 0.0f, 1.0f) * m.people, shade(h, 0.25f), float(std::fmod(middle / double(size), 4000.0))};
            const float dist = std::hypot(a.x, a.y, a.z);
            Figures::Pose q;
            q.look = its, q.who = h, q.nation = nation;
            f.show(w.like, dist, a, q), ++count;
            // What stands on the deck.
            if (!w.open) continue;
            const bool two = w.length > kLong;
            Vec3 one{two ? 2.55f : 0.0f, 0, two ? kLongDeck : kDeck};       // where its model says, if it does
            placeOn(its, h, two ? "load_1" : "load", one);
            a.z += one.z * a.scale, a.travel = 0, a.tint = shade(hashOf(h, 3), 0.16f), q.who = hashOf(h, 4);
            using T = app::Transport;
            const Model cart = units::Wagon, tank = nation == German ? (h >> 4 & 1 ? Pz2 : Pz1) : nation == Polish ? Tp7 : T26, gun = nation == German ? Howitzer105 : nation == Polish ? Field75 : Field76, lorry = nation == German ? GermanTruck : nation == Polish ? PolishTruck : SovietTruck;
            const Model on = t.load == T::Lorries ? lorry : t.load == T::Tanks ? tank : t.load == T::Guns ? (number % 3 ? gun : lorry) : cart;
            q.look = on == lorry ? lookOf("lorry", country, day) : uint16_t(0);
            const float apart = two ? one.x * a.scale : 0.0f;
            a.x += std::cos(yaw) * apart, a.y += std::sin(yaw) * apart, a.z += rise * apart;
            f.show(on, dist, a, q);
            if (!two) continue;
            a.x -= 2 * std::cos(yaw) * apart, a.y -= 2 * std::sin(yaw) * apart, a.z -= 2 * rise * apart, q.who = hashOf(h, 6);
            f.show(on, dist, a, q);
        }
        // Smoke stays where it was made, thins and drifts away. A standing engine only breathes.
        const double chimney = head - double(funnel * size), speed = (t.now - t.before) / 60;          // metres a second
        smoke.chimney(m, high * size, size, std::abs(speed) > 0.2, who, [&](double behind, float& u, float& w) {
            double sx, sy;
            onLine(p, l.at, chimney - behind, sx, sy), u = float(sx - m.ox), w = float(sy - m.oy);
        }, chimney);
    }
    std::erase_if(lines_, [](auto& e) { return e.second.used <= 0; });
}
}  // namespace units
