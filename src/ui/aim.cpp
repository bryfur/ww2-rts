// What he does with the mouse in a battle, and what comes of it: a right click on an enemy sends whoever is chosen at him, each as its kind can (attack.hpp), and says what they cannot do and who could help;
// a click on the ground sends them into the wood or the houses there. Each word of his is kept until its end: the strip and the diary say what came of it. And who fires at whom: thin lines of those he has
// chosen or points at, of all while X is held; at their end one word for what the fire does there.
#include "ui.hpp"
#include "attack.hpp"
#include "sound/cue.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace sim;
namespace {
std::string far_(double metres) { return metres < 950 ? say("%d m", std::max(1, int(std::lround(metres / 50))) * 50) : say("%.1f km", metres / 1000); }
bool infront(const Company& c) { const Branch k = types[c.type].branch; return k != Branch::Artillery && k != Branch::Train && k != Branch::AntiAir; }
std::string kindOf(std::string s) { for (const char* w : {"Polish ", "German ", "French ", "British ", "Soviet ", "Italian "}) if (s.starts_with(w)) s = s.substr(std::strlen(w)); return s; }
}  // namespace

// "6. and 8./Pz 36"; "four companies"
std::string Ui::names(const app::Game& g, const std::vector<int>& who) const {
    if (who.empty()) return "Nobody";
    if (who.size() > 3) return say("%zu companies", who.size());
    std::string s;
    for (size_t k = 0; k < who.size(); ++k) {
        std::string n = Words::bare(g, g.now()->companies[size_t(who[k])]);
        const size_t cut = n.find('/');
        if (k + 1 < who.size() && cut != std::string::npos && Words::bare(g, g.now()->companies[size_t(who[k + 1])]).ends_with(n.substr(cut))) n = n.substr(0, cut);       // the battalion once
        s += (k ? k + 1 == who.size() ? " and " : ", " : "") + n;
    }
    return s;
}
std::string Ui::foeName(const app::Game& g, int i) const {
    const Company& c = g.before()->companies[size_t(i)];
    return c.seen >= 600 ? kindOf(types[c.type].name) : "unknown enemy";
}

// What fire does there, in one word, from what one can see; bad: from the side of whoever is hit.
Ui::Effect Ui::effect(const app::Game& g, int i) const {
    const Company& c = g.before()->companies[size_t(i)];
    if (c.gone()) return {"destroyed", 4};
    if (c.state == State::Routed) return {"runs", 4};
    if (c.state == State::Withdrawing) return {"falls back", 3};
    if (c.side != g.player && c.seen < 600) return {"unclear", 0};
    if (c.state == State::Stalled || c.suppression >= 550) return {"pinned", 3};
    int out = 0;
    for (int k = 0; k < kKinds; ++k) out += c.broken[k] + c.wrecked[k];
    if (armoured(c)) if (const int now = c.vehiclesRunning(), then = watching_.were.count(i) ? watching_.were.at(i) : now; now < then) return {say("%d hit", then - now), 2};
    if (c.suppression >= 280) return {"heads down", 2};
    if (c.lost > 0) return {"loses men", 1};
    return {c.suppression >= 100 ? "goes on" : "no effect", 0};
}

// ---- What he tells them ------------------------------------------------------------------------------------------------
// The nearest of ours who could help: not one of these, whole, and with nobody before it.
int Ui::helper(const app::Game& g, int foe, const std::vector<int>& not_, bool against) const {
    const Battle& b = *g.now();
    const Company& e = b.companies[size_t(foe)];
    int best = -1;
    double least = 3000;
    for (size_t i = 0; i < b.companies.size(); ++i) {
        const Company& c = b.companies[i];
        if (!own(g, int(i)) || c.gone() || c.state != State::Ready || c.held || c.suppression > 250 || c.cohesion < 600 || std::find(not_.begin(), not_.end(), int(i)) != not_.end()) continue;
        const Branch k = types[c.type].branch;
        if (against ? k == Branch::Artillery || !hurts(c, typeKnown(e)) : k != Branch::Rifle && k != Branch::MotorRifle && k != Branch::Cavalry && k != Branch::Engineer) continue;
        const double d = std::hypot(c.x - e.x, c.y - e.y) / 10 * (c.fired ? 1.6 : 1);
        if (d < least) least = d, best = int(i);
    }
    return best;
}
void Ui::strikeAt(app::Game& g, std::vector<int> who, int foe, bool more) {
    const Battle& seen = *g.now();
    if (who.empty() || foe < 0 || size_t(foe) >= seen.companies.size()) return;
    const Assault a = attackOn(seen, who, foe);
    const Company e = seen.companies[size_t(foe)];
    const std::string him = foeName(g, foe);
    std::vector<int> in, tanks, from, stay, lost;
    int at = 0;
    bool guns = false;
    int smoke = 0;
    Battle* b = tell(g);
    for (const Blow& w : a.blows) {
        if (w.how == Blow::Shell) { guns = true; continue; }
        const double x = g.scene.x + w.x, y = g.scene.y + w.y;
        const Company& c = b->companies[size_t(w.company)];
        const Order o = w.how == Blow::Stay ? Order::Hold : w.how == Blow::From && !armoured(c) ? Order::Move : Order::Assault;
        if (!g.order(w.company, o, w.how == Blow::Stay ? g.scene.x + c.x / 10.0 : x, w.how == Blow::Stay ? g.scene.y + c.y / 10.0 : y) && !g.order(w.company, o, g.scene.x + e.x / 10.0, g.scene.y + e.y / 10.0)) { lost.push_back(w.company); continue; }
        const bool under = w.how == Blow::Close && a.bites && c.candles > 0;
        b->call(w.company, under ? Word::Smoke : Word::FireAt, foe);         // whoever can already fires at him, on its way too; tanks that go in at guns throw smoke first
        smoke += under;
        (w.how == Blow::Storm ? in : w.how == Blow::Close ? tanks : w.how == Blow::From ? from : stay).push_back(w.company);
        at = std::max(at, w.metres);
    }
    in.insert(in.end(), tanks.begin(), tanks.end());
    sound::play(sound::Cue::Pencil);
    Errand d;
    d.kind = Errand::Strike, d.foe = foe, d.since = b->tick, d.at = {g.scene.x + e.x / 10.0, g.scene.y + e.y / 10.0}, d.called = b->tick;
    for (auto* v : {&in, &from, &stay}) d.who.insert(d.who.end(), v->begin(), v->end());
    if (d.who.empty() && !guns) { refusal_ = "They cannot get there", refusedAt_ = -1; return; }
    std::string s;
    const std::string at_ = " at the " + him;                   // once: "3./Rifle 12 goes in at the machine-gun company, 4. fires from 500 m"
    if (!in.empty()) s = names(g, in) + (in.size() == 1 ? " goes in" : " go in") + at_ + (smoke ? " under smoke" : "");
    if (smoke) d.called = b->tick - kWordLasts + 3;             // and at him in two minutes: one word at a time
    if (!from.empty()) s += (s.empty() ? "" : ", ") + names(g, from) + (from.size() == 1 ? " fires" : " fire") + (s.empty() ? at_ : "") + " from " + far_(at);
    if (!stay.empty()) s += (s.empty() ? "" : ", ") + names(g, stay) + (stay.size() == 1 ? " fires" : " fire") + (s.empty() ? at_ : "") + " from where " + (stay.size() == 1 ? "it stands" : "they stand");
    d.what = s;
    // What they cannot do, and who could.
    const bool alone = a.tanks > 0 && !a.infantry;
    if (!a.useless.empty()) d.help = names(g, a.useless) + (a.useless.size() == 1 ? " has" : " have") + " nothing that hurts " + (a.hard ? "tanks" : "him") + " from there.", d.aid = helper(g, foe, d.who, true);
    else if (alone && a.bites) d.help = std::string("He can knock out our tanks") + (a.rush ? ", but his guns are few: in at once costs least." : ": they stop short of him and fire. Infantry or shells first would help."), d.aid = helper(g, foe, d.who, false);
    else if (alone && a.hidden) d.help = "Tanks alone in " + std::string(seen.ground.coverAt(e.x / 10, e.y / 10) == Wood ? "a wood" : "a village") + " see little. Infantry beside them would.", d.aid = helper(g, foe, d.who, false);
    else if (!a.known) d.help = "Nobody has made out yet what stands there.";
    if (alone && !a.rush && !d.help.empty() && d.aid < 0) d.help += " No infantry is near.";
    d.smoke = alone && a.bites && !smoke;
    d.shells = !guns && (!d.help.empty() || e.dug > 400) && shootAt(g, e.x / 10, e.y / 10).can();
    if (d.aid >= 0) d.help += " " + Words::bare(g, seen.companies[size_t(d.aid)]) + " stands " + far_(std::hypot(seen.companies[size_t(d.aid)].x - e.x, seen.companies[size_t(d.aid)].y - e.y) / 10) + " away.";
    for (int i : d.who) d.men += b->companies[size_t(i)].men, d.machines += b->companies[size_t(i)].vehiclesRunning();
    if (!d.who.empty()) {
        if (more) for (Errand& o : watching_.errands) if (!o.over && o.kind == Errand::Strike && o.foe == foe) {         // one more for the same thing
            for (int i : o.who) if (std::find(d.who.begin(), d.who.end(), i) == d.who.end()) d.who.push_back(i), d.men += b->companies[size_t(i)].men, d.machines += b->companies[size_t(i)].vehiclesRunning();
            d.what += ", beside " + names(g, o.who);
            o.over = true, o.told = -1;
        }
        note(b->tick, "You: " + d.what, 0, d.at), errand(g, std::move(d));
    }
    if (guns) gunsOn(g, e.x / 10, e.y / 10);
    this->stay();
}
void Ui::sendTo(app::Game& g, Spot to) {
    const Battle& b = *g.now();
    auto who = able(g);
    if (who.empty()) return;
    int stuck = 0, hidden = 0, inf = 0;
    double most = 0;
    for (auto& s : formation(b, who, to.x - g.scene.x, to.y - g.scene.y)) {
        const Company& c = g.now()->companies[size_t(s.company)];
        double x = s.x, y = s.y;
        if (infront(c) && !armoured(c)) ++inf, hidden += toCover(b, x, y);
        most = std::max(most, std::hypot(x - c.x / 10.0, y - c.y / 10.0));
        if (!g.order(s.company, Order::Move, g.scene.x + x, g.scene.y + y) && !g.order(s.company, Order::Move, to.x, to.y)) ++stuck;
    }
    if (stuck < int(who.size())) sound::play(sound::Cue::Pencil);
    if (stuck) { refusal_ = stuck == int(who.size()) ? "They cannot get there" : say("%d of them cannot get there", stuck), refusedAt_ = -1; if (stuck == int(who.size())) return; }
    Errand d;
    d.kind = Errand::Go, d.who = who, d.since = b.tick, d.at = to;
    const auto c = b.ground.coverAt(int32_t(to.x - g.scene.x), int32_t(to.y - g.scene.y));
    d.what = names(g, who) + (who.size() == 1 ? " goes " : " go ") + place(g, int32_t(to.x - g.scene.x), int32_t(to.y - g.scene.y)) + ", " + far_(most) + (hidden && hidden == inf ? c == Buildings ? ", into the houses" : ", into cover" : inf ? ", open ground" : "");
    errand(g, std::move(d)), stay();
}
// A battery's smoke or dive bombers sent elsewhere, companies called back: one word for the strip.
void Ui::errand(app::Game& g, Errand d) {
    auto& all = watching_.errands;
    std::erase_if(all, [&](const Errand& o) { return o.over || (o.kind != Errand::Guns && !d.who.empty() && std::all_of(o.who.begin(), o.who.end(), [&](int i) { return std::find(d.who.begin(), d.who.end(), i) != d.who.end(); })); });
    for (Errand& o : all) if (o.kind != Errand::Guns) std::erase_if(o.who, [&](int i) { return std::find(d.who.begin(), d.who.end(), i) != d.who.end(); });
    d.shown = time_;
    g.report("errand: " + d.what + (d.help.empty() ? "" : " / " + d.help));
    all.push_back(std::move(d));
    if (all.size() > 6) all.erase(all.begin());
    errands(g);
}
void Ui::stay() { watching_.follow = false, watching_.arm = false, lead_.free = true, lead_.flight.on = false; }           // he leads here: the map stays

// Once a minute: how far each has come, and its end.
void Ui::errands(app::Game& g) {
    const Battle& b = *g.before();
    for (Errand& d : watching_.errands) {
        if (d.over) continue;
        std::vector<int> left;
        int men = 0, machines = 0, near = INT_MAX, moving = 0;
        for (int i : d.who) if (size_t(i) < b.companies.size()) {
            const Company& c = b.companies[size_t(i)];
            men += c.gone() ? 0 : c.men, machines += c.gone() ? 0 : c.vehiclesRunning();
            if (c.gone() || c.state == State::Routed) continue;
            left.push_back(i), moving += c.moving || c.told.at >= 0 || !c.path.empty();
            near = std::min(near, int(std::hypot(c.x / 10.0 + g.scene.x - d.at.x, c.y / 10.0 + g.scene.y - d.at.y)));
        }
        const std::string price = d.machines - machines > 0 ? say(", %d of our tanks out", d.machines - machines) : d.men - men > 4 ? say(", %d men lost", d.men - men) : "";
        auto end = [&](std::string word, int mark, const std::string& how) {
            d.says = std::move(word), d.mark = mark, d.over = true, d.told = b.tick, d.shown = time_;
            if (how.empty()) return;
            note(b.tick, how + price, mark, d.at), g.report("came of it: " + how + price);
        };
        if (d.kind == Errand::Guns) {
            int hit = 0, ran = 0, down = 0;
            for (auto& [i, was] : d.under) if (size_t(i) < b.companies.size()) { const Company& c = b.companies[size_t(i)]; hit += std::max(0, was - c.men), ran += c.gone() || c.state == State::Routed || c.state == State::Withdrawing, down += !c.gone() && c.suppression >= 500; }
            const std::string word = ran ? say("%d %s", ran, ran == 1 ? "breaks" : "break") : down ? say("%d pinned", down) : hit > 9 ? say("about %d men", (hit + 5) / 10 * 10) : "no effect seen";
            if (b.tick < d.since) d.says = "from " + clock(d.since);
            else if (b.tick < d.until) d.says = word, d.mark = ran || down || hit > 9 ? 1 : 0;
            else end(word, ran || down || hit > 9 ? 1 : 0, "Our shells " + words_.at(d.at.x, d.at.y) + ": " + (hit > 9 ? say("about %d men hit", (hit + 5) / 10 * 10) : "hardly anybody hit that we know of") + (ran ? say(", %d %s given way", ran, ran == 1 ? "company has" : "companies have") : ""));
            continue;
        }
        if (left.empty()) { end("beaten off", 2, d.kind == Errand::Strike ? "Your attack is beaten off: " + names(g, d.who) + (d.who.size() == 1 ? " has" : " have") + " broken" : ""); continue; }
        if (d.kind == Errand::Go) { if (moving) d.says = near > 150 ? far_(near) + " to go" : "arriving"; else end("in place", 1, ""); continue; }
        if (d.foe < 0 || size_t(d.foe) >= b.companies.size()) { d.over = true; continue; }
        const Company& e = b.companies[size_t(d.foe)];
        const std::string him = foeName(g, d.foe);
        if (!e.gone() && e.seen >= 300) {
            d.at = {g.scene.x + e.x / 10.0, g.scene.y + e.y / 10.0}, d.lastSeen = b.tick;
            // The word wears off after ten minutes, the order does not; and whoever has reached his place while the enemy has moved goes after him.
            if (Battle* now = b.tick - d.called >= kWordLasts - 1 ? g.orders() : nullptr) { d.called = b.tick; for (int i : left) if (now->companies[size_t(i)].held) now->call(i, Word::FireAt, d.foe); }
        }
        const std::string by = b.tick - d.since < 3 ? " before the order has reached them" : " before " + names(g, left);         // what happens in the same minute is not theirs
        if (e.gone()) { end("destroyed", 1, "The " + him + " is no more" + (b.tick - d.since < 3 ? "" : ": " + names(g, left))); continue; }
        if (e.state == State::Routed) { end("he runs", 1, "The " + him + " breaks" + by); continue; }
        if (e.state == State::Withdrawing) { end("he falls back", 1, "The " + him + " falls back" + by); continue; }
        if (b.tick - std::max(d.since, d.lastSeen) > 8) { end("out of sight", 0, "Nobody sees the " + him + " any more"); continue; }
        const Effect f = effect(g, d.foe);
        const bool fires = std::any_of(left.begin(), left.end(), [&](int i) { return b.companies[size_t(i)].fired && b.companies[size_t(i)].target == d.foe; });
        d.mark = f.much > 1 ? 1 : 0;
        const bool held = std::all_of(left.begin(), left.end(), [&](int i) { return b.companies[size_t(i)].state == State::Stalled; });
        const std::string he = f.word == "pinned" ? "he is pinned" : f.word == "heads down" ? "he keeps his head down" : f.word == "loses men" ? "he loses men" : f.word == "goes on" ? "he fires on" : f.word == "no effect" ? "no effect yet" : f.word;
        d.says = held ? "stopped by his fire" : !fires && moving ? far_(near) + " to go" : he + (moving && near > 150 ? ", " + far_(near) + " to go" : "");
        if (held) d.mark = 2;
        d.says += price;
    }
    std::erase_if(watching_.errands, [&](const Errand& d) { return d.over && (d.told < 0 || b.tick - d.told > 15) && time_ - d.shown > 20; });
}

// ---- Who fires at whom ---------------------------------------------------------------------------------------------------
void Ui::fireHour(const app::Game& g) {                         // each beat of the battle
    Watching& w = watching_;
    const Battle& b = *g.now();
    for (const Volley& v : b.volleys) {
        if (v.shooter < 0 || size_t(v.shooter) >= b.companies.size() || (v.target < 0 && !v.spread)) continue;
        Shots& a = w.aims[{v.shooter, v.target >= 0 ? v.target : -1 - (v.x / 200 * 1000 + v.y / 200)}];
        if (b.seconds() != a.beat) a.beat = b.seconds(), a.much = a.much * 0.6f;
        a.much += float(v.noise + v.men * 4) / 4096, a.tick = b.tick, a.when = time_, a.x = v.x, a.y = v.y;
        if (v.target >= 0) w.were.emplace(v.target, b.companies[size_t(v.target)].vehiclesRunning());
    }
    std::erase_if(w.aims, [&](auto& a) { return b.tick - a.second.tick > 2 || b.tick < a.second.tick; });
    std::erase_if(w.were, [&](auto& a) { return std::none_of(w.aims.begin(), w.aims.end(), [&](auto& o) { return o.first.second == a.first; }); });
}
void Ui::drawFire(Paint& p, app::Game& g) {
    fireHour(g);
    const Battle& b = *g.now();
    const float s = p.s;
    const bool all = aimKey_ || aimsOn_;
    auto mine = [&](int i) { return i >= 0 && (i == g.hovered || std::find(g.selected.begin(), g.selected.end(), i) != g.selected.end()); };
    if (!all && g.selected.empty() && g.hovered < 0) return;
    std::map<int, uint32_t> hit;                                // who is fired at, for the word
    std::set<int64_t> stubs;
    std::set<int> nameless;
    int drawn = 0;
    for (auto& [who, a] : watching_.aims) {
        const auto [i, j] = who;
        if (size_t(i) >= b.companies.size() || j >= int(b.companies.size()) || (!all && !mine(i) && !mine(j))) continue;
        const Company& c = b.companies[size_t(i)];
        const bool ours = c.side == g.player;
        const Spot from = where(g, i), to = j >= 0 ? where(g, j) : Spot{g.scene.x + a.x, g.scene.y + a.y};
        const float strong = std::clamp(std::sqrt(a.much / 12), 0.25f, 1.0f), fresh = b.tick - a.tick > 0 ? 0.55f : 1.0f;
        const uint32_t ink = alpha(ours ? kBlue : kRed, fresh * (mine(i) || mine(j) ? 0.95f : 0.65f));
        const Text::Pen pen{ink, alpha(kHalo, 0.55f * fresh), 1.1f * s, 0, false};
        const double l = std::hypot(to.x - from.x, to.y - from.y);
        if (l < 1 || ++drawn > 160) continue;
        if (!ours && (c.gone() || c.seen < 300)) {              // his, and nobody has seen him: only from where it comes, roughly
            if (j < 0) continue;
            const double turn = std::round(std::atan2(from.y - to.y, from.x - to.x) / 0.3926991) * 0.3926991, out = std::min(260.0, std::max(90.0, 46 * s * p.metresPerPixel()));
            if (!stubs.insert(int64_t(j) * 64 + int64_t(std::lround(turn / 0.3926991)) + 32).second) continue;
            const Spot far{to.x + std::cos(turn) * out, to.y + std::sin(turn) * out}, near{to.x + std::cos(turn) * out * 0.3, to.y + std::sin(turn) * out * 0.3};
            Text::Pen dashed = pen;
            dashed.dash = 5 * s;
            p.arrow(p.path({far, near}), 1.0f * s, 1.6f * s, 8 * s, dashed);
            if (const Pixel q = p.at(far); q.ok && nameless.insert(j).second) p.sign(q.x, q.y - 3 * s, "unseen", 11, kRed, Centre, kHalo);
            hit.emplace(j, kRed);
            continue;
        }
        const double cut = std::min(0.25, 14 * s * p.metresPerPixel() / l);       // not into the counters
        const double by = 2.6 * s * p.metresPerPixel() / l, sx = (to.y - from.y) * by, sy = (from.x - to.x) * by;       // each to its right: two that fire at one another have two lines
        const Spot u{from.x + (to.x - from.x) * cut * 0.5 + sx, from.y + (to.y - from.y) * cut * 0.5 + sy}, v{to.x - (to.x - from.x) * cut + sx, to.y - (to.y - from.y) * cut + sy};
        p.arrow(p.path({u, v}), 0.8f * s, (0.9f + 1.9f * strong) * s, (6 + 5 * strong) * s, pen);
        if (j >= 0) hit.emplace(j, ours ? kBlue : kRed);
    }
    for (auto& [j, ink] : hit) {
        const Company& c = b.companies[size_t(j)];
        if (c.side != g.player && c.seen < 300) continue;
        Effect e = effect(g, j);
        if (c.side == g.player && e.much < 2) e.word = state(c);         // of ours what they are doing, by their order; of his what the fire does
        Pixel q = p.at(where(g, j));
        for (auto& m : g.marks) if (m.company == j) q = {(m.x0 + m.x1) / 2, m.y1, true};
        if (q.ok) label(p, {{q.x, q.y + 23 * s, true}, {q.x + 46 * s, q.y - 2 * s, true}, {q.x - 46 * s, q.y - 2 * s, true}, {q.x, q.y - 36 * s, true}}, e.word, c.side == g.player ? e.much > 1 ? kRed : kInk : e.much > 1 ? kWell : kInk, true);
    }
}
// What a right click here would do, beside the pointer.
bool Ui::aimTag(const app::Game& g, std::string& a, std::string& b, uint32_t& ink) {
    if (tool_ != Tool::None || busy() || g.hovered < 0) return false;
    const Company& c = g.before()->companies[size_t(g.hovered)];
    const auto who = able(g);
    if (who.empty() || c.side == g.player || own(g, g.hovered)) return false;
    if (g.hovered != aimed_.foe || aimed_.who != who || time_ - aimed_.at > 1) {
        aimed_ = {g.hovered, who, time_, ""};
        const Assault w = attackOn(*g.now(), who, g.hovered);
        int in = 0, from = 0, metres = 0, shell = 0;
        for (const Blow& o : w.blows) in += o.how <= Blow::Close, from += o.how == Blow::From || o.how == Blow::Stay, shell += o.how == Blow::Shell, metres = std::max(metres, o.how == Blow::Shell ? 0 : o.metres);
        std::string& t = aimed_.says;
        if (in) t = say("%d go%s in", in, in == 1 ? "es" : "");
        if (from) t += (t.empty() ? "" : ", ") + say("%d fire%s from %s", from, from == 1 ? "s" : "", far_(metres).c_str());
        if (shell) t += (t.empty() ? "" : ", ") + say("%d shell%s it", shell, shell == 1 ? "s" : "");
        if (w.bites) t += "; it can knock out our tanks";
        else if (w.useless.size() == who.size()) t = "they have nothing that hurts tanks";
    }
    a = "Attack the " + foeName(g, g.hovered), b = aimed_.says, ink = kRed;
    return true;
}
}  // namespace ui
