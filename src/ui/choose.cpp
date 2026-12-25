// A new war: two leaves of the calendar say when, six emblems, in a list and on their capitals, say as whom, and a sheet at the right what that means.
// Behind them the map of that day with the lands one can lead. Begun anew out of a war it is the same page.
#include "calendar.hpp"
#include "campaign/campaign.hpp"
#include "nation/nation.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <fstream>
#include <map>

namespace ui {
using namespace campaign;
struct Who { std::string id, name, start, line, lacks, later; bool more = false; int hard = 0; std::string hardly; };          // later: why it cannot be begun yet; more: one of the others, whose books are made by the rule
static const char* const kIds[] = {"1936-01-01", "1939-09-01"};

static const std::vector<Who>& whos() {
    static const std::vector<Who> all = [] {
        std::vector<Who> v;
        std::ifstream in(nation::findData(SDL_GetBasePath() ? std::string(SDL_GetBasePath()) + "ww2" : "ww2") + "/../countries/choose.tsv");
        for (std::string l; std::getline(in, l);) if (!l.empty() && l[0] != '#' && !l.starts_with("id\t")) {
            Who w;
            size_t at = 0;
            for (std::string* t : {&w.id, &w.name, &w.start, &w.line, &w.lacks, &w.later}) { const size_t e = std::min(l.find('\t', at), l.size()); *t = at < l.size() ? l.substr(at, e - at) : "", at = e + 1; }
            v.push_back(std::move(w));
        }
        std::stable_partition(v.begin(), v.end(), [](auto& w) { return w.later.empty(); });          // who cannot be led yet stands pale at the end
        // Everybody else, in the order of the table: src/nation/lands.hpp.
        const std::string folder = nation::findData(SDL_GetBasePath() ? std::string(SDL_GetBasePath()) + "ww2" : "ww2") + "/../countries";
        std::ifstream words(folder + "/lands_words.tsv"), front(folder + "/lands_front.tsv");
        std::map<std::string, std::string> name;
        auto cells = [](const std::string& l) { std::vector<std::string> c; for (size_t at = 0;;) { const size_t e = l.find('\t', at); c.push_back(l.substr(at, e - at)); if (e == std::string::npos) return c; at = e + 1; } };
        for (std::string l; std::getline(words, l);) if (const auto c = cells(l); l[0] != '#' && c.size() > 1) name[c[0]] = c[1];
        for (std::string l; std::getline(front, l);) if (const auto c = cells(l); l[0] != '#' && c.size() > 4 && c[0] != "id" && name.count(c[0]) && std::none_of(v.begin(), v.end(), [&](auto& w) { return !w.more && w.id == c[0] && w.start == c[1]; })) v.push_back({c[0], name[c[0]], c[1], c[2], "", "", true, std::atoi(c[3].c_str()), c[4]});
        if (v.empty()) for (const char* start : kIds) v.push_back({"DE", "Germany", start, "", "data/countries/choose.tsv is missing.", ""});           // never a page on which nothing can be begun
        return v;
    }();
    return all;
}
static std::vector<const Who*> of(int year) { std::vector<const Who*> v; for (auto& w : whos()) if (w.start == kIds[year]) v.push_back(&w); return v; }      // the six first, then the others
static int six(const std::vector<const Who*>& all) { return int(std::count_if(all.begin(), all.end(), [](auto* w) { return !w->more; })); }

// Over the player's own country, where its army stands.
// A war that is opened again begins where his front is, unless he had left it with an eye on some place near there.
void Ui::overFront(app::Game& g, double x0, double y0, double dist) const {
    std::vector<double> xs, ys;
    if (g.war && g.nation && g.war->war(g.nation)) for (auto& u : g.war->units) if (u.nation == g.nation && u.inField() && u.cell >= 0 && g.war->faced(u)) { const Spot s = spot(g, u.cell); xs.push_back(s.x), ys.push_back(s.y); }
    if (xs.size() < 3) return;
    std::sort(xs.begin(), xs.end()), std::sort(ys.begin(), ys.end());
    const size_t n = xs.size();
    const double x = xs[n / 2], y = ys[n / 2], far = std::clamp(std::max((xs[n * 9 / 10] - xs[n / 10]) * 1.5, (ys[n * 9 / 10] - ys[n / 10]) * 2.2), 500e3, 1.6e6);
    if (dist < 1.2e6 && std::hypot(x0 - x, y0 - y) < std::max(250e3, far * 0.45)) return;
    g.lookAt(x - far * 0.04, y, far);
}
void Ui::overOwn(app::Game& g) const {
    if (g.nation && g.war && g.war->nations[g.nation].name != "Germany") {
        // Where the middle of them is, whatever stands far off in Africa or on an island; somewhat to the right, for the papers lie at the left.
        std::vector<double> xs, ys;
        auto gather = [&](double x, double y, double within) {
            xs.clear(), ys.clear();
            for (auto& u : g.war->units) if (u.nation == g.nation && u.cell >= 0 && !u.gone_()) if (const Spot s = spot(g, u.cell); std::hypot(s.x - x, s.y - y) < within) xs.push_back(s.x), ys.push_back(s.y);
            std::sort(xs.begin(), xs.end()), std::sort(ys.begin(), ys.end());
        };
        gather(0, 0, 1e9);
        if (!xs.empty()) if (const double x = xs[xs.size() / 2], y = ys[ys.size() / 2]; true) gather(x, y, 8e5);
        if (!xs.empty()) {
            const size_t n = xs.size();
            const double wide = std::max((xs[n * 9 / 10] - xs[n / 10]) * 1.4, (ys[n * 9 / 10] - ys[n / 10]) * 2.1), far = std::clamp(wide, 1.0e6, 2.6e6);
            g.lookAt(xs[n / 2] - far * 0.04, ys[n / 2], far);
            return;
        }
    }
    double x, y;                                                // Germany: Poland, or in the years before the war itself and its neighbours
    const bool peace = g.start.starts_with("1936");
    map::project(peace ? 11.0 : 20.0, peace ? 50.6 : 51.9, x, y);
    g.lookAt(x, y, peace ? 1.7e6 : 1.15e6);
}
void Ui::beginAs(app::Game& g) {
    const auto all = of(year_);
    if (all.empty()) return;
    const Who& w = *all[size_t(std::clamp(who_, 0, int(all.size()) - 1))];
    if (!w.later.empty()) { sound::play(sound::Cue::Paper); return; }
    if (!parting(g)) return;
    g.start = year_ ? "" : kIds[0], g.country = w.name == "Germany" ? "" : w.name;
    if (std::string why; !g.newWar(&why)) { saidSaved_ = "This war cannot begin: " + why; return; }
    g.report("begins as " + w.name + ", " + (year_ ? "1939" : "1936"));
    begun_ = true, g.front = true, menu_ = NoPage, saved_.clear(), savesTop_ = 0;
    g.pace.notch[1] = year_ ? 0 : 1, g.pace.notch[2] = 2;
    overOwn(g), sound::play(sound::Cue::Paper);
}
bool Ui::chooseKey(int k, app::Game& g) {
    const auto all = of(year_);
    if (all.empty()) return false;
    const int first = wide_ ? six(all) : 0, n = wide_ ? int(all.size()) - first : six(all);
    if ((k == SDLK_UP || k == SDLK_DOWN) && n > 0) who_ = first + ((who_ - first + (k == SDLK_DOWN ? 1 : n - 1)) % n + n) % n, sound::play(sound::Cue::Pencil);
    else if (k == SDLK_LEFT || k == SDLK_RIGHT) chooseYear(k == SDLK_RIGHT), sound::play(sound::Cue::Paper);
    else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) beginAs(g);
    else return false;
    return true;
}

// The same country in the other year, if it is there; else the first of the six.
void Ui::chooseYear(int year) {
    const auto was = of(year_), now = of(year);
    const std::string id = was.empty() ? "" : was[size_t(std::clamp(who_, 0, int(was.size()) - 1))]->id;
    year_ = year, who_ = 0;
    for (size_t i = 0; i < now.size(); ++i) if (now[i]->id == id) who_ = int(i);
    wide_ = !now.empty() && now[size_t(who_)]->more;
}

// The words about one country and start: data/countries/front.tsv.
struct Face { std::string id, start, who, hard, hardly, face, attempt, now, ask[3]; };
const Face* face(const std::string& id, const std::string& start) {
    static const std::vector<Face> all = [] {
        std::vector<Face> v;
        std::ifstream in(nation::findData(SDL_GetBasePath() ? std::string(SDL_GetBasePath()) + "ww2" : "ww2") + "/../countries/front.tsv");
        for (std::string l; std::getline(in, l);) if (!l.empty() && l[0] != '#' && !l.starts_with("id\t")) {
            Face w;
            size_t at = 0;
            for (std::string* t : {&w.id, &w.start, &w.who, &w.hard, &w.hardly, &w.face, &w.attempt, &w.now, &w.ask[0], &w.ask[1], &w.ask[2]}) { const size_t e = std::min(l.find('\t', at), l.size()); *t = at < l.size() ? l.substr(at, e - at) : "", at = e + 1; }
            v.push_back(std::move(w));
        }
        // Of the others there is one sentence, and what is asked of everybody.
        for (auto& w : whos()) if (w.more) v.push_back({w.id, w.start, w.line, std::to_string(w.hard), w.hardly, "", "", w.line + " Its works, its trade and its men stand in books that are made by one rule for every country. It has no letters, no lesson and no record of its own yet.",
            {"Give every army a front, and keep a reserve.", "Look what the works make, and order abroad what they cannot.", "Decide whom you promise help, and whose word you take."}});
        return v;
    }();
    for (auto& f : all) if (f.id == id && f.start == start) return &f;
    return nullptr;
}

void Ui::choosePage(Paint& p, app::Game& g) {
    const float s = std::min(std::max(p.s, p.v.h / 840), std::min(p.v.h / 690, p.v.w / 1240)), z = s / p.s, map = std::max(1.0f, p.v.h / 900), W = p.v.w, H = p.v.h;
    const auto all = of(year_);
    if (all.empty() || !g.war) return;
    const int first = six(all);
    who_ = std::clamp(who_, 0, int(all.size()) - 1);
    const Who& on = *all[size_t(who_)];
    const auto& world = p.v.world;
    // The map of that day: the chosen country in the red of what will be begun, those one could have instead in ochre, the others as paper.
    static int day = -1;
    static std::vector<uint8_t> holders;
    if (const int d = year_ ? calendar::dayOf(1939, 9, 1) : 0; d != day) day = d, holders = world.ownersOn(d);
    g.bordersOf = day;
    auto idOf = [&](const std::string& name) { for (auto& c : world.countries) if (c.name == name) return int(c.id); return -1; };
    int over_ = -1;                                             // whose land or name the pointer is over
    Spot at;
    if (!hot(mx_, my_) && p.v.pick(mx_, my_, at.x, at.y)) if (const uint8_t a = world.areaAt(at.x, at.y); a && a != 255 && a < holders.size()) for (size_t i = 0; i < all.size(); ++i) if (idOf(all[i]->name) == holders[a]) over_ = int(i);
    const float ph = p.v.h, x = std::max(44 * s, W * 0.032f);
    // The six in one column; the others in two, smaller.
    const float top_ = 0.5f * (ph - 640 * s), wide = 158 * s;
    const int half = (int(all.size()) - first + 1) / 2;
    const float high = std::min(27.0f, 274.0f / float(std::max(1, half))) * s;
    // Six stand 45 apart; the more there are, the closer and the smaller, so that the last of them ends above the words below the list.
    // From nine on they stand in two columns.
    const int beside = first > 8 ? (first + 1) / 2 : first;
    const float step = std::min(45.0f, 274.0f / float(std::max(1, beside))), large = std::min(first > 8 ? 20.0f : 25.0f, step * 0.66f), round = std::min(first > 8 ? 12.0f : 14.5f, step * 0.4f), broad = 176 * s;
    auto row = [&](size_t i) {
        if (int(i) < first) {
            const float x0 = x - 14 * s + float(int(i) / std::max(1, beside)) * broad, y0 = top_ + (262 + step * float(int(i) % std::max(1, beside))) * s;
            return Rect{x0, y0, first > 8 ? x0 + broad - 8 * s : x + 60 * s + p.headWidth(all[i]->name, large * z), y0 + step * s};
        }
        const int k = int(i) - first;
        const float x0 = x - 14 * s + float(k / half) * wide, y0 = top_ + 262 * s + float(k % half) * high;
        return Rect{x0, y0, x0 + wide - 6 * s, y0 + high};
    };
    auto listed = [&](size_t i) { return (int(i) >= first) == wide_; };
    for (size_t i = 0; i < all.size(); ++i) if (listed(i) && over(row(i))) over_ = int(i);
    g.lands.assign(256, rgb(0xb3ad9b));
    auto tone = [&](size_t i) { return int(i) == who_ ? rgb(0xc4513f) : int(i) == over_ ? rgb(0xe2c283) : listed(i) ? rgb(0xcfb375) : rgb(0xc0b491); };
    for (size_t i = 0; i < all.size(); ++i) if (const int n = idOf(all[i]->name); n >= 0) g.lands[size_t(n)] = tone(i);
    // The same for the whole world: what belongs to the chosen one in a pale tone of its red, everybody else's colonies as paper like the rest.
    if (const auto& globe = p.v.terrain.globe; globe.there()) {
        const auto& realms = globe.map().realms;
        const int e = year_ ? 1 : 0;
        g.realms.assign(realms.size(), rgb(0xb3ad9b));
        for (size_t k = 1; k < realms.size(); ++k) {
            const std::string& kind = realms[k].kind[e];
            const bool held = kind == "colony" || kind == "protectorate" || kind == "mandate" || kind == "territory" || kind == "department" || kind == "condominium" || kind == "leased" || kind == "occupied" || kind == "company";
            if (held && realms[realms[k].holder[e]].name[e] == on.name) g.realms[k] = rgb(0xcd8e79);
            for (size_t i = 0; i < all.size(); ++i) if (realms[k].name[e] == all[i]->name) g.realms[k] = tone(i);
            if (const int n = idOf(realms[k].name[e]); n >= 0) g.lands[size_t(n)] = g.realms[k];
        }
    }
    hots_.push_back({{0, 0, W, H}, [this, over_, first] { if (over_ >= 0) who_ = over_, wide_ = over_ >= first, sound::play(sound::Cue::Pencil); }, {}});
    menuShade(p, 0, 1);
    if (wide_ || first > 8) p.t.shade(0, 0, x + 2 * wide + 150 * s, H, alpha(kNight, 0.62f), alpha(kNight, 0));      // two columns reach further over the map than one

    // Their emblems over their capitals.
    for (int pass = 0; pass < 2; ++pass) for (size_t i = 0; i < all.size(); ++i) if (listed(i) || int(i) == who_) for (auto& t : g.war->ground->cities) if (const bool sel = int(i) == who_; sel == (pass == 1) && t.capital && g.war->nations[t.country].name == all[i]->name) {
        const Pixel q = p.at({g.war->ground->mapX(t.cell), g.war->ground->mapY(t.cell)});
        if (!q.ok) continue;
        const float r = (sel ? 21 : int(i) == over_ ? 17 : wide_ ? 11.5f : 14.5f) * map, y = q.y - 9 * map - r, a = all[i]->later.empty() ? 1 : 0.55f;
        bool under = false;                                     // beneath the list it would stand between two names
        for (size_t k = 0; k < all.size(); ++k) if (listed(k)) if (const Rect o = row(k); q.x + r > o.x0 && q.x - r < o.x1 && q.y > o.y0 && y - r < o.y1) under = true;
        if (under) continue;
        p.t.line(q.x, q.y, q.x, y + r, 1.6f * map, alpha(rgb(0x2b2520), a));
        if (sel) p.t.disc(q.x, y, r + 3.2f * map, kCream, 0);
        p.emblem(q.x, y, r, all[i]->name, a);
        hots_.push_back({{q.x - r, y - r, q.x + r, q.y + 4 * map}, [this, &g, i] {
            const bool again = who_ == int(i) && time_ - choseAt_ < 0.45;
            who_ = int(i), choseAt_ = time_, sound::play(sound::Cue::Pencil);
            if (again) beginAs(g);
        }, {}, "choose:" + all[i]->id});
    }

    // At the left: when, and as whom.
    float y = 0.5f * (H - 640 * s);
    p.head(x, y + 52 * s, "New war", 72 * z, kCream, Left, true);
    p.t.box(x, y + 70 * s, x + 46 * s, y + 74 * s, kTicket), p.sign(x + 58 * s, y + 76.5f * s, "Choose a day and a country.", 13.5f * z, alpha(kCream, 0.86f));
    const float lw = 122 * s, lh = 116 * s;
    for (int i = 0; i < 2; ++i) {                               // two leaves of the calendar
        const bool sel = i == year_;
        const float x0 = x + float(i) * (lw + 14 * s), y0 = y + 104 * s + (sel ? 0 : 5 * s), mid = x0 + lw / 2, a = sel ? 1 : 0.62f;
        const Rect r{x0, y0, x0 + lw, y0 + lh};
        const bool near = over(r);
        for (int d = 2; d > 0; --d) p.t.paper(r.x0 + float(d) * 2 * s, r.y0 + float(d) * 2.5f * s, r.x1 + float(d) * 2 * s, r.y1 + float(d) * 2.5f * s, sel ? rgb(0xd9cdb0) : rgb(0xa79e88), 4 * s, s, 30 + float(i * 3 + d));
        p.t.paper(r.x0, r.y0, r.x1, r.y1, sel ? kPaper : near ? rgb(0xd6ccb4) : rgb(0xbdb39c), 8 * s, s, 30 + float(i * 3));
        p.t.box(r.x0, r.y0, r.x1, r.y0 + 25 * s, sel ? kTicket : alpha(rgb(0x5b5344), 0.75f));
        p.sign(mid, r.y0 + 17 * s, i ? "1 SEPTEMBER" : "1 JANUARY", 12.5f * z, kCream, Centre), p.head(mid, r.y0 + 78 * s, i ? "1939" : "1936", 58 * z, alpha(kInk, a), Centre);
        p.sign(mid, r.y0 + 101 * s, i ? "The war begins" : "Before the war", 12.5f * z, alpha(kInk, a * 0.75f), Centre);
        hots_.push_back({r, [this, i] { chooseYear(i), sound::play(sound::Cue::Paper); }, {}, i ? "menu:New_war" : "menu:Before_the_war"});
    }
    for (size_t i = 0; i < all.size(); ++i) if (listed(i)) {
        const Rect r = row(i);
        const bool sel = int(i) == who_, near = int(i) == over_, live = all[i]->later.empty();
        float& k = wayLit_["who:" + all[i]->id];
        k = moves_ ? k + std::clamp((sel ? 1.0f : near ? 0.5f : 0.0f) - k, -p.v.dt * 8, p.v.dt * 8) : sel ? 1.0f : near ? 0.5f : 0.0f;
        if (sel) p.t.shade(r.x0, r.y0 + 2 * s, all[i]->more || first > 8 ? r.x1 : x + 270 * s, r.y1 - 2 * s, alpha(kTicket, 0.55f * k), alpha(kTicket, 0));
        if (k > 0.01f) p.t.box(r.x0, r.y0 + 2 * s, r.x0 + 3.5f * s, r.y1 - 2 * s, alpha(kTicket, k));
        if (all[i]->more) {                                     // a line of the small list
            p.emblem(r.x0 + 25 * s, (r.y0 + r.y1) / 2, 9 * s, all[i]->name), p.head(r.x0 + 42 * s, (r.y0 + r.y1) / 2 + 6 * s, all[i]->name, 17 * z, mix(rgb(0xcfc4ad), kCream, k));
            hots_.push_back({r, [this, &g, i] {
                const bool again = who_ == int(i) && time_ - choseAt_ < 0.45;
                who_ = int(i), choseAt_ = time_, sound::play(sound::Cue::Pencil);
                if (again) beginAs(g);
            }, {}, "list:" + all[i]->id});
            continue;
        }
        const float in = r.x0 + 14 * s + 7 * s * k;
        p.emblem(in + 15 * s, (r.y0 + r.y1) / 2, round * s, all[i]->name, live ? 1 : 0.55f);
        p.head(in + 42 * s, (r.y0 + r.y1) / 2 + large * 0.36f * s, all[i]->name, large * z, alpha(mix(rgb(0xcfc4ad), kCream, k), live ? 1 : 0.6f));
        hots_.push_back({r, [this, &g, i] {
            const bool again = who_ == int(i) && time_ - choseAt_ < 0.45;
            who_ = int(i), choseAt_ = time_, sound::play(sound::Cue::Pencil);
            if (again) beginAs(g);
        }, {}, "list:" + all[i]->id});
    }
    if (int(all.size()) > first) {                              // from the one list to the other
        const char* const word = wide_ ? "The main countries" : "Another country";
        const Rect r{x - 14 * s, y + 540 * s, x + 24 * s + p.headWidth(word, 21 * z), y + 576 * s};
        const bool near = over(r);
        p.head(x + 1 * s, y + 565 * s, word, 21 * z, near ? kCream : rgb(0xd9b96f)), p.t.box(x + 1 * s, y + 570 * s, x + 1 * s + p.headWidth(word, 21 * z), y + 570 * s + std::max(1.0f, s), alpha(near ? kCream : rgb(0xd9b96f), 0.7f));
        hots_.push_back({r, [this, first] { wide_ = !wide_, who_ = wide_ ? first : 0, sound::play(sound::Cue::Paper); }, {}, "choose:others"});
    }
    const Rect back{x - 14 * s, y + 594 * s, x + 110 * s, y + 632 * s};
    const bool nb = over(back);
    p.t.line(x + 1 * s, y + 612.5f * s, x + 9 * s, y + 605 * s, 2.2f * s, nb ? kCream : rgb(0xcfc4ad)), p.t.line(x + 1 * s, y + 612.5f * s, x + 9 * s, y + 620 * s, 2.2f * s, nb ? kCream : rgb(0xcfc4ad));
    p.head(x + 20 * s, y + 621 * s, "Back", 23 * z, nb ? kCream : rgb(0xcfc4ad)), hots_.push_back({back, [this, &g] { fromStarts(g); }, {}, "menu:Back"});

    // At the right: what it means to be it.
    const Face* f = face(on.id, on.start);
    const float w = 408 * s, inner = w - 56 * s, x0 = W - std::max(28 * s, W * 0.022f) - w, cx = x0 + 28 * s, ce = x0 + w - 28 * s;
    struct Part { const char* word; std::vector<std::string> lines; float size; };
    std::vector<Part> parts;
    const bool can = on.later.empty();
    parts.push_back({"", p.lines(f && !f->who.empty() ? f->who : on.line, 17 * z, inner), 17});
    if (f && can) parts.push_back({"Difficulty", p.lines(f->hardly, 15 * z, inner), 15});
    if (on.more) parts.push_back({"What it lacks here", p.lines("Letters, a lesson and a record of its own. Its books are made by one rule for every country.", 15 * z, inner), 15});
    if (f && can && !on.more) parts.push_back({"What you face", p.lines(f->face, 15 * z, inner), 15}), parts.push_back({"What you could try", p.lines(f->attempt, 15 * z, inner), 15});
    if (can) if (const std::string t = pathNames(on.id, year_ != 0); !t.empty()) {          // and where one could lead it, where there is room for that
        parts.push_back({"Its paths", p.lines(t, 14 * z, inner), 14});
        float all = 200 * s;
        for (auto& q : parts) all += (*q.word ? 20 * s : 0) + float(q.lines.size()) * q.size * 1.36f * s + 17 * s;
        if (all > H - 24 * s) parts.pop_back();
    }
    if (!can) parts.push_back({"", p.lines(on.later, 15 * z, inner), 15});
    const std::string bad = saidSaved_ == "saved" ? "" : saidSaved_;
    if (!bad.empty()) parts.push_back({"This did not work", p.lines(bad, 14 * z, inner), 14});
    float h = 116 * s;
    for (auto& q : parts) h += (*q.word ? 20 * s : 0) + float(q.lines.size()) * q.size * 1.36f * s + 17 * s;
    h += (can ? 84 : 14) * s;
    const float y0 = std::floor((H - h) / 2);
    const Laid laid = lay(p, 60 + year_ * 8 + who_);
    p.sheet({x0, y0, x0 + w, y0 + h}, 14);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}});
    float hs = 40;                                              // the longest name still stands beside its emblem
    while (hs > 20 && p.headWidth(on.name, hs * z) > inner - 76 * s) hs -= 1;
    p.emblem(cx + 29 * s, y0 + 58 * s, 29 * s, on.name), p.head(cx + 74 * s, y0 + 56 * s, on.name, hs * z);
    p.sign(cx + 74 * s, y0 + 79 * s, year_ ? "1 September 1939" : "1 January 1936", 14 * z, kFaint);
    p.t.box(cx, y0 + 102 * s, ce, y0 + 102 * s + std::max(1.0f, s), alpha(kInk, 0.7f));
    y = y0 + 128 * s;
    for (auto& q : parts) {
        if (*q.word) p.sign(cx, y, q.word, 12.5f * z, kRed), y += 20 * s;
        if (f && std::string_view(q.word) == "Difficulty")      // five marks, as many filled as it is hard
            for (int i = 0; i < 5; ++i) p.t.disc(cx + (72 + 15 * float(i)) * s, y - 24.5f * s, 5 * s, i < std::atoi(f->hard.c_str()) ? kInk : rgb(0xd3c6a6), kInk);
        for (auto& t : q.lines) p.sign(cx, y, t, q.size * z), y += q.size * 1.36f * s;
        y += 17 * s;
    }
    if (!can) return;                                           // nothing to begin
    ticket(p, {cx, y0 + h - 78 * s, ce, y0 + h - 26 * s}, "Begin", s, [this, &g] { beginAs(g); }, "choose:begin");
}

static const Face* faceOf(const std::string& country, int day) {
    for (auto& w : whos()) if (w.name == country) return face(w.id, kIds[day >= calendar::dayOf(1939, 1, 1)]);
    return nullptr;
}
bool Ui::spokenOf(const std::string& country, int day) { const Face* f = faceOf(country, day); return f && !f->now.empty(); }
std::vector<std::string> Ui::askedOf(const std::string& country, int day) {
    std::vector<std::string> out;
    if (const Face* f = faceOf(country, day)) for (auto& a : f->ask) if (!a.empty()) out.push_back(a);
    return out;
}
// The first page of a war: who he is, how things stand this morning, and what is asked of him. The long truth about his country is one click away.
bool Ui::firstPage(Paint& p, app::Game& g, const app::Paper& q) {
    const Campaign& c = *g.war;
    const int day = c.start / 24;
    static const std::string week[] = {"Wednesday", "Thursday", "Friday", "Saturday", "Sunday", "Monday", "Tuesday"};        // day 0 is 1 January 1936
    const std::string name = c.nations[g.nation].name;
    const Face* f = faceOf(name, day);
    if (!f || f->now.empty()) return false;
    const float s = std::min(std::max(p.s, p.v.h / 900), std::min((p.v.h - 40) / 600, (p.v.w - 40) / 760)), z = s / p.s, w = 740 * s, inner = w - 104 * s;
    const auto now = p.wrap(f->now, 17 * z, inner);
    std::vector<std::vector<std::string>> asks;
    for (auto& a : f->ask) if (!a.empty()) asks.push_back(p.lines(a, 17 * z, inner - 40 * s));
    float h = 166 * s + float(now.size()) * 26 * s + 112 * s;
    if (!asks.empty()) h += 44 * s;
    for (auto& a : asks) h += (float(a.size()) * 22 + 12) * s;
    const float x0 = std::floor((p.v.w - w) / 2), y0 = std::floor((p.v.h - h) / 2), x = x0 + 52 * s, e = x0 + w - 52 * s;
    float veil = 0.52f;
    if (sight(g, name, day)) {                                  // it comes up behind the page once it has been fetched
        if (q.id != sightOf_) sightOf_ = q.id, sightAt_ = -1, sightFrom_ = time_;
        if (sightAt_ < 0 && ((p.v.terrain.settled() && time_ - sightFrom_ > 0.15) || time_ - sightFrom_ > 5)) sightAt_ = time_;
        const double t = sightAt_ < 0 ? 0 : std::clamp((time_ - sightAt_) / 1.6, 0.0, 1.0);
        veil = moves_ ? 1 - 0.72f * float(t * t * (3 - 2 * t)) : 0.28f;
    }
    p.t.box(0, 0, p.v.w, p.v.h, alpha(kNight, veil));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});
    const Laid laid = lay(p, 15);
    p.sheet({x0, y0, x0 + w, y0 + h}, 15);
    hots_.push_back({{x0, y0, x0 + w, y0 + h}, {}, {}, "read"});
    float hs = 62;
    while (hs > 30 && p.headWidth(name, hs * z) > inner - 116 * s) hs -= 1;
    p.emblem(x + 46 * s, y0 + 86 * s, 46 * s, name);
    p.sign(x + 116 * s, y0 + 58 * s, week[(day % 7 + 7) % 7] + ", " + dateOf(day), 15 * z, kRed);
    p.head(x + 114 * s, y0 + (74 + hs * 0.72f) * s, name, hs * z);
    float y = y0 + 154 * s;
    p.t.box(x, y, e, y + std::max(1.0f, s), alpha(kInk, 0.7f)), y += 36 * s;
    for (auto& t : now) p.type(x, y, t, 17 * z), y += 26 * s;
    y += 14 * s;
    if (!asks.empty()) p.sign(x, y, "What is asked of you", 14 * z, kRed), y += 30 * s;
    for (size_t i = 0; i < asks.size(); ++i) {
        p.head(x, y + 1 * s, std::to_string(i + 1), 24 * z, alpha(kInk, 0.45f));
        for (auto& t : asks[i]) p.sign(x + 34 * s, y, t, 17 * z), y += 22 * s;
        y += 12 * s;
    }
    const float b = y0 + h - 80 * s;
    const Rect more{x - 8 * s, b + 10 * s, x + 170 * s, b + 44 * s};
    const bool near = over(more);
    if (!q.entries.empty()) p.sign(x, b + 31 * s, "About this country", 16 * z, near ? kRed : kInk);
    if (!q.entries.empty()) p.t.box(x, b + 36 * s, x + p.t.width("About this country", {16 * s, 0, 0, 0.012f, Text::Sign}), b + 36 * s + std::max(1.0f, s), near ? kRed : alpha(kInk, 0.5f));
    if (!q.entries.empty()) hots_.push_back({more, [this] { about_ = true, readTop_ = 0, sound::play(sound::Cue::Paper); }, {}, "read:about"});
    ticket(p, {e - 210 * s, b, e, b + 52 * s}, "Begin", s, [this, &g, id = q.id] { firstAway(g, id); }, "read:away");
    return true;
}
// And then what waits for his signature, if anything does; else the map.
void Ui::firstAway(app::Game& g, std::string id) {
    aims_ = aimsCame_ = tonight_ = about_ = false, sightOf_.clear();
    stepsBegin(g);                                              // what is asked of him, beside the map; his own objectives can wait for the second day
    if (std::exchange(g.stage.on, false)) overOwn(g), g.flyTo(g.look.x, g.look.y, g.look.dist, moves_ ? 2.8 : 0.01);           // up to the map
    sound::play(sound::Cue::Slide), open_.clear(), std::erase_if(g.papers, [&](auto& k) { return k.id == id; });
    for (auto& q : g.papers) if (q.state && q.kind == app::Paper::Question && open_.empty()) open_ = q.id, choice_ = -1, readTop_ = 0;        // what waits for his signature this morning comes first
    paperDone(g);
}
}  // namespace ui
