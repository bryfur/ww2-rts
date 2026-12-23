// How hard an attack is meant and when it begins, on the slip of the armies in hand; Stop, and Start again; and the slip that says why one has stopped, what it has cost and
// what can be done now. The rules are campaign/strike.cpp.
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>

namespace ui {
using namespace campaign;
constexpr int kStaff = app::Game::kStaffKey;
constexpr float kWide = 336, kEdge = 12;
static const char* const kHard[] = {"careful", "steady", "at any price"};
static std::string bare(const std::string& s) { return s.substr(0, s.find(" (")); }
static std::string days(int n) { return n == 1 ? "a day" : say("%d days", n); }
static std::string many(int n, const char* one) { return say("%d %s%s", n, one, n == 1 ? "" : "s"); }
static int64_t about(int64_t n) { return n < 1000 ? (n + 25) / 50 * 50 : n < 10000 ? (n + 50) / 100 * 100 : (n + 500) / 1000 * 1000; }
static std::string brief(int hour) { const std::string s = dateOf(hour / 24); return s.substr(0, s.find(' ') + 4) + say(", %02d:00", hour % 24); }        // 3 Sep, 05:00
static std::string day(int hour) { const std::string s = dateOf(hour / 24); return s.substr(0, s.rfind(' ')) + say(", %02d:00", hour % 24); }

bool Ui::holdsFront(const app::Game& g, int h) const {
    const Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(h)];
    return (q.orderIn >= 0 && q.order.against) || (q.orderIn < 0 && c.painted(q) && q.running.against);
}
std::vector<int> Ui::attackers(const app::Game& g) const {
    std::vector<int> out;
    for (auto& w : inHand(g)) {
        const Hq& q = g.war->hqs[size_t(w.hq)];
        if (!pencils_.count(w.hq) && !q.held && !q.prepared) continue;
        const Directive d = directive(g, w.hq);
        if (d.stance == Stance::Attack && d.objective >= 0 && (d.against || holdsFront(g, w.hq) || g.war->waits || g.war->striking(q))) out.push_back(w.hq);
    }
    return out;
}

// "4th Army: the way is open. ..." under a slip that says "4th Army" already; and what the two answers say anyway.
static std::string shorter(std::string t) {
    if (const size_t i = t.find(": "); i < 40 && t.find('.') > i) t = capital(t.substr(i + 2));
    if (const size_t i = t.find(", and it does not go far without them"); i != t.npos) t.erase(i, 37);
    return t;
}

// How his attack stands, for a row: "72 km to go, 1,200 men lost". By its phase alone.
std::string Ui::strikeState(const app::Game& g, int h) const {
    const Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(h)];
    const int near = c.togo(h);
    const std::string at = (near < 0 ? std::string("nobody left") : near <= 1 ? "before it" : say("%d km to go", near * 8)) + (q.total >= 50 ? ", " + thousands(about(q.total)) + " men lost" : q.total ? ", hardly a man lost" : "");
    switch (q.phase) {
    case Hq::Signed: case Hq::Gathers: return q.running.begins > c.hour ? "Begins on " + day(q.running.begins) : "About to begin";
    case Hq::Goes: return at;
    case Hq::Halted: return q.began < 0 ? "Halted by your order" : "Halted, " + at;
    case Hq::Rests: return "Rests until " + day(q.running.begins) + ", " + at;
    case Hq::Stands: return q.began < 0 ? "Cannot begin" : "Has stopped, " + at;
    default: return "";
    }
}

// ---- What it means ---------------------------------------------------------------------------------------------------
// What stands in the way of a price, before he signs and when it has stopped. Empty: nothing the staff knows of.
static std::string hopeless(const Campaign::Reckoning& r) {
    if (!r.odds || r.odds >= std::max(r.needs, 90)) return "";
    auto one = [](int v) { return say("%.1f to 1", (v >= 100 ? v : 10000.0 / v) / 100); };
    const std::string there = "On the way there is a place where " + (r.odds >= 110 ? "all who go are only " + one(r.odds) : r.odds >= 91 ? std::string("he is as strong as all who go") : "he is " + one(r.odds) + " against all who go");
    if (r.odds >= r.needs) return there + ". They would hardly get through.";
    return there + (r.needs >= 110 && r.odds >= 91 ? ". At this price they ask for " + one(r.needs) + ": they would stop before it." : ". At this price they do not attack it: they would stop before it.");
}

// Worked out once for an hour and an order: the picture asks every time it is drawn.
const Ui::StrikeWords& Ui::strikeWords(Paint& p, const app::Game& g, const std::vector<int>& list, float width) {
    const Campaign& c = *g.war;
    std::vector<int64_t> key{c.hour, c.version, int64_t(width)};
    for (int h : list) {
        const Directive d = directive(g, h);
        const Hq& q = c.hqs[size_t(h)];
        for (int64_t v : {int64_t(h), int64_t(d.objective), int64_t(d.price), int64_t(d.begins), int64_t(d.many), int64_t(d.against), int64_t(pencils_.count(h)), int64_t(q.orderIn), int64_t(q.phase), int64_t(q.ended)}) key.push_back(v);
        for (int i : under(g, h)) { const Unit& u = c.units[size_t(i)]; key.push_back(int64_t(i) * 64 + u.held + 2 * u.goes + 4 * u.spare + 8 * (u.post >= 0) + 16 * (u.train != Rail::None)); }          // he may have taken one out while the clock stands
        key.insert(key.end(), d.axis.begin(), d.axis.end());
    }
    if (key == strikeFor_) return strikeWords_;
    strikeFor_ = std::move(key), strikeWords_ = {};
    StrikeWords& w = strikeWords_;
    auto add = [&](const std::string& t, bool red = false) { for (auto& l : p.wrap(t, 12.5f, width)) w.facts.push_back(l), w.red.push_back(red); };
    std::vector<Directive> orders;
    for (int h : list) orders.push_back(directive(g, h));
    const auto sent = c.sending(list, orders);
    const bool war = c.war(g.nation), one = list.size() == 1;
    int stay = 0, foe = 0, longest = 0, lose = 0, ready = 0, open = 0, all = 0, going = 0;
    float after = 0, before = 0, km = 0;
    double shells = 0, rest = 0;
    std::string bad;
    bool drafts = false, pending = false, pencil = false;       // drafts: something is still to be signed or told off
    for (size_t k = 0; k < list.size(); ++k) {
        const int h = list[k];
        const Hq& q = c.hqs[size_t(h)];
        const bool mine = pencils_.count(h) > 0, told = c.toldOff(q) && q.running.objective == orders[k].objective;           // the same attack at another price: who goes is settled
        const auto it = sent.find(h);
        const std::vector<int> who = told ? c.goers(h) : it != sent.end() ? it->second.go : c.everybody(h);
        pencil |= mine, drafts |= mine || !told, pending |= !told && it == sent.end() && holdsFront(g, h), open += it == sent.end() && !holdsFront(g, h);
        if (it != sent.end()) stay += int(it->second.stay.size()), before = std::max(before, it->second.before), after = std::max(after, it->second.after);
        const auto r = c.reckon(h, orders[k], who);
        const std::string name = one ? "" : bare(q.name) + ": ";
        if (who.empty() && war && it != sent.end()) bad += (bad.empty() ? "" : " ") + name + "Nobody can be spared from its front now.";
        else if (const std::string no = hopeless(r); war && !no.empty()) bad += (bad.empty() ? "" : " ") + name + no;
        w.go += int(who.size()), foe += r.foe, longest = std::max(longest, r.days), lose += r.men, km = std::max(km, r.km), going += told && (q.phase == Hq::Goes || q.phase == Hq::Rests);
        w.told |= told, w.fronts += it != sent.end() || holdsFront(g, h);
        w.limit += told ? c.limit(h, orders[k].price, q.phase == Hq::Stands) : r.limit;        // let go on after it has stopped, it pays anew
        const Spot at = base(g, h).at;
        for (int i : who) { const Unit& u = c.units[size_t(i)]; const Spot s = spot(g, u.cell); w.men += u.men, shells += c.stores(u), rest += u.cohesion, ready += std::hypot(s.x - at.x, s.y - at.y) < 45e3; }
        for (int i : under(g, h)) all += !c.types[size_t(c.units[size_t(i)].type)].local;
    }
    const Hq& q = c.hqs[size_t(list[0])];
    if (!pencil && one && q.orderIn >= 0) return w;             // the slip says when it is there
    if (!pencil && one && q.phase && q.phase != Hq::Signed) {   // it has been signed: how it stands
        const std::string holds = stay ? say(" %d divisions hold the front, a battalion for %.1f km.", stay, after) : "";
        if (q.phase == Hq::Stands) return add(q.said.empty() ? strikeState(g, list[0]) + "." : q.said, true), w;
        add(strikeState(g, list[0]) + (q.phase == Hq::Goes && !q.total ? ", nobody lost yet" : "") + (w.limit && q.phase != Hq::Gathers && q.began >= 0 ? "; it stops at " + thousands(about(w.limit)) : "") + "." + (q.phase == Hq::Gathers ? say(" %d divisions gather for it.", w.go) : "") + (q.phase == Hq::Halted && q.began < 0 ? q.running.against ? " Nobody goes, and whoever had gathered returns to his post." : " It stays where it is." : ""));
        if (q.phase == Hq::Goes && q.by >= 0) add((c.hour > q.by + 12 ? "Its staff thought it would be there on " : "Its staff expects to be there on ") + day(q.by).substr(0, day(q.by).find(',')) + ".");
        if (!holds.empty()) add(holds.substr(1));
        return w;
    }
    if (!pencil && !drafts && !one) {                           // how each gets on is on its row
        if (stay) add((going ? say("%d divisions attack, ", w.go) : say("%d divisions are out for it, ", w.go)) + say("%d hold the front: a battalion for %.1f km.", stay, after), after > 6);
        return w;
    }
    if (pending) return add("Its front is not manned yet. Who goes and who holds it is settled when it is."), w;
    if (!w.go) { if (!bad.empty()) add(bad, true); return w; }
    const int others = all - w.go - stay;                       // new ones, some on a train, some he has sent elsewhere himself
    if (stay && !war) add("Some of them keep the front they hold, the others go: the more, the higher the price.");
    else if (stay) add((w.go == 1 ? "One division goes, " : say("%d divisions go, ", w.go)) + say("%d hold the front: a battalion for %.1f km now, then for %.1f.", stay, before, after) + (others > 0 && !open ? say(" %d more are not with it yet, or elsewhere.", others) : ""), after > 6);
    else if (open && war) add(w.go == 1 ? "Its one division goes, nobody stays." : say("All %d divisions go, nobody stays behind.", w.go));
    if (war || foe) add(say("%d km, ", int(km + 0.5)) + (foe ? many(foe, "division") + " known on the way. " + capital(days(longest)) + ", " + (lose < 100 ? "few men" : thousands(about(lose)) + " to " + thousands(about(lose * 5 / 2)) + " men") + (one ? ", its staff thinks." : ", their staffs think.") : "nobody known on the way: about " + days(longest) + "."));
    if (!bad.empty()) add(bad, true);
    if (war && (ready < w.go || shells / w.go < 800 || rest / w.go < 800)) add((ready < w.go ? say("%d of the %d are near by. ", ready, w.go) : std::string()) + (shells / w.go < 800 || rest / w.go < 800 ? say("Shells and bread %d %%, order %d %%.", int(shells / w.go / 10), int(rest / w.go / 10)) : std::string()));         // only what is not as it should be
    return w;
}

// It has begun: there is no hour to set any more.
static bool under_way(const app::Game& g, const std::vector<int>& list) { return std::all_of(list.begin(), list.end(), [&](int h) { const Hq& q = g.war->hqs[size_t(h)]; return g.war->toldOff(q) && q.began >= 0; }); }

float Ui::strikeHeight(Paint& p, const app::Game& g, const std::vector<int>& list, float width) {
    if (list.empty()) return 0;
    const bool war = g.war->war(g.nation) && !under_way(g, list);
    return (float(strikeWords(p, g, list, width).facts.size()) * 15 + 8 + 27 + 15 + (war ? 27 : 0) + (counts(g, list) ? 27 : 0)) * p.s;
}

// One army out of its front, and nobody told off yet: he may say how many go.
bool Ui::counts(const app::Game& g, const std::vector<int>& list) const {
    if (list.size() != 1 || !g.war->war(g.nation)) return false;
    const Hq& q = g.war->hqs[size_t(list[0])];
    return g.war->painted(q) && q.running.against && !g.war->toldOff(q) && (q.orderIn < 0 || pencils_.count(list[0]));
}
std::string Ui::priceWords(const std::vector<int>& list, const app::Game& g, const StrikeWords& w) const {
    const Directive::Price price = directive(g, list[0]).price;
    for (int h : list) if (directive(g, h).price != price) return "Each at its own price";
    if (price == Directive::Any) return "Goes on until its divisions can no more";
    if (!w.limit || !w.men) return std::string("Stops when a ") + (price == Directive::Careful ? "twentieth" : "tenth") + " of those who go are lost";
    return "Stops when " + thousands(about(w.limit)) + (w.told ? " men are lost in all" : " of " + thousands(about(w.men)) + " men are lost");
}

float Ui::strikeRows(Paint& p, app::Game& g, const std::vector<int>& list, float x, float r, float y) {
    if (list.empty()) return y;
    const Campaign& c = *g.war;
    const float s = p.s;
    const StrikeWords w = strikeWords(p, g, list, r - x);
    y += 10 * s;
    for (size_t i = 0; i < w.facts.size(); ++i) p.sign(x, y, w.facts[i], 12.5f, w.red[i] ? kRed : kInk), y += 15 * s;
    y -= 5 * s;
    const Directive d = directive(g, list[0]);
    auto set = [this, &g, list](auto change) { return [this, &g, list, change] { remember(); for (int h : list) change(pencil(g, h)); }; };
    // How hard: a price in men, and what odds they wait for.
    const float left = x + 62 * s;
    static const float edge[] = {0, 0.31f, 0.58f, 1};
    p.sign(x, y + 14.5f * s, "How hard", 12.5f, kFaint);
    static const char* const many_[] = {"Few go. ", "", "As many go as the front can spare at the worst. "};
    static const char* const why[] = {"They attack where they are strong enough by the rules of their own staffs", "They attack at two thirds of the odds their own staffs would ask for", "They attack at any odds, and nobody waits for his neighbours"};
    for (int i = 0; i < 3; ++i) {
        bool all = true;
        for (int h : list) all &= directive(g, h).price == Directive::Price(i);
        const Rect k{left + edge[i] * (r - left + 4 * s), y, left + edge[i + 1] * (r - left + 4 * s) - 4 * s, y + 21 * s};
        const auto change = set([i, free = !w.told](Directive& o) { o.price = Directive::Price(i); if (free) o.many = 0; });
        button(p, k, kHard[i], 0, all, [this, change, i] { price_ = Directive::Price(i), change(); }, kBlue, say("hard:%d", i));
        if (over(k)) hint_ = (w.fronts && !w.told && !d.many ? std::string(many_[i]) : std::string()) + why[i];
    }
    y += 27 * s;
    p.sign(x, y + 6 * s, priceWords(list, g, w), 12, kFaint), y += 15 * s;
    if (counts(g, list)) {
        const auto sent = c.sending(list, {d});
        const auto it = sent.find(list[0]);
        const int now = it == sent.end() ? 0 : int(it->second.go.size()), all = now + (it == sent.end() ? 0 : int(it->second.stay.size()));
        p.sign(x, y + 14.5f * s, "How many", 12.5f, kFaint);
        p.type((left + r - 48 * s) / 2, y + 15 * s, say(d.many ? "%d of %d go" : "%d of %d, by the price", now, all), 13, kBlue, Centre);
        button(p, {r - 44 * s, y, r - 24 * s, y + 21 * s}, "-", 0, false, now > 1 ? std::function<void()>(set([now](Directive& o) { o.many = int16_t(now - 1); })) : std::function<void()>{}, kBlue, "many:less");
        button(p, {r - 20 * s, y, r, y + 21 * s}, "+", 0, false, now + 1 < all ? std::function<void()>(set([now](Directive& o) { o.many = int16_t(now + 1); })) : std::function<void()>{}, kBlue, "many:more");
        y += 27 * s;
    }
    if (!c.war(g.nation) || under_way(g, list)) return y;
    // When: at once, or at an hour for all of them.
    int with = 0;                                               // until the last of them has it, and as long again to gather
    for (int h : list) with = std::max(with, c.consider(h, directive(g, h)).arrives);
    const int dawn = [&] { int h = c.hour + with + std::max(4, with); while (h % 24 != 5) ++h; return h; }(), then = d.begins;
    const bool once = then <= c.hour;
    p.sign(x, y + 14.5f * s, "When", 12.5f, kFaint);
    button(p, {left, y, left + 62 * s, y + 21 * s}, "at once", 0, once, set([](Directive& o) { o.begins = -1; }), kBlue, "when:once");
    const Rect k{left + 66 * s, y, r - 48 * s, y + 21 * s};
    button(p, k, once ? "at dawn" : brief(then).c_str(), 0, !once, set([dawn](Directive& o) { o.begins = dawn; }), kBlue, "when:dawn");
    if (over(k)) hint_ = "They gather at the front first, and go in together";
    button(p, {r - 44 * s, y, r - 24 * s, y + 21 * s}, "-", 0, false, !once && then - 24 >= dawn ? std::function<void()>(set([](Directive& o) { o.begins -= 24; })) : std::function<void()>{}, kBlue, "when:less");
    button(p, {r - 20 * s, y, r, y + 21 * s}, "+", 0, false, set([dawn](Directive& o) { o.begins = o.begins < dawn ? dawn + 24 : o.begins + 24; }), kBlue, "when:more");
    return y + 27 * s;
}

bool Ui::strikeButton(Paint& p, app::Game& g, const std::vector<int>& list, Rect ok) {
    const Campaign& c = *g.war;
    std::vector<int> run, still;
    for (int h : list) if (const Hq& q = c.hqs[size_t(h)]; c.striking(q) && q.orderIn < 0) (q.phase == Hq::Halted || q.phase == Hq::Stands ? still : run).push_back(h);
    if (run.empty() && still.empty()) return false;
    const bool stop = !run.empty(), before = std::all_of(run.begin(), run.end(), [&](int h) { return c.hqs[size_t(h)].began < 0; });
    const float s = p.s, l = std::max(1.0f, s);
    p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(kRed, over(ok) ? 0.18f : 0.07f)), p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, kRed), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, l, alpha(kRed, 0.7f));
    p.type((ok.x0 + ok.x1) / 2, ok.y0 + 19 * s, stop ? "Stop" : "Start again", 16, kRed, Centre);
    if (over(ok)) hint_ = stop ? before ? "Nobody goes yet, and the plan is kept" : "They halt where they are, and the plan is kept" : "They go on with the same plan";
    hots_.push_back({ok, [this, &g, stop, before, all = stop ? run : still] {
        std::string who;
        Spot at{};
        for (int h : all) {
            const Hq& q = g.war->hqs[size_t(h)];
            if (stop) g.war->pause(h); else g.war->resume(h);
            who += (who.empty() ? "" : h == all.back() ? " and " : ", ") + bare(q.name), at.x += base(g, h).at.x / double(all.size()), at.y += base(g, h).at.y / double(all.size());
        }
        news_.push_back({g.war->hour, who + (stop && before ? all.size() == 1 ? " does not go yet. The plan is kept." : " do not go yet. The plan is kept." : stop ? all.size() == 1 ? " halts where it is. The plan is kept." : " halt where they are. The plan is kept." : all.size() == 1 ? " goes on." : " go on."), 0, 1, true, at});
        g.report((stop ? "stopped: " : "started: ") + who), sound::play(sound::Cue::Stamp);
    }, {}, stop ? "button:Stop" : "button:Again"});
    return true;
}

// ---- It has stopped -----------------------------------------------------------------------------------------------------
void Ui::strikeAnswer(app::Game& g, int h, Campaign::After what) {
    Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(h)];
    const int with = what == Campaign::After::Reserve ? int(c.more(h).size()) : 0;
    c.answer(h, what), pencils_.erase(h), course_ = -1;
    const std::string said = what == Campaign::After::Through ? q.name + " sends those on wheels ahead." : what == Campaign::After::Cover ? q.name + " covers its flank, and goes on." : what == Campaign::After::Leave ? q.name + " goes on as before." : q.name + (q.phase == Hq::Rests ? " rests until " + day(q.running.begins) + ", and goes on." : q.phase != Hq::Goes ? " holds this line." : with ? " goes on, with " + many(with, "more division") + "." : std::string(" goes on, ") + kHard[q.running.price] + ".");          // what has become of it, not what he pressed
    news_.push_back({c.hour, said, 0, 1, true, base(g, h).at}), sound::play(sound::Cue::Stamp), g.report("answer: " + said);
}

void Ui::strikeSheet(Paint& p, app::Game& g) {
    Campaign& c = *g.war;
    const int a = askAt_;
    const Hq& q = c.hqs[size_t(a)];
    const bool way = q.phase == Hq::Goes, there = !way && q.phase != Hq::Stands;           // a question on its way; over: it holds its front
    const auto list = askers(g);
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, inner = w - 28 * s;
    const auto said = p.wrap(shorter(plain(q.said)), 13.5f, inner);
    // What it cost against what was thought, and how those are who went.
    const auto who = there ? under(g, a) : c.goers(a);
    int n = 0;
    double shells = 0, rest = 0;
    for (int i : who) if (const Unit& u = c.units[size_t(i)]; u.inField()) ++n, shells += c.stores(u), rest += u.cohesion;
    const bool some = n > 0;
    n = std::max(1, n);
    const auto most = c.reckon(a, [&] { Directive d = q.running; d.price = Directive::Any; return d; }(), there ? std::vector<int>{} : who);
    const int took = q.began > 0 ? std::max(1, (c.hour - q.began + 12) / 24) : 1;
    std::string cost = q.began < 0 ? "" : "In " + days(took) + " " + (q.total < 50 ? "hardly a man" : thousands(about(q.total)) + " men") + " lost.";
    if (q.by >= 0 && q.began >= 0 && !way) cost += " Its staff had thought of " + (q.reckoned < 100 ? std::string("few") : thousands(about(q.reckoned)) + " to " + thousands(about(q.reckoned * 5 / 2))) + ", and of " + day(q.by).substr(0, day(q.by).find(',')) + ".";
    if (some && (!way || shells / n < 700 || rest / n < 700)) cost += say(" Shells and bread %d %%, order %d %%.", int(shells / n / 10), int(rest / n / 10));
    if (!there && !way && some) {                                       // who stands before them, as far as anybody has told him
        int foe = 0, small = 0;
        bool works = false;
        for (auto& [i, k] : seen_) if (c.enemies(g.nation, k.nation) && k.cell >= 0) for (int w : who) if (const Unit& u = c.units[size_t(w)]; u.inField() && c.ground->apart(u.cell, k.cell) <= 2) { ++(k.brigade ? small : foe), works |= c.enemies(g.nation, c.law[size_t(k.cell)]) && c.fort(k.cell) > 20; break; }
        const std::string they = (foe ? many(foe, "enemy division") : "") + (foe && small ? " and " : "") + (small ? many(small, foe ? "brigade" : "enemy brigade") : "");
        cost += foe + small ? " " + they + (foe + small == 1 ? " is" : " are") + " known close before them" + (works ? ", with works" : "") + "." : " Nobody is known close before them.";
        if (const std::string no = hopeless(most); !no.empty()) cost += " " + no;
    }
    const auto facts = p.wrap(cost, 12.5f, inner);
    struct Choice { std::string word, price, name; std::function<void()> click; };
    std::vector<Choice> all;
    auto say_ = [this, &g, a](Campaign::After what) { return [this, &g, a, what] { strikeAnswer(g, a, what); }; };
    if (way && q.wants == Hq::Chance) {
        all.push_back({"The fast ones through it", "Those on wheels go ahead. Alone out there they can be cut off.", "strike:through", say_(Campaign::After::Through)});
        all.push_back({"They wait for the others", "Nobody is cut off, and he has time to close it.", "strike:leave", say_(Campaign::After::Leave)});
    } else if (way) {
        if (const int i = c.coverer(a); i >= 0) all.push_back({"Cover it", c.units[size_t(i)].name + " turns aside and holds there. The attack goes on without it.", "strike:cover", say_(Campaign::After::Cover)});
        all.push_back({"Go on all the same", "Nobody turns aside. If he comes through there he stands behind them.", "strike:leave", say_(Campaign::After::Leave)});
        all.push_back({"Halt", "They stop where they are until you say Start again.", "strike:halt", [this, &g, a] { g.war->pause(a), pencils_.erase(a); const std::string t = g.war->hqs[size_t(a)].name + " halts where it is. The plan is kept."; news_.push_back({g.war->hour, t, 0, 1, true, base(g, a).at}), sound::play(sound::Cue::Stamp), g.report("answer: " + t); }});
    } else if (there) {
        all.push_back({"Hold this front", "All its divisions have posts on it, the reserve behind them.", "strike:hold", say_(Campaign::After::Hold)});
        const Spot at = spot(g, q.cell);
        for (auto& [cell, km] : c.beyondGoal(a)) {
            Directive d = q.running;
            d.stance = Stance::Attack, d.objective = cell, d.price = price_, d.axis.clear(), d.begins = -1;
            const auto sent = c.sending({a}, {d});
            const auto it = sent.find(a);
            const auto k = c.reckon(a, d, it == sent.end() ? std::vector<int>{} : it->second.go);
            all.push_back({"On to " + c.place(cell), say("%d km, ", km) + (k.foe ? many(k.foe, "division") + " known on the way" : "nobody known on the way") + ". " + (it == sent.end() ? "" : say("%zu divisions go, %zu hold.", it->second.go.size(), it->second.stay.size())), "strike:on:" + c.place(cell), [this, &g, a, d] {
                g.war->answer(a, Campaign::After::Hold), pencils_.erase(a);
                const Reply r = g.war->direct(a, d);
                if (!r) { refusal_ = capital(campaign::words(r.answer)), refusedAt_ = -1; return; }
                const std::string t = g.war->hqs[size_t(a)].name + ": " + sentence(g, d);
                news_.push_back({g.war->hour, t, 0, 1, true, base(g, a).at}), sound::play(sound::Cue::Stamp), g.report("answer: " + t);
            }});
        }
        (void)at;
    } else {
        int64_t men = 0;
        for (int i : who) men += c.units[size_t(i)].inField() ? c.units[size_t(i)].men : 0;
        if (some) {
            const int price = q.running.price;
            if (price == Directive::Careful) all.push_back({"Go on, steady", say("They attack at worse odds, and stop when %s men more are lost.", thousands(about(int64_t(Campaign::share(Directive::Steady) * float(men)))).c_str()), "strike:harder", say_(Campaign::After::Harder)});
            all.push_back({price == Directive::Any ? "Go on all the same" : "Go on at any price", many(n, "division") + ", " + thousands(about(men)) + " men. They attack at any odds, and nothing stops them but themselves.", "strike:on", say_(Campaign::After::GoOn)});
            if (rest / n < 850 || shells / n < 700) all.push_back({"Rest two days, then go on", "Shells, bread and order come back as far as the railway lets them. He digs in meanwhile.", "strike:rest", say_(Campaign::After::Rest)});
        }
        if (const int m = int(c.more(a).size())) all.push_back({"Send " + many(m, "more division"), q.running.price == Directive::Any ? "From those who hold the front behind them, which gets thinner." : "From those who hold the front behind them, which gets thinner. The price counts anew.", "strike:more", say_(Campaign::After::Reserve)});
        all.push_back({"Hold this line", q.running.against ? "The front runs here now. All have posts on it, and the attack is over." : "They dig in where they are, and the attack is over.", "strike:hold", say_(Campaign::After::Hold)});
    }
    std::vector<std::vector<std::string>> prices;
    float rows = 0;
    for (auto& k : all) prices.push_back(p.wrap(k.price, 12, inner - 26 * s)), rows += 25 + 15 * float(prices.back().size());
    const float h = (44 + 14 + float(said.size()) * 17 + float(facts.size()) * 15 + 6 + rows + 48) * s, x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s, y0 = std::max(8 * s, y1 - h);
    slip_ = {x1 - w, y0, x1, y0 + h};
    const Laid laid = lay(p, 36);
    p.sheet(slip_, 36), p.t.box(slip_.x0, slip_.y0, slip_.x0 + 4 * s, slip_.y1, there || q.wants == Hq::Chance ? kBlue : kRed);
    hots_.push_back({slip_, {}, {}, "ask"});
    const float x = slip_.x0 + 16 * s, r = x1 - 12 * s;
    p.type(x, y0 + 26 * s, bare(q.name), 17), p.sign(r, y0 + 26 * s, list.size() > 1 ? say("%zu armies ask", list.size()) : q.ended == Hq::AtGoal && q.said.find(" has reached ") != std::string::npos ? "is there" : way ? "on its way" : there ? "its attack is over" : q.began < 0 ? "cannot begin" : "has stopped", 13, kFaint, Right);
    p.t.box(x, y0 + 34 * s, r, y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = y0 + 54 * s;
    for (auto& t : said) p.type(x, y, t, 13.5f, there || q.wants == Hq::Chance ? kInk : kRed), y += 17 * s;
    for (auto& t : facts) p.sign(x, y, t, 12.5f, kInk), y += 15 * s;
    y -= 4 * s;
    for (size_t i = 0; i < all.size(); ++i) {
        const Rect k{slip_.x0 + 8 * s, y, x1 - 6 * s, y + (23 + 15 * float(prices[i].size())) * s};
        p.t.box(k.x0, k.y0, k.x1, k.y1, over(k) ? kWash : alpha(kBlue, 0.06f)), p.t.frame(k.x0, k.y0, k.x1, k.y1, l, alpha(kBlue, over(k) ? 0.9f : 0.35f));
        p.type(x + 6 * s, y + 17 * s, all[i].word, 14, kBlue);
        for (size_t j = 0; j < prices[i].size(); ++j) p.sign(x + 6 * s, y + (32 + 15 * float(j)) * s, prices[i][j], 12, kInk);
        hots_.push_back({k, all[i].click, {}, all[i].name});
        y = k.y1 + 2 * s;
    }
    y += 8 * s;
    button(p, {x, y, x + 124 * s, y + 24 * s}, "Paint it myself", 0, false, [this, &g, a] { g.formations = {kStaff + a}, tool_ = Tool::WarAttack, sound::play(sound::Cue::Pencil); }, kBlue, "ask:paint");
    button(p, {r - 58 * s, y, r, y + 24 * s}, "Later", 0, false, [this, &g, list] { for (int k : list) { const Hq& o = g.war->hqs[size_t(k)]; askLater_.insert({k, o.wants == Hq::Nothing || o.wants == Hq::Begins ? -1 : o.asked}); } askClose(g), sound::play(sound::Cue::Slide); }, kInk, "ask:later");
}
}  // namespace ui
