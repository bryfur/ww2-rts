// Commanders (src/campaign/people.cpp, docs/commanders.md): the plate with rank and name on the card of a formation; his sheet, who he was, what he has done in this war and how he leads; and who
// could take the post, with what each would cost, before anything is decided. A page like the others: it holds the clock while it lies there.
#include "calendar.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace campaign;
constexpr int kStaff = app::Game::kStaffKey;
constexpr float kEdge = 12, kWide = 430;
static std::string bare(const std::string& s) { return s.substr(0, std::min(s.find(" ("), s.find(", "))); }
static std::string plural(int n, const char* one) { return say("%d %s%s", n, one, n == 1 ? "" : "s"); }
static std::string list(const std::vector<std::string>& v) { std::string s; for (size_t i = 0; i < v.size(); ++i) s += (i ? i + 1 == v.size() ? " and " : ", " : "") + v[i]; return s; }
static std::string dayAndMonth(int hour) { const std::string d = dateOf(hour / 24); return d.substr(0, d.rfind(' ')); }
static std::string upper(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32); return s; }
static std::string called(const std::string& name) {            // "the 10th Army", "Army Łódź"
    for (const char* e : {" Front", " Force", " District", " Command", " Division", " Staff"}) if (name.ends_with(e)) return "the " + name;
    return !name.empty() && name[0] >= '0' && name[0] <= '9' ? "the " + name : name;
}

// ---- How he leads, in words ----------------------------------------------------------------------------------------
static const char* const kDial[] = {"Risk", "Pace", "Obedience", "Strength"};
static const char* const kRisk[] = {"very careful", "careful", "average", "bold", "very bold"};
static const char* const kPace[] = {"slow", "deliberate", "average", "quick", "very quick"};
static const char* const kObeys[] = {"goes his own way", "at times goes his own way", "average", "keeps to his orders", "keeps to them to the letter"};
static const char* const kCraft[] = {"none known", "tanks", "the prepared attack", "defence", "mountains"};
static std::string dialWord(int d, int v) { return d == 0 ? kRisk[v + 2] : d == 1 ? kPace[v + 2] : d == 2 ? kObeys[v + 2] : kCraft[v]; }
// What it means at the table: no figure of ours is hidden.
static std::string dialDoes(int d, int v) {
    if (d == 0) return v > 0 ? say("Attacks at odds up to %d %% worse than usual, and holds on longer", 12 * v) : v < 0 ? say("Asks for odds %d %% better than usual, and falls back in good time", -12 * v) : "Attacks at the usual odds of his army";
    if (d == 1) return v ? say("His orders are out %d %% %s than usual", 15 * std::abs(v), v > 0 ? "sooner" : "later") : "His orders take as long as usual in his army";
    if (d == 2) return v < 0 ? v < -1 ? "When something changes on the way of an attack he acts first and reports then, and he may not halt at the first word" : "When something changes on the way of an attack he acts first and reports then" : v > 0 ? "As soon as something changes on the way of an attack he asks" : "When something changes on the way of an attack he asks";
    static const char* const does[] = {"Prefers no kind of plan", "Prefers the drive and the pocket, where he has the tanks for it", "Prefers to bring up guns and supplies, and to attack along the whole front", "Prefers to strike back, and to step back before he has to", "Attacks in high ground where others wait"};
    return does[v];
}
// Where it is told, for whoever rests the pointer on it: "enwiki (Frieser 2005)" of the tables in words.
static std::string sourceWords(const std::string& keys) {
    static const std::map<std::string, const char*> known = {{"enwiki", "English Wikipedia"}, {"dewiki", "German Wikipedia"}, {"frwiki", "French Wikipedia"}, {"itwiki", "Italian Wikipedia"}, {"eswiki", "Spanish Wikipedia"}, {"ruwiki", "Russian Wikipedia"}, {"plwiki", "Polish Wikipedia"},
        {"fiwiki", "Finnish Wikipedia"}, {"skwiki", "Slovak Wikipedia"}, {"wikidata", "Wikidata"}, {"niehorster", "Niehorster"}, {"niehorster_org", "Niehorster"}, {"generalsdk", "generals.dk"}, {"memory", "partly from memory, not checked against a page"}};
    std::string out;
    for (size_t a = 0, depth = 0, i = 0; i <= keys.size(); ++i) {
        if (i < keys.size() && keys[i] == '(') ++depth;
        if (i < keys.size() && keys[i] == ')') --depth;
        if (i < keys.size() && (keys[i] != ',' || depth)) continue;
        const std::string one = keys.substr(a, i - a), key = one.substr(0, one.find(' '));
        const auto it = known.find(key);
        a = i + 1;
        const std::string word = it == known.end() ? key : it->second;
        if (word.empty() || out.find(word) != std::string::npos) continue;
        out += (out.empty() ? "" : ", ") + word + (one.size() > key.size() + 3 ? ", after " + one.substr(key.size() + 2, one.size() - key.size() - 3) : "");
    }
    return out.empty() ? "" : "Source: " + out;
}
static std::string inShort(const Man& m) {                      // "bold, quick, tanks": for a list
    static const char* const obeys[] = {"goes his own way", "self-willed", "", "obedient", "obeys to the letter"};
    std::string s;
    for (int d = 0; d < 4; ++d) if (const int v = m.dial[d].value) s += (s.empty() ? "" : ", ") + (d == 2 ? std::string(obeys[v + 2]) : dialWord(d, v));
    return s;
}

// ---- What he has done -----------------------------------------------------------------------------------------------
static std::string area(int squares) { const int km = squares * 64; return thousands(km < 1000 ? (km + 5) / 10 * 10 : (km + 50) / 100 * 100) + " km²"; }
std::vector<std::string> Ui::deedsOf(const app::Game& g, int m) const {
    const Campaign& c = *g.war;
    const Officer& o = c.officers[size_t(m)];
    const Deeds& d = o.all;
    std::vector<std::string> out;
    if (!d.any()) return {"Nothing yet."};
    if (d.won + d.beaten) out.push_back(plural(d.won + d.beaten, "battle") + ", " + (d.won && d.beaten ? say("%d won, %d lost.", d.won, d.beaten) : d.won ? d.won == 1 ? "won." : "all won." : d.beaten == 1 ? "lost." : "all lost."));
    if (d.taken || d.given) out.push_back((d.taken ? area(d.taken) + " taken" : std::string()) + (d.taken && d.given ? ", " : "") + (d.given ? area(d.given) + " given up" : "") + ".");
    if (!o.towns.empty()) {
        std::vector<std::string> towns;
        for (size_t i = o.towns.size() > 4 ? o.towns.size() - 4 : 0; i < o.towns.size(); ++i) towns.push_back(c.place(o.towns[i].cell) + " on " + dayAndMonth(o.towns[i].hour));
        out.push_back("Took " + list(towns) + ".");
    }
    if (d.lost) out.push_back((d.lost < 1000 ? thousands((d.lost + 5) / 10 * 10) : thousands((d.lost + 50) / 100 * 100)) + " men lost" + (d.gone ? ", " + plural(d.gone, "division") + " destroyed" : "") + ".");
    return out;
}

// ---- The plate ------------------------------------------------------------------------------------------------------
// hq or unit: whose card it is. Nothing is said of a division that nobody of name leads.
int Ui::plateMan(const app::Game& g, int hq, int unit) const {
    const Campaign& c = *g.war;
    if (!c.persons) return -1;
    return hq >= 0 ? c.believedLeader(hq) : c.friends(g.nation, c.units[size_t(unit)].nation) ? c.leaderOf(unit) : -1;
}
bool Ui::plated(const app::Game& g, int hq, int unit) const { return g.war->persons && (hq >= 0 || plateMan(g, hq, unit) >= 0); }
void Ui::plate(Paint& p, app::Game& g, Rect r, int hq, int unit) {
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s);
    const int m = plateMan(g, hq, unit);
    const bool own = hq >= 0 && c.hqs[size_t(hq)].nation == g.nation, gap = own && c.vacant(hq);
    const float bw = own ? 62 * s : 0;
    const Rect face{r.x0, r.y0, r.x1 - (own ? bw + 5 * s : 0), r.y1};
    p.t.box(face.x0, face.y0, face.x1, face.y1, over(face) && m >= 0 ? kWash : alpha(kInk, 0.05f)), p.t.frame(face.x0, face.y0, face.x1, face.y1, l, gap ? kRed : alpha(kInk, 0.45f));
    p.t.box(face.x0 + 2 * s, face.y0 + 2 * s, face.x1 - 2 * s, face.y0 + 2 * s + l, alpha(kInk, 0.15f)), p.t.box(face.x0 + 2 * s, face.y1 - 2 * s - l, face.x1 - 2 * s, face.y1 - 2 * s, alpha(kInk, 0.15f));
    const float x = face.x0 + 8 * s, room = face.x1 - x - 6 * s;
    if (m >= 0) {
        const std::string rank = c.rankOf(m);
        p.sign(x, r.y0 + 13 * s, fitting(p, rank.empty() ? "Commander" : rank, 11.5f, room), 11.5f, kFaint);
        float size = 15;
        const std::string& name = c.roll->men[size_t(m)].name;
        while (size > 10 && p.t.width(name, {size * s, 0, 0, 0, Text::Typewriter}) > room) size -= 0.5f;
        p.type(x, r.y0 + 28 * s, name, size, kInk);
        hots_.push_back({face, [this, &g, m, hq, unit] { personOpen(g, m, hq, unit); }, {}, "plate"});
        if (over(face) && !person_.open) hint_ = "Who he is, what he has done, how he leads";
    } else {
        const auto who = gap ? c.candidates(hq, 1) : std::vector<int>{};
        p.sign(x, r.y0 + 13 * s, who.empty() ? gap ? "No commander" : "Commander" : "No commander. Proposed:", 11.5f, gap ? kRed : kFaint);
        if (who.empty()) p.sign(x, r.y0 + 28 * s, gap ? "His chief of staff leads" : "Not known to us", 13.5f, gap ? kRed : kFaint);
        else p.type(x, r.y0 + 28 * s, fitting(p, c.roll->men[size_t(who[0])].name, 14, room), 14, kInk), hots_.push_back({face, [this, &g, hq] { postOpen(g, hq); }, {}, "plate"});
    }
    if (own) button(p, {face.x1 + 5 * s, r.y0 + 4 * s, r.x1, r.y1 - 4 * s}, m >= 0 ? "Replace" : "Appoint", 0, false, [this, &g, hq] { postOpen(g, hq); }, gap ? kRed : kBlue, "plate:post");
}

void Ui::personOpen(app::Game&, int m, int hq, int unit) { person_ = {true, false, m, hq, unit, 0}, sound::play(sound::Cue::Paper); }
void Ui::postOpen(app::Game& g, int hq) { postSeen_[hq] = g.war->hour, person_ = {true, true, -1, hq, -1, 0, false, person_.open && person_.roll, person_.tab, person_.rollTop}, g.report("post: " + g.war->hqs[size_t(hq)].name), sound::play(sound::Cue::Paper); }
bool Ui::personKey(int k) {
    if (!person_.open || (k != SDLK_ESCAPE && k != SDLK_RETURN)) return false;
    if (person_.list && person_.roll) person_.list = false; else if (person_.list || !person_.back) person_ = {}; else person_.list = true, person_.back = false;
    sound::play(sound::Cue::Slide);
    return true;
}

// ---- His sheet --------------------------------------------------------------------------------------------------------
// Everything that stands on it below his name, from above to below, so that the sheet is as high as it has to be.
struct PersonLine { std::string text; float size, step; uint32_t ink; bool type, head; int dial = -1; };
static std::vector<PersonLine> personLines(Paint& p, const Campaign& c, int m, bool friendly, const std::vector<std::string>& deeds, float inner) {
    const Man& k = c.roll->men[size_t(m)];
    const Officer& o = c.officers[size_t(m)];
    std::vector<PersonLine> all;
    auto head = [&](const std::string& t) { all.push_back({t, 12.5f, 25, kFaint, false, true}); };
    auto body = [&](const std::string& t, uint32_t ink = kInk, float size = 13) { for (auto& q : p.wrap(t, size, inner)) all.push_back({q, size, size + 3.5f, ink, true, false}); };
    std::string note = k.note, crime;
    if (const size_t i = note.find("War crimes: "); i != std::string::npos) crime = note.substr(i + 12), note = note.substr(0, i);
    static const std::map<std::string, const char*> verdicts = {{"convicted", "Convicted: "}, {"charged", "Charged, never judged: "}, {"acquitted", "Tried and acquitted: "}, {"overturned", "Convicted, and the verdict did not stand: "}};
    if (!k.verdict.empty()) {
        const auto it = verdicts.find(k.verdict);
        head("War crimes"), body((it == verdicts.end() ? "" : it->second) + crime, kRed);
    }
    head("In history");
    const size_t from = all.size();
    if (!note.empty()) body(note);
    else if (k.verdict.empty()) body(k.known ? "He is in the lists of his army with his posts and dates, and we have found no more about him." : "We know his name and his post, and no more.", kFaint);
    if (!note.empty()) for (size_t i = from; i < all.size(); ++i) all[i].dial = -3;
    if (friendly) {
        head("In this war");
        for (auto& t : deeds) body(t);
        for (size_t i = o.past.size() > 3 ? o.past.size() - 3 : 0; i < o.past.size(); ++i) {
            static const char* const how[] = {"left for another post", "relieved", "overrun", "dissolved", "arrested"};
            const std::string from = dayAndMonth(o.past[i].from), until = dayAndMonth(o.past[i].until);
            body(upper(called(bare(o.past[i].what))) + (from == until ? ", " + from : ", " + from + " to " + until) + ": " + how[std::min<int>(o.past[i].how, 4)] + ".", kFaint, 12.5f);
        }
    }
    head("How he leads");
    if (k.average()) body(k.known ? "Nothing is documented that would set him apart: average in everything." : "Not known: average in everything.");
    else for (int d = 0; d < 4; ++d) {
        const auto& q = k.dial[d];
        if (d == 3 && !q.value) continue;
        all.push_back({kDial[d], 13, 19, kInk, false, false, d});
        if (!q.why.empty()) for (auto& t : p.lines(q.why, 12.5f, inner - 14 * p.s)) all.push_back({t, 12.5f, 15.5f, kFaint, false, false, -10 - d});
    }
    return all;
}
void Ui::personBody(Paint& p, app::Game& g, Rect paper, int m, int post) {
    Campaign& c = *g.war;
    const Man& k = c.roll->men[size_t(m)];
    const Officer& o = c.officers[size_t(m)];
    const float s = p.s, l = std::max(1.0f, s), x = paper.x0 + 22 * s, r = paper.x1 - 22 * s, y0 = paper.y0, y1 = paper.y1;
    const bool friendly = c.friends(g.nation, o.nation), own = o.nation == g.nation;
    const auto all = personLines(p, c, m, friendly, friendly ? deedsOf(g, m) : std::vector<std::string>{}, r - x);
    p.emblem(x + 21 * s, y0 + 42 * s, 21 * s, c.nations[o.nation].name);
    const std::string rank = c.rankOf(m);
    const int age = c.ageOf(m);
    p.sign(x + 54 * s, y0 + 27 * s, rank.empty() ? "Commander" : rank, 13, kFaint);
    float size = 21;
    while (size > 13 && p.t.width(k.name, {size * s, 0, 0, 0, Text::Typewriter}) > r - x - 54 * s) size -= 0.5f;
    p.type(x + 54 * s, y0 + 48 * s, k.name, size);
    std::string now = friendly || post < 0 ? c.postOf(m) : "commands " + called(bare(c.hqs[size_t(post)].name)) + (c.war(o.nation) ? ", as far as we know" : "");
    if (friendly && o.state == Officer::Serves && o.since > c.start + 24) now += " since " + dayAndMonth(o.since);
    p.sign(x + 54 * s, y0 + 65 * s, fitting(p, upper((age > 0 ? say("%d years old, ", age) : std::string()) + now), 12.5f, r - x - 54 * s), 12.5f, kInk);
    p.t.box(x, y0 + 76 * s, r, y0 + 76 * s + l, alpha(kInk, 0.6f));
    // As much of it as there is room for; the wheel brings the rest.
    const float bottom = y1 - 50 * s;
    int most = 0;
    { float left = 0; for (size_t i = all.size(); i-- > 0;) { left += all[i].step * s; if (left > bottom - y0 - 84 * s) { most = int(i) + 1; break; } } }
    person_.top = std::clamp(person_.top, 0, most);
    float y = y0 + 84 * s;
    for (size_t i = size_t(person_.top); i < all.size(); ++i) {
        const PersonLine& t = all[i];
        if (y + t.step * s > bottom + 2 * s) { p.sign(r, bottom + 8 * s, "more below", 11.5f, kFaint, Right); break; }
        y += t.step * s;
        if (t.head) p.sign(x, y - 5 * s, t.text, t.size, t.ink), p.t.box(x + p.t.width(t.text, {t.size * s, 0, 0, 0.012f, Text::Sign}) + 8 * s, y - 9 * s, r, y - 9 * s + l, kRule);
        else if (t.dial >= 0) {
            const int v = k.dial[t.dial].value;
            const Rect row{x, y - 15 * s, r, y + 2 * s};
            p.sign(x, y - 2 * s, t.text, 13, kInk), p.type(x + 82 * s, y - 2 * s, dialWord(t.dial, v), 13.5f, v ? kBlue : kFaint);
            if (t.dial < 3) for (int j = -2; j <= 2; ++j) {     // where he stands between the two ends
                const float cx = r - (2 - float(j)) * 15 * s - 6 * s, cy = y - 7 * s;
                p.t.box(cx - 5 * s, cy, cx + 5 * s, cy + l, kRule);
                if (j == v) p.t.disc(cx, cy + l / 2, 4 * s, v ? kBlue : kFaint, v ? kBlue : kFaint); else p.t.box(cx - l / 2, cy - 3 * s, cx + l / 2, cy + 3 * s, kRule);
            }
            if (over(row)) hint_ = dialDoes(t.dial, v);
        } else {
            if (t.type) p.type(x, y - 4 * s, t.text, t.size, t.ink); else p.sign(x + (t.dial <= -10 ? 14 * s : 0), y - 4 * s, t.text, t.size, t.ink);
            if (t.dial < -1 && over({x, y - t.step * s, r, y})) hint_ = sourceWords(t.dial == -3 ? k.source : k.dial[-10 - t.dial].source);
        }
    }
    y = y1 - 38 * s;
    float a = x;
    const int hq = o.state == Officer::Serves ? int(o.hq) : -1;
    if (person_.back) button(p, {a, y, a + 70 * s, y + 24 * s}, "Back", 0, false, [this] { person_.list = true, person_.back = false, person_.top = 0, sound::play(sound::Cue::Slide); }, kInk, "person:back");
    else if (own && hq >= 0) {
        button(p, {a, y, a + 76 * s, y + 24 * s}, "Replace", 0, false, [this, &g, hq] { postOpen(g, hq); }, kBlue, "person:replace"), a += 81 * s;
        const Rect out{a, y, a + 76 * s, y + 24 * s};
        button(p, out, "Relieve", 0, false, [this, &g, hq, roll = person_.roll, tab = person_.tab, top = person_.rollTop] {
            person_ = {}, person_.open = person_.roll = roll, person_.tab = tab, person_.rollTop = top;
            g.war->relieve(hq), sound::play(sound::Cue::Stamp), g.report("relieved: " + g.war->hqs[size_t(hq)].name);
        }, kRed, "person:relieve"), a += 81 * s;
        if (over(out)) hint_ = "His chief of staff leads until you appoint somebody. For two days orders take twice as long";
        std::string why;
        const bool may = c.mayPromote(m, &why);
        const Rect up{a, y, a + 76 * s, y + 24 * s};
        button(p, up, "Promote", 0, false, may ? std::function<void()>([&g, m] { g.war->promote(m), sound::play(sound::Cue::Stamp), g.report("promoted: " + g.war->titled(m)); }) : std::function<void()>{}, kBlue, "person:promote");
        if (over(up)) hint_ = may ? "One rank higher. The generals under him argue less, and a higher post is open to him" : why;
    }
}
void Ui::personSheet(Paint& p, app::Game& g) {
    if (!person_.open) return;
    const Campaign& c = *g.war;
    if (!c.persons || (person_.list && (person_.hq < 0 || size_t(person_.hq) >= c.hqs.size()))) { person_ = {}; return; }
    if (person_.list) return postSheet(p, g);
    if (person_.roll) return rollSheet(p, g);
    const int m = person_.man;
    if (m < 0 || size_t(m) >= c.officers.size()) { person_ = {}; return; }
    const float s = p.s, w = kWide * s;
    const bool friendly = c.friends(g.nation, c.officers[size_t(m)].nation);
    float need = 0;
    for (auto& t : personLines(p, c, m, friendly, friendly ? deedsOf(g, m) : std::vector<std::string>{}, w - 44 * s)) need += t.step;
    const float x0 = std::max(unit_.x1, kEdge * s) + 10 * s, h = std::min((88 + need + 56) * s, p.v.h - 70 * s), y1 = p.v.h - kEdge * s;
    const Rect paper{x0, y1 - h, x0 + w, y1};
    const Laid laid = lay(p, 61);
    p.sheet(paper, 61);
    hots_.push_back({paper, {}, [this](int d) { person_.top = std::max(0, person_.top - d * 2); }, "person"});
    personBody(p, g, paper, m, person_.hq);
    button(p, {paper.x1 - 92 * s, y1 - 38 * s, paper.x1 - 22 * s, y1 - 14 * s}, "Close", 0, true, [this] { person_ = {}, sound::play(sound::Cue::Slide); }, kInk, "person:close");
}

// ---- All of them ---------------------------------------------------------------------------------------------------------
void Ui::rollOpen(app::Game& g) { person_ = {}, person_.open = person_.roll = true, g.report("commanders"), sound::play(sound::Cue::Paper); }
// Whom to look at: a staff of which a third is cut off, beaten or on the run. "" where all is well.
static std::string crisis(const Campaign& c, const std::vector<int>& divisions) {
    int n = 0, cut = 0, beaten = 0;
    for (int i : divisions) if (const Unit& u = c.units[size_t(i)]; u.inField()) {
        ++n;
        if (u.cut >= 24) ++cut; else beaten += u.state == State::Withdrawing || u.state == State::Routed || u.cohesion < 450;
    }
    if (!n || (cut + beaten) * 3 < n) return "";
    return (cut ? say("%d of %d divisions are cut off", cut, n) : std::string()) + (cut && beaten ? say(", %d beaten", beaten) : beaten ? say("%d of %d divisions are beaten or falling back", beaten, n) : "");
}
void Ui::rollSheet(Paint& p, app::Game& g) {
    Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), w = std::min(1180 * s, p.v.w - 24 * s), h = std::min(694 * s, p.v.h - 16 * s), x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 60));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 63);
    p.sheet({x0, y0, x0 + w, y0 + h}, 63);
    const float x = x0 + 34 * s, e = x0 + w - 34 * s, mid = e - 430 * s;
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, [this](int d) { person_.top = std::max(0, person_.top - d * 2); }, "roll"});
    p.head(x, y0 + 46 * s, "Commanders", 32), p.sign(e, y0 + 42 * s, calendar::words(c.hour / 24), 14, kFaint, Right);
    p.t.box(x, y0 + 58 * s, e, y0 + 58 * s + 2 * l, kInk);
    // By post, as the armies stand below one another; then who is free; then who is lost.
    struct Row { int hq = -1, man = -1, depth = 0; };
    std::vector<Row> rows[3];
    auto below = [&](int parent, int depth, auto&& self) -> void {
        for (int level = 3; level > 0; --level) for (size_t i = 0; i < c.hqs.size(); ++i) if (const Hq& q = c.hqs[i]; q.nation == g.nation && q.parent == parent && q.level == level && !c.empty(int(i))) rows[0].push_back({int(i), c.leader(int(i)), depth}), self(int(i), depth + 1, self);
    };
    below(-1, 0, below);
    const int day = c.hour / 24;
    for (size_t i = 0; i < c.officers.size(); ++i) if (const Officer& o = c.officers[i]; o.nation == g.nation && o.state != Officer::Serves) {
        const Man& k = c.roll->men[i];
        if (o.state > Officer::Serves) rows[2].push_back({-1, int(i), 0});
        else if (!o.past.empty() || std::any_of(k.posts.begin(), k.posts.end(), [&](int d) { return d >= c.start / 24 - 31 && d <= day + 400; })) rows[1].push_back({-1, int(i), 0});
    }
    std::stable_sort(rows[1].begin(), rows[1].end(), [&](const Row& a, const Row& b) { return c.officers[size_t(a.man)].grade > c.officers[size_t(b.man)].grade; });
    float a = x;
    static const char* const tab[] = {"In command", "Free", "Lost"};
    for (int t = 0; t < 3; ++t) {
        const std::string word = tab[t] + (t ? say(" %zu", rows[t].size()) : "");
        const float tw = p.t.width(word, {14 * s, 0, 0, 0.012f, Text::Sign});
        const Rect k{a - 4 * s, y0 + 66 * s, a + tw + 8 * s, y0 + 88 * s};
        p.sign(a, y0 + 82 * s, word, 14, person_.tab == t ? kInk : kBlue);
        if (person_.tab == t) p.t.box(a, y0 + 87 * s, a + tw, y0 + 87 * s + 2 * l, kInk); else if (over(k)) p.t.box(k.x0, k.y0, k.x1, k.y1, kWash);
        hots_.push_back({k, [this, t] { person_.tab = t, person_.rollTop = person_.top = 0, person_.man = -1, sound::play(sound::Cue::Paper); }, {}, say("roll:%s", tab[t])});
        a += tw + 26 * s;
    }
    const auto& list = rows[size_t(std::clamp(person_.tab, 0, 2))];
    const float step = 23 * s, top = y0 + 112 * s, bottom = y0 + h - 34 * s, end = mid - 20 * s;
    const int fits = std::max(1, int((bottom - top) / step));
    person_.rollTop = std::clamp(person_.rollTop, 0, std::max(0, int(list.size()) - fits));
    const float name = x + (person_.tab == 0 ? 212 : 0) * s, c1 = end - 150 * s, c2 = end - 74 * s;
    p.sign(name, top - 6 * s, person_.tab == 0 ? "" : "Rank and name", 12, kFaint);
    if (c.war(g.nation) || person_.tab == 2) p.sign(c1, top - 6 * s, "Battles won", 12, kFaint, Right), p.sign(c2, top - 6 * s, "km² gained", 12, kFaint, Right), p.sign(end, top - 6 * s, "Men lost", 12, kFaint, Right);
    if (person_.man < 0) for (auto& q : list) if (q.man >= 0) { person_.man = q.man; break; }        // somebody lies open at the right
    if (list.empty()) p.sign(x, top + 18 * s, person_.tab == 1 ? "Nobody is without a command." : "None.", 13.5f, kFaint);
    for (int i = 0; i < fits && i + person_.rollTop < int(list.size()); ++i) {
        const Row& q = list[size_t(i + person_.rollTop)];
        const float y = top + float(i) * step;
        const Rect row{x - 6 * s, y, end + 6 * s, y + step};
        if (q.man >= 0 && q.man == person_.man) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash); else if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        if (q.hq >= 0) { const Hq& u = c.hqs[size_t(q.hq)]; const float ix = x + float(std::min(q.depth, 3)) * 12 * s; p.sign(ix, y + 16 * s, fitting(p, bare(u.name), u.level > 2 ? 13.5f : 13, name - ix - 8 * s), u.level > 2 ? 13.5f : 13, u.level > 2 ? kInk : u.level > 1 ? kInk : kFaint); }
        if (q.hq >= 0 && c.war(g.nation)) if (const std::string t = crisis(c, under(g, q.hq)); !t.empty()) {
            p.t.disc(name - 9 * s, y + 12 * s, 4 * s, kRed, kRed);
            if (over(row)) hint_ = t;
        }
        if (q.man >= 0) {
            const Officer& o = c.officers[size_t(q.man)];
            const std::string who = c.roll->men[size_t(q.man)].name;
            std::string t = person_.tab ? c.titled(q.man) : who;
            if (person_.tab == 2) t += o.state == Officer::Fallen ? ", killed" : o.state == Officer::Taken ? ", prisoner" : ", shot by his own state";
            else if (person_.tab == 1 && !o.past.empty()) t += o.past.back().how == Campaign::Relieved ? ", relieved" : "";
            p.type(name, y + 16 * s, fitting(p, t, 13, c1 - name - 58 * s), 13, kInk);
            const Deeds& d = o.all;
            if (d.won + d.beaten) p.sign(c1, y + 16 * s, say("%d of %d", d.won, d.won + d.beaten), 12.5f, d.won * 2 >= d.won + d.beaten ? kInk : kRed, Right);
            if (const int km = (d.taken - d.given) * 64) p.sign(c2, y + 16 * s, (km > 0 ? "+" : "-") + thousands(std::abs(km)), 12.5f, km > 0 ? kInk : kRed, Right);
            if (d.lost) p.sign(end, y + 16 * s, thousands(d.lost < 1000 ? (d.lost + 5) / 10 * 10 : (d.lost + 50) / 100 * 100), 12.5f, kInk, Right);
            if (person_.tab == 1 && !d.any()) p.sign(end, y + 16 * s, inShort(c.roll->men[size_t(q.man)]), 12.5f, kBlue, Right);
            hots_.push_back({row, [this, q] { person_.man = q.man, person_.hq = q.hq, person_.top = 0, sound::play(sound::Cue::Paper); }, [this](int d) { person_.rollTop = std::max(0, person_.rollTop - d); }, "roll:" + who});
        } else {
            const bool gap = c.vacant(q.hq);
            p.sign(name, y + 16 * s, gap ? "no commander" : "not known to us", 13, gap ? kRed : kFaint);
            hots_.push_back({row, {}, [this](int d) { person_.rollTop = std::max(0, person_.rollTop - d); }});
            button(p, {end - 66 * s, y + 2 * s, end, y + step - 2 * s}, "Appoint", 0, false, [this, &g, h = q.hq] { postOpen(g, h); }, gap ? kRed : kBlue, "roll:appoint:" + bare(c.hqs[size_t(q.hq)].name));
        }
    }
    if (int(list.size()) > fits) p.sign(x, bottom + 16 * s, say("%d to %d of %zu; the wheel shows the others", person_.rollTop + 1, std::min(person_.rollTop + fits, int(list.size())), list.size()), 12, kFaint);
    p.t.box(mid, y0 + 70 * s, mid + l, y0 + h - 24 * s, alpha(kInk, 0.25f));
    if (person_.man >= 0) personBody(p, g, {mid - 4 * s, y0 + 58 * s, e + 22 * s, y0 + h}, person_.man, person_.hq);
    button(p, {e - 70 * s, y0 + h - 38 * s, e, y0 + h - 14 * s}, "Close", 0, true, [this] { person_ = {}, sound::play(sound::Cue::Slide); }, kInk, "person:close");
}

// ---- Who could take the post ------------------------------------------------------------------------------------------------
static std::string priceOf(const Campaign& c, const Campaign::Posting& q) {              // what is the same for all stands above the list
    std::string t = plural(q.days, "day") + (q.lacks ? ", below the rank of the post" : q.knows ? ", he knows this army" : "");
    if (q.hole >= 0 || q.holeUnit >= 0) t += "; " + called(bare(q.hole >= 0 ? c.hqs[size_t(q.hole)].name : c.units[size_t(q.holeUnit)].name)) + " without a man";
    return t + ".";
}
void Ui::postSheet(Paint& p, app::Game& g) {
    Campaign& c = *g.war;
    const int hq = person_.hq;
    const Hq& q = c.hqs[size_t(hq)];
    const auto who = c.candidates(hq, 40);
    const float s = p.s, l = std::max(1.0f, s), w = (kWide + 40) * s;
    const float x0 = person_.roll ? std::floor(p.v.w / 2 - w / 2) : std::max(unit_.x1, kEdge * s) + 10 * s, y1 = p.v.h - kEdge * s, step = 58;
    const int most = std::clamp(int((p.v.h / s - 70 - 128) / step), 1, 7), n = std::min<int>(most, int(who.size()));
    const float h = (128 + step * float(std::max(1, n))) * s, y0 = y1 - h;
    person_.top = std::clamp(person_.top, 0, std::max(0, int(who.size()) - n));
    const Laid laid = lay(p, 62);
    const Rect paper{x0, y0, x0 + w, y1};
    p.sheet(paper, 62);
    hots_.push_back({paper, {}, [this](int d) { person_.top = std::max(0, person_.top - d); }, "post"});
    const float x = x0 + 22 * s, r = x0 + w - 22 * s;
    p.title(x, y0 + 32 * s, "Command of " + called(bare(q.name)), 22, kInk, r - x);
    const int now = c.leader(hq);
    p.sign(x, y0 + 50 * s, now >= 0 ? fitting(p, "Now " + c.titled(now) + ". He would be without a command.", 12.5f, r - x) : c.vacant(hq) ? "Now his chief of staff leads. He asks where a commander would decide." : "Its commander is not known to us.", 12.5f, now < 0 && c.vacant(hq) ? kRed : kFaint);
    p.sign(x, y0 + 66 * s, "Days: until the new man has the staff in hand. Until then its orders take twice as long.", 12.5f, kFaint);
    p.t.box(x, y0 + 76 * s, r, y0 + 76 * s + l, alpha(kInk, 0.6f));
    float y = y0 + 80 * s;
    if (who.empty()) p.type(x, y + 22 * s, "Nobody of this rank is free, and nobody below can be spared.", 13, kFaint);
    for (int i = 0; i < n; ++i, y += step * s) {
        const int m = who[size_t(i + person_.top)];
        const Man& k = c.roll->men[size_t(m)];
        const Officer& o = c.officers[size_t(m)];
        const auto price = c.considerPosting(hq, m);
        const Rect row{x - 8 * s, y + 2 * s, r + 8 * s, y + (step - 1) * s};
        if (i) p.t.box(x, y, r, y + l, kRule);
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kWash, 0.5f));
        hots_.push_back({row, [this, m] { person_.man = m, person_.list = false, person_.back = true, person_.top = 0, sound::play(sound::Cue::Paper); }, [this](int d) { person_.top = std::max(0, person_.top - d); }, say("post:who:%d", i + 1)});
        const float room = r - 78 * s - x;
        const std::string rank = c.rankOf(m);
        const float a = p.type(x, y + 18 * s, k.name, 14.5f, kInk);
        (void)a;
        const float wide = p.t.width(k.name, {14.5f * s, 0, 0, 0, Text::Typewriter});
        if (wide + 60 * s < room) p.sign(x + wide + 8 * s, y + 18 * s, fitting(p, rank, 12, room - wide - 8 * s), 12, kFaint);
        if (!(i + person_.top)) p.sign(r, y + 53 * s, "proposed", 11.5f, kBlue, Right);
        const int age = c.ageOf(m);
        std::string known = inShort(k);
        const std::string does = o.all.won + o.all.beaten ? say("%d of %d battles won", o.all.won, o.all.won + o.all.beaten) : "";
        std::string line = upper(c.postOf(m)) + (age > 0 ? say(", %d", age) : "") + (does.empty() ? "" : ", " + does) + (known.empty() ? "" : ". " + upper(known)) + ".";
        p.sign(x, y + 34 * s, fitting(p, line, 12.5f, room), 12.5f, known.empty() ? kInk : kBlue);
        p.sign(x, y + 50 * s, fitting(p, priceOf(c, price), 12, r - x - 62 * s), 12, kFaint);
        button(p, {r - 72 * s, y + 9 * s, r, y + 32 * s}, "Appoint", 0, !(i + person_.top), [this, &g, hq, m] {
            if (!g.war->appoint(hq, m)) return;
            person_ = {person_.roll, false, person_.roll ? m : -1, person_.roll ? hq : -1, -1, 0, false, person_.roll, person_.tab, person_.rollTop}, did("appoint"), sound::play(sound::Cue::Stamp), g.report("appointed: " + g.war->titled(m) + ", " + g.war->hqs[size_t(hq)].name);
        }, kRed, i + person_.top ? "post:appoint:" + k.name : std::string("post:appoint:1"));
    }
    y = y1 - 38 * s;
    if (int(who.size()) > n) p.sign(x, y + 16 * s, say("%d of %d; the wheel shows the others", n, int(who.size())), 12, kFaint);
    button(p, {r - 70 * s, y, r, y + 24 * s}, person_.roll ? "Back" : "Close", 0, false, [this] { if (person_.roll) person_.list = false; else person_ = {}; sound::play(sound::Cue::Slide); }, kInk, "person:close");
}

// What an army asks, out of the mouth of whoever leads it: "Reichenau: its flank is open east of Częstochowa".
std::string Ui::spoken(const app::Game& g, int hq, std::string t) const {
    const Campaign& c = *g.war;
    if (!c.persons || c.leader(hq) < 0 || t.empty()) return t;
    // With what he is before it: "List: 14th Army has reached ..." reads like a heading.
    const std::string rank = c.rankOf(c.leader(hq)), army = c.hqs[size_t(hq)].name;
    const bool marshal = rank.find("arsch") != rank.npos || rank.find("arshal") != rank.npos || rank.find("aréchal") != rank.npos || rank.find("aresciallo") != rank.npos || rank.find("ариш") != rank.npos;
    const std::string who = (marshal ? "Marshal " : rank.starts_with("kom") ? "Commander " : c.hqs[size_t(hq)].level >= 1 ? "General " : "") + c.surname(c.leader(hq));
    for (const std::string& a : {std::string("It is waiting"), army + " is waiting"}) if (t.starts_with(a)) return who + " is waiting" + t.substr(a.size());
    for (const char* w : {"Its ", "The ", "It "}) if (t.starts_with(w)) { t[0] = char(t[0] | 32); break; }
    return who + ": " + t;
}

// ---- One voice among the staffs' proposals: propose.cpp -----------------------------------------------------------------------
int Ui::vacancy(const app::Game& g) const {                     // the highest post without a man, of those with troops; not one he has looked at and left empty these days
    const Campaign& c = *g.war;
    int best = -1;
    auto seen = [&](int h) { const auto it = postSeen_.find(h); const auto no = notNow_.find("men:" + std::to_string(h)); const int last = std::max(it == postSeen_.end() ? -100000 : it->second, no == notNow_.end() ? -100000 : no->second); return c.hour >= last && c.hour < last + (c.war(g.nation) ? 7 : 30) * 24; };
    if (c.persons) for (size_t h = 0; h < c.hqs.size(); ++h) if (const Hq& q = c.hqs[h]; q.nation == g.nation && c.vacant(int(h)) && !c.empty(int(h)) && !seen(int(h)) && (best < 0 || q.level > c.hqs[size_t(best)].level)) best = int(h);
    return best;
}
}  // namespace ui
