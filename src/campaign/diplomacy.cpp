#include "diplomacy.hpp"
#include "calendar.hpp"
#include <algorithm>

namespace campaign {
namespace {
using states::Bond;
std::string upper(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32); return s; }
std::string low(std::string t) { if (t.rfind("The ", 0) == 0 || t.rfind("Bases ", 0) == 0 || t.rfind("Soldiers ", 0) == 0) t[0] = char(t[0] - 'A' + 'a'); return t; }
std::string listed(const std::vector<std::string>& l) { std::string s; for (size_t i = 0; i < l.size(); ++i) s += (!i ? "" : i + 1 == l.size() ? " and " : ", ") + l[i]; return s; }
std::string thousands(int64_t v) { std::string s = std::to_string(v); for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ","); return s; }
std::string shortDay(int day) { const std::string d = calendar::words(day); return d.substr(0, d.rfind(' ')); }

states::States asSeen(const Campaign& c) { states::States s = c.cabinets.states; s.player = c.player ? c.cabinets.power[c.player] : -1, s.show(c.view()); return s; }

// Its army as our own reports have it. Of a friend's we are told what he has.
std::string armyOf(const Campaign& c, const states::States& s, uint8_t n, int power) {
    if (c.nations[n].fallen) return "Its army has laid down its arms.";
    int many = 0;
    int64_t men = 0;
    const bool open = c.friends(c.player, n);
    if (open) { for (auto& u : c.units) if (u.nation == n && !u.gone_()) ++many, men += u.men; }
    else for (auto& k : c.sightings(c.player)) if (k.nation == n) ++many, men += k.men;
    std::string t = !many ? "We have no reports of its army." : (n == c.player ? "We have " : open ? "It has " : "We know of ") + (many == 1 ? "one division" : std::to_string(many) + " divisions and brigades") + (men >= 1000 ? ", some " + thousands(men / 1000 * 1000) + " men." : ".");
    if (power < 0) return t;
    const auto& side = s.view().side[power];
    static const char* const called[] = {"", " It mans its border.", " It has called up a part of its reservists.", " It has mobilised."};
    static const char* const ours[] = {"", " Our border is manned.", " A part of our reservists is called up.", " We have mobilised."};
    t += (n == c.player ? ours : called)[int(side.level)];
    if (side.level != states::Level::General && c.cabinets.power[c.player] >= 0) if (const int soon = side.day30 * (n == c.player ? 100 : s.data->powers[size_t(c.cabinets.power[c.player])].sees) / 1000; soon > 0) t += " Our staff reckons with " + std::to_string(soon) + " thirty days after a call-up.";
    return t;
}
}  // namespace

const char* words(Bond b) {
    static const char* const w[] = {"no tie", "allied", "guaranteed", "friendly", "wary", "hostile", "at war"};
    return w[int(b)];
}

std::vector<states::Tie> ties(const Campaign& c, uint8_t nation) {
    std::vector<states::Tie> out(c.nations.size());
    const int me = c.cabinets ? c.cabinets.power[nation] : -1;
    states::States s;
    if (me >= 0) s = asSeen(c);
    for (size_t i = 1; i < c.nations.size(); ++i) if (i != nation && !c.nations[i].name.empty()) {
        const int p = me >= 0 ? c.cabinets.power[i] : -1;
        states::Tie& t = out[i];
        if (p >= 0 && !c.nations[i].fallen && !c.nations[nation].fallen) t = s.tie(me, p);
        // The troops of two countries stand together, or against each other, whatever was signed: a dependency, a partner, a war without a government.
        if (c.enemies(nation, uint8_t(i))) t = {Bond::War, c.nations[i].fallen ? "Its army has laid down its arms" : t.bond == Bond::War ? t.why : "They are at war"};
        else if (c.friends(nation, uint8_t(i)) && t.bond != Bond::Allied) t = {Bond::Allied, "Their troops stand on one side"};
        else if (p < 0) t.why = c.nations[i].fallen ? "Its army has laid down its arms" : "It keeps out of all this";
    }
    return out;
}

CountryPage country(const Campaign& c, uint8_t n) {
    CountryPage page;
    page.nation = n, page.name = c.nations[n].name;
    page.power = c.cabinets && c.player && c.cabinets.power[c.player] >= 0 ? c.cabinets.power[n] : -1;
    const int p = page.power, me = c.cabinets && c.player ? c.cabinets.power[c.player] : -1;
    if (p < 0) {
        page.tie = ties(c, c.player)[n];
        page.parts.push_back({"Army", {{armyOf(c, c.cabinets.states, n, -1)}}});
        return page;
    }
    const states::States s = asSeen(c);
    const auto& d = *c.cabinets.data;
    const bool gone = s.view().side[p].beaten, own = n == c.player;
    const std::string it = own ? "We" : "It", has = own ? "We have" : "Has";
    if (!gone) page.leader = s.leader(p);
    using Line = CountryPage::Line;
    auto part = [&](const char* head, std::vector<Line> l) { if (!l.empty()) page.parts.push_back({head, std::move(l)}); };
    const int n_ = int(d.powers.size());
    if (n != c.player) {
        page.tie = ties(c, c.player)[n];
        std::vector<Line> l;
        if (!gone) for (auto& k : s.regards(p, me)) if (l.size() < 3 && std::abs(k.weight) >= 20) l.push_back({k.text + ".", k.weight > 0 ? 1 : -1});
        if (l.empty() && !gone) l.push_back({"Nothing binds it to us and nothing parts us."});
        part("Of us", l);
    } else {                                                    // his own country, as the others see it
        std::vector<std::string> for_, wary;
        std::vector<std::pair<int, int>> order;
        for (int o = 0; o < n_; ++o) if (o != p && !s.view().side[o].beaten) { for (auto [t, by] : s.fightsFor(o)) if (t == p) for_.push_back(s.the(o) + " against " + s.the(by)); order.push_back({s.regard(o, p), o}); }
        std::stable_sort(order.begin(), order.end());
        std::vector<Line> l;
        l.push_back({for_.empty() ? "Our missions know nobody who would fight for us today." : "Our missions expect that " + listed(for_) + " would fight for us.", for_.empty() ? -1 : 1});
        for (auto [size, o] : order) if (size <= -100 && l.size() < 4) if (const auto k = s.regards(o, p); !k.empty()) for (auto& x : k) if (x.weight < 0) { l.push_back({upper(s.the(o)) + ": " + x.text + ".", -1}); break; }
        part("The others", l);
    }
    if (!gone) {
        std::vector<Line> l;
        std::vector<std::string> said;
        for (auto& w : s.wishes(p)) {
            const auto& q = d.questions[size_t(w.question)];
            const auto& k = s.crisis(w.question);
            const std::string of = q.target >= 0 ? " of " + s.us(q.target) : "";
            if (w.aloud && k.stage < states::States::Settled) l.push_back({it + (own ? " demand" : " demands") + of + ": " + low(q.title) + (k.stage == states::States::Talks && k.due >= c.hour / 24 ? ", by " + shortDay(k.due) + "." : ".")});
            else if (w.aloud) l.push_back({it + (own ? " have let our" : " has let its") + " claim rest: " + low(q.title) + "."});
            else said.push_back(low(q.title));
        }
        if (!said.empty() && n != c.player) l.push_back({"It is said to want " + listed(said) + " (a guess)."});
        else if (!said.empty()) l.push_back({"The others think that we want " + listed(said) + "."});
        if (l.empty() && n != c.player) l.push_back({"Nothing that we know of."});
        part(own ? "We want" : "Wants", l), l.clear();
        for (int k = 0; k < 2; ++k) if (const int o = s.dreads(p, k); o >= 0) {
            std::string why;
            for (auto& x : s.regards(p, o)) if (x.weight < 0) { why = ". " + x.text; break; }
            l.push_back({upper(s.the(o)) + why + "."});
        }
        if (l.empty()) l.push_back({"Nobody in particular."});
        part(own ? "We fear" : "Fears", l), l.clear();
        std::vector<std::string> firm, loose, pact;
        for (auto& w : s.pledges(p)) (w.size < 0 ? pact : w.size >= 12 ? firm : loose).push_back(s.us(w.to) + (w.size >= 12 && w.against >= 0 ? " against " + s.us(w.against) : ""));
        if (!firm.empty()) l.push_back({has + (own ? " given our word to " : " given its word to ") + listed(firm) + "."});
        if (!loose.empty()) l.push_back({"Looser treaties with " + listed(loose) + "."});
        if (!pact.empty()) l.push_back({(own ? std::string("We are bound") : std::string("Bound")) + " by a pact not to act against " + listed(pact) + "."});
        if (l.empty()) l.push_back({has + " promised nobody anything."});
        part(own ? "Our word" : "Its word", l), l.clear();
        std::vector<std::string> fights;
        for (auto [t, by] : s.fightsFor(p)) fights.push_back(s.us(t) + " against " + s.us(by));
        l.push_back({fights.empty() ? own ? "For nobody, if it went by our government." : "For nobody but itself, as our missions see it." : listed(fights) + (own ? ", if it went by our government." : ", as our missions see it.")});
        l[0].text = upper(l[0].text);
        part("Fights for", l);
    }
    part("Army", {{armyOf(c, s, n, p)}});
    return page;
}
}  // namespace campaign
