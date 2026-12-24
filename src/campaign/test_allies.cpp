// Troops for an ally over the sea (allies.cpp) under anything that can happen in any order: requests, refusals, places, ships sunk, the coast across the water lost, the ally fallen, peace, another war, the
// enemy at home, saving and loading at any moment. After every hour: every division is in one place, on one ship or on one train, and its men add up; after every day: nobody belongs to two, a request has
// an answer, promises are counted: each is kept by a division told off or taken back in words, with a reason that is true; of the player's only what he has agreed to sails; a paper goes when its day or the
// ally is gone; a force at war has a stretch, or a reason to have none; with the enemy in their own country they go home; and after two months of peace nobody stands in an ally's land any more.
// Needs the map: WW2_DATA.   test_allies [SEED [DAYS]]
#include "campaign.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <string>
#include <thread>
using namespace campaign;

namespace {
struct Walk {
    std::string out, title;
    int bad = 0;
    uint64_t r = 1;
    int back = 0, kept = 0, taken = 0;                          // who was there and stands at home again; promises kept, and taken back
    int asks = 0, words = 0, saves = 0, sunk = 0, landings = 0, homes = 0, gone_ = 0, peaces = 0, falls = 0, most = 0, agreed = 0;
    int roll(int n) { r ^= r << 13, r ^= r >> 7, r ^= r << 17; return int(r % uint64_t(std::max(1, n))); }
    template <class... T> void tell(const char* f, T... v) { char b[3000]; if constexpr (sizeof...(v) == 0) out += f; else std::snprintf(b, sizeof b, f, v...), out += b; }
    template <class... T> void fail(const Campaign& c, const char* f, T... v) { if (++bad > 6) return; tell("FAIL  %s, %s %02d:00: ", title.c_str(), dateOf(c.hour / 24).c_str(), c.hour % 24), tell(f, v...), out += "\n"; }

    using Weighed = Campaign::Weighed;
    struct Before { State state; int men; int64_t gone; int lost, taken; bool voyage; };
    std::vector<Before> was;
    void remember(const Campaign& c) {
        was.resize(c.units.size());
        for (size_t i = 0; i < c.units.size(); ++i) { const auto* v = c.sea.voyage(int(i)); const auto& n = c.nations[c.units[i].nation]; was[i] = {c.units[i].state, c.units[i].men, int64_t(n.dead) + n.prisoners, v ? v->lostMen : 0, v ? v->taken : 0, v != nullptr}; }
        for (auto& l : c.sea.landed) if (l.cargo >= 0 && size_t(l.cargo) < was.size()) was[size_t(l.cargo)].lost = l.lostMen, was[size_t(l.cargo)].taken = l.taken;       // the ships are in, and it goes ashore in the next hour
    }
    void hourly(const Campaign& c) {
        std::set<int> cargo;
        for (auto& v : c.sea.voyages) if (!cargo.insert(v.what.cargo).second) fail(c, "%s is on two groups of ships", c.units[size_t(v.what.cargo)].name.c_str());
        for (size_t i = 0; i < c.units.size(); ++i) {
            const Unit& u = c.units[i];
            const auto* v = c.sea.voyage(int(i));
            if (u.state == State::OnShip) {
                const bool landing = std::any_of(c.sea.landed.begin(), c.sea.landed.end(), [&](auto& l) { return l.cargo == int(i); });
                if (u.train != Rail::None) fail(c, "%s is on a ship and on a train", u.name.c_str());
                if ((!v || v->leg == navy::Voyage::Gathering) && !landing) fail(c, "%s is at sea without a ship", u.name.c_str());
                const auto& here = c.at(u.cell);
                if (std::find(here.begin(), here.end(), int(i)) != here.end()) fail(c, "%s is at sea and holds ground", u.name.c_str());
            } else if (v && v->leg != navy::Voyage::Gathering && !u.gone_()) fail(c, "the ships of %s have sailed without it", u.name.c_str());
            if (i >= was.size() || was[i].state != State::OnShip) continue;
            const Before& b = was[i];
            if (u.state == State::OnShip && u.men != b.men) fail(c, "%s changes at sea from %d to %d men", u.name.c_str(), b.men, u.men);
            if (u.state == State::Ready) { ++landings; if (u.men > b.men + c.nations[u.nation].replace || u.men < b.men - b.lost - b.taken - b.men / 10) fail(c, "%s went on board with %d men, lost %d and %d, and lands with %d", u.name.c_str(), b.men, b.lost, b.taken, u.men); }
        }
    }
    void daily(const Campaign& c, const std::set<int>& abroad, int peaceSince) {
        std::set<int> told;
        for (auto& f : c.overseas) {
            for (int32_t i : f.bound) {
                if (!told.insert(i).second) fail(c, "%s is told off twice", c.units[size_t(i)].name.c_str());
                if (c.expedition(c.units[size_t(i)].hq) >= 0) fail(c, "%s is there and still to come", c.units[size_t(i)].name.c_str());
            }
            if (f.plea && c.hour > f.due + 12) fail(c, "a request of ours lies unanswered since %d hours", c.hour - f.due);
            if (f.promised > 0 && c.hour > f.by + 36) fail(c, "%d divisions were promised until %s", int(f.promised), dateOf(f.by / 24).c_str());
            if (f.hq >= 0 && c.hqs[size_t(f.hq)].nation != f.nation) fail(c, "%s leads another country's force", c.hqs[size_t(f.hq)].name.c_str());
            if (f.leaves && c.hour > f.left + 200 * 24) fail(c, "%s goes home since %s", c.nations[f.nation].name.c_str(), dateOf(f.left / 24).c_str());
        }
        int there = 0;
        for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; !u.gone_() && c.expedition(u.hq) >= 0) {
            ++there;
            if (u.nation != c.hqs[size_t(u.hq)].nation) fail(c, "%s is led by strangers", u.name.c_str());
        }
        most = std::max(most, there);
        if (peaceSince >= 0 && c.hour > peaceSince + 65 * 24) for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; !u.gone_() && u.inField() && !c.war(u.nation) && c.law[size_t(u.cell)] != u.nation && c.seat(u.nation) >= 0 && !c.ground->byLand(u.cell, c.seat(u.nation)) && !abroad.count(int(i)) && c.passes(u.nation, c.law[size_t(u.cell)]) && c.cabinets && c.cabinets.power[u.nation] >= 0 && c.cabinets.power[c.law[size_t(u.cell)]] >= 0)
            fail(c, "after %d days of peace %s still stands %s", (c.hour - peaceSince) / 24, u.name.c_str(), c.place(u.cell).c_str());
    }

    void go(const Campaign& begun, uint64_t seed, int days, bool made) {
        Campaign c = begun;
        c.seed = seed, r = seed * 0x9e3779b97f4a7c15ull | 1;
        const Ground& g = *c.ground;
        const uint8_t me = c.player;
        auto named = [&](const char* n) { for (size_t i = 0; i < c.nations.size(); ++i) if (c.nations[i].name == n) return uint8_t(i); return uint8_t(0); };
        const uint8_t gb = named("United Kingdom"), fr = named("France"), de = named("Germany");
        auto war = [&] {                                        // two allies against somebody, whom history knows nothing of
            const uint8_t foe = de;
            c.nations[gb].friends |= 1ull << fr, c.nations[fr].friends |= 1ull << gb;
            for (uint8_t n : {gb, fr}) c.declare(n, foe);
            for (auto& u : c.units) if ((u.nation == gb || u.nation == fr) && !u.gone_() && u.wave < 2 && u.state == State::Mobilising) u.ready = c.hour + 24 * (3 + roll(20));          // called up in time: a test has none
        };
        if (made) { for (int k = 0; k < 24 * 3; ++k) c.step(); war(); }
        if (seed % 2) for (auto& u : c.units) if (u.nation == gb && !u.gone_() && c.types[size_t(u.type)].men >= 9000 && u.ready < Campaign::kNever && u.experience >= 500) u.start = std::max(u.start, c.types[size_t(u.type)].men), u.men = std::max(u.men, u.state == State::Mobilising ? u.men : u.start), u.ready = std::min(u.ready, c.hour + 24 * (20 + roll(40)));        // an ally who has more trained than his depots can feed over there
        std::set<int> abroad;                                   // garrisons of peace
        for (size_t i = 0; i < c.units.size(); ++i) if (c.law[size_t(c.units[i].cell)] != c.units[i].nation) abroad.insert(int(i));
        size_t heard = c.events.size();
        int peaceSince = -1, waiting = -1;                      // since when a request has had no answer
        bool allowed = false;
        int agreed_ = 0, owed = 0, told = 0;                    // divisions he has agreed to; promised to him and not told off yet; told off for his word
        std::set<int> mine_, theirs_, given_, members;                  // told off yesterday: of his, and for him; who has been with a force
        std::map<std::pair<int, int>, int> bare, home_;         // [who, to whom]: days without a stretch; with the enemy in the country
        std::vector<int> stray;
        for (int day = 0; day < days && bad < 6; ++day) {
            for (auto& f : c.overseas) if (f.begun() && c.hour - f.since < 24) f.since -= 40 * 24;            // the depots of the first weeks: a test has no time for them. From then on they are as slow as they are
            std::string did;
            const uint8_t ally = me == fr ? gb : fr;
            const int what = roll(60);
            if (what < 8) {
                std::string why;
                Overseas::Plea p = what < 4 ? Overseas::More : Overseas::Place;
                std::vector<int32_t> ends = {-1, -1};
                if (p == Overseas::Place) { ends = c.around(ally, g.landCells[size_t(roll(int(g.landCells.size())))]); if (ends.empty() && roll(3)) { for (int k = 0; k < 400 && ends.empty(); ++k) if (const int q = g.landCells[size_t(roll(int(g.landCells.size())))]; c.owner[size_t(q)] == me) ends = c.around(ally, q); } if (ends.empty()) ends = {-1, -1}; }
                if (c.beg(ally, p, ends[0], ends[1], &why)) ++asks, waiting = c.hour; else if (why.empty()) fail(c, "a request is turned away without a word");
                Campaign d = c;
                if (d.beg(ally, p, ends[0], ends[1], &why)) fail(c, "the same request is taken twice");
            } else if (what < 12) {
                Campaign b = c;
                if (!b.load(c.save()) || b.hash() != c.hash()) fail(c, "saved and read it is another war");
                c = std::move(b), ++saves;
            }
            if (what == 18 && day > 40) { if (const uint8_t n = roll(2) ? fr : gb; n != me && !c.nations[n].fallen) c.stops(n, false, false, "It lays down its arms"), ++falls; }
            else if (what == 19 && day > 30) { for (int a = 1; a < kNations; ++a) for (int b = a + 1; b < kNations; ++b) if (c.enemies(uint8_t(a), uint8_t(b))) c.peace(uint8_t(a), uint8_t(b)); ++peaces; }
            else if (what >= 20 && what < 32 && !c.war(gb) && !c.war(fr) && !c.nations[de].fallen && !c.nations[gb].fallen && !c.nations[fr].fallen) war();
            else if (what == 32) {                              // the enemy on the coast across the water, or in the country itself
                std::vector<int> foes;
                for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.state == State::Ready && u.train == Rail::None && c.enemies(gb, u.nation) && !c.sea.voyage(int(i))) foes.push_back(int(i));
                const int at = c.seat(roll(2) ? gb : fr);
                if (!foes.empty() && at >= 0) for (int k = 0; k < 4; ++k) { Unit& u = c.units[size_t(foes[size_t(roll(int(foes.size())))])]; if (const int q = at + (roll(9) - 4) * g.w + roll(9) - 4; q >= 0 && size_t(q) < g.size() && g.land[size_t(q)] && c.at(q).empty()) u.cell = u.target = q, u.path.clear(), u.next = u.assault = -1, u.post = -1, u.mission = Mission::Hold; }
            }
            if (what >= 33 && what < 36) for (auto& f : c.overseas) if (f.nation != me && f.from >= 0 && f.against) {        // the front they hold is no more: the ally has the land beyond it
                for (int q : g.landCells) if ((f.against >> c.owner[size_t(q)] & 1) && (g.apart(q, f.from) <= 24 || g.apart(q, f.to) <= 24)) c.owner[size_t(q)] = f.host;
                ++gone_;
            }
            if (what == 36) for (auto& f : c.overseas) if (f.nation == me) for (int32_t i : f.bound) if (const int q = named("Malta") ? c.seat(named("Malta")) : -1; q >= 0 && c.orderVoyage(i, q).ok) { if (mine_.count(i)) --told; break; }         // one of them is wanted elsewhere
            if (what == 37) { std::vector<int> some; for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == me && !u.gone_() && c.expedition(u.hq) >= 0 && u.inField()) some.push_back(int(i)); if (some.size() > 1) c.found(some, "Army of his own"); }
            if (roll(4) == 0) for (auto& f : std::vector<Overseas>(c.overseas)) if (f.nation == me && f.wants > 0) { const bool yes = roll(3); if (c.agree(f.host, yes) && yes) ++agreed, allowed = true, agreed_ += f.wants; }
            for (int h = 0; h < 24; ++h) {
                if (roll(60) == 0) for (auto& v : c.sea.voyages) if (v.leg == navy::Voyage::Sailing && roll(2)) {       // somebody has met them: as Navy::hit() books it
                    ++sunk;
                    for (int k = 0; k < v.ships; ++k) if (roll(3) && !(v.sunk >> k & 1)) { const int men = v.what.men / v.ships; v.sunk |= 1ull << k, v.lostMen += men * 3 / 10, v.taken += roll(2) ? men / 5 : 0, v.lostTanks += v.what.tanks / v.ships; }
                }
                remember(c), c.step(), hourly(c);
                for (; heard < c.events.size(); ++heard) if (const Event& e = c.events[heard]; e.what == Event::Word && e.other == me) {
                    ++words, waiting = -1;
                    if (std::getenv("WW2_TRACE")) tell("      %s %02d:00 %s\n", dateOf(e.hour / 24).c_str(), e.hour % 24, e.text.c_str());
                    const Weighed w = c.weighAlly(e.nation, me);
                    if (const size_t k = e.text.find(" more division"); k != std::string::npos && e.text.find(" says yes") != std::string::npos) owed += std::atoi(e.text.c_str() + e.text.find_first_of("0123456789"));
                    if (const size_t k = e.text.find("cannot keep its word: "); k != std::string::npos) {
                        const int n = std::atoi(e.text.c_str() + k + 22);
                        owed -= n, taken += n;
                        int at_sea = 0;
                        for (auto& v : c.sea.voyages) at_sea += v.what.nation == e.nation;
                        if (e.text.find("all the ships are at sea") != std::string::npos && !at_sea) fail(c, "\"%s\", and not one of them is at sea", e.text.c_str());
                    }
                    if (e.text.find("what it promised will not come") != std::string::npos) taken += owed, owed = 0;
                    if (e.text.find("is with us already") != std::string::npos && w.there + w.coming < 10) fail(c, "\"%s\", and nobody is there", e.text.c_str());
                    if (e.text.find("promised us nothing") != std::string::npos && w.word >= 10) fail(c, "\"%s\", and its word stands", e.text.c_str());
                } else if (e.what == Event::Arrives && e.weight == 3) ++homes, waiting = -1; else if (e.what == Event::Fallen) waiting = -1;
            }
            if (heard > c.events.size()) heard = c.events.size();
            const bool still = !c.war(gb) && !c.war(fr);
            if (!still) peaceSince = -1; else if (peaceSince < 0) peaceSince = c.hour;
            if (waiting >= 0 && c.hour > waiting + 4 * 24 && !still) fail(c, "a request of ours has had no answer for four days"), waiting = -1;
            if (still) waiting = -1;
            if (!allowed) for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == me && !u.gone_() && u.state == State::OnShip) fail(c, "%s goes over the sea without his word", u.name.c_str());
            daily(c, abroad, peaceSince);
            // The account of words: his own, and those he was given.
            std::set<int> now, ours;
            bool leaving = false, owes = false;
            for (auto& f : c.overseas) {
                if (f.nation == me) {
                    for (int32_t i : f.bound) now.insert(i);
                    if (f.wants > 0 && c.hour > f.until + 6) fail(c, "the paper by which an ally asks for %d divisions was to be answered until hour %d", int(f.wants), f.until);
                    if (f.wants > 0 && (c.nations[f.host].fallen || !c.war(f.host) || !c.war(me))) fail(c, "a paper of an ally who fights no more asks for %d divisions", int(f.wants));
                }
                if (f.host == me) { for (int32_t i : f.bound) ours.insert(i); leaving |= f.leaves || f.over, owes |= f.promised > 0; }
            }
            // For him: each that is told off for a promise is one kept, and one that turns back is owed again.
            if (std::getenv("WW2_TRACE")) for (auto& f : c.overseas) if (f.host == me) { tell("      %s owed %d promised %d leaves %d over %d bound", dateOf(c.hour / 24).c_str(), owed, int(f.promised), int(f.leaves), int(f.over)); for (size_t k = 0; k < f.bound.size(); ++k) tell(" %d%s", f.bound[k], f.given[k] ? "g" : ""); tell("\n"); }
            for (int i : theirs_) if (!ours.count(i) && given_.count(i)) { given_.erase(i); if (!c.units[size_t(i)].gone_() && c.guest(c.units[size_t(i)]) < 0) ++owed, --kept; }
            for (auto& f : c.overseas) if (f.host == me) for (size_t k = 0; k < f.bound.size(); ++k) if (!theirs_.count(f.bound[k]) && f.given[k]) --owed, ++kept, given_.insert(f.bound[k]);
            if (std::none_of(c.overseas.begin(), c.overseas.end(), [&](auto& f) { return f.host == me; })) owed = 0, given_.clear();         // that war is over, and what was promised for it
            for (auto& f : c.overseas) if (f.host == me && !leaving && f.promised != owed) fail(c, "%d divisions are owed to us, and %d are reckoned with", owed, int(f.promised)), owed = f.promised;
            for (int i : now) if (!mine_.count(i)) { ++told; if (c.types[size_t(c.units[size_t(i)].type)].men < 9000) fail(c, "%s is told off, and no paper has named it", c.units[size_t(i)].name.c_str()); }
            for (int i : mine_) if (!now.count(i) && !c.units[size_t(i)].gone_() && c.expedition(c.units[size_t(i)].hq) < 0) --told;            // it has turned back
            if (told > agreed_) fail(c, "%d divisions are told off, and he has agreed to %d", told, agreed_), told = agreed_;
            mine_ = now, theirs_ = ours;
            if (leaving) owed = 0;
            for (auto& f : c.overseas) {
                int there = 0;
                for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; !u.gone_() && c.expedition(u.hq) >= 0 && &c.overseas[size_t(c.expedition(u.hq))] == &f) {
                    members.insert(int(i)), there += u.inField() && u.train == Rail::None;
                    if (u.inField() && !g.byLand(u.cell, c.seat(f.host)) && c.law[size_t(u.cell)] != u.nation) fail(c, "%s stands %s and is led from %s", u.name.c_str(), c.place(u.cell).c_str(), c.nations[f.host].name.c_str());
                }
                const std::pair<int, int> who{f.nation, f.host};
                const bool fights = f.nation != me && !f.leaves && !f.over && there > 1 && c.war(f.nation) && c.war(f.host) && !c.nations[f.host].fallen && !c.nations[f.nation].fallen;
                const Hq* q = f.hq >= 0 ? &c.hqs[size_t(f.hq)] : nullptr;
                bare[who] = fights && !c.painted(*q) && f.strikes < 0 && f.goal < 0 && f.against ? bare[who] + 1 : 0;
                if (bare[who] == 3) fail(c, "%s has no front since three days, and nobody has chosen another", q->name.c_str());
                bool enemy = false;
                for (auto& u : c.units) enemy |= u.inField() && c.enemies(f.nation, u.nation) && c.law[size_t(u.cell)] == f.nation && c.seat(f.nation) >= 0 && g.byLand(u.cell, c.seat(f.nation));
                home_[who] = fights && enemy ? home_[who] + 1 : 0;
                if (home_[who] == 2) fail(c, "the enemy is in %s since yesterday, and %s stays where it is", c.nations[f.nation].name.c_str(), q->name.c_str());
            }
            if (std::getenv("WW2_TRACE") && day % 5 == 0) { const auto w = c.weighAlly(gb, fr); tell("      %s  word %d need %d want %d there %d coming %d home %d keep %d raw %d harbours %d base %d more %d: %s\n", dateOf(c.hour / 24).c_str(), w.word, w.need, w.want, w.there, w.coming, w.home, w.keep, w.raw, w.harbours, w.base, w.more, ::campaign::words(w.why)); }
            // Who has come there and is nobody's any more: neither with the force, nor on the way, nor going home.
            stray.resize(c.units.size());
            for (size_t i = 0; i < c.units.size(); ++i) {
                const Unit& u = c.units[i];
                const uint8_t land = u.gone_() || !u.inField() ? uint8_t(0) : c.law[size_t(u.cell)];
                const bool lost = (u.nation == gb || u.nation == fr) && !c.nations[u.nation].fallen && land && land != u.nation && c.cabinets.power[u.nation] >= 0 && c.cabinets.power[land] >= 0 && c.passes(u.nation, land) && !abroad.count(int(i)) && c.seat(u.nation) >= 0 && !g.byLand(u.cell, c.seat(u.nation)) && c.guest(u) < 0 && !c.sea.voyage(int(i)) && c.waitsFor(int(i)) < 0;
                stray[i] = lost ? stray[i] + 1 : 0;
                if (stray[i] == 20) fail(c, "%s stands %s since twenty days, and belongs to nobody there", u.name.c_str(), c.place(u.cell).c_str());
            }
        }
        // And peace at the end of every walk.
        for (int a = 1; a < kNations; ++a) for (int b = a + 1; b < kNations; ++b) if (c.enemies(uint8_t(a), uint8_t(b))) c.peace(uint8_t(a), uint8_t(b));
        peaceSince = c.hour;
        for (int h = 0; h < 66 * 24 && !c.war(gb) && !c.war(fr) && bad < 6; ++h) remember(c), c.step(), hourly(c);
        if (!c.war(gb) && !c.war(fr)) daily(c, abroad, peaceSince);
        for (int i : members) if (const Unit& u = c.units[size_t(i)]; !u.gone_() && u.inField() && c.law[size_t(u.cell)] == u.nation) ++back;
        tell("%s  %s: at most %d divisions and brigades there, %d landings, %d groups of ships struck, %d requests and %d answers, %d agreed to, %d times saved, %d times home, %d allies fallen, %d times peace, %d at home again, %d promises kept and %d taken back, %d fronts gone, until %s\n", bad ? "FAIL" : "ok  ", title.c_str(), most, landings, sunk, asks, words, agreed, saves, homes, falls, peaces, back, kept, taken, gone_, dateOf(c.hour / 24).c_str());
    }
};
}  // namespace

int main(int argc, char** argv) {
    const uint64_t seed = argc > 1 ? std::strtoull(argv[1], nullptr, 10) : 1;
    const int days = argc > 2 ? std::atoi(argv[2]) : 150;
    const char* data = std::getenv("WW2_DATA");
    map::World world;
    std::string error;
    if (!data || !world.open(std::string(data) + "/europe.map", std::string(data) + "/europe.vec", error)) return printf("no map: nothing tested\n"), 0;
    auto ground = readGround(world, error);
    struct Kind { const char *start, *who; bool made; };
    static const Kind kinds[] = {{"1939-09-01", "France", false}, {"1939-09-01", "United Kingdom", false}, {"1939-09-01", "Germany", false}, {"1936-01-01", "France", true}, {"1936-01-01", "United Kingdom", true}};
    std::vector<Campaign> starts;
    for (auto& k : kinds) {
        Campaign c;
        std::vector<std::string> notes;
        if (!ground || !readStart(findFiles(argv[0]), world, ground, c, error, notes, k.start, k.who)) return printf("FAIL  %s\n", error.c_str()), 1;
        starts.push_back(std::move(c));
    }
    std::vector<Walk> walks(starts.size());
    std::vector<std::thread> crew;
    for (size_t k = 0; k < walks.size(); ++k) walks[k].title = std::string(kinds[k].who) + (kinds[k].made ? ", a war of 1936" : ", 1939"), crew.emplace_back([&, k] { walks[k].go(starts[k], seed + k, days, kinds[k].made); });
    int bad = 0, most = 0;
    for (size_t k = 0; k < walks.size(); ++k) crew[k].join(), printf("%s", walks[k].out.c_str()), bad += walks[k].bad, most = std::max(most, walks[k].most);
    int back = 0, kept = 0;
    for (auto& w : walks) back += w.back, kept += w.kept;
    if (days >= 90 && !kept) printf("FAIL  nobody ever kept a promise\n"), ++bad;
    if (!back) printf("FAIL  nobody ever came home\n"), ++bad;
    if (!most) printf("FAIL  nobody ever sent anybody\n"), ++bad;
    printf(bad ? "%d failed\n" : "all good\n", bad);
    return bad != 0;
}
