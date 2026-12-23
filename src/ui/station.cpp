// His army in peace (src/campaign/station.cpp): the slip on which he gives divisions another garrison, with what it takes and who will see it, and the words that go with
// a front held in peace: how thin it is with the men of peace, and what it would be after a call-up.
#include "sound/cue.hpp"
#include "ui.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using namespace campaign;
constexpr int kStaff = app::Game::kStaffKey;
constexpr float kWide = 280, kEdge = 12;
static std::string bare(const std::string& s) { return s.substr(0, s.find(" (")); }
static std::string plural(int n, const char* one) { return say("%d %s%s", n, one, n == 1 ? "" : "s"); }
static std::string kilometresEach(float km, float battalions) { return battalions < 0.5f ? "hardly anybody" : km / battalions >= 9.5f ? say("%.0f km", km / battalions) : say("%.1f km", km / battalions); }

// Whoever sees it, by their capitals: "Berlin and Rome will see it."
// already: who sees what this army has put there now, of those before whom it stands (bits); 0: who will.
static std::string seers(const Campaign& c, const std::vector<Campaign::Witness>& all, uint64_t already = 0) {
    std::vector<std::string> who, answers;
    for (auto& w : all) if (already ? (already >> w.nation & 1) && w.now >= 30 && w.then < w.now : w.then > w.now) {
        std::string name = c.nations[w.nation].name;
        for (auto& t : c.ground->cities) if (t.capital && c.country(t) == w.nation) name = t.name;
        who.push_back(name);
        if (w.covers && c.called(w.nation) < 0) answers.push_back(name);
    }
    if (who.empty()) return "";
    auto list = [](const std::vector<std::string>& v) { std::string s; for (size_t i = 0; i < v.size(); ++i) s += (i ? i + 1 == v.size() ? " and " : ", " : "") + v[i]; return s; };
    if (already) return list(who) + (who.size() == 1 ? " sees it." : " see it.");
    return list(who) + " will see it" + (answers.empty() ? "." : answers.size() == who.size() ? ", and may call up covering troops too." : "; " + list(answers) + " may call up covering troops too.");
}

// ---- Another garrison ------------------------------------------------------------------------------------------------
// All divisions in hand, one by one or by their staffs. False: none of them lies in peace, and the usual orders hold.
void Ui::closeLodge(app::Game& g) {
    if (lodge_.open && lodge_.ran) g.paused = false;
    lodge_ = {};
}
bool Ui::lodge(app::Game& g, Spot at, bool exercise, bool again) {
    const Campaign& c = *g.war;
    if (c.war(g.nation)) return false;
    std::vector<int> all;
    bool cadre = false;
    for (int k : g.formations) for (int i : k < kStaff ? std::vector<int>{k} : under(g, k - kStaff)) if (commanded(g, i) && c.units[size_t(i)].nation == g.nation && std::find(all.begin(), all.end(), i) == all.end()) all.push_back(i), cadre |= c.cadre(c.units[size_t(i)]);
    if (!cadre) return false;
    const int cell = c.ground->cellAt(at.x, at.y);
    if (cell < 0 || !c.ground->land[size_t(cell)]) { refusal_ = "No land there", refusedAt_ = -1; return true; }
    if (!c.passes(g.nation, c.owner[size_t(cell)])) { refusal_ = "In peace they stay in our own country; X prepares an attack", refusedAt_ = -1; return true; }
    // The clock stands while it lies there, as for any paper that asks; whoever starts it all the same has it reckoned anew each day.
    const bool ran = lodge_.open ? lodge_.ran : !g.paused;
    if (!again) g.paused = true;
    lodge_ = {}, lodge_.ran = ran, lodge_.hand = g.formations, lodge_.open = true, lodge_.to = cell, lodge_.hour = c.hour, lodge_.exercise = exercise;
    const bool several = all.size() > 1;
    // Works and frontier troops stay where they are, and need no place.
    std::vector<int> go;
    for (int i : all) { const auto& t = c.types[size_t(c.units[size_t(i)].type)]; (several && (t.kind == Type::Fortress || t.local) ? lodge_.stay : go).push_back(i); }
    const auto cells = c.lodgings(go, cell);
    std::vector<std::pair<int, int32_t>> there;
    int first = 1 << 30, last = 0;
    for (size_t k = 0; k < go.size(); ++k) {
        const Unit& u = c.units[size_t(go[k])];
        const Reply r = c.considerStation(go[k], cells[k], exercise);
        if (!r) { ++lodge_.others, lodge_.why = campaign::words(r.answer); continue; }
        if (!exercise && cells[k] == u.camp && u.cell == u.camp && u.bound < 0) continue;       // there already
        const int wait = 24 * (int(lodge_.units.size()) / 4), when = r.arrives + wait + r.march;
        lodge_.units.push_back(go[k]), lodge_.cells.push_back(cells[k]), there.push_back({go[k], cells[k]});
        first = std::min(first, when), last = std::max(last, when);
        const bool rail = c.ground->apart(u.cell, cells[k]) > 8;
        lodge_.trains += rail ? c.trainsFor(u) : 0, lodge_.wagons += rail ? c.wagons(u) * std::max(1, (r.march - c.trainsFor(u) / 2 + 23) / 24) : 0;
        const float now = 500 + float(u.experience);            // as Campaign::power() has it
        lodge_.better += int((float(std::max<int>(u.experience, std::min<int>(Campaign::kLearnt, u.experience + Campaign::kLearns * Campaign::kExercise / 24))) + 500 - now) * 1000 / now);
        lodge_.barracks += c.barracksAt(cells[k]);
        Unit moved = u;
        moved.district = u.district >= 0 ? u.district : u.camp;
        lodge_.later = std::max(lodge_.later, c.behind(moved, cells[k]));
    }
    if (!lodge_.units.empty()) lodge_.better /= int(lodge_.units.size());
    if (exercise) lodge_.trains *= 2, lodge_.wagons *= 2;       // and home again
    if (lodge_.units.empty()) { refusal_ = lodge_.why.empty() ? "They are there already" : capital(lodge_.why), refusedAt_ = -1, closeLodge(g); return true; }
    lodge_.first = c.hour + first, lodge_.last = c.hour + last, lodge_.seen = seers(c, c.witnesses(there));
    if (again) return true;
    sound::play(sound::Cue::Pencil);
    g.report(std::string(exercise ? "manoeuvre: " : "garrison: ") + plural(int(lodge_.units.size()), "division") + " to " + c.place(cell) + (lodge_.seen.empty() ? "" : ", " + lodge_.seen));
    return true;
}
bool Ui::signLodge(app::Game& g) {
    if (!lodge_.open || lodge_.hand != g.formations) return false;
    Campaign& c = *g.war;
    int sent = 0;
    if (!lodge_.exercise) for (int k : g.formations) if (k >= kStaff && commanded(g, k) && c.painted(c.hqs[size_t(k - kStaff)])) {       // the whole army goes: nobody is left for the front it held. What is prepared for the war stays
        const Hq was = c.hqs[size_t(k - kStaff)];
        c.releaseHq(k - kStaff), c.hqs[size_t(k - kStaff)].prepared = was.prepared, c.hqs[size_t(k - kStaff)].plan_ = was.plan_;
    }
    for (size_t k = 0; k < lodge_.units.size(); ++k) if (c.station(lodge_.units[k], lodge_.cells[k], 24 * (int(k) / 4), lodge_.exercise)) ++sent;
    if (sent) {
        sound::play(sound::Cue::Stamp);
        const std::string who = sent == 1 ? bare(c.units[size_t(lodge_.units[0])].name) : plural(sent, "division");
        news_.push_back({c.hour, lodge_.exercise ? who + (sent == 1 ? " holds its" : " hold their") + " autumn manoeuvre about " + c.place(lodge_.to) + "." : who + (sent == 1 ? " moves" : " move") + " to " + (sent == 1 ? "another garrison, " : "other garrisons about ") + c.place(lodge_.to) + ".", 0, 1, true, spot(g, lodge_.to)});
        g.report(std::string(lodge_.exercise ? "manoeuvre" : "garrison") + " signed: " + who + " to " + c.place(lodge_.to));
    }
    closeLodge(g);
    return true;
}
void Ui::drawLodge(Paint& p, app::Game& g) {
    if (!lodge_.open) return;
    const float s = p.s;
    for (size_t k = 0; k < lodge_.units.size(); ++k) {
        const Spot a = spot(g, g.war->units[size_t(lodge_.units[k])].cell), b = spot(g, lodge_.cells[k]);
        if (std::hypot(a.x - b.x, a.y - b.y) > 9e3) p.arrow(p.path({a, b}), 1.4f * s, 2.4f * s, 10 * s, {alpha(kBlue, 0.8f), alpha(kHalo, 0.6f), 1.2f * s, 9 * s, false});
        if (const Pixel q = p.at(b); q.ok) p.t.disc(q.x, q.y, 4 * s, kPaper, kBlue);
    }
}
void Ui::lodgeSheet(Paint& p, app::Game& g) {
    const Campaign& c = *g.war;
    if (c.war(g.nation) || g.formations != lodge_.hand) { closeLodge(g); return; }         // it is for those in hand
    if (lodge_.hour / 24 != c.hour / 24) { lodge(g, spot(g, lodge_.to), lodge_.exercise, true); if (!lodge_.open) return; }
    const float s = p.s, l = std::max(1.0f, s), w = kWide * s, x1 = p.v.w - kEdge * s, y1 = p.v.h - 62 * s, inner = w - 24 * s;
    const int n = int(lodge_.units.size());
    auto day = [](int hour) { std::string d = dateOf(hour / 24); return d.substr(0, d.rfind(' ')); };
    const std::string who = n == 1 ? bare(c.units[size_t(lodge_.units[0])].name) : plural(n, "division");
    const auto words = p.wrap(who + " to " + (c.place(lodge_.to)[0] >= 'a' ? "a place " : "") + c.place(lodge_.to) + (n > 1 ? " and the towns about it." : ".") , 14, inner);
    std::vector<std::pair<std::string, std::string>> rows;
    rows.push_back({"There", lodge_.first / 24 == lodge_.last / 24 ? day(lodge_.first) : day(lodge_.first) + " to " + day(lodge_.last)});
    if (lodge_.trains) rows.push_back({"Trains", say("%d", lodge_.trains) + (c.books(g.nation) ? ", " + thousands(lodge_.wagons) + " wagon-days" : std::string())});
    if (lodge_.exercise) rows.push_back({"Home again", "from " + day(lodge_.first + Campaign::kExercise) + " on"});
    if (lodge_.exercise) rows.push_back({"What it learns", lodge_.better < 5 ? "nothing new" : say("fights %d %% better", (lodge_.better + 5) / 10)});
    else rows.push_back({"Roof", lodge_.barracks == n ? "barracks" : !lodge_.barracks ? "tents, requisitioned houses" : say("%d in barracks, %d in tents", lodge_.barracks, n - lodge_.barracks)});
    rows.push_back({n == 1 ? "Its reservists, if called" : "Reservists, if called", lodge_.later < 12 ? "as soon as before" : lodge_.later < 36 ? "up to a day later" : say("up to %d days later", (lodge_.later + 12) / 24)});
    if (!lodge_.stay.empty()) rows.push_back({"Stay behind", lodge_.stay.size() == 1 ? bare(c.units[size_t(lodge_.stay[0])].name) : say("%zu, works and frontier troops", lodge_.stay.size())});
    if (lodge_.others) rows.push_back({"Not now", say("%d, ", lodge_.others) + lodge_.why});
    const auto seen = lodge_.seen.empty() ? std::vector<std::string>{} : p.wrap(lodge_.seen, 13.5f, inner);
    const bool season = c.autumn();
    const float h = ((season ? 28 : 0) + 46 + float(words.size()) * 17 + 6 + float(rows.size()) * 22 + (seen.empty() ? 0 : 8 + float(seen.size()) * 16) + 48) * s;
    slip_ = {x1 - w, y1 - h, x1, y1};
    const Laid laid = lay(p, 6);
    p.sheet(slip_, 6);
    hots_.push_back({slip_, {}, {}});
    const float x = slip_.x0 + 12 * s, r = x1 - 12 * s;
    p.type(x, slip_.y0 + 26 * s, lodge_.exercise ? "Autumn manoeuvre" : "Another garrison", 16);
    p.t.box(x, slip_.y0 + 34 * s, r, slip_.y0 + 34 * s + l, alpha(kInk, 0.6f));
    float y = slip_.y0 + 53 * s;
    if (season) {
        const float half = (r - x - 4 * s) / 2;
        const Spot to = spot(g, lodge_.to);
        button(p, {x, y - 12 * s, x + half, y + 8 * s}, "New garrison", 0, !lodge_.exercise, [this, &g, to] { lodge(g, to, false); }, kBlue, "lodge:good");
        button(p, {r - half, y - 12 * s, r, y + 8 * s}, "Manoeuvre", 0, lodge_.exercise, [this, &g, to] { const Lodge was = lodge_; lodge(g, to, true); if (!lodge_.open) lodge_ = was, g.paused = true; }, kBlue, "lodge:exercise");
        y += 28 * s;
    }
    for (auto& t : words) p.type(x, y, t, 14, kBlue), y += 17 * s;
    y += 6 * s;
    for (auto& [a, b] : rows) {
        p.t.box(x, y - 14 * s, r, y - 14 * s + l, kRule), p.sign(x, y + 1 * s, a, 13, kFaint);
        std::string t = b;
        while (t.size() > 4 && p.t.width(t, {12.5f * s, 0, 0, 0, Text::Typewriter}) > r - x - p.t.width(a, {13 * s, 0, 0, 0.012f, Text::Sign}) - 8 * s) chop(t);
        p.type(r, y + 1 * s, t, 12.5f, kInk, Right), y += 22 * s;
    }
    y += seen.empty() ? 0 : 4 * s;
    for (auto& t : seen) p.type(x, y, t, 13.5f, kRed), y += 16 * s;
    y = y1 - 40 * s;
    const Rect ok{x, y, x + 150 * s, y + 28 * s};
    p.t.box(ok.x0, ok.y0, ok.x1, ok.y1, alpha(kRed, over(ok) ? 0.18f : 0.07f)), p.t.frame(ok.x0, ok.y0, ok.x1, ok.y1, 2 * s, kRed), p.t.frame(ok.x0 + 3 * s, ok.y0 + 3 * s, ok.x1 - 3 * s, ok.y1 - 3 * s, l, alpha(kRed, 0.7f));
    p.type((ok.x0 + ok.x1) / 2, ok.y0 + 19 * s, "Start", 16, kRed, Centre);
    hots_.push_back({ok, [this, &g] { signLodge(g); }, {}, "button:Garrison"});
    button(p, {r - 52 * s, y + 3 * s, r, y + 25 * s}, "Drop", 0, false, [this, &g] { closeLodge(g); }, kBlue, "button:Drop");
}

// ---- A front in peace --------------------------------------------------------------------------------------------------
// How thin it is, and who sees it. Asked by the picture, so it is worked out once for an hour and an order.
const std::vector<std::string>& Ui::thinness(const app::Game& g, const std::vector<int>& staffs, const Directive& d) {
    const Campaign& c = *g.war;
    static const std::vector<std::string> none;
    if (c.war(g.nation) || d.stance != Stance::Hold || (!d.against && d.line.empty())) return none;
    std::vector<int64_t> key{c.hour, int64_t(pencils_.size()), c.version, int64_t(d.against), d.from, d.to};
    key.insert(key.end(), d.line.begin(), d.line.end()), key.insert(key.end(), staffs.begin(), staffs.end());
    if (key == thinFor_) return thin_;
    thinFor_ = std::move(key), thin_.clear();
    double km = 0;
    std::vector<int32_t> line;
    for (auto& p : c.stretch(g.nation, d)) { km += 8; for (size_t k = 1; k < p.size(); ++k) km += c.ground->metres(p[k - 1], p[k]) / 1000; line.insert(line.end(), p.begin(), p.end()); }
    if (line.empty()) return thin_;
    const bool held = std::all_of(staffs.begin(), staffs.end(), [&](int h) { const Hq& q = c.hqs[size_t(h)]; return !pencils_.count(h) && c.painted(q) && q.running.against == d.against && q.running.line == d.line; });
    int waves = 0;
    for (auto& w : c.waves) waves += w.nation == g.nation;
    const int called = c.called(g.nation);
    std::string s = "A battalion for " + kilometresEach(float(km), c.battalions(staffs, -1, line, held)) + (called < 0 ? " as they are" : " now");
    if (called < 1 && waves > 2) s += ", " + kilometresEach(float(km), c.battalions(staffs, 1, line, held)) + " after a partial call-up";
    if (called + 1 < waves) s += ", " + kilometresEach(float(km), c.battalions(staffs, waves - 1, line, held)) + " after a full one";
    thin_.push_back(s + ".");
    std::vector<std::pair<int, int32_t>> there;                 // each to the nearest place of it, as they will be told
    auto near = [&](int32_t cell) { int32_t best = line[0]; for (int32_t q : line) if (c.ground->metres(q, cell) < c.ground->metres(best, cell)) best = q; return best; };
    for (int h : staffs) for (int i : under(g, h)) if (const Unit& u = c.units[size_t(i)]; u.inField() && !c.types[size_t(u.type)].local && c.types[size_t(u.type)].kind != Type::Fortress) there.push_back({i, held ? -1 : near(u.cell)});           // held: without them, to know what they make of it
    if (const std::string seen = held && !d.against ? std::string() : seers(c, c.witnesses(there), held ? d.against : 0); !seen.empty()) thin_.push_back(seen);
    return thin_;
}
}  // namespace ui
