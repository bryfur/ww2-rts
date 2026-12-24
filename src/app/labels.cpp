#include "labels.hpp"
#include "campaign/campaign.hpp"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <fstream>
#include <utility>

namespace {
uint32_t fade(uint32_t c, float a) { return (c & 0xffffff) | uint32_t(float(c >> 24) * a) << 24; }
std::string capitals(const std::string& s) {                    // country names are plain ASCII
    std::string o = s;
    for (char& c : o) if (c >= 'a' && c <= 'z') c = char(c - 32);
    return o;
}
// How far away (metres) a place of each rank is still named. Small ranks are great cities.
float farthest(const map::Place& p) {
    static const float far[14] = {5.5e6f, 3.6e6f, 2.8e6f, 1.9e6f, 1.35e6f, 1.0e6f, 7.6e5f, 5.8e5f, 4.4e5f, 3.0e5f, 1.7e5f, 1.0e5f, 6.0e4f, 3.0e4f};
    return p.capital ? 6.5e6f : far[std::min<int>(p.rank, 13)];
}
}  // namespace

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
    auto project = [&](double x, double y, float& sx, float& sy) {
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
            reach = std::max(reach, cam.pick(a, b, aspect, x, y) ? std::hypot(x - cam.x, y - cam.y) : cam.dist * 8);
    }
    static std::vector<uint32_t> next;
    next.clear();
    int shown = 0;
    auto consider = [&](uint32_t i) {
        auto& p = world_->places[i];
        float far = farthest(p), sx = 0, sy = 0, want = 0, d = 0;
        bool close = std::fabs(p.x - cam.x) < reach && std::fabs(p.y - cam.y) < reach;
        if (close && (d = project(p.x, p.y, sx, sy)) > 0) {
            Text::Style st;
            int grade = p.capital || p.rank <= 2 ? 3 : p.rank <= 6 ? 2 : p.rank <= 10 ? 1 : 0;
            st.size = (grade == 3 ? 17.0f : grade == 2 ? 15.0f : grade == 1 ? 14.0f : 13.0f) * scale;
            float r = (grade == 3 ? 4.6f : grade == 2 ? 3.8f : 3.0f) * scale, tw = text.width(p.name, st);
            if (d < far && shown < 260 && towns) {
                Rect box{sx - r - 3, sy - st.size * 0.8f, sx + r + 5 + tw + 4, sy + st.size * 0.6f, p.people >= 500000};
                if (take(box)) want = 1, ++shown;
            }
            float& a = place_[i];
            a += std::clamp(want - a, -step, step);
            if (a > 0.01f) {
                text.disc(sx, sy, r, fade(p.capital ? 0xff2222b0u : 0xff201c1au, a), fade(night ? 0xc0ccd8dcu : 0xe0f0f4f6u, a));
                st.colour = fade(night ? 0xffd2dee2u : 0xff16120fu, a), st.halo = fade(night ? 0xd0141210u : 0xc8ecf2f5u, a);
                text.add(sx + r + 4 * scale, sy + st.size * 0.36f, p.name, st);
            }
        } else place_[i] = 0;
        if (place_[i] > 0) next.push_back(i);
    };
    // First the great cities, then the countries, then everything important enough for this height.
    uint32_t end = 0, great = 0;
    for (; end < world_->places.size(); ++end)
        if (farthest(world_->places[end]) < cam.dist * 0.25) break;
    while (great < end && (world_->places[great].capital || world_->places[great].rank == 0)) ++great;
    for (uint32_t i = 0; i < great; ++i) consider(i);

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
    for (auto& c : lands_) country(c, false);
    for (auto& c : fading_) country(c, true);                   // names the war has done away with
    std::erase_if(fading_, [](const Land& c) { return c.shown <= 0; });

    for (uint32_t i = great; i < end; ++i) consider(i);
    for (uint32_t i : live_) if (i >= end) consider(i);         // still fading out
    live_ = next;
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
            if (kept[a.home] * 100 < total[a.home] * 97) { put(home, "", a.all, 1e9f); continue; }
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
