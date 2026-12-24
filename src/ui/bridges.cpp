// The bridges of a battle he leads: a sign at each, and a slip that says what an order would come to before he gives it. Who may blow which
// bridge, and when it goes, is the battle's (src/sim/demolition.cpp).
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>
#include <set>

namespace ui {
using namespace sim;

// The nearest engineers of ours that can be told anything; those he has chosen before all others.
int Ui::sappers(const app::Game& g, size_t bridge, bool chosen) const {
    const Battle& b = *g.now();
    const sim::Bridge& at = b.bridges[bridge];
    int best = -1;
    double near = 1e12;
    for (size_t i = 0; i < b.companies.size(); ++i) {
        const Company& c = b.companies[i];
        if (types[c.type].branch != Branch::Engineer || !own(g, int(i)) || c.gone() || c.state == State::Routed) continue;
        if (chosen && std::find(g.selected.begin(), g.selected.end(), int(i)) == g.selected.end()) continue;
        if (const double d = std::hypot(c.x / 10.0 - at.x, c.y / 10.0 - at.y); d < near) near = d, best = int(i);
    }
    return best;
}
bool Ui::layCharges(app::Game& g, size_t bridge, int company) {
    if (!g.demolish(bridge, app::Game::Demolition::Charge, company)) return false;
    sound::play(sound::Cue::Pencil), g.report("charges: " + g.now()->companies[size_t(company)].name);
    return true;
}
// With engineers chosen, a right click on a bridge is an order to lay charges there.
bool Ui::bridgeOrder(app::Game& g, float x, float y) {
    for (auto& k : spans_) if (k.r.has(x, y)) if (const int who = sappers(g, k.bridge, true); who >= 0) return layCharges(g, k.bridge, who) && (spanAt_ = -1, true);
    return false;
}
bool Ui::bridgeOpen(float x, float y) {
    for (auto& k : spans_) if (k.r.has(x, y)) { span_ = span_ == k.id ? 0 : k.id, spanAt_ = -1, sound::play(sound::Cue::Paper); return true; }
    return false;
}

void Ui::drawBridges(Paint& p, app::Game& g) {
    spans_.clear();
    const float s = p.s;
    const Battle& b = *g.now();
    const auto* f = battle(g);
    if (b.bridges.empty() || (f && !f->mine)) { span_ = 0; return; }          // whoever only looks on gives no orders
    bool engineers = false;
    for (int i : g.selected) engineers |= size_t(i) < b.companies.size() && types[b.companies[size_t(i)].type].branch == Branch::Engineer;
    const auto known = b.bridgesAs(g.player);
    std::set<uint64_t> sent;                                    // where engineers of ours are bound
    for (size_t i = 0; i < b.companies.size(); ++i) if (const Company& c = b.companies[i]; c.held && c.bridge && !c.gone() && own(g, int(i))) sent.insert(c.bridge);
    for (size_t k = 0; k < known.size(); ++k) {
        const sim::Bridge& q = known[k];
        // A bridge that nobody has touched shows itself from close by, or to somebody who has engineers in hand.
        const bool plain = q.state == sim::Bridge::Whole && !q.spared && !sent.count(q.id) && q.id != span_;
        if (plain && !engineers && p.v.camera.dist > 9000) continue;
        const Pixel at = p.at({g.scene.x + q.x, g.scene.y + q.y});
        if (!at.ok || at.x < 0 || at.y < 0 || at.x > p.v.w || at.y > p.v.h) { if (q.id == span_) span_ = 0; continue; }
        const float x = at.x, y = at.y - 20 * s, h = 9 * s;
        const Rect r{x - 13 * s, y - 11 * s, x + 13 * s, y + 11 * s};
        const bool on = over(r) || q.id == span_;
        const bool theirs = q.state == sim::Bridge::Prepared && q.by != g.player;
        const uint32_t ink = q.state == sim::Bridge::Blown || theirs ? kRed : q.state == sim::Bridge::Prepared || sent.count(q.id) ? kBlue : kInk;
        const float a = plain && !on ? 0.75f : 1;
        p.t.line(x, y + 11 * s, x, at.y, 1.4f * s, 1.4f * s, {alpha(ink, a), kHalo, 1.2f * s, 0, false});
        p.t.paper(r.x0, r.y0, r.x1, r.y1, kPaper, (on ? 8 : 4) * s, s, 60 + float(k % 7));
        // As on a map: two rails with splayed ends; a gap where it is gone, a dot where charges lie.
        for (float side : {-1.0f, 1.0f}) {
            const float ly = y + side * 3 * s;
            if (q.state == sim::Bridge::Blown) p.t.line(x - h, ly, x - 3 * s, ly, 1.6f * s, 1.6f * s, {ink}), p.t.line(x + 3 * s, ly, x + h, ly, 1.6f * s, 1.6f * s, {ink});
            else p.t.line(x - h, ly, x + h, ly, 1.6f * s, 1.6f * s, {ink});
            for (float end : {-1.0f, 1.0f}) p.t.line(x + end * h, ly, x + end * (h + 2.5f * s), ly + side * 3 * s, 1.4f * s, 1.4f * s, {ink});
        }
        if (q.state == sim::Bridge::Prepared) p.t.box(x - 2 * s, y - 2 * s, x + 2 * s, y + 2 * s, q.spared ? kInk : kRed);
        spans_.push_back({r, q.id, k});
    }
}

void Ui::bridgeSlip(Paint& p, app::Game& g) {
    if (!span_) return;
    const Battle& b = *g.now();
    size_t k = 0;                                               // it lies below what is called from above
    while (k < b.bridges.size() && b.bridges[k].id != span_) ++k;
    if (k == b.bridges.size()) { span_ = 0; return; }
    const sim::Bridge q = b.bridgeAs(b.bridges[k], g.player);
    int sent = -1;                                              // who is on his way there, and only while that is his order
    for (size_t i = 0; i < b.companies.size() && sent < 0; ++i) if (const Company& c = b.companies[i]; c.held && c.bridge == q.id && !c.gone() && own(g, int(i))) sent = int(i);
    if (sent != spanSent_) spanSent_ = sent, spanAt_ = -1;
    // What an order would come to costs the ways of a whole side: asked when the slip opens, when the bridge has changed, and every five minutes.
    if (spanAt_ < 0 || spanWas_ != int(q.state) || b.tick - spanAt_ >= 5 || b.tick < spanAt_) {
        spanAt_ = b.tick, spanWas_ = int(q.state), charging_ = {}, firing_ = {};
        if (q.state == sim::Bridge::Whole) {
            int who = sent >= 0 ? sent : sappers(g, k, true);
            if (who < 0) who = sappers(g, k, false);
            if (who >= 0) charging_ = b.wouldCharge(k, g.player, who);
        } else if (q.state == sim::Bridge::Prepared && q.by == g.player) firing_ = b.wouldFire(k, g.player);
    }
    const float s = p.s, w = 268 * s, inner = w - 28 * s;
    std::vector<std::pair<std::string, uint32_t>> lines;
    auto put = [&](const std::string& t, uint32_t ink = kInk) { for (auto& l : p.wrap(t, 13, inner)) lines.push_back({l, ink}); };
    auto name = [&](int i) { return Words::bare(g, b.companies[size_t(i)]); };
    auto list = [&](const std::vector<int>& v) {                // no more than three by name
        std::string t;
        for (size_t i = 0; i < v.size() && i < 3; ++i) t += (i ? i + 1 == v.size() ? " and " : ", " : "") + name(v[i]);
        return t + (v.size() > 3 ? say(" and %zu more", v.size() - 3) : "");
    };
    struct Act { const char* word; const char* id; uint32_t ink; std::function<void()> click; };
    std::vector<Act> acts;
    auto spare = [this, &g, k](bool yes) { return [this, &g, k, yes] { if (g.demolish(k, yes ? app::Game::Demolition::Spare : app::Game::Demolition::Unspare)) sound::play(sound::Cue::Pencil), g.report(yes ? "bridge spared" : "bridge not spared"); spanAt_ = -1; }; };
    switch (q.state) {
    case sim::Bridge::Whole:
        if (charging_.company < 0) put("We have no engineers here.");
        else {
            const std::string who = name(charging_.company), ready = clock(b.tick + charging_.minutes);
            const Company& c = b.companies[size_t(charging_.company)];
            const bool there = sent >= 0 && c.path.empty() && c.told.at < 0 && std::hypot(c.x / 10.0 - q.x, c.y / 10.0 - q.y) < 460 + q.length / 2.0;      // Battle::lay: from there; when it is done is chance, minute by minute
            put(there ? who + say(" is working here. A bridge like this takes about %s.", charging_.minutes > 90 ? "two hours" : charging_.minutes > 40 ? "an hour" : "half an hour") : sent >= 0 ? who + " has the order. The charges will be laid by about " + ready + "." : who + say(" could go, %.1f km away. The charges would be laid by about ", double(charging_.metres) / 1000) + ready + ".");
            if (charging_.underFire) put("The bridge is under fire. Nobody can lay charges there.", kRed);
            if (sent < 0) acts.push_back({"Lay charges", "bridge:charge", kBlue, [this, &g, k, i = charging_.company] { if (!layCharges(g, k, i)) refusal_ = "They cannot get there", refusedAt_ = -1; spanAt_ = -1; }});
        }
        if (q.spared) put("It stays up until you decide otherwise.");
        break;
    case sim::Bridge::Prepared:
        if (q.by != g.player) { put("Our engineers have found enemy charges here.", kRed); break; }
        if (q.fuse >= 0 && !q.spared) { put(q.fuse > b.tick ? "It will be blown at " + clock(q.fuse) + ", or as soon after that as none of our men are on it." : "It will be blown as soon as none of our men are on it.", kRed); break; }
        put(q.spared ? "The charges are laid. The bridge stays up until you decide otherwise." : "The charges are laid. The engineers will blow it when the enemy reaches it.");
        if (firing_.why == Battle::Firing::NoEngineers) put("Nobody is close enough to blow it now.", kRed);
        if (firing_.why == Battle::Firing::OursOnIt) put("Our own men are on it. It would be blown once they are across.");
        if (!firing_.cutOff.empty()) put("Cut off if it is blown: " + list(firing_.cutOff) + ".", kRed);
        if (!firing_.goRound.empty()) put("Would have to go round: " + list(firing_.goRound) + ".");
        if (firing_.why == Battle::Firing::Now || firing_.why == Battle::Firing::OursOnIt) acts.push_back({"Blow it up", "bridge:blow", kRed, [this, &g, k] { if (g.demolish(k, app::Game::Demolition::Fire)) sound::play(sound::Cue::Stamp), g.report("bridge fired"); else refusal_ = "Nobody is close enough", refusedAt_ = -1; spanAt_ = -1; }});
        break;
    default: put(q.since >= 0 ? "Blown at " + clock(q.since) + "." : "It was destroyed before the battle.", kRed); break;
    }
    if (q.state != sim::Bridge::Blown && !(q.state == sim::Bridge::Prepared && q.by != g.player)) acts.push_back({q.spared ? "Leave it to them" : "Keep it intact", "bridge:spare", kInk, spare(!q.spared)});
    const float h = (46 + float(lines.size()) * 16 + (acts.empty() ? 6 : 36)) * s;
    const Pixel at = p.at({g.scene.x + q.x, g.scene.y + q.y});
    const float x0 = std::floor(std::clamp(at.ok ? at.x + 22 * s : p.v.w / 2, 300 * s, std::max(300 * s, p.v.w - w - 300 * s))), y0 = std::floor(std::clamp(at.ok ? at.y - h / 2 : p.v.h / 2, 90 * s, std::max(90 * s, p.v.h - h - 40 * s)));
    p.sheet({x0, y0, x0 + w, y0 + h}, 19);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    const float x = x0 + 14 * s, e = x0 + w - 14 * s;
    p.type(x, y0 + 24 * s, q.rail ? "Railway bridge" : "Road bridge", 15), p.type(e - 18 * s, y0 + 24 * s, say("%d m", int(q.length)), 12, kFaint, Right);
    const Rect off{e - 12 * s, y0 + 11 * s, e + 4 * s, y0 + 29 * s};
    p.type(e, y0 + 24 * s, "x", 13, over(off) ? kRed : kFaint, Right), hots_.push_back({off, [this] { span_ = 0; }, {}, "bridge:close"});
    float y = y0 + 46 * s;
    for (auto& [t, ink] : lines) p.type(x, y, t, 13, ink), y += 16 * s;
    y = y0 + h - 34 * s;
    float bx = x;
    for (auto& a : acts) button(p, {bx, y, bx + 116 * s, y + 23 * s}, a.word, 0, false, a.click, a.ink, a.id), bx += 124 * s;
}
}  // namespace ui
