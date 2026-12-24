// Fronts on which nothing moves (src/campaign/quiet.cpp): the sheet on which each army is given something to do with the weeks, one click each; the slip for a raid at a place he
// points to; what patrols and raids bring home; and on the map wire where works stand, what every army is about, and the raids of this night.
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace campaign;
constexpr int kStaff = app::Game::kStaffKey;
constexpr float kWide = 318, kEdge = 12;
static std::string bare(const std::string& s) { return s.substr(0, s.find(" (")); }
static const char* const kWord[] = {"Usual", "Dig", "Train", "Patrol", "Rest"};
static const char* const kDoes[] = {
    "A little of everything, nothing in earnest",
    "Dig: wire, mines and positions grow, for whoever holds this sector. Nobody trains, and the men tire of the work",
    "Train: divisions improve, the green ones most. A third of the men are away from the line, and digging almost stops",
    "Patrol: we learn who is opposite, how strong they are and what they plan, and find ways through their wire. Men are lost every night, and the enemy grows alert",
    "Rest: leave and quiet in turns. Morale recovers, and nothing else is done"};
static const char* const kDone[] = {"decides for itself", "digs", "trains", "patrols", "rests"};

// Asked by every picture, so it is worked out once an hour.
const Campaign::Calm& Ui::calmOf(const app::Game& g, int h) const {
    if (calmsAt_ != g.war->hour || calmsWar_ != g.wars) calms_.clear(), calmsAt_ = g.war->hour, calmsWar_ = g.wars;
    const auto it = calms_.find(h);
    return it != calms_.end() ? it->second : calms_[h] = g.war->calm(h);
}
std::vector<int> Ui::lulls(const app::Game& g) const {
    std::vector<int> out;
    const Campaign& c = *g.war;
    if (!c.calms || !c.war(g.nation)) return out;
    std::map<int, int> touched;
    for (size_t h = 0; h < c.hqs.size(); ++h) if (c.hqs[h].nation == g.nation && c.hqs[h].level <= 2 && c.ends(int(h)) == int(h) && std::none_of(c.landings.begin(), c.landings.end(), [&](auto& l) { return l.live() && l.hq == int(h) && l.phase < campaign::Landing::Ashore; })) if (const auto k = calmOf(g, int(h)); k.divisions && k.quiet) out.push_back(int(h)), touched[int(h)] = k.faced;
    // Where nobody of his has an enemy before him there is no front, quiet or not: the commands at home are not asked what they do with it.
    if (std::none_of(out.begin(), out.end(), [&](int h) { return touched[h] > 0 || c.hqs[size_t(h)].ordered; })) return {};
    std::stable_sort(out.begin(), out.end(), [&](int a, int b) { return (c.hqs[size_t(a)].wish != Hq::Content) != (c.hqs[size_t(b)].wish != Hq::Content) ? c.hqs[size_t(a)].wish != Hq::Content : (touched[a] > 0) > (touched[b] > 0); });
    return out;
}

// Whether the sheet lies there to be seen, and not under something else.
bool Ui::lullLies(const app::Game& g) const { return lull_ && slips_.top(kLull) && tool_ != Tool::Raid && papers_ && g.formations.empty() && !modal() && openAir(g) < 0 && openSea(g) < 0; }
static bool someAsk(const Campaign& c, const std::vector<int>& all) { return std::any_of(all.begin(), all.end(), [&](int h) { return c.hqs[size_t(h)].wish != Hq::Content; }); }
void Ui::lullLay(app::Game& g, bool came) {
    if (run_.on) g.paused = true;                               // the days that ran by themselves are over
    g.formations.clear(), wireAside(g), airHq_ = -1, tool_ = Tool::None;
    if (g.squadron >= 0) chooseSea(g, -1);
    slips_.lay({.which = kLull, .his = false, .gone = [this] { lull_ = lullCame_ = false, lullShown_.clear(), lullTop_ = 0; }}, around(g));
    lull_ = true, lullCame_ = came;
}
// Those he has had before him go on as they are. Whoever still asks and stood further down comes next.
void Ui::lullClose(app::Game& g) {
    if (lullLies(g)) for (int h : lullShown_) g.war->nod(h);
    lullShown_.clear(), lullTop_ = 0;
    if (!someAsk(*g.war, lulls(g))) slips_.close(kLull, around(g));
}
// The button: brings it to the top; only what is seen can be put away.
void Ui::lullOpen(app::Game& g) {
    if (lullLies(g)) lullClose(g);
    else if (ask_ || pool_) refusal_ = ask_ ? "Answer your armies first" : "Assign the new divisions first", refusedAt_ = -1;
    else slips_.close(kRaid, around(g)), lullLay(g, lullCame_);
}
void Ui::lullTell(app::Game& g, int hq, Duty d) {
    Campaign& c = *g.war;
    std::string who;
    int n = 0;
    for (int h : lulls(g)) if (hq < 0 || h == hq) if (d != Duty::Patrol || calmOf(g, h).faced) c.tell(h, d), dutyOf_[h] = d, ++n, who = c.hqs[size_t(h)].name;
    if (!n) { refusal_ = "No enemy troops face it", refusedAt_ = -1; return; }
    sound::play(sound::Cue::Pencil);
    static const char* const all[] = {"decide for themselves", "dig", "train", "patrol", "rest"};
    news_.push_back({c.hour, n == 1 ? who + " " + kDone[int(d)] + " while its front is quiet." : say("%d armies on quiet fronts %s.", n, all[int(d)]), 0, 1, false, {}});
    g.report("lull: " + (n == 1 ? who : say("%d armies", n)) + ": " + kWord[int(d)]);
}

// Every hour: somebody asks what to do. The sheet comes by itself and holds the clock, unless his hands are full.
void Ui::lullHour(app::Game& g) {
    const Campaign& c = *g.war;
    if (lullSeen_ == c.hour || !begun_) return;
    lullSeen_ = c.hour;
    std::erase_if(found_, [&](auto& f) { return c.hour - f.hour > 6 * 24 || c.hour < f.hour || (f.thin && !c.enemies(g.nation, c.owner[size_t(f.cell)])); });
    if (!c.calms || fronts()) { slips_.close(kLull, around(g)); return; }
    const auto all = lulls(g);
    if (all.empty()) { slips_.close(kLull, around(g)); return; }
    // An army he has told what to do with quiet weeks goes back to it when its front is quiet again: he is not asked twice.
    for (int h : all) if (c.hqs[size_t(h)].wish == Hq::Idle) if (const auto it = dutyOf_.find(h); it != dutyOf_.end() && it->second != Duty::Usual) {
        g.war->tell(h, it->second), calmsAt_ = -1;
        static const char* const again[] = {"", "digs again", "trains again", "patrols again", "rests again"};
        news_.push_back({c.hour, bare(c.hqs[size_t(h)].name) + " " + again[int(it->second)] + ", as you ordered: its front is quiet.", 0, 1, true, base(g, h).at}), g.report("as he said: " + c.hqs[size_t(h)].name);
    }
    if (lull_ || !aloft_ || !g.front || modal() || ask_ || pool_ || drawing_ || tool_ != Tool::None || slips_.his() || (!pencils_.empty() && g.paused) || teaching(g) || lead_.stage != Leading::Quiet) return;
    // Who has the enemy before him and does not know what to do, or can no more. While he attacks somewhere, not for two weeks: until then they do as ever.
    int n = 0, oldest = c.hour;
    for (int h : all) if (const Hq& q = c.hqs[size_t(h)]; q.wish != Hq::Content && calmOf(g, h).faced) ++n, oldest = std::min<int>(oldest, q.wished);
    bool attacks = false;
    for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == g.nation && q.level <= 2 && !under(g, int(h)).empty()) attacks |= (q.runs && q.running.stance == Stance::Attack) || q.leave == Hq::ByCourse || (q.leave == Hq::ByStaff && q.stance == Stance::Attack);
    if (!n || c.hour < lullAt_ + 7 * 24 || (attacks && c.hour < oldest + 14 * 24) || (poolHour_ != c.hour && askHour_ != c.hour && !evening_.due(oldest, c.hour, clockRan_))) return;
    evening_.came(clockRan_);
    ++rings_, lullAt_ = c.hour, lullLay(g, true);
    sound::play(sound::Cue::Paper), g.report(say("lull: %d %s", n, n == 1 ? "army asks" : "armies ask"));
}
void Ui::lullHear(app::Game& g, const Event& e) {
    if (e.weight < 2) return;
    const Matter m = fromTheLine(e.text);
    if (heed(m) == Heed::Noted && m != Matter::ThinPlace) return;       // it stands in the diary
    const bool warned = e.hq >= 0 && g.war->hqs[size_t(e.hq)].warned == e.hour;
    found_.push_back({e.hour, e.cell, e.hq, warned, e.hq >= 0 && e.cell >= 0 && g.war->hqs[size_t(e.hq)].shown == e.hour && g.war->hqs[size_t(e.hq)].thin == e.cell, e.text}), sound::play(warned ? sound::Cue::Telephone : sound::Cue::Telegram), g.report("found: " + e.text);
    if (heed(m) != Heed::Stops) return;
    // The sheet "From the line" says it, if nothing lies over it; what he has in hand he lays down for it. Else the slip under the clock.
    hush(g);
    if (!drawing_ && !slips_.his()) g.formations.clear(), tool_ = Tool::None;
    if (!aloft_ || modal() || ask_ || pool_ || lull_ || slips_.his() || drawing_ || !papers_ || openAir(g) >= 0 || openSea(g) >= 0) tellNow(g, plain(e.text), "", e.cell >= 0 ? spot(g, e.cell) : Spot{});
}

// ---- The sheet -------------------------------------------------------------------------------------------------------------
void Ui::lullSheet(Paint& p, app::Game& g) {
    if (!lullLies(g) || !slips_.shows(kLull, frame_)) return;
    const Campaign& c = *g.war;
    const auto all = lulls(g);
    if (all.empty()) return;
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, inner = w - 28 * s, row = 21 * s;
    const int most = 5, top = std::clamp(lullTop_, 0, std::max(0, int(all.size()) - most)), n = std::min(most, int(all.size()));
    lullTop_ = top;
    for (int i = top; i < top + n; ++i) lullShown_.insert(all[size_t(i)]);
    std::vector<std::vector<std::string>> says;
    std::vector<Campaign::Calm> are;
    float h = (44 + 30 + 40) * s;
    for (int i = top; i < top + n; ++i) {
        const Hq& q = c.hqs[size_t(all[size_t(i)])];
        const auto k = calmOf(g, all[size_t(i)]);
        std::string t = q.word;
        if (q.wish == Hq::Idle) t = k.faced ? "Its front is quiet. What should it do?" : "It stands in reserve. What should it do?";
        else if (q.wish == Hq::Worn) t = k.faced ? "Its men have been in the line too long. Rest them, or morale will suffer." : "Its men are tired of the work. Rest them, or morale will suffer.";
        else if (q.wish == Hq::Finished) t = q.duty == Duty::Dig ? "There is hardly anything left to build here." : q.duty == Duty::Train ? "It has learnt all it can behind a front." : "It is rested.";
        else if (t.empty()) t = q.duty == Duty::Usual ? "It digs a little and waits, and morale slowly falls." : q.duty == Duty::Dig ? say("Field works grow by about %.0f %% each week%s.", std::max(1.0f, c.pace(all[size_t(i)], Duty::Dig).works / 10), calendar::dateOf(c.hour / 24).month <= 2 ? " while the ground is frozen" : "") : q.duty == Duty::Train ? say("Its divisions fight about %.1f %% better each week, and gain less the more they know.", c.pace(all[size_t(i)], Duty::Train).better) : q.duty == Duty::Patrol ? "In two weeks it will have identified most of the enemy opposite." : say("It will be rested in %s.", k.weary < 90 ? "a week" : say("%d weeks", (k.weary + 83) / 84).c_str());
        are.push_back(k), says.push_back(p.wrap(t, 12, inner));
        h += (20 + 14 + 24 + 14 * float(says.back().size()) + 9) * s;
    }
    const float x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s, y0 = std::max(8 * s, y1 - h);
    slip_ = {x1 - w, y0, x1, y0 + h};
    const Laid laid = lay(p, 51);
    p.sheet(slip_, 51), p.t.box(slip_.x0, slip_.y0, slip_.x0 + 4 * s, slip_.y1, kBlue);
    hots_.push_back({slip_, {}, [this](int k) { lullTop_ -= k; }, "lull"});
    const float x = slip_.x0 + 16 * s, r = x1 - 12 * s;
    p.title(x, y0 + 27 * s, "Quiet fronts", 23);
    if (int(all.size()) > n) {
        p.sign(r - 44 * s, y0 + 26 * s, say("%d to %d of %zu", top + 1, top + n, all.size()), 12, kFaint, Right);
        button(p, {r - 40 * s, y0 + 12 * s, r - 21 * s, y0 + 30 * s}, "<", 0, false, top ? std::function<void()>([this] { lullTop_ -= 5; }) : std::function<void()>{}, kInk, "lull:up");
        button(p, {r - 19 * s, y0 + 12 * s, r, y0 + 30 * s}, ">", 0, false, top + n < int(all.size()) ? std::function<void()>([this] { lullTop_ += 5; }) : std::function<void()>{}, kInk, "lull:down");
    }
    p.t.box(x, y0 + 34 * s, r, y0 + 34 * s + l, alpha(kInk, 0.6f));
    auto chips = [&](float x0, float y, int hq, Duty now, bool patrol) {
        const float cw = (r - x0 - 9 * s) / 4;
        for (int d = 1; d < 5; ++d) {
            const Rect k{x0 + float(d - 1) * (cw + 3 * s), y, x0 + float(d - 1) * (cw + 3 * s) + cw, y + row};
            const bool on = hq >= 0 && int(now) == d, live = d != int(Duty::Patrol) || patrol || on;
            button(p, k, kWord[d], 0, on, live ? std::function<void()>([this, &g, hq, d, on] { lullTell(g, hq, on ? Duty::Usual : Duty(d)); }) : std::function<void()>{}, kBlue, hq < 0 ? say("lull:all:%s", kWord[d]) : "lull:" + c.hqs[size_t(hq)].name + ":" + kWord[d]);
            if (over(k)) hint_ = live ? on ? "Click again and the army decides for itself" : kDoes[d] : "No enemy troops face it";
        }
    };
    float y = y0 + 40 * s;
    p.sign(x, y + 15 * s, "All", 13.5f, kInk), chips(x + 30 * s, y, -1, Duty::Usual, true), y += 30 * s;
    for (int i = 0; i < n; ++i) {
        const int hq = all[size_t(top + i)];
        const Hq& q = c.hqs[size_t(hq)];
        const auto& k = are[size_t(i)];
        const int whole = int(under(g, hq).size());             // as many as the list at the left says
        p.t.box(x, y - 4 * s, r, y - 4 * s + l, kRule);
        const Rect name{x, y, r, y + 30 * s};
        if (over(name)) p.t.box(name.x0 - 4 * s, name.y0 - 2 * s, name.x1, name.y1, alpha(kWash, 0.5f));
        p.type(x, y + 13 * s, bare(q.name), 14, q.wish != Hq::Content ? kRed : kBlue);
        p.sign(r, y + 13 * s, say(whole > k.divisions ? "%d of %d divisions" : whole == 1 ? "%d division" : "%d divisions", k.divisions, whole) + (k.faced ? k.foes ? say(", %d opposite, %d identified", k.foes, k.named) : ", no enemy seen opposite" : ", behind the line"), 11.5f, kFaint, Right);
        // What it is worth, in what the war reckons with.
        const float quarter = (r - x) / 4;
        const std::pair<std::string, std::string> facts[] = {{"works ", say("%d %%", (k.made + 5) / 10)}, {"morale ", say("%d %%", (k.heart + 5) / 10)}, {"skill ", say("%d", (k.skill + 5) / 10)}, {"away ", say("%d %%", (k.away + 5) / 10)}};
        for (int j = 0; j < 4; ++j) { const float a = p.sign(x + quarter * float(j), y + 27 * s, facts[j].first, 11.5f, kFaint); (void)a; p.type(x + quarter * float(j) + p.t.width(facts[j].first, {11.5f * s, 0, 0, 0.012f, Text::Sign}) + 2 * s, y + 27 * s, facts[j].second, 11.5f, kInk); }
        if (over(name)) hint_ = "Works: field works beyond what the men dig anyway. Skill: 50 is an average division. Away: in training or on leave. Click to see the army";
        hots_.push_back({name, [this, &g, hq] { const Base b = base(g, hq); if (b.divisions) g.lookAt(b.at.x, b.at.y, std::clamp(b.wide * 3.2, 200e3, 500e3)); }, {}, "lull:show:" + q.name});
        y += 34 * s;
        chips(x, y, hq, q.duty, k.faced > 0), y += 24 * s;
        for (auto& t : says[size_t(i)]) p.type(x, y + 10 * s, t, 12, kInk), y += 14 * s;
        y += 9 * s;
    }
    y = slip_.y1 - 33 * s;
    const bool line = std::any_of(all.begin(), all.end(), [&](int q) { return calmOf(g, q).faced > 0; });
    button(p, {x, y, x + 150 * s, y + 24 * s}, "Plan a raid", 0, false, line ? std::function<void()>([this] { tool_ = Tool::Raid, sound::play(sound::Cue::Pencil); }) : std::function<void()>{}, kRed, "lull:raid");
    button(p, {r - 70 * s, y, r, y + 24 * s}, "Done", 0, true, [this, &g] { lullClose(g), sound::play(sound::Cue::Slide); }, kInk, "lull:done");
}

// ---- A raid ----------------------------------------------------------------------------------------------------------------
void Ui::raidPoint(app::Game& g, Spot at) {
    const Campaign& c = *g.war;
    const int cell = c.ground->cellAt(at.x, at.y);
    const auto v = c.considerForay(cell, false);
    if (!v) { refusal_ = v.answer == Answer::Worn ? "The division there has raided in the last few days, or goes tonight" : "Choose a place on the enemy's side of a quiet front", refusedAt_ = -1; return; }
    slips_.lay({.which = kRaid, .his = true, .hand = g.formations, .about = [this, &g] { return g.war && raidAt_ >= 0 && bool(g.war->considerForay(raidAt_, false)); }, .gone = [this] { raidAt_ = -1; }}, around(g));
    raidAt_ = v.cell, sound::play(sound::Cue::Pencil), g.report("raid: " + c.place(v.cell));
}
void Ui::raidSign(app::Game& g, bool big) {
    const auto v = g.war->foray(raidAt_, big);
    slips_.close(kRaid, around(g));
    if (!v) { refusal_ = "It cannot raid tonight", refusedAt_ = -1; return; }
    const std::string who = bare(g.war->units[size_t(v.unit)].name);
    sound::play(sound::Cue::Stamp), news_.push_back({g.war->hour, who + " raids tonight, " + g.war->place(v.cell) + ".", 0, 1, true, spot(g, v.cell)}), g.report("raid ordered: " + who + (big ? ", a battalion" : ", a company"));
    if (lullCame_ && !someAsk(*g.war, lulls(g))) slips_.close(kLull, around(g));          // it answers for nobody: whoever still asks lies there again
}
void Ui::raidSheet(Paint& p, app::Game& g) {
    if (raidAt_ < 0 || modal() || openAir(g) >= 0 || openSea(g) >= 0 || !slips_.shows(kRaid, frame_)) return;
    const Campaign& c = *g.war;
    const Campaign::Venture small = c.considerForay(raidAt_, false), big = c.considerForay(raidAt_, true);
    if (!small) return;
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, inner = w - 28 * s;
    const Unit& u = c.units[size_t(small.unit)];
    int seen = 0;
    std::string who;
    for (auto& [i, k] : seen_) if (c.enemies(g.nation, k.nation) && k.cell >= 0 && c.ground->apart(k.cell, small.cell) <= 1) { ++seen; if (!k.name.empty()) who += (who.empty() ? "" : ", ") + bare(k.name); }
    std::string t = bare(u.name) + " crosses the lines " + (small.hour / 24 == c.hour / 24 ? "tonight" : "in the coming night") + ". Opposite: " + (seen ? who.empty() ? say("%d division%s, not yet identified.", seen, seen == 1 ? "" : "s") : who + (seen > 1 ? say("; %d in all.", seen) : ".") : std::string("no troops that we know of."));
    const auto lines = p.wrap(t, 13, inner);
    const float h = (44 + 17 * float(lines.size()) + 2 * 50 + 8 + 34) * s, x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s, y0 = y1 - h;
    slip_ = {x1 - w, y0, x1, y1};
    const Laid laid = lay(p, 52);
    p.sheet(slip_, 52), p.t.box(slip_.x0, slip_.y0, slip_.x0 + 4 * s, slip_.y1, kRed);
    hots_.push_back({slip_, {}, {}, "raid"});
    const float x = slip_.x0 + 16 * s, r = x1 - 12 * s;
    std::string place = c.place(small.cell);
    p.type(x, y0 + 26 * s, "A raid, " + (place.find(' ') == std::string::npos ? "at " + place : place), 15.5f), p.t.box(x, y0 + 34 * s, r, y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = y0 + 52 * s;
    for (auto& a : lines) p.type(x, y, a, 13), y += 17 * s;
    y -= 6 * s;
    for (int k = 0; k < 2; ++k) {
        const auto& v = k ? big : small;
        const Rect b{x, y, r, y + 46 * s};
        p.t.box(b.x0, b.y0, b.x1, b.y1, over(b) ? alpha(kRed, 0.16f) : alpha(kRed, 0.05f)), p.t.frame(b.x0, b.y0, b.x1, b.y1, l, alpha(kRed, over(b) ? 1 : 0.55f));
        p.type(x + 8 * s, y + 17 * s, k ? "A battalion, with artillery" : "A company, in silence", 14, kRed);
        p.sign(r - 8 * s, y + 17 * s, say("succeeds %d times in 10", std::clamp((v.odds + 5) / 10, 1, 9)), 12, kInk, Right);
        p.sign(x + 8 * s, y + 34 * s, say("%d men, about %d losses. ", v.men, std::max(5, v.lose / 5 * 5)) + (k ? "Destroys enemy posts too." : "Brings prisoners if it succeeds."), 12, kFaint);
        hots_.push_back({b, [this, &g, k] { raidSign(g, k); }, {}, k ? "raid:battalion" : "raid:company"});
        y += 50 * s;
    }
    y += 6 * s;
    button(p, {r - 70 * s, y, r, y + 23 * s}, "Cancel", 0, false, [this, &g] { slips_.close(kRaid, around(g)); }, kInk, "raid:drop");
    p.sign(x, y + 15 * s, "We will hear by six in the morning.", 12, kFaint);
}

// ---- What they bring home ------------------------------------------------------------------------------------------------------
void Ui::foundSheet(Paint& p, app::Game& g) {
    if (found_.empty() || lull_ || slips_.his() || tool_ != Tool::None || !g.formations.empty() || modal() || ask_ || pool_ || openAir(g) >= 0 || openSea(g) >= 0) return;
    const Campaign& c = *g.war;
    const Found f = found_.back();
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, inner = w - 28 * s;
    const auto lines = p.wrap(f.text, 13, inner);
    const float h = (44 + 17 * float(lines.size()) + 34) * s, x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s, y0 = y1 - h;
    slip_ = {x1 - w, y0, x1, y1};
    const Laid laid = lay(p, 53);
    p.sheet(slip_, 53), p.t.box(slip_.x0, slip_.y0, slip_.x0 + 4 * s, slip_.y1, f.warned ? kRed : kBlue);
    hots_.push_back({slip_, {}, {}, "found"});
    const float x = slip_.x0 + 16 * s, r = x1 - 12 * s;
    const std::string day = dateOf(f.hour / 24);
    p.type(x, y0 + 26 * s, "From the front, " + day.substr(0, day.rfind(' ')), 15.5f);
    if (found_.size() > 1) p.sign(r, y0 + 26 * s, say("%zu more", found_.size() - 1), 12, kFaint, Right);
    p.t.box(x, y0 + 34 * s, r, y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = y0 + 52 * s;
    for (auto& a : lines) p.type(x, y, a, 13, f.warned ? kRed : kInk), y += 17 * s;
    y = y1 - 33 * s;
    float a = x;
    if (f.cell >= 0) button(p, {a, y, a + 62 * s, y + 24 * s}, "Show", 0, false, [&g, this, f] { const Spot at = spot(g, f.cell); g.lookAt(at.x, at.y, 260e3); }, kBlue, "found:show"), a += 66 * s;
    if (f.hq < 0 && c.asksLeave() && c.counsel.said == f.hour) button(p, {a, y, a + 90 * s, y + 24 * s}, "Send them", 0, false, [this, &g] { g.war->heed(), found_.pop_back(), newsDone(g), sound::play(sound::Cue::Pencil), g.report("general staff: send them"); }, kRed, "found:send");
    else if (f.warned && f.hq >= 0 && c.hqs[size_t(f.hq)].duty != Duty::Dig && calmOf(g, f.hq).quiet) button(p, {a, y, a + 122 * s, y + 24 * s}, "Man the line", 0, false, [this, &g, h = f.hq] { lullTell(g, h, Duty::Dig), found_.pop_back(), newsDone(g); }, kRed, "found:line"), a += 126 * s;
    else if (f.cell >= 0 && c.considerForay(f.cell, false)) button(p, {a, y, a + 90 * s, y + 24 * s}, "Raid there", 0, false, [this, &g, f] { raidPoint(g, spot(g, f.cell)), found_.pop_back(); }, kRed, "found:raid");
    button(p, {r - 62 * s, y, r, y + 24 * s}, "Read", 0, true, [this, &g] { found_.pop_back(), sound::play(sound::Cue::Slide), newsDone(g); }, kInk, "found:read");
}

// ---- On the map -------------------------------------------------------------------------------------------------------------------
void Ui::drawLull(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    if (!c.calms || skies_ || plans_ == 2 || !c.war(g.nation)) return;
    const float s = p.s;
    const double dist = p.v.camera.dist;
    // Wire, a cross for each fifth of what can be built, on the side the enemy is on.
    if (dist < 700e3) for (auto& e : c.earth) if (e.made >= 100 && c.friends(g.nation, e.nation)) {
        int dx = 0, dy = 0;
        for (int d = 0; d < 8; ++d) if (const int q = c.ground->step(e.cell, d); q >= 0 && c.ground->land[size_t(q)] && !c.friends(g.nation, c.owner[size_t(q)])) dx += kDx[d], dy += kDy[d];
        if (!dx && !dy) dy = 1;
        const double n = std::hypot(dx, dy), ux = dx / n, uy = dy / n;
        const Spot at = spot(g, e.cell);
        const int k = (e.made + 100) / 200;
        for (int i = 0; i < k; ++i) {
            const double side = (i - (k - 1) / 2.0) * 1700;
            if (const Pixel q = p.at({at.x + ux * 3700 - uy * side, at.y + uy * 3700 + ux * side}); q.ok) p.cross(q.x, q.y, 3.4f * s, 2.8f * s, alpha(kHalo, 0.8f)), p.cross(q.x, q.y, 3.4f * s, 1.3f * s, kBlue);
        }
    }
    if (dist < 2.2e6) for (int h : lulls(g)) if (const Hq& q = c.hqs[size_t(h)]; q.duty != Duty::Usual) {
        const Pixel at = p.at(base(g, h).at);
        if (!at.ok) continue;
        const std::string t = kDone[int(q.duty)];
        const float w = p.t.width(t, {12 * s, 0, 0, 0.012f, Text::Sign}) + 12 * s;
        p.t.box(at.x - w / 2, at.y + 16 * s, at.x + w / 2, at.y + 32 * s, alpha(kPaper, 0.92f)), p.t.frame(at.x - w / 2, at.y + 16 * s, at.x + w / 2, at.y + 32 * s, 1.2f * s, kBlue), p.sign(at.x, at.y + 28 * s, t, 12, kBlue, Centre);
    }
    auto arrow = [&](int unit, int cell, bool dash) { if (unit >= 0 && size_t(unit) < c.units.size()) p.arrow(p.path({spot(g, c.units[size_t(unit)].cell), spot(g, cell)}), 1.8f * s, 3 * s, 11 * s, {alpha(kRed, 0.9f), kHalo, 1.4f * s, dash ? 8 * s : 0, false}); };
    for (auto& f : c.forays) if (c.units[size_t(f.unit)].nation == g.nation) arrow(f.unit, f.cell, false);
    if (raidAt_ >= 0) if (const auto v = c.considerForay(raidAt_, false)) arrow(v.unit, v.cell, true);
    if (!found_.empty() && found_.back().cell >= 0) {
        const double r = std::max(6e3, 13 * s * p.metresPerPixel());
        p.stroke(p.ring(spot(g, found_.back().cell), r, r), 2.4f * s, 2.4f * s, {kRed, kHalo, 1.4f * s, 0, false});
    }
}
}  // namespace ui
