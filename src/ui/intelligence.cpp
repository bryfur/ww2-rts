// "Intelligence": what we know of each country, how old it is, and where the gaps are; and what one can do about them: an agent, photographs, patrols and raids, an attaché who travels, a cipher and how freely
// it is used, a deception. The rules are src/campaign/belief.cpp and service.cpp (docs/intelligence.md). Nothing here may read a foreign division beyond what its card says; whether a card lies stands nowhere.
#include "economy.hpp"
#include "sound/cue.hpp"
#include "states/phrase.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace campaign;
namespace {
std::string upper(std::string s) { return phrase::big(std::move(s)); }
std::string day(int hour) { const std::string d = dateOf(hour / 24); return d.substr(0, d.rfind(' ')); }          // "26 August"
int fives(int n) { return n < 12 ? n : (n + 2) / 5 * 5; }       // of the enemy's divisions nobody knows more
std::string count(int n) { static const char* const w[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"}; return n >= 0 && n <= 12 ? w[n] : std::to_string(n); }
std::string few(int n) { return count(n) + (n == 1 ? " division" : " divisions"); }
std::string share(int thousandths) {                            // of the messages
    return thousandths >= 700 ? "three messages in four" : thousandths >= 580 ? "two messages in three" : thousandths >= 420 ? "every second message" : thousandths >= 290 ? "one message in three" : thousandths >= 210 ? "one message in four" : thousandths >= 130 ? "one message in six" : thousandths >= 70 ? "one message in ten" : "a message now and then";
}
std::string beside(const Campaign& c, int cell) { const std::string t = c.place(cell); return t.find(' ') == t.npos ? "near " + t : t; }          // "north of Radom" is a place already
constexpr uint32_t kHis = rgb(0xb4362a), kOurs = rgb(0x1d4aa6);
constexpr int kDays = 24;
}  // namespace

// Whom the page is about: those we fight, those we have reason to fear, and the other neighbours, in this order.
std::vector<uint8_t> Ui::intelCountries(const app::Game& g) const {
    const Campaign& c = *g.war;
    std::vector<std::pair<int, uint8_t>> l;
    const int me = c.cabinets ? c.cabinets.power[g.nation] : -1;
    for (int i = 1; i < c.here(); ++i) if (const auto n = uint8_t(i); n != g.nation && !c.nations[n].name.empty() && !c.nations[n].fallen && !c.friends(g.nation, n) && c.reckoned(g.nation, n).divisions >= 10) {
        const int p = c.cabinets ? c.cabinets.power[n] : -1;
        const int v = (c.enemies(g.nation, n) ? 1 << 20 : 0) + (me >= 0 && p >= 0 ? c.cabinets.states.alarm(me, p) * 20 : 0) + c.reckoned(g.nation, n).divisions;
        l.push_back({-v, n});
    }
    std::sort(l.begin(), l.end());
    std::vector<uint8_t> out;
    for (auto& [v, n] : l) if (out.size() < 9) out.push_back(n);
    return out;
}

// The gap that matters most, and one thing to do about it: an army nobody has seen for longest and that weighs most, of those we fight, or of the one we fear most once it has mobilised; else whoever we fear most and
// know least of. Out of the cards and nothing else.
Ui::Gap Ui::intelGap(const app::Game& g) const {
    Gap best;
    const Campaign& c = *g.war;
    const uint8_t me = g.nation;
    if (me >= c.known.size() || c.known[me].size() != c.units.size()) return best;
    const auto all = c.sightings(me);
    auto countries = intelCountries(g);
    // Not of him who is bound to us: what Italy most needed to know in September 1939 was where the German 1st Army lay.
    if (const int us = c.cabinets && !c.war(me) ? c.cabinets.power[me] : -1; us >= 0) std::erase_if(countries, [&](uint8_t n) { const int him = c.cabinets.power[n]; return him >= 0 && (c.cabinets.states.pledged(us, him, -1) >= 12 || c.cabinets.states.pledged(him, us, -1) >= 12); });
    auto act = [&](uint8_t n, int cell) {                       // what can be done today, the likeliest first
        if (c.enemies(me, n)) {
            // Where the most must be that nobody has seen, as near to us as our aircraft fly.
            const int at = cell >= 0 && c.mayPhotograph(me, cell) ? cell : c.unseen(me, n);
            for (auto& f : c.flights) if (f.by == me && f.done < 0 && f.ordered && c.owner[size_t(f.cell)] == n) { best.text += " An aircraft is to look " + beside(c, f.cell) + ".", best.what = Gap::Nothing, best.answer.clear(); return; }
            if (at >= 0 && c.mayPhotograph(me, at)) {
                const std::string t = c.place(at);              // "north of Trier" is no thing to photograph
                best.what = Gap::Photograph, best.cell = at, best.answer = (t.find(' ') == t.npos || !std::islower(static_cast<unsigned char>(t[0])) ? "Photograph " : "Photograph the land ") + t;
                return;
            }
        } else if (c.maySendEnvoy(me, n)) { best.what = Gap::Envoy, best.answer = "Send our attaché travelling"; return; }
        if (c.mayPlant(me, n)) { best.what = Gap::Plant, best.answer = "Send an agent to " + c.city(n); return; }
        best.what = Gap::Nothing, best.answer.clear();
    };
    double most = 0;
    struct Army { int divisions = 0, hour = -1, last = -1; double near = 1e18; bool peace = true; };
    std::map<int, Army> armies;
    std::vector<int> ours;
    for (auto& u : c.units) if (c.friends(me, u.nation) && u.inField()) if (std::none_of(ours.begin(), ours.end(), [&](int k) { return c.ground->apart(k, u.cell) < 12; })) ours.push_back(u.cell);
    for (auto& k : all) if (!c.nations[k.nation].fallen && (c.enemies(me, k.nation) || (!c.war(me) && !countries.empty() && k.nation == countries[0] && (c.war(k.nation) || c.called(k.nation) >= 0))) && !k.name.empty() && !k.brigade) {
        int h = k.hq;
        while (h >= 0 && c.hqs[size_t(h)].level < 2) h = c.hqs[size_t(h)].parent;
        if (h < 0 || c.hqs[size_t(h)].level != 2) continue;
        Army& a = armies[h];
        ++a.divisions, a.peace &= k.peacetime;
        if (k.hour > a.hour) a.hour = k.hour, a.last = k.cell;
        for (int o : ours) a.near = std::min(a.near, c.ground->metres(o, k.cell));
    }
    for (auto& [h, a] : armies) if (a.divisions >= 2 && (a.peace || c.hour - a.hour >= 4 * kDays)) {
        const double v = a.divisions * (a.peace ? 14 : std::min(30, (c.hour - a.hour) / kDays)) / (1 + a.near / 400e3);
        if (v <= most) continue;
        const Hq& q = c.hqs[size_t(h)];
        if (!a.peace && a.near > 700e3 && c.enemies(me, q.nation)) continue;       // Berlin does not lie awake over the garrison of Tunis
        most = v, best.of = q.nation, best.cell = a.last;
        const std::string whose = people(c.nations[best.of].name) + " ";
        best.text = "Nobody has seen the " + (q.name.starts_with(whose) ? "" : whose) + q.name + " since " + (a.peace ? "it left its barracks." : day(a.hour) + ", " + beside(c, a.last) + ".");
    }
    if (best.of) { act(best.of, best.cell); return best; }
    // Most of an army of which we do not know where it lies.
    const int us = c.cabinets ? c.cabinets.power[me] : -1;
    for (uint8_t n : countries) {
        const auto& e = c.reckoned(me, n);
        int placed = 0;
        for (auto& k : all) placed += k.nation == n && !k.brigade && (k.peacetime || c.hour - k.hour < 30 * kDays);
        const int lack = e.divisions / 10 - placed, him = c.cabinets ? c.cabinets.power[n] : -1;
        const double v = lack * (c.enemies(me, n) ? 8 : c.war(me) ? 0.3 : us >= 0 && him >= 0 ? std::clamp(c.cabinets.states.alarm(us, him) / 200.0, 0.1, 3.0) : 0.3);
        if (lack < 4 || v <= most) continue;
        most = v, best.of = n;
        best.text = "We do not know where " + std::string(lack * 3 > e.divisions / 10 ? "about " + std::to_string(fives(lack)) + " of the " + std::to_string(fives(e.divisions / 10)) : "some " + std::to_string(fives(lack))) + " " + people(c.nations[n].name) + " divisions are.";
    }
    best.cell = -1;
    if (best.of) act(best.of, -1);
    return best;
}
void Ui::intelDo(app::Game& g, const Gap& k) {
    Campaign& c = *g.war;
    std::string why;
    bool ok = false;
    switch (k.what) {
    case Gap::Photograph: ok = c.orderPhotograph(g.nation, k.cell, &why); break;
    case Gap::Plant: ok = c.plant(g.nation, k.of, -1, &why); break;
    case Gap::Envoy: ok = c.sendEnvoy(g.nation, k.of, &why); break;
    default: return;
    }
    intel_.said = ok ? "" : why, intel_.at = intel_.gapAt = -1;
    sound::play(ok ? sound::Cue::Stamp : sound::Cue::Slide);
    if (ok) ++did_["intelligence"];
    g.report("intelligence: " + (ok ? k.answer : why));
}

void Ui::intelOpen(app::Game& g, int nation) {
    if (!g.war || !g.front || !begun_ || (modal() && !intel_.open)) return;
    if (intel_.open) { intel_.open = false, sound::play(sound::Cue::Slide); return; }
    const auto all = intelCountries(g);
    intel_.open = true, intel_.picks = Pointing::None, intel_.at = intel_.gapAt = -1, intel_.said.clear();
    if (nation > 0) intel_.of = uint8_t(nation); else if (std::find(all.begin(), all.end(), intel_.of) == all.end()) { const Gap k = intelGap(g); intel_.of = k.of ? k.of : all.empty() ? uint8_t(0) : all[0]; }
    g.paused = true, sound::play(sound::Cue::Paper), g.report("intelligence");
}
bool Ui::intelKey(int k, app::Game& g) {
    if (intel_.picks != Pointing::None && k == SDLK_ESCAPE) { intel_.picks = Pointing::None; return true; }
    if (k == SDLK_RETURN || k == SDLK_ESCAPE || k == SDLK_F9) { intel_.open = false, sound::play(sound::Cue::Slide); return true; }
    if (k == SDLK_UP || k == SDLK_DOWN || k == SDLK_TAB) {
        const auto all = intelCountries(g);
        if (all.empty()) return true;
        size_t at = size_t(std::find(all.begin(), all.end(), intel_.of) - all.begin());
        at = (at + (k == SDLK_UP ? all.size() - 1 : 1)) % all.size(), intel_.of = all[at], intel_.at = -1, intel_.picks = Pointing::None, sound::play(sound::Cue::Paper);
        return true;
    }
    return k != SDLK_F11 && k != SDLK_SPACE;
}

// The country as our map room has it: land in pale tints, a sign for each division we have placed, the paler the older, and a hatched ring where there must be some that nobody has found.
void Ui::intelMap(Paint& p, app::Game& g, Rect b) {
    Campaign& c = *g.war;
    const Ground& q = *c.ground;
    const float s = p.s, l = std::max(1.0f, s);
    const uint8_t of = intel_.of, me = g.nation;
    if (intel_.at != c.hour || intel_.drawn != of) {
        intel_.at = c.hour, intel_.drawn = of, intel_.seen_ = c.believed(me, false), intel_.cards = c.sightings(me);
        std::erase_if(intel_.seen_, [&](auto& k) { return k.nation != of; }), std::erase_if(intel_.cards, [&](auto& k) { return k.nation != of; });
        // Where a company that goes over tonight would have the best chances: a dozen places before our own men, by what we know.
        intel_.raid = {};
        if (c.calms && c.enemies(me, of)) {
            std::vector<int> asked;
            for (size_t i = 0; i < c.units.size() && asked.size() < 12; i += 3) if (const Unit& u = c.units[i]; u.nation == me && u.inField() && c.faced(u) && std::none_of(asked.begin(), asked.end(), [&](int k) { return q.apart(k, u.cell) < 5; })) {
                asked.push_back(u.cell);
                if (const auto v = c.considerForay(u.cell, false); v && v.odds > intel_.raid.odds && c.owner[size_t(v.cell)] == of) intel_.raid = v;
            }
        }
        int x0 = q.w, y0 = q.h, x1 = 0, y1 = 0;
        for (int k : q.landCells) if (c.owner[size_t(k)] == of || c.law[size_t(k)] == of) x0 = std::min(x0, q.x(k)), x1 = std::max(x1, q.x(k)), y0 = std::min(y0, q.y(k)), y1 = std::max(y1, q.y(k));
        for (auto& k : intel_.cards) if (c.enemies(me, of) || q.apart(k.cell, c.seat(of) >= 0 ? c.seat(of) : k.cell) < 200) x0 = std::min(x0, q.x(k.cell)), x1 = std::max(x1, q.x(k.cell)), y0 = std::min(y0, q.y(k.cell)), y1 = std::max(y1, q.y(k.cell));
        const int pad = 8 + (x1 - x0 + y1 - y0) / 30;
        intel_.x0 = std::max(0, x0 - pad), intel_.y0 = std::max(0, y0 - pad), intel_.x1 = std::min(q.w - 1, x1 + pad), intel_.y1 = std::min(q.h - 1, y1 + pad);
    }
    p.t.box(b.x0, b.y0, b.x1, b.y1, rgb(0xdfe3dc)), p.t.frame(b.x0, b.y0, b.x1, b.y1, l, alpha(kInk, 0.5f));
    const float bw = b.x1 - b.x0 - 8 * s, bh = b.y1 - b.y0 - 8 * s;
    float k = std::min(bw / float(intel_.x1 - intel_.x0 + 1), bh / float(intel_.y1 - intel_.y0 + 1));             // pixels of a square
    // As much as the frame holds, round the middle of it.
    const float cx = float(intel_.x0 + intel_.x1 + 1) / 2, cy = float(intel_.y0 + intel_.y1 + 1) / 2;
    const int x0 = std::max(0, int(cx - bw / k / 2)), x1 = std::min(q.w - 1, int(cx + bw / k / 2)), y0 = std::max(0, int(cy - bh / k / 2)), y1 = std::min(q.h - 1, int(cy + bh / k / 2));
    const float ox = (b.x0 + b.x1) / 2 - cx * k, oy = (b.y0 + b.y1) / 2 + cy * k;
    auto px = [&](double x) { return ox + float(x) * k; };
    auto py = [&](double y) { return oy - float(y) * k; };
    const int step = std::max(1, int(std::ceil(2.2f * s / k)));
    auto kind = [&](int x, int y) -> uint32_t { const int n = y * q.w + x; if (!q.land[size_t(n)]) return 0; const uint8_t o = c.owner[size_t(n)]; return o == of ? 1 : c.friends(me, o) ? 2 : c.friends(of, o) ? 3 : 4; };
    static const uint32_t tint[] = {0, rgb(0xecd3bd), rgb(0xcdd8e4), rgb(0xecdcc8), rgb(0xefe7d2)};
    for (int y = y0; y <= y1; y += step) for (int x = x0; x <= x1;) {
        const uint32_t w = kind(x, y);
        int e = x + step;
        while (e <= x1 && kind(e, y) == w) e += step;
        if (w) p.t.box(px(x), py(y + step), px(std::min(e, x1 + 1)), py(y), tint[w]);
        x = e;
    }
    // Borders and coasts.
    for (int y = y0; y <= y1; y += step) for (int x = x0; x <= x1; x += step) {
        const int n = y * q.w + x;
        const uint8_t a = q.land[size_t(n)] ? c.owner[size_t(n)] : 0;
        if (x + step <= x1) if (const int m = n + step; (q.land[size_t(m)] ? c.owner[size_t(m)] : 0) != a) p.t.box(px(x + step) - l / 2, py(y + step), px(x + step) + l / 2, py(y), alpha(kInk, a && q.land[size_t(m)] ? 0.55f : 0.28f));
        if (y + step <= y1) if (const int m = n + step * q.w; (q.land[size_t(m)] ? c.owner[size_t(m)] : 0) != a) p.t.box(px(x), py(y + step) - l / 2, px(x + step), py(y + step) + l / 2, alpha(kInk, a && q.land[size_t(m)] ? 0.55f : 0.28f));
    }
    auto inside = [&](int cell) { return q.x(cell) >= x0 && q.x(cell) <= x1 && q.y(cell) >= y0 && q.y(cell) <= y1; };
    // Those that must be somewhere: rings with a number.
    struct Blob { double x = 0, y = 0, size = 0; };
    std::vector<Blob> blobs;
    const double wide = std::max(6.0, 30.0 * double(s / k));
    for (auto& u : intel_.seen_) if (u.unit < 0 && inside(u.cell)) {
        const double x = q.x(u.cell), y = q.y(u.cell);
        Blob* near = nullptr;
        for (auto& o : blobs) if (std::hypot(o.x / o.size - x, o.y / o.size - y) < wide && (!near || o.size > near->size)) near = &o;
        if (!near) blobs.push_back({}), near = &blobs.back();
        near->x += x * u.size, near->y += y * u.size, near->size += u.size;
    }
    std::vector<Rect> rings;                                    // x0, y0: the middle; x1: the radius
    for (auto& o : blobs) if (o.size >= 7) {
        const float x = px(o.x / o.size + 0.5), y = py(o.y / o.size + 0.5), r = std::clamp(6.5f + 2.6f * std::sqrt(float(o.size) / 10), 8.0f, 20.0f) * s;
        for (int i = 0; i < 18; i += 2) { const float a = float(i) * 0.349f, e = a + 0.349f; p.t.line(x + r * std::cos(a), y + r * std::sin(a), x + r * std::cos(e), y + r * std::sin(e), 1.3f * s, alpha(kInk, 0.75f)); }
        p.t.disc(x, y, r - s, alpha(kInk, 0.09f), 0), rings.push_back({x, y, r, r});
        p.sign(x, y + 4.2f * s, say("%d?", std::max(1, int(std::lround(o.size / 10)))), 12, alpha(kInk, 0.85f), Centre);
    }
    // Towns to go by.
    std::vector<const City*> towns;
    for (auto& t : q.cities) if (inside(t.cell) && (t.capital || t.people >= 200)) towns.push_back(&t);
    std::sort(towns.begin(), towns.end(), [](auto* a, auto* o) { return a->people * (a->capital ? 6 : 1) > o->people * (o->capital ? 6 : 1); });
    std::vector<Rect> taken;
    for (auto* t : towns) {
        const float x = px(q.x(t->cell) + 0.5), y = py(q.y(t->cell) + 0.5), tw = p.t.width(t->name, {10.5f * s, 0, 0, 0.012f, Text::Sign});
        float aside = 0;                                        // past the ring that lies on it
        for (auto& o : rings) if (std::hypot(o.x0 - x, o.y0 - y) < o.x1) aside = std::max(aside, o.x0 + o.x1 - x);
        const Rect r{x + aside + 3 * s, y - 9 * s, x + aside + 6 * s + tw, y + 3 * s};
        if (r.x1 > b.x1 - 3 * s || r.y0 < b.y0 + 2 * s || std::any_of(taken.begin(), taken.end(), [&](auto& o) { return r.x0 < o.x1 && r.x1 > o.x0 - 6 * s && r.y0 < o.y1 && r.y1 > o.y0; }) || taken.size() >= 12) continue;
        taken.push_back(r), p.t.disc(x, y, 1.6f * s, alpha(kInk, 0.7f), 0), p.sign(x + aside + 5 * s, y + 1.5f * s, t->name, 10.5f, alpha(kInk, 0.62f));
    }
    // What we have placed: a small sign each, those of one square side by side.
    std::map<int, int> at_;
    const float w = std::clamp(6.0f * s, 5.0f, 9.0f * s), h = w * 0.68f;
    for (auto& u : intel_.cards) if (inside(u.cell)) {
        const int n = at_[(q.y(u.cell) / 2) * q.w + q.x(u.cell) / 2]++;
        const float x = px(q.x(u.cell) + 0.5) + float(n % 3) * (w + 1.5f * s) - (w + 1.5f * s), y = py(q.y(u.cell) + 0.5) - float(n / 3) * (h + 1.5f * s);
        const int days = u.peacetime && !c.war(of) ? 0 : (c.hour - u.hour) / kDays;
        const float a = days <= 2 ? 1.0f : days <= 7 ? 0.72f : days <= 21 ? 0.45f : 0.25f;
        if (days <= 2 && !u.peacetime) p.t.box(x - w / 2, y - h / 2, x + w / 2, y + h / 2, alpha(kHis, 0.85f)); else p.t.box(x - w / 2, y - h / 2, x + w / 2, y + h / 2, alpha(kPaper, 0.8f));
        p.t.frame(x - w / 2, y - h / 2, x + w / 2, y + h / 2, std::max(1.0f, 1.1f * s), alpha(kHis, a));
    }
    for (auto& a : c.agents) if (a.by == me && a.of == of && !a.known && a.state != Agent::Home && inside(a.cell)) {
        const float x = px(q.x(a.cell) + 0.5), y = py(q.y(a.cell) + 0.5);
        p.t.disc(x, y, 5 * s, kOurs, kPaper);
        if (a.state == Agent::Coming) p.t.disc(x, y, 3 * s, kPaper, 0);
        p.sign(x, y - 8 * s, c.cover(a.name), 11.5f, kOurs, Centre, kHalo);
    }
    for (auto& f : c.flights) if (f.by == me && f.done < 0 && inside(f.cell)) { const float x = px(q.x(f.cell) + 0.5), y = py(q.y(f.cell) + 0.5), r = std::max(6 * s, 4.5f * k); p.t.frame(x - r, y - r, x + r, y + r, 1.5f * s, kOurs); }
    for (auto& r : c.ruses) if (r.by == me && r.on == of && r.seen < 0 && c.hour < r.until && inside(r.cell)) { const float x = px(q.x(r.cell) + 0.5), y = py(q.y(r.cell) + 0.5); p.t.line(x - 6 * s, y + 4 * s, x, y - 6 * s, 1.6f * s, kOurs), p.t.line(x, y - 6 * s, x + 6 * s, y + 4 * s, 1.6f * s, kOurs), p.t.line(x - 6 * s, y + 4 * s, x + 6 * s, y + 4 * s, 1.6f * s, kOurs); }
    if (intel_.picks != Pointing::None && b.has(mx_, my_)) {       // he is choosing a place
        const int x = int((mx_ - ox) / k), y = int((oy - my_) / k), cell = x >= 0 && y >= 0 && x < q.w && y < q.h ? y * q.w + x : -1;
        const bool photo = intel_.picks == Pointing::Photograph;
        std::string why;
        const bool ok = cell >= 0 && (photo ? c.mayPhotograph(me, cell, &why) : c.mayDeceive(me, of, cell, &why));
        const float r = std::max(7 * s, (photo ? 4.5f : 3.0f) * k);
        p.t.frame(mx_ - r, my_ - r, mx_ + r, my_ + r, 1.6f * s, ok ? kOurs : alpha(kInk, 0.4f));
        const std::string t = ok ? c.place(cell) : cell < 0 || !q.land[size_t(cell)] ? "" : why;
        if (!t.empty()) { const float tw = p.t.width(t, {13 * s, 0, 0, 0.012f, Text::Sign}), tx = std::clamp(mx_, b.x0 + tw / 2 + 8 * s, b.x1 - tw / 2 - 8 * s); p.t.box(tx - tw / 2 - 5 * s, my_ + r + 4 * s, tx + tw / 2 + 5 * s, my_ + r + 21 * s, alpha(kPaper, 0.93f)), p.sign(tx, my_ + r + 16.5f * s, t, 13, ok ? kInk : kRed, Centre); }
        hots_.push_back({b, [this, &g, cell, ok, photo, of] {
            if (!ok) { sound::play(sound::Cue::Slide); return; }
            Campaign& w = *g.war;
            std::string why_;
            const bool done = photo ? w.orderPhotograph(g.nation, cell, &why_) : w.deceive(g.nation, of, cell, intel_.picks == Pointing::Rumour ? Ruse::Rumour : Ruse::Camp, 8, -1, &why_);
            intel_.said = done ? "" : why_, intel_.gapAt = -1, intel_.picks = Pointing::None, sound::play(done ? sound::Cue::Stamp : sound::Cue::Slide);
            g.report(std::string("intelligence: ") + (done ? (photo ? "photograph " : "deceive ") + w.place(cell) : why_));
        }, {}, "intel:map"});
    }
}

void Ui::intelSheet(Paint& p, app::Game& g) {
    Campaign& c = *g.war;
    const uint8_t me = g.nation;
    const float s = p.s, l = std::max(1.0f, s), w = std::min(1256 * s, p.v.w - 24 * s), h = std::min(700 * s, p.v.h - 68 * s), x0 = std::floor(p.v.w / 2 - w / 2), y0 = 60 * s;         // under the buttons, as the menus of the economy
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 60));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    hudBar(p, g);
    const Laid laid = lay(p, 53);
    p.sheet({x0, y0, x0 + w, y0 + h}, 53);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    const float x = x0 + 34 * s, e = x0 + w - 34 * s;
    const Bureau& our = c.bureau(me);
    p.title(x, y0 + 40 * s, "Intelligence", 32), p.emblem(x + p.headWidth("Intelligence", 32) + 24 * s, y0 + 29 * s, 12 * s, c.nations[me].name);
    p.sign(x + p.headWidth("Intelligence", 32) + 46 * s, y0 + 35 * s, upper(our.name), 14.5f, kFaint), p.sign(e - 98 * s, y0 + 34 * s, calendar::words(c.hour / 24), 14.5f, kFaint, Right);
    auto shut = [this] { intel_.open = false, sound::play(sound::Cue::Slide); };
    button(p, {e - 84 * s, y0 + 16 * s, e, y0 + 41 * s}, "Close", 0, false, shut, kInk, "intel:away");
    p.t.box(x, y0 + 50 * s, e, y0 + 50 * s + l, alpha(kInk, 0.7f));
    const float top = y0 + 60 * s;
    const auto all = intelCountries(g);
    if (all.empty()) { p.sign(x, top + 28 * s, "Everybody we need to know about tells us himself.", 16); return; }
    if (!intel_.of || std::find(all.begin(), all.end(), intel_.of) == all.end()) intel_.of = all[0], intel_.at = -1;

    // ---- The gap that matters, and one thing to do about it
    if (intel_.gapAt != c.hour) intel_.gap = intelGap(g), intel_.gapAt = c.hour;
    const Gap gap = intel_.gap;
    p.sign(x, top + 11 * s, "What we most need to know", 12, kFaint);
    const float bw_ = gap.answer.empty() ? 0 : std::min(300 * s, p.t.width(gap.answer, {13 * s, 0, 0, 0.012f, Text::Sign}) + 28 * s);
    p.sign(x, top + 33 * s, fits(p, gap.of ? gap.text : "There is no great gap in what we know today.", 18, e - x - bw_ - 20 * s), 18, gap.of ? kRed : kInk);
    if (gap.of && bw_ > 0) button(p, {e - bw_, top + 11 * s, e, top + 36 * s}, gap.answer.c_str(), 0, false, [this, &g, gap] { intelDo(g, gap); }, kRed, "intel:gap");
    p.t.box(x, top + 46 * s, e, top + 46 * s + l, alpha(kRule, 0.9f));

    // ---- The countries
    const float y1 = y0 + h - 18 * s, ty = top + 58 * s, lw = 206 * s;
    const auto cards = c.sightings(me);
    float y = ty;
    for (uint8_t n : all) {
        const Rect r{x - 8 * s, y, x + lw, y + 50 * s};
        const bool on = n == intel_.of;
        if (on) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash); else if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.09f));
        const uint32_t ink = on ? kBlue : kInk, pale = kFaint;
        p.emblem(r.x0 + 20 * s, r.y0 + 25 * s, 13 * s, c.nations[n].name);
        p.sign(r.x0 + 42 * s, r.y0 + 17 * s, fits(p, c.nations[n].name, 15, lw - 50 * s), 15, ink);
        const int whole = std::max(1, c.reckoned(me, n).divisions / 10);
        int placed = 0, week = 0;
        for (auto& k : cards) if (k.nation == n && !k.brigade) { const bool file = k.peacetime && !c.war(n); placed += file || c.hour - k.hour < 30 * kDays, week += file || c.hour - k.hour < 7 * kDays; }
        p.sign(r.x0 + 42 * s, r.y0 + 31 * s, "about " + few(fives(whole)), 12, pale);
        const Rect bar{r.x0 + 42 * s, r.y0 + 38 * s, r.x1 - 10 * s, r.y0 + 43 * s};
        const float full = bar.x1 - bar.x0;
        p.t.box(bar.x0, bar.y0, bar.x1, bar.y1, alpha(kInk, 0.12f)), p.t.box(bar.x0, bar.y0, bar.x0 + full * std::min(1.0f, float(placed) / float(whole)), bar.y1, alpha(kInk, 0.35f)), p.t.box(bar.x0, bar.y0, bar.x0 + full * std::min(1.0f, float(week) / float(whole)), bar.y1, alpha(kInk, 0.7f));
        if (over(r)) hint_ = say("Placed: %d of about %d; seen in the last week: %d", placed, fives(whole), week);
        hots_.push_back({r, [this, n] { intel_.of = n, intel_.at = -1, intel_.picks = Pointing::None, intel_.said.clear(), sound::play(sound::Cue::Paper); }, {}, "intel:" + c.nations[n].name});
        y += 52 * s;
        if (y + 50 * s > y1) break;
    }

    // ---- The map room
    const uint8_t of = intel_.of;
    const float mx0 = x + lw + 16 * s, mx1 = e - 396 * s;
    const Rect map{mx0, ty, mx1, y1 - 22 * s};
    intelMap(p, g, map);
    float kx = mx0;
    const float ky = y1 - 6 * s;
    auto mark = [&](auto draw, const std::string& t) { draw(kx + 5 * s, ky - 4 * s), kx += 14 * s, p.sign(kx, ky, t, 11.5f, kFaint), kx += p.t.width(t, {11.5f * s, 0, 0, 0.012f, Text::Sign}) + 13 * s; };
    mark([&](float a, float b) { p.t.box(a - 4 * s, b - 3 * s, a + 4 * s, b + 3 * s, alpha(kHis, 0.85f)); }, "seen these days");
    mark([&](float a, float b) { p.t.frame(a - 4 * s, b - 3 * s, a + 4 * s, b + 3 * s, 1.1f * s, alpha(kHis, 0.5f)); }, "older");
    mark([&](float a, float b) { p.t.disc(a, b, 5 * s, alpha(kInk, 0.25f), 0); }, "must be here");
    mark([&](float a, float b) { p.t.disc(a, b, 4 * s, kOurs, 0); }, "our agents");

    // ---- What we know of it, and who tells us
    const float rx = mx1 + 18 * s, rw = e - rx;
    const auto& est = c.reckoned(me, of);
    const int whole = std::max(1, est.divisions / 10);
    int placed = 0, week = 0, named = 0, old = 0;
    for (auto& k : intel_.cards) if (!k.brigade) { const bool file = k.peacetime && !c.war(of); placed += file || c.hour - k.hour < 30 * kDays, week += file || c.hour - k.hour < 7 * kDays, named += !k.name.empty(); old += !file && c.hour - k.hour >= 7 * kDays; }
    y = ty + 14 * s;
    p.sign(rx, y + 1 * s, c.nations[of].name, 21);
    if (c.enemies(me, of)) p.sign(e, y, "at war with us", 13, kRed, Right);
    y += 10 * s;
    const std::pair<std::string, std::string> figures[] = {{std::to_string(fives(whole * 9 / 10)) + " to " + std::to_string(fives(whole * 11 / 10)), "divisions it has"}, {std::to_string(placed), old ? "placed, " + std::to_string(old) + " long ago" : "placed"}, {std::to_string(named), "known by name"}};
    for (int i = 0; i < 3; ++i) p.sign(rx + rw * float(i) / 3, y + 20 * s, figures[i].first, 18), p.sign(rx + rw * float(i) / 3, y + 35 * s, figures[i].second, 12, kFaint);
    y += 56 * s;
    auto line = [&](const std::string& t, uint32_t ink = kInk) { for (auto& q : p.lines(t, 13.5f, rw)) p.sign(rx, y, q, 13.5f, ink), y += 16 * s; y += 2 * s; };
    if (const int more = est.coming > 0 && est.whole > 0 ? int(std::lround(double(est.coming) * est.divisions / est.whole / 10)) : 0; more >= 2) line("It is raising about " + few(fives(more)) + " more until " + std::string(calendar::monthName(calendar::dateOf(c.hour / 24 + 150).month)) + ".");
    else if (est.later > est.soon * 21 / 20) line("More of its divisions will be ready every month.");
    // What it has that is new, as far as one has heard: src/research tells whom, when, and never of what is secret.
    if (c.lab && c.science[me] && c.science[of]) {
        std::vector<std::string> l;
        const auto& heard = c.lab.heard();
        for (size_t i = heard.size(); i-- > 0 && l.size() < 3;) if (heard[i].country == c.science[of] - 1 && !c.lab.secret(heard[i].programme)) l.push_back(c.lab.title(heard[i].country, heard[i].programme));
        if (!l.empty()) line("New with it: " + phrase::listed(l) + ".");
    }
    // What it may be about to do: what stands in the newspapers, what the border sees.
    if (c.cabinets && c.cabinets.power[of] >= 0) for (int said = 0; size_t k : c.cabinets.data->asked) if (const auto& z = c.cabinets.states.crisis(int(k)); z.claimant == c.cabinets.power[of] && z.stage >= states::States::Talks && z.stage < states::States::Settled) if (const int t = c.cabinets.data->questions[k].target; t >= 0) line("It is pressing " + (t == c.cabinets.power[me] ? std::string("us") : c.cabinets.data->powers[size_t(t)].name) + " over " + c.cabinets.data->questions[k].title + ".", kRed), ++said;
    for (auto& m : c.massings) if (m.by == me && m.of == of && m.now - m.usual / 10 >= 30) line("About " + few(fives((m.now - m.usual / 10 + 5) / 10)) + " more than usual stand within 100 km of our border.", kRed);
    p.t.box(rx, y - 4 * s, e, y - 4 * s + l, alpha(kInk, 0.3f)), y += 12 * s;

    // One row for each who tells us something: how it stands, what can be done, and in signs what that brings and what it risks, before it is done.
    auto good = [](std::string t) { return app::Paper::Sign{std::move(t), "", "", true}; };
    auto bad = [](std::string t) { return app::Paper::Sign{std::move(t), "", "", false}; };
    using Act = std::tuple<std::string, std::function<void()>, std::string, std::string>;          // word, deed, why not, name
    auto row = [&](const std::string& head, const std::string& state, const std::vector<Act>& acts, const Signs& price) {
        p.t.box(rx, y - 15 * s, e, y - 15 * s + l, alpha(kRule, 0.8f));
        p.sign(rx, y + 5 * s, head, 15);
        float bx = e;
        for (size_t i = acts.size(); i-- > 0;) {
            const auto& [word, deed, why, name] = acts[i];
            const float bw = p.t.width(word, {13 * s, 0, 0, 0.012f, Text::Sign}) + 20 * s;
            const Rect r{bx - bw, y - 10 * s, bx, y + 11 * s};
            button(p, r, word.c_str(), 0, false, why.empty() ? deed : std::function<void()>{}, kBlue, name);
            if (over(r) && !why.empty()) hint_ = why;
            bx = r.x0 - 6 * s;
        }
        y += 22 * s;
        if (!state.empty()) for (auto& q : p.lines(state, 12.5f, rw)) p.sign(rx, y, q, 12.5f, kInk), y += 15 * s;
        if (!price.empty()) y += signs(p, price, rx, y - 10 * s, rw, true, 0, 0, nullptr) + 1 * s;
        y += 14 * s;
    };
    y += 8 * s;
    std::string why;
    const bool fights = c.enemies(me, of);
    if (!fights) {
        const bool may = c.maySendEnvoy(me, of, &why);
        std::string t;
        for (auto& q : c.envoys) if (q.by == me && q.of == of) t = q.gone >= 0 ? why : "He travels the garrisons until " + day(q.travels) + ".";
        row("Attaché", t, {{"Let him travel", [this, &g, of] { Gap k; k.of = of, k.what = Gap::Envoy, k.answer = "attache"; intelDo(g, k); }, may ? "" : why, "intel:envoy"}},
            t.empty() ? Signs{good("sees the garrisons"), bad("three weeks"), bad("may be expelled for a year")} : Signs{});
    }
    {
        std::string t;
        int here = 0;
        for (auto& a : c.agents) if (a.by == me && a.of == of && !a.known && a.state != Agent::Home) ++here, t += c.cover(a.name) + ", " + c.place(a.cell) + (a.state == Agent::Coming ? ": on the way there since " + day(a.since) : a.heard < 0 || !a.letters ? ": can write since " + day(a.ready) : ": last letter " + day(a.heard)) + ". ";
        why.clear();
        const bool may = c.mayPlant(me, of, &why);
        for (auto& a : c.agents) if (a.by == me && a.of == of && a.known && a.state != Agent::Home && c.hour - a.ended < 400 * kDays) { t += c.cover(a.name) + (a.state == Agent::Shot ? " was arrested on " + day(a.ended) + " by " + c.bureau(of).police + " and is dead. " : " wrote what the enemy dictated. "); break; }
        row(say("Agents, %d of %d out", c.agentsOf(me), int(our.agents)), t, {{here ? "One more" : "Send one", [this, &g, of] { Gap k; k.of = of, k.what = Gap::Plant, k.answer = "agent"; intelDo(g, k); }, may ? "" : why, "intel:agent"}},
            Signs{good("writes what he sees"), bad(std::string(c.war(me) || c.war(of) ? "four to six" : "two to four") + " months until he can"), bad(c.bureau(of).guard >= 120 ? "few last long there" : "many are caught")});
    }
    {
        int out = 0;
        for (auto& f : c.flights) out += f.by == me && f.done < 0;
        row("Aircraft", out ? upper(count(out)) + (out == 1 ? " flight is" : " flights are") + " ordered." : "", {{intel_.picks == Pointing::Photograph ? "Point at the map" : "Photograph", [this] { intel_.picks = intel_.picks == Pointing::Photograph ? Pointing::None : Pointing::Photograph, sound::play(sound::Cue::Pencil); }, "", "intel:photo"}},
            Signs{good("all within 30 km of a place"), good("on the next clear day"), bad(fights ? "1 in 8 does not come back" : "its government protests")});
    }
    if (fights && c.calms) {
        const auto quiet = lulls(g);
        const auto& v = intel_.raid;
        const bool ordered = v.cell >= 0 && std::any_of(c.forays.begin(), c.forays.end(), [&](auto& f) { return c.units[size_t(f.unit)].nation == me && c.ground->apart(f.cell, v.cell) <= 1; });
        row("Patrols and raids", v.cell >= 0 ? "The best place tonight lies " + beside(c, v.cell) + "." : quiet.empty() ? "They go out where a front has been quiet for some days." : "",
            {{ordered ? "Ordered" : "Raid", [this, &g, cell = v.cell] { if (g.war->foray(cell, false)) sound::play(sound::Cue::Stamp), g.report("intelligence: raid " + g.war->place(cell)); intel_.at = -1; }, ordered ? "They go at four in the morning." : v.cell < 0 ? "Nobody of ours lies before a place where it would be worth it." : "", "intel:foray"}, {"Fronts", [this, &g] { intel_.open = false; lullOpen(g); }, quiet.empty() ? "None of our fronts is quiet." : "", "intel:raid"}},
            v.cell >= 0 ? Signs{good("prisoners who know who lies there"), v.odds >= 50 ? good(say("succeeds %d times in 10", (v.odds + 5) / 10)) : bad(say("succeeds %d times in 10", std::max(1, (v.odds + 5) / 10))), bad(say("about %d of %d men lost", v.lose, v.men))} : Signs{good("prisoners who know who lies there")});
    }
    {
        const Key* key = nullptr;
        for (auto& k : c.keys) if (k.by == me && k.of == of) key = &k;
        const bool reads = key && key->reads >= 50;
        const std::string t = reads ? "Our codebreakers read " + share(key->reads) + "." : key && key->dark >= 0 && c.hour - key->dark < 200 * kDays ? "The key was changed on " + day(key->dark) + ". Our codebreakers begin again." : "Nobody of ours reads it.";
        std::vector<Act> acts;
        static const char* const use[] = {"Sparingly", "With care", "Freely"};
        if (reads) acts.push_back({use[key->use], [this, &g, of] { for (auto& k : g.war->keys) if (k.by == g.nation && k.of == of) k.use = int8_t((k.use + 1) % 3), g.report(std::string("intelligence: cipher ") + use[k.use]); sound::play(sound::Cue::Paper); }, "", "intel:cipher"});
        row("Its cipher", t, acts, !reads ? Signs{} : key->use == 0 ? Signs{good("it notices nothing"), bad("our armies are not told")} : key->use == 1 ? Signs{good("our armies are told what they need"), bad("sooner or later it wonders")} : Signs{good("everybody acts on it"), bad("it will soon change the key")});
    }
    if (y < y1 - 40 * s) {
        std::string t;
        for (auto& r : c.ruses) if (r.by == me && r.on == of && c.hour < r.until) t = r.seen >= 0 ? "It no longer believes in our divisions " + beside(c, r.cell) + "." : "Tents and wireless " + beside(c, r.cell) + " until " + day(r.until) + ".";
        row("Deceive it", t, {{intel_.picks == Pointing::Camp ? "Point at the map" : "A camp", [this] { intel_.picks = intel_.picks == Pointing::Camp ? Pointing::None : Pointing::Camp, sound::play(sound::Cue::Pencil); }, "", "intel:camp"}, {intel_.picks == Pointing::Rumour ? "Point at the map" : "A rumour", [this] { intel_.picks = intel_.picks == Pointing::Rumour ? Pointing::None : Pointing::Rumour, sound::play(sound::Cue::Pencil); }, "", "intel:rumour"}},
            Signs{good("it believes in divisions that are not there"), bad("until somebody looks closely")});
    }
    // What to do with the pointer, or why something could not be done: over the map it is about.
    const std::string foot = !intel_.said.empty() ? intel_.said : intel_.picks == Pointing::Photograph ? "Point at the place that is to be photographed." : intel_.picks != Pointing::None ? "Point at a place on our own side of the border, out of its sight." : "";
    if (!foot.empty()) { const float fw = p.t.width(foot, {13.5f * s, 0, 0, 0.012f, Text::Sign}); p.t.box(map.x0 + 8 * s, map.y0 + 8 * s, map.x0 + fw + 28 * s, map.y0 + 32 * s, alpha(kPaper, 0.95f)), p.sign(map.x0 + 18 * s, map.y0 + 25 * s, foot, 13.5f, !intel_.said.empty() ? kRed : kOurs); }
}
}  // namespace ui
