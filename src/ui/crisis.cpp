// Governments on the desk: what the Chancellery wants to do and asks for, and a crisis between states while it lasts. Shown is only
// what our diplomats report and what everybody can see; what a government is ready for behind its doors stays there.
#include "sound/cue.hpp"
#include "ui.hpp"
#include "calendar.hpp"
#include <algorithm>
#include <cstdlib>

namespace ui {
using namespace campaign;
using states::States;
static const char* const kSure[] = {"a guess", "likely", "sure"};
static const char* const kStage[] = {"It rests", "The question is raised", "They talk", "A conference sits", "Agreed: the land is handed over", "Troops are on the march", "It is war", "It is settled", "It is taken", "The claim rests"};
static int question(const Campaign& c, const std::string& id) { return c.cabinets ? c.cabinets.data->question(id) : -1; }
static bool lasts(const States::Crisis& k) { return k.stage > States::Quiet && k.stage < States::Settled; }

// One switch for all of it. Until the campaign has it, the player decides.
template <class C> static bool playerDecides() { if constexpr (requires { C::playerDecides; }) return C::playerDecides; else return true; }
bool Ui::decides() { static const bool governed = std::getenv("WW2_GOVERNED") != nullptr; return !governed && playerDecides<Campaign>(); }       // the variable is for tests of the other way

bool Ui::calm(const app::Game& g) {
    const Campaign& c = *g.war;
    if (c.war(g.nation)) return false;
    if (!c.cabinets) return true;
    const int me = c.cabinets.power[g.nation];
    for (size_t i = 0; i < c.cabinets.data->questions.size(); ++i) if (const auto& k = c.cabinets.states.crisis(int(i)); k.stage >= States::Talks && lasts(k) && (k.claimant == me || c.cabinets.data->questions[i].target == me)) return false;
    return true;
}
// The middle of the land it is about, on land of it; else the capital of whoever it is asked of.
bool Ui::placeOf(const Campaign& c, int question, double& x, double& y) {
    const auto& gives = c.cabinets.gives[size_t(question)];
    double n = 0, sx = 0, sy = 0, best = 1e18;
    auto ours = [&](int k) { return !c.ground->area.empty() && std::find(gives.begin(), gives.end(), c.ground->area[size_t(k)]) != gives.end(); };
    if (!gives.empty()) for (int k : c.ground->landCells) if (ours(k)) sx += c.ground->mapX(k), sy += c.ground->mapY(k), ++n;
    if (n > 0) { for (int k : c.ground->landCells) if (ours(k)) if (const double d = std::hypot(c.ground->mapX(k) - sx / n, c.ground->mapY(k) - sy / n); d < best) best = d, x = c.ground->mapX(k), y = c.ground->mapY(k); return true; }
    const int target = c.cabinets.data->questions[size_t(question)].target;
    if (target >= 0) for (auto& t : c.ground->cities) if (t.capital && t.country == c.cabinets.nation[size_t(target)]) return x = c.ground->mapX(t.cell), y = c.ground->mapY(t.cell), true;
    return false;
}

// The papers that the governments bring, made anew every hour; answers go to where they are decided.
void Ui::governments(app::Game& g) {
    Campaign& c = *g.war;
    for (size_t k = 0; k < g.answers.size();) {
        const app::PaperAnswer a = g.answers[k];
        if (!a.id.starts_with("ask:")) { ++k; continue; }
        g.answers.erase(g.answers.begin() + long(k)), std::erase_if(g.papers, [&](auto& q) { return q.id == a.id; });
        if (!c.cabinets) continue;
        const int row = c.cabinets.data->row(a.id.substr(4, a.id.find('@') - 4));
        if (row < 0) continue;
        c.answer(row, a.answer == 0 ? states::Reply::Go : a.answer == 1 ? states::Reply::Later : states::Reply::No, 90), wroteAt_ = -1;
        g.report("chancellery " + c.cabinets.data->acts[size_t(row)].id + (a.answer == 0 ? ": yes" : a.answer == 1 ? ": not yet" : ": no"));
    }
    if (!c.cabinets || c.hour * 2 + (endShown_ && !end_) == wroteAt_) return;
    const auto& d = *c.cabinets.data;
    std::vector<std::string> open;
    auto put = [&](app::Paper q) {
        open.push_back(q.id);
        for (auto& o : g.papers) if (o.id == q.id) { q.hour = o.hour; o = std::move(q); return; }
        g.papers.push_back(std::move(q));
    };
    if (g.front) for (auto& a : c.asks()) {
        const auto& r = d.acts[size_t(a.row)];
        const std::string act = "act:" + std::to_string(a.row) + ":", named = "act:" + r.id + ":";          // the war economy writes it, with prices: then this one is not wanted
        if (std::any_of(g.papers.begin(), g.papers.end(), [&](auto& o) { return o.id.starts_with(act) || o.id.starts_with(named); })) continue;
        app::Paper q;
        q.id = "ask:" + r.id + "@" + std::to_string(a.due), q.from = "Reich Chancellery", q.title = r.text, q.hour = c.hour, q.due = a.due * 24;
        if (r.what == states::Row::Claim) for (int about : r.about) {
            const auto& w = d.questions[size_t(about)];
            if (!q.placed) q.placed = placeOf(c, about, q.x, q.y);
            q.state = true;                                     // troops march, or a neighbour is threatened: that does not wait in a tray
            q.text += (q.text.empty() ? "" : "\n") + capital(w.title) + (w.target >= 0 ? ", in " + d.powers[size_t(w.target)].name + "." : ".");
            for (auto& line : reported(c, about)) q.text += "\n" + line;
        }
        if (q.text.empty()) q.text = "The Chancellery asks for the consent of the High Command.";
        q.answers = {{"Agreed", "On " + dateOf(a.due) + "."}, {"Not yet", "It comes back after three months."}, {"No", "The claim rests for four to nine months, then it is raised again."}};
        if (!decides()) q.kind = app::Paper::Notice, q.state = true, q.answers.clear(), q.text += "\nThe Chancellery has decided it, for " + dateOf(a.due) + ".";
        put(std::move(q));
    }
    for (size_t i = 0; i < d.questions.size(); ++i) {
        const auto& k = c.cabinets.states.crisis(int(i));
        const auto& w = d.questions[i];
        const int me = c.cabinets.power[g.nation];
        const bool mine = me >= 0 && ((k.claimant >= 0 ? k.claimant : w.claimant) == me || w.target == me);
        if (!lasts(k) || me < 0 || k.stage == States::Fighting) {               // over: how it ended is said once; a war says it itself
            if (auto it = turns_.find(int(i)); it != turns_.end()) {
                turns_.erase(it);
                if (mine && k.stage != States::Fighting) call(g, capital(w.title) + ": " + kStage[int(k.stage)] + ".", k.stage == States::Quiet || k.stage == States::Dropped ? "Nothing is taken and nothing given." : "", {}), news_.push_back({c.hour, capital(w.title) + ": " + kStage[int(k.stage)] + ".", 0, 2, false, {}}), g.report("crisis " + w.id + ": " + kStage[int(k.stage)]), typed();
            }
            continue;
        }
        if (!mine || !g.front) continue;                                    // of what others have with one another the diary tells
        app::Paper q;
        q.id = "crisis:" + w.id + "@" + std::to_string(k.opened), q.kind = app::Paper::Notice, q.from = "Foreign Office", q.title = capital(w.title), q.hour = c.hour, q.due = c.hour + 48;
        q.placed = placeOf(c, int(i), q.x, q.y);
        put(std::move(q));
        // A turn in it is worth a slip.
        const int turn = int(k.stage) * 100000 + (k.due < 0 ? 0 : k.due);
        if (auto [it, fresh] = turns_.try_emplace(int(i), turn); !fresh && it->second != turn) {
            it->second = turn;
            call(g, capital(w.title) + ": " + kStage[int(k.stage)] + ".", k.due >= c.hour / 24 ? "Until " + dateOf(k.due) + "." : "", {}, DeskPaper), wirePaper_ = open.back(), g.report("crisis " + w.id + ": " + kStage[int(k.stage)]), sound::play(sound::Cue::Telephone);
        }
    }
    std::erase_if(g.papers, [&](auto& q) { return (q.id.starts_with("ask:") || q.id.starts_with("crisis:")) && std::find(open.begin(), open.end(), q.id) == open.end(); });
}
// One line for each government of whom more than words is to be expected, the most dangerous first.
std::vector<std::string> Ui::reported(const Campaign& c, int about) const {
    const auto& d = *c.cabinets.data;
    std::vector<std::pair<int, std::string>> some;
    for (int p = 0; p < int(d.powers.size()); ++p) {
        if (p == d.questions[size_t(about)].claimant || !c.cabinets.nation[size_t(p)]) continue;
        const auto r = c.cabinets.states.report(p, about);
        if (r.stand >= 2) some.push_back({r.stand, r.text.substr(0, r.text.find_last_not_of('.') + 1) + " (" + kSure[int(r.sure)] + ")."});
    }
    std::stable_sort(some.begin(), some.end(), [](auto& a, auto& b) { return a.first > b.first; });
    std::vector<std::string> out;
    for (auto& s : some) if (out.size() < 5) out.push_back(s.second);
    if (out.empty()) out.push_back("Our diplomats expect protests and no more.");
    return out;
}

// The crisis itself: a column for each government, what it has done, and what is said to be behind it; at the foot what one can do.
void Ui::crisisSheet(Paint& p, app::Game& g, const app::Paper& q) {
    Campaign& c = *g.war;
    const int about = question(c, q.id.substr(7, q.id.find('@') - 7));
    if (about < 0 || !lasts(c.cabinets.states.crisis(about))) { open_.clear(); return; }
    const auto& d = *c.cabinets.data;
    const auto& w = d.questions[size_t(about)];
    const auto& k = c.cabinets.states.crisis(about);
    const int me = c.cabinets.power[g.nation], today = c.hour / 24;
    const float s = p.s, l = std::max(1.0f, s), col = 178 * s;
    // Who is in it: both sides, whoever has done something, whoever is expected to. No more than six.
    struct Column { int power, stand; states::States::Report r; };
    std::vector<Column> all;
    for (int i = 0; i < int(d.powers.size()); ++i) if (c.cabinets.nation[size_t(i)] && i != k.claimant) if (const auto r = c.cabinets.states.report(i, about); i == w.target || k.did[i] || r.stand >= 2) all.push_back({i, i == w.target ? 100 : k.did[i] * 10 + r.stand, r});
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.stand > b.stand; });
    if (all.size() > 5) all.resize(5);
    const float wide = std::max({560 * s, float(all.size()) * col + 60 * s, p.t.width(q.title, {21 * s, 0, 0, 0, Text::Typewriter}) + 200 * s});
    std::vector<std::vector<std::string>> words;
    size_t longest = 0;
    for (auto& a : all) words.push_back(p.wrap(a.r.text, 12.5f, col - 22 * s)), longest = std::max(longest, words.back().size());
    const bool mine = k.claimant == me && decides();
    const float high = (236 + float(longest) * 16 + (mine ? 40 : 0)) * s, x0 = std::floor(p.v.w / 2 - wide / 2), y0 = std::floor(p.v.h / 2 - high / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 45));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 15);
    p.sheet({x0, y0, x0 + wide, y0 + high}, 15);
    const float x = x0 + 30 * s, e = x0 + wide - 30 * s;
    float y = y0 + 48 * s;
    p.type(x, y, q.title, 21), p.type(e, y, dateOf(today), 13, kFaint, Right);
    std::string state = d.powers[size_t(k.claimant)].name + (w.target >= 0 ? " asks this of " + d.powers[size_t(w.target)].name : "") + ". " + kStage[int(k.stage)];
    if (k.stage == States::Conference && k.host >= 0) state += ", called by " + d.powers[size_t(k.host)].name;
    p.sign(x, y + 20 * s, state + ".", 13, kFaint);
    if (k.due >= today) p.type(e, y + 20 * s, say("%d day%s left", k.due - today, k.due - today == 1 ? "" : "s"), 13.5f, k.due - today <= 7 ? kRed : kInk, Right);
    y += 32 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.7f)), y += 26 * s;
    static const char* const rung[] = {"Looks on", "Protests", "Mans its border", "Calls up reservists", "Mobilises", "War"};
    for (size_t i = 0; i < all.size(); ++i) {
        const auto& a = all[i];
        const float cx = x + float(i) * col, right = cx + col - 14 * s;
        if (i) p.t.box(cx - 9 * s, y - 14 * s, cx - 9 * s + l, y + (62 + float(longest) * 16) * s, kRule);
        p.type(cx, y, d.powers[size_t(a.power)].name, 14.5f, a.power == w.target ? kRed : kInk);
        // Five steps to war: filled what everybody has seen, open what is expected.
        const float bw = (right - cx - 4 * 3 * s) / 5;
        for (int n = 0; n < 5; ++n) {
            const Rect b{cx + float(n) * (bw + 3 * s), y + 10 * s, cx + float(n) * (bw + 3 * s) + bw, y + 19 * s};
            const uint32_t ink = n >= 3 ? kRed : kInk;
            if (n < k.did[a.power]) p.t.box(b.x0, b.y0, b.x1, b.y1, alpha(ink, 0.8f));
            p.t.frame(b.x0, b.y0, b.x1, b.y1, l, alpha(ink, n < int(a.r.stand) ? 0.9f : 0.25f));
        }
        p.sign(cx, y + 36 * s, rung[std::min<int>(k.did[a.power], 5)], 13), p.sign(right, y + 36 * s, kSure[int(a.r.sure)], 12, kFaint, Right);
        for (size_t n = 0; n < words[i].size(); ++n) p.type(cx, y + (56 + float(n) * 16) * s, words[i][n], 12.5f, kInk);
    }
    y = y0 + high - (mine ? 98 : 58) * s;
    p.sign(x, y, "Dark: what it has done. Outlined: what our diplomats expect of it.", 12, kFaint);
    if (!decides() && k.claimant == me) p.sign(x, y + 24 * s, "The Chancellery leads these talks.", 13, kInk);
    if (mine) {
        y += 14 * s;
        const bool talks = k.stage == States::Talks, before = k.stage >= States::Talks && k.stage <= States::Agreed;
        auto f = [](bool on, std::function<void()> run) { return on ? run : std::function<void()>{}; };
        button(p, {x, y, x + 104 * s, y + 25 * s}, "A week sooner", 0, false, f(talks && k.due - today > 9, [this, &g, about, due = k.due] { g.war->setDay(about, due - 7), g.report("crisis: sooner"); }), kBlue, "crisis:sooner");
        button(p, {x + 110 * s, y, x + 214 * s, y + 25 * s}, "A week later", 0, false, f(talks, [this, &g, about, due = k.due] { g.war->setDay(about, due + 7), g.report("crisis: later"); }), kBlue, "crisis:later");
        button(p, {x + 230 * s, y, x + 344 * s, y + 25 * s}, "Let it rest", 0, false, f(before || k.stage == States::Marched, [this, &g, about] { g.war->drop(about), wroteAt_ = -1, open_.clear(), g.report("crisis: dropped"); }), kInk, "crisis:drop");
        button(p, {x + 350 * s, y, x + 464 * s, y + 25 * s}, forcing_ == about ? "Yes: march" : "March now", 0, false, f(before, [this, &g, about] {
            if (forcing_ != about) { forcing_ = about; return; }      // asked twice: this is war, most likely
            g.war->force(about), forcing_ = -1, wroteAt_ = -1, open_.clear(), g.report("crisis: force"), sound::play(sound::Cue::Stamp);
        }), kRed, "crisis:force");
    }
    if (g.papers.size() > 1) for (size_t i = 0; i < g.papers.size(); ++i) if (g.papers[i].id == q.id)
        button(p, {e - 212 * s, y0 + high - 44 * s, e - 108 * s, y0 + high - 18 * s}, "Next paper", 0, false, [this, next = g.papers[(i + 1) % g.papers.size()].id] { open_ = next, choice_ = -1, readTop_ = 0; }, kBlue, "papers:next");
    if (q.placed) button(p, {x, y0 + high - 44 * s, x + 104 * s, y0 + high - 18 * s}, "On the map", 0, false, [this, &g, at = Spot{q.x, q.y}] { open_.clear(), g.lookAt(at.x, at.y, 500e3); }, kBlue, "paper:where");
    button(p, {e - 100 * s, y0 + high - 44 * s, e, y0 + high - 18 * s}, "Put away", 0, false, [this] { sound::play(sound::Cue::Slide), open_.clear(), forcing_ = -1; }, kInk, "read:away");
}
}  // namespace ui
