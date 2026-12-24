#include "labels.hpp"
#include "kin.hpp"
#include "campaign/campaign.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <utility>

namespace {
uint32_t fade(uint32_t c, float a) { return (c & 0xffffff) | uint32_t(float(c >> 24) * a) << 24; }
std::string capitals(const std::string& s) {                    // plain letters, and those with accents of western Europe
    std::string o = s;
    for (size_t i = 0; i < o.size(); ++i) {
        auto c = uint8_t(o[i]);
        if (c >= 'a' && c <= 'z') o[i] = char(c - 32);
        else if (c == 0xc3 && i + 1 < o.size()) { ++i, c = uint8_t(o[i]); if (c >= 0xa0 && c != 0xb7 && c != 0xbf) o[i] = char(c - 32); }
    }
    return o;
}
// How far away (metres) a place of each rank is still named. Small ranks are great cities.
float farthest(const map::Place& p) {
    static const float far[14] = {5.5e6f, 3.6e6f, 2.8e6f, 1.9e6f, 1.35e6f, 1.0e6f, 7.6e5f, 5.8e5f, 4.4e5f, 3.0e5f, 1.7e5f, 1.0e5f, 6.0e4f, 3.0e4f};
    return p.capital ? 6.5e6f : far[std::min<int>(p.rank, 13)];
}
float farthest(const map::Globe::Town& t, int e) {
    static const float far[9] = {5.5e6f, 4.4e6f, 3.6e6f, 2.8e6f, 2.1e6f, 1.5e6f, 1.1e6f, 8.0e5f, 6.0e5f};
    return t.great[e] ? 1e9f : std::max(far[std::min<int>(t.rank, 8)], t.capital[e] ? t.rank <= 4 ? 7.5e6f : 5.5e6f : 0.0f);
}
}  // namespace

void Labels::init(const map::World& w, const render::Globe& g) {
    world_ = &w, globe_ = &g, version_ = -1, war_ = nullptr, peace(), join(w);
    if (!g.there()) return;
    for (const char* id : {"DE", "FR", "GB", "IT", "SU"}) {
        const map::Realm& r = g.map().realms[g.map().realm(id)];
        double x, y;
        map::project(r.lon[1], r.lat[1], x, y);
        for (size_t i = 0; i < w.places.size(); ++i) if (w.places[i].capital && std::hypot(w.places[i].x - x, w.places[i].y - y) < 30000) { towns_[w.chart].great[i] = 1; break; }
    }
    for (auto& t : g.map().towns) {
        double x, y;
        townAt_.push_back(map::ball::at(t.lon, t.lat)), map::ball::toChart(1, townAt_.back(), x, y);
        townIn_.push_back(map::ball::within(x, y, t.lon, t.lat) > 0);
    }
    town_.assign(townAt_.size(), 0);
}

void Labels::join(const map::World& w) {
    Towns& t = towns_[w.chart];
    t = {&w, std::vector<float>(w.places.size(), 0), {}, std::vector<uint8_t>(w.places.size(), 0), {}, {}};
    for (auto& p : w.places) {
        double lon, lat;
        t.at.push_back(map::ball::fromChart(p.x, p.y)), map::ball::lonLat(t.at.back(), lon, lat), t.other.push_back(!w.chart && lon >= (lat > 34 ? 62 : 60));
    }
}

// Where the names of the world stand is worked out once its areas have come in, and again for another day.
void Labels::distant() {
    if (!globe_->there()) return;
    if (farBusy_.valid() && farBusy_.wait_for(std::chrono::seconds(0)) == std::future_status::ready) {
        far_.clear();
        for (auto& l : farBusy_.get()) far_.push_back({l, map::ball::at(l.lon, l.lat)});
    }
    if (farBusy_.valid() || farEra_ == globe_->era() || !globe_->begun()) return;
    farEra_ = globe_->era();
    farBusy_ = std::async(std::launch::async, [m = &globe_->map(), era = farEra_] { return m->labels(era); });
}

bool Labels::take(Rect r) {
    for (auto& t : taken_) if (r.x0 < t.x1 && t.x0 < r.x1 && r.y0 < t.y1 && t.y0 < r.y1) return false;
    taken_.push_back(r);
    return true;
}

void Labels::draw(Text& text, const Terrain& terrain, const Camera& cam, float w, float h, float dt, bool towns) {
    taken_.clear();
    const float step = std::min(1.0f, dt * 5), aspect = w / h;
    double ex, ey, ez;
    cam.eye(ex, ey, ez);
    const auto& m = terrain.frame.viewProj.m;
    distant();
    const Bend bend(cam);
    auto see = [&](const map::ball::Dir& u, float& sx, float& sy, float& facing) {         // on the ball, or on land bending to it; facing: 1 straight below, 0 at the horizon
        const double edge = bend.flat < 1 ? map::ball::kR / (map::ball::kR + std::max(ez, 1.0)) * (1 - bend.flat) - bend.flat : -1, k = map::ball::dot(u, bend.c);
        facing = bend.flat >= 1 ? 1 : float(std::clamp((k - edge) / (1 - edge) * 1.25, 0.0, 1.0));
        if (facing <= 0.12f) return 0.0f;
        const map::ball::Dir q = bend.place(u);
        const float p[3] = {float(q.x - bend.eye[0]), float(q.y - bend.eye[1]), float(q.z - bend.eye[2])};
        const float cx = m[0] * p[0] + m[4] * p[1] + m[8] * p[2], cy = m[1] * p[0] + m[5] * p[1] + m[9] * p[2], cw = m[3] * p[0] + m[7] * p[1] + m[11] * p[2];
        if (cw <= 0) return 0.0f;
        sx = (cx / cw * 0.5f + 0.5f) * w, sy = (cy / cw * 0.5f + 0.5f) * h;
        return sx > -200 && sx < w + 200 && sy > -50 && sy < h + 50 ? cw : 0.0f;
    };
    // Where the ball ends on the screen: names keep inside, and grow faint towards it. How far out a point is, 1 at the edge.
    const double away = map::ball::kR + std::max(ez, 1.0), ballPx = map::ball::kR / std::sqrt(away * away - map::ball::kR * map::ball::kR) / Camera::pixel(h);
    float midX = w / 2, midY = h / 2;
    if (bend.flat < 0.5) {
        const float p[3] = {float(-bend.eye[0]), float(-bend.eye[1]), float(-map::ball::kR - bend.eye[2])}, cw = m[3] * p[0] + m[7] * p[1] + m[11] * p[2];
        midX = ((m[0] * p[0] + m[4] * p[1] + m[8] * p[2]) / cw * 0.5f + 0.5f) * w, midY = ((m[1] * p[0] + m[5] * p[1] + m[9] * p[2]) / cw * 0.5f + 0.5f) * h;
    }
    auto outwards = [&](float x, float y) { return bend.flat < 0.5 ? float(std::hypot(x - midX, y - midY) / ballPx) : 0.0f; };
    const int here = map::chartOf(cam.x);                        // the chart one looks at
    auto project = [&](double x, double y, float& sx, float& sy) {
        if (float facing; bend.flat < 1 || map::chartOf(x) != here) return see(map::ball::fromChart(x, y), sx, sy, facing);
        float p[3] = {float(x - ex), float(y - ey), float(cam.ground - ez)};
        if (cam.dist < 150000) p[2] = terrain.groundAt(x, y) * terrain.frame.exag - float(ez);
        float cx = m[0] * p[0] + m[4] * p[1] + m[8] * p[2], cy = m[1] * p[0] + m[5] * p[1] + m[9] * p[2], cw = m[3] * p[0] + m[7] * p[1] + m[11] * p[2];
        if (cw <= 0) return 0.0f;
        sx = (cx / cw * 0.5f + 0.5f) * w, sy = (cy / cw * 0.5f + 0.5f) * h;
        return sx > -200 && sx < w + 200 && sy > -50 && sy < h + 50 ? cw : 0.0f;
    };
    const float scale = std::max(1.0f, h / 1080);
    // At night dark ink on dark land is a smudge: pale letters with a dark rim instead. The same measure as ui::Paint::dark.
    const auto& f = terrain.frame;
    const bool night = 1.25f - 1.6f * (0.35f * (f.sunlit.x + f.sunlit.y + f.sunlit.z) / 3 + (f.skylit.x + f.skylit.y + f.skylit.z) / 3) > 0.55f;

    // Places. The list is sorted by importance, so the first to claim a spot keeps it.
    double reach = 0;
    {                                                           // half the width of the view, for a quick cut
        double x, y;
        for (double a : {-1.0, 1.0}) for (double b : {-1.0, 1.0})
            reach = std::max(reach, bend.flat >= 1 && cam.pick(a, b, aspect, x, y) ? std::hypot(x - cam.x, y - cam.y) : cam.dist * 8);
    }
    static std::vector<uint32_t> next[map::kCharts];
    for (auto& n : next) n.clear();
    int shown = 0;
    const double round = std::cos(std::min(3.14, reach * 1.5 / map::ball::kR));
    auto consider = [&](int chart, uint32_t i) {
        Towns& t = towns_[chart];
        auto& p = t.world->places[i];
        float far = t.great[i] ? 1e9f : farthest(p), sx = 0, sy = 0, want = 0, d = 0;
        bool close = chart != here ? !t.other[i] && map::ball::dot(t.at[i], bend.c) > round : std::fabs(p.x - cam.x) < reach && std::fabs(p.y - cam.y) < reach;
        if (close && (d = project(p.x, p.y, sx, sy)) > 0) {
            Text::Style st;
            int grade = p.capital || p.rank <= 2 ? 3 : p.rank <= 6 ? 2 : p.rank <= 10 ? 1 : 0;
            st.size = (grade == 3 ? 17.0f : grade == 2 ? 15.0f : grade == 1 ? 14.0f : 13.0f) * scale;
            float r = (grade == 3 ? 4.6f : grade == 2 ? 3.8f : 3.0f) * scale, tw = text.width(p.name, st);
            if (d < far && shown < 260 && towns) {
                Rect box{sx - r - 3, sy - st.size * 0.8f, sx + r + 5 + tw + 4, sy + st.size * 0.6f, p.people >= 500000};
                if (take(box)) want = 1, ++shown;
            }
            float& a = t.shown[i];
            a += std::clamp(want - a, -step, step);
            if (a > 0.01f) {
                text.disc(sx, sy, r, fade(p.capital ? 0xff2222b0u : 0xff201c1au, a), fade(night ? 0xc0ccd8dcu : 0xe0f0f4f6u, a));
                st.colour = fade(night ? 0xffd2dee2u : 0xff16120fu, a), st.halo = fade(night ? 0xd0141210u : 0xc8ecf2f5u, a);
                text.add(sx + r + 4 * scale, sy + st.size * 0.36f, p.name, st);
            }
        } else t.shown[i] = 0;
        if (t.shown[i] > 0) next[chart].push_back(i);
    };
    // First the great cities, then the countries, then everything important enough for this height.
    // Europe's always, and Asia's while one looks at its chart; from far above, and from Europe, the towns of the globe stand for them.
    uint32_t end[map::kCharts] = {}, great[map::kCharts] = {};
    const bool further = here && cam.dist < 6.0e6;
    const int order[map::kCharts] = {here, here ? 0 : 1};
    for (int c : order) if (const map::World* w = towns_[c].world; w && (!c || !globe_->there() || further)) {
        for (; end[c] < w->places.size(); ++end[c])
            if (farthest(w->places[end[c]]) < cam.dist * 0.25) break;
        while (great[c] < end[c] && (w->places[great[c]].capital || w->places[great[c]].rank == 0)) ++great[c];
        for (uint32_t i = 0; i < great[c]; ++i) consider(c, i);
    }
    // Towns beyond the chart, in the same letters.
    auto distantTowns = [&](bool first) {
        const auto& all = globe_->map().towns;
        for (size_t i = 0; i < town_.size(); ++i) {
            const auto& t = all[i];
            const int e = globe_->era();
            const bool capital = t.capital[e];
            if ((t.great[e] || capital || t.rank == 0) != first) continue;
            if (further && townIn_[i]) { town_[i] = 0; continue; }       // the chart has it
            float& a = town_[i], sx = 0, sy = 0, want = 0, facing = 1;
            const float far = farthest(t, e);
            if (a <= 0 && far < cam.dist * 0.9) continue;
            const float d = see(townAt_[i], sx, sy, facing);
            if (d <= 0) { a = 0; continue; }
            const std::string& name = t.name[e];
            Text::Style st;
            const int grade = capital || t.rank <= 1 ? 3 : t.rank <= 4 ? 2 : 1;
            st.size = (grade == 3 ? 17.0f : grade == 2 ? 15.0f : 14.0f) * scale;
            const float r = (grade == 3 ? 4.6f : grade == 2 ? 3.8f : 3.0f) * scale, tw = text.width(name, st);
            if (cam.dist < far && facing > 0.3f && shown < 260 && towns && take({sx - r - 3, sy - st.size * 0.8f, sx + r + 5 + tw + 4, sy + st.size * 0.6f, t.people >= 3000000})) want = 1, ++shown;
            a += std::clamp(want - a, -step, step);
            if (a <= 0.01f) continue;
            const float b = a * std::clamp((facing - 0.12f) * 6, 0.0f, 1.0f);
            text.disc(sx, sy, r, fade(capital ? 0xff2222b0u : 0xff201c1au, b), fade(night ? 0xc0ccd8dcu : 0xe0f0f4f6u, b));
            st.colour = fade(night ? 0xffd2dee2u : 0xff16120fu, b), st.halo = fade(night ? 0xd0141210u : 0xc8ecf2f5u, b);
            text.add(sx + r + 4 * scale, sy + st.size * 0.36f, name, st);
        }
    };
    distantTowns(true);

    // Countries, from high up.
    float up = std::clamp(float((std::log10(cam.dist) - 5.75) / 0.2), 0.0f, 1.0f);
    auto country = [&](Land& c, bool gone) {
        float sx = 0, sy = 0, want = 0, d = up > 0 ? project(c.x, c.y, sx, sy) : 0;
        Text::Style st, small;
        const std::string n = capitals(c.name);
        if (d <= 0) { c.shown = std::max(0.0f, c.shown - step); return; }
        const float px = c.reach / d / float(Camera::pixel(h));     // radius of the land on screen
        st.size = std::clamp(px * 0.20f, 0.0f, 34.0f * scale), st.spacing = 0.22f;
        float tw = text.width(n, st);
        if (tw > px * 2.1f) st.size *= px * 2.1f / tw, tw = px * 2.1f;
        small.size = std::max(11.0f * scale, st.size * 0.52f);
        const float below = c.under.empty() ? 0 : small.size * 1.5f;
        if (st.size >= 10.5f * scale)
            for (float dy : {0.0f, -1.6f, 1.6f, -3.0f, 3.0f}) {              // step aside for a city
                const float y = sy + dy * std::max(st.size, 16 * scale);
                if (want == 0 && !gone && take({sx - tw / 2 - 6, y - st.size * 0.6f, sx + tw / 2 + 6, y + st.size * 0.6f + below})) want = up, c.shift = dy;
            }
        c.shown += std::clamp(want - c.shown, -step, step);
        if (c.shown <= 0.01f || st.size <= 6) return;
        const float y = sy + c.shift * std::max(st.size, 16 * scale) + st.size * 0.35f;
        st.colour = fade(0xe0201c1au, c.shown), st.halo = fade(0x58e8f0f4u, c.shown);
        text.add(sx - tw / 2, y, n, st);
        small.colour = fade(0xd0201c1au, c.shown), small.halo = st.halo;
        if (below > 0) text.add(sx - text.width(c.under, small) / 2, y + small.size * 1.25f, c.under, small);
    };
    // Names of the world: lands, larger wholes from afar in place of their parts, seas. Where the chart has a part of a land its own name stands there while the chart does.
    const bool chart = cam.dist < 6.0e6, whole = cam.dist > 4.8e6;
    auto world = [&](Far& f) {
        using L = map::Globe::Label;
        const L& l = f.l;
        float sx = 0, sy = 0, want = 0, facing = 1;
        const bool same = map::ball::charted(l.lon, l.lat) ? std::any_of(lands_.begin(), lands_.end(), [&](const Land& c) { return c.name == l.text; })
                                                          : l.edge && std::any_of(lands_.begin(), lands_.end(), [&](const Land& c) { return c.name == l.text && c.shown > 0; });
        bool on = !(chart && (same || (l.kind != L::Sea && map::ball::european(l.lon, l.lat))));      // the chart writes it
        if (l.kind == L::Whole) on &= whole;
        else if (l.kind == L::Held) on &= cam.dist < 1.05e7;
        else if (l.kind == L::Land && !l.group.empty() && whole) for (auto& o : far_) if (o.l.kind == L::Whole && o.l.group == l.group) { on = false; break; }
        const float d = on || f.shown > 0 ? see(f.at, sx, sy, facing) : 0;
        if (d <= 0) { f.shown = std::max(0.0f, f.shown - step); return; }
        const float px = l.reach / d / float(Camera::pixel(h)) * (0.55f + 0.45f * facing);
        const bool sea = l.kind == L::Sea, held = l.held && px > (l.kind == L::Held ? 24 : 20) * scale;
        Text::Style st, small;
        const std::string n = sea ? l.text : capitals(l.text);
        st.size = std::clamp(px * (sea ? 0.14f : 0.20f), 0.0f, (sea ? 25.0f : 34.0f) * scale), st.spacing = sea ? 0.30f : 0.22f;
        float tw = text.width(n, st);
        if (tw > px * 2.1f) st.size *= px * 2.1f / tw, tw = px * 2.1f;
        if (held && st.size < 11 * scale) st.size = 11 * scale, tw = text.width(n, st);           // that a land is occupied is read from as far as its name can be
        small.size = std::max(11.0f * scale, st.size * 0.50f);
        const bool two = !l.under.empty() && (held || (st.size > 14 * scale && text.width(l.under, small) < std::max(tw * 1.25f, px * 1.5f)));
        const float below = two ? small.size * 1.5f : 0;
        // A name may not run over the edge of the ball, nor a sea's over land.
        const double half = tw / 2 * d * Camera::pixel(h) / 111195 / std::max(0.2, std::cos(l.lat * 0.01745));
        const float out = std::max(outwards(sx - tw / 2, sy), outwards(sx + tw / 2, sy));
        if (out > 0.93f) on = false;
        if (sea && on) for (double k : {-1.0, -0.75, -0.5, -0.25, 0.0, 0.25, 0.5, 0.75, 1.0}) { double lon = l.lon + k * half; if (globe_->map().land(lon > 180 ? lon - 360 : lon < -180 ? lon + 360 : lon, l.lat)) on = false; }
        if (on && st.size >= 10.5f * scale && facing > 0.2f)
            for (float dy : {0.0f, -1.6f, 1.6f, -3.0f, 3.0f}) {
                if (l.kind == L::Held && dy != 0) break;                    // off its small land it would say so of another
                const float y = sy + dy * std::max(st.size, 16 * scale);
                const float half2 = two ? std::max(tw, text.width(l.under, small)) / 2 : tw / 2;
                if (want == 0 && take({sx - half2 - 6, y - st.size * 0.6f, sx + half2 + 6, y + st.size * 0.6f + below})) want = 1, f.shift = dy;
            }
        f.shown += std::clamp(want - f.shown, -step, step);
        if (f.shown <= 0.01f || st.size <= 6) return;
        const float a = f.shown * std::clamp((0.96f - out) * 9, 0.0f, 1.0f), y = sy + f.shift * std::max(st.size, 16 * scale) + st.size * 0.35f;
        st.colour = fade(sea ? 0xc8e2dccfu : 0xe0201c1au, a), st.halo = sea ? 0 : fade(0x58e8f0f4u, a);
        text.add(sx - tw / 2, y, n, st);
        small.colour = fade(0xd0201c1au, a), small.halo = st.halo;
        if (two) text.add(sx - text.width(l.under, small) / 2, y + small.size * 1.25f, l.under, small);
    };
    if (!chart) for (auto& f : far_) if (f.l.kind != map::Globe::Label::Sea) world(f);
    for (auto& c : lands_) country(c, !chart && std::any_of(far_.begin(), far_.end(), [&](const Far& f) { return f.l.edge && f.l.text == c.name; }));
    for (auto& c : fading_) country(c, true);                   // names the war has done away with
    if (chart) for (auto& f : far_) if (f.l.kind != map::Globe::Label::Sea) world(f);
    for (auto& f : far_) if (f.l.kind == map::Globe::Label::Sea) world(f);
    distantTowns(false);
    std::erase_if(fading_, [](const Land& c) { return c.shown <= 0; });

    for (int c : order) {
        if (c && !further && globe_->there()) { for (uint32_t i : towns_[c].live) towns_[c].shown[i] = 0; towns_[c].live.clear(); continue; }
        for (uint32_t i = great[c]; i < end[c]; ++i) consider(c, i);
        for (uint32_t i : towns_[c].live) if (i >= end[c]) consider(c, i);         // still fading out
        towns_[c].live = next[c];
    }
}

void Labels::peace() {
    fading_.clear(), lands_.clear();
    for (auto& c : world_->countries) if (world_->holdsLand(c.id)) lands_.push_back({c.name, "", c.x, c.y, c.reach});
}

void Labels::follow(const campaign::Campaign* war, int which) {
    if (const uint32_t now = world_->ownerChanges(); now != owners_) { owners_ = now; if (war) version_ = -1, owner_.clear(); else peace(); }        // whoever changed hands: worked out anew, the war is the same
    if (!war) { if (war_) war_ = nullptr, peace(); return; }
    if (busy_.valid()) {
        if (busy_.wait_for(std::chrono::seconds(0)) != std::future_status::ready) return;       // whatever has changed since comes next
        std::vector<Land> done = busy_.get();
        if (which == which_) move(std::move(done));
    }
    const int day = war->hour / 24;
    const bool fresh = war != war_ || which != which_;
    if (!fresh && war->version == version_ && day == day_) return;
    version_ = war->version;
    if (!fresh && day == day_ && war->owner == owner_ && war->law == law_) return;                // something else has changed
    war_ = war, which_ = which, day_ = day, owner_ = war->owner, law_ = war->law;
    if (fresh) fading_.clear();
    auto job = std::make_shared<Job>(Job{war->ground, owner_, law_, world_->countries, lands_, day});
    if (fresh) move(work(*job));                                // a war begins or is loaded: at once
    else busy_ = std::async(std::launch::async, [job] { return work(*job); });
}

void Labels::move(std::vector<Land> lands) {
    // One that stays where it was goes on as it is seen; the others fade in, and those left over out.
    for (auto& l : lands) for (auto& o : lands_) if (o.name == l.name && o.under == l.under && o.x == l.x && o.y == l.y) l.shown = o.shown, l.shift = o.shift;
    for (auto& l : lands_) if (l.shown > 0 && std::none_of(lands.begin(), lands.end(), [&](auto& n) { return n.name == l.name && n.under == l.under && n.x == l.x && n.y == l.y; })) fading_.push_back(l);
    lands_ = std::move(lands);
}

// Any thread: looks at nothing but the job.
std::vector<Labels::Land> Labels::work(const Job& j) {
    const auto& g = *j.ground;
    const int day = j.day;

    // Cells of one home and one holder that touch are one area. Its name stands where it is widest.
    struct Area { uint8_t home, holder; std::vector<int32_t> all; };
    std::vector<Area> areas;
    std::vector<int32_t> of(g.size(), -1), total(256, 0), kept(256, 0);
    for (int32_t c : g.landCells) if (of[size_t(c)] < 0 && j.law[size_t(c)]) {
        Area a{j.law[size_t(c)], j.owner[size_t(c)], {c}};
        const auto n = int32_t(areas.size());
        of[size_t(c)] = n;
        for (size_t k = 0; k < a.all.size(); ++k) for (int d = 0; d < 8; d += 2)
            if (int q = g.step(a.all[k], d); q >= 0 && of[size_t(q)] < 0 && j.law[size_t(q)] == a.home && j.owner[size_t(q)] == a.holder) of[size_t(q)] = n, a.all.push_back(q);
        total[a.home] += int(a.all.size());
        if (a.holder == a.home) kept[a.home] += int(a.all.size());
        areas.push_back(std::move(a));
    }
    // Steps from the edge of each area, from all edges at once.
    std::vector<int16_t> depth(g.size(), 0);
    std::vector<int32_t> now, next;
    for (int32_t c : g.landCells) if (of[size_t(c)] >= 0) for (int d = 0; d < 8; ++d) if (int q = g.step(c, d); q < 0 || of[size_t(q)] != of[size_t(c)]) { depth[size_t(c)] = 1, now.push_back(c); break; }
    for (; !now.empty(); now.swap(next)) {
        next.clear();
        for (int32_t c : now) for (int d = 0; d < 8; ++d) if (int q = g.step(c, d); q >= 0 && of[size_t(q)] == of[size_t(c)] && !depth[size_t(q)]) depth[size_t(q)] = int16_t(depth[size_t(c)] + 1), next.push_back(q);
    }

    struct Row { std::string name, home, holder; int from; double x, y; };
    static const std::vector<Row> rows = [] {
        std::vector<Row> out;
        std::ifstream f("data/map/occupied.tsv");
        for (std::string l; std::getline(f, l);) {
            std::vector<std::string> c(1);
            for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k;
            int y, m, d;
            if (l[0] == '#' || c.size() < 6 || std::sscanf(c[3].c_str(), "%d-%d-%d", &y, &m, &d) != 3) continue;
            Row r{c[0], c[1], c[2], calendar::dayOf(y, m, d), 0, 0};
            map::project(std::strtod(c[4].c_str(), nullptr), std::strtod(c[5].c_str(), nullptr), r.x, r.y);
            out.push_back(r);
        }
        return out;
    }();
    auto name = [&](uint8_t id) { for (auto& c : j.countries) if (c.id == id) return c.name; return std::string(); };
    std::vector<Land> lands;
    // A name among the cells `in`: at the widest place, and among equals near their middle; or by `where`, if the row says so.
    auto put = [&](const std::string& n, const std::string& under, const std::vector<int32_t>& in, float limit, const Row* where = nullptr) {
        double mx = 0, my = 0, most = -1e9;
        for (int32_t c : in) mx += g.mapX(c), my += g.mapY(c);
        mx /= double(in.size()), my /= double(in.size());
        if (where) mx = where->x, my = where->y;
        int32_t best = in[0];
        for (int32_t c : in) if (const double v = depth[size_t(c)] - std::hypot(g.mapX(c) - mx, g.mapY(c) - my) / (where ? 12000 : 60000); v > most) most = v, best = c;
        const float reach = std::min(limit, float(depth[size_t(best)]) * float(campaign::kCell) * 1.25f);
        for (auto& l : j.before) if (l.name == n && l.under == under && std::hypot(l.x - g.mapX(best), l.y - g.mapY(best)) < 60000) { lands.push_back(l), lands.back().reach = reach; return; }      // no jumping about with every square
        lands.push_back({n, under, g.mapX(best), g.mapY(best), reach});
    };
    std::vector<size_t> order(areas.size());
    for (size_t i = 0; i < order.size(); ++i) order[i] = i;
    std::sort(order.begin(), order.end(), [&](size_t a, size_t b) { return areas[a].all.size() != areas[b].all.size() ? areas[a].all.size() > areas[b].all.size() : a < b; });
    std::vector<uint8_t> named(256, 0);                         // countries whose name stands over land of their own
    for (size_t i : order) {
        const Area& a = areas[i];
        const std::string home = name(a.home), holder = name(a.holder);
        if (home.empty()) continue;
        if (a.holder == a.home) {
            if (std::exchange(named[a.home], uint8_t(1))) continue;
            // One of two halves of a state has no old place for its name: it stands where the land is widest today.
            const bool half = kin::find(home) || std::any_of(j.countries.begin(), j.countries.end(), [&](auto& c) { const kin::Of* k = kin::find(c.name); return k && k->like == home; });
            if (half || kept[a.home] * 100 < total[a.home] * 97) { put(home, "", a.all, 1e9f); continue; }
            for (auto& k : j.countries) if (k.id == a.home) lands.push_back({home, "", k.x, k.y, k.reach});          // as at the start
            for (auto& l : j.before) if (l.name == home && l.under.empty() && l.x == lands.back().x && l.y == lands.back().y) lands.back() = l;
            continue;
        }
        if (a.all.size() < 45) continue;                        // under 3,000 square kilometres
        auto fits = [&](const Row& r) { const int at = g.cellAt(r.x, r.y); return r.home == home && r.holder == holder && day >= r.from && at >= 0 && of[size_t(at)] == int32_t(i); };
        bool told = false;
        for (auto& r : rows) if (fits(r)) {
            // Of an area with several names, each takes the cells nearest to its place.
            std::vector<int32_t> mine;
            for (int32_t c : a.all) {
                const double d = std::hypot(g.mapX(c) - r.x, g.mapY(c) - r.y);
                if (std::none_of(rows.begin(), rows.end(), [&](const Row& o) { return &o != &r && fits(o) && std::hypot(g.mapX(c) - o.x, g.mapY(c) - o.y) < d; })) mine.push_back(c);
            }
            if (!mine.empty()) put(r.name, home, mine, 260000, mine.size() < a.all.size() ? &r : nullptr), told = true;
        }
        // A country that lives on elsewhere has lost ground; one that does not is occupied, and still a country.
        if (!told && kept[a.home] * 100 < total[a.home] * 35) put(home, "occupied by " + (holder == "Soviet Union" ? "the Soviet Union" : holder), a.all, 1e9f);
    }
    return lands;
}
