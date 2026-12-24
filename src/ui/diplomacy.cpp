// The other countries: the list, the page of one of them, and the map as a picture of who stands how to it. What there is to say is worked out in
// src/campaign/diplomacy.cpp and src/states/dealings.cpp; here it is laid on the table.
#include "calendar.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace campaign;
using states::Bond;
// One colour for each bond, on the map and in the list: blue for whoever is with it, red for whoever is against it, and nothing in between. The country itself is the paper it is drawn on.
static constexpr uint32_t kBond[] = {rgb(0xb9b3a2), rgb(0x2456b8), rgb(0x6fa3dc), rgb(0x79b08a), rgb(0xd6cba4), rgb(0xd9772b), rgb(0xa92a22), rgb(0x8d86b8)};        // wary: pale, for that is most of Europe
static constexpr uint32_t kSelf = rgb(0xf3ead2);
constexpr float kEdge = 12;

int Ui::landOf(const app::Game& g) const { return countries_ && papers_ && g.war ? land_ : 0; }
bool Ui::landAt(app::View& v, app::Game& g, float x, float y, int& country) const {
    Spot at;
    if (!g.war || !v.pick(x, y, at.x, at.y)) return false;
    const auto& c = *g.war;
    const int cell = c.ground->cellAt(at.x, at.y);
    if (cell < 0 || !c.ground->land[size_t(cell)]) return false;
    country = c.law[size_t(cell)];                              // whose it is by right: a lost country still has its place
    if (c.nations[size_t(country)].fallen) country = c.owner[size_t(cell)];
    return country > 0 && !c.nations[size_t(country)].name.empty();
}
void Ui::openLand(app::Game& g, int country) {
    if (!g.war || country < 0 || size_t(country) >= g.war->nations.size()) return;
    if (!countries_) countries_ = true, skies_ = waters_ = false;
    land_ = country, landTop_ = 0, landsAt_ = deed_ = -1, deedSaid_.clear(), sound::play(sound::Cue::Paper);
    g.report("country " + (country ? g.war->nations[size_t(country)].name : std::string("none")));
}

// The earth is turned until it lies in the middle; for a land of the chart the map comes back.
void Ui::landShow(app::Game& g, int country) {
    double x, y;
    if (const Beyond* b = country && g.war ? g.war->beyondOf(uint8_t(country)) : nullptr) map::project(b->lon, b->lat, x, y), g.flyTo(x, y, 1.15e7, 1.6), landFar_ = true;
    else if (landFar_ && country) map::project(15, 50, x, y), g.flyTo(x, y, 4.4e6, 1.2), landFar_ = false;
}

// Once in a picture: how the lands are coloured. Made anew every hour and when another country is chosen.
void Ui::landsTell(app::Game& g) {
    if (const int asked = std::exchange(g.askedLand, 0); asked && g.war && papers_ && aloft_) openLand(g, asked);
    const bool on = countries_ && papers_ && aloft_ && g.war && g.nation;
    if (on != (landHands_ >= 0)) {
        if (on) {                                               // all of Europe, between the two papers
            landBack_[0] = lookX_, landBack_[1] = lookY_, landBack_[2] = lookDist_;
            double x, y;
            map::project(15, 50, x, y);
            if (lookDist_ < 3.6e6) g.lookAt(x, y, 4.4e6);
            landHands_ = g.look.hands;
        } else {
            if (landHands_ == g.look.hands && landBack_[2] < 3.6e6 && aloft_) g.lookAt(landBack_[0], landBack_[1], landBack_[2]);     // back, if he has not gone anywhere himself
            landHands_ = -1, land_ = 0, landsAt_ = -1;
        }
    }
    if (!on) { g.lands.clear(), g.beyond.clear(); return; }
    const Campaign& c = *g.war;
    const int who = land_ ? land_ : g.nation;
    if (landsAt_ == c.hour && landsFor_ == who) return;
    landsAt_ = c.hour, landsFor_ = who, ties_ = ties(c, uint8_t(who));
    if (land_) landPage_ = country(c, uint8_t(land_)), deeds_ = deeds(c, uint8_t(land_)), deed_ = deed_ < int(deeds_.size()) ? deed_ : -1, landDress(g);
    g.lands.assign(c.nations.size(), rgb(0xb9b3a2));
    for (size_t i = 0; i < ties_.size(); ++i) if (!c.nations[i].name.empty()) g.lands[i] = int(i) == who ? kSelf : kBond[int(ties_[i].bond)];
    // The whole earth in the same colours: a colony in that of whoever holds it.
    g.beyond.clear();
    if (g.world && g.world->globe) {
        const auto& m = *g.world->globe;
        g.beyond.assign(m.realms.size(), rgb(0xb9b3a2));
        for (size_t r = 1; r < m.realms.size(); ++r) if (const uint8_t n = campaign::landOf(c, m, uint16_t(r), m.era, true); n && n < g.lands.size()) g.beyond[r] = g.lands[n];
    }
}

bool Ui::landTag(Paint& p, app::Game& g) {
    int n = 0;
    if (!inside_ || hot(mx_, my_) || !landAt(p.v, g, mx_, my_, n) || size_t(n) >= ties_.size()) return false;
    const float s = p.s;
    const bool self = n == landsFor_;
    const std::string name = g.war->nations[size_t(n)].name;
    const auto lines = self || ties_[size_t(n)].why.empty() ? std::vector<std::string>{} : p.lines(ties_[size_t(n)].why + ".", 12.5f, 290 * s);
    float wide = p.t.width(name, {14 * s, 0, 0, 0.012f, Text::Sign}) + (self ? 0 : p.t.width(words(ties_[size_t(n)].bond), {13 * s, 0, 0, 0.012f, Text::Sign}) + 34 * s);
    for (auto& t : lines) wide = std::max(wide, p.t.width(t, {12.5f * s, 0, 0, 0.012f, Text::Sign}));
    const float w = wide + 18 * s, h = (24 + 16 * float(lines.size())) * s, edge = landOf(g) ? p.v.w - 442 * s : p.v.w - 6 * s, x = std::floor(mx_ + 16 * s + w < edge ? mx_ + 16 * s : std::max(6 * s, mx_ - 12 * s - w)), y = std::floor(std::min(my_ + 18 * s, p.v.h - h - 6 * s));
    p.t.paper(x, y, x + w, y + h, kPaper, 8 * s, s, 7);
    const float e = p.sign(x + 9 * s, y + 17 * s, name, 14);
    if (!self) p.t.box(x + 9 * s + e + 10 * s, y + 7 * s, x + 9 * s + e + 20 * s, y + 17 * s, kBond[int(ties_[size_t(n)].bond)]), p.sign(x + 9 * s + e + 25 * s, y + 17 * s, words(ties_[size_t(n)].bond), 13, kFaint);
    for (size_t i = 0; i < lines.size(); ++i) p.sign(x + 9 * s, y + (34 + 16 * float(i)) * s, lines[i], 12.5f);
    return true;
}

// The list: how each of them stands to the one that is chosen, or to us.
void Ui::countriesPage(Paint& p, app::Game& g, Rect r) {
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, s), x = r.x0 + 12 * s;
    const int who = landsFor_ > 0 ? landsFor_ : g.nation;
    std::vector<std::pair<int, int>> rows;                      // order, country
    static const int order[] = {7, 3, 4, 5, 6, 1, 0, 2};           // of the bonds: war first, then who is against it, who is with it, the rest
    // Beyond the chart: those with whom it has something, and the great ones always; the others below them when he wants to see them.
    std::vector<std::pair<int, int>> away;
    int silent = 0;
    if (c.afar) for (auto& b : *c.afar) if (const int i = b.nation; i && i != who) {
        const states::Bond bond = size_t(i) < ties_.size() ? ties_[size_t(i)].bond : states::Bond::None;
        const bool great = b.tons >= 500000 || b.divisions >= 40;
        if (const bool shown = great || i == land_ || bond == states::Bond::War || bond == states::Bond::Allied || bond == states::Bond::Hostile || bond == states::Bond::Guaranteed; !shown && !(landAll_)) { ++silent; continue; } else silent += !shown;
        away.push_back({(great ? 0 : 10) + order[int(bond)], i});
    }
    std::stable_sort(away.begin(), away.end());
    for (size_t i = 1; i < c.nations.size(); ++i) {
        if (int(i) == who || i >= size_t(kFar) || c.nations[i].name.empty() || (c.nations[i].start <= 0 && !c.keeper(uint8_t(i)))) continue;
        const int o = order[size_t(i) < ties_.size() ? int(ties_[i].bond) : 0];
        const peace::Treaty* t = c.truce(uint8_t(i));
        const bool ours = c.holdOf(uint8_t(i), g.nation) || (t && c.cabinets.power[g.nation] >= 0 && ((t->first | t->second).has(c.cabinets.power[g.nation])));
        rows.push_back({ours ? std::min(o, 1) : o, int(i)});    // a land we hold, and one that lives under our armistice: right below the wars
    }
    std::stable_sort(rows.begin(), rows.end(), [&](auto& a, auto& b) { return a.first != b.first ? a.first < b.first : c.nations[size_t(a.second)].start > c.nations[size_t(b.second)].start; });
    // Those with whom it has nothing stand below, and only when he wants to see them; those at its border always.
    std::set<int> beside;
    for (int q : c.ground->landCells) if (c.master(c.law[size_t(q)]) == who) for (int e : {0, 2, 4, 6}) if (const int o = c.ground->step(q, e); o >= 0 && c.law[size_t(o)] && c.law[size_t(o)] != who) beside.insert(c.law[size_t(o)]);
    for (size_t i = 1; i < c.nations.size(); ++i) if (c.keeper(uint8_t(i)) == who) beside.insert(int(i));       // and the lands that go with it
    const auto none = std::stable_partition(rows.begin(), rows.end(), [&](auto& a) { return a.first < 7 || beside.count(a.second) > 0 || a.second == g.nation || a.second == land_; });
    const int more = int(rows.end() - none);
    if (!landAll_) rows.erase(none, rows.end());
    if (!away.empty() || silent) rows.push_back({9, 0});
    for (auto [o, i] : away) rows.push_back({o, i});
    const int hidden = more + silent;
    if (hidden) rows.push_back({8, 0});
    rows.insert(rows.begin(), {-1, who});
    landRows_ = int(rows.size());
    // The answer first: who is with us, and who is not.
    int with = 0, against = 0, wary = 0;
    for (auto& [o, i] : rows) if (i && i != who && o != 8 && o != 9 && size_t(i) < ties_.size()) switch (ties_[size_t(i)].bond) { case Bond::War: case Bond::Hostile: ++against; break; case Bond::Allied: case Bond::Guaranteed: case Bond::Friendly: ++with; break; case Bond::Wary: ++wary; break; default: break; }
    const std::string us = who == g.nation ? "us" : "it";
    figures(p, {r.x0 + 5 * s, r.y0 + 40 * s, r.x1 - 5 * s, r.y0 + 81 * s}, {{std::to_string(with), "with " + us}, {std::to_string(against), "against " + us, against > with}, {std::to_string(wary), "wary of " + us}}, [] {}, "countries:sum", "");
    float y = r.y0 + 84 * s;
    const int room = std::max(1, int((r.y1 - 4 * s - y) / (22 * s) + 0.01f));
    countryTop_ = std::clamp(countryTop_, 0, std::max(0, int(rows.size()) - room));
    hots_.push_back({r, {}, [this](int d) { countryTop_ -= d * 3; }});
    if (int(rows.size()) > room) {                              // where in the list one is
        const float a = r.y0 + 86 * s, b = r.y1 - 6 * s, k = (b - a) / float(rows.size());
        p.t.box(r.x1 - 5 * s, a + k * float(countryTop_), r.x1 - 3 * s, a + k * float(countryTop_ + room), alpha(kInk, 0.35f));
    }
    rows.erase(rows.begin(), rows.begin() + countryTop_);
    for (auto [kind, i] : rows) {
        if (y + 22 * s > r.y1 - 3 * s) break;
        if (kind == 8) {
            const Rect row{r.x0 + 5 * s, y, r.x1 - 5 * s, y + 22 * s};
            if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
            p.sign(x + 17 * s, y + 15.5f * s, landAll_ ? "Show fewer" : say("%d other countries", hidden), 13, kFaint);
            hots_.push_back({row, [this] { landAll_ = !landAll_, countryTop_ = 0, sound::play(sound::Cue::Paper); }, [this](int d) { countryTop_ -= d * 3; }, "country:more"});
            continue;
        }
        if (kind == 9) {
            p.sign(x, y + 15.5f * s, "Beyond Europe", 12, kFaint), p.t.box(x, y + 22 * s - l, r.x1 - 12 * s, y + 22 * s, alpha(kInk, 0.5f));
            y += 22 * s;
            continue;
        }
        const Nation& n = c.nations[size_t(i)];
        const Rect row{r.x0 + 5 * s, y, r.x1 - 5 * s, y + 22 * s};
        if (i == land_) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash); else if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.07f));
        const Bond bond = size_t(i) < ties_.size() ? ties_[size_t(i)].bond : Bond::None;
        p.t.box(x, y + 6 * s, x + 10 * s, y + 16 * s, i == who ? kSelf : kBond[int(bond)]);
        if (i == who) p.t.frame(x, y + 6 * s, x + 10 * s, y + 16 * s, l, kInk);
        p.emblem(x + 25 * s, y + 11 * s, 7.5f * s, n.name);
        p.sign(x + 39 * s, y + 15.5f * s, n.name, 14), p.sign(r.x1 - 12 * s, y + 15.5f * s, i == who ? "" : c.affairs && c.holdOf(uint8_t(i), g.nation) ? std::string("held, ") + peace::mood(*c.holdOf(uint8_t(i), g.nation)) : n.fallen ? "beaten" : bond == Bond::None ? "" : words(bond), 12, kFaint, Right);
        hots_.push_back({row, [this, &g, i = i] { openLand(g, i == land_ ? 0 : i), landShow(g, land_); }, [this](int d) { countryTop_ -= d * 3; }, "country:" + n.name});
        y += 22 * s;
        p.t.box(x, y - l, r.x1 - 12 * s, y, alpha(kRule, 0.6f));
    }
}

// What others have answered him: a slip that leads to the page.
void Ui::landsHear(app::Game& g) {
    if (!g.war || !g.front) return;
    for (auto& h : heard(*g.war)) if (landHeard_.insert(h.id).second) {
        call(g, h.text + ".", h.why, {}, LandPage), wireLand_ = h.nation, landsAt_ = -1;
        if (h.nation == land_) deedSaid_.clear();
        news_.push_back({g.war->hour, h.text + ". " + h.why, h.yes ? 1 : 2, 2, false, {}, false, h.nation}), g.report("answer: " + h.text), sound::play(sound::Cue::Telephone);
    }
}

// The page of one country, at the place of the diary: what is known of it, and below what one can do; or one of those deeds, with its price and the likely answer.
void Ui::landSheet(Paint& p, app::Game& g) {
    if (!landOf(g) || landPage_.nation != land_) return;
    const CountryPage& page = landPage_;
    const float s = p.s, l = std::max(1.0f, s), w = 424 * s, x1 = p.v.w - kEdge * s, x0 = std::floor(x1 - w), top = (x0 < clockLeft(p) + (kClock + 6) * s ? 94 : 56) * s, x = x0 + 18 * s, e = x1 - 18 * s, col = x + 74 * s;
    const bool own = land_ == g.nation, one = deed_ >= 0 && deed_ < int(deeds_.size());
    struct Row { std::string head, text; int tone; float high; int deed = -1; std::string small; uint32_t ink = kInk; std::vector<std::string> lands = {}; std::string against = {}; };
    std::vector<Row> rows;
    const bool ready = page.divisions > 0 && (page.stands == "It has mobilised." || page.stands == "We have mobilised.");         // one word beside the numbers
    auto broad = [&](const std::string& t, float size) { return p.t.width(t, {size * s, 0, 0, 0.012f, Text::Sign}); };
    auto part = [&](const std::string& head, const std::string& text, int tone, bool& first) { bool lead = true; for (auto& t : p.lines(text, 13, e - col - 10 * s)) rows.push_back({first ? head : "", t, lead ? tone : 0, 16 * s}), first = lead = false; };
    if (one) {
        const Deed& d = deeds_[size_t(deed_)];
        bool first = true;
        if (d.asks) {
            part("Its answer", d.answer + ".", 0, first);
            for (auto& k : d.why) part("", k.text, k.tone, first);
            rows.back().high += 8 * s, first = true;
        }
        if (!d.price.empty()) part(d.asks ? "If yes" : "The price", d.price, 0, first), rows.back().high += 8 * s;
        if (!d.closed.empty()) first = true, part("Not now", d.closed, 0, first);
    } else {
        // What there is to say, and no more: a part that says there is nothing is left out, what stands in numbers above is not said again, and lands are flags.
        // How it stands to us and the war it is in come first, then the record and what we can do, so that they lie on the first page; what is told beside that comes behind them.
        auto near = [](const std::string& head) { return head == "Attitude" || head == "At war" || head == "The war" || head == "Occupied"; };       // whose land lies under foreign troops, and what they do there, never lies below the fold
        auto parts = [&](bool first_) { for (auto& q : page.parts) {
            if ((own ? first_ : near(q.head) == first_) == false) continue;
            if (!own && std::all_of(q.lines.begin(), q.lines.end(), [](auto& t) { return t.none; })) continue;
            const size_t before = rows.size();
            bool first = true;
            for (auto& line : q.lines) {
                if (q.head == "Army" && page.divisions > 0) { if (!page.stands.empty() && !ready) part(q.head, page.stands, 0, first); continue; }
                if (line.lands.empty()) { part(q.head, line.text, line.tone, first); continue; }
                const float from = broad(line.lead, 13) + 8 * s, tail = line.against.empty() ? 0 : broad("against", 13) + 34 * s;
                const size_t fit = size_t(std::max(1.0f, (e - col - 10 * s - from - tail) / (21 * s)));
                for (size_t i = 0; i < line.lands.size(); i += fit) {
                    const size_t to = std::min(line.lands.size(), i + fit);
                    rows.push_back({first ? q.head : "", i ? "" : line.lead, 0, 21 * s, -5, line.lands.size() > fit ? "flags" : "", kInk, {line.lands.begin() + long(i), line.lands.begin() + long(to)}, to == line.lands.size() ? line.against : ""}), first = false;
                }
            }
            if (rows.size() > before) rows.back().high += 8 * s;
        } };
        parts(true);
        if (landLines_) rows.push_back({"", say(g.war->beyondOf(uint8_t(land_)) ? "The record of what was done there and by it: %d entr%s" : "The record of what was done there: %d entr%s", landLines_, landLines_ == 1 ? "y" : "ies"), 0, 27 * s, -4});
        if (!deeds_.empty()) rows.push_back({"What we can do", "", 0, 24 * s, -2});
        // What it would agree to stands first, and what it is sure to refuse last; the groups below.
        auto word = [](const Deed& d) -> std::string { return d.paper ? "answer" : !d.closed.empty() ? "asked" : !d.asks ? "" : d.answer.find("either way") != std::string::npos ? "open" : d.answer == "It will come" ? "yes" : d.answer.ends_with("yes") ? d.answer.starts_with("Prob") ? "likely yes" : "yes" : d.answer.starts_with("Prob") ? "likely no" : "no"; };
        auto rank = [&](const Deed& d) { const std::string t = word(d); return !d.group.empty() ? 9 : t == "answer" ? 0 : t == "yes" || t == "likely yes" ? 1 : t.empty() ? 2 : t == "open" ? 3 : t == "asked" ? 4 : t == "likely no" ? 5 : 6; };
        std::vector<size_t> order(deeds_.size());
        for (size_t i = 0; i < order.size(); ++i) order[i] = i;
        std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return rank(deeds_[a]) < rank(deeds_[b]); });
        for (size_t at = 0; at < order.size(); ++at) {
            const size_t i = order[at];
            const Deed& d = deeds_[i];
            if (!d.group.empty() && (!at || deeds_[order[at - 1]].group != d.group)) rows.push_back({d.group, "", 0, 21 * s, -3, deedGroup_ == d.group ? "fold" : std::to_string(std::count_if(deeds_.begin(), deeds_.end(), [&](auto& o) { return o.group == d.group; })), kInk});
            if (!d.group.empty() && deedGroup_ != d.group) continue;
            rows.push_back({"", d.title, 0, 21 * s, int(i), word(d), word(d).ends_with("no") || word(d) == "asked" ? mix(kInk, kFaint, 0.6f) : kBlue});
        }
        if (!own) {
            if (!rows.empty()) rows.back().high += 6 * s;
            const size_t before = rows.size();
            rows.push_back({"What is known of it", "", 0, 24 * s, -2}), parts(false);
            if (rows.size() == before + 1) rows.pop_back();
        }
        if (!rows.empty() && (rows.back().deed == -1 || rows.back().deed == -5)) rows.back().high -= 8 * s;
    }
    // In one sentence how we stand, unless the reasons stand below.
    const bool told = own || std::any_of(page.parts.begin(), page.parts.end(), [](auto& q) { return q.head == "Attitude" && std::any_of(q.lines.begin(), q.lines.end(), [](auto& t) { return t.tone != 0; }); });
    const auto tie = one ? p.lines(deeds_[size_t(deed_)].title, 14.5f, e - x) : !deedSaid_.empty() ? p.lines(deedSaid_, 13, e - x) : told || page.tie.why.empty() ? std::vector<std::string>{} : p.lines(page.tie.why + ".", 13, e - x);
    std::vector<Figure> army;
    if (!one && page.divisions > 0) {
        army.push_back({page.smaller ? say("%d + %d", page.divisions, page.smaller) : std::to_string(page.divisions), page.smaller ? "divisions, others" : own || page.found < 0 ? "divisions" : "divisions, we reckon"});
        if (page.found >= 0) army.push_back({page.found ? std::to_string(page.found) : "None", "of them found"});
        else if (page.men >= 1000) army.push_back({thousands(page.men / 1000 * 1000), "men"});
        if (ready) army.push_back({"Yes", "mobilised"});
    }
    const auto who = page.leader.empty() || one ? std::vector<std::string>{} : p.lines(page.leader, 12, e - x);
    const float head = (46 + 15 * float(who.size()) + 17 * float(tie.size()) + (army.empty() ? 0 : 47)) * s, foot = 46 * s;
    float body = 0;
    for (auto& r : rows) body += r.high;
    const float h = std::min(p.v.h - 62 * s - top, head + body + foot + 10 * s), bottom = top + h - foot;
    const Laid laid = lay(p, 32);
    p.sheet({x0, top, x1, top + h}, 32);
    hots_.push_back({{x0, top, x1, top + h}, {}, [this](int d) { landTop_ -= d * 2; }, "land:page"});
    p.emblem(x + 13 * s, top + 21 * s, 13 * s, page.name), p.title(x + 34 * s, top + 29 * s, page.name, 25, kInk, e - x - 130 * s);
    if (!own) {
        const float a = p.sign(e, top + 28 * s, landShort_.empty() ? words(page.tie.bond) : landShort_, 17, kInk, Right);
        p.t.box(e - a - 20 * s, top + 15.5f * s, e - a - 7 * s, top + 28.5f * s, kBond[int(page.tie.bond)]);
    }
    float y = top + 44 * s;
    for (auto& t : who) p.sign(x, y, t, 12, kFaint), y += 15 * s;
    y += 2 * s;
    for (auto& t : tie) p.sign(x, y, t, one ? 14.5f : 13, one ? kInk : kBlue), y += 17 * s;
    y -= 8 * s, p.t.box(x, y, e, y + l, alpha(kInk, 0.6f)), y += 8 * s;
    if (!army.empty()) figures(p, {x - 7 * s, y - 4 * s, e + 7 * s, y + 38 * s}, army, [] {}, "land:army", ""), y += 47 * s;
    int last = int(rows.size());
    for (float f = 0; last > 0 && (f += rows[size_t(last) - 1].high) <= bottom - y + 1;) --last;
    landTop_ = std::clamp(landTop_, 0, last);
    for (size_t i = size_t(landTop_); i < rows.size() && y + rows[i].high <= bottom + 9 * s; y += rows[i].high, ++i) {
        const Row& r = rows[i];
        if (r.deed == -3) {                                     // a group of deeds, folded
            const Rect row{x - 6 * s, y, e + 6 * s, y + 20 * s};
            if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
            p.sign(x, y + 14.5f * s, r.head, 13, kBlue), p.sign(e, y + 14 * s, r.small, 12, kFaint, Right);
            hots_.push_back({row, [this, g_ = r.head, i_ = i] { deedGroup_ = deedGroup_ == g_ ? "" : g_, landTop_ = deedGroup_.empty() ? landTop_ : int(i_), sound::play(sound::Cue::Paper); }, [this](int d) { landTop_ -= d * 2; }, "land:group:" + r.head});
            continue;
        }
        if (r.deed == -2) { p.sign(x, y + 13 * s, r.head, 12, kFaint), p.t.box(x, y + 17 * s, e, y + 17 * s + l, kRule); continue; }
        if (r.deed == -4) {
            const Rect row{x - 6 * s, y, e + 6 * s, y + 20 * s};
            if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
            p.sign(x, y + 14.5f * s, r.text, 13, kRed);
            hots_.push_back({row, [this, &g] { landRecord(g); }, [this](int d) { landTop_ -= d * 2; }, "land:record"});
            continue;
        }
        if (r.deed == -5) {                                     // lands as their flags; the name beside it while there is room, else at the pointer
            if (!r.head.empty()) p.sign(x, y + 14 * s, r.head, 12, kFaint);
            float at = col + 10 * s;
            if (!r.text.empty()) at += p.sign(at, y + 14 * s, r.text, 13) + 8 * s;
            const float tail = r.against.empty() ? 0 : broad("against", 13) + 29 * s + broad(r.against, 13);
            float names = 0;
            for (auto& name : r.lands) names += 29 * s + broad(name, 13);
            const bool named = r.small.empty() && at + names + tail <= e;          // over two lines the flags alone
            auto flag = [&](const std::string& name, bool word) {
                p.emblem(at + 8 * s, y + 9.5f * s, 7.5f * s, name);
                if (over({at - 2 * s, y - s, at + 18 * s, y + 20 * s})) hint_ = name;
                at += 21 * s;
                if (word) at += p.sign(at, y + 14 * s, name, 13) + 8 * s;
            };
            for (auto& name : r.lands) flag(name, named);
            if (!r.against.empty()) at += p.sign(at, y + 14 * s, "against", 13) + 8 * s, flag(r.against, at + 29 * s + broad(r.against, 13) <= e + 8 * s);
            continue;
        }
        if (r.deed >= 0) {
            const Rect row{x - 6 * s, y, e + 6 * s, y + 20 * s};
            if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
            std::string t = r.text;
            const float a = r.small.empty() ? 0 : p.sign(e, y + 14 * s, r.small, 12.5f, r.small.ends_with("yes") || r.small == "answer" ? kBlue : kFaint, Right) + 12 * s;
            while (t.size() > 8 && p.t.width(t, {13 * s, 0, 0, 0.012f, Text::Sign}) > e - x - a) chop(t);
            p.sign(x, y + 14.5f * s, t, 13, r.ink);
            hots_.push_back({row, [this, &g, k = r.deed] {
                if (const std::string& id = deeds_[size_t(k)].id; id.starts_with("send:") || id.starts_with("more:")) abroadOpen(g, uint8_t(std::atoi(id.c_str() + 5)));
                else if (deeds_[size_t(k)].could) couldOpen_ = true, couldDay_ = -1, couldTop_ = couldRead_ = 0, couldAt_ = 0, couldWant_ = deeds_[size_t(k)].id;
                else if (deeds_[size_t(k)].paper) open_ = deeds_[size_t(k)].id, choice_ = -1, readTop_ = 0;
                else deed_ = k, landTop_ = 0;
                deedSaid_.clear(), sound::play(sound::Cue::Paper);
            }, [this](int d) { landTop_ -= d * 2; }, deeds_[size_t(r.deed)].paper ? "land:paper" : "land:" + deeds_[size_t(r.deed)].id});
            continue;
        }
        if (!r.head.empty()) p.sign(x, y + 13 * s, r.head, 12, kFaint);
        if (r.tone) p.t.box(col, y + 5 * s, col + 4 * s, y + 12 * s, r.tone > 0 ? kBlue : kRed);
        p.sign(col + 10 * s, y + 13 * s, r.text, 13);
    }
    if (landTop_ < last) p.sign((x + e) / 2 + 12 * s, bottom + 28 * s, "more below", 12, kFaint, Centre);
    const float by = top + h - 34 * s;
    if (one) {
        const Deed& d = deeds_[size_t(deed_)];
        button(p, {x, by, x + 110 * s, by + 24 * s}, d.asks ? "Ask" : "Do it", 0, false, !d.closed.empty() ? std::function<void()>{} : [this, &g, id = d.id, title = d.title, asks = d.asks] {
            std::string why;
            const bool ok = undertake(*g.war, uint8_t(land_), id, &why);
            deedSaid_ = !ok ? why : id == "talks" || id == "terms" ? std::string("The delegates sit down.") : id.starts_with("ask:") || id.starts_with("buy:") ? std::string("It says yes.") : asks ? "We have asked. The answer comes within a few days." : "Done: " + title + ".";
            if (ok) did("deed");
            g.report((ok ? "deed " : "no deed ") + id), deed_ = -1, landsAt_ = -1, landTop_ = 0, sound::play(ok ? sound::Cue::Stamp : sound::Cue::Slide);
        }, kRed, "land:do");
        button(p, {e - 90 * s, by, e, by + 24 * s}, "Back", 0, false, [this] { deed_ = -1, landTop_ = 0, sound::play(sound::Cue::Slide); }, kInk, "land:back");
        return;
    }
    if (!own && page.power >= 0 && !g.war->enemies(g.nation, uint8_t(land_)) && !g.war->friends(g.nation, uint8_t(land_)) && !g.war->nations[size_t(land_)].fallen)
        button(p, {x, by, x + 110 * s, by + 24 * s}, "Declare war", 0, false, !decides() ? std::function<void()>{} : [this] { attack_ = land_; }, kRed, "land:war");
    button(p, {e - 90 * s, by, e, by + 24 * s}, "Close", 0, false, [this] { land_ = 0, landsAt_ = -1, sound::play(sound::Cue::Slide); }, kInk, "land:away");
}
}  // namespace ui
