// Papers without an answer: notices, and the record. The record says month by month what the regime and its helpers did, with the
// source under every entry (data/nation/facts.tsv, src/nation). It is history's: nothing here changes it, no rule reads it, and
// there is nothing to press but the place on the map.
#include "ui.hpp"
#include "calendar.hpp"
#include "nation/nation.hpp"
#include "nation/speech.hpp"
#include "sound/cue.hpp"
#include <SDL3/SDL.h>
#include <fstream>
#include <sstream>
#include <set>

namespace ui {
using namespace campaign;

std::string countries() {
    static const std::string at = std::getenv("WW2_COUNTRIES") ? std::getenv("WW2_COUNTRIES") : nation::findData(SDL_GetBasePath() ? std::string(SDL_GetBasePath()) + "ww2" : "ww2") + "/../countries";
    return at;
}
std::string idOf(const Campaign& c, uint8_t n) {
    if (c.cabinets && c.cabinets.power[n] >= 0) return c.cabinets.data->home(c.cabinets.power[n]);
    return c.nations[n].name == "Germany" ? "DE" : "";
}
std::string office(const app::Game& g, const char* key, const char* other) {
    const std::string s = g.war ? nation::Speech::of(countries(), idOf(*g.war, g.nation)).bare(g.war->speechDay(g.nation, g.war->hour / 24), key) : "";
    return s.empty() ? other : s;
}

static std::string titles(const std::string& keys, const std::string& id) {
    static const std::string all = nation::findData(SDL_GetBasePath() ? std::string(SDL_GetBasePath()) + "ww2" : "ww2");
    return nation::titles(keys, countries() + "/" + id, all);
}
// The rows of one of a country's files whose first column is this (empty: all of them), split at the tabs.
static std::vector<std::vector<std::string>> rows(const std::string& file, const std::string& first) {
    std::vector<std::vector<std::string>> out;
    std::ifstream in(file);
    for (std::string line; std::getline(in, line);) if (first.empty() ? !line.empty() && line[0] != '#' && !line.starts_with("id\t") : line.starts_with(first + "\t")) {
        std::vector<std::string> f;
        for (size_t at = 0; at <= line.size();) { const size_t e = std::min(line.find('\t', at), line.size()); f.push_back(line.substr(at, e - at)), at = e + 1; }
        out.push_back(std::move(f));
    }
    return out;
}
static std::string iso(int day) { const calendar::Date d = calendar::dateOf(day); return say("%04d-%02d-%02d", d.year, d.month, d.day); }
// Whether a line of the record belongs to this world, and with which month's paper it comes: record_needs.tsv.
static const std::vector<std::vector<std::string>>& needs() {
    static const auto all_ = [] {
        std::vector<std::vector<std::string>> all;
        for (auto& f : rows(countries() + "/record_needs.tsv", "")) if (f.size() > 5) all.push_back(f);
        return all;
    }();
    return all_;
}
static bool belongs(const Campaign& c, const std::string& id, const std::string& of, const std::vector<std::string>& line, std::string& told) {
    static bool read = false;                                   // a word nobody knows is said at once, not in the month in which it is needed
    if (!read && c.cabinets) for (auto& f : needs()) {
        read = true;
        states::Facts facts;
        std::string error;
        if (f[5] != "never" && !states::parse(*c.cabinets.data, f[5], facts, error)) fprintf(stderr, "error in record_needs.tsv: %s\n", error.c_str());
    }
    told = of;
    bool any = false, yes = false;
    for (auto& f : needs()) {
        if (f[0] != id || of < f[1] || of > f[2] || (f[3] != "*" && line[1].find(f[3]) == std::string::npos && line[2].find(f[3]) == std::string::npos)) continue;
        any = true;
        if (!f[4].empty()) { const int day = c.cabinets ? c.cabinets.states.since(f[4]) : -1; told = day < 0 ? "" : iso(day).substr(0, 7); }
        states::Facts facts;
        std::string error;
        if (f[5] == "never" || !c.cabinets) continue;
        if (!states::parse(*c.cabinets.data, f[5], facts, error)) { fprintf(stderr, "record_needs.tsv: %s\n", error.c_str()); continue; }
        yes |= c.cabinets.states.holds(facts);
    }
    return !any || yes;
}
static std::string monthWords(int month) { const calendar::Date d = calendar::dateOfMonth(month); return std::string(calendar::monthName(d.month)) + " " + std::to_string(d.year); }


// ---- A land that another state rules, or whose ground another's troops use: data/countries/lands.tsv ------------------------------------------
static std::vector<std::string> cut(const std::string& s) { std::vector<std::string> out(1); for (char k : s) if (k == ';') out.emplace_back(); else out.back() += k; return out; }
static std::vector<std::string> landRow(const Campaign& c, int land) {
    std::vector<std::string> now;
    const std::string day = iso(c.hour / 24);
    for (auto& f : rows(countries() + "/lands.tsv", c.nations[size_t(land)].name)) if (f.size() > 7 && f[1] <= day) now = std::move(f);
    return now;
}
// The record's file says where a place lies, for whoever checks it: "in Lahore (31.58 N, 74.32 E)". Nobody reads that in a sentence.
static std::string unpinned(std::string t) {
    for (size_t at = 0; (at = t.find(" (", at)) != std::string::npos;) {
        const size_t end = t.find(')', at);
        double v = 0, u = 0;
        char ns = 0, ew = 0;
        if (end != std::string::npos && std::sscanf(t.c_str() + at + 2, "%lf %c, %lf %c)", &v, &ns, &u, &ew) == 4 && (ns == 'N' || ns == 'S') && (ew == 'E' || ew == 'W')) t.erase(at, end + 1 - at); else ++at;
    }
    return t;
}
// What the record has about it up to the end of last month, by whoever's hand it was.
static std::vector<app::Paper::Entry> landLines(const Campaign& c, const std::vector<std::string>& row) {
    std::vector<std::pair<std::string, app::Paper::Entry>> all;
    const std::string month = iso(c.hour / 24).substr(0, 7);
    for (auto& of : cut(row[7])) {
        std::ifstream in(countries() + "/" + of + "/record.tsv");
        for (std::string line; std::getline(in, line);) {
            std::vector<std::string> f(1);
            for (char k : line) if (k == '\t') f.emplace_back(); else f.back() += k;
            std::string told;
            if (line.empty() || line[0] == '#' || f.size() < 3 || f[0] == "month" || f[0].size() < 7) continue;
            const auto words = cut(row[6]);
            if (std::none_of(words.begin(), words.end(), [&](auto& w) { return f[2].find(w) != std::string::npos; }) || !belongs(c, of, f[0], f, told) || told.empty() || told >= month) continue;
            all.push_back({told, {monthWords(calendar::monthOf(calendar::dayOf(std::atoi(told.c_str()), std::atoi(told.c_str() + 5), 1))) + ". " + (f[1].empty() ? "" : f[1] + ". ") + unpinned(f[2]), f.size() > 3 ? titles(f[3], of) : ""}});
        }
    }
    std::stable_sort(all.begin(), all.end(), [](auto& a, auto& b) { return a.first < b.first; });
    std::vector<app::Paper::Entry> out;
    for (auto& [m, e] : all) out.push_back(std::move(e));
    return out;
}
// The same of a power beyond the chart: data/world/facts.tsv, what was done on its land and what was done by it, up to the end of last month. What one did to another in a war between the two that there is
// not in this world is left out; what lies before the first day of the war is always there.
static std::vector<app::Paper::Entry> worldLines(const Campaign& c, const map::Globe* m, uint8_t land) {
    std::vector<app::Paper::Entry> out;
    const Beyond* b = c.beyondOf(land);
    if (!b || !m) return out;
    const std::string month = iso(c.hour / 24).substr(0, 7), first = iso(c.start / 24).substr(0, 7), &name = c.nations[land].name;
    std::ifstream in(countries() + "/../world/facts.tsv");
    for (std::string line; std::getline(in, line);) {
        std::vector<std::string> f(1);
        for (char k : line) if (k == '\t') f.emplace_back(); else f.back() += k;
        if (line.empty() || line[0] == '#' || f.size() < 6 || f[0].size() != 7 || f[0] == "month" || f[0] >= month) continue;
        const bool by = f[5].find(name) != std::string::npos || (name == "Thailand" && f[5].find("Siam") != std::string::npos);
        uint8_t there = 0;
        if (double lon = 0, lat = 0; std::sscanf(f[4].c_str(), "%lf %lf", &lon, &lat) == 2) if (const uint16_t a = m->areaAt(lon, lat)) there = landOf(c, *m, m->areas[a].owner[m->era], m->era);
        if (!by && there != land) continue;
        if (f[0] >= first && there && there != land && by && !c.enemies(land, there) && c.beyondOf(there) && b->kind != "puppet") continue;
        if (f[0] >= first && there == land && !by) { bool war = true; if (c.afar) for (auto& w : *c.afar) if (w.nation && f[5] == c.nations[w.nation].name && !c.enemies(w.nation, land)) war = false; if (!war) continue; }
        std::string from = f[2];
        for (auto [key, name_] : {std::pair{"enwiki:", "Wikipedia:"}, {"jawiki:", "Japanese Wikipedia:"}, {"frwiki:", "French Wikipedia:"}, {"dewiki:", "German Wikipedia:"}, {"itwiki:", "Italian Wikipedia:"}, {"eswiki:", "Spanish Wikipedia:"}, {"nlwiki:", "Dutch Wikipedia:"}, {"zhwiki:", "Chinese Wikipedia:"}})
            for (size_t at; (at = from.find(key)) != std::string::npos;) from.replace(at, 7, name_);
        for (size_t at; (at = from.find("memory")) != std::string::npos && at == from.rfind("memory");) { from.replace(at, 6, "from general knowledge, not looked up"); break; }
        app::Paper::Entry e{monthWords(calendar::monthOf(calendar::dayOf(std::atoi(f[0].c_str()), std::atoi(f[0].c_str() + 5), 1))) + ". " + f[1] + (f[3] == "low" ? " The figures are uncertain." : ""), from};
        out.push_back(std::move(e));
    }
    return out;
}
void Ui::landDress(const app::Game& g) {
    const Campaign& c = *g.war;
    landShort_.clear(), landLines_ = 0;
    if (land_ && c.beyondOf(uint8_t(land_))) { landLines_ = int(worldLines(c, g.world ? g.world->globe.get() : nullptr, uint8_t(land_)).size()); return; }
    const auto f = land_ ? landRow(c, land_) : std::vector<std::string>{};
    if (f.empty()) return;
    landShort_ = f[3];
    std::vector<CountryPage::Part> first;
    first.push_back({"Rule", {{f[4]}}});
    if (!f[5].empty() && c.war(uint8_t(land_))) first.push_back({"The war", {{f[5]}}});
    landPage_.parts.insert(landPage_.parts.begin(), first.begin(), first.end());
    landLines_ = int(landLines(c, f).size());
}
void Ui::landRecord(app::Game& g) {
    const Campaign& c = *g.war;
    const bool far = c.beyondOf(uint8_t(land_));
    const auto f = far ? std::vector<std::string>{c.nations[size_t(land_)].name} : landRow(c, land_);
    if (f.empty()) return;
    const std::string id = "landrecord:" + f[0];
    std::erase_if(g.papers, [&](auto& q) { return q.id.starts_with("landrecord:"); });
    app::Paper q;
    q.id = id, q.kind = app::Paper::Record, q.from = "The record", q.title = f[0];
    q.text = "What was done to its people until today, as history has it. Nothing decided at this table changes it.";
    q.hour = c.hour, q.due = c.hour + 24, q.entries = far ? worldLines(c, g.world ? g.world->globe.get() : nullptr, uint8_t(land_)) : landLines(c, f);
    if (far) q.text = "What was done there, and by its hands, until today, as history has it. Nothing decided at this table changes it.";
    g.report(say("record of %s: %zu lines", f[0].c_str(), q.entries.size()));
    g.papers.push_back(std::move(q)), put_[id] = 1, open_ = id, choice_ = -1, readTop_ = 0, sound::play(sound::Cue::Paper);
}

// What kind of state this is, before anything is played: opening.tsv of his country.
static void opening(app::Game& g, std::map<std::string, int>& put) {
    const Campaign& c = *g.war;
    const std::string start = iso(c.start / 24), me = idOf(c, g.nation), id = "opening:" + start;
    if (c.hour > c.start + 1 || put.count(id) || std::any_of(g.papers.begin(), g.papers.end(), [&](auto& q) { return q.id == id; })) return;
    app::Paper q;
    for (auto& f : rows(countries() + "/" + me + "/opening.tsv", start)) if (f.size() > 1) q.entries.push_back({f[1], f.size() > 2 ? titles(f[2], me) : ""});
    if (q.entries.empty() && !Ui::spokenOf(c.nations[g.nation].name, c.start / 24)) return;      // without the long text the first page alone
    q.id = id, q.kind = app::Paper::Notice, q.title = c.nations[g.nation].name, q.from = "Before you begin", q.hour = c.hour, q.due = c.hour + 24, q.state = true;
    g.papers.insert(g.papers.begin(), std::move(q));            // before whatever is laid there in the same hour
}

// One paper a month, on the first of the next. It waits in the tray until the one after it comes.
void Ui::records(app::Game& g) {
    const Campaign& c = *g.war;
    if (!g.front) return;
    opening(g, put_), foundThere(g);
    const int month = calendar::monthOf(c.hour / 24) - 1;
    if (calendar::dayOf(calendar::dateOfMonth(month + 1)) <= c.start / 24) return;              // nothing of this war is over yet
    const std::string id = say("record:%d", month);
    if (put_.count(id) || std::any_of(g.papers.begin(), g.papers.end(), [&](auto& q) { return q.id == id; })) return;
    // A state that has ended has no record after that month; in the month itself stands what became of it.
    const int over = c.cabinets && c.cabinets.power[g.nation] >= 0 ? c.cabinets.states.ended(c.cabinets.power[g.nation]) : -1;
    // Unless part of the country is still held by those who did it: a state overthrown and at war with itself.
    std::string held;
    for (auto& h : c.splits) if (const auto* r = c.rowOf(h); r && r->regime && h.runs() && h.half[0] == g.nation) held = "In the land that " + h.name + " holds nothing of this has ended. There the camps, the courts and the killing go on until it is taken. There are no figures.";
    if (over >= 0 && month > calendar::monthOf(over) && held.empty()) return;
    const bool last = over >= 0 && month == calendar::monthOf(over);
    std::erase_if(g.papers, [](auto& q) { return q.id.starts_with("record:"); });
    app::Paper q;
    q.id = id, q.kind = app::Paper::Record, q.from = "The record", q.title = monthWords(month);
    q.text = "What was done in this month, as history has it. Nothing decided at this table changes it.";
    q.hour = c.hour, q.due = calendar::dayOf(calendar::dateOfMonth(month + 2)) * 24;
    const std::string me = idOf(c, g.nation);
    if (me != "DE") {                                           // month, by, text, source
        const std::string of = iso(calendar::dayOf(calendar::dateOfMonth(month))).substr(0, 7);
        std::string told;
        auto put = [&](const std::string& from) { for (auto& f : rows(countries() + "/" + me + "/record.tsv", from)) if (f.size() > 2 && belongs(c, me, from, f, told) && told == of) q.entries.push_back({(f[1].empty() ? "" : f[1] + ". ") + unpinned(f[2]), f.size() > 3 ? titles(f[3], me) : ""}); };
        std::set<std::string> waiting{of};                      // and lines of other months that come with an act of this one
        for (auto& f : needs()) if (f[0] == me && !f[4].empty()) waiting.insert(f[1]);
        for (auto& k : waiting) put(k);
    } else if (c.home.files && c.home.files->data) for (auto* f : nation::record(*c.home.files->data, month)) {
        app::Paper::Entry e{f->text + (f->confidence.empty() || f->confidence == "high" ? "" : " The figures are uncertain."), titles(f->source, me)};
        if (!f->by.empty()) e.text = f->by + ". " + e.text;
        if (f->placed) e.placed = true, map::project(f->lon, f->lat, e.x, e.y);
        q.entries.push_back(std::move(e));
    }
    if (last) {
        q.text = "What was done in this month, as history has it.";        // the other sentence is not true any more
        // What was to be done in the weeks after it was not done.
        if (calendar::dateOf(over).day <= 15) q.entries = {{"Until that day everything went on as before. For part of a month there are no figures.", ""}};
        bool said = false;
        for (auto& s : c.cabinets.data->steps) if (s.ends && c.cabinets.states.doneOn(s.row) == over) q.entries.push_back({s.record, ""}), said = true;
        if (!held.empty()) q.entries.push_back({held, ""});
        // By a peace treaty and not by its own people: the same end, told once.
        if (!said) q.entries.push_back({"By the peace treaty another government takes the place of the one that did this. Its prisons and camps are opened, its laws against people are struck out, and those who gave the orders are in custody.", ""});
    }
    else if (over >= 0) q.text = "What was done in this month, where the old state still rules.", q.entries = {{held, ""}};
    if (!q.entries.empty()) g.report(say("record of %s: %zu lines", q.title.c_str(), q.entries.size())), g.papers.push_back(std::move(q));
}

// A land is free again, and he or his allies have freed it, or it is his own: what was found there. Out of the record: what those who held it did in that land while they held it, and nothing that had not
// happened by this day. No picture, no music; nothing of it is reckoned with.
void Ui::foundThere(app::Game& g) {
    const Campaign& c = *g.war;
    if (!g.front || !c.affairs || !c.home.files || !c.home.files->data) return;
    // For pictures and scripts: WW2_FOUND=Poland:Germany:400, as if the one had been held by the other for so many days from the first of this war, and were free today.
    if (static bool tried = false; g.trace && !tried && c.hour > c.start + 24 * 4) if (const char* e = std::getenv("WW2_FOUND")) {
        tried = true;
        const std::string w = e;
        const size_t a = w.find(':'), b = w.find(':', a + 1);
        campaign::Affairs::Freed f;
        for (size_t i = 1; i < c.nations.size(); ++i) { if (c.nations[i].name == w.substr(0, a)) f.land = uint8_t(i); if (c.nations[i].name == w.substr(a + 1, b - a - 1)) f.from = uint8_t(i); }
        f.since = c.start / 24, f.day = f.since + std::atoi(w.c_str() + b + 1);
        g.war->affairs.freed.push_back(f);
    }
    for (auto& f : c.affairs.freed) {
        const std::string id = say("found:%d:%d", int(f.land), int(f.day));
        if (put_.count(id) || c.hour / 24 - f.day > 30 || (f.land != g.nation && !c.friends(g.nation, f.land) && !c.enemies(g.nation, f.from)) || std::any_of(g.papers.begin(), g.papers.end(), [&](auto& q) { return q.id == id; })) continue;
        app::Paper q;
        q.id = id, q.kind = app::Paper::Record, q.from = "The record", q.title = "What was found in " + the(c.nations[f.land].name);
        q.text = "Troops of " + the(c.nations[f.from].name) + " held the country for " + std::to_string(f.day - f.since) + " days. This is what those who came found, and what the people told them. It is not complete.";
        q.hour = c.hour, q.due = c.hour + 24 * 60, q.state = true;
        const std::string who = c.nations[f.from].name;
        for (int month = calendar::monthOf(f.since); month <= calendar::monthOf(f.day); ++month) for (auto* k : nation::record(*c.home.files->data, month)) {
            if (!k->placed || (k->by.empty() ? "Germany" : k->by) != who) continue;
            app::Paper::Entry e{monthWords(month) + ". " + k->text + (k->confidence.empty() || k->confidence == "high" ? "" : " The figures are uncertain."), titles(k->source, idOf(c, g.nation))};
            map::project(k->lon, k->lat, e.x, e.y), e.placed = true;
            const int cell = c.ground->cellAt(e.x, e.y);
            if (cell < 0 || c.law[size_t(cell)] != f.land) continue;
            q.entries.push_back(std::move(e));
        }
        for (auto& d : c.affairs.data->deeds) if (d.by == c.cabinets.power[f.from] && d.of == c.cabinets.power[f.land] && d.after <= f.day - f.since && q.entries.size() < 3) q.entries.push_back({d.text + ".", ""});
        if (q.entries.empty()) { put_[id] = 1; continue; }
        g.report(say("found there: %zu lines", q.entries.size())), g.papers.push_back(std::move(q));
        return;
    }
}

void Ui::readSheet(Paint& p, app::Game& g, const app::Paper& q) {
    const bool ours = q.id.starts_with("opening:");             // written by us and by nobody in the war: in our own hand
    const float s = p.s, l = std::max(1.0f, s), w = std::min(680 * s, p.v.w - 40 * s), inner = w - 84 * s, most = p.v.h - 60 * s;
    struct Row { std::string text; int entry; bool source; float high; };
    std::vector<Row> rows;
    float all = 0;
    auto add = [&](const std::string& text, int entry, bool source) {
        for (auto& line : source ? p.wrap(text, 11.5f, inner) : ours ? p.lines(text, 15.5f, inner) : p.wrap(text, 14, inner)) rows.push_back({line, entry, source, (source ? 15 : ours ? 21 : 18.5f) * s}), all += rows.back().high;
    };
    for (size_t i = 0; i <= q.text.size() && !q.text.empty();) { const size_t e = std::min(q.text.find('\n', i), q.text.size()); add(q.text.substr(i, e - i), -1, false), i = e + 1; }
    bool sources = false;                                       // where it is told: one click away, for they are as long as what they stand under
    if (!q.entries.empty()) rows.push_back({"", -1, false, 10 * s}), all += 10 * s;
    for (size_t i = 0; i < q.entries.size(); ++i) {
        add(q.entries[i].text, int(i), false);
        if (!q.entries[i].source.empty()) sources = true, sources_ ? add(q.entries[i].source, int(i), true) : void();
        rows.push_back({"", -1, false, 12 * s}), all += 12 * s;
    }
    const float h = std::min(most, all + (q.id.starts_with("aim:") ? 206 : 168) * s), x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, q.kind == app::Paper::Record ? 165 : 60));       // the record is read by itself: the map steps back, and no music plays
    if (static std::string heard; q.kind == app::Paper::Record && heard != q.id) heard = q.id, sound::event(sound::Event::Silence);
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 15);
    p.sheet({x0, y0, x0 + w, y0 + h}, 15);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, [this](int d) { readTop_ -= d * 3; }, "read"});
    const float x = x0 + 42 * s, e = x0 + w - 42 * s;
    float size = 22;                                            // a long title leaves the date its place
    if (ours) {
        const calendar::Date d = calendar::dateOf(q.hour / 24);
        const float r = 21 * s;
        p.emblem(x + r, y0 + 50 * s, r, q.title), p.head(x + 56 * s, y0 + 54 * s, q.title + say(" in %s %d", calendar::monthName(d.month), d.year), 32), p.sign(x + 56 * s, y0 + 72 * s, "What kind of state you lead", 13, kFaint);
    } else while (size > 14 && p.t.width(q.title, {size * s, 0, 0, 0, Text::Typewriter}) > e - x - 130 * s) size -= 0.5f;
    if (!ours) p.type(x, y0 + 50 * s, q.title, size), p.sign(x, y0 + 70 * s, q.from, 13, kFaint), p.type(e, y0 + 50 * s, dateOf(q.hour / 24), 13, kFaint, Right);
    p.t.box(x, y0 + 82 * s, e, y0 + 82 * s + l, alpha(kInk, 0.7f));
    const float top = y0 + 96 * s, bottom = y0 + h - (q.id.starts_with("aim:") ? 100 : 62) * s;
    int last = int(rows.size());                                // how far down one can go: until the end is in sight
    for (float f = 0; last > 0 && (f += rows[size_t(last) - 1].high) <= bottom - top + 1;) --last;
    readTop_ = std::clamp(readTop_, 0, last);
    float y = top;
    for (size_t i = size_t(readTop_); i < rows.size() && y + rows[i].high <= bottom + 1; y += rows[i].high, ++i) {
        const Row& r = rows[i];
        if (r.text.empty()) continue;
        const app::Paper::Entry* k = r.entry >= 0 ? &q.entries[size_t(r.entry)] : nullptr;
        if (r.source) p.sign(x, y + 11 * s, r.text, 12, kFaint);
        else if (ours) p.sign(x, y + 15 * s, r.text, 15.5f);
        else p.type(x, y + 14 * s, r.text, 14, k || q.kind != app::Paper::Record ? kInk : kFaint);
        const bool first = i == 0 || rows[i - 1].entry != r.entry;
        if (k && k->placed && first) {                          // where it was
            const Rect pin{x0 + 16 * s, y, x0 + 38 * s, y + 20 * s};
            p.t.disc(x0 + 27 * s, y + 9 * s, 4 * s, pin.has(mx_, my_) ? kBlue : kInk, 0);
            hots_.push_back({pin, [this, &g, at = Spot{k->x, k->y}] { open_.clear(), g.lookAt(at.x, at.y, 40000); }, {}, say("where:%d", r.entry + 1)});
        }
    }
    if (last > 0) {
        float above = 0;
        for (int i = 0; i < readTop_; ++i) above += rows[size_t(i)].high;
        const float room = bottom - top;
        p.t.box(x0 + w - 14 * s, top + room * above / all, x0 + w - 12 * s, top + room * std::min(1.0f, (above + room) / all), alpha(kInk, 0.35f));
    }
    if (readTop_ < last) {                                      // there is more below: nobody has to know that the wheel turns a paper
        int next = readTop_;
        for (float room = bottom - top - 40 * s; next < last && (room -= rows[size_t(next)].high) > 0;) ++next;
        button(p, {x, y0 + h - 44 * s, x + 108 * s, y0 + h - 18 * s}, "Read more", 0, false, [this, next] { readTop_ = next, sound::play(sound::Cue::Paper); }, kBlue, "read:on");
    }
    if (sources) button(p, {x + (readTop_ < last ? 116 : 0) * s, y0 + h - 44 * s, x + (readTop_ < last ? 212 : 96) * s, y0 + h - 18 * s}, sources_ ? "No sources" : "Sources", 0, sources_, [this] { sources_ = !sources_, readTop_ = 0, sound::play(sound::Cue::Paper); }, kInk, "read:sources");
    if (q.id.starts_with("aim:")) {                             // decided: said with a stamp, and on to the next
        const bool well = q.title.starts_with("Achieved");
        const char* word = well ? "Achieved" : "Missed";
        const float wide = p.headWidth(word, 26) + 24 * s;
        p.t.frame(e - wide, y0 + h - 98 * s, e, y0 + h - 60 * s, 2.5f * s, alpha(well ? kWell : kRed, 0.85f)), p.head(e - wide / 2, y0 + h - 70 * s, word, 26, alpha(well ? kWell : kRed, 0.9f), Centre, true);
        if (!aimOffers_.empty() && book_.running() < aims::Book::kMost) button(p, {x, y0 + h - 44 * s, x + 150 * s, y0 + h - 18 * s}, "Next objective", 0, false, [this, &g, id = q.id] {
            sound::play(sound::Cue::Paper), open_.clear(), std::erase_if(g.papers, [&](auto& k) { return k.id == id; }), paperDone(g), aims_ = true, aimsCame_ = false;
        }, kBlue, "aims:next");
    }
    if (!ours && !q.id.starts_with("aim:") && g.papers.size() > 1) for (size_t i = 0; i < g.papers.size(); ++i) if (g.papers[i].id == q.id)
        button(p, {e - 226 * s, y0 + h - 44 * s, e - 118 * s, y0 + h - 18 * s}, "Next paper", 0, false, [this, next = g.papers[(i + 1) % g.papers.size()].id] { open_ = next, choice_ = -1, readTop_ = 0; }, kBlue, "papers:next");
    button(p, {e - 110 * s, y0 + h - 44 * s, e, y0 + h - 18 * s}, "Close", 0, false, [this, &g, id = q.id] {
        if (about_) { about_ = false, readTop_ = 0, sound::play(sound::Cue::Slide); return; }       // back to the first page
        if (id.starts_with("opening:")) { firstAway(g, id); return; }
        sound::play(sound::Cue::Slide), open_.clear(), std::erase_if(g.papers, [&](auto& k) { return k.id == id; }), paperDone(g);
    }, kInk, "read:away");
}

// Quiet marks where it happened, from close enough to see the towns. The pointer brings the month and the words.
void Ui::drawRecord(Paint& p, app::Game& g) {
    remembered_ = -1;
    const Campaign* c = g.war;
    if (!c || !c->home.files || !c->home.files->data || c->home.nation != g.nation || p.v.camera.dist > 260e3 || !g.front) return;
    const auto& all = c->home.files->data->facts;
    const int now = calendar::monthOf(c->hour / 24), from = calendar::monthOf(c->start / 24);
    const float s = p.s, a = 1 - std::clamp((float(p.v.camera.dist) / 260e3f - 0.7f) / 0.3f, 0.0f, 1.0f);
    for (size_t i = 0; i < all.size(); ++i) if (const auto& f = all[i]; f.placed && f.month < now && f.month >= from) {
        double x, y;
        map::project(f.lon, f.lat, x, y);
        const Pixel q = p.at({x, y});
        if (!q.ok || q.x < 0 || q.y < 0 || q.x > p.v.w || q.y > p.v.h) continue;
        // A small stone, so that nobody takes it for a town.
        p.t.box(q.x - 4 * s, q.y - 9.5f * s, q.x + 4 * s, q.y + 1.5f * s, alpha(kHalo, a)), p.t.box(q.x - 2.7f * s, q.y - 8.2f * s, q.x + 2.7f * s, q.y + 0.2f * s, alpha(kInk, a));
        if (std::hypot(q.x - mx_, q.y - 4 * s - my_) < 10 * s) remembered_ = int(i);
    }
}
void Ui::recordTag(const app::Game& g, std::string& a, std::string& b) const {
    const auto& f = g.war->home.files->data->facts[size_t(remembered_)];
    a = monthWords(f.month), b = f.text.substr(0, f.text.find(". "));
    if (b.size() > 110) b = b.substr(0, b.rfind(' ', 110)) + " ...";
}
}  // namespace ui
