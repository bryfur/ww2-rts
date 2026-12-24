// The fights of the war as marks on the map: who of the two will give way first, and what it has cost us so far; when one is over, who has won it; and how the last week went.
// A mark is a disc, green, amber or red for us, over two bars: ours to the left, theirs to the right, each as long as what is left in them until they give way. All of it is read from
// the war as it stands, nothing of it is a rule of the war.
#include "campaign/fights.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace campaign;
constexpr int kOpened = 1 << 20;                                // the key of a fight that is a battle of companies; the others go by their square
constexpr double kResult = 7;                                   // seconds the word about its end stands on the map
static std::string bare(const std::string& s) { return s.substr(0, s.find(" (")); }
static int64_t about(int64_t n) { return n < 1000 ? (n + 5) / 10 * 10 : n < 10000 ? (n + 50) / 100 * 100 : (n + 500) / 1000 * 1000; }
static uint32_t mood(float lean) { return lean > 0.2f ? kWell : lean < -0.2f ? kRed : kAmber; }

// Once an hour, after the clashes of the hour are known.
void Ui::boutsHour(app::Game& g) {
    const Campaign& c = *g.war;
    // What a side still has in it: an attack stalls below kStalled, whoever defends gives way at about 400 and in a battle of companies at 250.
    auto left = [&](const std::vector<int>& all, bool attacks, bool opened) {
        float have = 0, weight = 0;
        for (int i : all) {
            const Unit& u = c.units[size_t(i)];
            const float floor = attacks ? kStalled : opened ? 250.0f : 400.0f, w = float(std::max(1, u.men));
            weight += w, have += u.gone_() || u.state == State::Routed || u.state == State::Withdrawing ? 0 : w * std::clamp((float(u.cohesion) - floor) / (950 - floor), 0.0f, 1.0f);
        }
        return weight > 0 ? have / weight : 0.0f;
    };
    std::vector<Bout> now;
    auto add = [&](int key, int cell, const std::vector<int>& ours, const std::vector<int>& theirs, int lost) {
        Bout b;
        b.key = key, b.cell = cell, b.ours = ours, b.theirs = theirs, b.lost = lost, b.since = c.hour;
        int push = 0;
        float a = 0, d = 0;
        for (int i : ours) push += c.units[size_t(i)].assault >= 0;
        for (int i : theirs) push -= c.units[size_t(i)].assault >= 0;
        b.attack = push > 0;
        for (int i : ours) a += c.power(c.units[size_t(i)], b.attack);
        for (int i : theirs) d += c.power(c.units[size_t(i)], !b.attack);
        const Bout* was = nullptr;
        for (auto& o : bouts_) if (o.key == key) was = &o;
        if (was) b.since = was->since, b.us0 = was->us0, b.them0 = was->them0, b.born = was->born, b.attack = push ? push > 0 : was->attack, b.men = was->men;
        else b.born = time_;
        b.us = left(ours, b.attack, key >= kOpened), b.them = left(theirs, !b.attack, key >= kOpened);
        if (!was) b.us0 = b.us, b.them0 = b.them;
        // Division by division: one that leaves the fight, or comes to it later, is neither lost nor won. 20,000 dead stood here for two that had marched off.
        for (int i : ours) { const int m = c.units[size_t(i)].men; b.men.try_emplace(i, m, m).first->second.second = m; }
        if (was) for (int i : was->ours) if (c.units[size_t(i)].gone_()) if (auto k = b.men.find(i); k != b.men.end()) k->second.second = 0;
        int gone = 0;
        for (auto& [i, m] : b.men) gone += std::max(0, m.first - m.second);
        b.lost = std::max(lost, gone);
        // At first by what they bring, and from then on by who tires sooner at the pace of these hours.
        const float hours = float(c.hour - b.since), first = std::log2(std::max(0.05f, a) / std::max(0.05f, d)) * 0.5f;
        const float mine = b.us / std::max(0.004f, (b.us0 - b.us) / std::max(1.0f, hours)), his = b.them / std::max(0.004f, (b.them0 - b.them) / std::max(1.0f, hours));
        const float k = std::min(1.0f, hours / 8);
        b.lean = std::clamp(first * (1 - k) + std::log2((mine + 1) / (his + 1)) * 0.6f * k, -1.0f, 1.0f);
        Spot m{}, q{};                                          // between the two
        for (int i : ours) { const Spot s = spot(g, c.units[size_t(i)].cell); m.x += s.x / double(ours.size()), m.y += s.y / double(ours.size()); }
        for (int i : theirs) { const Spot s = spot(g, c.units[size_t(i)].cell); q.x += s.x / double(theirs.size()), q.y += s.y / double(theirs.size()); }
        b.at = {(m.x + q.x) / 2, (m.y + q.y) / 2};
        now.push_back(std::move(b));
    };
    std::set<int> busy;
    for (auto& f : g.fights) if (ownFight(g, f) && !f.theirs.empty()) {
        add(kOpened + f.key, f.cell, f.ours, f.theirs, f.us.men - f.us.menNow);
        for (int i : f.ours) busy.insert(i);
    }
    for (auto& k : clashes_) if (!k.hours && !k.defenders.empty()) {
        const bool we = c.friends(g.nation, c.units[size_t(k.attackers[0])].nation);
        const auto &ours = we ? k.attackers : k.defenders, &theirs = we ? k.defenders : k.attackers;
        if (std::none_of(ours.begin(), ours.end(), [&](int i) { return busy.count(i) > 0; })) add(k.cell, k.cell, ours, theirs, 0);
    }
    // Over: a battle of companies has its own word, heard in boutOver(). Of the others the ground tells.
    for (auto& b : bouts_) if (b.key < kOpened && c.hour - b.since >= 3 && std::none_of(now.begin(), now.end(), [&](auto& n) { return n.key == b.key || n.cell == b.cell || std::any_of(n.ours.begin(), n.ours.end(), [&](int i) { return i == b.ours[0]; }); })) {
        // Ground changes hands when somebody walks onto it: a garrison that has laid down its arms, or a division that has gone back, has not held it. "11 fights won, 0 lost" stood there while two sectors of the Maginot line surrendered.
        const bool ours = c.friends(g.nation, c.owner[size_t(b.cell)]) && (b.attack || std::any_of(c.units.begin(), c.units.end(), [&](const Unit& u) { return u.cell == b.cell && u.inField() && c.friends(g.nation, u.nation); }));
        boutEnds(g, b, b.attack ? ours || std::none_of(b.theirs.begin(), b.theirs.end(), [&](int i) { return c.units[size_t(i)].cell == b.cell; }) : ours);
    }
    bouts_ = std::move(now);
    std::erase_if(ends_, [&](auto& e) { return e.hour < c.hour - 7 * 24; });
}

void Ui::boutEnds(app::Game& g, const Bout& b, bool won) {
    if (!won && b.attack && b.lost < 100) return;               // broken off before it was one: nobody has lost anything
    ends_.push_back({b.at, time_, g.war->hour, b.lost, won, b.attack});
    if (aloft_) sound::play(won ? sound::Cue::Stamp : sound::Cue::Paper);
    g.report(say("fight over: %s, %d lost", won ? b.attack ? "taken" : "held" : b.attack ? "beaten off" : "given up", b.lost));
}
// The word of a battle of companies about its end.
void Ui::boutOver(app::Game& g, const Event& e) {
    const Bout* b = nullptr;
    for (auto& k : bouts_) if (k.key >= kOpened && k.cell == e.cell && std::find(k.ours.begin(), k.ours.end(), e.unit) != k.ours.end()) b = &k;
    Bout was;
    if (b) was = *b;
    else if (e.cell < 0) return;
    else was.at = spot(g, e.cell), was.attack = g.war->law[size_t(e.cell)] != g.nation;
    if (const size_t n = e.text.find("We lost "); n != std::string::npos) { std::string t; for (size_t i = n + 8; i < e.text.size() && (std::isdigit(uint8_t(e.text[i])) || e.text[i] == ','); ++i) if (e.text[i] != ',') t += e.text[i]; was.lost = std::max(was.lost, std::atoi(t.c_str())); }
    boutEnds(g, was, e.text.find("the position is ours") != std::string::npos || (was.attack && e.text.find(battlefield::kWeStand) != std::string::npos) || (!was.attack && e.text.find(battlefield::kTheyStand) != std::string::npos));
}

void Ui::drawBouts(Paint& p, app::Game& g) {
    boutOver_ = -1;
    if (plans_ == 2 || skies_ || waters_ || countries_ || p.v.camera.dist > 2.6e6) return;
    const float s = p.s;
    struct Drawn { float x, y; size_t first; int n; float lean, us, them; double born; int lost; };
    std::vector<Drawn> all;
    for (size_t i = 0; i < bouts_.size(); ++i) {                // those that would lie on one another are one mark
        const Bout& b = bouts_[i];
        const Pixel q = p.at(b.at);
        if (!q.ok) continue;
        Drawn* near = nullptr;
        for (auto& d : all) if (std::hypot(d.x - q.x, d.y - q.y) < 30 * s) near = &d;
        if (!near) { all.push_back({q.x, q.y, i, 1, b.lean, b.us, b.them, b.born, b.lost}); continue; }
        const float k = 1 / float(near->n + 1);
        near->lean += (b.lean - near->lean) * k, near->us += (b.us - near->us) * k, near->them += (b.them - near->them) * k, near->n++, near->lost += b.lost, near->born = std::max(near->born, b.born);
    }
    int number = 0;
    for (auto& d : all) {
        const Rect r{d.x - 15 * s, d.y - 11 * s, d.x + 15 * s, d.y + 18 * s};
        const bool on = over(r) && !hot(mx_, my_);
        const float grow = moves_ ? 1 + 0.7f * float(std::exp(-std::max(0.0, time_ - d.born) * 3)) : 1, k = (on ? 1.15f : 1) * grow;       // a new one catches the eye
        const uint32_t ink = mood(d.lean);
        p.t.disc(d.x, d.y, 10 * s * k, ink, kPaper), p.cross(d.x, d.y, 4.2f * s * k, 2.2f * s * k, kPaper);
        const float y = d.y + 12.5f * s, half = 13 * s;
        p.t.box(d.x - half - 1.5f * s, y - 1.5f * s, d.x + half + 1.5f * s, y + 5 * s, kPaper);
        p.t.box(d.x - half, y, d.x - half + (half - 0.8f * s) * d.us, y + 3.5f * s, kBlue);
        p.t.box(d.x + half - (half - 0.8f * s) * d.them, y, d.x + half, y + 3.5f * s, kInk);
        if (d.n > 1) p.t.disc(d.x + 10 * s, d.y - 8 * s, 6.5f * s, kPaper, ink), p.sign(d.x + 10 * s, d.y - 4 * s, say("%d", d.n), 10.5f, kInk, Centre);
        const size_t which = d.first;
        if (on) boutOver_ = int(which), boutMany_ = d.n, boutLost_ = d.lost;
        hots_.push_back({r, [this, &g, which] { boutGo(g, which); }, {}, say("bout:%d", ++number)});
    }
    // What came of those that are over: for some seconds, going up a little.
    int shown = 0;
    for (size_t i = ends_.size(); i-- > 0 && shown < 5;) {
        const auto& e = ends_[i];
        const double age = time_ - e.time;
        if (age > kResult || age < 0) continue;
        const Pixel q = p.at(e.at);
        if (!q.ok) continue;
        const float a = float(std::clamp((kResult - age) / 1.5, 0.0, 1.0)), y = q.y - 12 * s - (moves_ ? float(std::min(1.0, age * 2)) * 12 * s : 12 * s);
        const std::string t = std::string(e.won ? e.attack ? "Position taken" : "Position held" : e.attack ? "Attack beaten off" : "Position lost") + (e.lost >= 50 ? ", " + thousands(about(e.lost)) + " lost" : "");
        const float w = p.t.width(t, {13 * s, 0, 0, 0.012f, Text::Sign}) + 14 * s;
        p.t.box(q.x - w / 2, y - 14 * s, q.x + w / 2, y + 5 * s, alpha(e.won ? kWell : kRed, a)), p.sign(q.x, y, t, 13, alpha(kPaper, a), Centre);
        ++shown;
    }
}

// There: into the battle, if there is one, else down to those who fight.
void Ui::boutGo(app::Game& g, size_t k) {
    if (k >= bouts_.size()) return;
    const Bout b = bouts_[k];
    for (auto& f : g.fights) if (b.key == kOpened + f.key) return goTo(g, app::Game::Fight(f));
    // None yet: it opens where he looks, with one of his own that fights there.
    // One that is all but decided is over before he is there.
    if (b.us > 0.15f && b.them > 0.15f) for (int i : b.ours) if (const Unit& u = g.war->units[size_t(i)]; commanded(g, i) && u.nation == g.nation && g.war->types[size_t(u.type)].kind != Type::Fortress && (!b.attack || u.assault >= 0)) {
        int foe = -1;
        for (int k : b.theirs) if (foe < 0 && sighted(k)) foe = k;
        if (leadTo(g, i, foe, b.cell, !b.attack)) return;
        g.formations = {i};
        break;
    }
    g.lookAt(b.at.x, b.at.y, 180e3);
}

// Under the pointer: who, against whom, and how it goes.
void Ui::boutTag(const app::Game& g, std::string& a, std::string& b, uint32_t& ink) const {
    if (boutOver_ < 0 || size_t(boutOver_) >= bouts_.size()) return;
    const Bout& k = bouts_[size_t(boutOver_)];
    const Campaign& c = *g.war;
    auto who = [&](const std::vector<int>& all, bool ours) {
        if (all.size() != 1) return say("%zu ", all.size()) + (ours ? "of our divisions" : "divisions");
        const auto* seen = ours ? nullptr : sighted(all[0]);
        return ours ? bare(c.units[size_t(all[0])].name) : seen && !seen->name.empty() ? bare(seen->name) : std::string("an enemy division");
    };
    a = boutMany_ > 1 ? say("%d fights side by side", boutMany_) : k.attack ? who(k.ours, true) + (k.ours.size() == 1 ? " attacks " : " attack ") + who(k.theirs, false) : capital(who(k.theirs, false)) + (k.theirs.size() == 1 ? " attacks " : " attack ") + who(k.ours, true);
    b = std::string(k.lean > 0.2f ? "going well" : k.lean < -0.2f ? "going badly" : "undecided") + (boutLost_ >= 10 ? ", " + thousands(about(boutLost_)) + " of ours lost" : "") + ". Click to go there";
    ink = k.lean < -0.2f ? kRed : kInk;
}

// How the last seven days went, for the head of the list of his armies. Empty: nobody has fought.
std::string Ui::weekSays(const app::Game& g, float& lean) const {
    int won = 0, gone = 0;
    for (auto& e : ends_) (e.won ? won : gone)++;
    if (!won && !gone) return "";
    int64_t lost = 0;
    const Nation& n = g.war->nations[g.nation];
    const Morning* then = nullptr;
    for (auto& m : mornings_) if (m.hour <= g.war->hour - 7 * 24 || !then) then = &m;
    if (then) lost = n.dead + n.prisoners - then->nations[g.nation].dead - then->nations[g.nation].prisoners;
    lean = float(won - gone) / float(won + gone);
    return say("%d %s won, %d lost", won, won == 1 ? "fight" : "fights", gone) + (lost >= 50 ? "; " + thousands(about(lost)) + " men lost" : "");
}

// How an attack of his gets on: for a word at the head of its arrow, the head of the diary and the colour of its sign in the list.
Ui::March Ui::advance(const app::Game& g, int h) const {
    const Campaign& c = *g.war;
    const Hq& q = c.hqs[size_t(h)];
    March m;
    m.hq = h;
    if (!c.war(g.nation) || pencils_.count(h)) return m;
    if (q.orderIn >= 0) { if (q.order.stance == Stance::Attack) m.goal = q.order.objective, m.line = "the order arrives in " + hours(q.orderIn), m.brief = "ordered"; return m; }
    int near = -1, cost = 0, since = 0;
    bool broad = false;
    if (c.striking(q)) {
        m.goal = q.running.objective, cost = q.total, since = q.bestAt, near = c.togo(h);
        if (q.phase != Hq::Goes) { m.stuck = q.phase == Hq::Stands, m.line = q.phase == Hq::Stands ? "has stopped" : q.phase == Hq::Halted ? "halted by your order" : q.phase == Hq::Rests ? "rests" : "is assembling"; return m; }
    } else if (q.leave == Hq::ByCourse && !q.held && (q.chosen.plan == Hq::Drive || q.chosen.plan == Hq::Trap || q.chosen.plan == Hq::Broad)) {
        broad = q.chosen.plan == Hq::Broad, m.goal = q.chosen.objective, cost = q.cost, since = broad ? -1 : q.nearAt, near = q.near < 900 ? q.near : -1;
    } else if (q.leave == Hq::ByStaff && !q.held && q.stance == Stance::Attack && (q.plan == Hq::Drive || q.plan == Hq::Trap || q.plan == Hq::Broad)) {        // by its staff's plan, which he has accepted
        broad = q.plan == Hq::Broad || q.objective < 0, m.goal = q.objective, cost = q.cost;
        if (!broad) for (int i : under(g, h)) if (const Unit& u = c.units[size_t(i)]; u.inField() && u.state != State::Mobilising) if (const int d = c.ground->apart(u.cell, q.objective); near < 0 || d < near) near = d;
    } else return m;
    // What its divisions do, and what holds back those that do nothing.
    int fight = 0, march = 0, raw = 0, all = 0, why[9] = {};
    size_t most = 1;
    for (int i : under(g, h)) if (const Unit& u = c.units[size_t(i)]; c.types[size_t(u.type)].kind != Type::Fortress && !c.types[size_t(u.type)].local) {
        ++all;
        if (u.state == State::Mobilising) ++raw;
        else if (u.assault >= 0 || u.state == State::Away) ++fight;
        else if (u.train != Rail::None || u.next >= 0 || !u.path.empty()) ++march;
        else ++why[size_t(u.reason)];
    }
    for (size_t k = 2; k < 9; ++k) if (why[k] > why[most]) most = k;
    const int begun = std::max(q.began, q.since), still = since >= 0 ? c.hour - std::max(since, begun) : 0;
    auto divisions = [](int n) { return n == 1 ? std::string("one division") : say("%d divisions", n); };
    m.stuck = !fight && !march && (broad ? c.hour - begun >= 12 : still >= 14);
    if (broad) m.line = fight ? say("%d of its %d divisions fighting", fight, all) : march ? divisions(march) + " marching up" : c.hour - begun < 12 ? "is getting ready" : "nobody is fighting";
    else m.line = near < 0 ? "on the march" : near <= 1 ? "just outside" : say("%d km to go", near * 8);
    m.brief = m.line;
    if (!broad && !fight && march && still >= 14) m.line += ", " + divisions(march) + " marching up";
    if (still >= 36) m.line += say(", no ground for %d days", (still + 12) / 24);
    if (cost >= 50) m.line += ", " + thousands(about(cost)) + " lost";
    if (raw * 3 >= all && !fight) m.why = capital(divisions(raw)) + (raw == 1 ? " is" : " are") + " still being called up";
    if (!m.stuck) return m;
    m.brief = "held up";
    const bool strong = m.why.empty() && why[most] && most == size_t(Reason::TooStrong);
    if (m.why.empty()) m.why = why[most] ? capital(campaign::words(Reason(most))) : "Its divisions hold where they stand";
    // And what it would need: reckoned once an hour.
    if (strong && m.goal >= 0) {
        auto& k = needs_[h];
        if (k.first != c.hour) {
            Directive d;
            d.stance = Stance::Attack, d.objective = m.goal, d.price = c.striking(q) ? q.running.price : Directive::Careful;
            const auto who = c.striking(q) ? c.goers(h) : c.everybody(h);
            const auto r = c.reckon(h, d, who);
            const int more = r.odds > 0 && r.odds < std::max(100, r.needs) && !who.empty() ? int(std::ceil(double(who.size()) * (double(std::max(100, r.needs)) / r.odds - 1))) : 0;
            k = {c.hour, more};
        }
        if (k.second > 0) m.why += k.second == 1 ? std::string(": one more division is needed") : say(": about %d more divisions are needed", k.second);
    }
    return m;
}
std::vector<Ui::March> Ui::marches(const app::Game& g) const {
    std::vector<March> all;
    if (!g.war || !g.war->war(g.nation)) return all;
    for (size_t h = 0; h < g.war->hqs.size(); ++h) if (const Hq& q = g.war->hqs[h]; q.nation == g.nation && q.level <= 2 && (q.held || q.leave == Hq::ByCourse || (q.leave == Hq::ByStaff && q.level == 2)) && !under(g, int(h)).empty()) if (March m = advance(g, int(h)); !m.line.empty()) all.push_back(std::move(m));
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.stuck > b.stuck; });
    return all;
}

// The head of the diary: what he has ordered, how far it has come, and what holds it up. A click goes there.
float Ui::marchRows(Paint& p, app::Game& g, float y) {
    const auto& all = marches_;
    if (all.empty()) return y;
    const Campaign& c = *g.war;
    const float s = p.s, x = diary_.x0 + 12 * s, e = diary_.x1 - 12 * s;
    const size_t most = 5;
    for (size_t k = 0; k < std::min(all.size(), most); ++k) {
        const March& m = all[k];
        const Hq& q = c.hqs[size_t(m.hq)];
        std::string who = bare(q.name), way = q.leave == Hq::ByCourse && !q.held ? q.chosen.name : q.leave == Hq::ByStaff && !q.held ? m.goal >= 0 ? "its own plan, " + english(c.place(m.goal)) : "its own plan" : m.goal >= 0 ? "Attack " + english(c.place(m.goal)) : "";
        if (way.starts_with("Attack ") && way.size() > 7) way = way.substr(7);        // "3rd Army: towards Merzig"
        if (way.starts_with("Cut off the enemy ")) way = "pocket " + way.substr(18);
        if (!way.empty()) who += ": " + way;
        const auto why = m.why.empty() ? std::vector<std::string>{} : p.lines(m.why + ".", 12.5f, e - x);
        const auto line = p.lines(m.line, 12.5f, e - x);
        const float tall = (19 + 14 * float(line.size() + why.size())) * s;
        const Rect r{diary_.x0 + 5 * s, y, diary_.x1 - 5 * s, y + tall};
        if (over(r)) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.07f));
        p.t.box(diary_.x0 + 5 * s, y + 3 * s, diary_.x0 + 8 * s, y + tall - 3 * s, m.stuck ? kRed : kBlue);
        if (const Text::Style in{13.5f * s, 0, 0, 0.012f, Text::Sign}; p.t.width(who, in) > e - x) { while (who.size() > 8 && p.t.width(who + "\u2026", in) > e - x) chop(who); who += "\u2026"; }
        p.sign(x, y + 14 * s, who, 13.5f, kBlue);
        for (size_t i = 0; i < line.size(); ++i) p.sign(x, y + (28 + 14 * float(i)) * s, line[i], 12.5f, m.stuck ? kRed : kInk);
        for (size_t i = 0; i < why.size(); ++i) p.sign(x, y + (28 + 14 * float(line.size() + i)) * s, why[i], 12.5f, m.stuck ? kRed : kFaint);
        hots_.push_back({r, [this, &g, h = m.hq] { const Spot t = middle(g, under(g, h)); g.formations = {app::Game::kStaffKey + h}; if (t.x != 0) g.lookAt(t.x, t.y, 450e3); sound::play(sound::Cue::Paper); }, {}, say("march:%zu", k + 1)});
        y += tall + 1 * s;
    }
    if (all.size() > most) p.sign(x, y + 11 * s, say("and %zu more: Orders", all.size() - most), 11.5f, kFaint), y += 15 * s;
    p.t.box(x, y + 2 * s, e, y + 2 * s + std::max(1.0f, s), alpha(kInk, 0.45f));
    return y + 5 * s;
}

// The day in one line, as our staff sees it: ground, men on both sides, supplies.
void Ui::dayDone(app::Game& g, int hour) {
    const Campaign& c = *g.war;
    const std::vector<uint8_t> before = std::exchange(groundWas_, c.owner);
    if (before.size() != c.owner.size() || mornings_.size() < 2 || !c.war(g.nation)) return;
    // What we hold ourselves: Poland's towns are not lost by France. And what goes over to somebody who is not our enemy is not lost either: Germany gave the Soviet Union 8,000 square km by treaty, in one day.
    int moved = 0, given = 0, theirs_ = 0;                      // theirs_: what those beside us lost to the enemy
    std::map<uint8_t, int> to;
    for (int k : c.ground->landCells) if (const uint8_t was = before[size_t(k)], is = c.owner[size_t(k)]; was != is) { if (is == g.nation) ++moved; else if (was == g.nation) { if (c.enemies(g.nation, is) || !is) --moved; else ++given, ++to[is]; } else if (c.friends(g.nation, was) && c.enemies(g.nation, is)) ++theirs_; }
    const auto &now = mornings_[mornings_.size() - 1].nations, &then = mornings_[mornings_.size() - 2].nations;
    auto lost = [&](size_t n) { return now[n].dead + now[n].prisoners - then[n].dead - then[n].prisoners; };
    int64_t ours = lost(g.nation), theirs = 0;
    for (size_t n = 1; n < now.size() && n < then.size(); ++n) if (c.enemies(g.nation, uint8_t(n))) theirs += lost(n);
    const int64_t km = int64_t(moved) * 64;
    if (!km && given < 4 && theirs_ < 8 && ours < 300 && theirs < 500) return;             // nothing that anybody would write down: "the front did not move, we lost 50 men" stood there every other day of the winter
    // Supplies of those near the enemy.
    int64_t stores = 0, many = 0;
    for (auto& u : c.units) if (u.nation == g.nation && u.inField() && (u.assault >= 0 || u.state == State::Away || c.faced(u))) stores += c.stores(u), ++many;
    std::string t = km > 0 ? "Yesterday we gained " + thousands(km) + " km\u00b2" : km < 0 ? "Yesterday we lost " + thousands(-km) + " km\u00b2" : std::string(theirs_ >= 8 ? "Yesterday our own front did not move" : "Yesterday the front did not move");
    if (theirs_ >= 8) t += km ? ", and our allies lost " + thousands(int64_t(theirs_) * 64) + " km\u00b2" : ". Our allies lost " + thousands(int64_t(theirs_) * 64) + " km\u00b2";
    if (given >= 4) t += ". " + thousands(int64_t(given) * 64) + " km\u00b2 went over to " + the(c.nations[size_t(std::max_element(to.begin(), to.end(), [](auto& a, auto& b) { return a.second < b.second; })->first)].name);
    t += ours < 50 ? ". We had hardly any losses" : ". We lost " + thousands(about(ours)) + " men";
    bool others = false;
    for (size_t n = 1; n < now.size(); ++n) others |= n != g.nation && c.friends(g.nation, uint8_t(n)) && c.war(uint8_t(n)) && lost(n) > 200;
    if (theirs >= 200) t += ", the enemy" + std::string(others ? " on all fronts" : "") + " about " + thousands((theirs + 100) / (theirs < 2000 ? 200 : 1000) * (theirs < 2000 ? 200 : 1000));
    if (many && stores / many < 600) t += stores / many < 350 ? ". Supplies are very short at the front" : ". Supplies are getting short at the front";
    const int mark = km > 0 || (km == 0 && theirs > ours * 3 / 2) ? 1 : km < 0 || ours > theirs * 3 / 2 ? 2 : 0;
    news_.push_back({hour, t + ".", mark, 2, false, {}, false, 0, false, true});
}
}  // namespace ui
