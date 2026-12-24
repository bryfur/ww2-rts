// Two things for a government that is at peace to do on the map, beside manoeuvres (exercise.cpp): ships on a visit to a harbour abroad, and field works round a place near a border. Only
// a player does either, so a war without one is what it was. Nothing of it is a number out of nothing: the ship sails there and is away from its harbour, lies there for five days and comes
// home; the works are the squares of src/campaign/quiet.cpp, take a hundred days, and cost guns, new divisions and the neighbour's calm.
#include "campaign.hpp"
#include "chancellery.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cmath>

namespace campaign {
namespace {
// Ours, all of them.
constexpr double kNear = 45000;                                 // metres from the click to a harbour
constexpr int kStrip = 5;                                       // squares: as far from a border works are dug in peace
std::string the(const std::string& n) { return n.starts_with("United ") || n.starts_with("Soviet ") || n == "Netherlands" ? "the " + n : n; }
constexpr int kDug = 480, kRound = 26, kDays = 100;             // thousandths of what a line can be; kilometres round the place; days
}  // namespace

// ---- A visit -----------------------------------------------------------------------------------------------------------
Campaign::Visit Campaign::visitTo(double x, double y) const {
    Visit v;
    if (!sea || !player || war(player)) return v.no = "Not while we are at war.", v;
    double far = kNear;
    for (size_t i = 0; i < sea.book->ports.size(); ++i) if (const auto& p = sea.book->ports[i]; !p.station) if (const double d = std::hypot(p.at.x - x, p.at.y - y); d < far) far = d, v.port = int(i);
    if (v.port < 0) return v.no = "Choose a harbour abroad.", v;
    const auto& p = sea.book->ports[size_t(v.port)];
    withShore([&](navy::Shore& s) { v.host = s.owner(p.at); });
    if (!v.host || v.host == player) return v.no = p.name + " is our own harbour. Choose one abroad.", v;
    if (nations[v.host].foes) return v.no = nations[v.host].name + " is at war: nobody visits it now.", v;
    v.place = p.name;
    navy::Task t;
    t.order = navy::Order::Move, t.port = v.port, t.until = navy::kVisit;
    int least = 1 << 30;
    for (size_t k = 0; k < sea.squadrons.size(); ++k) {
        const auto& q = sea.squadrons[k];
        if (q.nation != player || q.port < 0 || q.station >= 0 || q.ships.empty() || q.kind > navy::Kind::Cruiser || q.held || q.nextIn >= 0 || q.rest > hour + 24) continue;
        const auto r = considerSea(int(k), t);
        if (!r.ok) { if (v.no.empty()) v.no = "Our ships cannot go there: " + std::string(r.no) + "."; continue; }
        if (r.arrives + r.hours < least) least = r.arrives + r.hours, v.squadron = int(k), v.days = std::max(1, (r.arrives + r.hours + 12) / 24), v.ship = sea.ships[size_t(q.ships[0])].name;
    }
    if (v.squadron < 0) { if (v.no.empty()) v.no = "No cruiser or battleship of ours can be spared."; }
    else v.no.clear();
    return v;
}
bool Campaign::mayVisit() const {
    if (!sea || !player || war(player)) return false;
    bool ship = false;
    for (auto& q : sea.squadrons) if (q.nation == player && !q.ships.empty()) {
        if (q.task.until == navy::kVisit || (q.nextIn >= 0 && q.next.until == navy::kVisit)) return false;                     // one at a time
        ship |= q.port >= 0 && q.station < 0 && q.kind <= navy::Kind::Cruiser;
    }
    return ship;
}
bool Campaign::sendVisit(double x, double y, std::string* why) {
    const Visit v = mayVisit() ? visitTo(x, y) : Visit{};
    if (v.squadron < 0) { if (why) *why = v.no.empty() ? "Some of our ships are on a visit already." : v.no; return false; }
    navy::Task t;
    t.order = navy::Order::Move, t.port = v.port, t.until = navy::kVisit;
    const auto r = orderSea(v.squadron, t);
    if (!r.ok) { if (why) *why = "It cannot sail there: " + std::string(r.no) + "."; return false; }
    say(Event::Note, player, ground->cellAt(x, y), 1, "The " + v.ship + " sails on a visit to " + v.place, true);
    return true;
}
// They are there. A large ship says more than a small one, and whoever trusts us already is not won twice. Those who are asking something of the host at the time see it as well.
void Campaign::visited(int squadron, int port) {
    if (!cabinets || squadron < 0 || size_t(squadron) >= sea.squadrons.size()) return;
    const auto& q = sea.squadrons[size_t(squadron)];
    if (q.ships.empty() || q.nation != player) return;
    const auto& p = sea.book->ports[size_t(port)];
    uint8_t host = 0;
    withShore([&](navy::Shore& s) { host = s.owner(p.at); });
    const int cell = ground->cellAt(p.at.x, p.at.y), me = cabinets.power[player], him = cabinets.power[host];
    const std::string ship = sea.ships[size_t(q.ships[0])].name;
    std::string t = "The " + ship + " lies at " + p.name + " for five days, with flags, and open to visitors";
    if (me >= 0 && him >= 0) {
        const auto& d = *cabinets.data;
        const int size = q.kind < navy::Kind::Cruiser ? 5 : 3, wins = std::min(size, std::max(1, cabinets.states.alarm(him, me) / 40));
        std::string words = "alarm " + d.powers[size_t(him)].id + " -" + std::to_string(wins);
        t += ". " + the(nations[host].name) + " trusts us a little more";
        t[t.find(". ") + 2] = char(std::toupper(static_cast<unsigned char>(t[t.find(". ") + 2])));
        std::vector<std::string> sour;
        for (size_t i = 0; i < d.questions.size(); ++i) if (const auto& c = cabinets.states.crisis(int(i)); c.stage >= states::States::Talks && c.stage < states::States::Settled && d.questions[i].target == him && c.claimant >= 0 && c.claimant != me && c.claimant != him && cabinets.nation[size_t(c.claimant)]) {
            const std::string w = ";alarm " + d.powers[size_t(c.claimant)].id + " 3";
            if (words.find(w) == words.npos) words += w, sour.push_back(the(nations[cabinets.nation[size_t(c.claimant)]].name));
        }
        if (!sour.empty()) t += ", and " + sour[0] + (sour.size() > 1 ? " and others less" : " less");
        std::vector<states::Effect> l;
        std::string bad;
        if (states::effects(d, me, words, l, bad)) cabinets.states.carry(l);
    }
    say(Event::Note, player, cell, 2, t, true);
}

// ---- Works in peace ------------------------------------------------------------------------------------------------------
Campaign::Digging Campaign::digsAt(int cell) const {
    Digging o;
    if (!player || war(player)) return o.no = "Not while we are at war.", o;
    if (cell < 0 || size_t(cell) >= ground->size() || !ground->land[size_t(cell)] || law[size_t(cell)] != player || owner[size_t(cell)] != player) return o.no = "Choose a place in our own country.", o;
    int best = kStrip + 1;
    const int x0 = ground->x(cell), y0 = ground->y(cell);
    for (int dy = -kStrip; dy <= kStrip; ++dy) for (int dx = -kStrip; dx <= kStrip; ++dx) {
        const int x = x0 + dx, y = y0 + dy;
        if (x < 0 || y < 0 || x >= ground->w || y >= ground->h) continue;
        const int c = y * ground->w + x;
        if (const uint8_t n = owner[size_t(c)]; n && n != player && ground->land[size_t(c)] && !keeper(n)) if (const int far = std::max(std::abs(dx), std::abs(dy)); far < best) best = far, o.neighbour = n;
    }
    if (!o.neighbour) return o.no = "That is too far from a border.", o;
    int made = 0, all = 0;
    for (int c : ground->landCells) if (owner[size_t(c)] == player && std::hypot(ground->mapX(c) - ground->mapX(cell), ground->mapY(c) - ground->mapY(cell)) <= kRound * 1000.0) ++all, made += this->made(c, player) >= kDug * 9 / 10;
    if (all && made * 10 >= all * 7) return o.no = "There are works there already.", o;
    o.place = place(cell);
    return o;
}
bool Campaign::mayFortify() const { return player && !war(player) && cabinets && cabinets.power[player] >= 0 && !cabinets.states.awaits(states::Effect::Dig); }
bool Campaign::fortify(int cell, std::string* why) {
    auto no = [&](const std::string& w) { if (why) *why = w; return false; };
    if (!mayFortify()) return no("Our builders are at work elsewhere until those are done.");
    const Digging o = digsAt(cell);
    if (!o.no.empty()) return no(o.no);
    const auto& d = *cabinets.data;
    const int me = cabinets.power[player], him = cabinets.power[o.neighbour];
    double lon, lat;
    map::unproject(ground->mapX(cell), ground->mapY(cell), lon, lat);
    char at_[64];
    std::snprintf(at_, sizeof at_, "%.3f %.3f", lon, lat);
    const std::string town = townAt(cell).empty() ? o.place : townAt(cell);
    std::string words = "dig " + std::to_string(kDug) + " " + at_ + " " + std::to_string(kRound) + " " + town + " in " + std::to_string(kDays) + "d;pace " + d.powers[size_t(me)].id + " -7 for 2;dial floor.guns 94% for 2";
    if (him >= 0) words += ";alarm " + d.powers[size_t(him)].id + " 2;guard " + d.powers[size_t(him)].id + " 1";
    std::vector<states::Effect> l;
    std::string bad;
    if (!states::effects(d, me, words, l, bad)) return no("Nobody knows how: " + bad + ".");
    cabinets.states.carry(l);
    say(Event::Note, player, cell, 1, "Work begins on trenches, wire and concrete " + std::string(town.find(" of ") == town.npos ? "round " : "") + town, true);
    return true;
}
}  // namespace campaign
