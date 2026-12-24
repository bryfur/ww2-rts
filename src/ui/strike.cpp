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
static std::string itself(std::string t) {
    if (const size_t i = t.find(": "); i < 40 && t.find('.') > i) t = capital(t.substr(i + 2));
    if (const size_t i = t.find(", and it cannot go far without them"); i != t.npos) t.erase(i, 35);
    return t;
}

// How his attack stands, for a row: "72 km to go, 1,200 men lost". By its phase alone.
std::string Ui::strikeState(const app::Game& g, int h) const {
    const Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(h)];
    const int near = c.togo(h);
    const std::string at = (near < 0 ? std::string("no divisions left") : near <= 1 ? "just outside" : say("%d km to go", near * 8)) + (q.total >= 50 ? ", " + thousands(about(q.total)) + " men lost" : q.total ? ", light losses" : "");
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
// Whether they are strong enough for the hardest place they know of on the way, in one line. mood: 1 good, 0 even, -1 bad.
static std::string opinion(const Campaign::Reckoning& r, int& mood) {
    mood = r.odds >= 180 || !r.odds ? 1 : r.odds >= std::max(r.needs, 90) ? 0 : -1;
    if (!r.odds) return "Nobody is known to stand in the way";
    return mood > 0 ? "Strong enough to get through" : !mood ? "It may get through" : r.odds >= r.needs ? "Weak: it would hardly get through" : "Too weak: at this limit it stops halfway";
}
static std::string against(int odds) { return odds >= 110 ? say("%.1f to 1 for us", odds / 100.0) : odds >= 91 ? std::string("even") : say("%.1f to 1 against us", 100.0 / odds); }

// Worked out once for an hour and an order: the picture asks every time it is drawn.
const Ui::StrikeWords& Ui::strikeWords(Paint& p, const app::Game& g, const std::vector<int>& list, float width) {
    const Campaign& c = *g.war;
    std::vector<int64_t> key{c.hour, c.version, int64_t(width)};
    for (int h : list) {
        const Directive d = directive(g, h);
        const Hq& q = c.hqs[size_t(h)];
        for (int64_t v : {int64_t(h), int64_t(d.objective), int64_t(d.price), int64_t(d.begins), int64_t(d.many), int64_t(d.against.folded()), int64_t(pencils_.count(h)), int64_t(q.orderIn), int64_t(q.phase), int64_t(q.ended)}) key.push_back(v);
        for (int i : under(g, h)) { const Unit& u = c.units[size_t(i)]; key.push_back(int64_t(i) * 64 + u.held + 2 * u.goes + 4 * u.spare + 8 * (u.post >= 0) + 16 * (u.train != Rail::None)); }          // he may have taken one out while the clock stands
        key.insert(key.end(), d.axis.begin(), d.axis.end());
    }
    if (key == strikeFor_) return strikeWords_;
    strikeFor_ = std::move(key), strikeWords_ = {};
    StrikeWords& w = strikeWords_;
    auto add = [&](const std::string& t, bool red = false) { for (auto& l : p.wrap(t, 12.5f, width)) w.heads.push_back(""), w.facts.push_back(l), w.red.push_back(red); };
    auto fact = [&](const char* head, const std::string& t, bool red = false) { bool first = true; for (auto& l : p.lines(t, 12.5f, width - 62 * p.s)) w.heads.push_back(std::exchange(first, false) ? head : ""), w.facts.push_back(l), w.red.push_back(red); };
    std::vector<Directive> orders;
    std::vector<int> going_;                                    // all who go
    for (int h : list) orders.push_back(directive(g, h));
    const auto sent = c.sending(list, orders);
    const bool war = c.war(g.nation), one = list.size() == 1;
    int stay = 0, foe = 0, longest = 0, lose = 0, ready = 0, open = 0, all = 0, going = 0;
    float after = 0, before = 0, km = 0;
    double shells = 0, rest = 0;
    std::string bad;
    int worst = 0;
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
        if (who.empty() && war && it != sent.end()) bad += (bad.empty() ? "" : " ") + (one ? std::string() : bare(q.name) + ": ") + "No divisions can be spared from its front now.";
        else if (int m = 0; war) if (const std::string t = opinion(r, m); w.verdict.empty() || m < w.mood) w.verdict = one ? t : bare(q.name) + ": " + t, w.mood = m, worst = r.odds;
        w.go += int(who.size()), foe += r.foe, longest = std::max(longest, r.days), lose += r.men, km = std::max(km, r.km), going += told && (q.phase == Hq::Goes || q.phase == Hq::Rests);
        w.told |= told, w.fronts += it != sent.end() || holdsFront(g, h);
        w.limit += told ? c.limit(h, orders[k].price, q.phase == Hq::Stands) : r.limit;        // let go on after it has stopped, it pays anew
        const Spot at = base(g, h).at;
        going_.insert(going_.end(), who.begin(), who.end());
        for (int i : who) { const Unit& u = c.units[size_t(i)]; const Spot s = spot(g, u.cell); w.men += u.men, shells += c.stores(u), rest += u.cohesion, ready += std::hypot(s.x - at.x, s.y - at.y) < 45e3; }
        for (int i : under(g, h)) all += !c.types[size_t(c.units[size_t(i)].type)].local;
    }
    const Hq& q = c.hqs[size_t(list[0])];
    if (!pencil && one && q.orderIn >= 0) return w;             // the slip says when it is there
    if (!pencil && one && q.phase && q.phase != Hq::Signed) {   // it has been signed: how it stands
        const std::string holds = stay ? say(" %d divisions hold the front, one battalion per %.1f km.", stay, after) : "";
        if (q.phase == Hq::Stands) return add(q.said.empty() ? strikeState(g, list[0]) + "." : q.said, true), w;
        add(strikeState(g, list[0]) + (q.phase == Hq::Goes && !q.total ? ", no losses yet" : "") + (w.limit && q.phase != Hq::Gathers && q.began >= 0 ? "; it stops at " + thousands(about(w.limit)) + " lost" : "") + "." + (q.phase == Hq::Gathers ? say(" %d divisions are assembling.", w.go) : "") + (q.phase == Hq::Halted && q.began < 0 ? q.running.against ? " Nothing moves, and the divisions that had assembled return to their posts." : " It stays where it is." : ""));
        if (q.phase == Hq::Goes && q.by >= 0) add((c.hour > q.by + 12 ? "It expected to arrive on " : "It expects to arrive on ") + day(q.by).substr(0, day(q.by).find(',')) + ".");
        if (!holds.empty()) add(holds.substr(1));
        return w;
    }
    if (!pencil && !drafts && !one) {                           // how each gets on is on its row
        if (stay) add((going ? say("%d divisions attack, ", w.go) : say("%d divisions are taking part, ", w.go)) + say("%d hold the front: one battalion per %.1f km.", stay, after), after > 6);
        return w;
    }
    if (pending) return add("Its front is not manned yet. When it is, we settle which divisions attack and which hold."), w;
    if (!w.go) { if (!bad.empty()) add(bad, true); return w; }
    const int others = all - w.go - stay;                       // new ones, some on a train, some he has sent elsewhere himself
    auto divisions = [](int n) { return many(n, "division"); };
    if (stay && !war) add("Some divisions keep holding the front, the others attack: the more, the higher the losses you accept.");
    // Three lines: who goes, what it takes, what speaks against it most. The rest under "More".
    else if (stay || (open && war)) fact("Attack", stay ? divisions(w.go) + ", " + thousands(about(w.men)) + " men" : w.go == 1 ? "its only division" : say("all %d divisions, none stays behind", w.go));
    if (war || foe) fact("Estimate", days(longest) + ", " + (lose < 100 ? std::string("few losses") : thousands(about(lose)) + " to " + thousands(about(lose * 5 / 2)) + " lost"));
    const GroundWords earth = war || foe ? groundWords(g, going_, orders[0].objective, longest) : GroundWords{};
    if (!earth.text.empty()) fact("Ground", earth.text, earth.bad);
    const bool thin = stay && after > 6, late = war && w.go && ready < w.go, short_ = war && w.go && (shells / w.go < 800 || rest / w.go < 800);
    const std::string state = short_ ? say("supplies %d %%, cohesion %d %%", int(shells / w.go / 10), int(rest / w.go / 10)) : "", come = late ? ready ? say("%d of the %d must still come up", w.go - ready, w.go) : w.go == 1 ? "it must still come up" : "they must still come up" : "";
    if (!bad.empty()) add(bad, true);
    else if (worst && w.mood < 0) fact("But", "at the hardest place " + against(worst), true);
    else if (thin) fact("But", say("the front keeps a battalion every %.0f km", double(after)), true);
    else if (short_) fact("But", state, true);
    else if (worst && !w.mood) fact("But", "at the hardest place " + against(worst));
    else if (late) fact("But", come);
    w.main = int(w.facts.size());
    if (war || foe) fact("On the way", say("%d km, ", int(km + 0.5)) + (foe ? many(foe, "division") + " of the enemy" : "no enemy known"));
    if (stay && war) fact("Hold", divisions(stay) + say(", a battalion every %.0f km", double(after)), thin);
    if (stay && war && others > 0 && !open) fact("Not there", divisions(others) + ", on the way or elsewhere");
    if (!earth.more.empty()) fact("Later", earth.more);
    if (late) fact("First", come);
    if (short_) fact("State", state);
    return w;
}

size_t Ui::shownFacts(const StrikeWords& w) const { return w.main < 0 || strikeMore_ ? w.facts.size() : std::min(w.facts.size(), size_t(w.main)); }

// It has begun: there is no hour to set any more.
static bool under_way(const app::Game& g, const std::vector<int>& list) { return std::all_of(list.begin(), list.end(), [&](int h) { const Hq& q = g.war->hqs[size_t(h)]; return g.war->toldOff(q) && q.began >= 0; }); }

float Ui::strikeHeight(Paint& p, const app::Game& g, const std::vector<int>& list, float width) {
    if (list.empty()) return 0;
    const bool war = g.war->war(g.nation) && !under_way(g, list);
    const StrikeWords& w = strikeWords(p, g, list, width);
    return (float(shownFacts(w)) * 15 + (w.verdict.empty() ? 0 : 21) + 8 + 27 + 15 + (war ? 27 : 0) + (war && (!helpWords(g, list[0], true).empty() || !helpWords(g, list[0], false).empty()) ? 27 : 0) + (counts(g, list) ? 27 : 0)) * p.s;
}

// One army out of its front, and nobody told off yet: he may say how many go.
bool Ui::counts(const app::Game& g, const std::vector<int>& list) const {
    if (list.size() != 1 || !g.war->war(g.nation)) return false;
    const Hq& q = g.war->hqs[size_t(list[0])];
    return g.war->painted(q) && q.running.against && !g.war->toldOff(q) && (q.orderIn < 0 || pencils_.count(list[0]));
}
std::string Ui::priceWords(const std::vector<int>& list, const app::Game& g, const StrikeWords& w) const {
    const Directive::Price price = directive(g, list[0]).price;
    for (int h : list) if (directive(g, h).price != price) return "Each with its own limit";
    if (price == Directive::Any) return "Continues until its divisions are exhausted";
    if (!w.limit || !w.men) return std::string("Stops when ") + (price == Directive::Careful ? "5" : "10") + " % of the attackers are lost";
    return "Stops when " + thousands(about(w.limit)) + (w.told ? " men are lost in all" : " of " + thousands(about(w.men)) + " men are lost");
}

// A second line of a fact stands under the first, a sentence at the margin.
static float headed(const auto& w, size_t i) { while (i > 0 && w.heads[i].empty()) --i; return w.heads[i].empty() ? 0 : 62; }

const std::string& Ui::helpWords(const app::Game& g, int h, bool air) const {
    auto& [at, text] = help_[{h, air}];
    if (at != g.war->hour + 1) at = g.war->hour + 1, text = helpFor(g, h, air);           // worked out once an hour
    return text;
}
std::string Ui::helpFor(const app::Game& g, int h, bool air) const {
    const Campaign& c = *g.war;
    if (air) {
        const Base b = base(g, h);
        const int cell = b.divisions ? c.ground->cellAt(b.at.x, b.at.y) : -1, who = cell >= 0 ? airFor(g, campaign::Role::Dive, campaign::Role::Bomber, cell, 40) : -1;
        if (who < 0) return "";
        campaign::AirOrder o;
        o.what = campaign::Sortie::Support, o.hq = h;
        return say("%d aircraft of the ", airReach(g, who, o).near) + c.airHqs[size_t(who)].name + " fly for it; they are free now";
    }
    const auto k = c.heavies(h);
    return k.troops.empty() ? "" : say(k.days == 1 ? "%d heavy guns come from quiet fronts, within a day" : "%d heavy guns come from quiet fronts, the last in %d days", k.guns, k.days);
}
void Ui::helpAttack(app::Game& g, const std::vector<int>& list) {
    Campaign& c = *g.war;
    if (!c.war(g.nation)) return;
    for (int h : list) {
        const Base b = base(g, h);
        if (!b.divisions || c.hqs[size_t(h)].nation != g.nation) continue;
        std::vector<std::string> who;
        if (!noGuns_.count(h)) if (const auto k = c.heavies(h); !k.troops.empty()) c.bring(h, k), who.push_back(say("%d heavy guns", k.guns));
        if (const int cell = c.ground->cellAt(b.at.x, b.at.y), a = noAir_.count(h) || cell < 0 ? -1 : airFor(g, campaign::Role::Dive, campaign::Role::Bomber, cell, 40); a >= 0) {
            campaign::AirOrder o;
            o.what = campaign::Sortie::Support, o.hq = h;
            if (c.fly(a, o) == campaign::Answer::Yes) { const std::string& air = c.airHqs[size_t(a)].name; who.push_back((air.starts_with("Luftflotte ") ? "" : "the ") + (air == "Bomber wings" ? "bomber wings" : air)); }
        }
        noAir_.erase(h), noGuns_.erase(h), help_.clear();
        if (who.empty()) continue;
        const std::string t = bare(c.hqs[size_t(h)].name) + " gets " + who[0] + (who.size() > 1 ? " and " + who[1] : "") + " for its attack.";
        news_.push_back({c.hour, t, 0, 1, true, b.at}), g.report("help: " + t);
    }
}

float Ui::strikeRows(Paint& p, app::Game& g, const std::vector<int>& list, float x, float r, float y) {
    if (list.empty()) return y;
    const Campaign& c = *g.war;
    const float s = p.s;
    const StrikeWords w = strikeWords(p, g, list, r - x);
    y += 10 * s;
    if (!w.verdict.empty()) {                                   // first what the staff thinks of it
        const uint32_t ink = w.mood > 0 ? kWell : w.mood ? kRed : kAmber;
        float size = 14;                                        // "More" stands at the end of that line
        while (size > 10.5f && p.t.width(w.verdict, {size * s, 0, 0, 0.012f, Text::Sign}) > r - x - (w.main >= 0 && size_t(w.main) < w.facts.size() ? 50 : 14) * s) size -= 0.25f;
        p.t.disc(x + 4.5f * s, y - 1 * s, 4.5f * s, ink, 0), p.sign(x + 14 * s, y + 3.5f * s, w.verdict, size, w.mood < 0 ? kRed : kInk), y += 21 * s;
    }
    if (w.main >= 0 && size_t(w.main) < w.facts.size()) {
        const char* word = strikeMore_ ? "Less" : "More";
        const float wide = p.t.width(word, {12 * s, 0, 0, 0.012f, Text::Sign});
        const Rect k{r - wide - 6 * s, y - 34 * s, r + 4 * s, y - 14 * s};
        p.sign(r, y - 18.5f * s, word, 12, over(k) ? kRed : kBlue, Right), hots_.push_back({k, [this] { strikeMore_ = !strikeMore_, sound::play(sound::Cue::Slide); }, {}, "strike:facts"});
    }
    for (size_t i = 0; i < shownFacts(w); ++i) p.sign(x, y, w.heads[i], 12.5f, kFaint), p.sign(x + (w.heads[i].empty() && w.facts[i].size() ? headed(w, i) : 62) * s, y, w.facts[i], 12.5f, w.red[i] ? kRed : kInk), y += 15 * s;
    y -= 5 * s;
    const Directive d = directive(g, list[0]);
    auto set = [this, &g, list](auto change) { return [this, &g, list, change] { remember(); for (int h : list) change(pencil(g, h)); }; };
    // How hard: a price in men, and what odds they wait for.
    const float left = x + 62 * s;
    static const float edge[] = {0, 0.31f, 0.58f, 1};
    p.sign(x, y + 14.5f * s, "How hard", 12.5f, kFaint);
    static const char* const many_[] = {"Few divisions attack. ", "", "The front is thinned as far as it will bear. "};
    static const char* const why[] = {"They attack where they are strong enough by their own rules", "They attack at two thirds of the odds their own rules ask for", "They attack at any odds and do not wait for their neighbours"};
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
        p.type((left + r - 48 * s) / 2, y + 15 * s, say(d.many ? "%d of %d" : "%d of %d, automatic", now, all), 13, kBlue, Centre);
        button(p, {r - 44 * s, y, r - 24 * s, y + 21 * s}, "-", 0, false, now > 1 ? std::function<void()>(set([now](Directive& o) { o.many = int16_t(now - 1); })) : std::function<void()>{}, kBlue, "many:less");
        button(p, {r - 20 * s, y, r, y + 21 * s}, "+", 0, false, now + 1 < all ? std::function<void()>(set([now](Directive& o) { o.many = int16_t(now + 1); })) : std::function<void()>{}, kBlue, "many:more");
        y += 27 * s;
    }
    // With whom: what stands about elsewhere and could help here.
    if (c.war(g.nation) && !under_way(g, list)) {
        const std::string air = helpWords(g, list[0], true), guns = helpWords(g, list[0], false);
        if (!air.empty() || !guns.empty()) {
            p.sign(x, y + 14.5f * s, "With", 12.5f, kFaint);
            const float mid = (left + r) / 2;
            auto tick = [&](Rect k, const char* word, const std::string& what, std::set<int>& no, const char* name) {
                const bool on = !what.empty() && !no.count(list[0]);
                button(p, k, word, 0, on, what.empty() ? std::function<void()>{} : [&no, list, on] { for (int h : list) if (on) no.insert(h); else no.erase(h); }, kBlue, name);
                if (over(k)) hint_ = what.empty() ? "None that is free is near enough" : what;
            };
            tick({left, y, mid - 2 * s, y + 21 * s}, "aircraft", air, noAir_, "with:air"), tick({mid + 2 * s, y, r, y + 21 * s}, "heavy guns", guns, noGuns_, "with:guns");
            y += 27 * s;
        }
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
    if (over(k)) hint_ = "They assemble at the front first and attack together";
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
    stamp(p, ok, stop ? "Stop" : "Start again", kRed);
    if (over(ok)) hint_ = stop ? before ? "Nothing starts yet, and the plan is kept" : "They halt where they are, and the plan is kept" : "They continue with the same plan";
    hots_.push_back({ok, [this, &g, stop, before, all = stop ? run : still] {
        std::string who;
        Spot at{};
        for (int h : all) {
            const Hq& q = g.war->hqs[size_t(h)];
            if (!stop) g.war->resume(h); else if (!g.war->pause(h)) continue;             // he has said why himself
            who += (who.empty() ? "" : h == all.back() ? " and " : ", ") + bare(q.name), at.x += base(g, h).at.x / double(all.size()), at.y += base(g, h).at.y / double(all.size());
        }
        if (who.empty()) { sound::play(sound::Cue::Stamp); return; }
        news_.push_back({g.war->hour, who + (stop && before ? all.size() == 1 ? " does not start yet. The plan is kept." : " do not start yet. The plan is kept." : stop ? all.size() == 1 ? " halts where it is. The plan is kept." : " halt where they are. The plan is kept." : all.size() == 1 ? " continues." : " continue."), 0, 1, true, at});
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
    const std::string said = what == Campaign::After::Through ? q.name + " sends its fast divisions ahead." : what == Campaign::After::Cover ? q.name + " covers its flank and continues." : what == Campaign::After::Leave ? q.name + " continues as before." : q.name + (q.phase == Hq::Rests ? " rests until " + day(q.running.begins) + " and then continues." : q.phase != Hq::Goes ? " holds this line." : with ? " continues with " + many(with, "more division") + "." : std::string(" continues, ") + kHard[q.running.price] + ".");          // what has become of it, not what he pressed
    news_.push_back({c.hour, said, 0, 1, true, base(g, h).at}), sound::play(sound::Cue::Stamp), g.report("answer: " + said);
}

void Ui::strikeSheet(Paint& p, app::Game& g) {
    Campaign& c = *g.war;
    const int a = askAt_;
    const Hq& q = c.hqs[size_t(a)];
    const bool way = q.phase == Hq::Goes, there = !way && q.phase != Hq::Stands;           // a question on its way; over: it holds its front
    const auto list = askers(g);
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, inner = w - 28 * s;
    const auto said = p.wrap(spoken(g, a, itself(plain(q.said))), 13.5f, inner);
    // What it cost against what was thought, and how those are who went.
    const auto who = there ? under(g, a) : c.goers(a);
    int n = 0;
    double shells = 0, rest = 0;
    for (int i : who) if (const Unit& u = c.units[size_t(i)]; u.inField()) ++n, shells += c.stores(u), rest += u.cohesion;
    const bool some = n > 0;
    n = std::max(1, n);
    const auto most = c.reckon(a, [&] { Directive d = q.running; d.price = Directive::Any; return d; }(), there ? std::vector<int>{} : who);
    const int took = q.began > 0 ? std::max(1, (c.hour - q.began + 12) / 24) : 1;
    struct Fact { std::string head, text; bool red; };
    std::vector<Fact> facts;
    auto fact = [&](const char* head, const std::string& t, bool red = false) { bool first = true; for (auto& k : p.lines(t, 12.5f, inner - 66 * s)) facts.push_back({std::exchange(first, false) ? head : "", k, red}); };
    if (q.began >= 0) fact("Lost", (q.total < 50 ? std::string("very few") : thousands(about(q.total)) + " men") + " in " + days(took));
    if (q.by >= 0 && q.began >= 0 && !way) fact("Expected", (q.reckoned < 100 ? std::string("few losses") : thousands(about(q.reckoned)) + " to " + thousands(about(q.reckoned * 5 / 2))) + ", there by " + day(q.by).substr(0, day(q.by).find(',')));
    if (!there && !way && some) {                                       // who stands before them, as far as anybody has told him
        int foe = 0, small = 0;
        bool works = false;
        for (auto& [i, k] : seen_) if (c.enemies(g.nation, k.nation) && k.cell >= 0) for (int w : who) if (const Unit& u = c.units[size_t(w)]; u.inField() && c.ground->apart(u.cell, k.cell) <= 2) { ++(k.brigade ? small : foe), works |= c.enemies(g.nation, c.law[size_t(k.cell)]) && c.fort(k.cell) > 20; break; }
        fact("Ahead", foe + small ? (foe ? many(foe, "division") : "") + (foe && small ? " and " : "") + (small ? many(small, "brigade") : "") + (works ? ", behind fortifications" : "") : "no enemy known close by");
        if (most.odds && most.odds < 180) fact("At worst", against(most.odds), most.odds < 100);
    }
    if (some && (shells / n < 800 || rest / n < 800)) fact("State", say("supplies %d %%, cohesion %d %%", int(shells / n / 10), int(rest / n / 10)), shells / n < 500 || rest / n < 600);
    struct Choice { std::string word, price, name; std::function<void()> click; };
    std::vector<Choice> all;
    auto say_ = [this, &g, a](Campaign::After what) { return [this, &g, a, what] { strikeAnswer(g, a, what); }; };
    if (way && q.wants == Hq::Chance) {
        all.push_back({"Send the fast ones through", "Tanks and motorised divisions go ahead. On their own they can be cut off.", "strike:through", say_(Campaign::After::Through)});
        all.push_back({"Wait for the others", "Nobody is cut off, but the enemy has time to close the gap.", "strike:leave", say_(Campaign::After::Leave)});
    } else if (way) {
        if (const int i = c.coverer(a); i >= 0) all.push_back({"Cover it", c.units[size_t(i)].name + " turns aside and holds there. The attack continues without it.", "strike:cover", say_(Campaign::After::Cover)});
        all.push_back({"Continue regardless", "No division turns aside. If the enemy breaks through there, it is in their rear.", "strike:leave", say_(Campaign::After::Leave)});
        all.push_back({"Halt", "They stop where they are until you press Start again.", "strike:halt", [this, &g, a] { while (!g.war->pause(a)) {} pencils_.erase(a); const std::string t = g.war->hqs[size_t(a)].name + " halts where it is. The plan is kept."; news_.push_back({g.war->hour, t, 0, 1, true, base(g, a).at}), sound::play(sound::Cue::Stamp), g.report("answer: " + t); }});
    } else if (there) {
        all.push_back({"Hold this front", "All its divisions take up positions, with a reserve behind them.", "strike:hold", say_(Campaign::After::Hold)});
        const Spot at = spot(g, q.cell);
        for (auto& [cell, km] : c.beyondGoal(a)) {
            Directive d = q.running;
            d.stance = Stance::Attack, d.objective = cell, d.price = price_, d.axis.clear(), d.begins = -1;
            const auto sent = c.sending({a}, {d});
            const auto it = sent.find(a);
            const auto k = c.reckon(a, d, it == sent.end() ? std::vector<int>{} : it->second.go);
            all.push_back({"On to " + c.place(cell), say("%d km, ", km) + (k.foe ? many(k.foe, "division") + " known on the way" : "no enemy known on the way") + ". " + (it == sent.end() ? "" : say("%zu divisions attack, %zu hold.", it->second.go.size(), it->second.stay.size())), "strike:on:" + c.place(cell), [this, &g, a, d] {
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
        if (const int m = int(c.more(a).size())) all.push_back({"Send " + many(m, "more division"), q.running.price == Directive::Any ? "Taken from the front behind them, which becomes thinner." : "Taken from the front behind them, which becomes thinner. The losses are counted anew.", "strike:more", say_(Campaign::After::Reserve)});
        if (some) {
            const int price = q.running.price;
            if (price == Directive::Careful) all.push_back({"Continue, steady", say("They attack at worse odds and stop after %s more losses.", thousands(about(int64_t(Campaign::share(Directive::Steady) * float(men)))).c_str()), "strike:harder", say_(Campaign::After::Harder)});
            all.push_back({price == Directive::Any ? "Continue regardless" : "Continue at any price", many(n, "division") + ", " + thousands(about(men)) + " men. They attack at any odds, and only exhaustion stops them.", "strike:on", say_(Campaign::After::GoOn)});
            if (rest / n < 850 || shells / n < 700) all.push_back({"Rest two days, then continue", "Supplies and cohesion recover as far as the railway allows. The enemy digs in meanwhile.", "strike:rest", say_(Campaign::After::Rest)});
        }
        all.push_back({"Hold this line", q.running.against ? "This becomes the front. All divisions take up positions, and the attack is over." : "They dig in where they are, and the attack is over.", "strike:hold", say_(Campaign::After::Hold)});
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
    p.title(x, y0 + 27 * s, bare(q.name), 23, kInk, r - x - 100 * s), p.sign(r, y0 + 26 * s, list.size() > 1 ? say("%zu armies waiting", list.size()) : q.ended == Hq::AtGoal && q.said.find(" has reached ") != std::string::npos ? "arrived" : way ? "advancing" : there ? "attack over" : q.began < 0 ? "cannot begin" : "has stopped", 13, kFaint, Right);
    p.t.box(x, y0 + 34 * s, r, y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = y0 + 54 * s;
    for (auto& t : said) p.type(x, y, t, 13.5f, there || q.wants == Hq::Chance ? kInk : kRed), y += 17 * s;
    for (auto& t : facts) p.sign(x, y, t.head, 12.5f, kFaint), p.sign(x + 66 * s, y, t.text, 12.5f, t.red ? kRed : kInk), y += 15 * s;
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
    button(p, {x, y, x + 124 * s, y + 24 * s}, "Draw it myself", 0, false, [this, &g, a] { g.formations = {kStaff + a}, tool_ = Tool::WarAttack, sound::play(sound::Cue::Pencil); }, kBlue, "ask:paint");
    button(p, {r - 58 * s, y, r, y + 24 * s}, "Later", 0, false, [this, &g, list] { for (int k : list) { const Hq& o = g.war->hqs[size_t(k)]; askLater_.insert({k, o.wants == Hq::Nothing || o.wants == Hq::Begins ? -1 : o.asked}); } askClose(g), sound::play(sound::Cue::Slide); }, kInk, "ask:later");
}
}  // namespace ui
