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
        if (d.stance == Stance::Attack && d.objective >= 0 && (d.against || holdsFront(g, w.hq) || g.war->waits)) out.push_back(w.hq);
    }
    return out;
}

// How his attack stands, for a row: "72 km to go, 1,200 men lost".
std::string Ui::strikeState(const app::Game& g, int h) const {
    const Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(h)];
    if (!c.striking(q)) return "";
    if (q.began < 0) return q.stopped ? "Halted by your order" : q.running.begins > c.hour ? "Begins on " + day(q.running.begins) : "About to begin";
    int near = 999;
    for (int i : c.goers(h)) if (const Unit& u = c.units[size_t(i)]; u.inField()) near = std::min(near, c.ground->apart(u.cell, q.running.objective));
    return (q.stopped ? "Halted, " : q.ended ? "Has stopped, " : q.running.begins > c.hour ? "Rests, " : "") + (near >= 999 ? std::string("nobody left") : near <= 1 ? "before it" : say("%d km to go", near * 8)) + (q.total >= 50 ? ", " + thousands(about(q.total)) + " men lost" : "");
}

// ---- What it means ---------------------------------------------------------------------------------------------------
// Worked out once for an hour and an order: the picture asks every time it is drawn.
const Ui::StrikeWords& Ui::strikeWords(Paint& p, const app::Game& g, const std::vector<int>& list, float width) {
    const Campaign& c = *g.war;
    std::vector<int64_t> key{c.hour, c.version, int64_t(width)};
    bool pencil = false;
    for (int h : list) { const Directive d = directive(g, h); const Hq& q = c.hqs[size_t(h)]; pencil |= pencils_.count(h) > 0; for (int64_t v : {int64_t(h), int64_t(d.objective), int64_t(d.price), int64_t(d.begins), int64_t(d.axis.size()), int64_t(pencils_.count(h)), int64_t(q.orderIn), int64_t(q.stopped), int64_t(q.ended), int64_t(q.menThen)}) key.push_back(v); }
    if (key == strikeFor_) return strikeWords_;
    strikeFor_ = std::move(key), strikeWords_ = {};
    auto add = [&](const std::string& t, bool red = false) { for (auto& l : p.wrap(t, 12.5f, width)) strikeWords_.facts.push_back(l), strikeWords_.red.push_back(red); };
    std::vector<Directive> orders;
    for (int h : list) orders.push_back(directive(g, h));
    const auto sent = c.sending(list, orders);
    int go = 0, stay = 0, foe = 0, longest = 0, lose = 0, ready = 0, open = 0;
    float before = 0, after = 0, km = 0;
    double shells = 0, rest = 0;
    for (int h : list) {
        std::vector<int> who;
        if (const auto it = sent.find(h); it != sent.end()) who = it->second.go, stay += int(it->second.stay.size()), before = std::max(before, it->second.before), after = std::max(after, it->second.after);
        else { ++open; for (int i : under(g, h)) if (const Unit& u = c.units[size_t(i)]; u.inField() && !u.held && u.state != State::Mobilising && !c.types[size_t(u.type)].local && c.types[size_t(u.type)].kind != Type::Fortress) who.push_back(i); }
        const auto r = c.reckon(h, directive(g, h), who);
        go += int(who.size()), foe += r.foe, longest = std::max(longest, r.days), lose += r.men, strikeWords_.limit += c.striking(c.hqs[size_t(h)]) && c.hqs[size_t(h)].menThen && c.hqs[size_t(h)].running.objective == directive(g, h).objective ? int(Campaign::share(directive(g, h).price) * float(c.hqs[size_t(h)].menThen)) : r.limit, km = std::max(km, r.km);
        const Spot at = base(g, h).at;
        for (int i : who) { const Unit& u = c.units[size_t(i)]; const Spot s = spot(g, u.cell); strikeWords_.men += u.men, shells += c.stores(u), rest += u.cohesion, ready += std::hypot(s.x - at.x, s.y - at.y) < 45e3; }
    }
    if (!pencil && list.size() == 1) {                          // it has been signed: how it stands
        const Hq& q = c.hqs[size_t(list[0])];
        if (q.orderIn >= 0) return strikeWords_;                // the slip says when it is there
        if (c.striking(q)) {
            int near = 999;
            for (int i : c.goers(list[0])) if (const Unit& u = c.units[size_t(i)]; u.inField()) near = std::min(near, c.ground->apart(u.cell, q.running.objective));
            const std::string left = near >= 999 ? "" : near <= 1 ? "Before it" : say("%d km to go", near * 8), cost = q.total >= 50 ? ", " + thousands(about(q.total)) + " men lost" : q.total ? ", hardly a man lost" : "";
            const int most = int(Campaign::share(q.running.price) * float(q.menThen));
            if (q.stopped) return add("Halted by your order." + (q.began < 0 ? std::string(" All are at their posts.") : " " + left + cost + ".")), strikeWords_;
            if (q.ended) return add(q.said.empty() ? "It has stopped, and holds where it stands. " + left + cost + "." : q.said, true), strikeWords_;
            if (q.menThen && q.began >= 0 && q.running.begins <= c.hour) {
                add(left + (q.total > 0 ? cost : std::string(", nobody lost yet")) + (most ? "; it stops at " + thousands(about(most)) + "." : "."));
                if (q.by >= 0) add(c.hour > q.by + 12 ? "Its staff thought it would be there on " + day(q.by).substr(0, day(q.by).find(',')) + "." : "Its staff expects to be there on " + day(q.by).substr(0, day(q.by).find(',')) + ".");
                if (stay) add(say("%d divisions hold the front, a battalion for %.1f km.", stay, after));
                return strikeWords_;
            }
            if (q.menThen && q.began >= 0) return add("They rest, and go on " + day(q.running.begins) + ". " + left + cost + "."), strikeWords_;
        }
    }
    if (!go) return strikeWords_;
    if (open) for (int h : list) if (!sent.count(h) && holdsFront(g, h)) return add("Its front is not manned yet. Who goes and who holds it is settled when it is."), strikeWords_;
    if (!pencil && list.size() > 1 && stay) return add(say("%d divisions attack, %d hold the front: a battalion for %.1f km.", go, stay, after), after > 6), strikeWords_;        // how each gets on is on its row
    const bool war = c.war(g.nation);
    int rest_ = -go - stay;                                     // new ones, some on a train, some he has sent elsewhere himself
    for (int h : list) for (int i : under(g, h)) rest_ += !c.types[size_t(c.units[size_t(i)].type)].local;
    if (stay && !war) add("Some of them keep the front they hold, the others go: the more, the higher the price.");
    else if (stay) add((go == 1 ? "One division goes, " : say("%d divisions go, ", go)) + say("%d hold the front: a battalion for %.1f km now, then for %.1f.", stay, before, after) + (rest_ > 0 && open == 0 ? say(" %d more are not with it yet, or elsewhere.", rest_) : ""), after > 6);
    else if (open && war) add(go == 1 ? "Its one division goes, nobody stays." : say("All %d divisions go, nobody stays. With Z they hold a front first, and part of them keeps it.", go));
    if (war || foe) add(say("%d km, ", int(km + 0.5)) + (foe ? many(foe, "division") + " known on the way. " + (list.size() > 1 ? "Their staffs think of " : "Its staff thinks of ") + days(longest) + " and " + (lose < 100 ? "few men" : thousands(about(lose)) + " to " + thousands(about(lose * 5 / 2)) + " men") + "." : "nobody known on the way: about " + days(longest) + "."));
    if (war) add((ready < go ? say("%d of the %d are near by. ", ready, go) : std::string("They are near by. ")) + say("Shells and bread %d %%, order %d %%.", int(shells / go / 10), int(rest / go / 10)));
    return strikeWords_;
}

// It has begun: there is no hour to set any more.
static bool under_way(const app::Game& g, const std::vector<int>& list) { return std::all_of(list.begin(), list.end(), [&](int h) { const Hq& q = g.war->hqs[size_t(h)]; return g.war->striking(q) && q.began >= 0; }); }

float Ui::strikeHeight(Paint& p, const app::Game& g, const std::vector<int>& list, float width) {
    if (list.empty()) return 0;
    const bool war = g.war->war(g.nation) && !under_way(g, list);
    return (float(strikeWords(p, g, list, width).facts.size()) * 15 + 8 + 27 + 15 + (war ? 27 : 0)) * p.s;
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
    static const char* const why[] = {"Few go. They attack where they are strong enough by the rules of their own staffs", "They attack at two thirds of the odds their own staffs would ask for", "As many go as the front can spare at the worst. They attack at any odds, and nobody waits for his neighbours"};
    for (int i = 0; i < 3; ++i) {
        bool all = true;
        for (int h : list) all &= directive(g, h).price == Directive::Price(i);
        const Rect k{left + edge[i] * (r - left + 4 * s), y, left + edge[i + 1] * (r - left + 4 * s) - 4 * s, y + 21 * s};
        const auto change = set([i](Directive& o) { o.price = Directive::Price(i); });
        button(p, k, kHard[i], 0, all, [this, change, i] { price_ = Directive::Price(i), change(); }, kBlue, say("hard:%d", i));
        if (over(k)) hint_ = why[i];
    }
    y += 27 * s;
    p.sign(x, y + 6 * s, w.limit ? "Stops when " + thousands(about(w.limit)) + " of " + thousands(about(w.men)) + " men are lost" : "Goes on until its divisions can no more", 12, kFaint), y += 15 * s;
    if (!c.war(g.nation) || under_way(g, list)) return y;
    // When: at once, or at an hour for all of them.
    const int dawn = [&] { int h = c.hour + c.nations[g.nation].planHours / 2 + 4; while (h % 24 != 5) ++h; return h; }(), then = d.begins;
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
    for (int h : list) if (const Hq& q = c.hqs[size_t(h)]; c.striking(q) && q.orderIn < 0) (q.stopped || q.ended ? still : run).push_back(h);
    if (run.empty() && still.empty()) return false;
    const bool stop = !run.empty();
    const float s = p.s, l = std::max(1.0f, s);
    p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(kRed, over(ok) ? 0.18f : 0.07f)), p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, kRed), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, l, alpha(kRed, 0.7f));
    p.type((ok.x0 + ok.x1) / 2, ok.y0 + 19 * s, stop ? "Stop" : "Start again", 16, kRed, Centre);
    if (over(ok)) hint_ = stop ? "They halt where they are, and the plan is kept" : "They go on with the same plan";
    hots_.push_back({ok, [this, &g, stop, all = stop ? run : still] {
        std::string who;
        Spot at{};
        for (int h : all) {
            const Hq& q = g.war->hqs[size_t(h)];
            if (stop) g.war->pause(h); else if (q.stopped) g.war->resume(h); else g.war->again(h);
            who += (who.empty() ? "" : h == all.back() ? " and " : ", ") + bare(q.name), at.x += base(g, h).at.x / double(all.size()), at.y += base(g, h).at.y / double(all.size());
        }
        news_.push_back({g.war->hour, who + (stop ? all.size() == 1 ? " halts where it is. The plan is kept." : " halt where they are. The plan is kept." : all.size() == 1 ? " goes on." : " go on."), 0, 1, true, at});
        g.report((stop ? "stopped: " : "started: ") + who), sound::play(sound::Cue::Stamp);
    }, {}, stop ? "button:Stop" : "button:Again"});
    return true;
}

// ---- It has stopped -----------------------------------------------------------------------------------------------------
void Ui::strikeAnswer(app::Game& g, int h, Campaign::After what) {
    Campaign& c = *g.war;
    const std::string name = c.hqs[size_t(h)].name;
    const int with = what == Campaign::After::Reserve ? c.more(h) : 0;
    c.answer(h, what);
    const std::string said = name + (what == Campaign::After::Harder ? std::string(" goes on, ") + kHard[c.hqs[size_t(h)].running.price] + "." : what == Campaign::After::Hold ? " holds this line." : what == Campaign::After::GoOn ? " goes on, at any price." : what == Campaign::After::Rest ? " rests until " + day(c.hqs[size_t(h)].running.begins) + ", and goes on." : " goes on, with " + many(with, "more division") + ".");
    news_.push_back({c.hour, said, 0, 1, true, base(g, h).at}), sound::play(sound::Cue::Stamp), g.report("answer: " + said);
}

void Ui::strikeSheet(Paint& p, app::Game& g) {
    Campaign& c = *g.war;
    const int a = askAt_;
    const Hq& q = c.hqs[size_t(a)];
    const bool there = q.ended == Hq::AtGoal || q.ended == Hq::Nobody;
    const auto list = askers(g);
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, inner = w - 28 * s;
    const auto said = p.wrap(q.said, 13.5f, inner);
    // What it cost against what was thought, and how those are who went.
    const auto who = there ? under(g, a) : c.goers(a);
    int n = 0;
    double shells = 0, rest = 0;
    for (int i : who) if (const Unit& u = c.units[size_t(i)]; u.inField()) ++n, shells += c.stores(u), rest += u.cohesion;
    n = std::max(1, n);
    const int took = q.began > 0 ? std::max(1, (c.hour - q.began + 12) / 24) : 1;
    std::string cost = "In " + days(took) + " " + (q.total < 50 ? "hardly a man" : thousands(about(q.total)) + " men") + " lost.";
    if (q.by >= 0) cost += " Its staff had thought of " + (q.reckoned < 100 ? std::string("few") : thousands(about(q.reckoned)) + " to " + thousands(about(q.reckoned * 5 / 2))) + ", and of " + day(q.by).substr(0, day(q.by).find(',')) + ".";
    cost += say(" Shells and bread %d %%, order %d %%.", int(shells / n / 10), int(rest / n / 10));
    if (!there) {                                               // who stands before them, as far as anybody has told him
        int foe = 0;
        bool works = false;
        for (auto& [i, k] : seen_) if (c.enemies(g.nation, k.nation) && k.cell >= 0 && !k.brigade) for (int w : who) if (const Unit& u = c.units[size_t(w)]; u.inField() && c.ground->apart(u.cell, k.cell) <= 2) { ++foe, works |= c.enemies(g.nation, c.law[size_t(k.cell)]) && c.fort(k.cell) > 20; break; }
        cost += foe ? " " + capital(many(foe, "enemy division")) + (foe == 1 ? " is" : " are") + " known close before them" + (works ? ", with works" : "") + "." : " Nobody is known close before them.";
    }
    const auto facts = p.wrap(cost, 12.5f, inner);
    struct Choice { std::string word, price, name; std::function<void()> click; };
    std::vector<Choice> all;
    auto say_ = [this, &g, a](Campaign::After what) { return [this, &g, a, what] { strikeAnswer(g, a, what); }; };
    if (there) {
        all.push_back({"Hold this front", "All its divisions have posts on it, the reserve behind them.", "strike:hold", say_(Campaign::After::Hold)});
        const Spot at = spot(g, q.cell);
        for (auto& [cell, km] : c.beyondGoal(a)) {
            Directive d = q.running;
            d.stance = Stance::Attack, d.objective = cell, d.price = price_, d.axis.clear(), d.begins = -1;
            const auto sent = c.sending({a}, {d});
            const auto it = sent.find(a);
            const auto k = c.reckon(a, d, it == sent.end() ? std::vector<int>{} : it->second.go);
            all.push_back({"On to " + c.place(cell), say("%d km, ", km) + (k.foe ? many(k.foe, "division") + " known on the way" : "nobody known on the way") + ". " + (it == sent.end() ? "" : say("%zu divisions go, %zu hold.", it->second.go.size(), it->second.stay.size())), "strike:on:" + c.place(cell), [this, &g, a, d] {
                g.war->answer(a, Campaign::After::Hold);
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
        const int price = q.running.price;
        if (price == Directive::Careful) all.push_back({"Go on, steady", say("They attack at worse odds, and stop when %s men more are lost.", thousands(about(int64_t(Campaign::share(Directive::Steady) * float(men)))).c_str()), "strike:harder", say_(Campaign::After::Harder)});
        all.push_back({price == Directive::Any ? "Go on all the same" : "Go on at any price", many(n, "division") + ", " + thousands(about(men)) + " men. They attack at any odds, and nothing stops them but themselves.", "strike:on", say_(Campaign::After::GoOn)});
        if (rest / n < 850 || shells / n < 700) all.push_back({"Rest two days, then go on", "Shells, bread and order come back as far as the railway lets them. He digs in meanwhile.", "strike:rest", say_(Campaign::After::Rest)});
        if (const int m = c.more(a)) all.push_back({"Send " + many(m, "more division"), q.running.price == Directive::Any ? "From those who hold the front behind them, which gets thinner." : "From those who hold the front behind them, which gets thinner. The price counts anew.", "strike:more", say_(Campaign::After::Reserve)});
        all.push_back({"Hold this line", q.running.against ? "The front runs here now. All have posts on it, and the attack is over." : "They dig in where they are, and the attack is over.", "strike:hold", say_(Campaign::After::Hold)});
    }
    std::vector<std::vector<std::string>> prices;
    float rows = 0;
    for (auto& k : all) prices.push_back(p.wrap(k.price, 12, inner - 26 * s)), rows += 25 + 15 * float(prices.back().size());
    const float h = (44 + 14 + float(said.size()) * 17 + float(facts.size()) * 15 + 6 + rows + 48) * s, x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s, y0 = std::max(8 * s, y1 - h);
    slip_ = {x1 - w, y0, x1, y0 + h};
    const Laid laid = lay(p, 36);
    p.sheet(slip_, 36), p.t.box(slip_.x0, slip_.y0, slip_.x0 + 4 * s, slip_.y1, there ? kBlue : kRed);
    hots_.push_back({slip_, {}, {}, "ask"});
    const float x = slip_.x0 + 16 * s, r = x1 - 12 * s;
    p.type(x, y0 + 26 * s, bare(q.name), 17), p.sign(r, y0 + 26 * s, list.size() > 1 ? say("%zu armies ask", list.size()) : there ? "is there" : "has stopped", 13, kFaint, Right);
    p.t.box(x, y0 + 34 * s, r, y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = y0 + 54 * s;
    for (auto& t : said) p.type(x, y, t, 13.5f, there ? kInk : kRed), y += 17 * s;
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
