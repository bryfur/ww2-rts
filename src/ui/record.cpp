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
    if (c.cabinets && c.cabinets.power[n] >= 0) return c.cabinets.data->powers[size_t(c.cabinets.power[n])].id;
    return c.nations[n].name == "Germany" ? "DE" : "";
}
std::string office(const app::Game& g, const char* key, const char* other) {
    const std::string s = g.war ? nation::Speech::of(countries(), idOf(*g.war, g.nation)).bare(g.war->hour / 24, key) : "";
    return s.empty() ? other : s;
}

// A source as a reader wants it: who and what. How we came by it, which chapters and what is disputed stands in the file and on the page of sources.
static std::string brief(std::string s) {
    size_t end = s.size();
    for (const char* stop : {"; ", " (", ". "}) if (const size_t at = s.find(stop, 24); at != std::string::npos) end = std::min(end, at);
    s.resize(end);
    if (s.size() > 96) { s.resize(s.find_last_of(' ', 92)); while (!s.empty() && (s.back() == ',' || s.back() == ':')) s.pop_back(); s += " ..."; }
    return s;
}
// "HERBERT p. 194; YAHAD" with the titles of a country's own sources.tsv, and of data/nation's, in the places of the keys.
static std::string titles(const std::string& keys, const std::string& id) {
    static std::map<std::string, std::map<std::string, std::string>> books;
    auto book = [](const std::string& file) -> const std::map<std::string, std::string>& {
        auto [it, fresh] = books.try_emplace(file);
        if (fresh) {
            std::ifstream in(file);
            for (std::string line; std::getline(in, line);) if (!line.empty() && line[0] != '#') if (const size_t a = line.find('\t'); a != std::string::npos) it->second[line.substr(0, a)] = line.substr(a + 1, line.find('\t', a + 1) - a - 1);
        }
        return it->second;
    };
    const auto &own = book(countries() + "/" + id + "/sources.tsv"), &all = book(nation::findData(SDL_GetBasePath() ? std::string(SDL_GetBasePath()) + "ww2" : "ww2") + "/sources.tsv");
    std::string out, one;
    for (std::istringstream in(keys); std::getline(in, one, ';');) {
        one.erase(0, one.find_first_not_of(' '));
        const size_t end = std::min(one.find(' '), one.size());
        const std::string key = one.substr(0, end);
        if (key.empty() || key == "ours" || key == "memory") continue;          // whoever reads has nothing of that
        const auto mine = own.find(key), it = mine != own.end() ? mine : all.find(key);
        out += (out.empty() ? "" : "; ") + (mine == own.end() && it == all.end() ? one : (mine != own.end() ? brief(it->second) : it->second) + one.substr(end));
    }
    return out;
}
// The rows of one of a country's files whose first column is this, split at the tabs.
static std::vector<std::vector<std::string>> rows(const std::string& file, const std::string& first) {
    std::vector<std::vector<std::string>> out;
    std::ifstream in(file);
    for (std::string line; std::getline(in, line);) if (line.starts_with(first + "\t")) {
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
        for (const char* k : {"FR", "GB", "SU", "IT", "ES"}) for (auto& f : rows(countries() + "/record_needs.tsv", k)) if (f.size() > 5) all.push_back(f);
        return all;
    }();
    return all_;
}
static bool belongs(const Campaign& c, const std::string& id, const std::string& of, const std::vector<std::string>& line, std::string& told) {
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


// What kind of state this is, before anything is played: opening.tsv of his country.
static void opening(app::Game& g, std::map<std::string, int>& put) {
    const Campaign& c = *g.war;
    const std::string start = iso(c.start / 24), me = idOf(c, g.nation), id = "opening:" + start;
    if (c.hour > c.start + 1 || put.count(id) || std::any_of(g.papers.begin(), g.papers.end(), [&](auto& q) { return q.id == id; })) return;
    app::Paper q;
    for (auto& f : rows(countries() + "/" + me + "/opening.tsv", start)) if (f.size() > 1) q.entries.push_back({f[1], f.size() > 2 ? titles(f[2], me) : ""});
    if (q.entries.empty()) return;
    q.id = id, q.kind = app::Paper::Notice, q.title = c.nations[g.nation].name, q.from = "Before you begin", q.hour = c.hour, q.due = c.hour + 24, q.state = true;
    g.papers.push_back(std::move(q));
}

// One paper a month, on the first of the next. It waits in the tray until the one after it comes.
void Ui::records(app::Game& g) {
    const Campaign& c = *g.war;
    if (!g.front) return;
    opening(g, put_);
    const int month = calendar::monthOf(c.hour / 24) - 1;
    if (calendar::dayOf(calendar::dateOfMonth(month + 1)) <= c.start / 24) return;              // nothing of this war is over yet
    const std::string id = say("record:%d", month);
    if (put_.count(id) || std::any_of(g.papers.begin(), g.papers.end(), [&](auto& q) { return q.id == id; })) return;
    std::erase_if(g.papers, [](auto& q) { return q.id.starts_with("record:"); });
    app::Paper q;
    q.id = id, q.kind = app::Paper::Record, q.from = "The record", q.title = monthWords(month);
    q.text = "What was done in this month, as history has it. Nothing decided at this table changes it.";
    q.hour = c.hour, q.due = calendar::dayOf(calendar::dateOfMonth(month + 2)) * 24;
    const std::string me = idOf(c, g.nation);
    if (me != "DE") {                                           // month, by, text, source
        const std::string of = iso(calendar::dayOf(calendar::dateOfMonth(month))).substr(0, 7);
        std::string told;
        auto put = [&](const std::string& from) { for (auto& f : rows(countries() + "/" + me + "/record.tsv", from)) if (f.size() > 2 && belongs(c, me, from, f, told) && told == of) q.entries.push_back({(f[1].empty() ? "" : f[1] + ". ") + f[2], f.size() > 3 ? titles(f[3], me) : ""}); };
        std::set<std::string> waiting{of};                      // and lines of other months that come with an act of this one
        for (auto& f : needs()) if (f[0] == me && !f[4].empty()) waiting.insert(f[1]);
        for (auto& k : waiting) put(k);
    } else if (c.home.files && c.home.files->data) for (auto* f : nation::record(*c.home.files->data, month)) {
        app::Paper::Entry e{f->text + (f->confidence.empty() || f->confidence == "high" ? "" : " The figures are uncertain."), titles(f->source, me)};
        if (!f->by.empty()) e.text = f->by + ". " + e.text;
        if (f->placed) e.placed = true, map::project(f->lon, f->lat, e.x, e.y);
        q.entries.push_back(std::move(e));
    }
    if (!q.entries.empty()) g.report(say("record of %s: %zu lines", q.title.c_str(), q.entries.size())), g.papers.push_back(std::move(q));
}

void Ui::readSheet(Paint& p, app::Game& g, const app::Paper& q) {
    const float s = p.s, l = std::max(1.0f, s), w = std::min(680 * s, p.v.w - 40 * s), inner = w - 84 * s, most = p.v.h - 60 * s;
    struct Row { std::string text; int entry; bool source; float high; };
    std::vector<Row> rows;
    float all = 0;
    auto add = [&](const std::string& text, int entry, bool source) {
        for (auto& line : p.wrap(text, source ? 11.5f : 14, inner)) rows.push_back({line, entry, source, (source ? 15 : 18.5f) * s}), all += rows.back().high;
    };
    for (size_t i = 0; i <= q.text.size() && !q.text.empty();) { const size_t e = std::min(q.text.find('\n', i), q.text.size()); add(q.text.substr(i, e - i), -1, false), i = e + 1; }
    if (!q.entries.empty()) rows.push_back({"", -1, false, 10 * s}), all += 10 * s;
    for (size_t i = 0; i < q.entries.size(); ++i) {
        add(q.entries[i].text, int(i), false);
        if (!q.entries[i].source.empty()) add(q.entries[i].source, int(i), true);
        rows.push_back({"", -1, false, 12 * s}), all += 12 * s;
    }
    const float h = std::min(most, all + 168 * s), x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2);
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x000000, 60));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 15);
    p.sheet({x0, y0, x0 + w, y0 + h}, 15);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, [this](int d) { readTop_ -= d * 3; }, "read"});
    const float x = x0 + 42 * s, e = x0 + w - 42 * s;
    p.type(x, y0 + 50 * s, q.title, 22), p.sign(x, y0 + 70 * s, q.from, 13, kFaint), p.type(e, y0 + 50 * s, dateOf(q.hour / 24), 13, kFaint, Right);
    p.t.box(x, y0 + 82 * s, e, y0 + 82 * s + l, alpha(kInk, 0.7f));
    const float top = y0 + 96 * s, bottom = y0 + h - 62 * s;
    int last = int(rows.size());                                // how far down one can go: until the end is in sight
    for (float f = 0; last > 0 && (f += rows[size_t(last) - 1].high) <= bottom - top + 1;) --last;
    readTop_ = std::clamp(readTop_, 0, last);
    float y = top;
    for (size_t i = size_t(readTop_); i < rows.size() && y + rows[i].high <= bottom + 1; y += rows[i].high, ++i) {
        const Row& r = rows[i];
        if (r.text.empty()) continue;
        const app::Paper::Entry* k = r.entry >= 0 ? &q.entries[size_t(r.entry)] : nullptr;
        if (r.source) p.sign(x, y + 11 * s, r.text, 12, kFaint);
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
        button(p, {x, y0 + h - 44 * s, x + 108 * s, y0 + h - 18 * s}, "Read on", 0, false, [this, next] { readTop_ = next, sound::play(sound::Cue::Paper); }, kBlue, "read:on");
    }
    if (g.papers.size() > 1) for (size_t i = 0; i < g.papers.size(); ++i) if (g.papers[i].id == q.id)
        button(p, {e - 226 * s, y0 + h - 44 * s, e - 118 * s, y0 + h - 18 * s}, "Next paper", 0, false, [this, next = g.papers[(i + 1) % g.papers.size()].id] { open_ = next, choice_ = -1, readTop_ = 0; }, kBlue, "papers:next");
    button(p, {e - 110 * s, y0 + h - 44 * s, e, y0 + h - 18 * s}, "Put away", 0, false, [this, &g, id = q.id] {
        if (id.starts_with("opening:")) tonight_ = true;      // and then how things stand
        sound::play(sound::Cue::Slide), open_.clear(), std::erase_if(g.papers, [&](auto& k) { return k.id == id; });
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
