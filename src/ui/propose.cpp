// What calls him, and how loudly. Three places and no more: a paper of state that lies on the table; "What is asked of you" (steps.cpp); and below it one proposal of one staff, this page.
// The staffs take turns: navy, the armies on quiet fronts, intelligence, air force, factories, laboratories, the cabinet, his own objectives. Whoever has something to propose waits until it is his day and the one before him has
// been answered, or has lain there for four days; "Not now" is good for a week, in peace for a month. The button of the page it speaks of has a small blue point, and no other has one.
// Red with a number on a button is only for what is lost if he does not look: armies that wait for his word.
// And one rule for the clock: what lies over the map, a page or a paper, holds it as long as it lies there, whoever has opened it; what lies beside the map does not.
#include "campaign/chancellery.hpp"
#include "nation/speech.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"

namespace ui {
using namespace campaign;
constexpr float kWide = 304, kEdge = 12;
int breadAhead(const app::Game& g, const campaign::Country& k, int& year);          // economy.cpp
static std::string low(std::string s) { if (s.size() > 1 && !(s[1] >= 'A' && s[1] <= 'Z')) s[0] = char(std::tolower(static_cast<unsigned char>(s[0]))); return s; }
static std::string bare(const std::string& s) { return s.substr(0, s.find(" (")); }

bool Ui::pageLies() const { return works_.open || lab_.open || intel_.open || pathsOpen_ || couldOpen_ || ordersOpen_ || seaPage_ || airPage_ || tonight_ || person_.open || abroad_.ally; }

void Ui::holdPages(app::Game& g) {
    const bool lies = pageLies();
    if (lies && !pageLay_) pageRan_ = ranLast_ && !run_.on, g.paused = true;
    else if (lies && !g.paused) pageRan_ = false;               // he has started it himself behind the page
    else if (!lies && pageLay_ && std::exchange(pageRan_, false) && g.paused && !modal() && !ask_ && !pool_ && !lull_ && !slips_.his()) g.paused = false;
    pageLay_ = lies, ranLast_ = !g.paused;
}

// What one staff would propose this hour; empty: nothing.
Ui::Bid Ui::proposalOf(app::Game& g, const std::string& key) {
    const Campaign& c = *g.war;
    const bool torn = c.war(g.nation) && c.counsel.relief && c.counsel.said >= 0 && c.hour < c.counsel.said + 14 * 24;     // his staff has just told him that the front is broken
    Bid q;
    q.key = key;
    if (key == "sea") {
        if (!c.sea) return q;
        auto l = app::fleetIdeas(g);
        std::erase_if(l, [&](auto& i) { auto it = notNow_.find(i.why); return it != notNow_.end() && c.hour - it->second < 24 * 7; });
        if (l.empty()) return q;
        q.who = "The navy proposes", q.text = l[0].why, q.what = l[0].what, q.id = "sea:" + std::to_string(l[0].fleet) + ":" + std::to_string(int(l[0].order.what)) + l[0].order.where.name;
        q.go = [this, &g, i = l[0]] { takeFleet(g, i.fleet), standings_[i.fleet] = i.order; const auto m = i.order.where.middle(); g.lookAt(m.x, m.y, std::max(700e3, i.order.where.reach * 5.0)); };
    } else if (key == "send") {                                 // an army that meets nobody, and an ally who stands alone before the enemy: London in September 1939
        if (!c.war(g.nation) || std::any_of(c.units.begin(), c.units.end(), [&](const Unit& u) { return u.nation == g.nation && u.inField() && c.law[size_t(u.cell)] == g.nation && c.foesNear(g.nation, u.cell, 12) > 0; })) return q;
        int host = 0, most = 0;
        for (size_t a = 1; a < c.nations.size(); ++a) if (int(a) != g.nation && !c.nations[a].fallen && c.friends(g.nation, uint8_t(a)) && c.war(uint8_t(a)) && !c.force(g.nation, uint8_t(a))) if (const int n = c.maySend(uint8_t(a)); n > most) most = n, host = int(a);
        if (!host) return q;
        const std::string land = c.nations[size_t(host)].name;
        const Dispatch go = dispatch(c, uint8_t(host), most);
        const std::string first = go.ashore.empty() ? "" : calendar::words(go.ashore[0]);
        static const char* const many[] = {"", "One division", "Two divisions", "Three divisions", "Four divisions", "Five divisions", "Six divisions"};
        q.who = land + " stands without us", q.text = std::string(many[std::clamp(most, 1, 6)]) + " can go there now" + (go.ashore.empty() ? "." : ", the first ashore about " + first.substr(0, first.rfind(' ')) + "."), q.what = "How many, and under whose command?", q.word = "Decide", q.id = "send:" + std::to_string(host);
        q.go = [this, &g, host] { abroadOpen(g, uint8_t(host)); };
    } else if (key == "front") {                                // where nothing moves there is still the other side's wire: a thin place that patrols have found
        if (!c.calms || !c.war(g.nation)) return q;
        for (int h : lulls(g)) if (const Hq& k = c.hqs[size_t(h)]; q.id.empty() && k.thin >= 0 && c.enemies(g.nation, c.owner[size_t(k.thin)]) && c.considerForay(k.thin, false) && !notNow_.count("thin" + std::to_string(k.thin))) {
            q.who = bare(k.name) + " proposes", q.text = "Patrols have found the enemy's line thin " + c.beside(k.thin) + ".", q.what = "Send a company or a battalion over by night: prisoners, and to know who lies there.", q.id = "thin" + std::to_string(k.thin);
            q.go = [this, &g, h, cell = k.thin] { const Spot at = spot(g, cell); g.lookAt(at.x, at.y, 260e3); (void)h; raidPoint(g, at); };
        }
    } else if (key == "air") {
        airThink(g);
        const AirIdea i = airIdea_;
        if (i.hq < 0) return q;
        q.who = "The air force proposes", q.text = i.why, q.what = c.airHqs[size_t(i.hq)].name + ": " + sentence(g, i.order), q.id = i.why;
        q.go = [this, &g, i] { skies_ = true, waters_ = countries_ = false, takeAir(g, i.hq, 0), flights_[i.hq] = i.order; const Spot at = i.order.cell >= 0 ? spot(g, i.order.cell) : base(g, i.order.hq).at; if (at.x != 0) g.lookAt(at.x, at.y, 900e3); };
    } else if (key == "books") {
        const Country* k = booksOf(g);
        if (!k) return q;
        const int ration = k->economy.months().empty() ? k->economy.now().ration : k->economy.months().back().ration;
        int year = 0, then = 1000;
        if (!c.war(g.nation) && k->files->data->get("grain_spread", 0)) then = breadAhead(g, *k, year);
        if ((ration > 0 && ration < 900) || then < 800) {       // bread before guns, and before it is gone
            q.who = ration < 750 ? "The country goes hungry" : ration < 900 ? "Bread is short" : "The barns will not last", q.text = (ration < 900 ? say("The bread ration is %d %% of what people need.", ration / 10) : "There is bread now.") + (then < std::min(ration, 800) ? say(" In June %d it will be %d %%.", year, then / 10) : ""), q.what = "More grain can be bought abroad, for gold or by treaty.", q.id = "bread";
            q.page = Trade, q.go = [this, &g] { worksOpen(g, Trade), works_.good = "grain"; };
            return q;
        }
        if (k->economy.running()) return q;
        const int64_t men = k->economy.trained();
        q.who = "The factories have room", q.text = men >= 20000 ? thousands(men / 10000 * 10000) + " trained men are waiting for a division, and nothing new is being built." : "Nothing new is being built.", q.id = "idle";
        q.page = men >= 20000 ? Recruitment : Production, q.go = [this, &g, page = EcoPage(q.page)] { worksOpen(g, page); };
    } else if (key == "lab") {
        int programme = -1;
        if (labFree(g) <= 0 || !labIdea(g, q.text, q.what, programme)) return q;
        q.who = "The laboratories propose", q.id = "lab:" + std::to_string(programme);
        q.go = [this, &g, programme] { labOpen(g, programme); };
    } else if (key == "intel") {
        const Gap k = intelGap(g);
        if (!k.of || k.what == Gap::Nothing || k.text.empty()) return q;
        q.who = "What we most need to know", q.text = k.text, q.word = k.answer, q.id = k.text;
        q.go = [this, &g, k] { intelDo(g, k); };
    } else if (key == "paths") {
        if (torn) return q;                                     // "Where shall our country go in the next years?", asked the cabinet while the enemy was before Paris
        const auto& k = c.cabinets;
        if (!k || k.power[g.nation] < 0 || !pathsFresh(g)) return q;
        const auto& d = *k.data;
        q.who = "The cabinet proposes";
        int all = 0;
        for (size_t i = 0; i < d.paths.size(); ++i) if (d.paths[i].power == k.power[g.nation] && d.paths[i].here) {
            ++all;
            if (k.states.walk(int(i)).state == states::States::Walk::Taken) if (const int n = k.states.next(int(i)); n >= 0 && k.states.shut(n).empty()) q.text = "The next step can begin: " + d.steps[size_t(n)].title + ".", q.what = "Paths: " + d.paths[i].title, q.id = d.steps[size_t(n)].id;
        }
        if (q.id.empty() && all) q.text = say("Where shall our country go in the next years? There are %d paths.", all), q.id = "paths";
        if (all) q.go = [this, &g] { pathsOpen(g); };
        else q.id.clear();
    } else if (key == "aims") {
        if (book_.running() >= aims::Book::kMost) return q;
        for (auto& o : aimOffers_) if (!aimsSeen_.count(o.aim.id)) { q.who = "Set yourself an objective", q.text = o.row.title + ".", q.id = o.aim.id; break; }
        if (!q.id.empty()) q.go = [this] { aims_ = true, aimsCame_ = false; };
    } else if (key == "men") {                                  // people.cpp: a post without a man
        const int h = vacancy(g);
        if (h < 0) return q;
        const std::string name = bare(c.hqs[size_t(h)].name);
        q.who = name + " has no commander", q.text = "Its chief of staff leads. He asks where a commander would decide." + [&] { const auto who = c.candidates(h, 1); return who.empty() ? std::string() : " The General Staff proposes " + c.titled(who[0]) + "."; }(), q.word = "Look at it", q.id = "men:" + std::to_string(h);
        q.go = [this, &g, h] { postOpen(g, h); };
    } else if (key == "could") {
        for (auto& x : could_) if (!couldSeen_.count(x.id) && !x.id.starts_with("send:") && !x.id.starts_with("drill") && x.text.find("It is sending no more for now") == std::string::npos && !(torn && (x.id.starts_with("place:") || x.id.starts_with("attack:")))) { q.who = "The cabinet proposes", q.text = x.title + (x.word.empty() ? "" : ": " + low(x.word)) + ".", q.id = x.id; break; }
        if (!q.id.empty()) q.go = [this, id = q.id] { couldOpen_ = true, couldDay_ = -1, couldAt_ = couldTop_ = couldRead_ = 0, couldSaid_.clear(), couldWant_ = id; };
    }
    return q;
}

void Ui::propose(app::Game& g) {
    if (!g.war || !g.front || !g.nation || !begun_) { turn_ = {}; return; }
    const Campaign& c = *g.war;
    if (c.nations[g.nation].fallen) { turn_ = {}; return; }         // no staff is left that could propose anything
    const bool peace = !c.war(g.nation);
    if (couldOpen_) for (auto& x : could_) couldSeen_.insert(x.id);
    if (turnWar_ != g.wars) turn_ = {}, turnWar_ = g.wars, turnHour_ = -1, turnFrom_ = 0;
    // He has gone there by himself: that staff has had his ear.
    for (auto [key, open] : {std::pair{"sea", waters_ && openFleet(g) >= 0}, {"air", skies_ && airHq_ >= 0}, {"books", works_.open}, {"lab", lab_.open}, {"intel", intel_.open}, {"paths", pathsOpen_}, {"aims", aims_}, {"could", couldOpen_}})
        if (open) { if (turn_.key == key) turn_ = {}, turnFrom_ = c.hour + (peace ? 72 : 24); heardOut_[key] = c.hour; }
    // War has come, or he leads the other half now: what was proposed in peace, or to somebody else, falls away at once, and what can be done is worked out anew. On the morning of the rising the cabinet still wanted to send ships on a visit.
    if (const int whom = g.nation * 2 + peace; whom != turnFor_) { if (turnFor_ >= 0) turn_ = {}, turnHour_ = couldDay_ = -1, coulds(g); turnFor_ = whom; }
    if (turnHour_ == c.hour) return;
    turnHour_ = c.hour, abroadHour(g);
    struct Staff { const char* key; int first; };               // not before this day of the war
    static const Staff war[] = {{"send", 0}, {"men", 0}, {"sea", 0}, {"front", 1}, {"intel", 1}, {"air", 1}, {"books", 2}, {"lab", 3}, {"aims", 5}, {"paths", 6}, {"could", 8}}, calm[] = {{"books", 0}, {"men", 1}, {"intel", 3}, {"lab", 6}, {"could", 8}, {"aims", 12}, {"paths", 18}, {"sea", 40}};
    const int day = (c.hour - c.start) / 24, rest = peace ? 30 * 24 : 7 * 24;
    // An army without a commander does not wait until another staff's four days are over.
    if (!peace && turn_.key != "men") if (Bid q = proposalOf(g, "men"); q.go && !q.id.empty()) turn_ = std::move(q), turnSince_ = c.hour, g.report("proposal: " + turn_.key + ": " + turn_.text);
    // Nor does an ally who stands alone, in the first days of a war: whatever staff was speaking in peace is heard later.
    if (!peace && turn_.key != "men" && turn_.key != "send" && !heardOut_.count("send")) if (Bid q = proposalOf(g, "send"); q.go && !q.id.empty()) turn_ = std::move(q), turnSince_ = c.hour, g.report("proposal: " + turn_.key + ": " + turn_.text);
    if (!turn_.key.empty()) {                                   // still true, and not for ever
        const Bid now = proposalOf(g, turn_.key);
        if (now.go && now.id == turn_.id && c.hour < turnSince_ + (peace ? 21 : 4) * 24) { turn_ = now; return; }
        // Nobody may speak twice in a row: it lay there long enough, or its matter is over. The hour is set back, so that a staff whose matter has gone may come again after three days.
        heardOut_[turn_.key] = now.go && now.id == turn_.id ? c.hour : c.hour - rest + (peace ? 14 : 3) * 24;
        turn_ = {}, turnFrom_ = std::max(turnFrom_, c.hour + (peace ? 48 : 12));
        return;
    }
    if (c.hour < turnFrom_) return;
    auto each = [&](const Staff& k) {
        if (!turn_.key.empty() || day < k.first) return;
        if (const auto it = heardOut_.find(k.key); it != heardOut_.end() && c.hour < it->second + rest) return;
        Bid q = proposalOf(g, k.key);
        if (!q.go || q.id.empty()) return;
        // Whoever has said no to the very same thing hears of it after twice the time, then after four times: the ships off Northumberland came every week of a winter.
        if (const auto no = noes_.find(q.id); no != noes_.end() && c.hour < notNow_[q.id] + (rest << std::min(no->second, peace ? 2 : 4))) return;
        turn_ = std::move(q), turnSince_ = c.hour, g.report("proposal: " + turn_.key + ": " + turn_.text);
    };
    std::vector<Staff> line(peace ? std::begin(calm) : std::begin(war), peace ? std::end(calm) : std::end(war));
    std::stable_sort(line.begin(), line.end(), [&](auto& a, auto& b) { auto at = [&](auto& k) { const auto it = heardOut_.find(k.key); return it == heardOut_.end() ? -1000000 : it->second; }; return at(a) < at(b); });          // whoever has been silent longest
    for (auto& k : line) each(k);
}

// Below "What is asked of you", or in its place.
void Ui::proposeSheet(Paint& p, app::Game& g) {
    turnHigh_ = 0;
    if (turn_.key.empty() || !g.war || !g.formations.empty() || skies_ || waters_ || countries_ || aims_ || step_ >= 0) return;
    const float s = p.s, w = kWide * s, x0 = kEdge * s, inner = w - 30 * s;
    // What does not fit on a button beside "Not now" stands above it, and the button says yes to it.
    const bool full = p.t.width(turn_.word, {13 * s, 0, 0, 0.012f, Text::Sign}) + 108 * s > w - 14 * s;
    const std::string word = full ? "Do this" : turn_.word;
    const auto text = p.lines(turn_.text, 13.5f, inner), what = p.lines(full && turn_.what.empty() ? turn_.word + "." : turn_.what, 13.5f, inner);
    const float h = (52 + float(text.size() + what.size()) * 16.5f + (what.empty() ? 0 : 3)) * s;
    turnHigh_ = h + 8 * s;
    const float y0 = std::max(army_.y1, stepsEnd_) + 8 * s;
    if (y0 + h > p.v.h - 8 * s) return;
    const Laid laid = lay(p, 59);
    p.t.paper(x0, y0, x0 + w, y0 + h, kPaper, 9 * s, s, 59), p.t.box(x0, y0, x0 + 4 * s, y0 + h, kBlue);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}, "proposal"});
    const float x = x0 + 14 * s;
    p.sign(x, y0 + 19 * s, turn_.who, 12.5f, kBlue);
    float y = y0 + 35 * s;
    for (auto& t : text) p.sign(x, y, t, 13.5f), y += 16.5f * s;
    if (!what.empty()) y += 3 * s;
    for (auto& t : what) p.sign(x, y, t, 13.5f, kBlue), y += 16.5f * s;
    const float wide = p.t.width(word, {13 * s, 0, 0, 0.012f, Text::Sign}) + 26 * s;
    button(p, {x, y - 6 * s, x + wide, y + 15 * s}, word.c_str(), 0, false, [this, &g, go = turn_.go, key = turn_.key] { heardOut_[key] = g.war->hour, turn_ = {}, turnFrom_ = g.war->hour + 24, sound::play(sound::Cue::Paper), go(); }, kBlue, "proposal:go");
    button(p, {x + wide + 6 * s, y - 6 * s, x + wide + 76 * s, y + 15 * s}, "Not now", 0, false, [this, &g, key = turn_.key, id = turn_.id] { ++noes_[id], notNow_[id] = heardOut_[key] = g.war->hour, turn_ = {}, turnFrom_ = g.war->hour + (g.war->war(g.nation) ? 24 : 72), fleetsAt_ = airAt_ = -1, sound::play(sound::Cue::Slide); }, alpha(kInk, 0.6f), "proposal:no");
}
}  // namespace ui
