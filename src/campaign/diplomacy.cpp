#include "diplomacy.hpp"
#include "chancellery.hpp"
#include "calendar.hpp"
#include "map/globe.hpp"
#include <algorithm>

namespace campaign {
namespace {
using states::Bond;
std::string upper(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32); return s; }
std::string low(std::string t) { if (t.rfind("The ", 0) == 0 || t.rfind("Bases ", 0) == 0) t[0] = char(t[0] - 'A' + 'a'); return t; }
std::string listed(const std::vector<std::string>& l) { std::string s; for (size_t i = 0; i < l.size(); ++i) s += (!i ? "" : i + 1 == l.size() ? " and " : ", ") + l[i]; return s; }
std::string thousands(int64_t v) { std::string s = std::to_string(v); for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ","); return s; }
std::string shortDay(int day) { const std::string d = calendar::words(day); return d.substr(0, d.rfind(' ')); }

// "15 battleships, 5 aircraft carriers, 36 cruisers and 215 destroyers".
std::string fleetOf(const Beyond& b) {
    static const char* const one[] = {"battleship", "aircraft carrier", "cruiser", "destroyer", "submarine", "smaller ship"};
    std::vector<std::string> l;
    for (int k = 0; k < 6; ++k) if (b.ships[k]) l.push_back(std::to_string(b.ships[k]) + " " + one[k] + (b.ships[k] == 1 ? "" : "s"));
    return listed(l);
}

states::States asSeen(const Campaign& c) { states::States s = c.cabinets.states; s.player = c.player ? c.cabinets.power[c.player] : -1, s.show(c.view()); return s; }

// Its army as our own reports have it. Of a friend's we are told what he has.
std::string armyOf(const Campaign& c, const states::States& s, uint8_t n, int power, CountryPage& page) {
    if (c.nations[n].fallen) return "Its army has laid down its arms.";
    int many = 0;
    int64_t men = 0;
    const bool open = c.friends(c.player, n);
    if (open) { for (auto& u : c.units) if (u.nation == n && !u.gone_()) ++many, men += u.men; }
    else for (auto& k : c.sightings(c.player)) if (k.nation == n) ++many, men += k.men;
    std::string t = !many ? "We have no reports of its army." : (n == c.player ? "We have " : open ? "It has " : "We know of ") + (many == 1 ? "one division" : std::to_string(many) + " divisions and brigades") + (men >= 1000 ? ", some " + thousands(men / 1000 * 1000) + " men." : ".");
    if (open || n == c.player) page.divisions = many, page.men = men;
    if (const int whole = open || n == c.player ? 0 : (c.reckoned(c.player, n).divisions + 5) / 10; whole > 0) {       // what we reckon with, and how much of it we have found
        const auto round_ = [](int k) { return k < 12 ? k : (k + 2) / 5 * 5; };
        int found = 0;
        for (auto& k : c.sightings(c.player)) found += k.nation == n && !k.brigade && (k.peacetime || c.hour - k.hour < 30 * 24);
        page.divisions = round_(whole), page.found = found;
        t = "We reckon with about " + std::to_string(round_(whole)) + (whole == 1 ? " division" : " divisions") + (found ? found >= whole ? " and know where they stand." : ", and know where " + std::to_string(found) + (found == 1 ? " of them stands." : " of them stand.") : ". Where they stand we do not know.");
    }
    if (power < 0) return t;
    const size_t counted = t.size();
    const auto& side = s.view().side[power];
    static const char* const called[] = {"", " Its border is manned.", " It has called up some of its reservists.", " It has mobilised."};
    static const char* const ours[] = {"", " Our border is manned.", " Some of our reservists are called up.", " We have mobilised."};
    t += (n == c.player ? ours : called)[int(side.level)];
    if (side.level != states::Level::General && c.cabinets.power[c.player] >= 0) {
        const int told = s.view().seen[c.cabinets.power[c.player]][power];
        const int soon = n == c.player ? side.day30 / 10 : told ? (told < 120 ? told / 10 : (told + 25) / 50 * 5) : side.day30 * s.data->powers[size_t(c.cabinets.power[c.player])].sees / 1000;
        if (soon > 0) t += std::string(" Within thirty days of mobilising ") + (n == c.player ? "we" : "it") + " could have " + (n == c.player ? "" : "about ") + std::to_string(soon) + ".";
    }
    page.stands = t.substr(std::min(t.size(), counted + 1));
    return t;
}
}  // namespace

const char* words(Bond b) {
    static const char* const w[] = {"neutral", "allied", "guaranteed", "friendly", "wary", "hostile", "at war", "dependent"};
    return w[int(b)];
}

uint8_t landOf(const Campaign& c, const map::Globe& m, uint16_t realm, int era, bool master) {
    for (uint16_t r : {realm, master && realm < m.realms.size() ? m.realms[realm].holder[era] : uint16_t(0)}) if (r && r < m.realms.size()) {
        const auto& q = m.realms[r];
        if (c.afar) for (auto& b : *c.afar) if (b.id == q.id && b.nation) return b.nation;
        for (int n = 1; n < kFar; ++n) if (const std::string& name = c.nations[size_t(n)].name; !name.empty() && (name == q.name[era] || name == q.name[1])) return uint8_t(n);
    }
    return 0;
}
std::vector<states::Tie> ties(const Campaign& c, uint8_t nation) {
    std::vector<states::Tie> out(c.nations.size());
    const int me = c.cabinets ? c.cabinets.power[nation] : -1;
    states::States s;
    if (me >= 0) s = asSeen(c);
    for (size_t i = 1; i < c.nations.size(); ++i) if (i != nation && !c.nations[i].name.empty()) {
        const int p = me >= 0 ? c.cabinets.power[i] : -1;
        states::Tie& t = out[i];
        if (c.nations[i].fallen) t.why = "Its army has laid down its arms";
        if (p >= 0 && !c.nations[i].fallen && !c.nations[nation].fallen) t = s.tie(me, p);
        if (!c.enemies(nation, uint8_t(i)) && me >= 0 && p >= 0) for (auto [guest, host] : {std::pair{uint8_t(i), nation}, {nation, uint8_t(i)}}) if (const peace::Exile* e = c.exileOf(guest); e && e->host == c.cabinets.power[host]) t = {Bond::Allied, "The government of " + s.the(c.cabinets.power[guest]) + " sits in " + c.city(host)};
        // And whoever fights the same enemy is the ally of a government abroad as well, wherever it sits.
        if (!c.enemies(nation, uint8_t(i)) && me >= 0 && p >= 0) for (auto [guest, ally] : {std::pair{uint8_t(i), nation}, {nation, uint8_t(i)}}) if (const peace::Exile* e = c.exileOf(guest); e && e->lawful && t.bond != Bond::Allied && !c.nations[ally].fallen)
            for (size_t o = 1; o < c.nations.size(); ++o) if (c.enemies(guest, uint8_t(o)) && c.enemies(ally, uint8_t(o)) && !c.nations[o].fallen && c.cabinets.power[o] >= 0) { t = {Bond::Allied, "The government of " + s.the(c.cabinets.power[guest]) + " fights " + s.us(c.cabinets.power[o]) + " from abroad, at the side of " + s.us(c.cabinets.power[ally])}; break; }
        if (t.bond == Bond::Allied && (c.exileOf(uint8_t(i)) || c.exileOf(nation))) continue;
        if (c.enemies(nation, uint8_t(i))) { t = {Bond::War, c.nations[i].fallen ? "Its army has laid down its arms" : c.keeper(uint8_t(i)) ? (c.nations[c.keeper(uint8_t(i))].name.starts_with("United ") ? "The " : "") + c.nations[c.keeper(uint8_t(i))].name + " fights from its land. It has declared no war itself" : t.bond == Bond::War ? t.why : "They are at war"}; continue; }
        if (p < 0) t.why = c.nations[i].fallen ? "Its army has laid down its arms" : "It takes no part in this";
        // Whose troops go with another's though the two have signed nothing: a dependency, or a country that the other has taken.
        if ((!c.friends(nation, uint8_t(i)) && !c.friends(uint8_t(i), nation)) || t.bond == Bond::Allied || t.bond == Bond::Guaranteed || t.bond == Bond::Held) continue;
        const std::string x = me >= 0 ? s.the(me) : c.nations[nation].name, y = p >= 0 ? s.the(p) : c.nations[i].name;
        if (p < 0) { const bool his = c.nations[i].start > c.nations[nation].start || (me < 0 && c.cabinets && c.cabinets.power[i] >= 0); t = {Bond::Held, nation != c.player ? upper(his ? x : y) + " follows " + (his ? y : x) : his ? "We follow " + y : upper(y) + " follows us"}; continue; }
        for (auto [who, whom] : {std::pair{me, p}, {p, me}}) if (const auto& l = c.cabinets.data->powers[size_t(who)].leans; t.bond != Bond::Held && !l.empty() && l[0] == whom && s.view().side[whom].day30 > 5 * s.view().side[who].day30) t = {Bond::Held, nation != c.player ? upper(s.the(who)) + " follows " + s.the(whom) : who == me ? "We follow " + s.the(whom) : upper(s.the(who)) + " follows us"};
    }
    return out;
}

namespace {
// A land under foreign troops, and a government abroad: who governs, how many it takes, what runs, and why its people resist. Our own holding first.
void heldBy(const Campaign& c, const states::States& s, uint8_t n, int p, std::vector<CountryPage::Part>& parts) {
    using Line = CountryPage::Line;
    const int today = c.hour / 24;
    for (auto& h : c.affairs.holds) if (h.of == p) {
        const bool ours = c.cabinets.nation[size_t(h.by)] == c.player, open = ours || c.friends(c.player, c.cabinets.nation[size_t(h.by)]) || n == c.player;
        const std::string who = s.us(h.by);
        std::vector<Line> l;
        static const char* const rule[] = {"The army governs", "A civil commissioner governs", "Its own offices go on, and are watched", "A government sits there that they have chosen"};
        l.push_back({(ours ? std::string("Our troops have held it") : "Troops of " + who + " have held it") + " since " + shortDay(h.since) + ". " + (ours && h.rule == peace::Hold::Chosen ? "A government sits there that we have chosen" : rule[int(h.rule)]) + "."});
        l.push_back({"The country is " + std::string(peace::mood(h)) + (open ? ". " + std::to_string(h.there / 10) + (h.there / 10 == 1 ? " division holds it down, and " : " divisions hold it down, and ") + std::to_string((h.need + 9) / 10) + " would be enough." : "."), h.order < 700 && h.anger > 150 ? ours ? -1 : 0 : 0});
        if (h.cuts) l.push_back({(open ? thousands(h.cuts) + (h.cuts == 1 ? " railway line" : " railway lines") : std::string("Railway lines")) + " blown up so far" + (open && h.lost ? ", and some " + thousands(h.lost) + (ours ? " of our men" : " men") + " killed" : "") + ". " + std::to_string(h.trains / 10) + " % of the trains run."});
        // Why they resist, in the order in which it weighs.
        std::vector<const peace::Deed*> did;
        for (auto& d : c.affairs.data->deeds) if (d.by == h.by && d.of == h.of && d.after <= today - h.since) did.push_back(&d);
        std::stable_sort(did.begin(), did.end(), [](auto* a, auto* b) { return a->after > b->after; });
        for (size_t i = 0; i < did.size() && i < 2; ++i) l.push_back({did[i]->text + ".", -1});
        if (h.hope >= 100) l.push_back({"Its people hear that the front is coming nearer.", 0});
        parts.push_back({"Occupied", std::move(l)});
    }
    if (const peace::Exile* e = c.exileOf(n)) {
        std::string t = (e->lawful && c.unionOf(n) == c.cabinets.nation[size_t(e->host)] ? "One government sits for both countries, in " : e->lawful ? "Its government sits in " : "Some of its officers fight on from ") + c.city(c.cabinets.nation[size_t(e->host)]) + ".";
        if (e->ships >= 50) t += " " + thousands(e->ships) + ",000 tons of its warships are with it.";
        if (e->men >= 1000) t += " Some " + thousands(e->men / 1000 * 1000) + " men have followed it.";
        parts.push_back({"Abroad", {{t}}});
    }
    if (!c.truce(n)) for (size_t i = c.affairs.treaties.size(); i--;) if (const auto& t = c.affairs.treaties[i]; !t.armistice && ((t.first | t.second).has(p))) {       // the last peace it signed
        std::vector<Line> l;
        l.push_back({(t.over >= 0 ? "Signed on " + shortDay(t.day) + ", and torn up on " + shortDay(t.over) : t.broke >= 0 ? "Signed on " + shortDay(t.day) + ", and " + (t.broke == c.cabinets.power[c.player] ? "we no longer keep it" : s.the(t.broke) + " no longer keeps it") : "Signed on " + shortDay(t.day) + ", and kept so far") + ".", t.broke >= 0 ? -1 : 0});
        for (size_t k = 0; k < t.lines.size() && k < 5; ++k) l.push_back({t.lines[k] + "."});
        parts.push_back({"Treaty", std::move(l)});
        break;
    }
    if (const peace::Treaty* t = c.truce(n)) {
        std::vector<Line> l;
        for (size_t i = 0; i < t->lines.size() && i < 5; ++i) l.push_back({t->lines[i] + "."});
        parts.push_back({"Armistice", std::move(l)});
    }
}
}  // namespace
CountryPage country(const Campaign& c, uint8_t n) {
    CountryPage page;
    page.nation = n, page.name = c.nations[n].name;
    page.power = c.cabinets && c.player && c.cabinets.power[c.player] >= 0 ? c.cabinets.power[n] : -1;
    const int p = page.power, me = c.cabinets && c.player ? c.cabinets.power[c.player] : -1;
    if (p < 0) {
        page.tie = ties(c, c.player)[n];
        if (c.nations[n].start > 0) page.parts.push_back({"Army", {{armyOf(c, c.cabinets.states, n, -1, page)}}});       // a colony has none of its own
        return page;
    }
    const states::States s = asSeen(c);
    const auto& d = *c.cabinets.data;
    const bool gone = s.view().side[p].beaten, own = n == c.player;
    const std::string it = own ? "We" : "It", has = own ? "We have" : "It has";
    if (!gone) page.leader = s.leader(p);
    if (c.affairs) heldBy(c, s, n, p, page.parts);
    using Line = CountryPage::Line;
    auto part = [&](const char* head, std::vector<Line> l) { if (!l.empty()) page.parts.push_back({head, std::move(l)}); };
    const int n_ = int(d.powers.size());
    if (n != c.player) {
        page.tie = ties(c, c.player)[n];
        std::vector<Line> l;
        if (!gone) for (auto& k : s.regards(p, me)) if (l.size() < 3 && std::abs(k.weight) >= 20) l.push_back({k.text + ".", k.weight > 0 ? 1 : -1});
        if (l.empty() && !gone) l.push_back({"We have no treaties and no quarrels.", 0, true});
        part("Attitude", l);
    } else {                                                    // his own country, as the others see it
        std::vector<std::pair<int, std::vector<int>>> for_;      // against whom, and who would fight for us
        std::vector<std::pair<int, int>> order;
        for (int o = 0; o < n_; ++o) if (o != p && !s.view().side[o].beaten) { for (auto [t, by] : s.fightsFor(o)) if (t == p) { auto it = std::find_if(for_.begin(), for_.end(), [&](auto& q) { return q.first == by; }); if (it == for_.end()) for_.push_back({by, {o}}); else it->second.push_back(o); } order.push_back({s.regard(o, p), o}); }
        std::stable_sort(order.begin(), order.end());
        std::vector<Line> l;
        if (for_.empty()) l.push_back({"Our embassies know of nobody who would fight for us today.", -1});
        for (auto& [by, who] : for_) {
            std::vector<std::string> names;
            Line f;
            for (int o : who) names.push_back(s.the(o)), f.lands.push_back(d.powers[size_t(o)].name);
            f.text = "Our embassies believe that " + listed(names) + " would fight for us" + (by >= 0 ? " against " + s.the(by) : "") + ".", f.tone = 1, f.against = by >= 0 ? d.powers[size_t(by)].name : "";
            l.push_back(std::move(f));
        }
        for (auto [size, o] : order) if (size <= -100 && l.size() < 4) if (const auto k = s.regards(o, p); !k.empty()) for (auto& x : k) if (x.weight < 0) { l.push_back({upper(s.the(o)) + ": " + x.text + ".", -1}); break; }
        part("Support", l);
    }
    if (!gone) {
        std::vector<Line> l;
        std::vector<std::string> said, known, dropped;
        for (auto& w : s.wishes(p)) {
            const auto& q = d.questions[size_t(w.question)];
            const auto& k = s.crisis(w.question);
            const std::string of = q.target >= 0 ? " of " + s.us(q.target) : "";
            if (w.aloud && (k.stage == states::States::Marched || k.stage == states::States::Fighting)) l.push_back({(own ? "We have" : "It has") + std::string(k.stage == states::States::Marched ? " marched into " : " gone to war over ") + low(q.title) + "."});
            else if (w.aloud && k.stage < states::States::Settled) l.push_back({it + (own ? " demand" : " demands") + of + ": " + low(q.title) + (k.stage == states::States::Talks && k.due >= c.hour / 24 ? ", with an answer by " + shortDay(k.due) + "." : ".")});
            else if (w.aloud) dropped.push_back(low(q.title));
            else said.push_back(low(q.title));
        }
        for (auto& g : d.grounds) if (g.wants && g.power == p && s.holds(g.needs)) { bool there = false; for (auto& x : s.wishes(p)) there |= low(d.questions[size_t(x.question)].title) == low(g.text); if (!there) known.push_back(g.text); }
        if (!known.empty()) l.push_back({(own ? "We claim " : "It claims ") + listed(known) + "."});
        if (!said.empty() && n != c.player) l.push_back({"It probably wants " + listed(said) + "."});
        else if (!said.empty()) l.push_back({"Others suspect that we want " + listed(said) + "."});
        if (l.empty() && n != c.player) l.push_back({"Nothing that we know of.", 0, true});
        if (!dropped.empty()) l.push_back({(own ? "For now we have dropped: " : "For now it has dropped: ") + listed(dropped) + "."});
        part(own ? "We want" : "Wants", l), l.clear();
        for (int k = 0; k < 2; ++k) if (const int o = s.dreads(p, k, true); o >= 0) {
            std::string why = s.tie(p, o).bond == Bond::Friendly ? (own ? ", though a pact binds us to it" : ", though a pact binds it to " + (o == me ? std::string("us") : s.the(o))) : "";
            for (auto& x : s.regards(p, o)) if (x.weight < 0) { why += ". " + x.text; break; }
            l.push_back({upper(s.us(o)) + why + "."});
        }
        if (l.empty()) l.push_back({"Nobody in particular.", 0, true});
        part(own ? "We fear" : "Fears", l), l.clear();
        std::vector<int> loose, pact, quiet;
        std::vector<std::pair<int, std::vector<int>>> word;      // against whom, and to whom: "Poland and Romania against Germany"
        auto us = [&](const std::vector<int>& of) { std::vector<std::string> t; for (int o : of) t.push_back(s.us(o)); return listed(t); };
        auto flags = [&](std::string text, const char* lead, const std::vector<int>& of, int by = -1) {        // a sentence, and the same in flags
            Line f{std::move(text)};
            f.lead = lead, f.against = by >= 0 ? d.powers[size_t(by)].name : "";
            for (int o : of) f.lands.push_back(d.powers[size_t(o)].name);
            l.push_back(std::move(f));
        };
        auto named = [&](int to, int by) { for (auto& w : word) if (w.first == by) { w.second.push_back(to); return; } word.push_back({by, {to}}); };
        for (auto& w : s.pledges(p)) if (w.size >= 12) named(w.to, w.against); else (w.size < 0 ? pact : loose).push_back(w.to);
        for (auto& [by, to] : word) flags(has + (own ? " given our word to " : " given its word to ") + us(to) + (by >= 0 ? " against " + s.us(by) : "") + ".", own ? "Our word to" : "Its word to", to, by);
        word.clear();
        if (!loose.empty()) flags(has + " looser treaties with " + us(loose) + ".", "Looser treaties with", loose);
        if (!pact.empty()) flags(has + " a pact that forbids acting against " + us(pact) + ".", "Not to act against", pact);
        for (int o = 0; o < n_; ++o) if (o != p && !s.view().side[o].beaten && s.pact(p, o)) quiet.push_back(o);
        if (!quiet.empty()) flags(has + (quiet.size() == 1 ? " a pact" : " pacts") + " of non-aggression with " + us(quiet) + ".", "Non-aggression with", quiet);
        if (l.empty()) l.push_back({has + " promised nobody anything.", 0, true});
        part("Promises", l), l.clear();
        for (auto [t, by] : s.fightsFor(p)) named(t, by);
        std::vector<int> foes, beside;                          // the war it is in stands first
        for (int o = 0; o < n_; ++o) if (o != p && !s.view().side[o].beaten) { if (s.view().side[p].foes.has(o)) foes.push_back(o); else if (s.view().side[p].foes & s.view().side[o].foes) if (s.tie(p, o).bond == Bond::Allied) beside.push_back(o); }
        if (!foes.empty()) flags((own ? "We are" : "It is") + std::string(" at war with ") + us(foes) + ".", "with", foes);
        if (!foes.empty() && !beside.empty()) flags((own ? "We fight" : "It fights") + std::string(" alongside ") + us(beside) + ".", "alongside", beside);
        for (auto& [by, to] : word) flags((own ? "Our government would fight for " : "Our embassies think it would fight for ") + us(to) + (by >= 0 ? " against " + s.us(by) : "") + ".", foes.empty() ? "for" : "would fight for", to, by);
        if (word.empty() && foes.empty()) l.push_back({own ? "For nobody." : "For nobody but itself, our embassies think."});
        part(foes.empty() ? "Would fight" : "At war", l);
    }
    // A war beyond the chart, afield.cpp: whose land is under whom, and what it has cost. Rounded, for nobody of ours has counted.
    if (const FarHost* h = c.farHost(n); h && c.farLand && (h->lost > 0 || c.farPeople(n) != 0)) {
        auto large = [](int64_t v) { return v >= 950000 ? std::to_string((v + 50000) / 1000000) + "." + std::to_string((v + 50000) / 100000 % 10) + " million" : thousands(int(std::max<int64_t>(1, (v + 5000) / 10000) * 10000)); };
        std::vector<Line> l;
        int64_t lost = 0, whole = 0, taken = 0;
        uint8_t under = 0, of = 0;
        std::vector<std::string> goes, comes;
        for (size_t k = 0; k < c.farHolds.size(); ++k) {
            const campaign::Piece& q = c.farLand->pieces[k];
            if (q.owner == n) { whole += q.people; if (c.enemies(n, c.farHolds[k])) lost += q.people, under = c.farHolds[k]; }
            else if (c.farHolds[k] == n && c.enemies(n, q.owner)) taken += q.people, of = q.owner;
        }
        for (auto& w : c.farPushes) if (!w.over()) { const campaign::Piece& q = c.farLand->pieces[size_t(w.piece)]; if (w.by == n) goes.push_back(q.town.empty() ? q.name : q.town); else if (c.farHolds[size_t(w.piece)] == n) comes.push_back(q.town.empty() ? q.name : q.town); }
        if (lost) l.push_back({std::to_string((lost + 500) / 1000) + " of its " + std::to_string((whole + 500) / 1000) + " million people live under " + s.us(c.cabinets.power[under]) + ".", -1});
        if (taken) l.push_back({"It holds land of " + s.us(c.cabinets.power[of]) + (c.farPeople(of, n) < taken ? " and its allies" : "") + " with " + std::to_string((taken + 500) / 1000) + " million people, and needs " + large(taken * c.wayOf(n)->hold / 10) + " men to hold it down."});
        if (!goes.empty()) l.push_back({"It attacks towards " + listed(goes) + "."});
        if (!comes.empty()) l.push_back({"It defends " + listed(comes) + "."});
        l.push_back({"Some " + large(h->men) + " men under arms" + (h->lost >= 5000 ? "; killed, wounded and missing since it began: " + large(h->lost) + "." : ".")});
        part("The war", l);
    }
    // Beyond the chart nobody of ours has counted anything himself: it is what the yearbooks say, and stands as it was on the first day of this war.
    if (const Beyond* w = c.beyondOf(n)) {
        part("Governed", {{w->government + (w->government.empty() || w->government.back() == '.' ? "" : ".")}, {(w->capital.empty() ? std::string() : w->capital + ". ") + (w->people >= 1000000 ? std::to_string(w->people / 1000000) + " million people." : thousands(w->people / 1000 * 1000) + " people.")}});
        std::vector<Line> l;
        if (w->divisions || w->brigades) {
            std::vector<std::string> has;
            if (w->divisions) has.push_back(std::to_string(w->divisions) + (w->divisions == 1 ? " division" : " divisions"));
            if (w->brigades) has.push_back(std::to_string(w->brigades) + (w->brigades == 1 ? " brigade" : " brigades"));
            l.push_back({listed(has) + ", some " + thousands(std::max(1, (w->men + 5000) / 10000) * 10000) + " men."});
        } else l.push_back({"A small army of which our reports say little."});
        part("Army", l), l.clear();
        if (const std::string f = fleetOf(*w); !f.empty()) l.push_back({f + "."}); else if (w->kind == "dominion") l.push_back({"Its ships sail with the Royal Navy and are counted there."});
        part("Navy", l), l.clear();
        if (w->planes >= 20) l.push_back({"Some " + thousands((w->planes + 5) / 10 * 10) + " aircraft of the first line."});
        part("Air", l), l.clear();
        if (const uint8_t lead = c.leader(n)) l.push_back({w->kind == "puppet" ? upper(s.the(c.cabinets.power[lead])) + " decides for it." : "It decides by itself whether it goes to war at the side of " + s.the(c.cabinets.power[lead]) + (c.war(n) ? ", and it has." : ".")});
        std::vector<const Law*> now;                            // what it says of arms first, then the latest; three at most
        if (c.laws) for (auto& q : *c.laws) if (q.power == p && q.kind != "decision" && q.kind != "request" && c.holds(q)) now.push_back(&q);
        std::stable_sort(now.begin(), now.end(), [](auto* a, auto* b) { const bool x = a->effect.find("arms:") != std::string::npos, y = b->effect.find("arms:") != std::string::npos; return x != y ? x : a->from > b->from; });
        for (size_t i = 0; i < now.size() && i < 3; ++i) l.push_back({now[i]->text + (now[i]->text.back() == '.' ? "" : ".")});
        part("Law", l);
    }
    // What our staff or an ally's says of an attack, offensive.cpp. Of anybody else's we know nothing.
    if (!gone && c.war(n) && c.friends(c.player, n)) {
        std::vector<Line> l;
        for (auto& r : c.resolves) if (r.nation == n && r.row < 0 && c.enemies(c.player, r.foe)) l.push_back({std::string(r.begun >= 0 ? "It is attacking " : "It plans to attack ") + (r.begun >= 0 ? s.us(c.cabinets.power[r.foe]) : c.beside(r.place) + " about " + shortDay(r.hour / 24)) + (r.onlyWith && r.begun < 0 ? ", if we attack too." : "."), 1});
        if (l.empty()) if (const auto push = c.offensive(n)) {
            const std::string why = c.because(push, push.u.all() >= 500), where = c.beside(push.s.place);
            if (push.u.all() >= 500) l.push_back({own ? "We could attack " + where + ". " + c.mine(why) + "." : "It is considering an attack " + where + ": " + why + ".", 1});
            else l.push_back({own ? "The General Staff advises against one. " + upper(where) + " " + c.mine(why).replace(0, 1, 1, char(std::tolower(static_cast<unsigned char>(c.mine(why)[0])))) + "." : "It is not planning one. " + upper(where) + " " + why + ".", 0});
        }
        if (std::string no; l.empty() && !own && !c.mayAsk(n, &no)) l.push_back({no, 0});
        for (auto& a : c.appeals) if (a.ally == n && !a.said.empty() && c.hour < a.again) l.push_back({"On " + shortDay(a.heard / 24) + " " + a.said, 0});
        part("Attack", l);
    }
    // What stands where and why, by the book of its supreme command (supreme.cpp): our own, and an ally's in a war we share.
    if (!gone && (own || (c.war(n) && c.friends(c.player, n)))) {
        std::vector<Line> l;
        for (auto& f : c.fronts(n)) l.push_back({f.head + ". " + f.text, f.tone});
        if (own && !l.empty() && c.waits) l.push_back({"This is what our general staff would do. It moves nobody whom you lead.", 0});
        part("Fronts", l);
    }
    if (!c.beyondOf(n)) part("Army", {{armyOf(c, s, n, p, page)}});
    if (own) { std::vector<Line> l; for (auto& t : c.inStore(n)) l.push_back({t}); part("Depots", l); }
    return page;
}

// ---- What he can do ------------------------------------------------------------------------------------------------------------------
namespace {
std::string idOf(const states::Deal& d) { return "deal:" + std::to_string(int(d.kind)) + ":" + std::to_string(d.about) + ":" + std::to_string(d.question); }
std::string titleOf(const states::States& s, const states::Deal& d) {
    using D = states::Deal;
    const std::string o = d.about >= 0 ? s.the(d.about) : "anybody";
    switch (d.kind) {
    case D::Vouch: return d.about >= 0 ? "Guarantee it against " + o : std::string("Guarantee it");
    case D::AskWord: return d.about >= 0 ? "Ask for a guarantee against " + o : std::string("Ask for a guarantee");
    case D::Alliance: return "Offer an alliance";
    case D::Pact: return "Offer a pact of non-aggression";
    case D::Passage: return "Ask to let our troops pass";
    case D::Join: return "Ask it to go to war with " + o;
    case D::Peace: return "Offer peace with the old borders";
    case D::Leave: return "Stay out over " + low(s.data->questions[size_t(d.question)].title);
    case D::Warn: return "Warn it not to attack " + o;
    case D::Renounce: return "Withdraw from our treaties";
    case D::Terms: return "Ask for terms";
    default: return "";
    }
}
}  // namespace
// What can be laid before it, with its likely answer.
static void dealsWith(const Campaign& c, const states::States& s, int me, int p, uint8_t n, std::vector<Deed>& out) {
    for (auto& d : s.deals(me, p)) {
        if (d.kind == states::Deal::Passage && c.beyondOf(n)) continue;           // nobody marches there
        if (d.kind == states::Deal::Terms && c.affairs && s.ending(me, p).kind != states::Data::Ending::Arms) { Deed x; x.id = "terms", x.title = "Ask for terms", x.price = "The enemy lays down its terms, and we answer. The word that we have asked is known the same day."; out.push_back(std::move(x)); continue; }
        if ((d.kind == states::Deal::Alliance || d.kind == states::Deal::Pact || d.kind == states::Deal::Peace) && std::any_of(s.talks().begin(), s.talks().end(), [&](auto& t) { return !t.said && t.deal.kind == d.kind && t.deal.by == p && t.deal.to == me; })) continue;       // it has offered that itself
        Deed x;
        x.id = idOf(d), x.title = titleOf(s, d), x.price = s.costOf(d), x.closed = s.asked(d);
        x.asks = !(d.kind == states::Deal::Vouch || d.kind >= states::Deal::Leave);
        if (x.asks) {
            const states::Answered a = s.weigh(d, true);
            static const char* const yes[] = {"It could go either way, more likely yes", "Probably yes", "It will say yes"}, * const no[] = {"It could go either way, more likely no", "Probably no", "It will say no"};
            x.answer = (a.yes() ? yes : no)[a.sure];
            for (auto& t : a.terms) if (x.why.size() < 5 && std::abs(t.weight) >= 30) x.why.push_back({t.text + ".", t.weight > 0 ? 1 : -1});
        }
        out.push_back(std::move(x));
    }
}
std::vector<std::pair<uint8_t, Deed>> consents(const Campaign& c) {
    std::vector<std::pair<uint8_t, Deed>> out;
    if (!Campaign::playerDecides || !c.cabinets || !c.player || c.cabinets.power[c.player] < 0) return out;
    const states::States s = asSeen(c);
    for (size_t n = 1; n < c.nations.size(); ++n) if (const int p = c.cabinets.power[n]; int(n) != c.player && p >= 0 && !c.nations[n].fallen && !c.beyondOf(uint8_t(n)) && !c.enemies(c.player, uint8_t(n))) {
        std::vector<Deed> all;
        dealsWith(c, s, c.cabinets.power[c.player], p, uint8_t(n), all);
        for (auto& d : all) if (d.asks && d.closed.empty() && d.answer.ends_with("yes")) out.push_back({uint8_t(n), std::move(d)});
    }
    return out;
}
std::vector<Deed> deeds(const Campaign& c, uint8_t n) {
    std::vector<Deed> out;
    if (!Campaign::playerDecides || !c.cabinets || !c.player || n == c.player || c.cabinets.power[c.player] < 0 || c.cabinets.power[n] < 0) return out;
    const states::States s = asSeen(c);
    const int me = c.cabinets.power[c.player], p = c.cabinets.power[n];
    for (auto& t : s.talks()) if (!t.said && t.deal.by == p && t.deal.to == me) { Deed x; x.id = "deal:" + std::to_string(t.id) + ":" + std::to_string(t.due), x.title = "It " + s.asks(t.deal), x.closed = "Answer by " + shortDay(t.due), x.paper = true; out.push_back(std::move(x)); }
    if (const peace::Treaty* t = c.affairs ? c.truce(n) : nullptr; t && t->chair == me) { Deed x; x.id = "march", x.title = "March into the rest of it", x.price = "The armistice is broken, by us. The whole country has to be held, its people will know whom to hate, and nobody will trust the next paper we sign."; out.push_back(std::move(x)); }
    if (const peace::Hold* h = c.affairs ? c.holdOf(n, c.player) : nullptr) {       // our troops hold it: who governs, and how many hold it
        static const char* const title[] = {"Let the army govern", "Send a civil commissioner", "Leave its own offices in place", "Set up a government of our choice"};
        static const char* const price[] = {"Orders are carried out, and the works stand still oftener. Nobody has to be found for it.", "He answers to us alone. More will come out of the works, and more people will hate him than an army that is only there.",
            "Its mayors and its police go on, and know everybody. Fewer resist, as long as they are not asked for what no mayor of theirs can sign.", "Those who take office under us are traitors to the rest. It will sign what we lay before it, and resistance grows."};
        for (int r : {0, 1, 2, 3}) if (int(h->rule) != r) { Deed x; x.id = "rule:" + std::to_string(r), x.title = title[r], x.price = price[r]; out.push_back(std::move(x)); }
        Deed x;
        x.id = "guard:2", x.title = "Send two divisions to hold it";
        x.price = "The General Staff takes them from where no enemy stands, the least experienced first. They are missing everywhere else. " + std::to_string(h->there / 10) + " are there, and " + std::to_string((h->need + 9) / 10) + " would be enough.";
        out.push_back(std::move(x));
    }
    if (c.enemies(c.player, n) && c.affairs && !c.nations[n].fallen) {              // a table, at which everything can be spoken of
        Deed x;
        std::string why;
        const bool comes = c.wouldTalk(c.player, n, &why);
        x.id = "talks", x.title = "Propose talks about peace", x.price = "The delegates of both sides sit down, and a treaty is laid on the table. Until it is signed the war goes on.", x.asks = true;
        x.answer = comes ? "It will come" : "It will not come today", x.why.push_back({why + ".", comes ? 1 : -1});
        if (!comes) x.closed = "It sees nothing to talk about";
        out.push_back(std::move(x));
    }
    dealsWith(c, s, me, p, n, out);
    // Help without war: what we could give it, what it could give us, and trade.
    const size_t before = out.size();
    if (c.affairs && !c.nations[n].fallen && !c.enemies(c.player, n)) {
        auto weighed = [&](Deed& x, const std::vector<states::Cause>& l) {
            int sum = 0;
            for (auto& t : l) sum += t.weight;
            static const char* const yes[] = {"It could go either way, more likely yes", "Probably yes", "It will say yes"}, * const no[] = {"It could go either way, more likely no", "Probably no", "It will say no"};
            x.asks = true, x.answer = (sum >= 0 ? yes : no)[std::abs(sum) >= 120 ? 2 : std::abs(sum) >= 60 ? 1 : 0];
            for (auto& t : l) if (x.why.size() < 5 && std::abs(t.weight) >= 20) x.why.push_back({t.text + ".", t.weight > 0 ? 1 : -1});
            return sum;
        };
        const auto lane = c.laneTo(c.player, n);
        const std::string way = !lane.days ? "" : lane.sea ? " By ship, about " + std::to_string(lane.days) + " days" + (lane.safe < 990 ? ", and " + std::to_string((1000 - lane.safe) / 10) + " in a hundred do not arrive." : ".") : " By rail, about " + std::to_string(lane.days) + " days.";
        auto send = [&](Help::Goods g, Help::Price p_, const char* title, const char* price) {
            Deed x;
            std::string no_;
            const bool can = c.mayHelp(c.player, n, g, &no_);
            if (!can && no_ != "It is on its way already") return;
            x.id = "help:" + std::to_string(int(g)) + ":" + std::to_string(int(p_)), x.title = title, x.price = price + way, x.closed = can ? "" : no_;
            out.push_back(std::move(x));
        };
        if (c.nations[n].foes || s.dreads(p) >= 0) {
            send(Help::Guns, Help::Given, "Send it guns", "Forty guns every ten days for a year, out of batteries that stand at no front. They are missing here. Whoever fights it will trust us less.");
            send(Help::Guns, Help::Sold, "Sell it guns", "The same for money. It is what trade is, and angers its enemies less.");
            send(Help::Aircraft, Help::Given, "Send it aircraft", "Twelve aircraft every ten days for a year, out of our groups. Their pilots are its own. Whoever fights it will trust us less.");
        }
        send(Help::Volunteers, Help::Given, "Let volunteers go", "One brigade under its flag. We are not at war, and everybody knows whose men they are.");
        // Over the sea arms are bought, in peace too: Britain and France ordered aircraft in America from 1938 on.
        using Offer = std::tuple<Help::Goods, Help::Price, const char*, const char*>;
        std::vector<Offer> offers;
        if (c.beyondOf(n)) offers = {{Help::Guns, Help::Sold, "Buy guns from it", "Forty guns every ten days for a year, paid in foreign currency."}, {Help::Aircraft, Help::Sold, "Buy aircraft from it", "Twelve aircraft every ten days for a year, paid in foreign currency."}};
        if (c.nations[c.player].foes) for (const Offer& o : {Offer{Help::Guns, Help::Given, "Ask it for guns", "Forty guns every ten days for a year."}, {Help::Guns, Help::Bases, "Offer bases for guns", "Forty guns every ten days for a year. Its ships and troops may use our harbours and airfields, and stay."}, {Help::Aircraft, Help::Bases, "Offer bases for aircraft", "Twelve aircraft every ten days for a year. Its ships and troops may use our harbours and airfields, and stay."}}) offers.push_back(o);
        for (auto [g, price, title, text] : offers) {
            Deed x;
            std::string no_;
            const bool can = c.mayHelp(n, c.player, g, &no_);
            if (!can && no_ != "It is on its way already") continue;
            const int sum = weighed(x, c.wouldGive(n, c.player, g, price));
            if (price == Help::Bases && sum < 0 && sum < -200) continue;
            x.id = "ask:" + std::to_string(int(g)) + ":" + std::to_string(int(price)), x.title = title, x.price = text + (c.beyondOf(n) ? way : std::string()), x.closed = can ? "" : no_;
            out.push_back(std::move(x));
        }
        if (c.books(c.player)) for (size_t g = 0; g < c.affairs.data->goods.size(); ++g) if (const auto& k = c.affairs.data->goods[g]; k.from == p) {
            if (std::any_of(c.affairs.deals.begin(), c.affairs.deals.end(), [&](auto& d) { return d.good == int(g) && d.to == c.player; })) continue;
            Deed x;
            weighed(x, c.wouldSell(int(g), c.player));
            const auto l = c.laneTo(n, c.player);
            x.id = "buy:" + std::to_string(g), x.title = "Buy: " + k.text, x.price = thousands(k.tons) + " tonnes a month, for as long as both keep to it, paid in foreign currency." + (!l.days ? "" : l.sea ? " It comes by ship" + (l.safe < 990 ? std::string(", and ") + std::to_string((1000 - l.safe) / 10) + " in a hundred do not get through." : std::string(".")) : " It comes by rail.");
            if (!l.days) x.closed = "There is no way for it";
            else if (c.embargoed(n, c.player) || c.embargoed(c.player, n)) x.closed = "There is no trade between us";
            out.push_back(std::move(x));
        }
        Deed x;
        const bool stopped = c.embargoed(c.player, n);
        x.id = stopped ? "trade:1" : "trade:0", x.title = stopped ? "Trade with it again" : "Stop all trade with it", x.price = stopped ? "What we bought there comes again." : "Nothing goes there and nothing comes. What our own works bought there is missing. It will trust us less.";
        out.push_back(std::move(x));
    }
    for (size_t i = before; i < out.size(); ++i) out[i].group = "Help and trade";
    // Acts of our own that are about this country.
    const auto& d = *c.cabinets.data;
    const auto all = could(c);
    for (auto& k : all) for (const char* what : {"send:", "more:", "place:", "attack:"}) if (const std::string his = what + std::to_string(int(n)); k.id == his || k.id.starts_with(his + ":")) { Deed x; x.id = k.id, x.title = k.title, x.price = k.price, x.could = true; out.push_back(std::move(x)); }       // troops for an ally: allies.cpp
    for (auto& k : all) if (k.id.starts_with("do:")) if (const int r = d.row(k.id.substr(3)); r >= 0) {
        const auto& a = d.acts[size_t(r)];
        bool about = (a.what == states::Row::Vouch || a.what == states::Row::Join) && std::find(a.about.begin(), a.about.end(), int(p)) != a.about.end();
        if (a.what == states::Row::Claim) for (int q : a.about) about |= d.questions[size_t(q)].target == p;
        for (auto& e : a.effects) about |= (e.kind == states::Effect::Word || e.kind == states::Effect::Press) && e.a == p;
        if (about) { Deed x; x.id = k.id, x.title = k.title, x.price = k.price, x.could = true; out.push_back(std::move(x)); }
    }
    return out;
}
bool undertake(Campaign& c, uint8_t n, const std::string& id, std::string* why) {
    auto no = [&](std::string w) { if (why) *why = std::move(w); return false; };
    if (!Campaign::playerDecides || !c.cabinets || !c.player || c.cabinets.power[c.player] < 0 || c.cabinets.power[n] < 0) return no("Your government decides this.");
    states::States& s = c.cabinets.states;
    s.player = c.cabinets.power[c.player], s.show(c.view());
    if (id == "march") return c.breakTruce(n, c.player) || no("There is no armistice any more.");
    if (id.starts_with("rule:")) return c.administer(n, peace::Hold::Rule(std::clamp(std::atoi(id.c_str() + 5), 0, 3))) || no("Our troops do not hold it any more.");
    if (id.starts_with("guard:")) return c.garrison(n, std::atoi(id.c_str() + 6), c.player) > 0 || no("No division is free for it.");
    auto numbers = [&] { std::pair<int, int> r{0, 0}; if (const size_t a = id.find(':'); a != std::string::npos) { r.first = std::atoi(id.c_str() + a + 1); if (const size_t b = id.find(':', a + 1); b != std::string::npos) r.second = std::atoi(id.c_str() + b + 1); } return r; };
    if (id.starts_with("help:") || id.starts_with("ask:")) {
        const auto [g, price] = numbers();
        if (g < 0 || g >= Help::kGoods || price < 0 || price >= Help::kPrices) return no("That is no longer possible.");
        const bool ask = id[0] == 'a';
        const uint8_t from = ask ? n : c.player, to = ask ? c.player : n;
        if (std::string w; !c.mayHelp(from, to, Help::Goods(g), &w)) return no(w + ".");
        if (ask) { int sum = 0; std::string worst; for (auto& t : c.wouldGive(from, to, Help::Goods(g), Help::Price(price))) { sum += t.weight; if (t.weight < 0 && worst.empty()) worst = t.text; } if (sum < 0) return no("It says no. " + worst + "."); }
        return c.help(from, to, Help::Goods(g), Help::Price(price)) || no("That is no longer possible.");
    }
    if (id.starts_with("buy:")) {
        const int g = numbers().first;
        if (g < 0 || size_t(g) >= c.affairs.data->goods.size()) return no("That is no longer possible.");
        int sum = 0;
        std::string worst;
        for (auto& t : c.wouldSell(g, c.player)) { sum += t.weight; if (t.weight < 0 && worst.empty()) worst = t.text; }
        if (sum < 0) return no("It says no. " + worst + ".");
        return c.buy(g, c.player) || no("That is no longer possible.");
    }
    if (id.starts_with("arms:")) {                              // a row of nation::sellers(), and how many
        const auto [seller, pieces] = numbers();
        if (std::string w; !c.mayOrder(seller, c.player, pieces, &w)) return no(w + ".");
        int sum = 0;
        std::string worst;
        for (auto& t : c.wouldArm(n, c.player)) { sum += t.weight; if (t.weight < 0 && worst.empty()) worst = t.text; }
        if (sum < 0) return no("It says no. " + worst + ".");
        return c.order(seller, c.player, pieces) || no("That is no longer possible.");
    }
    if (id.starts_with("trade:")) return c.embargo(c.player, n, id == "trade:0"), true;
    if (id == "talks") { std::string w; return c.talks(c.player, n, &w, true) || no(w); }
    if (id == "terms") { const bool ok = c.openTable(c.player, n); if (ok) s.seated(s.player); return ok || no("Nobody answers us."); }
    for (auto& d : s.deals(s.player, c.cabinets.power[n])) if (idOf(d) == id) {
        if (const std::string w = s.asked(d); !w.empty()) return no(w);
        return s.propose(d) || no("That is no longer possible.");
    }
    return no("That is no longer possible: something has changed.");
}
std::vector<Heard> heard(const Campaign& c) {
    std::vector<Heard> out;
    if (!c.cabinets || !c.player || c.cabinets.power[c.player] < 0) return out;
    const auto& s = c.cabinets.states;
    for (auto& t : s.talks()) if (t.deal.by == s.player && (t.said == 1 || t.said == 2) && t.due == s.view().day && c.cabinets.nation[size_t(t.deal.to)]) {
        Heard h{t.id, c.cabinets.nation[size_t(t.deal.to)], t.said == 1, s.The(t.deal.to) + (t.said == 1 ? " says yes to " : " says no to ") + s.titleOf(t.deal), ""};
        // The reason it gave, as it was told that morning: what has been signed since is no reason.
        for (auto& a : c.acts) if (a.what == states::What::Word && a.by == t.deal.to && a.about == t.deal.by && a.day == t.due) if (const size_t at = a.text.find(s.titleOf(t.deal) + ". "); at != std::string::npos) h.why = a.text.substr(at + s.titleOf(t.deal).size() + 2) + ".";
        out.push_back(h);
    }
    return out;
}
}  // namespace campaign
