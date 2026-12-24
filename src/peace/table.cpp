// The sums of the peace table: what an article is worth to each of those who sit there, what each needs, what he would write himself and what he asks for. docs/peace.md, section 2.
#include "peace.hpp"
#include "states/phrase.hpp"
#include <algorithm>

namespace peace {
namespace {
using phrase::big;
int64_t root(int64_t v) { int64_t r = 0; for (int64_t b = int64_t(1) << 30; b; b >>= 1) if ((r + b) * (r + b) <= v) r += b; return r; }
int grows(int x) { return int(root(root(int64_t(x) * x * x * 100000000))); }       // x to the power of 3/4, hundredths: half a country is less than half of what the whole is worth to it
}  // namespace

int Table::people(int p) const { int n = 0; for (auto& k : view.pieces) if (k.owner == p && data->lands[size_t(k.land)].of < 0) n += data->lands[size_t(k.land)].people; return std::max(1, n); }

// The border near Leningrad costs Finland 15 points, the price at which it asks (75 less 60); a fifth of the country 25, half of it 45, with the capital 25 more. Half of that for a land where nobody counts himself to it.
int Table::own(int p, const Piece& k) const {
    const Land& l = data->lands[size_t(k.land)];
    if (l.of == p) return 25 + std::min(60, l.people / 100);    // a colony is pride and trade, not the country itself
    const int share = int(std::min<int64_t>(1000, int64_t(l.people) * 1000 / people(p)));
    const int size = 25 + grows(share) * 20 / 562 + (k.seat ? 250 : 0);
    return size * (50 + (l.folk.empty() ? 50 : l.part(p)) / 2) / 100;
}
int Table::goes(const Piece& k, const Draft& d) const {
    for (auto& a : d) if (a.kind == Article::Give && a.land == k.land) return a.to;
    for (auto& a : d) if (a.kind == Article::Give && a.land < 0 && a.by == k.was) return a.to;
    return view.armistice ? k.holder : k.owner;
}

int Table::value(int p, const Article& a, std::string* why) const {
    const Party* me = party(p);
    if (!me) return 0;
    const Party* L = party(a.by);
    const bool other = L && L->side != me->side, self = a.by == p;
    const std::string it = p == player() ? "we" : "it", its = p == player() ? "our" : "its", have = p == player() ? " have" : " has";
    auto say = [&](std::string t) { if (why) *why = big(std::move(t)); };
    auto fears = [&](int o) { return o < 0 ? 0 : int(me->fears[o]); };
    // What is only until there is peace weighs less with whoever bears it.
    auto borne = [&](int cost) { return view.armistice ? cost * 7 / 10 : cost; };
    int v = 0;
    switch (a.kind) {
    case Article::Give: {
        const bool ally = a.by >= 0 && (me->word & bit(a.by));
        if (a.land < 0) {
            int size = 0;
            for (auto& w : view.wants) if (w.kind == Want::Whole && w.of == a.by && w.by == p) size = w.size * 10;
            if (a.by == a.to) {                                 // a country is free again
                bool held = false;
                for (auto& k : view.pieces) held |= k.was == a.by && k.holder == p;
                if (self) { say((p == player() ? "we are" : "it is") + std::string(" a free country again")); return 900; }
                if (held && !ally) { say(it + " would have to leave " + who(a.by)); return -40 - size / 3; }
                if (ally) { say(it + have + " given " + who(a.by) + " " + its + " word"); return 200; }
                say(he(a.by) + " would be free again");
                return me->votes ? 90 : 0;
            }
            if (self) { say("there would be no " + words->data->powers[size_t(p)].name + " any more"); return -1000; }
            if (a.to == p) { say(size ? it + (p == player() ? " want" : " wants") + " the whole country" : it + " would have a whole country to hold down"); return size ? size : 40; }
            if (ally) { say(it + have + " given " + who(a.by) + " " + its + " word"); return -250; }
            say(it + (p == player() ? " do not trust " : " does not trust ") + who(a.to));
            return -std::max(0, fears(a.to) - 80) / 3 - (me->votes ? 60 : 0);
        }
        const Piece* k = piece(a.land);
        if (!k || a.to == k->owner) return 0;
        const Land& l = data->lands[size_t(a.land)];
        const int weight = std::min(100, 20 + l.people / 100);  // per cent: how much of a change it is in the eyes of others
        if (p == a.to) {
            if (k->was == p) { v = own(p, *k), say(it + (p == player() ? " get " : " gets ") + l.say + " back"); break; }
            for (auto& w : view.wants) if (w.kind == Want::Some && w.by == p && w.land == a.land) v = std::max(v, w.size * 10);
            if (v) { say(it + have + " always wanted " + l.say); break; }
            const int part = l.part(p);
            if (part >= 20) { v = 30 + part * 12 / 10, say("many of " + its + " people live in " + l.say); break; }
            v = me->votes ? -20 : 25, say(me->votes ? it + (p == player() ? " have" : " has") + " no wish to rule foreigners in " + l.say : l.say + (l.many ? " make " : " makes ") + (p == player() ? "us" : "it") + " larger");
        } else if (p == k->owner) {
            v = -(k->was == p ? own(p, *k) : own(p, *k) / 2);
            const int share = int(std::min<int64_t>(100, int64_t(l.people) * 100 / people(p)));
            say(it + " would lose " + l.say + (l.of == p || share < 2 ? "" : " and " + std::to_string(share) + " % of " + its + " people"));
        } else if (k->owner >= 0 && ally) v = -40 - own(k->owner, *k) / 4, say(it + have + " promised to stand by " + who(k->owner));
        else {
            const int of = fears(k->owner), to = fears(a.to);
            const bool beside = k->near & bit(p);
            if (to >= 120 && to > of) v = -(to - 80) * weight / (beside ? 200 : 300), say(it + (p == player() ? " do" : " does") + " not want " + who(a.to) + " to have " + l.say);
            else if (other && of >= 120) v = of * weight / 800, say(he(k->owner) + " would be weaker without " + l.say);
            else if (k->was == a.to && (me->word & bit(a.to))) v = 60, say(he(a.to) + (a.to == player() ? " get " : " gets ") + l.say + " back");
            else if (k->was == a.to && me->votes) v = 20, say(he(a.to) + (a.to == player() ? " get " : " gets ") + l.say + " back");
        }
        break;
    }
    case Article::Army: {
        if (!L) return 0;
        const int whole = std::max(10, L->before), left = std::clamp(1000 - a.size * 10 * 1000 / whole, 0, 1000);
        if (self) {
            v = -130 * left / 1000 - (a.size ? 0 : 40);
            int beside = -1;                                    // somebody who is not at this table, or on its own side
            for (int o = 0; o < kPowers; ++o) if (const Party* q = party(o); o != p && fears(o) >= 180 && (!q || q->side == me->side) && (beside < 0 || fears(o) > fears(beside))) beside = o;
            if (beside >= 0) v -= 40 * left / 1000, say("with " + std::to_string(a.size) + " divisions " + it + " could not stand up to " + who(beside));
            else say("with " + std::to_string(a.size) + " divisions " + it + " could not defend " + (p == player() ? "ourselves" : "itself"));
            v = borne(v);
        } else if (other) v = std::min(200, fears(a.by) * 30 / 100) * left / 1000, say(of("army", a.by) + ", " + std::to_string(a.size) + " divisions, would be no danger");
        else if (me->word & bit(a.by)) v = -20, say("a weak " + who(a.by) + " is no help");
        break;
    }
    case Article::Empty: {
        const Piece* k = piece(a.land);
        if (!k) return 0;
        const std::string& l = data->lands[size_t(a.land)].say;
        if (self) v = borne(-60), say("no soldiers of " + its + " own in " + l);
        else if (other) {
            for (auto& w : view.wants) if (w.kind == Want::Empty && w.by == p && w.land == a.land) v = w.size * 10;
            if (!v && (k->near & bit(p))) v = fears(a.by) * 15 / 100;
            if (v) say("no soldiers of " + who(a.by) + " in " + l);
        }
        break;
    }
    case Article::Rule:
        if (!L || !a.size) return 0;
        if (a.size == 1) {
            if (self) v = me->votes ? -20 : -300, say(me->votes ? "an election with foreign troops in the country" : its + " government would have to go");
            else if (other) v = me->votes ? 40 + fears(a.by) / 4 : 20, say("another government will sit in " + in(a.by));
        } else if (a.size == 2) {
            if (self) v = 300, say(its + " government goes home");
            else if (me->word & bit(a.by)) v = 100, say(of("government", a.by) + " goes home");
        } else {
            if (self) v = -300, say(he(a.to) + " would choose " + its + " government");
            else if (a.to == p) v = 60 + fears(a.by) * 3 / 10, say(it + (p == player() ? " choose" : " chooses") + " who governs there");
            else if (fears(a.to) >= 120) v = -(fears(a.to) - 80) / 3, say(it + (p == player() ? " do" : " does") + " not want " + who(a.to) + " to rule in " + in(a.by));
            else if (me->word & bit(a.by)) v = -100, say(it + have + " given " + who(a.by) + " " + its + " word");
        }
        break;
    case Article::Money: {
        const int time = a.years ? 5 + std::min<int>(10, a.years) : 10;
        if (self) v = borne(-a.size * 8 * time / 15), say(std::to_string(a.size) + " % of all that " + it + (p == player() ? " earn" : " earns") + " would go abroad");
        else if (a.to == p) v = std::min(100, me->lost / 5 + me->land / 5) * std::min<int>(10, a.size) / 10 + 3 * std::min<int>(20, a.size), say(me->land >= 100 ? "money to build up again what was destroyed" : "money for what the war has cost");
        break;
    }
    case Article::Stay: {
        const int now = L ? std::max<int>(L->land, L->fallen ? 1000 : 50) : 0, share = a.size >= 3 ? 1000 : a.size == 2 ? std::max(600, std::min(1000, now + 100)) : now;
        const int time = a.years ? 5 + std::min<int>(10, a.years) : 10;
        if (self) v = borne(-200 * share / 1000 * time / 10), say(he(a.to) + " would hold " + (share >= 950 ? "the whole country" : share >= 450 ? "half the country" : "part of the country") + (a.years ? " for " + std::to_string(a.years) + " years" : ""));
        else if (a.to == p) {
            v = fears(a.by) * share / 5000;
            if (me->busy && me->sea && a.size >= 2 && view.armistice) v += 100, say(it + (p == player() ? " need" : " needs") + " the coast against " + who(me->rival));
            else say(its + " troops see to it that the treaty is kept");
        } else if (other && fears(a.to) >= 120) v = -(fears(a.to) - 80) * share / 5000, say(it + (p == player() ? " do" : " does") + " not want troops of " + who(a.to) + " there");
        else if (other) v = fears(a.by) * share / 12000, say("somebody sees to it that the treaty is kept");
        break;
    }
    case Article::Fleet:
        if (!L || !L->ships || !a.size) return 0;
        if (self) v = borne(a.size == 1 ? -20 - L->ships * 6 / 10 : -80 - L->ships * 2), say(a.size == 1 ? its + " fleet would lie in harbour without its guns" : it + " would have to hand over " + its + " fleet");
        else if (other && a.size == 1) v = (me->busy && me->sea ? 40 + L->ships / 2 : fears(a.by) / 20), say(me->busy && me->sea ? of("fleet", a.by) + " does not go over to " + who(me->rival) : of("fleet", a.by) + " stays in harbour");
        else if (other && a.to == p) v = 50 + L->ships, say(it + (p == player() ? " get" : " gets") + " the fleet");
        else if (other) v = -fears(a.to) / 10, say(he(a.to) + " would get the fleet");
        break;
    case Article::Pact:
        if (self) v = -50, say(it + " would leave " + its + " friends");
        else if (other) {
            v = 40 + fears(a.by) / 10;
            if (L && me->rival >= 0 && me->busy && (L->word & bit(me->rival))) v += 60, say(he(a.by) + " and " + who(me->rival) + " would be parted"); else say(he(a.by) + " would stand alone");
        }
        break;
    case Article::Captives: {
        const int mine = me->captive;
        int theirs = 0;
        for (auto& q : view.parties) if (q.side != me->side) theirs = std::max<int>(theirs, q.captive);
        if (a.size) v = std::min(120, mine * 15 / 100) - std::min(30, theirs / 20), say(mine > theirs / 3 ? its + " prisoners come home" : it + " would send " + "the prisoners home");
        else v = -std::min(100, mine / 10) + std::min(20, theirs / 25), say(mine ? its + " prisoners would stay where they are" : "the prisoners stay until there is peace");
        break;
    }
    default: break;
    }
    return v;
}

std::vector<Cause> Table::weigh(int p, const Draft& d) const {
    std::vector<Cause> l;
    const Party* me = party(p);
    if (!me) return l;
    for (auto& a : d) { std::string t; if (const int v = value(p, a, &t); v && !t.empty()) l.push_back({v, std::move(t), false}); }
    // Whom it has promised to help and who is left where he was; and two who are to have the same land by the wish of one of them: that shows in what is missing, needs().
    for (auto& q : view.parties) if (q.power != p && q.side == me->side && (q.fallen || q.exile) && (me->word & bit(q.power)) && !view.armistice) {
        bool named = false;
        for (auto& a : d) named |= a.kind == Article::Give && a.land < 0 && a.by == q.power;
        bool held = false;
        for (auto& k : view.pieces) held |= k.was == q.power && k.holder != q.power;
        if (!named && held) l.push_back({-200, big(std::string("nothing is said of ") + who(q.power)), false});
    }
    std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return std::abs(a.weight) > std::abs(b.weight); });
    return l;
}

// What he would write: his claims, his own land, the free countries he has promised, and whatever makes the other side less to be feared.
std::vector<Article> Table::wants(int p) const {
    std::vector<std::pair<int, Article>> l;
    const Party* me = party(p);
    if (!me) return {};
    auto add = [&](Article a) { if (const int v = value(p, a); v >= 15) l.push_back({v, a}); };
    if (!view.armistice) {
        std::vector<int> free;
        for (auto& k : view.pieces) {
            const Party* o = party(k.owner);
            if (k.was >= 0 && k.holder != k.was && std::find(free.begin(), free.end(), k.was) == free.end())
                if (const Party* q = party(k.was); (q && (q->exile || (q->fallen && me->side == side(chair))) && q->side == me->side) || (!q && me->votes && (view.gone & bit(k.was)))) free.push_back(k.was);       // countries that are gone, for whoever has not forgotten them
            if (k.owner != p && (!o || o->side == me->side)) continue;          // whose land it is by right has to sit here: nobody signs away what is a third's
            if (k.was == p && k.owner != p) add({Article::Give, k.owner, int8_t(p), k.land});
            else if (k.was >= 0 && k.was != k.owner && !(view.gone & bit(k.was)) && o && o->side != me->side) add({Article::Give, k.owner, k.was, k.land});
            for (auto& w : view.wants) if (w.by == p && w.kind == Want::Some && w.land == k.land && k.owner != p) add({Article::Give, k.owner, int8_t(p), k.land});
            for (auto& w : view.wants) if (w.by == p && w.kind == Want::Empty && w.land == k.land && k.owner >= 0) add({Article::Empty, k.owner, -1, k.land});
        }
        for (int x : free) add({Article::Give, int8_t(x), int8_t(x)});
        for (auto& w : view.wants) if (w.by == p && w.kind == Want::Whole && party(w.of) && party(w.of)->side != me->side) add({Article::Give, w.of, int8_t(p)});
    }
    for (auto& q : view.parties) if (q.side != me->side) {
        int most = 0;
        for (auto& o : view.parties) if (o.side == q.side) most = std::max(most, o.before);
        if (q.before * 5 < most) continue;                      // the small ones are not asked for ships and garrisons
        const int8_t x = q.power, me_ = int8_t(p);
        if (me->odds <= 0) continue;                            // whoever is losing thinks of his own land
        add({Article::Army, x, -1, -1, int16_t(std::max(5, q.before / 100 * 1))});
        if (!view.armistice) add({Article::Rule, x, me->votes ? int8_t(-1) : me_, -1, int16_t(me->votes ? 1 : 3)});
        if (me->lost + me->land >= 150 || view.armistice) add({Article::Money, x, me_, -1, 10, int16_t(view.armistice ? 0 : 10)});
        if (!view.armistice || (me->busy && me->sea)) add({Article::Stay, x, me_, -1, int16_t(view.armistice ? 2 : 3), int16_t(view.armistice ? 0 : 5)});         // in an armistice everybody stays where he stands without a word
        add({Article::Fleet, x, me_, -1, int16_t(me->busy && me->sea ? 1 : me->votes ? 1 : 2)});
        add({Article::Pact, x, chair >= 0 && side(chair) == me->side ? chair : me_});
    }
    if (me->captive >= 100) add({Article::Captives, -1, -1, -1, 1});
    std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.first > b.first; });
    std::vector<Article> out;
    for (auto& [v, a] : l) out.push_back(a);
    return out;
}
int Table::hopes(int p) const { int s = 0; for (auto& a : wants(p)) if (a.kind != Article::Captives) s += value(p, a); return std::min(s, 1200); }

int Table::needs(int p, std::string* why) const {
    const Party* me = party(p);
    if (!me) return 0;
    const std::string it = p == player() ? "we" : "it", its = p == player() ? "our" : "its", have = p == player() ? " have" : " has";
    auto say = [&](std::string t) { if (why) *why = big(std::move(t)); };
    if (me->fallen || me->exile) { say(me->exile ? it + " can only win here" : it + have + " no army left"); return -1000; }
    int hope = 50 + me->odds * 35 / 100 - me->lost / 12 - me->land / 15 - (me->capital ? 0 : 15) - std::min(25, me->days / 20) - (me->busy ? 10 : 0);
    hope = std::clamp(hope, 0, 95);
    // Nobody can hope for more than his share of the work; and everybody who sits there asks for a little less each time.
    int64_t side_ = 0;
    for (auto& q : view.parties) if (q.side == me->side) side_ += q.strength;
    const int share = std::clamp(int(int64_t(me->strength) * 100 / std::max<int64_t>(1, side_)), 25, 100);
    int want = hopes(p) * hope / 100 * share / 100 * (100 - 4 * std::max(0, int(round) - 1)) / 100;
    // Whoever went to war for one land and has it on paper is content with it, once the war has cost him two months.
    int claims = 0;
    bool whole = false;
    for (auto& a : wants(p)) if (a.kind == Article::Give) { if (a.land < 0 && a.to != a.by) whole = true; else if (a.to == p) claims += value(p, a); }
    if (claims && !whole && me->days >= 60) want = std::min(want, claims);
    if (me->side != side(chair) && me->odds < 0 && !must(p)) { say(it + (p == player() ? " go" : " goes") + " the way its great friend goes"); return -400; }        // the small ones who fought beside the beaten
    const int gives = std::max(0, 750 - me->firm);
    if (gives >= want) say(me->lost >= 400 ? "half of " + its + " army is lost" : !me->capital ? its + " capital has fallen" : me->land >= 200 ? "the enemy stands deep in " + its + " country" : me->lost >= 150 ? its + " army has bled" : it + (p == player() ? " are" : " is") + " tired of the war");
    else say(hope >= 70 ? it + (p == player() ? " expect" : " expects") + " to win" : it + (p == player() ? " still hope" : " still hopes") + " for more by fighting on");
    return want - gives;
}

Article Table::softer(const Article& a, bool& gone) const {
    Article s = a;
    gone = false;
    const Party* L = party(a.by);
    switch (a.kind) {
    case Article::Army: s.size = int16_t(std::max(a.size + 5, a.size * 2)), gone = L && s.size * 10 >= L->before * 6 / 10; break;
    case Article::Rule: if (const Party* q = party(a.to); a.size == 3 && q && q->votes) s.size = 1, s.to = -1; else gone = true; break;
    case Article::Money: s.size = int16_t(a.size / 2), gone = s.size < 2; break;
    case Article::Stay: s.size = int16_t(a.size - 1), gone = s.size < (view.armistice ? 2 : 1); break;
    case Article::Fleet: s.size = 1, gone = a.size <= 1; break;
    case Article::Captives: s.size = 1, gone = a.size == 1; break;
    default: gone = true;
    }
    return s;
}
std::vector<Topic> Table::topics(int x) const {
    std::vector<Topic> l;
    const Party* L = party(x);
    if (!L) return l;
    const int8_t by = int8_t(x), to = int8_t(player() >= 0 && side(player()) != L->side ? player() : chair);
    const int16_t years = view.armistice ? 0 : 5;
    const int whole = std::max(5, L->before / 10);
    auto topic = [&](const char* head, const char* none, std::vector<Article> some) { l.push_back({head, none, std::move(some)}); };
    std::vector<Article> army;
    for (int n : {whole * 6 / 10, whole * 3 / 10, whole / 10, 0}) if (army.empty() || army.back().size != n) army.push_back({Article::Army, by, -1, -1, int16_t(n)});
    topic("Army", "no limit", army);
    if (!view.armistice) topic("Government", "stays", {{Article::Rule, by, -1, -1, 1}, {Article::Rule, by, to, -1, 3}});
    if (view.armistice) topic("Foreign troops", "as they stand", {{Article::Stay, by, to, -1, 2, years}, {Article::Stay, by, to, -1, 3, years}});
    else topic("Foreign troops", "none", {{Article::Stay, by, to, -1, 1, years}, {Article::Stay, by, to, -1, 2, years}, {Article::Stay, by, to, -1, 3, years}});
    topic("Payments", "none", {{Article::Money, by, to, -1, 5, int16_t(view.armistice ? 0 : 10)}, {Article::Money, by, to, -1, 10, int16_t(view.armistice ? 0 : 10)}, {Article::Money, by, to, -1, 20, int16_t(view.armistice ? 0 : 10)}});
    if (L->ships >= 5) topic("Fleet", "keeps it", {{Article::Fleet, by, to, -1, 1}, {Article::Fleet, by, to, -1, 2}});
    topic("Allies", "keeps them", {{Article::Pact, by, to}});
    return l;
}
std::vector<int> Table::unsaid(const Draft& d) const {
    std::vector<int> l;
    if (view.armistice) return l;
    for (auto& k : view.pieces) if (k.was >= 0 && k.holder >= 0 && k.was != k.holder && side(k.holder) >= 0 && side(k.holder) != side(chair) && std::find(l.begin(), l.end(), k.was) == l.end()) {
        const Party* q = party(k.was);
        if (!(view.gone & bit(k.was)) && !(q && (q->fallen || q->exile))) continue;
        if (goes(k, d) != k.was && std::none_of(d.begin(), d.end(), [&](auto& a) { return a.kind == Article::Give && (a.land == k.land || (a.land < 0 && a.by == k.was)); })) l.push_back(k.was);
    }
    return l;
}
void Table::put(Draft& d, const Article& a) {
    if (a.kind == Article::Give && a.land >= 0) std::erase_if(d, [&](auto& x) { return (x.kind == Article::Give || x.kind == Article::Empty) && x.land == a.land; });          // whose land it is no more has no soldiers there
    if (a.kind == Article::Empty) std::erase_if(d, [&](auto& x) { return x.kind == Article::Give && x.land == a.land; });
    for (auto& x : d) if (x.same(a)) { x = a; return; }
    d.push_back(a);
}
void Table::strike(Draft& d, const Article& a) { std::erase_if(d, [&](auto& x) { return x.same(a); }); }

Answer Table::reply(int p, const Draft& d) const {
    Answer r;
    if (const Party* q = party(p); q && q->with >= 0 && party(q->with)) { r = reply(q->with, d), r.power = int8_t(p); return r; }           // two states that are one have one voice
    r.power = int8_t(p), r.terms = weigh(p, d);
    int sum = 0;
    for (auto& c : r.terms) sum += c.weight;
    std::string because;
    const int need = needs(p, &because);
    r.sum = int16_t(std::clamp(sum, -9000, 9000)), r.needs = int16_t(need);
    const std::string it = p == player() ? "we" : "it", its = p == player() ? "our" : "its";
    if (sum >= need) {
        r.says = Answer::Signs;
        if (r.terms.empty() || sum < 0) r.why = because; else for (auto& c : r.terms) if (c.weight > 0) { r.why = c.text; break; }
        return r;
    }
    // The change he asks for: enough to let him sign, and dear to nobody on the other side; what he has asked for once and not been given he does not ask for again.
    int best = 0, all = sum;
    const Party* me = party(p);
    auto dear = [&](const Article& was, const Article* now) {   // to those of the other side
        int s = 0;
        for (auto& q : view.parties) if (me && q.side != me->side) s += std::max(0, value(q.power, was) - (now ? value(q.power, *now) : 0));
        return s;
    };
    auto better = [&](int gain, int loss) { return std::min(gain, need - sum + 30) * 100 / (40 + loss); };
    auto denied = [&](const Article& a, bool strike) { return std::any_of(refused.begin(), refused.end(), [&](auto& x) { return x.power == p && x.strike == strike && x.ask == a; }); };
    for (auto& a : d) if (const int v = value(p, a); v < 0) {
        bool gone = false;
        const Article s = softer(a, gone);
        all += -v;
        if (denied(gone ? a : s, gone)) continue;
        if (const int b = better((gone ? 0 : value(p, s)) - v, dear(a, gone ? nullptr : &s)); b > best) best = b, r.ask = gone ? a : s, r.strike = gone;
    }
    for (auto& w : wants(p)) if (!find(d, w)) {
        if (w.kind == Article::Give && w.land >= 0) if (const Piece* k = piece(w.land); k && goes(*k, d) == w.to) continue;
        if (w.kind == Article::Give && w.land < 0 && std::any_of(d.begin(), d.end(), [&](auto& x) { return x.kind == Article::Give && x.by == w.by && x.land < 0; })) continue;
        const int gain = value(p, w);
        if (me && (me->firm < 600 || me->fallen) && !me->exile) continue;            // whoever is beaten defends what he has
        all += gain;
        int loss = 0;                                           // to the others, his own friends too: an ally who fears him
        for (auto& q : view.parties) if (q.power != p) loss += std::max(0, -value(q.power, w));
        if (denied(w, false)) continue;
        if (const int b = better(gain, loss / 2); b > best) best = b, r.ask = w, r.strike = false;
    }
    if (!best || all < need) {
        r.says = Answer::Refuses;
        std::string t;
        for (auto& c : r.terms) if (c.weight < 0) { t = c.text; break; }
        r.why = t.empty() ? because : t;
        return r;
    }
    r.says = Answer::Asks;
    for (auto& c : r.terms) if (c.weight <= -30) { r.why = c.text; break; }
    if (r.why.empty()) r.why = because;
    r.wish = asks(r);
    return r;
}

Draft Table::meet(int p, const Draft& mine, const Draft& asked) const {
    struct Change { Article a; bool gone; int loss; };
    std::vector<Change> l;
    for (auto& a : asked) if (const Article* b = find(mine, a); !b || !(*b == a)) l.push_back({a, false, (b ? value(p, *b) : 0) - value(p, a)});
    for (auto& a : mine) if (!find(asked, a)) l.push_back({a, true, value(p, a)});
    std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.loss < b.loss; });
    Draft d = mine;
    for (auto& c : l) { Draft n = d; if (c.gone) strike(n, c.a); else put(n, c.a); if (worth(p, n) >= needs(p)) d = std::move(n); }
    return d;
}

bool Table::must(int p) const {
    if (p == chair) return true;
    if (const Party* q = party(p); q && q->with >= 0) return false;
    const Party* c = party(chair);
    int best = -1, size = -1;
    for (auto& q : view.parties) if (c && q.side != c->side && !q.exile && !(away & bit(q.power))) if (const int s = q.before; s > size) size = s, best = q.power;        // the greatest as the war began: his small friends do not hold him up
    return p == best;
}

Draft Table::first(int p) const {
    Draft d;
    const Party* me = party(p);
    if (!me) return d;
    // What each on his side would write, by what it brings them for each point it costs the other side; his own wishes count three times.
    struct Line { Article a; int gain, cost, at; };
    std::vector<Line> l;
    for (auto& q : view.parties) if (q.side == me->side && !(away & bit(q.power))) for (auto& a : wants(q.power)) {
        if (std::any_of(l.begin(), l.end(), [&](auto& x) { return x.a == a; })) continue;
        int gain = 0, cost = 0;
        for (auto& o : view.parties) { const int v = value(o.power, a); if (o.side == me->side) gain += o.power == p ? v * 3 : v; else cost -= v; }
        if ((a.kind == Article::Stay || a.kind == Article::Fleet || a.kind == Article::Rule) && a.to >= 0 && a.to != p) continue;       // one keeps the garrisons and gets the ships, and he writes the draft
        if (gain > 0) l.push_back({a, gain, std::max(1, cost), int(l.size())});
    }
    // Whoever answers to a parliament asks about every country that was taken by force before he asks for anything else: they have no voice at this table, or a weak one.
    auto freed = [&](const Article& a) { return me->votes && a.kind == Article::Give && a.land < 0 && a.by == a.to; };
    std::stable_sort(l.begin(), l.end(), [&](auto& a, auto& b) { return freed(a.a) != freed(b.a) ? freed(a.a) : int64_t(a.gain) * b.cost > int64_t(b.gain) * a.cost; });
    std::vector<std::pair<int, int>> room;                      // what each of the others can still bear; he asks for a little more than he believes
    for (auto& q : view.parties) if (q.side != me->side) room.push_back({q.power, 60 - needs(q.power)});
    for (auto& x : l) {
        if (find(d, x.a)) continue;
        if (x.a.kind == Article::Give && x.a.land >= 0 && std::any_of(d.begin(), d.end(), [&](auto& y) { return y.kind == Article::Give && y.land == x.a.land; })) continue;
        bool fits = true;
        for (auto& [q, left] : room) fits &= -value(q, x.a) <= left;
        if (!fits) {                                            // a milder form of it?
            bool gone = false;
            Article s = x.a;
            for (int n = 0; n < 4 && !fits && !gone; ++n) { const Article was = s; s = softer(s, gone); if (s == was) gone = true; fits = !gone; for (auto& [q, left] : room) fits &= -value(q, s) <= left; }
            if (!fits || value(p, s) < 0) continue;
            x.a = s;
        }
        for (auto& [q, left] : room) left += value(q, x.a);
        put(d, x.a);
    }
    if (view.armistice) put(d, {Article::Captives, -1, -1, -1, int16_t(me->busy ? 0 : 1)}); else put(d, {Article::Captives, -1, -1, -1, 1});
    std::stable_sort(d.begin(), d.end(), [](auto& a, auto& b) { return a.kind < b.kind; });
    return d;
}

void Table::open(const Data& d, const states::States& w, View v, int chair_) {
    data = &d, words = &w, view = std::move(v), chair = int8_t(chair_), last = -1, round = 0, away = 0, state = Open;
    draft.clear(), notes.clear(), answers.clear(), refused.clear();
    for (auto& p : view.parties) { Answer a; a.power = p.power, answers.push_back(a); }
}
bool Table::lay(int by, const Draft& d) {
    if (state != Open) return false;
    ++round, last = int8_t(by), draft = d;
    bool all = true;
    for (auto& a : answers) {
        if (away & bit(a.power)) continue;
        a = reply(a.power, d);
        if (a.power == by) a.says = Answer::Signs, a.wish.clear();
        else notes.push_back({a.power, round, a.says == Answer::Signs ? "" : a.wish});
        if (must(a.power)) all &= a.says == Answer::Signs;
    }
    return all;
}
void Table::leave(int p) {
    if (away & bit(p)) return;
    const bool needed = must(p);
    away |= bit(p);
    for (auto& a : answers) if (a.power == p) a = {}, a.power = int8_t(p), a.says = Answer::Refuses;
    if (needed) state = Broken;
}
// One exchange of the chair's own: it lays down what it has, hears them, and writes in what it can bear. The one without whom there is no treaty is heard first, then the allies, the loudest of them first; a wish
// is granted if the chair can still sign and nobody who has to sign is lost by it. False: there is nothing left to say.
bool Table::step(bool& all) {
    all = false;
    if (state != Open || round >= kRounds) return false;
    Draft d = last == chair && round ? draft : first(chair);
    if (round) {
        std::vector<const Answer*> l;
        for (auto& a : answers) if (a.says == Answer::Asks && a.power != player()) l.push_back(&a);
        std::stable_sort(l.begin(), l.end(), [&](auto* a, auto* b) { return must(a->power) != must(b->power) ? must(a->power) : a->needs - a->sum > b->needs - b->sum; });
        bool moved = false;
        for (auto* a : l) {
            Draft n = d;
            grant(*a, n);
            bool lost = n == d || reply(chair, n).says != Answer::Signs;
            for (auto& o : answers) if (o.power != a->power && must(o.power) && o.power != chair) lost |= o.says == Answer::Signs && reply(o.power, n).says != Answer::Signs;
            if (lost) { refused.push_back(*a); continue; }
            d = std::move(n), moved = true;                     // several in one exchange, as long as all of them can be borne
        }
        if (!moved && l.empty() && last == chair) return false;
    }
    all = lay(chair, d);
    return true;
}
void Table::settle() {
    if (state != Open) return;
    bool all = false, now = false;
    for (int k = 0; k <= kRounds; ++k) {
        if (!step(now)) break;
        all = now;
        if (all && std::none_of(answers.begin(), answers.end(), [&](auto& a) { return a.says == Answer::Asks && !(away & bit(a.power)); })) break;
    }
    if (!all && round) { all = true; for (auto& a : answers) if (must(a.power)) all &= a.says == Answer::Signs; }
    if (all) for (auto& a : answers) if (a.says == Answer::Asks || a.says == Answer::Refuses) away |= bit(a.power);
    state = all ? Signed : Broken;
}
}  // namespace peace
