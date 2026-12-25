// The navy on the same table: its harbours and squadrons, what the chosen one does and in what state it is, and an order made as on land and
// in the air: choose, point, approve. What there is to know and to order comes from src/navy/layer/sea.hpp.
#include "navy/layer/sea.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>

namespace ui {
constexpr float kWide = 280, kEdge = 12;

int Ui::openSea(const app::Game& g) const { return g.war && g.war->sea && aloft_ && g.formations.empty() && g.squadron >= 0 && size_t(g.squadron) < g.war->sea.squadrons.size() ? g.squadron : -1; }
// The squadron under the pointer; of several on one counter the next, each time it is clicked.
int Ui::seaAt(const app::Game& g, float x, float y, bool pick) const {
    if (!g.war || !g.war->sea) return -1;
    for (size_t i = g.seaCounters.size(); i-- > 0;) if (const auto& c = g.seaCounters[i]; Rect{c.x0, c.y0, c.x1, c.y1}.has(x, y)) {
        size_t next = 0;
        for (size_t k = 0; k < c.squadrons.size(); ++k) if (c.squadrons[k] == g.squadron) next = (k + pick) % c.squadrons.size();
        return c.squadrons[next];
    }
    if (view_ && lookDist_ < 45000) for (auto& s : g.vessels) if (float sx, sy; s.key >= 0 && view_->project(s.x, s.y, 5, sx, sy) && std::hypot(sx - x, sy - y) < 16 * lookScale_) return g.war->sea.ships[size_t(s.key)].squadron;
    return -1;
}
void Ui::chooseSea(app::Game& g, int squadron) {
    g.squadron = squadron, offers_.clear(), offer_ = 0, tool_ = Tool::None;
    if (squadron >= 0) g.formations.clear(), sound::play(sound::Cue::Paper);
}
bool Ui::seaPoint(app::Game& g, float x, float y) {
    const int k = openSea(g);
    if (k < 0 || g.war->sea.squadrons[size_t(k)].nation != g.nation) return false;
    Spot at;
    offers_.clear(), offer_ = 0;
    if (view_ && view_->pick(x, y, at.x, at.y)) offers_ = app::seaOrders(g, k, at.x, at.y);
    if (offers_.empty()) refusal_ = "Ships can do nothing there", refusedAt_ = -1;
    else sound::play(sound::Cue::Pencil);
    return true;
}
bool Ui::signSea(app::Game& g) {
    const int k = openSea(g);
    if (k < 0 || offers_.empty()) return false;
    const app::SeaOrder o = offers_[size_t(offer_)];
    if (!o.ok) { refusal_ = capital(o.no), refusedAt_ = -1; return true; }
    if (!app::giveSea(g, k, o)) { refusal_ = "It cannot do that now", refusedAt_ = -1; return true; }
    const auto at = g.war->sea.lead(k, 0);
    news_.push_back({g.war->hour, g.war->sea.squadrons[size_t(k)].name + ": " + o.text + ".", 0, 1, true, {at.x, at.y}});
    offers_.clear(), did("navy"), sound::play(sound::Cue::Stamp);
    return true;
}

// ---- The papers -------------------------------------------------------------------------------------------------------
// Harbours, and of the one that is open its squadrons.
std::vector<app::SeaRow> Ui::seaList(const app::Game& g) const {
    std::vector<app::SeaRow> out, all = app::seaRows(g);
    for (size_t i = 0; i < all.size();) {
        size_t end = i + 1;
        bool open = all[i].name == harbour_;
        while (end < all.size() && all[end].depth) open |= all[end].key == g.squadron && g.squadron >= 0, ++end;
        out.push_back(all[i]);
        if (open) out.insert(out.end(), all.begin() + long(i) + 1, all.begin() + long(end));
        i = end;
    }
    return out;
}
void Ui::seaRowsPage(Paint& p, app::Game& g, Rect sheet) {
    const auto rows = seaList(g);
    const float s = p.s, step = 22 * s, x = sheet.x0 + 12 * s;
    const int room = std::max(1, int((sheet.y1 - sheet.y0 - 44 * s) / step));
    seaTop_ = std::clamp(seaTop_, 0, std::max(0, int(rows.size()) - room));
    hots_.push_back({{sheet.x0, sheet.y0 + 37 * s, sheet.x1, sheet.y1}, {}, [this](int d) { seaTop_ -= d; }});
    float y = sheet.y0 + 38 * s;
    for (size_t i = size_t(seaTop_); i < rows.size() && y + step <= sheet.y1; ++i, y += step) {
        const auto& w = rows[i];
        const Rect r{sheet.x0 + 5 * s, y, sheet.x1 - 5 * s, y + step};
        if (w.key >= 0 && w.key == g.squadron) p.t.box(r.x0, r.y0, r.x1, r.y1, kWash);
        else if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.07f));
        const float bx = sheet.x1 - 48 * s, cy = y + step / 2, tx = x + float(w.depth) * 13 * s;
        float size = w.depth ? 13 : 13.5f;
        while (size > 10.5f && p.t.width(w.name, {size * s, 0, 0, 0.012f, Text::Sign}) > bx - 30 * s - tx) size -= 0.5f;
        p.sign(tx, y + 15.5f * s, w.name, size, w.held ? kBlue : kInk);
        p.sign(bx - 6 * s, y + 15.5f * s, say("%d", w.ready), 12, kFaint, Right);
        p.gauge({bx, cy - 4 * s, bx + 36 * s, cy + 4 * s}, float(w.ready) / float(std::max(1, w.all)), w.ready * 2 < w.all ? kRed : kWell);
        hots_.push_back({r, [this, &g, key = w.key, name = w.name] {
            if (key < 0) { harbour_ = harbour_ == name ? "" : name; if (g.squadron >= 0) chooseSea(g, -1); return; }
            if (g.squadron == key && g.formations.empty()) { const auto at = g.war->sea.lead(key, 0); navy::Navy::Abroad a; if (g.war->sea.squadrons[size_t(key)].station < 0) g.lookAt(at.x, at.y, 60e3); else if (g.war->sea.abroad(key, a)) { double x_, y_; map::ball::toChart(0, a.at, x_, y_), g.lookAt(x_, y_, 5e6); } }       // again: to where it is
            else chooseSea(g, key);
        }, [this](int d) { seaTop_ -= d; }, (w.key < 0 ? "harbour:" : "squadron:") + w.name});
    }
}
void Ui::seaSheet(Paint& p, app::Game& g) {
    const int k = openSea(g);
    if (k < 0) return;
    const app::SeaPaper q = app::seaPaper(g, k);
    if (q.title.empty()) { chooseSea(g, -1); return; }          // nobody of ours knows of it any more
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, inner = w - 24 * s;
    std::vector<std::pair<std::string, uint32_t>> words;
    for (auto& t : p.lines(q.doing, 13.5f, inner)) words.push_back({t, q.ours || q.friendly ? kBlue : kInk});
    for (const std::string* t : {&q.why, &q.next, &q.last}) if (!t->empty()) for (auto& u : p.lines(*t, 12.5f, inner)) words.push_back({u, t == &q.next ? kInk : kFaint});
    const auto sub = p.lines(q.sub, 12, inner);
    const float space = (p.v.h - army_.y1) / s - 24 - 40 - float(sub.size()) * 15 - float(words.size()) * 16 - (q.ours ? 56 : 12);
    const size_t show = std::min<size_t>(q.ships.size(), size_t(std::clamp(space / 27, 1.0f, 10.0f)));
    const float high = (40 + float(sub.size()) * 15 + 12 + float(words.size()) * 16 + 10 + float(show) * 27 + (q.ships.size() > show ? 16 : 0) + (q.ships.empty() ? 0 : 17) + (q.ours ? 40 : 6)) * s;
    const float x0 = kEdge * s, y0 = p.v.h - kEdge * s - high;
    unit_ = {x0, y0, x0 + w, y0 + high};
    const Laid laid = lay(p, 3);
    p.sheet(unit_, 3);
    hots_.push_back({unit_, {}, {}, "sea:paper"});
    const float x = x0 + 12 * s, r = x0 + w - 12 * s;
    const uint32_t ink = q.ours || q.friendly ? kInk : kRed;
    std::string title = q.title;
    float size = 16;
    while (size > 12.5f && p.t.width(title, {size * s, 0, 0, 0.012f, Text::Sign}) > inner - 16 * s) size -= 0.5f;
    while (title.size() > 4 && p.t.width(title, {size * s, 0, 0, 0.012f, Text::Sign}) > inner - 16 * s) chop(title);
    p.sign(x, y0 + 25 * s, title, size, ink);
    if (q.held) p.t.frame(r - 11 * s, y0 + 14 * s, r, y0 + 25 * s, 1.5f * s, kBlue), p.t.box(r - 8 * s, y0 + 17 * s, r - 3 * s, y0 + 22 * s, kBlue);
    float y = y0 + 41 * s;
    for (auto& t : sub) p.sign(x, y, t, 12, kFaint), y += 15 * s;
    y -= 6 * s, p.t.box(x, y, r, y + l, alpha(kInk, 0.6f)), y += 18 * s;
    for (auto& [t, c] : words) p.sign(x, y, t, c == kBlue ? 13.5f : 12.5f, c), y += 16 * s;
    // Each ship: hull, guns, fuel, shells.
    if (show) {
        static const char* const heads[] = {"hull", "guns", "fuel", "shells"};
        const float gw = (inner - 3 * 8 * s) / 4;
        y += 2 * s;
        for (int i = 0; i < 4; ++i) p.sign(x + float(i) * (gw + 8 * s), y + 6 * s, heads[i], 11, kFaint);
        y += 23 * s;
        for (size_t i = 0; i < show; ++i) {
            const auto& o = q.ships[i];
            const int id = g.war->sea.squadrons[size_t(k)].ships.size() > i ? g.war->sea.squadrons[size_t(k)].ships[i] : -1;
            const bool may = q.ours && id >= 0 && q.ships.size() > 1 && !g.war->sea.squadrons[size_t(k)].sea(), on = may && shipPick_.count(id) > 0;
            if (const Rect row{x - 6 * s, y - 13 * s, r + 6 * s, y + 12 * s}; may) {        // ticked, it can be given a place of its own
                if (on) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash); else if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f)), hint_ = "Choose it to take it out of the squadron";
                hots_.push_back({row, [this, id] { if (!shipPick_.erase(id)) shipPick_.insert(id); sound::play(sound::Cue::Pencil); }, {}, "ship:" + o.name});
            }
            std::string name = o.name;
            const float state = p.t.width(o.state, {12 * s, 0, 0, 0.012f, Text::Sign});
            while (name.size() > 4 && p.t.width(name, {13 * s, 0, 0, 0.012f, Text::Sign}) > inner - state - 10 * s) chop(name);
            p.sign(x, y, name, 13), p.sign(r, y, o.state, 12, o.hull < 0.5f ? kRed : kFaint, Right);
            const float all[] = {o.hull, o.guns, o.fuel, o.shells};
            for (int n = 0; n < 4; ++n) p.gauge({x + float(n) * (gw + 8 * s), y + 4 * s, x + float(n) * (gw + 8 * s) + gw, y + 10 * s}, all[n], all[n] < 0.4f ? kRed : kWell);
            y += 27 * s;
        }
        if (q.ships.size() > show) p.sign(x, y, say("and %zu more", q.ships.size() - show), 12, kFaint);
    }
    std::vector<int> out;
    for (int i : g.war->sea.squadrons[size_t(k)].ships) if (shipPick_.count(i)) out.push_back(i);
    if (q.ours && !out.empty() && out.size() < q.ships.size()) button(p, {x, y0 + high - 34 * s, x + 128 * s, y0 + high - 11 * s}, "A squadron of its own", 0, false, [this, &g, out] {
        if (const int made = g.war->sea.detach(out); made >= 0) shipPick_.clear(), fleetsAt_ = -1, g.report("squadron " + g.war->sea.squadrons[size_t(made)].name + ": by itself"), chooseSea(g, made);
        else refusal_ = "They must lie in one harbour", refusedAt_ = -1;
    }, kInk, "sea:detach");
    if (q.ours) button(p, {r - 80 * s, y0 + high - 34 * s, r, y0 + high - 11 * s}, "Release", 'l', false, q.held ? std::function<void()>([this, &g] { letGo(g); }) : std::function<void()>{}, kBlue);
}
// What the place that was pointed at may mean, the likeliest first.
void Ui::seaOrderSheet(Paint& p, app::Game& g) {
    const int k = openSea(g);
    if (k < 0 || g.war->sea.squadrons[size_t(k)].nation != g.nation) return;
    offer_ = std::clamp(offer_, 0, std::max(0, int(offers_.size()) - 1));
    const float s = p.s, line = std::max(1.0f, s), w = kWide * s, inner = w - 24 * s;
    std::string note;
    bool bad = false;
    if (offers_.empty()) note = "Right-click a place at sea, a harbour or a coast.";
    else if (const auto& o = offers_[size_t(offer_)]; !o.ok) note = capital(o.no) + ".", bad = true;
    else note = "The order arrives in " + hours(std::max(1, o.arrives)) + (o.hours ? ", and it gets there " + hours(o.hours) + " after that." : ".");
    const auto notes = p.lines(note, 12.5f, inner);
    const float high = (46 + float(offers_.size()) * 22 + 6 + float(notes.size()) * 15 + 48) * s;
    const float x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s;
    slip_ = {x1 - w, y1 - high, x1, y1};
    const Laid laid = lay(p, 6);
    p.sheet(slip_, 6);
    hots_.push_back({slip_, {}, {}});
    const float x = slip_.x0 + 12 * s, r = x1 - 12 * s;
    p.title(x, slip_.y0 + 27 * s, "Orders", 23);
    p.t.box(x, slip_.y0 + 34 * s, r, slip_.y0 + 34 * s + line, alpha(kInk, 0.6f));
    float y = slip_.y0 + 40 * s;
    for (size_t i = 0; i < offers_.size(); ++i, y += 22 * s) {
        const auto& o = offers_[i];
        const Rect row{slip_.x0 + 5 * s, y, x1 - 5 * s, y + 21 * s};
        if (int(i) == offer_) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
        else if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        float size = 14;                                        // places at sea have long names
        while (size > 10.5f && p.t.width(o.text, {size * s, 0, 0, 0.012f, Text::Sign}) > inner - 34 * s) size -= 0.5f;
        p.sign(x, y + 15 * s, o.text, size, o.ok ? kBlue : kFaint);
        if (o.ok) p.sign(r, y + 15 * s, say("%d h", o.arrives + o.hours), 12, kFaint, Right);
        hots_.push_back({row, [this, i] { offer_ = int(i); }, {}, say("sea:order%zu", i)});
    }
    y += 14 * s;
    for (auto& t : notes) p.sign(x, y, t, 12.5f, bad ? kRed : kFaint), y += 15 * s;
    y = slip_.y1 - 40 * s;
    const Rect ok{x, y, x + 150 * s, y + 28 * s};
    if (!offers_.empty() && !bad) {
        p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(kRed, over(ok) ? 0.18f : 0.07f));
        p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, kRed), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, line, alpha(kRed, 0.7f));
        stamp(p, ok, "Approve", kRed);
        hots_.push_back({ok, [this, &g] { signSea(g); }, {}, "button:Approve"});
    } else p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, line, alpha(kFaint, 0.3f)), stamp(p, ok, "Approve", alpha(kFaint, 0.35f));
    if (!offers_.empty()) button(p, {r - 52 * s, y + 3 * s, r, y + 25 * s}, "Cancel", 0, false, [this] { offers_.clear(); });
}
void Ui::drawSea(Paint& p, app::Game& g) {
    if (openSea(g) < 0 || offers_.empty()) return;
    const auto& o = offers_[size_t(std::clamp(offer_, 0, int(offers_.size()) - 1))];
    std::vector<Pixel> way;
    for (auto [x, y] : o.way) way.push_back(p.at({x, y}));
    if (o.ok && way.size() > 1) p.arrow(way, 2.4f * p.s, 3 * p.s, 15 * p.s, {kBlue, kHalo, 1.6f * p.s, 0, true});
}
}  // namespace ui
