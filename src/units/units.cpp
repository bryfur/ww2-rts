#include "app/game.hpp"
#include "physics/flight.hpp"
#include "physics/layer/record.hpp"
#include "counters.hpp"
#include "eyes.hpp"
#include "fire.hpp"
#include "looks.hpp"
#include "relics.hpp"
#include "packed.hpp"
#include "dig.hpp"
#include <utility>
#include "things.hpp"
#include "trains.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <future>
#include <map>
#include <tuple>
#include <unordered_map>

namespace app {
namespace {
class Units : public Layer {
public:
    void init(View& v, Game& g) override {
        figures_.init(v), fire_.init(v), counters_.init(v);
        // How a shell flies is worked out once for each kind of gun, some milliseconds each: not in the picture of its first shot.
        flights_ = std::async(std::launch::async, [] { for (size_t a = 0; a < size_t(sound::Arm::Count); ++a) physics::flightOf(sound::Arm(a), 1000); });
        // The open battle tells of every beat; the others are looked at when somebody looks.
        g.onBeat.push_back([this, &g](const sim::Battle& a, const sim::Battle& b) { if (!stages_.empty() && stages_[0]->open && stages_[0]->key == g.tableKey() && stages_[0]->ox == g.scene.x && stages_[0]->oy == g.scene.y) stages_[0]->field.show(a, b); });
    }
    void update(View& v, Game& g) override {
        gather(v, g);
        const units::Moment base = units::momentOf(v, g);
        // Figures while they can move believably, counters when the clock runs too fast for them; in between a third of a second.
        shown_ = g.paused || base.hurry < units::kTooFast * (shown_ ? 1.08f : 0.92f);
        people_ = std::clamp(people_ + (shown_ ? v.dt : -v.dt) * 3, 0.0f, 1.0f);
        parked(v, g);
        for (auto& s : stages_) {
            s->m = base, s->m.people = people_, s->m.ox = s->ox, s->m.oy = s->oy, s->m.f = s->f, s->m.t = s->minutes() * 60, s->m.secs = float(std::max(1, s->now->seconds() - s->before->seconds()));
            s->field.land.ox = s->ox, s->field.land.oy = s->oy, s->field.land.left = &g.left, s->m.land = &s->field.land, s->field.hurry = base.hurry;
            s->field.land.parked(lots_);
            s->field.picture(g.patient ? 1e9 : 4), s->field.show(*s->before, *s->now);
            roads(v, *s);
            s->drawn.clear();
            for (size_t i = 0; i < s->field.tracks.size(); ++i) {
                const auto& c = s->now->companies[i];
                Game::Spot p{s->ox + c.x / 10.0, s->oy + c.y / 10.0};
                // Whoever was drawn in the last beat is drawn in this one: first his men, then where that is.
                if (const auto& t = s->field.tracks[i]; t.cached >= 0 && t.cached != t.shown && t.shown - t.cached <= 60) s->field.bodies(int(i));
                if (!s->before->companies[i].gone()) { const units::Spot q = s->field.middle(int(i), s->f); p = {s->ox + q.x, s->oy + q.y}; }
                s->drawn.push_back(p);
            }
            fire(v, *s);
        }
        mist(v);
        // What is heard: everybody near the camera, and the fire of those who fight.
        std::vector<Game::Heard> had = std::move(g.heard);
        g.heard.clear(), g.drawn.clear();
        for (auto& s : stages_) {
            auto& own = static_cast<Ground&>(*s);
            auto it = std::find_if(had.begin(), had.end(), [&](auto& h) { return h.key == s->key && h.x == s->ox && h.y == s->oy; });
            Game::Heard h = it != had.end() ? std::move(*it) : Game::Heard{s->key, s->ox, s->oy, 0, 0, {}, {}};
            if (const units::Volley* last = s->fought && !s->field.volleys.empty() ? &s->field.volleys.back() : nullptr; !last) h.shots.clear(), h.from = h.until = 0;
            else if (h.until != last->until || own.news) {
                h.shots.clear(), h.from = last->from, h.until = last->until;
                for (const units::Round& r : last->shots) h.shots.push_back(r.s), h.shots.back().x += r.ox, h.shots.back().y += r.oy;
            }
            own.news = false, h.raids = s->field.raids, units::troops(*s, g.player, h.troops), units::wrecks(*s, g.player, h.breaks, h.fires), g.heard.push_back(std::move(h));
        }
        if (!stages_.empty() && stages_[0]->open) g.drawn = stages_[0]->drawn;
        figures_.begin(v, base), fire_.begin(v), fire_.embers(g, base);
        digger_.begin(v);
        for (auto& s : stages_) for (size_t i = 0; i < s->field.tracks.size(); ++i)
            if (s->field.tracks[i].cached >= 0 && !s->before->companies[i].gone() && units::known(*s, g.player, int(i)) > 0.5f) digger_.draw(v, s->field, s->m, s->field.tracks[i], uint64_t(uint32_t(s->key)) << 16 | i);
        digger_.end(v);
        for (auto& s : stages_) figures_.add(v, g, *s), fire_.add(v, g, *s);
        for (auto& s : stages_) for (size_t i = 0; i < s->field.tracks.size(); ++i) if (!s->field.tracks[i].works.wire.empty() && units::known(*s, g.player, int(i)) > 0.5f) digger_.wire(v, *s, int(i), figures_);
        trains_.draw(v, g, base, figures_, fire_), things_.draw(v, g, base, figures_);
        for (auto& s : stages_) {
            for (const size_t i : s->field.driven) {
                const units::Track& t = s->field.tracks[i];
                if (t.cast->travel == units::Travel::Rail) continue;
                for (size_t k = 0; k < t.bodies.size(); ++k) {
                    const units::Item& it = t.cast->items[k];
                    const units::Body& b = t.bodies[k];
                    if (t.out[k] || b.reach <= 0 || b.far < 1 || (it.role != units::Item::Fighting && it.role != units::Item::Transport) || it.model == units::Bicycle || it.model == units::Motorcycle) continue;
                    const physics::Chassis& c = units::chassisOf(it.model, it.look, units::whoIs(t.seed, k));
                    const int n = std::clamp(int(b.far / 8) + 1, 1, 24);
                    float x0 = 0, y0 = 0, x, y, h;
                    bool go;
                    for (int q = 0; q <= n; ++q, x0 = x, y0 = y) {
                        const float f = b.t0 + b.dt * float(q) / float(n);
                        units::Field::at(t, k, f, 1, x, y, h, go);
                        if (q) g.tracks.push_back({s->before->seconds() + double(f - b.dt / float(n)) * double(t.secs), s->ox + double(x0), s->oy + double(y0), s->ox + double(x), s->oy + double(y), c.wide, c.tonnes, c.half, c.tracks, b.led});
                    }
                }
            }
            s->field.driven.clear();
        }
        figures_.end(v), fire_.end(v, figures_.marks);
    }
    void shadow(View& v, Game&) override { figures_.shadow(v); }
    void draw(View& v, Game&) override { figures_.draw(v), fire_.draw(v); }
    void overlay(View& v, Game& g) override { if (!g.veiled) counters_.draw(v, g, stages_), figures_.outline(v, g, stages_); }
    void shutdown(Gpu& gpu) override { figures_.shutdown(gpu), fire_.shutdown(gpu), counters_.shutdown(gpu); }
private:
    // A stage, and what belongs to its ground.
    struct Ground : units::Stage {
        std::future<std::shared_ptr<units::Roads>> reading;
        bool asked = false, level = false, news = false;        // news: shots have found their muzzles
        std::vector<int32_t> ids;                               // who its companies are
        float floor = 0;                                        // where mist lies
    };
    // Whoever is on the ground near the camera. A stand keeps its stage as long as it is there and in reach, whether it is
    // the battle on the table or not.
    void gather(View& v, Game& g) {
        std::vector<std::unique_ptr<units::Stage>> had = std::move(stages_);
        stages_.clear();
        if (wars_ != g.wars) had.clear(), relics_.clear(), casts_.clear(), v.terrain.trodden.clear(), looked_ = -1, wars_ = g.wars;       // another war: nobody who lay there, and no track, belongs to this one
        bool anew = false;
        // Others on this ground than before, by number or by name: it begins anew.
        auto same = [](const units::Stage& s, const Stand& t) { return s.key == t.key && s.ox == t.scene.x && s.oy == t.scene.y && s.now->companies.size() == t.now->companies.size() && static_cast<const Ground&>(s).ids == t.ids; };
        for (const Stand& t : g.stands) {
            if (!t.before || !t.now || t.before->companies.size() != t.now->companies.size()) continue;
            const bool open = g.now() && t.now.get() == g.now();
            auto it = std::find_if(had.begin(), had.end(), [&](auto& s) { return s && same(*s, t); });
            const double w = t.now->ground.w * t.now->ground.cell, h = t.now->ground.h * t.now->ground.cell;
            const double off = std::hypot(std::max({t.scene.x - v.camera.x, v.camera.x - t.scene.x - w, 0.0}), std::max({t.scene.y - v.camera.y, v.camera.y - t.scene.y - h, 0.0}));
            const double reach = std::max(12000.0, v.camera.dist * 1.2) * (it != had.end() ? 1.3 : 1.0);
            if (!open && (off > reach || v.camera.dist > Game::kHandOverFar)) continue;
            std::unique_ptr<units::Stage> s;
            if (it != had.end()) s = std::move(*it);
            else {
                auto n = std::make_unique<Ground>();
                n->ids = t.ids, n->key = t.key, n->ox = n->field.ox = t.scene.x, n->oy = n->field.oy = t.scene.y, n->field.lain = [&g](int32_t cx, int32_t cy, int kind) { return physics::shelledAt(g.war, cx, cy)[size_t(kind)]; }, dress(v, g, t, n->field), s = std::move(n), anew = true;
            }
            s->open = open, s->fought = t.fought, s->field.quiet = !t.fought, s->before = t.before, s->now = t.now, s->f = open ? g.between() : t.between;
            stages_.push_back(std::move(s));
        }
        std::stable_partition(stages_.begin(), stages_.end(), [](auto& s) { return s->open; });
        // What lay on the ground of those that are gone stays where it is on the map; first whoever fights there has it.
        for (auto& s : had) if (s) relics_.bury(s->field, s->key, s->ox, s->oy, static_cast<Ground&>(*s).ids), anew = true;
        if (anew && !relics_.empty()) for (bool fought : {true, false}) for (auto& s : stages_) if (s->fought == fought) {
            const auto& b = *s->now;
            relics_.adopt(s->field, s->key, s->ox, s->oy, double(b.ground.w) * b.ground.cell, double(b.ground.h) * b.ground.cell, static_cast<Ground&>(*s).ids, b.companies.size());
        }
        // What we see of those who are in no battle: anew every ten seconds of the game, or when somebody comes near.
        const int beat = int(g.minutes() * 6);
        const bool look = beat != looked_ || g.stands.size() != watched_;
        if (look) {
            std::vector<units::Eyes::Place> all;
            for (const Stand& t : g.stands) all.push_back({t.now, t.scene.x, t.scene.y, t.fought});
            eyes_.open(all, g.player), looked_ = beat, watched_ = g.stands.size();
        }
        for (auto& s : stages_) if (!s->fought && (look || s->watched != s->now)) for (const Stand& t : g.stands) if (t.key == s->key && t.now == s->now) {
            const bool on = s->watched == s->before && s->eyes[1].size() == s->now->companies.size();      // from where it was
            if (s->watched != s->now) s->eyes[0] = on ? std::move(s->eyes[1]) : std::vector<int16_t>();
            s->watched = s->now, s->eyes[1].resize(s->now->companies.size());
            for (size_t i = 0; i < s->eyes[1].size(); ++i) s->eyes[1][i] = int16_t(g.everything ? 1000 : eyes_.sees({t.now, t.scene.x, t.scene.y, t.fought}, s->now->companies[i]));
            if (s->eyes[0].empty()) s->eyes[0] = s->eyes[1];
        }
    }
    // What the companies of a stand wear and carry, if that is not what the battle's rules call them.
    void dress(View& v, const Game& g, const Stand& t, units::Field& f) {
        auto army = [&](size_t i) {
            const uint8_t id = i < t.nations.size() ? t.nations[i] : 0;
            std::string name;
            for (auto& c : v.world.countries) if (id && c.id == id) name = c.name;
            return !name.empty() ? units::likeness(name) : t.now->companies[i].side == sim::Side::Germany ? units::German : units::Polish;
        };
        const int day = int(std::floor(g.minutes() / 1440));
        const int month = calendar::dateOf(day).month;
        const bool frost = month == 12 || month <= 2, cold = month >= 11 || month <= 3;        // coats from December to February, on the road from November to March: ours
        for (size_t i = t.nations.size(); i-- > 0;) if (i < t.now->companies.size() && t.nations[i])
            for (auto& c : v.world.countries) if (c.id == t.nations[i]) f.lands[t.now->companies[i].side == sim::Side::Germany ? 0 : 1] = c.name;
        f.dress.assign(t.now->companies.size(), nullptr);
        for (size_t i = 0; i < f.dress.size(); ++i) {
            const int look = i < t.outfits.size() ? t.outfits[i] : -1;
            const bool own = look >= 0 && size_t(look) < g.outfits.size();
            const auto& c = t.now->companies[i];
            const bool train = sim::types[c.type].branch == sim::Branch::Train;       // each is made up in its own way
            if (!own && t.nations.empty() && !train) continue;
            const units::Nation n = army(i);
            const uint8_t land = i < t.nations.size() ? t.nations[i] : 0;
            const bool road = own && g.outfits[size_t(look)].service == "refugees", winter = road ? cold : frost;
            const int kind = road ? int(i % 8) : 0;             // no two groups one behind the other are made up alike
            const std::string* country = nullptr;
            for (auto& q : v.world.countries) if (land && q.id == land) country = &q.name;
            const std::string special = train ? c.name : country ? units::specialDress((own ? g.outfits[size_t(look)].name + " " : "") + c.name, *country) : "";
            auto [it, fresh] = casts_.try_emplace({(own ? look : -1 - c.type) + kind * 65536, (units::looksAge(day) * 2 + winter) << 16 | int(n) << 8 | land, special});
            if (fresh) {
                units::Kit k = units::kitOf(c.type, c.side);
                if (own) { const Outfit& o = g.outfits[size_t(look)]; k = units::kitOf(o.name, o.branch, n, o.men, o.weapons, o.vehicles), k.service = o.service; }
                k.nation = n, k.day = day, k.winter = winter, k.special = special;
                if (country) k.country = *country;
                it->second = units::make(k, units::hashOf(uint32_t(look), uint32_t(c.type), 99 + uint32_t(kind)));
                if (own) for (auto& w : k.weapons) it->second.arms.push_back(w.name);
            }
            f.dress[i] = &it->second;
        }
    }
    units::Eyes eyes_;
    units::Relics relics_;
    int wars_ = 0;                                              // Game::wars, when it was looked at last
    int looked_ = -1;
    size_t watched_ = 0;
    std::map<std::tuple<int, int, std::string>, units::Cast> casts_;        // by outfit, or by type below 0; by whose figures it wears, whose army it is, and the age of looks.tsv; and by a dress of its own

    // What stands about on this ground and does not move: cars, lorries, tents, huts, aircraft, stacks. Whoever has his place there goes round it.
    void parked(View& v, const Game& g) {
        lots_.clear();
        const int day = int(std::floor(g.minutes() / 1440));
        for (const Thing& t : g.things) {
            if (t.z != 0 || t.pitch != 0 || t.roll != 0 || t.name == "CamoNet" || t.name == "DrillSquare_1" || std::hypot(t.x - v.camera.x, t.y - v.camera.y) > 3000) continue;
            auto [it, fresh] = stood_.try_emplace(t.id, Stood{t.x, t.y, 20});
            Stood& w = it->second;
            if (std::hypot(t.x - w.x, t.y - w.y) > 0.05) w = {t.x, t.y, 0};
            else if (w.pictures < 20) ++w.pictures;
            if (w.pictures < 20 && !g.patient) continue;               // it drives, or has just come to a stop
            const std::string* country = nullptr;
            for (auto& c : v.world.countries) if (t.nation && c.id == t.nation) country = &c.name;
            float x0, x1, y0, y1;
            if (!units::coveredBy(units::named(t.name, country ? *country : std::string(), day), x0, x1, y0, y1)) continue;
            const double c = std::cos(t.yaw), s = std::sin(t.yaw), mx = (x0 + x1) / 2, my = (y0 + y1) / 2;
            lots_.push_back({t.x + c * mx - s * my, t.y + s * mx + c * my, (x1 - x0) / 2 + 0.25f, (y1 - y0) / 2 + 0.25f, t.yaw});
        }
        if (stood_.size() > 4000) stood_.clear();
    }
    struct Stood { double x, y; int pictures; };
    std::unordered_map<uint64_t, Stood> stood_;
    std::vector<units::Land::Lot> lots_;

    // Morning mist, as thick as the battle says one can see; it lies on the lower part of the ground. The land draws it.
    void mist(View& v) {
        auto& m = v.terrain.mist;
        units::Stage* at = nullptr;                             // of the battle one looks at
        for (auto& s : stages_) if (!at && s->fought && v.camera.x > s->ox && v.camera.y > s->oy && v.camera.x < s->ox + s->now->ground.w * s->now->ground.cell && v.camera.y < s->oy + s->now->ground.h * s->now->ground.cell) at = s.get();
        if (std::exchange(misty_, at != nullptr) && !at) m.much = 0;    // only what was put there from here: at sea the fleet's layer sets it
        if (!at) return;
        m.much = 0;
        auto& s = static_cast<Ground&>(*at);
        if (!s.level) {
            s.level = true;
            const auto& h = s.now->ground.height;
            std::vector<int16_t> some;
            for (size_t i = 0; i < h.size(); i += 97) some.push_back(h[i]);
            if (some.empty()) return;
            std::nth_element(some.begin(), some.begin() + long(some.size() / 5), some.end());
            s.floor = float(some[some.size() / 5]) / 10;
        }
        m.floor = s.floor;
        const float sight = float(s.before->visibility()) + float(s.now->visibility() - s.before->visibility()) * s.f;
        m.much = 0.50f * std::clamp((4200 - sight) / 3300, 0.0f, 1.0f);
    }

    // The roads of a ground are read in the background; whoever may be looked at keeps to them.
    void roads(View& v, units::Stage& stage) {
        auto& s = static_cast<Ground&>(stage);
        const auto& b = *s.now;
        if (!s.asked) {
            s.asked = true;
            const float w = float(b.ground.w * b.ground.cell), h = float(b.ground.h * b.ground.cell);
            s.reading = std::async(std::launch::async, [&world = v.world, x = s.ox, y = s.oy, w, h] { auto r = std::make_shared<units::Roads>(); r->read(world, x, y, w, h); return r; });
        }
        if (s.reading.valid() && s.reading.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
            s.field.roads = s.reading.get();
            for (auto& t : s.field.tracks) t.near = false;
        }
        if (!s.field.roads) return;
        // Finding its road takes a company a millisecond or two. When many come into sight at once, or the roads have just been read, they do it
        // over some frames: two milliseconds of each are for that.
        const auto began = std::chrono::steady_clock::now();
        bool all = true;
        for (size_t i = 0; i < s.field.tracks.size(); ++i) {    // out of sight later than into it, so that nobody changes at the edge
            const auto& c = b.companies[i];
            const double d = std::max(v.camera.dist, std::hypot(s.ox + c.x / 10.0 - v.camera.x, s.oy + c.y / 10.0 - v.camera.y));
            const bool close = d < (s.field.tracks[i].near ? 16000 : 12000);
            if (close && !s.field.tracks[i].near && std::chrono::steady_clock::now() - began > std::chrono::milliseconds(2)) { all = false; continue; }
            s.field.attend(*s.before, b, int(i), close);
            if (s.field.tracks[i].astray && std::chrono::steady_clock::now() - began < std::chrono::milliseconds(3)) s.field.seek(b, int(i));
        }
        if (all) s.field.queued(b);
    }
    // Shots start at the muzzles one can see.
    void fire(View& v, units::Stage& s) {
        if (v.camera.dist < units::kFigureReach * 1.6) for (size_t i = 0; i < s.field.tracks.size(); ++i)
            if (s.field.retime(s.field.tracks[i], s.f) && !s.field.volleys.empty()) s.field.volleys.back().placed[i] = 0;       // the guns are elsewhere now
        if (s.field.volleys.empty() || v.camera.dist > units::kFigureReach) return;
        const units::Volley& a = s.field.volleys.back();
        for (size_t i = 0; i < s.field.tracks.size(); ++i)
            if (!a.placed[i] && a.first[i] != a.first[i + 1] && std::hypot(s.drawn[i].x - s.m.ex, s.drawn[i].y - s.m.ey) < units::kFigureReach) s.field.place(*s.now, int(i)), static_cast<Ground&>(s).news = true;
    }

    std::vector<std::unique_ptr<units::Stage>> stages_;         // the open battle first
    std::future<void> flights_;
    units::Figures figures_;
    units::Fire fire_;
    units::Trains trains_;
    units::Things things_;
    units::Digger digger_;
    bool misty_ = false;                                        // the mist is a battlefield's
    units::Counters counters_;
    bool shown_ = true;
    float people_ = 1;
};
}
std::unique_ptr<Layer> makeUnits() { return std::make_unique<Units>(); }
}  // namespace app
