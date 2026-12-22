// Companies that are not in the battle on the table: in another battle, or with a division that lines up, rests or marches.
// Pointing at one says who it is; clicking one puts its battle on the table, or chooses its division, which is who takes
// orders where no battle is fought.
#include "ui.hpp"
#include "sound/cue.hpp"

namespace ui {
using namespace sim;
using app::Stand;

const Stand* Ui::stand(const app::Game& g, int key) const {
    for (auto& s : g.stands) if (s.key == key) return &s;
    return nullptr;
}
static bool ours(const app::Game& g, const Stand& s, int company) {
    if (size_t(company) < s.nations.size()) return g.war ? g.war->friends(g.nation, s.nations[size_t(company)]) : s.nations[size_t(company)] == g.nation;
    return s.before->companies[size_t(company)].side == g.player;       // Germany's and Poland's
}
int Ui::divisionOf(const app::Game& g, const Stand& s, int company) const {
    int unit = s.key < Stand::kBattle ? s.key : -1;
    if (size_t(company) < s.ids.size() && s.ids[size_t(company)] >= 0) {
        const int who = s.ids[size_t(company)] / Stand::kIds;
        if (who < Stand::kTroops) unit = who;
    }
    return g.war && unit >= 0 && size_t(unit) < g.war->units.size() ? unit : -1;
}

// "6./1. Infantry": without the division, which stands beside it.
static std::string shortly(const app::Game& g, const Company& c, int unit) {
    if (unit < 0) return c.name;
    const std::string of = g.war->units[size_t(unit)].name.substr(0, g.war->units[size_t(unit)].name.find(" ("));
    const size_t i = c.name.find(" " + of);
    return i == std::string::npos ? c.name : c.name.substr(0, i);
}

// The topmost counter under the pointer, else whoever is drawn near it on the ground.
Ui::Other Ui::otherAt(app::View& v, const app::Game& g, float x, float y) const {
    auto there = [&](const app::Game::Shown& o) { const Stand* s = stand(g, o.stand); return s && s->before && size_t(o.mark.company) < s->before->companies.size(); };
    for (auto o = g.others.rbegin(); o != g.others.rend(); ++o) if (Rect{o->mark.x0, o->mark.y0, o->mark.x1, o->mark.y1}.has(x, y) && there(*o)) return {o->stand, o->mark.company};
    double gx = 0, gy = 0;
    if (v.camera.dist > 6000 || !v.pick(x, y, gx, gy)) return {};
    Other best;
    double near = 110;                                          // half a company's front
    for (auto& o : g.others) if (const double d = std::hypot(o.x - gx, o.y - gy); d < near && there(o)) near = d, best = {o.stand, o.mark.company};
    return best;
}

bool Ui::takeOther(app::Game& g, Other o, bool add) {
    const Stand* s = stand(g, o.stand);
    if (!s) return false;
    const int unit = divisionOf(g, *s, o.company);
    const bool own = ours(g, *s, o.company);
    if (s->fought && o.stand >= Stand::kBattle && !g.fights.empty()) {      // another battle: that one on the table, and him chosen there
        g.focus = o.stand, apart_ = false, want_ = own && size_t(o.company) < s->ids.size() ? s->ids[size_t(o.company)] : -1;
        sound::play(sound::Cue::Paper);
        return true;
    }
    if (unit < 0 || !(own ? !g.war->units[size_t(unit)].gone_() : sighted(unit) != nullptr)) return false;
    if (add && own && !g.formations.empty()) { if (std::find(g.formations.begin(), g.formations.end(), unit) == g.formations.end()) g.formations.push_back(unit); }
    else g.formations = {unit};
    apart_ = true, stood_ = o;
    g.report("company " + shortly(g, s->before->companies[size_t(o.company)], unit) + " of " + g.war->units[size_t(unit)].name);
    return true;
}
// After another battle has come to the table: the company clicked there.
void Ui::wanted(app::Game& g) {
    if (want_ < 0 || !g.now() || g.stands.empty()) return;
    const Stand& s = g.stands[0];
    if (s.key != g.focus) return;
    for (size_t i = 0; i < s.ids.size() && i < g.now()->companies.size(); ++i) if (s.ids[i] == want_) { select(g, {int(i)}, false); break; }
    want_ = -1;
}

// "3./Infantry 12: marching, 168 men." for the division's paper; nothing unless that company was clicked.
std::string Ui::standing(const app::Game& g, int unit) const {
    const Stand* s = stand(g, stood_.stand);
    if (!s || !s->before || size_t(stood_.company) >= s->before->companies.size() || divisionOf(g, *s, stood_.company) != unit || !ours(g, *s, stood_.company)) return "";
    const Company& c = s->before->companies[size_t(stood_.company)];
    return shortly(g, c, unit) + ": " + state(c) + say(", %d men.", c.men);
}
bool Ui::unfought(const app::Game& g, int unit) const {
    for (auto& s : g.stands) if (!s.fought && s.contact && s.key == unit) return true;
    return false;
}
// Whether our side does not know who that is: Game::Shown says so once the units layer works out what our troops see.
static bool vague(const auto& shown) { if constexpr (requires { shown.vague; }) return shown.vague; else return false; }
void Ui::otherTag(const app::Game& g, Other o, std::string& a, std::string& b, uint32_t& ink) const {
    const Stand* s = stand(g, o.stand);
    if (!s) return;
    const Company& c = s->before->companies[size_t(o.company)];
    const int unit = divisionOf(g, *s, o.company);
    if (ours(g, *s, o.company)) {
        a = shortly(g, c, unit), b = unit >= 0 ? g.war->units[size_t(unit)].name.substr(0, g.war->units[size_t(unit)].name.find(" (")) + ", " + state(c) : state(c);
        ink = kInk;
    } else {                                                    // of the others no more than is known
        const auto* k = unit >= 0 ? sighted(unit) : nullptr;
        bool dim = s->fought && c.seen < 600;
        for (auto& q : g.others) if (q.stand == o.stand && q.mark.company == o.company) dim |= vague(q);
        a = k && !k->name.empty() && !dim ? k->name.substr(0, k->name.find(" (")) : "Unidentified";
        ink = g.war && unit >= 0 && g.war->against(g.nation, g.war->units[size_t(unit)].nation) ? kRed : kInk;
    }
    if (!s->fought && s->contact) b += std::string(b.empty() ? "" : ", ") + "not fought company by company";
}
// The one clicked and the one pointed at.
void Ui::drawOthers(Paint& p, const app::Game& g) {
    auto ring = [&](Other k, float w, float a) {
        for (auto& o : g.others) if (o.stand == k.stand && o.mark.company == k.company) {
            const double r = std::max(125.0, 21 * p.s * p.metresPerPixel());
            p.stroke(p.ring({o.x, o.y}, r, r), w * p.s, w * p.s, {alpha(ours(g, *stand(g, k.stand), k.company) ? kBlue : kRed, a), alpha(kHalo, 0.85f), 1.5f * p.s, 0, false});
            return;
        }
    };
    if (stand(g, over_.stand)) ring(over_, 1.6f, 0.7f);
    if (stand(g, stood_.stand) && !g.formations.empty() && g.formations[0] == divisionOf(g, *stand(g, stood_.stand), stood_.company)) ring(stood_, 2.4f, 1);
}
}  // namespace ui
