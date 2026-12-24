// The drawing board: a tank (and, below, an aircraft) of one's own. Left the few choices, right the drawing that follows them, and what comes of it beside what it takes the place of and the best that the others are
// known to have. The numbers are src/arsenal's, and with them it is developed, built and fought: docs/arsenal.md. It is a part of Research, whose sheet it lies on.
#include "arsenal/arsenal.hpp"
#include "campaign/campaign.hpp"
#include "research/research.hpp"
#include "sound/cue.hpp"
#include "ui.hpp"
#include "words.hpp"
#include <algorithm>
#include <cmath>

namespace ui {
using campaign::Drawing;
namespace {
constexpr uint32_t kDraft = rgb(0x2f5a86);                      // the drawing office's blue
const char* const kPurpose[] = {"Breakthrough", "Infantry", "Pursuit", "Tank hunter"};
const char* const kPurposeSays[] = {"Thick in front, and as quick as its engine allows", "Slow, thick all round, more shells against men", "Fast on the road, thin at the sides", "The gun in the hull, no turret: cheap and low, a longer gun, and it has to turn to aim"};
std::string idOf(const app::Game& g) { const auto& w = *g.war; return w.lab && w.science[g.nation] ? w.lab.data->countries[size_t(w.science[g.nation] - 1)].id : ""; }
std::string month(int day) { const auto d = calendar::dateOf(day); return std::string(calendar::monthName(d.month)) + " " + std::to_string(d.year); }
std::string lower(std::string s) { if (s.size() > 1 && !(s[1] >= 'A' && s[1] <= 'Z')) s[0] = char(std::tolower(static_cast<unsigned char>(s[0]))); return s; }
std::string far(int m) { return m <= 0 ? "not at all" : m >= 2000 ? "from 2 km" : "from " + thousands(std::max(100, m / 50 * 50)) + " m"; }
std::string tonnes(int kg) { return say(kg < 100000 ? "%.1f tonnes" : "%.0f tonnes", kg / 1000.0); }
// Names of its own, by the custom of its country, as long as they last: beasts in Germany, towns in France's cavalry and rivers in its infantry, a letter and a number in the east and the south, C and K in Britain.
std::vector<std::string> customs(const std::string& id, int kg, int year) {
    const std::string t = std::to_string(std::max(1, kg / 1000));
    if (id == "DE") return {"Luchs", "Wolf", "Leopard", "Wisent", "Keiler", "Dachs", "Marder II", "Uhu"};
    if (id == "GB") return {"Crossbow", "Centaur", "Cavalier", "Comet", "Covenanter", "Challenger", "Conqueror", "Kestrel"};
    if (id == "FR") return {"Saumur", "Valmy", "Jemmapes", "Austerlitz", "Eylau", "Fleurus", "Rivoli", "Wagram"};
    if (id == "SU") {                                           // the weight, or the next number that no tank of theirs had
        static const int had[] = {18, 19, 24, 26, 27, 28, 32, 33, 34, 35, 37, 38, 40, 41, 43, 44, 46, 50, 54, 60, 70};
        std::vector<std::string> v;
        for (int n = std::max(20, kg / 1000); v.size() < 6; ++n) if (std::find(std::begin(had), std::end(had), n) == std::end(had)) v.push_back("T-" + std::to_string(n));
        return v;
    }
    if (id == "IT") return {(kg < 8000 ? "L " : kg < 20000 ? "M " : "P ") + t + "/" + std::to_string(year % 100), (kg < 8000 ? "L " : kg < 20000 ? "M " : "P ") + t + "/" + std::to_string(year % 100 + 1), "Leone", "Leopardo", "Celere"};
    return {"Verdeja 2", "Lince", "Ebro", "Verdeja 3"};
}
Outline outlineOf(const arsenal::Hull& h, const arsenal::Gun& g, const arsenal::TankDraft& t, const arsenal::Tank& m) {
    Outline o;
    o.v = {h.length, h.height, h.width, float(h.ring) / 1000, g.barrel, float(g.calibre), float(m.front), float(m.side), h.slope ? 1.0f : 0.0f, m.turret ? 1.0f : 0.0f, float(t.gear), float(m.kg) / 1000};
    return o;
}
}  // namespace

Ui::Whence Ui::whence(const app::Game& g, const std::vector<std::string>& needs, int from) const {
    Whence w;
    const auto& r = g.war->lab;
    const int c = g.war->science[g.nation] - 1, today = g.war->hour / 24;
    if (from > today) w.now = false, w.early = from - today, w.text = "from " + month(from);
    for (auto& n : needs) if (const int p = r.data->programme(n); p >= 0 && !r.has(c, p)) {
        w.now = false;
        if (r.run(c, p)) { const auto s = r.span(c, p); w.waits = std::max(w.waits, s.last), w.text = "the " + r.title(c, p) + ", ready by " + month(s.last); }
        else if (r.planned(c, p) >= 0) { const auto s = r.planSpan(c, p); w.waits = std::max(w.waits, s.last), w.text = lower(r.data->programmes[size_t(p)].name) + ", about " + std::to_string(calendar::dateOf(s.last).year); }
        else w.waits = std::max(w.waits, today + r.data->programmes[size_t(p)].days), w.text = lower(r.data->programmes[size_t(p)].name) + ", and nobody is at it";
    }
    return w;
}
bool Ui::chip(Paint& p, Rect r, const std::string& text, const std::string& right, bool on, int state, std::function<void()> click, const std::string& name, const std::string& hint) {
    const float s = p.s, l = std::max(1.0f, s), size = 12.5f;
    const bool hot = over(r);
    if (on) p.t.box(r.x0, r.y0, r.x1, r.y1, state == 2 ? alpha(kRed, 0.85f) : alpha(kInk, 0.80f)); else if (hot) p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(kInk, 0.12f));
    p.t.frame(r.x0, r.y0, r.x1, r.y1, l, alpha(kInk, state ? 0.22f : 0.42f));
    const uint32_t ink = on ? kPaper : state == 2 ? alpha(kInk, 0.40f) : state == 1 ? alpha(kInk, 0.62f) : kInk;
    const float base = (r.y0 + r.y1) / 2 + 4.4f * s, rw = right.empty() ? 0 : p.t.width(right, {11 * s, 0, 0, 0.012f, Text::Sign}) + 8 * s;
    p.sign(right.empty() ? (r.x0 + r.x1) / 2 : r.x0 + 7 * s, base, fits(p, text, size, r.x1 - r.x0 - 12 * s - rw), size, ink, right.empty() ? Centre : Left);
    if (!right.empty()) p.sign(r.x1 - 7 * s, base, right, 11, on ? alpha(kPaper, 0.85f) : alpha(ink, 0.8f), Right);
    if (state == 1 && !on) for (float x = r.x0 + 2 * s; x < r.x1 - 4 * s; x += 7 * s) p.t.box(x, r.y1 - 2 * l, x + 4 * s, r.y1 - l, alpha(kAmber, 0.9f));       // not yet
    if (hot && !hint.empty()) hint_ = hint;
    hots_.push_back({r, std::move(click), {}, name});
    return hot;
}

// ---- Opened, and closed ---------------------------------------------------------------------------------------
void Ui::draftOpen(app::Game& g, int sort) {
    if (!g.war || !g.war->drafting || !g.war->lab || !g.war->science[g.nation]) return;
    auto& q = draft_;
    if (q.war != g.wars || q.nation != g.nation) q = {}, q.war = g.wars, q.nation = g.nation;
    if (q.sort != sort && !q.own) q.name.clear();
    q.open = true, q.sort = sort, q.naming = false, q.fresh = true, lab_.open = true, g.paused = true;
    const std::string id = idOf(g);
    if (sort == Drawing::Tank && q.tank.hull.empty()) {
        draftThink(g);
        if (q.idea.known) q.tank = q.idea.tank;
        else for (auto& h : g.war->drafting->hulls) if (h.nation == id && whence(g, {h.needs}, h.from).now) q.tank = arsenal::usual(*g.war->drafting, h), q.tank.front = int16_t(arsenal::thicker(h, h.front, 1));         // something that can be signed today
        if (q.tank.hull.empty()) for (auto& h : g.war->drafting->hulls) if (h.nation == id) { q.tank = arsenal::usual(*g.war->drafting, h); break; }
    }
    sound::play(sound::Cue::Paper), g.report("drawing board");
}
bool Ui::draftKey(int k) {
    auto& q = draft_;
    if (q.naming) {
        if (k == SDLK_RETURN || k == SDLK_ESCAPE) q.naming = false;
        else if (k == SDLK_BACKSPACE) { if (!q.name.empty()) chop(q.name); }
        else if (q.name.size() < 26) if ((k >= 'a' && k <= 'z') || (k >= '0' && k <= '9') || k == ' ' || k == '-' || k == '/' || k == '.') { const bool first = q.name.empty() || q.name.back() == ' ' || q.name.back() == '-'; q.name += char(first && k >= 'a' && k <= 'z' ? k - 32 : k); }
        return true;
    }
    if (k == SDLK_ESCAPE || k == SDLK_Y) { q.open = false, lab_.open = lab_.open && !works_.open, sound::play(sound::Cue::Slide); return true; }
    return k != SDLK_F11 && k != SDLK_SPACE;
}

// What his staff would draw up today: of all that can be had now, the one that is worth most against the best they know, for what it costs and the time it takes.
void Ui::draftThink(const app::Game& g) {
    if (draft_.war != g.wars || draft_.nation != g.nation) draft_ = {}, draft_.war = g.wars, draft_.nation = g.nation;
    auto& q = draft_.idea;
    const int today = g.war->hour / 24;
    if (q.day == today) return;
    q = {}, q.day = today;
    const auto& D = *g.war->drafting;
    const std::string id = idOf(g);
    arsenal::Foe foe;
    int whose = -1;
    const bool met = g.war->known_of(g.nation, foe, &whose) >= 0;
    if (!met) foe = {"", {40, 34, 27}, 25, 15};               // a tank of the day
    double best = 0;
    arsenal::Tank made, was;
    const arsenal::Hull* hull = nullptr;
    const arsenal::Gun* with = nullptr;
    for (auto& h : D.hulls) if (h.nation == id && whence(g, {h.needs}, h.from).now) {
        const arsenal::TankDraft u = arsenal::usual(D, h);
        const arsenal::Tank o = arsenal::tank(D, id, u);
        for (auto& gun : D.guns) if (gun.id == h.gun || (gun.nation == id && whence(g, {gun.needs}, gun.from).now)) for (int turret = h.ring > 0 ? 0 : 1; turret < 2; ++turret) {
            arsenal::TankDraft t = u;
            t.gun = gun.id, t.purpose = turret ? uint8_t(arsenal::AntiTank) : u.purpose;
            for (int k = 0; k < 4; ++k, t.front = int16_t(arsenal::thicker(h, t.front, 1))) for (int men = std::min(1, h.turret); men <= h.turret; ++men) {
                t.men = uint8_t(men);
                const arsenal::Tank m = arsenal::tank(D, id, t);
                if (!arsenal::wrong(D, id, t, m).empty() || m.load > 1050) continue;
                const double v = (arsenal::worth(m, o, foe) + 10) * std::pow(double(o.price) / m.price, 0.6) * std::pow(200.0 / (m.days + 100), 0.25) * (turret ? 0.8 : 1) * (0.35 + 0.65 * std::min(1.0, arsenal::through(m.pierce, foe.front) / 800.0));         // one that cannot hurt him helps nobody
                if (v > best) best = v, q.tank = t, q.known = true, made = m, was = o, hull = &h, with = &gun;
            }
        }
    }
    if (!q.known || best < 12) { q.known = false; return; }
    const std::string they = "the " + (whose >= 0 ? people(g.war->lab.data->countries[size_t(whose)].name) + " " : "") + foe.name;
    const int now = arsenal::through(was.pierce, foe.front), then = arsenal::through(made.pierce, foe.front);
    if (!met) {                                                 // nobody else's is known: what it bears, and what it hits
        q.text = "Our " + hull->name + (with->id != hull->gun ? " could carry the " + with->name + say(": %d mm of plate at 500 m instead of %d", made.pierce[1], was.pierce[1]) + (q.tank.front != hull->front ? say(", behind %d mm", int(q.tank.front)) : "") : say(" could be built with %d mm in front instead of %d", int(q.tank.front), hull->front)) + say(". It would be ready within %d months.", std::max(2, (made.days + 45) / 30));
        return;
    }
    const std::string gun = with->id != hull->gun ? " with the " + with->name : "", plate = q.tank.front != hull->front ? say(" and %d mm in front", int(q.tank.front)) : "";
    q.text = "Our " + hull->name + (now ? " goes through " + they + " " + far(now) : " does not go through " + they + " at any distance") + ". " + (gun.empty() ? "One" : "One" + gun) + plate + (then > now ? " does so " + far(then) : " stands up to it better") + say(", and is ready within %d months.", std::max(2, (made.days + 45) / 30));
}

std::vector<const arsenal::Frame*> Ui::framesOf(const app::Game& g) const {
    std::vector<const arsenal::Frame*> all;
    const std::string id = idOf(g);
    const auto* k = booksOf(g);
    int fast[arsenal::kDuties] = {};
    for (auto& f : g.war->drafting->frames) if (f.nation == id && (!k || k->files->data->design(f.design) >= 0)) { all.push_back(&f); if (whence(g, {f.needs}, f.from).now) fast[f.duty] = std::max(fast[f.duty], f.speed); }
    if (all.size() > 6) std::erase_if(all, [&](auto* f) { return f->speed * 100 < fast[f->duty] * 80; });
    while (all.size() > 8) {                                    // and what is farthest away
        size_t last = 0;
        int late = -1;
        for (size_t i = 0; i < all.size(); ++i) { const Whence w = whence(g, {all[i]->needs}, all[i]->from); if (const int v = std::max(w.waits, w.early ? g.war->hour / 24 + w.early : 0); v > late) late = v, last = i; }
        all.erase(all.begin() + long(last));
    }
    return all;
}
// The same for the air: what can be had today, put into what flies today.
void Ui::draftThinkAir(const app::Game& g) {
    if (draft_.war != g.wars || draft_.nation != g.nation) draft_ = {}, draft_.war = g.wars, draft_.nation = g.nation;
    auto& q = draft_.flies;
    const int today = g.war->hour / 24;
    if (q.day == today) return;
    q = {}, q.day = today;
    const auto& D = *g.war->drafting;
    const std::string id = idOf(g);
    double best = 0;
    const arsenal::Frame* from = nullptr;
    arsenal::Plane made, was;
    for (auto* f : framesOf(g)) if (whence(g, {f->needs}, f->from).now) {
        const arsenal::PlaneDraft u = arsenal::usual(*f);
        const arsenal::Plane o = arsenal::plane(D, id, u);
        for (auto* e : arsenal::engines(D, *f)) if (e->id == f->engine || whence(g, {e->needs}, e->from).now) for (auto* a : arsenal::arms(D, *f)) if (a->id == f->gun || whence(g, {a->needs}, a->from).now) for (int tanks = 1; tanks < 4; ++tanks) for (int armour = 0; armour < 3; ++armour) {
            arsenal::PlaneDraft t = u;
            t.engine = e->id, t.arms = a->id, t.tanks = uint8_t(tanks), t.armour = uint8_t(armour);
            const arsenal::Plane m = arsenal::plane(D, id, t);
            if (!arsenal::wrong(D, id, t, m).empty() || m.load > 980) continue;
            const double v = (arsenal::worth(m, o, f->duty) + 8) * std::pow(double(o.price) / m.price, 0.5) * (f->duty == arsenal::Fights ? 1.25 : 1) * std::pow(double(f->speed) / 400, 0.6);
            if (v > best) best = v, q.known = true, q.plane = t, from = f, made = m, was = o;
        }
    }
    if (!q.known || best < 10) { q.known = false; return; }
    const auto* e = D.aeroOf(id, q.plane.engine);
    const auto* a = D.armsOf(id, q.plane.arms);
    std::vector<std::string> what;
    if (e && e->id != from->engine) what.push_back("the " + e->name);
    if (a && a->id != from->gun) what.push_back(a->name);
    if (q.plane.armour) what.push_back(q.plane.armour == 1 ? "a plate behind the pilot" : "armour round pilot, engine and tanks");
    if (q.plane.tanks > 1) what.push_back(q.plane.tanks == 2 ? "larger tanks" : "a drop tank");
    std::string with;
    for (size_t i = 0; i < what.size(); ++i) with += (i ? i + 1 == what.size() ? " and " : ", " : "") + what[i];
    q.text = "Our " + from->name + " with " + with + (made.speed > was.speed + 5 ? say(" flies %d km/h instead of %d", made.speed, was.speed) : made.reach > was.reach + 40 ? say(" gets %d km there and back instead of %d", made.reach, was.reach) : made.punch > was.punch + 5 ? say(" fires %.1f kg in three seconds instead of %.1f", made.punch / 10.0, was.punch / 10.0) : std::string(" brings more of its crews home")) + say(", and is ready within %d months.", std::max(2, (made.days + 45) / 30));
}

// ---- The sheet ------------------------------------------------------------------------------------------------
void Ui::draftSheet(Paint& p, app::Game& g, Rect r) {
    auto& q = draft_;
    const float s = p.s, l = std::max(1.0f, s), x = r.x0, e = r.x1;
    p.head(x, r.y0 - 14 * s, "Drawing board", 32);
    float tx = x + p.headWidth("Drawing board", 32) + 34 * s;
    static const char* const kinds[] = {"Tank", "Aircraft", "Ship"};
    for (int i = 0; i < 3; ++i) {
        if ((i == 1 && g.war->drafting->frames.empty()) || (i == 2 && (!g.war->sea || g.war->landId(g.nation).empty()))) continue;
        const float tw = p.t.width(kinds[i], {15.5f * s, 0, 0, 0.012f, Text::Sign}) + 24 * s;
        const Rect b{tx, r.y0 - 36 * s, tx + tw, r.y0 - 9 * s};
        if (q.sort == i) p.t.box(b.x0, b.y0, b.x1, b.y1, kInk); else if (over(b)) p.t.box(b.x0, b.y0, b.x1, b.y1, alpha(kInk, 0.1f));
        p.sign(tx + 12 * s, b.y1 - 8.5f * s, kinds[i], 15.5f, q.sort == i ? kPaper : kInk);
        hots_.push_back({b, [this, &g, i] { draftOpen(g, i); }, {}, say("draft:sort:%d", i)});
        tx += tw + 3 * s;
    }
    p.t.box(x, r.y0, e, r.y0 + 2 * l, kInk);
    const Rect body{x, r.y0 + 12 * s, e, r.y1 - 50 * s};
    if (q.sort == Drawing::Tank) draftTank(p, g, body);
    else if (q.sort == Drawing::Plane) draftPlane(p, g, body);
    else if (q.sort == Drawing::Ship) draftShip(p, g, body);
    p.sign(x, r.y1 - 23 * s, q.sort == Drawing::Ship ? "What you sign is built and sailed as it stands here." : "What you sign is developed by one of your teams, built in our factories and fought with as it stands here.", 12.5f, kFaint);
    if (q.sort == Drawing::Ship) button(p, {e - 214 * s, r.y1 - 40 * s, e - 112 * s, r.y1 - 14 * s}, "To the yards", 0, false, [this] { draft_.open = draft_.naming = lab_.open = false, seaPage_ = true, seaTab_ = 4, sound::play(sound::Cue::Paper); }, kInk, "draft:yards");
    else button(p, {e - 214 * s, r.y1 - 40 * s, e - 112 * s, r.y1 - 14 * s}, "To Research", 0, false, [this] { draft_.open = draft_.naming = false, sound::play(sound::Cue::Paper); }, kInk, "draft:back");
    button(p, {e - 100 * s, r.y1 - 40 * s, e, r.y1 - 14 * s}, "Close", 0, false, [this] { draft_.open = draft_.naming = lab_.open = false, sound::play(sound::Cue::Slide); }, kInk, "draft:away");
}

// Its name, when it will be there, what stands in its way, and the signature.
void Ui::draftFoot(Paint& p, app::Game& g, Rect r, const std::string& no, int from, const std::vector<std::string>& needs, int days, int risk, const std::string& base, std::function<int()> sign) {
    auto& q = draft_;
    const auto& lab = g.war->lab;
    const float s = p.s, l = std::max(1.0f, s);
    const int c = g.war->science[g.nation] - 1;
    p.t.box(r.x0, r.y0, r.x1, r.y0 + l, alpha(kInk, 0.4f));
    const Rect field{r.x0, r.y0 + 8 * s, r.x0 + 236 * s, r.y0 + 34 * s};
    if (q.naming || over(field)) p.t.box(field.x0, field.y0, field.x1, field.y1, alpha(kBlue, q.naming ? 0.12f : 0.06f));
    p.t.box(field.x0, field.y1, field.x1, field.y1 + l, q.naming ? kBlue : alpha(kInk, 0.5f));
    p.sign(field.x0 + 4 * s, field.y1 - 7 * s, q.name, 18, q.naming ? kBlue : kInk);
    if (q.naming && std::fmod(time_, 1.0) < 0.55) { const float cx = field.x0 + 6 * s + p.t.width(q.name, {18 * s, 0, 0, 0.012f, Text::Sign}); p.t.box(cx, field.y0 + 4 * s, cx + 1.5f * l, field.y1 - 3 * s, kBlue); }
    p.sign(field.x1 - 4 * s, field.y1 - 7 * s, q.naming ? "Enter" : "Rename", 11.5f, kFaint, Right);
    hots_.push_back({field, [this] { auto& d = draft_; d.naming = !d.naming; if (d.naming) d.name.clear(), d.own = true; sound::play(sound::Cue::Pencil); }, {}, "draft:name"});
    // When.
    const Whence w = whence(g, needs, from);
    const bool free = lab.busy(c) < lab.teams(c);
    const int start = std::max(w.waits, lab.today()), whole = days + std::max(0, w.early - (start - lab.today())) * 6 / 10, again = std::min(whole / 4, 150);
    std::string when = "Ready between " +  month(start + whole * 94 / 100) + " and " + month(start + whole * 106 / 100 + (risk >= 80 ? again : 0) + 14) + ". " + (risk < 60 ? "Hardly anything can go wrong in the trials." : say("Fails in its trials 1 time in %d.", std::max(2, (1000 + risk / 2) / std::max(1, risk))));
    std::string why = w.waits ? "It has to wait for this: " + w.text + (w.early > start - lab.today() + 60 ? ". And part of it is before its time." : ". Your team begins as soon as it can.") : w.early > 60 ? "It is before its time: part of what it is made of has to be found first." : !free ? "All your teams are at work: it begins when one is free." : "One of your teams begins tomorrow.";
    const float tx = field.x1 + 18 * s, room = r.x1 - tx - 176 * s;
    float y = r.y0 + 20 * s;
    if (!no.empty()) for (auto& t : p.lines(no, 13.5f, room)) p.sign(tx, y, t, 13.5f, kRed), y += 16.5f * s;
    else { for (auto& t : p.lines(when, 13.5f, room)) p.sign(tx, y, t, 13.5f, kBlue), y += 16.5f * s; for (auto& t : p.lines(why, 12.5f, room)) p.sign(tx, y, t, 12.5f, w.now && free ? kFaint : kInk), y += 15 * s; }
    // In whose place.
    const Rect tick{r.x0, r.y0 + 44 * s, r.x0 + 14 * s, r.y0 + 58 * s};
    p.t.frame(tick.x0, tick.y0, tick.x1, tick.y1, l, kInk);
    if (q.instead) p.t.line(tick.x0 + 3 * s, tick.y0 + 7 * s, tick.x0 + 6 * s, tick.y1 - 3 * s, 1.8f * s, kBlue), p.t.line(tick.x0 + 6 * s, tick.y1 - 3 * s, tick.x1 - 2 * s, tick.y0 + 2 * s, 1.8f * s, kBlue);
    p.sign(tick.x1 + 7 * s, tick.y1 - 2.5f * s, fits(p, "Instead of the " + base, 12.5f, field.x1 - tick.x1 + 6 * s), 12.5f);
    hots_.push_back({{tick.x0, tick.y0 - 3 * s, field.x1, tick.y1 + 3 * s}, [this] { draft_.instead = !draft_.instead, sound::play(sound::Cue::Pencil); }, {}, "draft:instead"});
    if (over({tick.x0, tick.y0 - 3 * s, field.x1, tick.y1 + 3 * s})) hint_ = "The factories stand idle for two months while they change over, and the first pieces cost more work";
    const Rect go{r.x1 - 158 * s, r.y0 + 10 * s, r.x1, r.y0 + 46 * s};
    if (no.empty()) ticket(p, go, "Sign", s, [this, &g, sign] { if (sign() >= 0) { draft_.open = draft_.naming = draft_.own = false, draft_.name.clear(), changed(), sound::play(sound::Cue::Stamp); } }, "draft:sign");
    else p.t.frame(go.x0, go.y0, go.x1, go.y1, l, alpha(kInk, 0.25f)), p.sign((go.x0 + go.x1) / 2, (go.y0 + go.y1) / 2 + 5 * s, "Not like this", 14, kFaint, Centre);
}

// ---- A tank ---------------------------------------------------------------------------------------------------
void Ui::draftTank(Paint& p, app::Game& g, Rect b) {
    auto& q = draft_;
    auto& t = q.tank;
    const auto& D = *g.war->drafting;
    const std::string id = idOf(g);
    const arsenal::Hull* h = D.hull(id, t.hull);
    if (!h) { p.sign(b.x0, b.y0 + 20 * p.s, "This country has never built a tank.", 14); return; }
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(b.x0 + 392 * s), wide = mid - 24 * s;
    auto pick = [this](auto what) { return [this, what] { what(draft_.tank), sound::play(sound::Cue::Pencil); }; };
    float y = b.y0;
    auto head = [&](const char* word) { p.sign(b.x0, y + 9 * s, word, 12, kFaint); const float w = p.t.width(word, {12 * s, 0, 0, 0.012f, Text::Sign}); p.t.box(b.x0 + w + 8 * s, y + 5 * s, wide, y + 5 * s + l, alpha(kRule, 0.8f)), y += 16 * s; };
    auto say_ = [&](const Whence& w) { return w.now ? std::string() : w.waits ? "waits for " + w.text : w.text; };

    // The hull.
    head("Hull");
    std::vector<const arsenal::Hull*> hulls;
    for (auto& o : D.hulls) if (o.nation == id) hulls.push_back(&o);
    const int across = hulls.size() <= 4 ? 2 : 3;
    const float hw = (wide - b.x0 - 6 * s * float(across - 1)) / float(across);
    for (size_t i = 0; i < hulls.size(); ++i) {
        const auto& o = *hulls[i];
        const Whence w = whence(g, {o.needs}, o.from);
        const float x0 = b.x0 + (hw + 6 * s) * float(int(i) % across), y0 = y + 30 * s * float(int(i) / across);
        chip(p, {x0, y0, x0 + hw, y0 + 25 * s}, o.name, say("%.0f t", o.kg / 1000.0), o.id == t.hull, w.now ? 0 : 1, [this, &D, &o] { auto& d = draft_; d.tank = arsenal::usual(D, o); if (!d.own) d.name.clear(); sound::play(sound::Cue::Paper); }, "draft:hull:" + o.id, w.now ? "" : o.name + ": " + say_(w));
    }
    y += 30 * s * float((int(hulls.size()) + across - 1) / across) + 5 * s;

    // The gun: what it goes through at 500 m stands beside it.
    head("Gun, and the armour it pierces at 500 m");
    const bool turret = h->ring > 0 && t.purpose != arsenal::AntiTank;
    std::vector<const arsenal::Gun*> guns;
    for (auto& o : D.guns) if (o.nation == id || o.id == h->gun) guns.push_back(&o);
    std::stable_sort(guns.begin(), guns.end(), [](auto* a, auto* c) { return a->calibre != c->calibre ? a->calibre < c->calibre : a->pierce[1] < c->pierce[1]; });
    const float gw = (wide - b.x0 - 6 * s) / 2;
    for (size_t i = 0; i < guns.size(); ++i) {
        const auto& o = *guns[i];
        const Whence w = o.id == h->gun ? Whence{} : whence(g, {o.needs}, o.from);
        const bool in = arsenal::fits(*h, o, turret);
        const float x0 = b.x0 + (gw + 6 * s) * float(i % 2), y0 = y + 26 * s * float(i / 2);
        chip(p, {x0, y0, x0 + gw, y0 + 22 * s}, o.name, o.pierce[1] ? say("%d mm", o.pierce[1]) : "", o.id == t.gun, !in ? 2 : w.now ? 0 : 1, pick([&o](auto& d) { d.gun = o.id; }), "draft:gun:" + o.id,
            !in ? "Too great for the turret ring of this hull" + std::string(turret && arsenal::fits(*h, o, false) ? ": only without a turret" : "") : w.now ? "" : o.name + ": " + say_(w));
    }
    y += 26 * s * float((guns.size() + 1) / 2) + 5 * s;

    // The front.
    head("Front armour");
    const int less = arsenal::thicker(*h, t.front, -1), more = arsenal::thicker(*h, t.front, 1);
    nib(p, {b.x0, y, b.x0 + 24 * s, y + 22 * s}, 2, less < t.front ? std::function<void()>(pick([less](auto& d) { d.front = int16_t(less); })) : nullptr, "draft:front:less", "Thinner");
    nib(p, {wide - 24 * s, y, wide, y + 22 * s}, 3, more > t.front ? std::function<void()>(pick([more](auto& d) { d.front = int16_t(more); })) : nullptr, "draft:front:more", "Thicker");
    const Rect bar{b.x0 + 32 * s, y + 7 * s, wide - 86 * s, y + 15 * s};
    auto along = [&](int mm) { return bar.x0 + (bar.x1 - bar.x0) * std::min(1.0f, std::sqrt(float(mm) / 180)); };
    p.t.box(bar.x0, bar.y0, bar.x1, bar.y1, alpha(kInk, 0.12f)), p.t.box(bar.x0, bar.y0, along(t.front), bar.y1, alpha(kInk, 0.7f)), p.t.box(along(h->front), bar.y0 - 4 * s, along(h->front) + l, bar.y1 + 4 * s, kFaint);
    p.sign(wide - 32 * s, y + 16 * s, say("%d mm", int(t.front)), 15, t.front != h->front ? kBlue : kInk, Right);
    y += 29 * s;

    // Engine and running gear.
    head("Engine and running gear");
    const auto engines = arsenal::engines(D, *h);
    const float ew = (wide - b.x0 - 6 * s * float(std::max<size_t>(1, engines.size()) - 1)) / float(std::max<size_t>(1, engines.size()));
    for (size_t i = 0; i < engines.size(); ++i) {
        const auto& o = *engines[i];
        const Whence w = o.id == arsenal::usual(D, *h).engine ? Whence{} : whence(g, {o.needs}, o.from);
        const float x0 = b.x0 + (ew + 6 * s) * float(i);
        chip(p, {x0, y, x0 + ew, y + 22 * s}, o.name, say("%d hp", o.hp), o.id == t.engine, w.now ? 0 : 1, pick([&o](auto& d) { d.engine = o.id; }), "draft:engine:" + o.id, w.now ? o.name : o.name + ": " + say_(w));
    }
    y += 26 * s;
    chip(p, {b.x0, y, wide, y + 22 * s}, "Wider tracks and stronger springs", "", t.gear != 0, 0, pick([](auto& d) { d.gear = !d.gear; }), "draft:gear", "Better on soft ground, and it bears more; heavier, dearer, a little slower on the road");
    y += 29 * s;

    // Crew and radio.
    head(turret ? "Men in the turret, and radio" : "Radio");
    const float cw = (wide - b.x0 - 18 * s) / 4;
    if (turret) for (int n = 1; n <= 3; ++n) {
        const float x0 = b.x0 + (cw * 0.72f + 6 * s) * float(n - 1);
        static const char* const says[] = {"One man commands, loads and fires: half as many aimed shots", "One man loads: the commander still aims", "The commander only commands: the most shots, and he sees the enemy first"};
        chip(p, {x0, y, x0 + cw * 0.72f, y + 22 * s}, std::to_string(n), "", t.men == n, 0, pick([n](auto& d) { d.men = uint8_t(n); }), say("draft:men:%d", n), says[n - 1]);
    }
    const float rx = turret ? b.x0 + (cw * 0.72f + 6 * s) * 3 : b.x0;
    chip(p, {rx, y, wide, y + 22 * s}, "A radio in every tank", "", t.radio != 0, 0, pick([](auto& d) { d.radio = !d.radio; }), "draft:radio", "Every tank hears its leader, and not only his own platoon sees his flags");
    y += 29 * s;
    head("Meant for");
    for (int n = 0; n < 4; ++n) {
        const float x0 = b.x0 + (cw + 6 * s) * float(n);
        chip(p, {x0, y, x0 + cw, y + 22 * s}, kPurpose[n], "", t.purpose == n, 0, pick([n](auto& d) { d.purpose = uint8_t(n); }), say("draft:for:%d", n), kPurposeSays[n]);
    }

    // ---- What comes of it ----
    p.t.box(mid - 10 * s, b.y0, mid - 10 * s + l, b.y1, alpha(kInk, 0.25f));
    const float x = mid + 6 * s, e = b.x1;
    y = b.y0;
    const arsenal::TankDraft usual = arsenal::usual(D, *h);
    const arsenal::Tank m = arsenal::tank(D, id, t), was = arsenal::tank(D, id, usual);
    const arsenal::Gun *gun = D.gun(id, t.gun), *gun0 = D.gun(id, h->gun);
    const std::string no = arsenal::wrong(D, id, t, m);
    // His staff's own idea, until he has it on the board.
    draftThink(g);
    if (q.idea.known && !(q.idea.tank == t)) {
        const auto w = p.lines(q.idea.text, 13, e - x - 246 * s);
        const float high = std::max(34 * s, 10 * s + 15.5f * s * float(w.size()));
        p.t.box(x, y, e, y + high, alpha(kDraft, 0.09f)), p.t.box(x, y, x + 3 * s, y + high, kDraft);
        p.sign(x + 12 * s, y + 17 * s, "Your staff proposes", 13, kDraft);
        for (size_t i = 0; i < w.size(); ++i) p.sign(x + 142 * s, y + 17 * s + 15.5f * s * float(i), w[i], 13);
        button(p, {e - 92 * s, y + 6 * s, e - 8 * s, y + 28 * s}, "Look at it", 0, false, [this] { draft_.tank = draft_.idea.tank; if (!draft_.own) draft_.name.clear(); sound::play(sound::Cue::Paper); }, kDraft, "draft:idea");
        y += high + 8 * s;
    }
    arsenal::Foe foe;
    int whose = -1;
    const bool met = g.war->known_of(g.nation, foe, &whose) >= 0;
    const float foot = b.y1 - 66 * s, low = foot - 206 * s;
    const Rect sheet{x, y, e, low};
    const Outline to = outlineOf(*h, *gun, t, m);
    q.shown.follow(to, q.fresh || !moves_ ? 1 : std::min(1.0f, p.v.dt * 9)), q.fresh = false;
    const Outline before = outlineOf(*h, *gun0, usual, was);
    blueprint(p, sheet, q.shown, kDraft, true, t == usual ? nullptr : &before);
    if (q.name.empty() && !q.naming) for (auto& n : customs(id, m.kg, calendar::dateOf(g.war->hour / 24).year)) if (q.name = g.war->named(g.nation, n); q.name == n) break;
    p.sign(sheet.x0 + 12 * s, sheet.y0 + 20 * s, q.name, 16, kDraft);
    p.sign(sheet.x0 + 12 * s, sheet.y0 + 36 * s, "on the hull of the " + h->name, 12, alpha(kDraft, 0.8f));
    p.sign(sheet.x1 - 12 * s, sheet.y0 + 20 * s, tonnes(m.kg), 16, kDraft, Right);
    p.sign(sheet.x1 - 12 * s, sheet.y0 + 36 * s, say("%d hp, %d men", m.hp, m.crew), 12, alpha(kDraft, 0.8f), Right);

    // The table: it, what it replaces, and the best of the others.
    const std::string they = met ? (whose >= 0 ? people(g.war->lab.data->countries[size_t(whose)].name) + " " : "") + foe.name : "";
    const float c1 = x + 292 * s, c2 = x + 430 * s, c3 = e, rowH = 17.5f * s;
    y = low + 20 * s;
    p.sign(c1, y, fits(p, q.name, 13, 140 * s), 13, kBlue, Right), p.sign(c2, y, fits(p, h->name, 13, 130 * s), 13, kInk, Right);
    if (met) p.sign(c3, y, fits(p, they, 13, e - c2 - 16 * s), 13, kRed, Right);
    p.t.box(x, y + 5 * s, e, y + 5 * s + l, alpha(kInk, 0.45f)), y += 5 * s;
    auto row = [&](const char* what, const std::string& a, const std::string& o, const std::string& f, int better) {       // better: 1 it is, -1 it is worse than what it replaces
        y += rowH;
        p.sign(x, y - 2 * s, what, 13), p.sign(c1, y - 2 * s, a, 13.5f, better > 0 ? kBlue : better < 0 ? kRed : kInk, Right), p.sign(c2, y - 2 * s, o, 13, kInk, Right), p.sign(c3, y - 2 * s, f, 13, kInk, Right);
        p.t.box(x, y + 2 * s, e, y + 2 * s + l, alpha(kRule, 0.45f));
    };
    auto sign = [](int a, int o, int least = 0) { return a > o + least ? 1 : a < o - least ? -1 : 0; };
    const auto& other = whose >= 0 ? g.war->lab.facts(whose, g.war->known_of(g.nation, foe)) : research::Facts{};
    row("Road and field", say("%d and %d km/h", m.road, m.cross), say("%d and %d", was.road, was.cross), other.road ? say("%d km/h", other.road) : "", sign(m.road + m.cross, was.road + was.cross, 1));
    if (met) row("Goes through the enemy's front", far(arsenal::through(m.pierce, foe.front)), far(arsenal::through(was.pierce, foe.front)), say("%d mm", foe.front), sign(arsenal::through(m.pierce, foe.front), arsenal::through(was.pierce, foe.front)));
    const int hit = met ? arsenal::through(foe.pierce, m.front) : 0, hit0 = met ? arsenal::through(foe.pierce, was.front) : 0;
    if (met) row("He goes through ours", far(hit), far(hit0), say("%d mm at 500 m", foe.pierce[1]), sign(hit0, hit));
    if (!met) row("Goes through at 500 m", say("%d mm", m.pierce[1]), say("%d", was.pierce[1]), "", sign(m.pierce[1], was.pierce[1])), row("Front armour", say("%d mm", m.front), say("%d", was.front), "", sign(m.front, was.front));
    row("Of 100 on a march of 200 km", say("%d fall out", m.stands), std::to_string(was.stands), "", sign(was.stands, m.stands, 0));
    row("Petrol for 100 km", say("%d litres", m.litres), std::to_string(was.litres), "", sign(was.litres, m.litres, 4));
    row("Steel, and hours of work", tonnes(m.steel) + ", " + thousands(m.hours), tonnes(was.steel) + ", " + thousands(was.hours), "", sign(was.hours, m.hours, 400));
    // Ten against ten.
    if (met) {
        y += 9 * s;
        auto team = [&](float tx, int left, uint32_t ink) { for (int i = 0; i < 10; ++i) { const float u = tx + 14.5f * s * float(i), v = y + 9 * s; const uint32_t k = i < left ? ink : alpha(ink, 0.25f); p.t.box(u, v, u + 11 * s, v + 4.5f * s, k), p.t.box(u + 3 * s, v - 3.5f * s, u + 7.5f * s, v, k), p.t.box(u + 7 * s, v - 2.4f * s, u + 12.5f * s, v - 1.2f * s, k); if (i >= left) p.t.line(u, v - 4 * s, u + 11 * s, v + 5 * s, 1.2f * s, kRed); } };
        const Rect dist{x, y - 1 * s, x + 150 * s, y + 18 * s};
        const std::string words = say("Ten on ten at %s m", thousands(q.metres).c_str());
        p.sign(x, y + 13 * s, words, 13, over(dist) ? kBlue : kInk);
        hots_.push_back({dist, [this] { auto& d = draft_; d.metres = d.metres == 500 ? 1000 : d.metres == 1000 ? 300 : 500, sound::play(sound::Cue::Pencil); }, {}, "draft:metres"});
        if (over(dist)) hint_ = "At another distance: 300, 500 or 1,000 m";
        const arsenal::Duel a = arsenal::duel(m, foe, q.metres), o = arsenal::duel(was, foe, q.metres);
        team(x + 160 * s, a.ours, kBlue), team(x + 322 * s, a.theirs, kRed);
        p.sign(x + 484 * s, y + 13 * s, fits(p, say("%d of ours left, %d of theirs, after %d min", a.ours, a.theirs, a.minutes), 12.5f, e - x - 484 * s), 12.5f);
        y += 21 * s;
        p.sign(x + 160 * s, y + 9 * s, say("The %s: %d left, %d of theirs, after %d min.", h->name.c_str(), o.ours, o.theirs, o.minutes), 12, kFaint);
    } else y += 20 * s, p.sign(x, y, "We know of nobody else's tanks yet: nothing to measure it against.", 12.5f, kFaint);

    const auto needs = arsenal::needs(D, id, t);
    draftFoot(p, g, {x, foot, e, b.y1}, no, m.from, needs, m.days, m.risk, h->name, [this, &g, t, m, was, h, gun, needs, foe, met, to] {
        Drawing a;
        a.sort = Drawing::Tank, a.nation = g.nation, a.name = draft_.name.empty() ? h->name + " B" : draft_.name, a.base = h->design, a.vehicle = h->vehicle, a.look = m.turret ? h->look : h->casemate, a.needs = needs, a.instead = draft_.instead;
        a.line = std::string(m.turret ? "The " + h->name + " with the " : "The hull of the " + h->name + ", without a turret, with the ") + gun->name + say(", %d mm in front, %.0f tonnes.", m.front, m.kg / 1000.0);
        a.tank = t, a.is = m, a.range = gun->range, a.minutes = gun->minutes, a.noise = int(gun->noise * 1000), a.shell = int(gun->shell * 1000), a.velocity = gun->velocity, a.smoke = gun->smoke;
        arsenal::Foe against = foe;
        if (!met) against = {"", {40, 34, 27}, 25, 15};         // nobody is known: a tank of the day
        a.worth = arsenal::worth(m, was, against), a.usual = was.stands, a.sketch = to.text();
        const int n = g.war->sign(std::move(a));
        if (n >= 0) {
            lab_.tab = 1 + research::Tanks, lab_.chosen = g.war->programmeOf(n);
            auto& d = g.war->arms[size_t(n)];
            g.report("signed: " + d.name);
        }
        return n;
    });
}

// ---- An aircraft ----------------------------------------------------------------------------------------------
namespace {
const char* const kDuty[] = {"Fighter", "Long range", "Army support", "Bomber"};
const char* const kDutySays[] = {"Over our own land and our own troops: speed, climb and guns", "Goes with the bombers, or hunts far behind the front", "Bombs and guns where the army fights: armour brings it home", "Towns, harbours, railways: how much it carries, and how far"};
Outline outlineOf(const arsenal::Frame& f, const arsenal::PlaneDraft& t, const arsenal::Plane& m) {
    Outline o;
    o.kind = Outline::Plane;
    o.v = {f.span, f.length, float(f.wing) / 10, float(m.engines), float(m.hp), float(m.punch), float(m.bombs), float(t.tanks), float(t.armour), 0, float(m.kg), 0};
    return o;
}
}  // namespace

// The land around its field, and how far it gets: pale land, darker where it is ours, red where an enemy or a stranger to be watched holds it.
void Ui::rangeMap(Paint& p, const app::Game& g, Rect r, int cell, int far, int was) {
    const auto& c = *g.war;
    const auto& G = *c.ground;
    const float s = p.s, l = std::max(1.0f, s);
    p.t.box(r.x0, r.y0, r.x1, r.y1, rgb(0xb9c9cf));
    const double span = std::max({far, was, 300}) * 2300.0, scale = span / double(r.y1 - r.y0);          // metres a pixel
    const double cx = G.mapX(cell), cy = G.mapY(cell);
    const float step = std::max(2.0f, float(int(3 * s)));
    for (float y = r.y0; y < r.y1; y += step) for (float x = r.x0, from = r.x0; x < r.x1;) {             // runs of one colour in a row
        auto ink = [&](float px) { const int k = G.cellAt(cx + double(px + step / 2 - (r.x0 + r.x1) / 2) * scale, cy - double(y + step / 2 - (r.y0 + r.y1) / 2) * scale); if (k < 0 || !G.land[size_t(k)]) return uint32_t(0); const uint8_t o = c.owner[size_t(k)]; return o == g.nation ? rgb(0xc9b98f) : o && c.enemies(g.nation, o) ? rgb(0xd8a79a) : rgb(0xe6dcc3); };
        const uint32_t k = ink(x);
        from = x;
        while (x < r.x1 && ink(x) == k) x += step;
        if (k) p.t.box(from, y, std::min(x, r.x1), std::min(y + step, r.y1), k);
    }
    const float mx = (r.x0 + r.x1) / 2, my = (r.y0 + r.y1) / 2;
    auto circle = [&](int km, uint32_t ink, float w, bool dashed) {
        const float rad = float(km * 1000.0 / scale);
        const int n = 72;
        for (int i = 0; i < n; ++i) if (!dashed || i % 2) { const float a = 6.2832f * float(i) / float(n), b = 6.2832f * float(i + 1) / float(n); const float ax = mx + rad * std::cos(a), ay = my + rad * std::sin(a), bx = mx + rad * std::cos(b), by = my + rad * std::sin(b); if (r.has(ax, ay) && r.has(bx, by)) p.t.line(ax, ay, bx, by, w * s, ink); }
    };
    // The great towns: those within the circle in ink, the others pale.
    std::vector<Rect> taken;
    auto towns = G.cities;
    std::stable_sort(towns.begin(), towns.end(), [](auto& a, auto& b) { return a.people > b.people; });
    int named = 0;
    for (auto& t : towns) if (t.people >= 250 && named < 9) {
        const double dx = G.mapX(t.cell) - cx, dy = G.mapY(t.cell) - cy;
        float x = mx + float(dx / scale), y = my - float(dy / scale);
        if (std::hypot(x - mx, y - my) < 12 * s) x = mx, y = my;         // it starts there
        const std::string name = campaign::english(t.name);
        const float w = p.t.width(name, {11 * s, 0, 0, 0.012f, Text::Sign});
        const Rect at{x - 3 * s, y - 9 * s, x + w + 8 * s, y + 6 * s};
        if (at.x0 < r.x0 || at.x1 > r.x1 || at.y0 < r.y0 || at.y1 > r.y1 || std::any_of(taken.begin(), taken.end(), [&](auto& q) { return at.x0 < q.x1 && at.x1 > q.x0 && at.y0 < q.y1 && at.y1 > q.y0; })) continue;
        const bool in = std::hypot(dx, dy) <= far * 1000.0;
        p.t.disc(x, y, 1.9f * s, in ? kInk : alpha(kInk, 0.45f), 0), p.sign(x + 5 * s, y + 4 * s, name, 11, in ? kInk : alpha(kInk, 0.5f)), taken.push_back(at), ++named;
    }
    circle(was, alpha(kInk, 0.6f), 1.2f, true), circle(far, kBlue, 2.0f, false);
    p.t.disc(mx, my, 3 * s, kBlue, 0);
    p.t.frame(r.x0, r.y0, r.x1, r.y1, l, alpha(kInk, 0.45f));
}

void Ui::draftPlane(Paint& p, app::Game& g, Rect b) {
    auto& q = draft_;
    auto& t = q.plane;
    const auto& D = *g.war->drafting;
    const std::string id = idOf(g);
    const auto frames = framesOf(g);
    draftThinkAir(g);
    if (t.frame.empty()) {                                      // what he can have today, first of all
        if (q.flies.known) t = q.flies.plane;
        else for (auto* f : frames) if (t.frame.empty() || whence(g, {f->needs}, f->from).now) { t = arsenal::usual(*f), t.armour = std::max<uint8_t>(t.armour, 1); if (whence(g, {f->needs}, f->from).now) break; }        // with a plate behind the pilot, so that it is something new
    }
    const arsenal::Frame* f = D.frame(id, t.frame);
    if (!f) { p.sign(b.x0, b.y0 + 20 * p.s, "This country buys its aircraft abroad.", 14); return; }
    const float s = p.s, l = std::max(1.0f, s), mid = std::floor(b.x0 + 392 * s), wide = mid - 24 * s;
    auto pick = [this](auto what) { return [this, what] { what(draft_.plane), sound::play(sound::Cue::Pencil); }; };
    float y = b.y0;
    auto head = [&](const char* word) { p.sign(b.x0, y + 9 * s, word, 12, kFaint); const float w = p.t.width(word, {12 * s, 0, 0, 0.012f, Text::Sign}); p.t.box(b.x0 + w + 8 * s, y + 5 * s, wide, y + 5 * s + l, alpha(kRule, 0.8f)), y += 16 * s; };
    auto grid = [&](size_t n, int across, float high, auto each) { const float w = (wide - b.x0 - 6 * s * float(across - 1)) / float(across); for (size_t i = 0; i < n; ++i) { const float x0 = b.x0 + (w + 6 * s) * float(int(i) % across), y0 = y + (high + 4) * s * float(int(i) / across); each(i, Rect{x0, y0, x0 + w, y0 + high * s}); } y += (high + 4) * s * float((int(n) + across - 1) / across) + 5 * s; };

    head("Airframe");
    grid(frames.size(), 2, 25, [&](size_t i, Rect r) { const auto& o = *frames[i]; const Whence w = whence(g, {o.needs}, o.from); chip(p, r, o.name, say("%d km/h", o.speed), o.id == t.frame, w.now ? 0 : 1, [this, &o] { auto& d = draft_; d.plane = arsenal::usual(o); if (!d.own) d.name.clear(); sound::play(sound::Cue::Paper); }, "plane:frame:" + o.id, w.now ? "" : o.name + ": " + (w.waits ? "waits for " : "") + w.text); });
    head(f->engines == 1 ? "Engine" : f->engines == 2 ? "Engines, two of them" : f->engines == 3 ? "Engines, three of them" : "Engines, four of them");
    const auto engines = arsenal::engines(D, *f);
    grid(engines.size(), 2, 22, [&](size_t i, Rect r) { const auto& o = *engines[i]; const Whence w = o.id == f->engine ? Whence{} : whence(g, {o.needs}, o.from); chip(p, r, o.name, say("%d hp", o.hp), o.id == t.engine, w.now ? 0 : 1, pick([&o](auto& d) { d.engine = o.id; }), "plane:engine:" + o.id, w.now ? "" : o.name + ": " + (w.waits ? "waits for " : "") + w.text); });
    head("Guns");
    const auto arms = arsenal::arms(D, *f);
    grid(arms.size(), 1, 21, [&](size_t i, Rect r) { const auto& o = *arms[i]; const Whence w = o.id == f->gun ? Whence{} : whence(g, {o.needs}, o.from); chip(p, r, o.name, say("%.1f kg in 3 seconds", o.punch / 10.0), o.id == t.arms, w.now ? 0 : 1, pick([&o](auto& d) { d.arms = o.id; }), "plane:arms:" + o.id, w.now ? "" : o.name + ": " + (w.waits ? "waits for " : "") + w.text); });
    head("Bombs");
    const int step = f->carries > 2000 ? 500 : f->carries > 700 ? 250 : 125;
    nib(p, {b.x0, y, b.x0 + 24 * s, y + 22 * s}, 2, t.bombs > 0 ? std::function<void()>(pick([step](auto& d) { d.bombs = int16_t(std::max(0, d.bombs - step)); })) : nullptr, "plane:bombs:less", "Fewer");
    nib(p, {wide - 24 * s, y, wide, y + 22 * s}, 3, t.bombs + step <= f->carries * 5 / 4 ? std::function<void()>(pick([step](auto& d) { d.bombs = int16_t(d.bombs + step); })) : nullptr, "plane:bombs:more", "More");
    const Rect bar{b.x0 + 32 * s, y + 7 * s, wide - 104 * s, y + 15 * s};
    auto along = [&](int kg) { return bar.x0 + (bar.x1 - bar.x0) * std::min(1.0f, float(kg) / float(std::max(1, f->carries * 5 / 4))); };
    p.t.box(bar.x0, bar.y0, bar.x1, bar.y1, alpha(kInk, 0.12f)), p.t.box(bar.x0, bar.y0, along(t.bombs), bar.y1, alpha(kInk, 0.7f)), p.t.box(along(f->bombs), bar.y0 - 4 * s, along(f->bombs) + l, bar.y1 + 4 * s, kFaint);
    p.sign(wide - 32 * s, y + 16 * s, t.bombs ? thousands(t.bombs) + " kg" : "none", 14, t.bombs != f->bombs ? kBlue : kInk, Right);
    y += 29 * s;
    head("Petrol");
    static const char* const tanks[] = {"Small tanks", "As it is", "Large tanks", "Drop tank"};
    grid(4, 4, 22, [&](size_t i, Rect r) { chip(p, r, tanks[i], "", t.tanks == i, 0, pick([i](auto& d) { d.tanks = uint8_t(i); }), say("plane:tanks:%zu", i), i == 0 ? "Lighter, quicker, and soon at home again" : i == 3 ? "Large tanks, and one under the belly that is dropped when it comes to a fight" : ""); });
    head("Armour");
    static const char* const armour[] = {"None", "Behind the pilot", "Pilot, engine, tanks"};
    grid(3, 3, 22, [&](size_t i, Rect r) { chip(p, r, armour[i], "", t.armour == i, 0, pick([i](auto& d) { d.armour = uint8_t(i); }), say("plane:armour:%zu", i)); });
    head("Meant for");
    grid(4, 4, 22, [&](size_t i, Rect r) { chip(p, r, kDuty[i], "", t.duty == i, 0, pick([i](auto& d) { d.duty = uint8_t(i); }), say("plane:for:%zu", i), kDutySays[i]); });

    // ---- What comes of it ----
    p.t.box(mid - 10 * s, b.y0, mid - 10 * s + l, b.y1, alpha(kInk, 0.25f));
    const float x = mid + 6 * s, e = b.x1, foot = b.y1 - 66 * s, low = foot - 200 * s;
    float top = b.y0;
    if (q.flies.known && !(q.flies.plane == t)) {
        const auto w = p.lines(q.flies.text, 13, e - x - 246 * s);
        const float high = std::max(34 * s, 10 * s + 15.5f * s * float(w.size()));
        p.t.box(x, top, e, top + high, alpha(kDraft, 0.09f)), p.t.box(x, top, x + 3 * s, top + high, kDraft), p.sign(x + 12 * s, top + 17 * s, "Your staff proposes", 13, kDraft);
        for (size_t i = 0; i < w.size(); ++i) p.sign(x + 142 * s, top + 17 * s + 15.5f * s * float(i), w[i], 13);
        button(p, {e - 92 * s, top + 6 * s, e - 8 * s, top + 28 * s}, "Look at it", 0, false, [this] { draft_.plane = draft_.flies.plane; if (!draft_.own) draft_.name.clear(); sound::play(sound::Cue::Paper); }, kDraft, "plane:idea");
        top += high + 8 * s;
    }
    const arsenal::PlaneDraft usual = arsenal::usual(*f);
    const arsenal::Plane m = arsenal::plane(D, id, t), was = arsenal::plane(D, id, usual);
    const std::string no = arsenal::wrong(D, id, t, m);
    const float cut_ = std::floor(x + (e - x) * 0.54f);
    const Rect sheet{x, top, cut_ - 8 * s, low};
    const Outline to = outlineOf(*f, t, m), before = outlineOf(*f, usual, was);
    q.shown.follow(to, q.fresh || !moves_ ? 1 : std::min(1.0f, p.v.dt * 9)), q.fresh = false, q.shown.v[Outline::Engines] = to.v[Outline::Engines];
    blueprint(p, sheet, q.shown, kDraft, true, t == usual ? nullptr : &before);
    if (q.name.empty() && !q.naming) q.name = g.war->named(g.nation, f->name + (id == "GB" ? " II" : id == "SU" ? "M" : id == "FR" ? " bis" : " B"));
    p.sign(sheet.x0 + 12 * s, sheet.y0 + 20 * s, fits(p, q.name, 16, (sheet.x1 - sheet.x0) * 0.62f), 16, kDraft), p.sign(sheet.x1 - 12 * s, sheet.y0 + 20 * s, tonnes(m.kg), 14, kDraft, Right);
    // Its field: one of our squadrons that would fly it.
    const bool bomber = t.duty == arsenal::Bombs;
    int cell = -1;
    for (auto& w : g.war->wings) if (w.nation == g.nation && w.cell >= 0 && (cell < 0 || w.role == (bomber ? campaign::Role::Bomber : t.duty == arsenal::Strikes ? campaign::Role::Dive : campaign::Role::Fighter))) { cell = w.cell; if (w.role == (bomber ? campaign::Role::Bomber : t.duty == arsenal::Strikes ? campaign::Role::Dive : campaign::Role::Fighter)) break; }
    if (cell < 0) for (auto& t2 : g.war->ground->cities) if (t2.capital && t2.country == g.nation) cell = t2.cell;
    const int far = arsenal::reachOf(m, bomber), far0 = arsenal::reachOf(was, bomber);
    if (cell >= 0) rangeMap(p, g, {cut_, top, e, low}, cell, far, far0), p.sign(cut_ + 8 * s, low - 8 * s, say("%d km from its field", far), 12.5f, kBlue, Left, kHalo);

    // The fastest of the others that he has heard of.
    const auto& lab = g.war->lab;
    const int me = lab.led;
    int speed = 0, by = -1, prog = -1, hits = 0, reach = 0;
    for (int o = 0; o < int(lab.data->countries.size()); ++o) if (o != me && !lab.friends(me, o)) for (auto& h : lab.haves(o)) if (lab.knows(o, h.programme) && lab.data->programmes[size_t(h.programme)].field == research::Aircraft) { const auto& F = lab.facts(o, h.programme); if (F.speed > speed && (F.bombs > 0) == bomber) speed = F.speed, by = o, prog = h.programme, hits = F.bombs, reach = F.reach; }
    const float c1 = x + 292 * s, c2 = x + 430 * s, c3 = e, rowH = 17.5f * s;
    y = low + 20 * s;
    p.sign(c1, y, fits(p, q.name, 13, 140 * s), 13, kBlue, Right), p.sign(c2, y, fits(p, f->name, 13, 130 * s), 13, kInk, Right);
    if (by >= 0) p.sign(c3, y, fits(p, people(lab.data->countries[size_t(by)].name) + " " + lab.title(by, prog), 13, e - c2 - 16 * s), 13, kRed, Right);
    p.t.box(x, y + 5 * s, e, y + 5 * s + l, alpha(kInk, 0.45f)), y += 5 * s;
    auto row = [&](const char* what, const std::string& a, const std::string& o, const std::string& z, int better) { y += rowH, p.sign(x, y - 2 * s, what, 13), p.sign(c1, y - 2 * s, a, 13.5f, better > 0 ? kBlue : better < 0 ? kRed : kInk, Right), p.sign(c2, y - 2 * s, o, 13, kInk, Right), p.sign(c3, y - 2 * s, z, 13, kInk, Right), p.t.box(x, y + 2 * s, e, y + 2 * s + l, alpha(kRule, 0.45f)); };
    auto sign = [](int a, int o, int least = 0) { return a > o + least ? 1 : a < o - least ? -1 : 0; };
    auto up = [](int climb) { return say("%d min", std::max(3, int(std::lround(5000.0 / std::max(1.0, climb / 10.0 * 0.78) / 60)))); };
    row("Speed", say("%d km/h", m.speed), std::to_string(was.speed), speed ? say("%d km/h", speed) : "", sign(m.speed, was.speed, 2));
    row("Climbs to 5,000 m in", up(m.climb), up(was.climb), "", up(m.climb) == up(was.climb) ? 0 : sign(m.climb, was.climb));
    row("There and back", thousands(m.reach) + " km", thousands(was.reach), reach ? thousands(reach) + " km" : "", sign(m.reach, was.reach, 10));
    row("In three seconds it fires", say("%.1f kg", m.punch / 10.0), say("%.1f", was.punch / 10.0), "", sign(m.punch, was.punch));
    if (m.bombs || was.bombs) row("Bombs", thousands(m.bombs) + " kg", thousands(was.bombs), hits ? thousands(hits) + " kg" : "", sign(m.bombs, was.bombs));
    row("Of ten that are hit come home", say("%d", 5 + m.armour * 10 / 1000 + (m.armour > 200)), "5", "", m.armour > 0 ? 1 : 0);
    row("Of 100 crash in a month", std::to_string(m.losses), std::to_string(was.losses), "", sign(was.losses, m.losses));
    row("Light metal, and hours of work", tonnes(m.aluminium) + ", " + thousands(m.hours), tonnes(was.aluminium) + ", " + thousands(was.hours), "", sign(was.hours, m.hours, 400));

    draftFoot(p, g, {x, foot, e, b.y1}, no, m.from, arsenal::needs(D, id, t), m.days, m.risk, f->name, [this, &g, t, m, was, f, to, id] {
        Drawing a;
        a.sort = Drawing::Plane, a.nation = g.nation, a.name = draft_.name.empty() ? f->name + " B" : draft_.name, a.base = f->design, a.vehicle = a.look = f->name, a.needs = arsenal::needs(*g.war->drafting, id, t), a.instead = draft_.instead;
        const auto* n = g.war->drafting->aeroOf(id, t.engine);
        a.line = "The " + f->name + " with the " + (n ? n->name : "") + say(", %d km/h, %d km there and back.", m.speed, m.reach);
        a.plane = t, a.flies = m, a.metal = m.aluminium, a.sketch = to.text(), a.worth = arsenal::worth(m, was, t.duty);
        const int k = g.war->sign(std::move(a));
        if (k >= 0) lab_.tab = 1 + research::Aircraft, lab_.chosen = g.war->programmeOf(k), g.report("signed: " + g.war->arms[size_t(k)].name);
        return k;
    });
}
}  // namespace ui
