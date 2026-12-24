// The peace table: who sits there and with what he would sign, the map with every land that changes hands, and the treaty as one sheet of few lines. While the player moves an article the others'
// lines change with it. What an article is worth to whom is src/peace, what is carried out src/campaign/treaty.cpp. docs/peace.md
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>

namespace ui {
using namespace campaign;
using peace::Article;
using peace::Answer;
namespace {
constexpr float kEdge = 8, kListWide = 316, kSheetWide = 392;
constexpr uint32_t kSides[2] = {rgb(0x6fa3dc), rgb(0xd98a62)}, kQuiet = rgb(0xc2baa6);              // of the chair, against it, and nobody's
std::string big(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32); return s; }
}  // namespace

int Ui::ourPower(const app::Game& g) const { return g.war && g.war->cabinets && g.nation ? g.war->cabinets.power[g.nation] : -1; }

// They have sat down, or something was said: the page is laid from the war's own table.
void Ui::seatTell(app::Game& g) {
    if (!g.war || !g.front) return;
    Campaign& c = *g.war;
    // For pictures and scripts: WW2_TABLE=France:Germany:45 sits them down in the second hour, the first having lost so many in a hundred of its army and its capital.
    static bool tried = false;
    if (static const char* const e = std::getenv("WW2_TABLE"); g.trace && !tried && e) {
        if (c.hour % 24 < 6) return;                           // in the morning, once the two are at war
        std::string w = e;
        const size_t a = w.find(':'), b = w.find(':', a + 1);
        auto id = [&](const std::string& n) { for (size_t i = 1; i < c.nations.size(); ++i) if (c.nations[i].name == n) return uint8_t(i); return uint8_t(0); };
        const uint8_t loser = id(w.substr(0, a)), victor = id(w.substr(a + 1, b - a - 1));
        const int lost = b == std::string::npos ? 45 : std::atoi(w.c_str() + b + 1);
        if (loser && victor && c.enemies(loser, victor)) {
            tried = true;
            Nation& n = c.nations[loser];
            n.prisoners += int(int64_t(n.start) * lost / 200), n.dead += int(int64_t(n.start) * lost / 200);
            if (const int seat = c.seat(loser); seat >= 0) for (int q : c.ground->landCells) if (c.law[size_t(q)] == loser && c.ground->metres(q, seat) < 160e3) c.owner[size_t(q)] = victor;
            ++c.version, c.openTable(loser, victor);
        }
    }
    const peace::Table& t = c.affairs.table;
    if (t.state != peace::Table::Open) { if (seat_.id) seat_ = {}, g.lands.clear(); return; }
    if (seat_.id == t.id && !seat_.open && !seat_.aside && !modal()) seat_.open = true, g.paused = true, seatLands(g), sound::play(sound::Cue::Paper);          // by the slip, back to it
    if (seat_.id != t.id) {
        if (modal() && !seat_.open) return;                     // he reads something else first
        seat_ = {}, seat_.id = t.id, seat_.open = true, seat_.round = -1;
        g.paused = true, sound::play(sound::Cue::Paper);
        seatLands(g);
        g.report("the table: " + std::to_string(t.view.parties.size()) + " sit down, " + (t.view.armistice ? "an armistice" : "a peace"));
    }
    if (seat_.round != t.round) {                               // a new paper lies there, or the first of ours
        seat_.round = t.round, seat_.t = t, seat_.t.data = c.affairs.data.get(), seat_.t.words = &c.cabinets.states;
        const int me = ourPower(g);
        seat_.ours = t.round ? t.draft : seat_.t.first(me);
        seat_.laid = seat_.ours;
        for (auto& p : t.view.parties) if (p.side != seat_.t.side(me) && (seat_.about < 0 || p.before > seat_.t.party(seat_.about)->before)) seat_.about = p.power;
        if (seat_.t.side(t.chair) != seat_.t.side(me)) seat_.about = me;
        seatThink(g);
    }
}
void Ui::seatThink(const app::Game& g) {                        // how each would answer to the draft in his hand
    seat_.answers.clear();
    for (auto& p : seat_.t.view.parties) seat_.answers.push_back(seat_.t.reply(p.power, seat_.ours));
    // Troops that stay: drawn as the lines would run.
    seat_.zone.clear(), seat_.zoneOf = 0;
    const Campaign& c = *g.war;
    for (auto& a : seat_.ours) if (a.kind == Article::Stay) {
        const auto* chair = seat_.t.party(seat_.t.chair);
        const uint8_t n = c.cabinets.nation[size_t(a.by)];
        seat_.zone = c.zoneOf(n, a.size, chair && chair->rival >= 0 ? c.cabinets.nation[size_t(chair->rival)] : uint8_t(0)), seat_.zoneOf = c.cabinets.nation[size_t(a.to)];
        break;
    }
}
void Ui::seatChange(app::Game& g, const Article& a, bool gone) {
    if (gone) peace::Table::strike(seat_.ours, a); else peace::Table::put(seat_.ours, a);
    seatThink(g), sound::play(sound::Cue::Pencil);
}
// The outline of each land, once: from the squares of the war, with the corners cut.
void Ui::seatLands(const app::Game& g) {
    const Campaign& c = *g.war;
    const Ground& n = *c.ground;
    seat_.plots.clear();
    double x0 = 1e18, y0 = 1e18, x1 = -1e18, y1 = -1e18;
    for (auto& k : c.affairs.table.view.pieces) {
        const uint8_t area = c.areaOf(k.land);
        if (!area) continue;
        Plot q;
        q.land = k.land;
        double sx = 0, sy = 0;
        for (int o : n.landCells) if (n.area[size_t(o)] == area) q.cells.push_back(o), sx += n.mapX(o), sy += n.mapY(o);
        if (q.cells.empty()) continue;
        sx /= double(q.cells.size()), sy /= double(q.cells.size());
        double near = 1e18;
        for (int o : q.cells) if (const double m = std::hypot(n.mapX(o) - sx, n.mapY(o) - sy); m < near) near = m, q.mid = {n.mapX(o), n.mapY(o)};
        const std::set<int> in(q.cells.begin(), q.cells.end());
        // Edges between a square inside and one outside, joined end to end.
        std::multimap<std::pair<int, int>, std::pair<int, int>> next;
        for (int o : q.cells) {
            const int x = n.x(o), y = n.y(o);
            auto out = [&](int dx, int dy) { const int a = x + dx, b = y + dy; return a < 0 || b < 0 || a >= n.w || b >= n.h || !in.count(b * n.w + a); };
            if (out(0, -1)) next.insert({{x, y}, {x + 1, y}});
            if (out(1, 0)) next.insert({{x + 1, y}, {x + 1, y + 1}});
            if (out(0, 1)) next.insert({{x + 1, y + 1}, {x, y + 1}});
            if (out(-1, 0)) next.insert({{x, y + 1}, {x, y}});
        }
        while (!next.empty()) {
            auto it = next.begin();
            const auto first = it->first;
            std::vector<Spot> ring;
            for (auto at = first; it != next.end(); it = next.find(at)) { ring.push_back({n.x0 + double(at.first) * kCell, n.y0 + double(at.second) * kCell}), at = it->second, next.erase(it); }
            if (ring.size() < 6) continue;
            for (int pass = 0; pass < 2; ++pass) { std::vector<Spot> s; for (size_t i = 0; i < ring.size(); ++i) { const Spot &a = ring[i], &b = ring[(i + 1) % ring.size()]; s.push_back({a.x * 0.75 + b.x * 0.25, a.y * 0.75 + b.y * 0.25}), s.push_back({a.x * 0.25 + b.x * 0.75, a.y * 0.25 + b.y * 0.75}); } ring = std::move(s); }
            q.rings.push_back(std::move(ring));
        }
        for (int o : q.cells) x0 = std::min(x0, n.mapX(o)), x1 = std::max(x1, n.mapX(o)), y0 = std::min(y0, n.mapY(o)), y1 = std::max(y1, n.mapY(o));
        seat_.plots.push_back(std::move(q));
    }
    // Look at those who beat and are beaten, not at all of the Soviet Union or the colonies.
    double wx = 0, wy = 0, w = 0, reach = 0;
    std::vector<Spot> seats;                                    // of the beaten: what lies far beyond the sea does not count
    for (auto& q : c.affairs.table.view.parties) if (q.side == 1) if (const int k = c.seat(c.cabinets.nation[size_t(q.power)]); k >= 0) seats.push_back({n.mapX(k), n.mapY(k)});
    auto close = [&](double x, double y) { return seats.empty() || std::any_of(seats.begin(), seats.end(), [&](auto& o) { return std::hypot(o.x - x, o.y - y) < 900e3; }); };
    for (auto& k : c.affairs.table.view.pieces) for (auto& q : seat_.plots) if (q.land == k.land && k.owner >= 0 && c.affairs.table.side(k.owner) == 1 && c.affairs.data->lands[size_t(k.land)].of < 0) for (int o : q.cells) if (close(n.mapX(o), n.mapY(o))) wx += n.mapX(o), wy += n.mapY(o), ++w;
    if (w > 0) {
        for (auto& k : c.affairs.table.view.pieces) for (auto& q : seat_.plots) if (q.land == k.land && k.owner >= 0 && c.affairs.table.side(k.owner) == 1 && c.affairs.data->lands[size_t(k.land)].of < 0) for (size_t i = 0; i < q.cells.size(); i += 7) if (close(n.mapX(q.cells[i]), n.mapY(q.cells[i]))) reach = std::max(reach, std::hypot(n.mapX(q.cells[i]) - wx / w, n.mapY(q.cells[i]) - wy / w));
        const_cast<app::Game&>(g).lookAt(wx / w, wy / w, std::clamp(reach * 3.4, 1.2e6, 4.6e6));
    }
}

// Colours of the picture: the two sides, and whoever has nothing to do with it.
void Ui::seatColours(app::Game& g) {
    const Campaign& c = *g.war;
    g.lands.assign(c.nations.size(), kQuiet);
    const int chair = seat_.t.side(seat_.t.chair);
    for (size_t i = 1; i < c.nations.size(); ++i) if (const int s = seat_.t.side(c.powerOf(uint8_t(i))); s >= 0) g.lands[i] = kSides[s == chair ? 0 : 1];
}

// On the map: hatched whatever goes to somebody else, with its new owner's name; dotted where no soldiers stand; and the line of an armistice.
void Ui::seatMap(Paint& p, app::Game& g, Rect map) {
    const Campaign& c = *g.war;
    const Ground& n = *c.ground;
    const float s = p.s;
    const peace::Table& t = seat_.t;
    auto hue = [&](int power) { for (auto& k : g.world->countries) if (power >= 0 && k.id == c.cabinets.nation[size_t(power)]) return rgb(uint32_t(k.r) << 16 | uint32_t(k.g) << 8 | k.b); return kInk; };
    const double px = p.metresPerPixel();
    const int step = std::max(1, int(std::lround(8.0 * s * px / kCell)));      // squares between two strokes
    auto hatch = [&](const std::vector<uint8_t>* mask, const std::vector<int>* cells, uint32_t ink, float wide, int every) {
        // Runs of squares along the diagonals; one line for each.
        std::map<int, std::vector<int>> runs;
        auto add = [&](int o) { const int k = n.x(o) + n.y(o); if (k % every == 0) runs[k].push_back(n.x(o)); };
        if (cells) for (int o : *cells) add(o); else for (int o : n.landCells) if ((*mask)[size_t(o)]) add(o);
        for (auto& [k, xs] : runs) {
            std::sort(xs.begin(), xs.end());
            for (size_t i = 0; i < xs.size();) {
                size_t j = i;
                while (j + 1 < xs.size() && xs[j + 1] == xs[j] + 1) ++j;
                const Pixel a = p.at({n.x0 + xs[i] * kCell, n.y0 + (k - xs[i] + 1) * kCell}), b = p.at({n.x0 + (xs[j] + 1) * kCell, n.y0 + (k - xs[j]) * kCell});
                if (a.ok && b.ok) p.t.line(a.x, a.y, b.x, b.y, wide, ink);
                i = j + 1;
            }
        }
    };
    if (!seat_.zone.empty()) hatch(&seat_.zone, nullptr, alpha(kRed, 0.42f), 1.2f * s, step);
    seat_.over = -1;
    Spot at;
    int under = -1;
    if (inside_ && map.has(mx_, my_) && !(hot(mx_, my_) && hot(mx_, my_)->name != "table:map") && p.v.pick(mx_, my_, at.x, at.y)) if (const int o = n.cellAt(at.x, at.y); o >= 0 && n.land[size_t(o)]) under = c.affairs.land.size() > n.area[size_t(o)] ? c.affairs.land[n.area[size_t(o)]] : -1;
    struct Tag { Spot at; std::string text; uint32_t ink; bool own; };
    std::vector<Tag> tags;
    struct Whole { double x = 0, y = 0; int many = 0; };
    std::map<int, Whole> wholes;                                // [power]: countries that are free again, or somebody's as a whole
    for (auto& q : seat_.plots) {
        const peace::Piece* k = t.piece(q.land);
        if (!k) continue;
        const int to = t.goes(*k, seat_.ours);
        const bool goes = to >= 0 && (to != k->owner) && !t.view.armistice, freed = goes && to == k->was;
        const bool empty = std::any_of(seat_.ours.begin(), seat_.ours.end(), [&](auto& a) { return a.kind == Article::Empty && a.land == q.land; });
        const bool hover = q.land == under && !t.view.armistice;
        if (hover) seat_.over = q.land;
        const bool picked = seat_.land == q.land;
        if (goes) hatch(nullptr, &q.cells, alpha(hue(to), 0.95f), 2.4f * s, step);
        if (empty) hatch(nullptr, &q.cells, alpha(kInk, 0.55f), 1.0f * s, step * 2);
        if (goes || empty || hover || picked) for (auto& ring : q.rings) {
            Pixel last = p.at(ring.back());
            for (auto& o : ring) { const Pixel x = p.at(o); if (x.ok && last.ok) p.t.line(last.x, last.y, x.x, x.y, (picked ? 2.6f : hover ? 2.0f : 1.4f) * s, picked || hover ? kInk : alpha(goes ? hue(to) : kInk, 0.9f)); last = x; }
        }
        const bool whole = goes && std::any_of(seat_.ours.begin(), seat_.ours.end(), [&](auto& a) { return a.kind == Article::Give && a.land < 0 && a.by == k->was && a.to == to; });
        if (whole) { auto& c_ = wholes[to]; for (int o : q.cells) c_.x += n.mapX(o), c_.y += n.mapY(o), ++c_.many; }           // a whole country: one name for all of it
        else if (goes) { const auto& n_ = c.affairs.data->lands[size_t(q.land)]; const std::string name = big(n_.say); tags.push_back({q.mid, freed && (t.view.gone >> to & 1) && t.words->the(to) == n_.say ? name + " free again" : name + (freed ? " back to " : " to ") + t.words->us(to), kInk, true}); }
        else if (empty) tags.push_back({q.mid, "No soldiers", kInk, false});
    }
    for (auto& [to, w] : wholes) tags.push_back({{w.x / w.many, w.y / w.many}, big(t.words->the(to)) + " free again", kInk, true});
    std::vector<Rect> laid;
    for (auto& a : tags) {
        const Pixel q = p.at(a.at);
        if (!q.ok || !map.has(q.x, q.y)) continue;
        const float w = p.t.width(a.text, {12.5f * s, 0, 0, 0.012f, Text::Sign}) + 12 * s, h = 18 * s;
        Rect r{std::floor(std::clamp(q.x - w / 2, map.x0 + 4 * s, std::max(map.x0 + 4 * s, map.x1 - w - 4 * s))), std::floor(q.y - h / 2), 0, 0};
        r.x1 = r.x0 + w, r.y1 = r.y0 + h;
        for (int k = 0; k < 12 && std::any_of(laid.begin(), laid.end(), [&](auto& o) { return o.x0 < r.x1 && r.x0 < o.x1 && o.y0 < r.y1 && r.y0 < o.y1; }); ++k) r.y0 += 19 * s, r.y1 += 19 * s;
        laid.push_back(r);
        p.t.paper(r.x0, r.y0, r.x1, r.y1, kPaper, 5 * s, s, r.x0), p.sign(r.x0 + 6 * s, r.y0 + 13.5f * s, a.text, 12.5f, a.ink);
    }
}

// Those who sit there. One short word for how each stands to the paper in his hand, and two lines: what he wants most and will not bear, and with what he would sign.
void Ui::seatList(Paint& p, app::Game& g, Rect r) {
    const float s = p.s, l = std::max(1.0f, s), x = r.x0 + 14 * s, e = r.x1 - 14 * s;
    const Campaign& c = *g.war;
    const peace::Table& t = seat_.t;
    const int me = ourPower(g), mine = t.side(me);
    const Laid laid = lay(p, 41);
    p.sheet(r, 41);
    hots_.push_back({r, {}, [this](int d) { seat_.top = std::max(0, seat_.top - d); }, "table:list"});
    p.title(x, r.y0 + 29 * s, t.view.armistice ? "The armistice" : "The peace table", 22, kInk, e - x);
    p.sign(x, r.y0 + 46 * s, dateOf(c.hour / 24) + ". " + (t.round ? "Exchange " + std::to_string(t.round) + " of " + std::to_string(peace::Table::kRounds) + "." : "Nothing lies on the table yet."), 12.5f, kFaint);
    float y = r.y0 + 58 * s;
    if (seat_.who >= 0 && t.party(seat_.who)) {                 // one of them, whole
        const Answer& a = *std::find_if(seat_.answers.begin(), seat_.answers.end(), [&](auto& q) { return q.power == seat_.who; });
        const std::string name = c.nations[c.cabinets.nation[size_t(seat_.who)]].name;
        p.t.box(x, y, e, y + l, alpha(kInk, 0.6f)), y += 10 * s;
        p.emblem(x + 11 * s, y + 9 * s, 10 * s, name), p.sign(x + 28 * s, y + 14 * s, name, 16), y += 28 * s;
        auto lines = [&](const char* head, const std::string& text) {
            if (text.empty()) return;
            p.sign(x, y + 11 * s, head, 12, kFaint);
            for (auto& q : p.lines(text, 13, e - x - 74 * s)) p.sign(x + 74 * s, y + 11 * s, q, 13), y += 16 * s;
            y += 5 * s;
        };
        lines("Wants", t.most(seat_.who).starts_with("Wants ") ? big(t.most(seat_.who).substr(6)) + "." : t.most(seat_.who) + ".");
        lines("Not", t.never(seat_.who).starts_with("Will not bear ") ? big(t.never(seat_.who).substr(14)) + "." : t.never(seat_.who));
        lines("Holds", t.holds(seat_.who)), lines("Threatens", t.threatens(seat_.who)), lines("Tired of", t.tired(seat_.who));
        std::string because;
        const int need = t.needs(seat_.who, &because);
        y += 4 * s, p.sign(x, y + 11 * s, seat_.who == me ? "What this treaty is to us" : "What this treaty is to it", 12, kFaint), y += 16 * s, p.t.box(x, y, e, y + l, kRule), y += 6 * s;
        const float mid = x + 46 * s;
        int most = 60;
        for (auto& k : a.terms) most = std::max(most, std::abs(k.weight));
        for (auto& k : a.terms) {
            const auto w = p.lines(k.text, 12.5f, e - mid - 40 * s);
            if (y + 15 * s * float(w.size()) > r.y1 - 74 * s) break;
            const float b = 40 * s * float(std::abs(k.weight)) / float(most);
            if (k.weight < 0) p.t.box(mid - b, y + 5 * s, mid, y + 12 * s, kRed); else p.t.box(mid, y + 5 * s, mid + b, y + 12 * s, kBlue);
            p.t.box(mid - l / 2, y + 2 * s, mid + l / 2, y + 15 * s, alpha(kInk, 0.5f));
            for (auto& q : w) p.sign(mid + 46 * s, y + 12 * s, q, 12.5f), y += 15 * s;
            y += 2 * s;
        }
        y = std::max(y + 6 * s, r.y1 - 66 * s);
        const int sum = a.sum;
        for (auto& q : p.lines((sum >= need ? "That is enough for " : "That is too little for ") + std::string(seat_.who == me ? "us" : "it") + ". " + because + ".", 13, e - x)) p.sign(x, y, q, 13, sum >= need ? kBlue : kRed), y += 16 * s;
        button(p, {e - 80 * s, r.y1 - 33 * s, e, r.y1 - 10 * s}, "Back", 0, false, [this] { seat_.who = -1, sound::play(sound::Cue::Slide); }, kInk, "table:all");
        return;
    }
    std::vector<const peace::Party*> rows;
    for (int side : {mine, 1 - mine}) { std::vector<const peace::Party*> l_; for (auto& q : t.view.parties) if (q.side == side && q.with < 0) l_.push_back(&q); std::stable_sort(l_.begin(), l_.end(), [&](auto* a, auto* b) { return (a->power == me) != (b->power == me) ? a->power == me : a->before > b->before; }); rows.insert(rows.end(), l_.begin(), l_.end()); }
    seat_.top = std::clamp(seat_.top, 0, std::max(0, int(rows.size()) - 1));
    int side = -1;
    for (size_t i = size_t(seat_.top); i < rows.size(); ++i) {
        const peace::Party& q = *rows[i];
        const Answer* a = nullptr;
        for (auto& o : seat_.answers) if (o.power == q.power) a = &o;
        const bool gone = t.away >> q.power & 1;
        std::string name = c.nations[c.cabinets.nation[size_t(q.power)]].name, both = name;
        for (auto& o : t.view.parties) if (o.with == q.power) both += " and " + c.nations[c.cabinets.nation[size_t(o.power)]].name;       // one state, one voice
        const std::string wants = t.most(q.power) + ".", never = t.never(q.power);
        const auto one = p.lines(q.exile && !t.view.armistice ? wants : wants + (never.empty() ? "" : " " + never + "."), 12, e - x - 28 * s);
        const auto two = p.lines(gone ? "It has left the table." : a ? t.signsIf(*a) + (a->says == Answer::Refuses || a->says == Answer::Asks ? a->why.empty() ? "." : ". " + a->why + "." : ".") : "", 13, e - x - 28 * s);
        const bool can_ = a && !gone && a->says == Answer::Asks && q.power != me && t.round < peace::Table::kRounds;      // then "Grant it" stands at the end of it, or below where it finds no room
        const bool under_ = can_ && !two.empty() && p.t.width(two.back(), {13 * s, 0, 0, 0.012f, Text::Sign}) > e - x - (28 + 64) * s;
        const float high = (26 + 14 * float(one.size()) + 16 * float(two.size() + under_) + 8) * s;
        if (side != q.side) {
            if (y + high + 20 * s > r.y1 - 8 * s) break;
            side = q.side, p.sign(x, y + 13 * s, q.side == mine ? "With us" : "Across the table", 12, kFaint), y += 18 * s;
        }
        if (y + high > r.y1 - 6 * s) { p.sign((x + e) / 2, r.y1 - 9 * s, "more below", 12, kFaint, Centre); break; }
        const Rect row{r.x0 + 5 * s, y, r.x1 - 5 * s, y + high};
        p.t.box(x, y, e, y + l, kRule);
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.06f));
        hots_.push_back({row, [this, k = q.power] { seat_.who = k, sound::play(sound::Cue::Paper); }, [this](int d) { seat_.top = std::max(0, seat_.top - d); }, "table:who:" + name});
        p.emblem(x + 9 * s, y + 14 * s, 8.5f * s, name, gone ? 0.4f : 1), p.sign(x + 24 * s, y + 19 * s, both, 15, gone ? kFaint : kInk);
        if (a && !gone) {
            static const char* const says[] = {"", "signs", "asks", "refuses"};
            const uint32_t ink = a->says == Answer::Signs ? kBlue : a->says == Answer::Asks ? kAmber : kRed;
            const std::string w = says[int(a->says)];
            const float wide = p.t.width(w, {12.5f * s, 0, 0, 0.012f, Text::Sign}) + 14 * s;
            p.t.box(e - wide, y + 6 * s, e, y + 22 * s, ink), p.sign(e - wide / 2, y + 18 * s, w, 12.5f, kPaper, Centre);
            // How far it is from what he needs: the mark is the point at which he signs.
            const float b0 = e - wide - 66 * s, b1 = e - wide - 8 * s, mark = (b0 + b1) / 2;
            const float off = std::clamp(float(a->sum - a->needs) / 400.0f, -1.0f, 1.0f) * (b1 - b0) / 2;
            p.t.box(b0, y + 13 * s, b1, y + 16 * s, alpha(kInk, 0.14f)), p.t.box(std::min(mark, mark + off), y + 13 * s, std::max(mark, mark + off), y + 16 * s, ink), p.t.box(mark - l / 2, y + 9 * s, mark + l / 2, y + 20 * s, kInk);
        }
        float ty = y + 24 * s;
        for (auto& o : one) p.sign(x + 24 * s, ty + 10 * s, o, 12, kFaint), ty += 14 * s;
        for (auto& o : two) p.sign(x + 24 * s, ty + 12 * s, o, 13, gone ? kFaint : a && a->says == Answer::Signs ? kInk : kBlue), ty += 16 * s;
        if (under_) ty += 16 * s;
        if (can_) {
            const float w = p.t.width("Grant it", {13 * s, 0, 0, 0.012f, Text::Sign}) + 12 * s;
            const Rect b{e - w, ty - 16 * s, e, ty + 2 * s};
            if (over(b)) p.t.box(b.x0, b.y0, b.x1, b.y1, kWash);
            p.sign(e - 6 * s, ty - 3 * s, "Grant it", 13, kRed, Right);
            hots_.push_back({b, [this, &g, k = *a] { seatChange(g, k.ask, k.strike); }, {}, "table:grant:" + name});
        }
        y += high;
    }
}

// The treaty: what is written, line by line, and below what can be written about the one it is about.
void Ui::seatPaper(Paint& p, app::Game& g, Rect r) {
    const float s = p.s, l = std::max(1.0f, s), x = r.x0 + 18 * s, e = r.x1 - 18 * s;
    const Campaign& c = *g.war;
    const peace::Table& t = seat_.t;
    const int me = ourPower(g);
    const bool can = t.round < peace::Table::kRounds, changed = !(seat_.ours == seat_.laid) || !t.round;
    const Laid laid = lay(p, 42);
    p.sheet(r, 42);
    hots_.push_back({r, {}, [this](int d) { seat_.read = std::max(0, seat_.read - d); }, "table:paper"});
    std::string with;
    int most = -1;
    for (auto& q : t.view.parties) if (q.side != t.side(t.chair) && (most < 0 || q.before > t.party(most)->before)) most = q.power;
    if (most >= 0) with = most == me ? t.words->the(t.chair) : t.words->the(most);
    p.title(x, r.y0 + 31 * s, t.view.armistice ? "Armistice with " + with : "Peace with " + with, 23, kInk, e - x);
    p.sign(x, r.y0 + 49 * s, !t.round ? me == t.chair ? "Drafted by our General Staff. Change what you like." : "" : changed ? "Changed by us, and not yet on the table." : "Laid down by " + t.words->us(t.last) + ".", 12.5f, kFaint);
    float y = r.y0 + 58 * s;
    p.t.box(x, y, e, y + l, alpha(kInk, 0.7f)), y += 7 * s;
    // What can be written: the last rows of the sheet, so that the articles have the rest.
    const auto topics = t.party(seat_.about) ? t.topics(seat_.about) : std::vector<peace::Topic>{};
    std::vector<int> about;
    for (auto& q : t.view.parties) if (q.side != t.side(t.chair) && !q.exile) about.push_back(q.power);
    const auto reign = !topics.empty() && !t.view.armistice ? p.lines(t.rules(seat_.about, seat_.ours), 12.5f, e - x - 12 * s) : std::vector<std::string>{};
    const std::string aside = seat_.sail ? "The government and the fleet go to " + c.city(c.shelter(g.nation)) + " and fight on. The army at home goes into captivity, and the whole country is occupied." : t.round && !changed ? t.without() : "";
    const auto lone = aside.empty() ? std::vector<std::string>{} : p.lines(aside, 12.5f, e - x);
    const float foot = r.y1 - 44 * s - 15 * s * float(lone.size()), terms = foot - (24 + 23 * float(topics.size()) + (reign.empty() ? 0 : 15 * float(reign.size()) + 6)) * s;
    std::vector<std::pair<Article, bool>> lines;                // and: it goes
    for (auto& a : seat_.ours) lines.push_back({a, false});
    if (t.round) for (auto& a : seat_.laid) if (!peace::Table::find(seat_.ours, a)) lines.push_back({a, true});
    std::stable_sort(lines.begin(), lines.end(), [](auto& a, auto& b) { return a.first.kind < b.first.kind; });
    seat_.read = std::clamp(seat_.read, 0, std::max(0, int(lines.size()) - 3));
    int number = seat_.read;
    if (lines.empty()) p.type(x, y + 16 * s, "Nothing is written yet.", 14, kFaint);
    for (size_t i = size_t(seat_.read); i < lines.size(); ++i) {
        const auto& [a, gone] = lines[i];
        const bool fresh = !gone && t.round && std::find(seat_.laid.begin(), seat_.laid.end(), a) == seat_.laid.end();
        const auto words = p.wrap(t.line(a) + ".", 14, e - x - 44 * s);
        const float high = 18 * s * float(words.size()) + 6 * s;
        if (y + high > terms - 4 * s) { p.sign((x + e) / 2, terms - 6 * s, say("%zu more below", lines.size() - i), 12, kFaint, Centre); break; }
        ++number;
        const Rect row{x - 6 * s, y, e + 6 * s, y + high - 2 * s};
        const bool hot_ = can && over(row);
        if (hot_) p.t.box(row.x0, row.y0, row.x1, row.y1, alpha(kInk, 0.06f));
        const uint32_t ink = gone ? kFaint : fresh ? kBlue : kInk;
        p.sign(x, y + 14.5f * s, std::to_string(number), 13, kFaint);
        for (size_t k = 0; k < words.size(); ++k) { const float w = p.type(x + 20 * s, y + (14.5f + 18 * float(k)) * s, words[k], 14, ink); if (gone) p.t.line(x + 18 * s, y + (10 + 18 * float(k)) * s, x + 22 * s + w, y + (9 + 18 * float(k)) * s, 1.2f * s, alpha(kInk, 0.6f)); }
        if (can) {
            if (hot_) p.sign(e, y + 14.5f * s, gone ? "Keep" : "Strike", 12.5f, kRed, Right);
            hots_.push_back({row, [this, &g, a = a, gone = gone] { seatChange(g, a, !gone); }, [this](int d) { seat_.read = std::max(0, seat_.read - d); }, "table:line:" + std::to_string(i)});
        }
        y += high;
    }
    // Countries in his hands of which nothing is said: a click writes them in.
    if (can) for (int k : t.unsaid(seat_.ours)) {
        if (y + 22 * s > terms - 4 * s) break;
        const Rect row{x - 6 * s, y, e + 6 * s, y + 20 * s};
        if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash), p.sign(e, y + 14.5f * s, "Write it in", 12.5f, kRed, Right);
        p.sign(x + 20 * s, y + 14.5f * s, "Nothing is said of " + t.words->the(k) + ".", 13, kRed);
        hots_.push_back({row, [this, &g, k] { Article a; a.kind = Article::Give, a.by = a.to = int8_t(k); seatChange(g, a, false); }, {}, "table:unsaid:" + c.cabinets.data->powers[size_t(k)].name});
        y += 21 * s;
    }
    // What can be written.
    y = terms;
    p.t.box(x, y, e, y + l, kRule);
    if (!topics.empty()) {
        p.sign(x, y + 16 * s, seat_.about == me ? "Our own terms" : "Terms for " + t.words->the(seat_.about), 12.5f, kFaint);
        float tx = e;
        if (about.size() > 1) for (auto k = about.rbegin(); k != about.rend(); ++k) {      // several are beaten: whose
            p.emblem(tx - 8 * s, y + 12 * s, (*k == seat_.about ? 8.5f : 7) * s, c.nations[c.cabinets.nation[size_t(*k)]].name, *k == seat_.about ? 1 : 0.55f);
            hots_.push_back({{tx - 18 * s, y, tx + 2 * s, y + 24 * s}, [this, q = *k] { seat_.about = q, sound::play(sound::Cue::Paper); }, {}, "table:about:" + c.nations[c.cabinets.nation[size_t(*k)]].name}), tx -= 22 * s;
        }
        y += 22 * s;
        for (auto& k : topics) {
            p.sign(x, y + 15 * s, k.head, 13);
            const Article* now = nullptr;
            for (auto& a : seat_.ours) for (auto& o : k.some) if (a.kind == o.kind && a.by == o.by) now = &a;
            auto word = [&](const Article& a) -> std::string {
                switch (a.kind) {
                case Article::Army: return a.size ? std::to_string(a.size) : "none";
                case Article::Rule: return a.size == 1 ? "elections" : a.to == me ? "we choose" : "it chooses";
                case Article::Stay: return a.size == 1 ? "as they stand" : a.size == 2 ? "coast, capital" : "everywhere";
                case Article::Money: return std::to_string(a.size) + " %";
                case Article::Fleet: return a.size == 1 ? "laid up" : a.to == me ? "ours" : "handed over";
                default: return "leaves them";
                }
            };
            float cx = e;
            for (int i = int(k.some.size()); i-- > -1;) {
                const std::string w = i < 0 ? std::string(k.none) : word(k.some[size_t(i)]);
                const bool on = i < 0 ? !now : now && *now == k.some[size_t(i)];
                const bool half = i >= 0 && now && !on && now->kind == k.some[size_t(i)].kind && std::none_of(k.some.begin(), k.some.end(), [&](auto& o) { return o == *now; }) && [&] { int best = 0; for (size_t j = 1; j < k.some.size(); ++j) if (std::abs(k.some[j].size - now->size) < std::abs(k.some[size_t(best)].size - now->size)) best = int(j); return best == i; }();
                const std::string shown = half ? word(*now) : w;       // a number between two of ours stands in the place of the nearest
                const float wide = p.t.width(shown, {12.5f * s, 0, 0, 0.012f, Text::Sign}) + 12 * s;
                const Rect b{cx - wide, y + 2 * s, cx, y + 20 * s};
                if (on || half) p.t.box(b.x0, b.y0, b.x1, b.y1, alpha(i < 0 ? kInk : kBlue, i < 0 ? 0.16f : 0.85f)); else if (can && over(b)) p.t.box(b.x0, b.y0, b.x1, b.y1, kWash);
                p.sign((b.x0 + b.x1) / 2, y + 15 * s, shown, 12.5f, i >= 0 && (on || half) ? kPaper : on ? kInk : kFaint, Centre);
                if (can) hots_.push_back({b, [this, &g, a = i < 0 ? k.some[0] : k.some[size_t(i)], gone = i < 0] {
                    std::erase_if(seat_.ours, [&](auto& o) { return o.kind == a.kind && o.by == a.by && (a.kind != Article::Money || o.to == a.to); });
                    if (gone) seatThink(g), sound::play(sound::Cue::Pencil); else seatChange(g, a, false);
                }, {}, std::string("table:") + k.head + ":" + shown});
                cx -= wide + 3 * s;
            }
            y += 23 * s;
            // Who governs there is no small print: what it means for those who live there.
            if (std::string_view(k.head) == "Government" && !reign.empty()) {
                const bool grave = !now;
                p.t.box(x, y + 1 * s, x + 3 * s, y + (15 * float(reign.size()) + 1) * s, grave ? kRed : kBlue);
                for (auto& q : reign) p.sign(x + 10 * s, y + 12 * s, q, 12.5f, grave ? kRed : kInk), y += 15 * s;
                y += 6 * s;
            }
        }
    }
    for (size_t i = 0; i < lone.size(); ++i) p.sign(x, r.y1 - (44 + 15 * float(lone.size() - 1 - i)) * s, lone[i], 12.5f, kRed);
    // Sign, lay down, or get up.
    bool ready = t.round > 0 && !changed;
    for (auto& a : t.answers) if (a.power != me && t.must(a.power)) ready &= a.says == Answer::Signs;
    const float by = r.y1 - 35 * s;
    if (ready) {
        const Rect b{x, by, x + 118 * s, by + 25 * s};
        button(p, b, "Sign", 0, false, [this, &g] {
            const bool ok = g.war->signTable();
            g.report(ok ? "the treaty is signed" : "no signature"), sound::play(ok ? sound::Cue::Stamp : sound::Cue::Slide);
            if (ok) seat_ = {}, g.lands.clear();
        }, kRed, "table:sign"), stamp(p, b, "Sign", kRed);
    } else if (can && !changed && me != t.chair && t.side(me) == t.side(t.chair)) button(p, {x, by, x + 150 * s, by + 25 * s}, "Let them talk", 0, false, [this, &g] {       // an ally of the chair: the others go on
        const bool on = g.war->passTable();
        g.report(on ? "the others talk, exchange " + std::to_string(g.war->affairs.table.round) : "nothing is left to say"), sound::play(on ? sound::Cue::Paper : sound::Cue::Slide);
        if (!on) seat_.round = -1;
    }, kBlue, "table:pass");
    else button(p, {x, by, x + 150 * s, by + 25 * s}, can ? "Lay it on the table" : "It was the last word", 0, false, !can || !changed || seat_.ours.empty() ? std::function<void()>{} : [this, &g] {
        g.war->layDraft(seat_.ours);
        std::string all;
        for (auto& a : g.war->affairs.table.answers) all += " " + g.war->nations[g.war->cabinets.nation[size_t(a.power)]].name + ":" + (a.says == Answer::Signs ? "signs" : a.says == Answer::Asks ? "asks" : "refuses");
        g.report("laid down, exchange " + std::to_string(g.war->affairs.table.round) + "," + all), sound::play(sound::Cue::Stamp);
    }, kRed, "table:lay");
    // The beaten have a third way, if a friend fights on.
    if (t.view.armistice && t.side(me) != t.side(t.chair) && c.shelter(g.nation)) {
        button(p, {x + 158 * s, by, e - 130 * s, by + 25 * s}, seat_.sail ? "Go" : "Overseas", 0, false, [this, &g] {
            if (!seat_.sail) { seat_.sail = true, seat_.sure = false; return; }
            const bool ok = g.war->goOverseas();
            g.report(ok ? "the government goes overseas" : "nobody shelters us"), seat_ = {}, g.lands.clear(), sound::play(sound::Cue::Stamp);
        }, kBlue, "table:sail");
    }
    button(p, {e - 122 * s, by, e, by + 25 * s}, seat_.sure ? "Yes, fight on" : "Leave the table", 0, false, [this, &g] {
        if (!seat_.sure) { seat_.sure = true, seat_.sail = false; return; }
        g.war->leaveTable(), seat_ = {}, g.lands.clear(), g.report("left the table"), sound::play(sound::Cue::Slide);
    }, seat_.sure ? kRed : kInk, "table:leave");
}

// A land he has clicked: who lives there, to whom it can go, and what that means for them.
void Ui::seatLand(Paint& p, app::Game& g, Rect map) {
    const float s = p.s, l = std::max(1.0f, s);
    const Campaign& c = *g.war;
    const peace::Table& t = seat_.t;
    const int land = seat_.land >= 0 ? seat_.land : seat_.over;
    const peace::Piece* k = land >= 0 ? t.piece(land) : nullptr;
    if (!k || t.view.armistice) return;
    const bool open = seat_.land >= 0, can = open && t.round < peace::Table::kRounds && t.party(k->owner);       // what is a third's nobody signs away here
    const peace::Land& q = c.affairs.data->lands[size_t(land)];
    // To whom: whose it is, whose it was, whoever wants it, whoever has people there, and us.
    std::vector<int> to{k->owner};
    auto add = [&](int o) { if (o >= 0 && std::find(to.begin(), to.end(), o) == to.end()) to.push_back(o); };
    if (open) {
        add(k->was);
        for (auto& w : t.view.wants) if (w.kind == peace::Want::Some && w.land == land && t.party(w.by)) add(w.by);
        for (auto& o : t.view.parties) if (q.part(o.power) >= 15) add(o.power);
        add(ourPower(g));
        if (to.size() > 5) to.resize(5);
    }
    const int now = t.goes(*k, seat_.ours);
    int shown = now;
    const float w = 330 * s;
    const auto who = p.lines(t.people(*k), 13, w - 24 * s);
    std::vector<std::string> means;
    if (open) { for (size_t i = 0; i < to.size(); ++i) if (over({seat_.at.x0 + 6 * s, seat_.at.y0 + (34 + 16 * float(who.size()) + 6 + 21 * float(i)) * s, seat_.at.x0 + w - 6 * s, seat_.at.y0 + (34 + 16 * float(who.size()) + 6 + 21 * float(i + 1)) * s})) shown = to[i]; }
    means = p.lines(t.means(*k, shown), 13, w - 24 * s);
    const auto fate = open && !q.fate.empty() ? p.lines(q.fate + ".", 12.5f, w - 36 * s) : std::vector<std::string>{};
    const bool emptied = std::any_of(seat_.ours.begin(), seat_.ours.end(), [&](auto& a) { return a.kind == Article::Empty && a.land == land; });
    const bool strip = open && t.side(k->owner) != t.side(t.chair);
    const float h = (34 + 16 * float(who.size()) + (open ? 6 + 21 * float(to.size()) + (strip ? 21 : 0) + 6 : 0) + 16 * float(means.size()) + (fate.empty() ? 0 : 22 + 15 * float(fate.size())) + (open ? 38 : 8)) * s;
    const float x = open ? seat_.at.x0 : std::floor(std::min(mx_ + 16 * s, map.x1 - w - 4 * s)), y = open ? std::min(seat_.at.y0, map.y1 - h - 6 * s) : std::floor(std::min(my_ + 18 * s, map.y1 - h - 6 * s));
    if (open) seat_.at.y0 = y, seat_.at.x1 = x + w, seat_.at.y1 = y + h;
    p.t.paper(x, y, x + w, y + h, kPaper, (open ? 14 : 8) * s, s, 43);
    if (open) hots_.push_back({{x, y, x + w, y + h}, {}, {}, "table:land"});
    p.title(x + 12 * s, y + 23 * s, big(q.say), 17, kInk, w - 24 * s);
    float ty = y + 30 * s;
    for (auto& o : who) p.sign(x + 12 * s, ty + 13 * s, o, 13), ty += 16 * s;
    if (open) {
        ty += 6 * s;
        for (int o : to) {
            const Rect row{x + 6 * s, ty, x + w - 6 * s, ty + 21 * s};
            const std::string name = c.nations[c.cabinets.nation[size_t(o)]].name;
            if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
            p.t.disc(x + 18 * s, ty + 10.5f * s, 4 * s, o == now ? kBlue : kPaper, kInk);
            p.emblem(x + 36 * s, ty + 10.5f * s, 7.5f * s, name);
            const std::string say_ = o == k->owner ? (o == ourPower(g) ? "stays with us" : "stays with " + t.words->the(o)) : o == k->was ? "back to " + t.words->us(o) : "to " + t.words->us(o);
            p.sign(x + 50 * s, ty + 15 * s, say_, 14, o == now ? kInk : kBlue);
            for (auto& v : t.view.wants) if (v.kind == peace::Want::Some && v.land == land && v.by == o) { p.sign(x + w - 14 * s, ty + 15 * s, "wants it", 12, kFaint, Right); break; }
            if (can) hots_.push_back({row, [this, &g, o, land, owner = k->owner] { Article a; a.kind = Article::Give, a.by = owner, a.to = int8_t(o), a.land = int16_t(land); seatChange(g, a, o == owner); }, {}, "table:to:" + name});
            ty += 21 * s;
        }
        if (strip) {
            const Rect row{x + 6 * s, ty, x + w - 6 * s, ty + 21 * s};
            if (over(row)) p.t.box(row.x0, row.y0, row.x1, row.y1, kWash);
            p.t.frame(x + 14 * s, ty + 6 * s, x + 22 * s, ty + 14 * s, l, kInk);
            if (emptied) p.t.box(x + 15 * s, ty + 7 * s, x + 21 * s, ty + 13 * s, kBlue);
            p.sign(x + 50 * s, ty + 15 * s, "no soldiers there", 14, emptied ? kInk : kBlue);
            if (can) hots_.push_back({row, [this, &g, land, owner = k->owner, emptied] { Article a; a.kind = Article::Empty, a.by = owner, a.land = int16_t(land); seatChange(g, a, emptied); }, {}, "table:empty"});
            ty += 21 * s;
        }
        ty += 6 * s, p.t.box(x + 12 * s, ty - 3 * s, x + w - 12 * s, ty - 3 * s + l, kRule);
    }
    for (auto& o : means) p.sign(x + 12 * s, ty + 13 * s, o, 13, kFaint), ty += 16 * s;
    if (!fate.empty()) {                                        // what became of the minorities, as history had it
        ty += 6 * s, p.sign(x + 12 * s, ty + 11 * s, "As it was", 11.5f, kFaint), ty += 15 * s;
        p.t.box(x + 12 * s, ty + 1 * s, x + 14 * s, ty + 15 * s * float(fate.size()), kInk);
        for (auto& o : fate) p.sign(x + 22 * s, ty + 12 * s, o, 12.5f), ty += 15 * s;
    }
    if (open) button(p, {x + w - 82 * s, y + h - 30 * s, x + w - 12 * s, y + h - 9 * s}, "Close", 0, false, [this] { seat_.land = -1; }, kInk, "table:close");
}

void Ui::seatPage(Paint& p, app::Game& g) {
    const float s = p.s, e = kEdge * s;
    const Rect list{e, e, e + kListWide * s, p.v.h - e}, paper{p.v.w - e - kSheetWide * s, e, p.v.w - e, p.v.h - e}, map{list.x1, 0, paper.x0, p.v.h};
    seatColours(g);
    hots_.push_back({map, [this, map, s, &g] {
        if (seat_.t.view.armistice) return;
        seat_.land = seat_.land >= 0 ? -1 : seat_.over;
        if (seat_.land < 0) return;
        // Beside the land and not over it, where there is room.
        float x0 = mx_, x1 = mx_;
        if (view_) { Paint q(*view_); for (auto& l : seat_.plots) if (l.land == seat_.land) for (auto& ring : l.rings) for (size_t i = 0; i < ring.size(); i += 4) if (const Pixel o = q.at(ring[i]); o.ok) x0 = std::min(x0, o.x), x1 = std::max(x1, o.x); }
        const float w = 330 * s, x = map.x1 - x1 > w + 20 * s ? x1 + 14 * s : x0 - map.x0 > w + 20 * s ? x0 - 14 * s - w : map.x1 - mx_ > mx_ - map.x0 ? map.x1 - w - 8 * s : map.x0 + 8 * s;
        seat_.at = {std::floor(std::clamp(x, map.x0 + 4 * s, std::max(map.x0 + 4 * s, map.x1 - w - 4 * s))), std::floor(std::max(6 * s, my_ - 60 * s)), 0, 0};
        g.report("land " + g.war->affairs.data->lands[size_t(seat_.land)].name), sound::play(sound::Cue::Paper);
    }, {}, "table:map"});
    seatMap(p, g, map);
    seatList(p, g, list), seatPaper(p, g, paper), seatLand(p, g, map);
}
}  // namespace ui
