// What a battle is for: the order from above, what is known of the enemy, the ground on the way, and by when. It lies on the
// table when the player goes down to a fight, and comes back with a click on the battle's name.
#include "ui.hpp"
#include <map>

namespace ui {
using namespace sim;
constexpr float kEdge = 12;

int Ui::briefed(const app::Game& g) const {
    const auto& all = g.now()->headquarters;
    if (brief_ >= 0 && size_t(brief_) < all.size() && ownStaff(g, brief_)) return brief_;
    for (size_t i = 0; i < all.size(); ++i) if (ownStaff(g, int(i))) return int(i);
    return -1;
}

// The way from the middle of its troops to the goal: "It is 6 km, 2 km of it through woods, and there is water to cross."
static std::string way(const Battle& b, const Headquarters& h) {
    double x = 0, y = 0, n = 0;
    for (int k : h.battalions) for (int i : b.battalions[size_t(k)].companies)
        if (auto& c = b.companies[size_t(i)]; !c.gone() && types[c.type].branch != Branch::Artillery) x += c.x / 10.0, y += c.y / 10.0, ++n;
    if (!n) return "";
    x /= n, y /= n;
    const double d = std::hypot(h.goalX - x, h.goalY - y);
    if (d < 700) return "";
    double in[4] = {};
    const int steps = std::max(8, int(d / 50));
    bool wet = false;
    for (int i = 0; i <= steps; ++i) {
        const Cover c = b.ground.coverAt(int32_t(x + (h.goalX - x) * i / steps), int32_t(y + (h.goalY - y) * i / steps));
        in[c] += d / steps, wet |= c == Water;
    }
    auto km = [](double m) { return m < 950 ? say("%d m", int(std::lround(m / 100)) * 100) : say("%.0f km", m / 1000); };
    std::string s = "It is " + km(d) + " from the middle of our troops";
    if (in[Wood] > 300) s += ", " + km(in[Wood]) + " of it through woods";
    if (in[Buildings] > 200) s += in[Wood] > 300 ? " and " + km(in[Buildings]) + " between houses" : ", " + km(in[Buildings]) + " of it between houses";
    if (wet) s += ", and there is water to cross";
    return s + ".";
}
static std::string many(int n, const char* one, const char* more) {
    static const char* const word[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"};
    return (n <= 12 ? std::string(word[n]) : std::to_string(n)) + " " + (n == 1 ? one : more);
}
// Only what our side knows, whoever stands there.
static std::string enemy(const Battle& b, Side ours) {
    std::map<Branch, int> seen;
    int dim = 0;
    for (auto& c : b.companies) if (c.side != ours && !c.gone()) { if (c.knownTick >= 0 && c.knownAs >= 0) ++seen[types[c.knownAs].branch]; else if (c.seen >= 300) ++dim; }
    int foot = 0, guns = 0, tanks = 0, horse = 0, other = 0;
    for (auto [k, n] : seen) (k == Branch::Rifle || k == Branch::MotorRifle ? foot : k == Branch::Cavalry ? horse : k == Branch::Artillery ? guns : k == Branch::Tank ? tanks : other) += n;
    std::vector<std::string> l;
    if (foot) l.push_back(many(foot, "rifle company", "rifle companies"));
    if (horse) l.push_back(many(horse, "squadron", "squadrons"));
    if (tanks) l.push_back(many(tanks, "tank company", "tank companies"));
    if (guns) l.push_back(many(guns, "battery", "batteries"));
    if (other) l.push_back(many(other, "other company", "other companies"));
    if (dim) l.push_back(many(dim, "not made out", "not made out"));
    if (l.empty()) return "Nothing has been seen of the enemy yet.";
    std::string s = "Seen of the enemy: ";
    for (size_t i = 0; i < l.size(); ++i) s += (i == 0 ? "" : i + 1 == l.size() ? " and " : ", ") + l[i];
    return s + ".";
}

std::string Ui::task(const app::Game& g, const Headquarters& h) const {
    const std::string goal = words_.goal(g, h.goalX, h.goalY);
    const int now = g.now()->tick, days = h.end / 1440 - now / 1440;
    std::string s = (h.mission == Mission::Attack ? "Take " : h.mission == Mission::Withdraw ? "Go back to " : "Keep the enemy from ") + goal;
    if (h.end > now) s += (h.mission == Mission::Attack ? " by " : " until ") + clock(h.end) + (days == 0 ? "" : days == 1 ? " tomorrow" : say(" in %d days", days));
    if (h.start > now + 5) s += ", not before " + clock(h.start);
    return s + ".";
}

void Ui::briefSheet(Paint& p, app::Game& g) {
    const int at = briefed(g);
    if (at < 0) { briefing_ = false; return; }
    const Battle& b = *g.before();
    const Headquarters& h = g.now()->headquarters[size_t(at)];
    const float s = p.s, line = std::max(1.0f, s), w = 440 * s, inner = w - 32 * s;
    std::string from, above;                                    // who gave the order, and what he is about himself
    if (g.war) for (auto& u : g.war->units) if (u.nation == g.nation && u.name == h.name && u.hq >= 0) {
        const auto& q = g.war->hqs[size_t(u.hq)];
        from = q.name.substr(0, q.name.find(" (")), above = from + ": " + doing(g, u.hq);
        if (!q.commander.empty()) from += ", " + q.commander;
        break;
    }
    int men = 0, tanks = 0, guns = 0, foot = 0, horse = 0;
    for (int k : h.battalions) for (int i : b.battalions[size_t(k)].companies) {
        const Company& c = b.companies[size_t(i)];
        if (c.gone()) continue;
        const Branch kind = types[c.type].branch;
        men += c.men, foot += kind == Branch::Rifle || kind == Branch::MotorRifle, horse += kind == Branch::Cavalry;
        if (kind == Branch::Artillery) guns += c.arms[0];
        if (kind == Branch::Tank) tanks += c.vehiclesRunning();
    }
    std::string with = "We have " + thousands(men) + " men, " + many(foot, "rifle company", "rifle companies");
    if (horse) with += ", " + many(horse, "squadron", "squadrons");
    if (tanks) with += ", " + std::to_string(tanks) + " tanks";
    if (guns) with += ", " + std::to_string(guns) + " guns";
    std::vector<std::pair<std::string, uint32_t>> body;
    float tall = 0;
    auto add = [&](const std::string& text, uint32_t ink) {
        if (text.empty()) return;
        for (auto& q : p.wrap(text, 13.5f, inner)) body.push_back({q, ink}), tall += 16 * s;
        body.push_back({"", 0}), tall += 7 * s;
    };
    add(task(g, h), kBlue), add(above, kInk), add(way(b, h), kInk), add(enemy(b, g.player), kInk), add(with + ".", kInk);
    const float height = 54 * s + tall + 38 * s, x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h - kEdge * s - height);
    const Rect box{x0, y0, x0 + w, y0 + height};
    const Laid laid = lay(p, 17);
    p.sheet(box, 17);
    hots_.push_back({box, {}, {}});
    const float x = x0 + 16 * s, r = box.x1 - 16 * s;
    p.title(x, y0 + 27 * s, h.name.substr(0, h.name.find(" (")), 23, kInk, (r - x) * 0.55f), p.sign(r, y0 + 27 * s, from, 12.5f, kFaint, Right);
    p.t.box(x, y0 + 36 * s, r, y0 + 36 * s + line, alpha(kInk, 0.6f));
    float y = y0 + 56 * s;
    for (auto& [t, ink] : body) { if (!t.empty()) p.type(x, y, t, 13.5f, ink); y += (t.empty() ? 7 : 16) * s; }
    y = box.y1 - 36 * s;
    std::vector<int> ours;
    for (size_t i = 0; i < g.now()->headquarters.size(); ++i) if (ownStaff(g, int(i))) ours.push_back(int(i));
    button(p, {x, y, x + 100 * s, y + 24 * s}, "The ground", 0, false, [&g, a = Spot{g.scene.x + h.goalX, g.scene.y + h.goalY}] { g.lookAt(a.x, a.y, 6000); }, kBlue, "brief:goal");
    if (ours.size() > 1) button(p, {x + 108 * s, y, x + 228 * s, y + 24 * s}, "The next division", 0, false, [this, ours, at] {
        const auto k = std::find(ours.begin(), ours.end(), at);
        brief_ = k + 1 == ours.end() ? ours[0] : *(k + 1);
    }, kBlue, "brief:next");
    button(p, {r - 90 * s, y, r, y + 24 * s}, "Close", 0, false, [this] { briefing_ = false; }, kInk, "brief:away");
}

// Where it all leads, on the map: a flag in our blue pencil, with the hour while the paper is out.
void Ui::drawGoals(Paint& p, app::Game& g) {
    for (size_t i = 0; i < g.now()->headquarters.size(); ++i) {
        const Headquarters& h = g.now()->headquarters[i];
        if (!ownStaff(g, int(i)) || (!h.goalX && !h.goalY) || h.end <= g.now()->tick) continue;
        const Pixel q = p.at({g.scene.x + h.goalX, g.scene.y + h.goalY});
        if (!q.ok) continue;
        const bool on = briefing_ && briefed(g) == int(i);
        const float s = p.s, a = on ? 1 : 0.6f;
        p.t.line(q.x, q.y, q.x, q.y - 26 * s, 4 * s, alpha(kHalo, 0.8f)), p.t.line(q.x, q.y, q.x, q.y - 26 * s, 2 * s, alpha(kBlue, a));
        p.t.box(q.x, q.y - 26 * s, q.x + 17 * s, q.y - 15 * s, alpha(kBlue, a));
        if (on) label(p, {{q.x, q.y - 34 * s, true}}, clock(h.end), kBlue, true);
    }
}
}  // namespace ui
