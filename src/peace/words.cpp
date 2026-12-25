// What is written on the sheet, what they say across the table, and who lives in the lands they speak of. docs/words.md
#include "peace.hpp"
#include "states/phrase.hpp"
#include <algorithm>

namespace peace {
using phrase::big;
namespace {
std::string commas(int64_t v) { std::string s = std::to_string(v); for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ","); return s; }
std::string counted(int thousand) {                             // as a staff would say it
    if (thousand < 1) return "a few hundred";
    if (thousand < 1000) return commas(int64_t(thousand < 100 ? thousand : (thousand + 5) / 10 * 10) * 1000);
    const int tenth = (thousand + 50) / 100;
    return tenth >= 200 || tenth % 10 == 0 ? std::to_string((tenth + 5) / 10) + " million" : std::to_string(tenth / 10) + "." + std::to_string(tenth % 10) + " million";
}
std::string number(int n) { static const char* const w[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten"}; return n >= 0 && n <= 10 ? w[n] : std::to_string(n); }
}  // namespace

const char* hardness(int c) { return c < 60 ? "mild" : c < 200 ? "moderate" : c < 400 ? "hard" : c < 800 ? "very hard" : "crushing"; }
std::string Table::does(int p, const std::string& rest) const { return p == player() ? "We" + phrase::ours(rest) : words->The(p) + rest; }

std::string Table::line(const Article& a) const {
    const std::string to = a.to >= 0 ? who(a.to) : "", by = a.by >= 0 ? who(a.by) : "";
    const bool ours = a.by == player() && a.by >= 0;
    const std::string years = a.years ? " for " + number(a.years) + (a.years == 1 ? " year" : " years") : "";
    switch (a.kind) {
    case Article::Give: {
        if (a.land < 0) return a.by == a.to ? (ours ? "We are a free country again" : words->The(a.by) + (words->data->powers[size_t(a.by)].id == "DZ" ? " is a free city again" : " is a free country again")) : ours ? "Our country goes to " + to : words->The(a.by) + (a.to == player() ? " comes to us" : " goes to " + to);
        const Land& l = data->lands[size_t(a.land)];
        const Piece* k = piece(a.land);
        const bool back = k && k->was == a.to && k->owner != a.to;
        return big(l.say) + (a.to == player() ? l.many ? " come" : " comes" : l.many ? back ? " return" : " go" : back ? " returns" : " goes") + (a.to == player() && back ? " back" : "") + " to " + to;
    }
    case Article::Army: return a.size ? does(a.by, " keeps an army of ") + std::to_string(a.size) + (a.size == 1 ? " division" : " divisions") : does(a.by, " keeps no army");
    case Article::Empty: return "No soldiers in " + data->lands[size_t(a.land)].say;
    case Article::Rule: return !a.size ? (ours ? "Our" : "Its own") + std::string(" government stays in ") + (ours ? "our country" : by) : a.size == 1 ? "Elections in " + (ours ? "our country" : by) + ", and a new government" : a.size == 2 ? big(of("government", a.by)) + " comes home" : does(a.to, " chooses ") + of("government", a.by);
    case Article::Money: return does(a.by, " pays ") + to + " " + std::to_string(a.size) + " % of what " + (ours ? "we earn" : "it earns") + years;
    case Article::Stay: return (a.to == player() ? "Our troops" : "Troops of " + to) + (a.size == 1 ? " stay where they stand" : a.size == 2 ? " hold the coast and the capital of " + (ours ? std::string("our country") : by) : ours ? std::string(" stay in our whole country") : " stay in all of " + by) + years;
    case Article::Fleet: return a.size == 1 ? big(of("fleet", a.by)) + " lies in harbour, disarmed" : does(a.by, " hands its fleet over to ") + to;
    case Article::Pact: return (ours ? std::string("We stay out of all alliances and attack nobody") : words->The(a.by) + " stays out of all alliances and attacks nobody")       /* Finland had none to leave */;
    case Article::Captives: return a.size ? "All prisoners of war go home" : "Prisoners of war stay where they are until there is peace";
    default: return "";
    }
}

std::string Table::asks(const Answer& r) const {
    const Article& a = r.ask;
    const int p = r.power;
    const bool self = a.by == p;
    const std::string own = p == player() ? "our" : "its", by = a.by >= 0 ? who(a.by) : "";
    auto it = [&](const std::string& rest) { return p == player() ? "We" + phrase::verb(rest) : "It" + rest; };
    switch (a.kind) {
    case Article::Give: {
        if (a.land < 0) return r.strike ? it(" will not sign away ") + by : a.by == a.to ? it(" asks that ") + by + " is free again" : it(" wants the whole of ") + by;
        const Land& l = data->lands[size_t(a.land)];
        if (r.strike) return self ? it(" wants to keep ") + l.say : it(" asks that ") + l.say + (l.many ? " stay" : " stays") + (a.by >= 0 ? " with " + by : " as it is");
        return a.to == p ? it(" wants ") + l.say : it(" asks that ") + l.say + (l.many ? " go" : " goes") + " to " + who(a.to);
    }
    case Article::Army: return r.strike ? it(" wants no limit to ") + own + " army" : self ? it(" asks for an army of ") + std::to_string(a.size) + " divisions" : it(" asks that ") + by + " keeps no more than " + std::to_string(a.size) + " divisions";
    case Article::Empty: return (r.strike ? it(" wants ") + own + " own soldiers in " : it(" asks that no soldiers stand in ")) + data->lands[size_t(a.land)].say;
    case Article::Rule: return r.strike ? it(" insists that ") + (self ? own : "the") + " government stays" : a.size == 1 ? self ? it(" would hold elections, and choose for itself") : it(" asks for elections in ") + by : it(" wants to choose the government there");
    case Article::Money: return r.strike ? it(" will pay nothing") : self ? it(" could pay ") + std::to_string(a.size) + " %" : it(" asks for ") + std::to_string(a.size) + " % of what " + by + " earns";
    case Article::Stay: return r.strike ? it(" wants no foreign troops in the country") : self ? a.size == 1 ? it(" asks that they stay where they stand") : it(" asks that part of the country stays free") : it(" wants to keep troops in ") + by;
    case Article::Fleet: return r.strike ? it(" wants to keep ") + own + " fleet" : self ? it(" will lay up ") + own + " fleet, but not hand it over" : it(" asks that ") + of("fleet", a.by) + " is laid up";
    case Article::Pact: return r.strike ? it(" will not leave ") + own + " friends" : it(" asks that ") + by + " stays out of all alliances";
    case Article::Captives: return it(" asks that the prisoners go home");
    default: return "";
    }
}

// One short line for each: with what would he sign. While a player moves an article it changes at once.
std::string Table::signsIf(const Answer& a) const {
    const std::string name = a.power == player() ? "We" : words->The(a.power);
    auto low = [](std::string t) { if (t.starts_with("It ") || t.starts_with("We ")) return t.substr(3); return t; };
    if (a.says == Answer::Signs) return a.power == player() ? "We would sign this" : "It signs";
    if (a.says == Answer::Refuses) return a.power == player() ? "We would rather fight on" : "It would rather fight on";
    if (a.says != Answer::Asks) return "";
    const Article& w = a.ask;
    const std::string l = w.kind == Article::Give && w.land >= 0 ? data->lands[size_t(w.land)].say : "";
    if (!l.empty() && a.strike) return (a.power == player() ? "We sign if " : "It signs if ") + (w.by == a.power ? a.power == player() ? "we keep " + l : "it keeps " + l : l + (data->lands[size_t(w.land)].many ? " stay" : " stays") + (w.by >= 0 ? " with " + who(w.by) : ""));
    if (!l.empty() && w.to == a.power) return (a.power == player() ? "We sign if we get " : "It signs if it gets ") + l;
    return big(low(a.wish));
}

std::string Table::most(int p) const {
    const auto l = wants(p);
    const Party* me = party(p);
    if (!me) return "";
    if (me->fallen || me->exile || needs(p) < -100) {           // whoever is beaten wants to keep what is dearest to him
        if (me->exile) return "Wants its country back";
        for (auto& k : view.pieces) if (k.owner == p && k.seat && k.holder != p) return p == player() ? "We want the enemy out of our country" : "Wants the enemy out of its country";
        return p == player() ? "We want to stay a free country" : "Wants to stay a free country";
    }
    if (l.empty()) return p == player() ? "We want peace, and nothing of anybody" : "Wants peace, and nothing of anybody";
    const Article& a = l[0];
    std::string t;
    switch (a.kind) {
    case Article::Give: t = a.land < 0 ? a.by == a.to ? a.by == p ? "its country back" : words->the(a.by) + " to be free" : "all of " + who(a.by) : data->lands[size_t(a.land)].say; break;
    case Article::Army: t = "an end to " + of("army", a.by); break;
    case Article::Empty: t = "no soldiers in " + data->lands[size_t(a.land)].say; break;
    case Article::Rule: t = "another government in " + in(a.by); break;
    case Article::Money: t = "to be paid for the war"; break;
    case Article::Stay: t = "its troops in " + in(a.by); break;
    case Article::Fleet: t = of("fleet", a.by) + " out of the war"; break;
    case Article::Pact: t = who(a.by) + " to leave its allies"; break;
    default: t = "its prisoners home"; break;
    }
    if (p == player()) { if (t.starts_with("its ")) t = "our " + t.substr(4); return "We want " + t; }
    return "Wants " + t;
}
// What it will not bear: the one thing that by itself costs it more than it can sign for, else the dearest.
std::string Table::never(int p) const {
    const Party* me = party(p);
    if (!me || me->fallen) return "";
    int worst = 0;
    std::string t;
    for (auto& k : view.pieces) {
        if (k.owner == p && !view.armistice) { if (const int v = -own(p, k); v < worst && !k.seat && data->lands[size_t(k.land)].of != p) worst = v, t = "to lose " + data->lands[size_t(k.land)].say; }
        else if (!view.armistice) for (auto& q : view.parties) if (q.side == me->side && q.power != p && me->fears[q.power] >= 150 && !(me->word.has(q.power)) && k.owner >= 0 && side(k.owner) != me->side && k.owner != p) for (auto& w : view.wants) if (w.by == q.power && w.land == k.land) if (const int v = value(p, {Article::Give, k.owner, q.power, k.land}); v < worst) worst = v, t = who(q.power) + " in " + data->lands[size_t(k.land)].say;
    }
    if (me->firm < 700 && me->odds < 60) for (auto& q : view.parties) if (q.side != me->side) for (const Article& a : {Article{Article::Rule, int8_t(p), q.power, -1, 3}, Article{Article::Rule, int8_t(p), -1, -1, 1}, Article{Article::Fleet, int8_t(p), q.power, -1, 2}}) if (const int v = value(p, a); v < worst - 20) worst = v, t = a.kind == Article::Fleet ? "to hand over its fleet" : a.size == 1 ? "a new government" : "a government chosen by " + who(q.power);
    if (t.empty()) return "";
    if (p == player()) for (size_t i; (i = t.find(" its ")) != std::string::npos;) t.replace(i, 5, " our ");
    return (p == player() ? "We will not bear " : "Will not bear ") + t;
}

std::string Table::holds(int p) const {
    std::vector<std::string> has;
    int own_ = 0, lost = 0;
    for (auto& k : view.pieces) { if (k.owner == p) ++own_, lost += k.holder != p; if (k.holder == p && k.owner != p) has.push_back(data->lands[size_t(k.land)].say); }
    const Party* me = party(p);
    if (me && me->exile) return "Its government sits abroad.";
    std::string t;
    if (has.empty()) t = lost && lost == own_ ? "Holds nothing any more." : me && me->land >= 20 ? "The other side stands on " + std::to_string(me->land / 10) + " % of its land." : "Holds its own land.";
    else { const size_t n = has.size(); if (n > 3) has.resize(3), has.push_back("more"); t = "Holds " + phrase::listed(has) + "."; }
    return t;
}
std::string Table::threatens(int p) const {
    const Party* me = party(p);
    if (!me) return "";
    if (me->fallen || me->exile) return me->ships >= 5 ? "It has no army left, but its ships are at sea." : "It has no army left.";
    std::string t = std::to_string(std::max(1, me->strength / 10)) + " divisions within a month";
    if (me->odds >= 150) t += ", three times what stands against them"; else if (me->odds >= 60) t += ", more than stand against them"; else if (me->odds <= -60) t += ", fewer than stand against them";
    return t + ".";
}
std::string Table::tired(int p) const {
    const Party* me = party(p);
    if (!me) return "";
    std::vector<std::string> l;
    if (me->lost >= 30) l.push_back(std::to_string(me->lost / 10) + " % of its army lost");
    if (!me->capital) l.push_back("the capital gone");
    if (me->days >= 60) l.push_back(std::to_string(me->days / 30) + " months of war");
    if (me->busy && me->rival >= 0) l.push_back("still at war with " + who(me->rival));
    return l.empty() ? "" : big(phrase::listed(l)) + ".";
}

std::string Table::people(const Piece& k) const { const Land& l = data->lands[size_t(k.land)]; return big(counted(l.people)) + " people. " + l.who + "."; }
// Who does not sign, and what that is: beside the red button.
std::string Table::without() const {
    std::vector<std::string> ours, theirs;
    for (auto& a : answers) if (away.has(a.power) || a.says == Answer::Asks || a.says == Answer::Refuses) if (a.power != player() && !must(a.power)) (side(a.power) == side(chair) ? ours : theirs).push_back(words->the(a.power));
    std::string s;
    if (!theirs.empty()) s = "Signed without " + phrase::listed(theirs) + ", which " + (theirs.size() > 1 ? "stay" : "stays") + " at war.";
    if (!ours.empty()) s += (s.empty() ? "" : " ") + big(phrase::listed(ours)) + (ours.size() > 1 ? " do not sign and fight on." : " does not sign and fights on.");
    return s;
}
// What it means for a country who governs it from then on: from the kind of state it is (regimes.tsv).
std::string Table::rules(int p, const Draft& d) const {
    const Regime* r = nullptr;
    for (auto& x : data->regimes) if (x.power == p && words->holds(x.needs)) { r = &x; break; }
    const Article* a = nullptr;
    for (auto& x : d) if (x.kind == Article::Rule && x.by == p && x.size) a = &x;
    if (!a) return r && words->replaced(p) < 0 ? r->stays : "";
    if (a->size == 1) return "Those who live there choose a government that answers to a parliament. Troops of the victors see to it that the vote is free, and then go home.";
    if (a->size == 3) return (a->to == player() ? "We name" : words->The(a->to) + " names") + std::string(" a government. It signs what is laid before it, and lasts as long as foreign troops guard it.");
    return "";
}
std::string Table::means(const Piece& k, int to) const {
    const Land& l = data->lands[size_t(k.land)];
    const Party* t = party(to);
    const std::string name = who(to);
    std::string s;
    const int part = l.part(to), theirs = int(int64_t(l.people) * part / 100), rest = l.people - theirs;
    if (l.of >= 0 && l.of != to && to != k.was && part < 50) s = "One foreign rule takes the place of another, and nobody has asked them.";
    else if (to == k.owner) s = "Nothing changes for them.";
    else if (part >= 90) s = "For nearly all of them it is the state whose language they speak.";
    else if (part >= 50) s = "Most would live in the state whose language they speak; some " + counted(rest) + " others would be a minority there.";
    else if (part >= 15) s = "Some " + counted(theirs) + " are of " + (to == player() ? "our" : "its") + " people; " + counted(rest) + " would come under a state that is not theirs.";
    else s = big(counted(l.people)) + " people would come under a state that is not theirs.";
    if (t && t->hunts && l.jews && k.owner != to) s += " " + big(counted(l.jews)) + " of them are Jews, and " + (to == player() ? "our state robs" : name + " robs") + " them of their rights.";
    return s;
}
}  // namespace peace
