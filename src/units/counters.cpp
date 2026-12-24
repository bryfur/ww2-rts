#include "app/cloth.hpp"
#include "counters.hpp"
#include <cstring>
#include "units_counter_vert.h"
#include "units_counter_frag.h"

namespace units {
namespace {
constexpr float kWide = 1.42f;                                  // a counter's width by its height
float ramp(float a, float b, float x) { x = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return x * x * (3 - 2 * x); }
uint32_t signOf(sim::Branch b) {
    using sim::Branch;
    switch (b) {
    case Branch::Rifle: return 0;
    case Branch::Cavalry: return 1;
    case Branch::MotorRifle: return 2;
    case Branch::MachineGun: return 3;
    case Branch::AntiTank: return 4;
    case Branch::Artillery: return 5;
    case Branch::Tank: return 6;
    case Branch::ArmouredCar: return 7;
    case Branch::Tankette: return 8;
    case Branch::Engineer: return 9;
    case Branch::Train: return 10;
    case Branch::AntiAir: return 12;                            // 11: those behind the line
    }
    return 0;
}
}  // namespace

void Counters::init(app::View& v) {
    PipelineInfo p{.vert = units_counter_vert, .frag = units_counter_frag, .buffers = 1, .colour = v.gpu.target.format, .write = false, .blend = true};
    pipeline_ = v.gpu.pipeline(p);
}
void Counters::shutdown(Gpu& gpu) { gpu.destroy(pipeline_); }

// The counters of one stage, before they look for a place.
void Counters::gather(app::View& v, const app::Game& g, const Stage& stage) {
    const float dist = float(v.camera.dist);
    const Field& field = stage.field;
    const Moment& m = stage.m;
    const sim::Battle &a = *stage.before, &b = *stage.now;
    const bool open = stage.open;                            // only there can the player choose companies
    const int64_t of = int64_t(stage.key + 1) << 32;
    const float S = v.scale, high = 25.0f * S, wide = high * kWide, outer = 1 - ramp(float(app::Game::kHandOverNear), float(app::Game::kHandOverFar), dist);     // then divisions take over

    // Where every company the player knows of is on the screen.
    struct Seen { bool shown = false, vague = false; float x = 0, y = 0, hx = 0; bool moving = false; };
    std::vector<Seen> seen(b.companies.size());
    auto chosen = [&](int i) { return open && std::find(g.selected.begin(), g.selected.end(), i) != g.selected.end(); };
    for (size_t i = 0; i < seen.size(); ++i) {
        const sim::Company &p = a.companies[i], &c = b.companies[i];
        if (field.tracks[i].cast->nameless) continue;            // people on the road, nobody's troops
        if (m.f < 1 ? p.gone() : c.gone()) continue;             // it goes when the picture has shown it go
        const float known = knows(stage, g.player, int(i));
        if (known < 300) continue;
        const Stance &s = field.tracks[i].s[1], &t = field.tracks[i].s[2];
        const double x = stage.drawn[i].x, y = stage.drawn[i].y;
        const float z = v.terrain.groundAt(x, y);
        Seen& o = seen[i];
        o.shown = v.project(x, y, z, o.x, o.y), o.vague = known < 600, o.moving = t.moving && m.f < 1;
        float hx, hy;
        if (t.moving && v.project(x + (t.mx - s.mx) * 5, y + (t.my - s.my) * 5, z, hx, hy)) o.hx = std::atan2(hy - o.y, hx - o.x);
        // Columns with bread and shells are many, and seldom what one looks for: from higher up only when chosen or pointed at.
        if (field.tracks[i].cast->service && dist > 7000 && !chosen(int(i)) && !(open && g.hovered == int(i))) o.shown = false;
        o.shown = o.shown && o.x > -200 && o.y > -200 && o.x < v.w + 200 && o.y < v.h + 200;
    }
    auto strengthOf = [&](const sim::Battle& w, int i) {
        const sim::Company& c = w.companies[size_t(i)];
        const auto& ty = sim::types[c.type];
        int all_ = 0;
        for (auto& k : ty.vehicles) if (k.vehicle >= 0) all_ += k.count;
        return all_ ? float(c.vehiclesRunning()) / float(all_) : float(c.men) / float(std::max<int>(1, c.start));
    };
    auto strengthNow = [&](int i) {                             // it falls while the minute is shown, not before
        return strengthOf(a, i) + (strengthOf(b, i) - strengthOf(a, i)) * m.f;
    };
    auto alarmOf = [&](int i) { const sim::Company &p = a.companies[size_t(i)], &c = b.companies[size_t(i)]; return std::clamp((float(p.suppression) + float(c.suppression - p.suppression) * m.f - 250) / 500 + (p.lost > 0 ? 0.35f : 0.0f), 0.0f, 1.0f); };
    auto stateOf = [&](int i) -> uint32_t {
        switch ((m.f < 1 ? a : b).companies[size_t(i)].state) { case sim::State::Stalled: return 1; case sim::State::Withdrawing: return 2; case sim::State::Routed: return 3; default: return 0; }
    };
    auto colour = [&](int i) { return g.shade(app::clothOf(field.tracks[size_t(i)].cast->country)); };

    std::vector<Node> groups;                                   // battalions first, then clusters of them
    for (size_t n = 0; n < b.battalions.size(); ++n) {
        std::vector<int> here;
        for (int i : b.battalions[n].companies) if (seen[size_t(i)].shown) here.push_back(i);
        if (here.empty()) continue;
        // Would its counters stand on one another?
        float near = 0;
        int crowded = 0;
        for (int i : here) {
            float best = 1e9f;                                  // to the next counter of the same side, whoever's it is
            for (size_t j = 0; j < seen.size(); ++j)
                if (seen[j].shown && int(j) != i && b.companies[j].side == b.companies[size_t(i)].side) best = std::min(best, std::max(std::fabs(seen[size_t(i)].x - seen[j].x) / kWide, std::fabs(seen[size_t(i)].y - seen[j].y)));
            near += std::min(best, high * 3), crowded += best < high * (whole_ ? 1.15f : 0.95f);
        }
        near /= float(here.size());
        if (here.size() > 1) all_ += int(here.size()), close_ += near < high * (whole_ ? 1.3f : 1.0f) || crowded * 2 > int(here.size()) ? int(here.size()) : 0;
        auto alone = [&](int i) {
            const Seen& s = seen[size_t(i)];
            const bool sel = chosen(i), hov = open && g.hovered == i;
            float alpha = sel || hov ? 1 : std::max(1 - m.people, s.vague ? ramp(450, 700, dist) : std::max(0.86f * ramp(95, 150, dist), ramp(1200, 1900, dist)));       // small and calm as long as one sees the men themselves
            Node o{of | i, s.x, s.y, 0, 0, alpha * outer, 0, 0, {}, {i}, &stage, i};
            const float size = high * (0.60f + 0.10f * ramp(900, 1700, dist) + 0.30f * ramp(1300, 5000, dist)) * (sel || hov ? 1.12f : 1.0f);
            const sim::Company& c = b.companies[size_t(i)];
            o.chit = {0, 0, s.x, s.y, size, 1, colour(i), (field.tracks[size_t(i)].cast->service ? 11u : signOf(sim::types[c.type].branch)) | 1 << 8 | (s.vague ? 0 : stateOf(i)) << 12 | uint32_t(sel) << 16 | uint32_t(hov) << 17 | uint32_t(s.vague) << 18 | uint32_t(s.moving) << 19 | (c.side == g.player ? 1u : 2u) << 20, strengthNow(i), s.hx, s.vague ? 0 : alarmOf(i), 0};
            nodes_.push_back(o);
        };
        if (!whole_) { for (int i : here) alone(i); continue; }
        // Only companies that are together share a counter: one that has fallen back stands where it is.
        std::vector<std::vector<int>> parts;
        for (int i : here) {
            std::vector<int>* into = nullptr;
            for (auto& p : parts) for (int j : p) if (!into && std::fabs(seen[size_t(i)].x - seen[size_t(j)].x) < wide * 2.8f && std::fabs(seen[size_t(i)].y - seen[size_t(j)].y) < high * 3.2f) into = &p;
            if (into) into->push_back(i);
            else parts.push_back({i});
        }
        for (size_t k = 0; k < parts.size(); ++k)
            if (parts[k].size() == 1 && here.size() > 1) alone(parts[k][0]);
            else groups.push_back({of | (kBattalions + int64_t(n + (k << 18))), 0, 0, 0, 0, outer, 0, 0, {}, parts[k], &stage, speaker(parts[k], [&](int q) { return seen[size_t(q)].vague; })});
    }
    // Battalions that would hide one another share a counter.
    std::vector<Node> clusters;
    for (Node& o : groups) {
        for (int i : o.companies) o.fx += seen[size_t(i)].x / float(o.companies.size()), o.fy += seen[size_t(i)].y / float(o.companies.size());
        const sim::Side side = b.companies[size_t(o.companies[0])].side;
        Node* into = nullptr;
        // The higher one looks from, the wider the ground one of them speaks for: at 9 km only those that touch, at 40 km a regiment's front.
        const float reach = 0.95f + 0.75f * ramp(9000, 42000, dist);
        if (dist > 6000) for (Node& c : clusters)
            if (b.companies[size_t(c.companies[0])].side == side && std::fabs(c.fx - o.fx) < wide * reach && std::fabs(c.fy - o.fy) < high * 1.25f * reach) { into = &c; break; }
        if (!into) { o.chit.pad = 1, clusters.push_back(o); continue; }
        into->chit.pad += 1, into->key = of | (kClusters + (into->key & (kBattalions - 1)));
        const float k = 1 / into->chit.pad;                     // the pin stands in the middle of them
        into->fx += (o.fx - into->fx) * k, into->fy += (o.fy - into->fy) * k;
        into->companies.insert(into->companies.end(), o.companies.begin(), o.companies.end());
    }
    for (Node& o : clusters) {
        int votes[16] = {}, states[4] = {}, vague = 0, moving = 0;
        float men = 0, full = 0, alarm = 0, hx = 0, hy = 0;
        bool sel = false, hov = false;
        for (int i : o.companies) {
            const sim::Company& c = b.companies[size_t(i)];
            const Seen& s = seen[size_t(i)];
            sel |= chosen(i), hov |= open && g.hovered == i, vague += s.vague;
            if (s.moving) ++moving, hx += std::cos(s.hx), hy += std::sin(s.hx);
            if (s.vague) continue;
            const uint32_t sign = field.tracks[size_t(i)].cast->service ? 11u : signOf(sim::types[c.type].branch);
            votes[sign] += 2 - (sign == 3 || sign == 4), ++states[stateOf(i)];
            men += strengthNow(i) * float(sim::types[c.type].men), full += float(sim::types[c.type].men), alarm = std::max(alarm, alarmOf(i) * 0.8f);
        }
        const bool unknown = vague == int(o.companies.size());
        const auto sign = uint32_t(std::max_element(votes, votes + 16) - votes);
        const int known_ = int(o.companies.size()) - vague;
        const uint32_t state = unknown ? 0 : states[3] * 2 > known_ ? 3 : (states[2] + states[3]) * 2 > known_ ? 2 : (states[1] + states[2] + states[3]) * 2 > known_ ? 1 : 0;
        const auto count = int(o.chit.pad);
        const uint32_t rank = count >= 5 ? 4 : count >= 2 ? 3 : 2;
        o.chit = {0, 0, o.fx, o.fy, high * (rank == 2 ? 1.08f : rank == 3 ? 1.16f : 1.3f) * (sel || hov ? 1.08f : 1.0f), 1, colour(o.companies[0]),
                  sign | rank << 8 | state << 12 | uint32_t(sel) << 16 | uint32_t(hov) << 17 | uint32_t(unknown) << 18 | uint32_t(moving * 2 > int(o.companies.size())) << 19 | (b.companies[size_t(o.companies[0])].side == g.player ? 1u : 2u) << 20, full > 0 ? men / full : 0, std::atan2(hy, hx), alarm, float(count)};
        nodes_.push_back(std::move(o));
    }
}

void Counters::draw(app::View& v, app::Game& g, const std::vector<std::unique_ptr<Stage>>& stages) {
    g.marks.clear(), g.others.clear(), nodes_.clear();
    if (v.camera.dist > app::Game::kHandOverFar) return;
    close_ = all_ = 0;
    for (auto& s : stages) gather(v, g, *s);
    whole_ = v.camera.dist > 3500 && (v.camera.dist > 20000 || float(close_) > float(all_) * (whole_ ? 0.3f : 0.45f));       // for the next picture
    const float S = v.scale;

    // Find each a place: close above its pin, but not on another. Places are kept from frame to frame, so they glide.
    const uint64_t frame = v.gpu.frame + 1;
    std::erase_if(nodes_, [](const Node& n) { return n.alpha <= 0.01f; });
    for (Node& n : nodes_) {
        Memory& k = memory_[n.key];
        if (k.used + 2 < frame) k = Memory{};
        n.h = n.chit.size, n.w = n.h * kWide;
        n.x = n.fx + k.ox, n.y = n.fy - n.h * 1.05f + k.oy;
    }
    const size_t N = nodes_.size();
    for (int pass = 0; pass < 24; ++pass) {
        const float pull = pass < 20 ? 0.10f : 0;
        for (Node& n : nodes_) n.x += (n.fx - n.x) * pull, n.y += (n.fy - n.h * 1.05f - n.y) * pull;
        for (size_t i = 0; i < N; ++i) for (size_t j = i + 1; j < N; ++j) {
            Node &p = nodes_[i], &q = nodes_[j];
            const float needX = (p.w + q.w) * 0.5f + 5 * S, needY = (p.h + q.h) * 0.5f + 9 * S, dx = q.x - p.x, dy = q.y - p.y;
            const float px = needX - std::fabs(dx), py = needY - std::fabs(dy);
            if (px <= 0 || py <= 0) continue;
            // The one whose pin is further to the side goes to that side.
            if (px * 0.8f < py) { float s = (dx != 0 ? dx : q.fx - p.fx + float(j - i)) < 0 ? -0.5f : 0.5f; p.x -= s * px, q.x += s * px; }
            else { float s = (dy != 0 ? dy : q.fy - p.fy + float(j - i)) < 0 ? -0.5f : 0.5f; p.y -= s * py, q.y += s * py; }
        }
    }
    std::vector<Chit> chits;
    std::sort(nodes_.begin(), nodes_.end(), [&](const Node& p, const Node& q) {
        const bool s = p.chit.look & 0x30000u, t = q.chit.look & 0x30000u;
        return s != t ? t : p.y != q.y ? p.y < q.y : p.key < q.key;
    });
    const float ease = std::min(1.0f, v.dt * 12);
    for (Node& n : nodes_) {
        Memory& k = memory_[n.key];
        const float ox = n.x - n.fx, oy = n.y - n.fy + n.h * 1.05f, go = k.fresh ? 1 : ease;
        k.ox += (ox - k.ox) * go, k.oy += (oy - k.oy) * go, k.fresh = false, k.used = frame;
        k.alpha += (n.alpha - k.alpha) * std::min(1.0f, v.dt * 9);
        Chit c = n.chit;
        c.x = n.fx + k.ox, c.y = n.fy - n.h * 1.05f + k.oy, c.alpha = k.alpha;
        chits.push_back(c);
        if (k.alpha > 0.4f) for (int i : n.companies) {
            const app::Game::Mark mark{i, c.x - n.w / 2, c.y - n.h / 2, c.x + n.w / 2, c.y + n.h / 2};
            if (n.stage->open) g.marks.push_back(mark);
            else g.others.push_back({n.stage->key, mark, n.stage->drawn[size_t(i)].x, n.stage->drawn[size_t(i)].y, knows(*n.stage, g.player, i) < 600});
        }
    }
    if (memory_.size() > 4000) std::erase_if(memory_, [&](const auto& e) { return e.second.used + 200 < frame; });
    if (chits.empty()) return;

    v.text.draw(v.w, v.h);                                      // place names and the like belong underneath
    auto s = v.gpu.alloc<Chit>(chits.size());
    std::memcpy(s.map, chits.data(), chits.size() * sizeof(Chit));
    const struct { float w, h; } push{v.w, v.h};
    v.gpu.use(pipeline_, {&s.buffer});
    v.gpu.constants(push);
    // All pins first, then the counters: a pin never crosses somebody else's counter.
    for (uint32_t i = 0; i < chits.size(); ++i) v.gpu.draw(6, 1, 0, (s.first + i) * 2);
    for (uint32_t i = 0; i < chits.size(); ++i) v.gpu.draw(6, 1, 0, (s.first + i) * 2 + 1);

    for (const Chit& o : chits) {
        if (!(o.look & 0x40000u)) continue;
        Text::Style q{o.size * 0.80f, 0x00d3ebf2u | uint32_t(o.alpha * 255) << 24, 0, 0};
        v.text.add(o.x - v.text.width("?", q) / 2, o.y + o.size * 0.29f, "?", q);
    }
    for (size_t i = 0; i < nodes_.size(); ++i) if (const int many = int(nodes_[i].chit.pad); many > 1 && int(nodes_[i].key & 0xffffffff) >= kClusters && chits[i].alpha > 0.3f) {       // how many battalions it speaks for
        const Chit& o = chits[i];
        const std::string number = std::to_string(many);
        const uint32_t a = uint32_t(o.alpha * 255) << 24;
        Text::Style t{11 * S, 0x0014110eu | a, 0, 0};
        const float w = v.text.width(number, t) + 6 * S, x = o.x + o.size * 0.72f - w * 0.5f, y = o.y + o.size * 0.5f - 7 * S;
        v.text.box(x, y, x + w, y + 14 * S, 0x00c4dfeau | a), v.text.frame(x, y, x + w, y + 14 * S, std::max(1.0f, S), 0x0022282cu | a), v.text.add(x + 3 * S, y + 11 * S, number, t);
    }
    // Names for what the player points at, or has picked alone.
    for (size_t i = 0; i < nodes_.size(); ++i) {
        const Node& n = nodes_[i];
        const Chit& o = chits[i];
        if (!(o.look & (g.selected.size() == 1 ? 0x30000u : 0x20000u)) || o.alpha < 0.3f) continue;
        const sim::Battle& b = *n.stage->now;
        const sim::Company& co = b.companies[size_t(n.speaks)];
        const auto key = int(n.key & 0xffffffff);
        // Of an enemy one sees what kind of troops that is, not its number in the army list, and not how many have fallen.
        const bool foreign = co.side != g.player && !seeAll();
        std::string name = o.look & 0x40000u ? "unknown" : foreign ? sim::types[co.type].name : key < kBattalions ? co.name : co.battalion >= 0 ? b.battalions[size_t(co.battalion)].name : "";
        if (key >= kClusters) name += " and others";
        if (key < kBattalions && !(o.look & 0x40000u) && !foreign) name += "   " + (co.vehiclesRunning() ? std::to_string(co.vehiclesRunning()) + " vehicles" : std::to_string(co.men) + " men");
        Text::Style t{13 * S, 0xf0f0f4f6u, 0, 0};
        const float w = v.text.width(name, t), x = o.x - w / 2, y = o.y + o.size * 0.5f + 17 * S;
        v.text.box(x - 7 * S, y - 13.5f * S, x + w + 7 * S, y + 5 * S, 0xc8201c18u), v.text.add(x, y, name, t);
    }
}
}  // namespace units
