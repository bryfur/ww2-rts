// Streets of 1939 laid over those of europe.net (data/map/streets_1939.tsv, made by tools/map/streets.py): what is of today goes, what was there comes.
// Each square of europe.net is mended once, when it is read, so everybody who asks for roads gets the same ones.
#include "world.hpp"
#include <algorithm>
#include <cstdio>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <sstream>

namespace map {
namespace {
// Where along a-b (0..1) it crosses the edges of a polygon, sorted.
void cuts(const std::vector<double>& p, double ax, double ay, double bx, double by, std::vector<double>& out) {
    for (size_t i = 0, n = p.size() / 2; i < n; ++i) {
        const double cx = p[2 * i], cy = p[2 * i + 1], ex = p[2 * ((i + 1) % n)] - cx, ey = p[2 * ((i + 1) % n) + 1] - cy, dx = bx - ax, dy = by - ay, m = dx * ey - dy * ex;
        if (std::fabs(m) < 1e-9) continue;
        const double t = ((cx - ax) * ey - (cy - ay) * ex) / m, s = ((cx - ax) * dy - (cy - ay) * dx) / m;
        if (t > 0 && t < 1 && s >= 0 && s < 1) out.push_back(t);
    }
}
constexpr double kSlope = 1500;          // metres over which rails climb to a bridge, 1 in 200
bool within(const std::vector<double>& p, double x, double y) {
    bool in = false;
    for (size_t i = 0, n = p.size() / 2, j = n - 1; i < n; j = i++)
        if ((p[2 * i + 1] > y) != (p[2 * j + 1] > y) && x < (p[2 * j] - p[2 * i]) * (y - p[2 * i + 1]) / (p[2 * j + 1] - p[2 * i + 1]) + p[2 * i]) in = !in;
    return in;
}
// Distance to a line, and the direction it has there.
double beside(const std::vector<double>& p, double x, double y, double& ux, double& uy) {
    double best = 1e18;
    for (size_t i = 0; i + 3 < p.size(); i += 2) {
        const double dx = p[i + 2] - p[i], dy = p[i + 3] - p[i + 1], m = std::hypot(dx, dy) + 1e-9, k = std::clamp(((x - p[i]) * dx + (y - p[i + 1]) * dy) / (m * m), 0.0, 1.0), d = std::hypot(x - p[i] - k * dx, y - p[i + 1] - k * dy);
        if (d < best) best = d, ux = dx / m, uy = dy / m;
    }
    return best;
}
}  // namespace

void World::openStreets(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    const std::string all(std::istreambuf_iterator<char>(f), {});
    if (all.empty()) return;                                    // not in sum(): what is kept beside the map knows no streets, and the table changes more often than the map
    std::istringstream in(all);
    uint32_t id = 0xE0000000u;                                  // europe.net counts from below
    for (std::string l; std::getline(in, l);) {
        std::vector<std::string> c(1);
        for (char k : l) if (k == '\t') c.emplace_back(); else c.back() += k;
        if (l.empty() || l[0] == '#' || c.size() < 7 || c[0] == "kind") continue;
        Mend m;
        m.what = c[0] == "clear" ? Mend::Clear : c[0] == "gone" ? Mend::Gone : c[0] == "bridge" ? Mend::Span : c[0] == "railbridge" ? Mend::Rails : Mend::New;
        m.line.kind = Road, m.line.cls = uint8_t(std::clamp(std::atoi(c[2].c_str()), 0, int(RoadClass::Count) - 1)), m.line.surface = uint8_t(std::clamp(std::atoi(c[3].c_str()), 0, int(Surface::Count) - 1));
        m.line.width = std::strtof(c[4].c_str(), nullptr), m.line.town = uint8_t(std::clamp(std::atoi(c[5].c_str()), 0, 5)), m.line.id = id++;
        m.line.flags = m.what == Mend::Span ? kBridge : m.line.town ? kFrontage : 0;
        for (const char* p = c[6].c_str(); *p;) {
            char* e;
            const double lon = std::strtod(p, &e), lat = std::strtod(e, &e);
            if (e == p) break;
            double x, y;
            project(chart, lon, lat, x, y), m.line.xy.push_back(x), m.line.xy.push_back(y);
            p = *e == ';' ? e + 1 : e;
        }
        if (m.line.size() < (m.what == Mend::Clear ? 3u : 2u)) continue;
        for (size_t i = 0; i < m.line.size(); ++i) m.x0 = std::min(m.x0, m.line.xy[2 * i]), m.x1 = std::max(m.x1, m.line.xy[2 * i]), m.y0 = std::min(m.y0, m.line.xy[2 * i + 1]), m.y1 = std::max(m.y1, m.line.xy[2 * i + 1]);
        if (int y, q; c.size() > 11 && std::sscanf(c[11].c_str(), "%d-%d", &y, &q) == 2) m.line.opened = uint8_t(std::clamp((y - 1933) * 4 + (q - 1) / 3 + 1, 0, 255));
        if (m.what >= Mend::Span) {                             // how many spans, and how high above the sea the deck lies
            const auto& p = m.line.xy;
            const size_t n = p.size();
            m.deck = c.size() > 9 ? std::strtof(c[9].c_str(), nullptr) : 0;
            Landmark k;
            k.name = c[1], k.bridge = true, k.x = (p[0] + p[n - 2]) / 2, k.y = (p[1] + p[n - 1]) / 2, k.length = float(std::hypot(p[n - 2] - p[0], p[n - 1] - p[1]));
            k.height = c.size() > 10 && c[10] == "timber";       // which kind: see World::shape()
            k.spans = c.size() > 8 ? std::atoi(c[8].c_str()) : 0, k.clear = m.deck, k.depth = m.what == Mend::Rails;
            spans_.push_back(std::move(k));
        }
        const double r = m.what == Mend::Gone ? m.line.width : m.what == Mend::Rails ? kSlope : 0;
        m.x0 -= r, m.y0 -= r, m.x1 += r, m.y1 += r;
        mends_.push_back(std::move(m));
    }
}

void World::mend(int level, double X, double Y, Chunk& c) const {
    const double side = tileSize(level);
    const uint8_t least = level >= kNetLevels[0] ? uint8_t(RoadClass::Track) : level >= kNetLevels[1] ? uint8_t(RoadClass::Secondary) : uint8_t(RoadClass::Main);
    bool removed = false;
    std::vector<double> at;
    for (auto& m : mends_) {
        if (m.x1 < X || m.y1 < Y || m.x0 > X + side || m.y0 > Y + side) continue;
        if (m.what == Mend::Clear || m.what == Mend::Gone) {
            std::vector<Line> out;
            for (auto& l : c.lines) {
                bool near = false;
                if (l.kind == Road && (m.what == Mend::Clear || l.cls <= m.line.cls))
                    for (size_t i = 0; i + 1 < l.size() && !near; ++i) near = std::max(l.xy[2 * i], l.xy[2 * i + 2]) >= m.x0 && std::min(l.xy[2 * i], l.xy[2 * i + 2]) <= m.x1 && std::max(l.xy[2 * i + 1], l.xy[2 * i + 3]) >= m.y0 && std::min(l.xy[2 * i + 1], l.xy[2 * i + 3]) <= m.y1;
                if (!near) { out.push_back(std::move(l)); continue; }
                Line now = l;
                now.xy.clear();
                double run = l.start;
                const size_t before = out.size();
                bool cut = false;
                auto close = [&] { if (now.size() > 1) out.push_back(now); now.xy.clear(); };
                for (size_t i = 0; i + 1 < l.size(); ++i) {
                    const double ax = l.xy[2 * i], ay = l.xy[2 * i + 1], bx = l.xy[2 * i + 2], by = l.xy[2 * i + 3], len = std::hypot(bx - ax, by - ay);
                    at.assign(1, 0.0);
                    if (m.what == Mend::Clear) cuts(m.line.xy, ax, ay, bx, by, at), std::sort(at.begin(), at.end());
                    at.push_back(1);
                    for (size_t k = 0; k + 1 < at.size(); ++k) {
                        const double t = (at[k] + at[k + 1]) / 2, mx = ax + (bx - ax) * t, my = ay + (by - ay) * t;
                        bool go;
                        if (m.what == Mend::Clear) go = within(m.line.xy, mx, my);
                        else { double ux = 1, uy = 0; go = beside(m.line.xy, mx, my, ux, uy) <= m.line.width && std::fabs((bx - ax) * ux + (by - ay) * uy) > 0.85 * len; }
                        if (go) { close(), cut = true; continue; }
                        if (now.xy.empty()) now.start = float(run + len * at[k]), now.xy.push_back(ax + (bx - ax) * at[k]), now.xy.push_back(ay + (by - ay) * at[k]);
                        now.xy.push_back(ax + (bx - ax) * at[k + 1]), now.xy.push_back(ay + (by - ay) * at[k + 1]);
                    }
                    run += len;
                }
                close(), removed |= cut;
                // Crumbs of slip roads that ran along a road that is gone.
                if (cut && m.what == Mend::Gone) for (size_t k = out.size(); k-- > before;) {
                    double len = 0;
                    for (size_t i = 0; i + 1 < out[k].size(); ++i) len += std::hypot(out[k].xy[2 * i + 2] - out[k].xy[2 * i], out[k].xy[2 * i + 3] - out[k].xy[2 * i + 1]);
                    if (len < 45) out.erase(out.begin() + ptrdiff_t(k));
                }
            }
            c.lines = std::move(out);
            continue;
        }
        if (m.what == Mend::Rails) {                            // never lower than the deck, and 1 in 200 beyond its ends
            for (auto& l : c.lines) if (l.kind == Rail && !l.z.empty()) {
                std::vector<double> xy;
                std::vector<float> z;
                bool up = false;
                for (size_t i = 0; i < l.size(); ++i) {
                    const size_t j = std::min(i + 1, l.size() - 1);
                    const double ax = l.xy[2 * i], ay = l.xy[2 * i + 1], dx = l.xy[2 * j] - ax, dy = l.xy[2 * j + 1] - ay;
                    const bool near = std::max(ax, ax + dx) >= m.x0 && std::min(ax, ax + dx) <= m.x1 && std::max(ay, ay + dy) >= m.y0 && std::min(ay, ay + dy) <= m.y1;
                    const int n = near ? std::max(1, int(std::hypot(dx, dy) / 30)) : 1;
                    for (int k = 0; k < n; ++k) {
                        const double t = double(k) / n, x = ax + dx * t, y = ay + dy * t;
                        double ux, uy;
                        const double d = beside(m.line.xy, x, y, ux, uy);
                        const float was = l.z[i] + (l.z[j] - l.z[i]) * float(t), least_ = float(m.deck - std::max(0.0, d - 25) / 200);
                        xy.push_back(x), xy.push_back(y), z.push_back(std::max(was, least_)), up |= least_ > was;
                    }
                }
                if (up) l.xy = std::move(xy), l.z = std::move(z);
            }
            continue;
        }
        if (m.line.cls > least) continue;
        // Cut to the square, like all lines.
        Line now = m.line;
        now.xy.clear();
        double run = 0;
        auto close = [&] { if (now.size() > 1) c.lines.push_back(now); now.xy.clear(); };
        for (size_t i = 0; i + 1 < m.line.size(); ++i) {
            const double ax = m.line.xy[2 * i], ay = m.line.xy[2 * i + 1], dx = m.line.xy[2 * i + 2] - ax, dy = m.line.xy[2 * i + 3] - ay, len = std::hypot(dx, dy);
            double from = 0, to = 1;
            for (auto [p, q] : {std::pair{-dx, ax - X}, {dx, X + side - ax}, {-dy, ay - Y}, {dy, Y + side - ay}}) {
                if (p == 0) { if (q < 0) from = 2; continue; }
                (p < 0 ? from : to) = p < 0 ? std::max(from, q / p) : std::min(to, q / p);
            }
            if (from < to) {
                if (now.xy.empty()) now.start = float(run + len * from), now.xy.push_back(ax + dx * from), now.xy.push_back(ay + dy * from);
                now.xy.push_back(ax + dx * to), now.xy.push_back(ay + dy * to);
            }
            if (from >= to || to < 1) close();
            run += len;
        }
        close();
        const size_t n = m.line.xy.size();
        const double mx = (m.line.xy[0] + m.line.xy[n - 2]) / 2, my = (m.line.xy[1] + m.line.xy[n - 1]) / 2, dx = m.line.xy[n - 2] - m.line.xy[0], dy = m.line.xy[n - 1] - m.line.xy[1];
        if (m.what == Mend::Span && mx >= X && my >= Y && mx < X + side && my < Y + side)
            c.crossings.push_back({mx, my, CrossingKind::RoadBridge, m.line.cls, float(std::hypot(dx, dy)), m.line.width, float(std::atan2(dy, dx)), m.line.opened});
    }
    // Crossings whose road is gone.
    if (removed) std::erase_if(c.crossings, [&](const Crossing& o) {
        if (o.kind == CrossingKind::RailBridge) return false;
        bool in = false;
        for (auto& m : mends_) in |= m.what <= Mend::Gone && o.x >= m.x0 && o.x <= m.x1 && o.y >= m.y0 && o.y <= m.y1;
        if (!in) return false;
        double ux, uy;
        for (auto& l : c.lines) if (l.kind == Road && beside(l.xy, o.x, o.y, ux, uy) < 12) return false;
        return true;
    });
}

}  // namespace map
