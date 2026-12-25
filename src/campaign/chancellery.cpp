#include "chancellery.hpp"
#include "nation/build.hpp"
#include "nation/speech.hpp"
#include "states/phrase.hpp"
#include "calendar.hpp"
#include "map/world.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <utility>

namespace campaign {
namespace {
using states::States;
constexpr int kLater = 90;                                      // days "not yet" puts an act off. Ours: a season
std::string thousands(int64_t v) { std::string s = std::to_string(v); for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ","); return s; }
using phrase::listed;
std::string upper(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32); return s; }
std::string low(std::string s) { if (s.starts_with("The ") || s.starts_with("Bases ")) s[0] = char(s[0] + 32); return s; }
std::string on(int day) { const std::string s = calendar::words(day); return s.substr(0, s.rfind(' ')); }        // "3 September": the year stands on the paper

struct Desk {
    const Campaign& c;
    const states::Data& d;
    const States& s;
    int me;
    states::View v;
    int16_t claims(int question) const { return d.questions[size_t(question)].claimant >= 0 ? int16_t(d.questions[size_t(question)].claimant) : int16_t(me); }

    // Whoever does more than protest, and whose land it is, by our embassies: the most dangerous first, never more than three, and one paragraph: the sheet has to fit a small screen.
    // Those who do the same for the same reasons are told together, and no reason twice. fought: the war with him whose land it is has been told already.
    std::string missions(int question, bool now, std::vector<int>& who, bool fought = false) const {
        struct Line { int weight, power; States::Report r; };
        std::vector<Line> l;
        std::vector<std::string> words;
        const int target = d.questions[size_t(question)].target;
        for (int p = 0; p < int(d.powers.size()); ++p) if (p != me && c.cabinets.nation[size_t(p)] && !v.side[p].beaten) {
            States::Report r = now ? s.report(p, question) : s.forecast(p, question);
            if (d.far(p) && (r.stand < 4 || r.does.find("protest") != std::string::npos) && !(target >= 0 && d.far(target))) continue;      // a protest from across an ocean is no news here, and takes no neighbour's place
            if (r.stand == 1 && p != target) words.push_back(the(p));
            if (r.stand < 2 && p != target) continue;
            l.push_back({r.stand * 1000 + (p == target ? 500 : 0) + d.powers[size_t(p)].weight, p, std::move(r)});
        }
        std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.weight > b.weight; });
        if (l.size() > 3) l.resize(3);
        if (words.size() > 3) words.resize(3), words.back() = "others";
        for (auto& x : l) who.push_back(x.power);
        if (fought) std::erase_if(l, [&](auto& x) { return x.power == target; });
        std::string t;
        std::vector<std::string> told;                          // reasons
        for (size_t i = 0; i < l.size(); ++i) {
            if (l[i].power < 0) continue;
            std::vector<std::string> names = {the(l[i].power)}, why;
            for (size_t k = i + 1; k < l.size(); ++k) if (l[k].r.does == l[i].r.does && l[k].r.why == l[i].r.why) names.push_back(the(l[k].power)), l[k].power = -1;
            for (auto& w : l[i].r.why) if (std::find(told.begin(), told.end(), w) == told.end()) why.push_back(w), told.push_back(w);
            const bool many = names.size() > 1, no = l[i].r.does.find(" not ") != std::string::npos || l[i].r.does.find(" may ") != std::string::npos;       // "will not fight because" says the opposite
            const std::string says = listed(names) + (many ? phrase::plural(l[i].r.does) : l[i].r.does);
            if (many) for (auto& w : why) w = phrase::theirs(w);
            const std::string reasons = phrase::reasons(why);
            t += t.empty() ? "Our embassies report that " + says + (reasons.empty() ? "" : (no ? ": " : ", because ") + reasons) + "." : " " + upper(says) + (reasons.empty() ? "" : ": " + reasons) + ".";
        }
        const bool one = words.size() == 1;
        if (!words.empty()) t += (t.empty() ? "" : " ") + (t.empty() ? "Our embassies expect protests from " + listed(words) + ", and nothing more" : upper(listed(words)) + (now ? one ? " only protests" : " only protest" : " will only protest")) + ".";
        return t.empty() ? "Our embassies expect protests and nothing more." : t;
    }
    const Country* books() const { return c.books(c.player); }
    // What we have, by the one count there is (tally.cpp); and what they could have, as our own staff reckons it: in the strength of full divisions, thirty days after an order.
    std::string army(const std::vector<int>& who) const {
        std::vector<std::string> l;
        for (int p : who) if (l.size() < 3 && !v.side[p].beaten && v.side[p].day30 >= 10) if (const int n = c.reckons(c.player, c.cabinets.nation[size_t(p)]); n > 0) l.push_back(the(p) + (n >= 12 ? " about " : " ") + std::to_string(n));        // of others a staff knows it roughly
        l.insert(l.begin(), "we could have the strength of " + std::to_string(v.side[me].day30 / 10) + " full divisions in the field");
        const std::string all = " Within thirty days " + listed(l) + ".";
        const Tally us = c.tally(c.player);
        const int today = us.divisions - us.coming - us.asleep;
        const std::string have = "We have " + us.words() + (us.percent() >= 96 ? ", nearly all at full strength" : ", with " + std::to_string(us.percent()) + " % of the men they should have"),
            wait = today == us.divisions ? "" : (today ? " " + std::to_string(today) + " of the divisions can march today, the others wait for their reservists." : std::string(" None of the divisions can march before its reservists have come."));
        if (!books()) return have + ", " + thousands(us.men / 1000 * 1000) + " men in all." + wait + all;       // no economy is kept for this state
        const nation::Economy& e = books()->economy;
        const auto now = e.now();
        int64_t shells = 0;
        for (int64_t k : now.shellStock) shells += k;
        std::string t = have + ", and " + thousands(shells / 1000000 * 1000) + " tonnes of shells"
            + (us.raising ? "; " + std::to_string(us.raising) + (us.raising == 1 ? " more division is" : " more divisions are") + " being raised" : "") + "." + wait + (now.led && now.led < 950 ? " We are short of officers: there are " + std::to_string(now.led / 10) + " for every hundred the army needs." : "");
        return t + all;
    }
    // Men who have not been called yet, up to this wave: they come out of the works and from the farms.
    int64_t callable(int upTo) const {
        int64_t men = 0;
        for (auto& u : c.units) if (u.nation == c.player && !u.gone_() && u.ready >= Campaign::kNever && u.wave >= 0 && u.wave <= upTo) men += std::max(0, u.start - u.men);
        for (size_t i = 0; i < c.growth.size(); ++i) if (auto& g = c.growth[i]; g.unit.nation == c.player && g.wave >= 0 && g.wave <= upTo && (i >= c.grown.size() || c.grown[i] == -1)) men += g.unit.start;       // divisions that are only a list in peace
        return men;
    }
    std::string trust(const std::string& event) const {         // who thinks worse of us for it
        std::vector<std::string> l;
        for (auto& k : d.shifts) if (k.event == event && k.about == me && k.alarm > 0 && k.power >= 0 && k.power != me) l.push_back(the(k.power));
        return l.empty() ? "" : " It will cost us the trust of " + listed(l) + ".";
    }
    std::string the(int p) const { const std::string& n = d.powers[size_t(p)].name; return n.starts_with("United ") || n.starts_with("Soviet ") || n == "Netherlands" ? "the " + n : n; }
    using Signs = std::vector<Memo::Sign>;
    std::string name(int p) const { return d.powers[size_t(p)].name; }
    // Who thinks better or worse of us for a deed, and by how much: data/states/shifts.tsv, as signs.
    void judged(const std::string& event, Signs& out) const {
        int all = 0;
        for (auto& s : d.shifts) if (s.event == event && (s.about < 0 || s.about == me) && s.alarm && s.power != me) {
            if (s.power < 0) { all = s.alarm; continue; }
            if (v.side[s.power].beaten) continue;
            out.push_back({(s.alarm > 0 ? "-" : "+") + std::to_string(std::abs(s.alarm)), name(s.power), upper(the(s.power)) + (s.alarm > 0 ? " trusts us less for it." : " trusts us more for it."), s.alarm < 0});
        }
        if (all) out.push_back({std::string("Everybody else ") + (all > 0 ? "-" : "+") + std::to_string(std::abs(all)), "", all > 0 ? "All other governments trust us less for it." : "All other governments trust us more for it.", all < 0});
    }
    // War with him: he, and whoever our embassies expect at his side, or at ours when it is somebody else that he has attacked.
    void war(int him, Signs& out) const {
        out.push_back({"at war with us", name(him), upper(the(him)) + " is our enemy from that day on.", false});
        int n = 0;
        for (int p : s.wouldFight(me, him)) if (p != me && p != him && n++ < 4) out.push_back({"stands by it", name(p), "Our embassies expect " + the(p) + " to go to war with us for it.", false});
    }
    void men(int64_t many, Signs& out) const {
        if (many > 1000) out.push_back({"-" + thousands(many / 1000 * 1000) + " men at work", "", thousands(many / 1000 * 1000) + " men leave their work, most of them within two weeks.", false});
    }
    // The books reckon in millions of Reichsmark; he reads his own money: "34 million pesetas".
    // Of "mast 1.40 51.99 Bawdsey": what it is, and where.
    static std::pair<std::string, std::string> landmark(const std::string& key) {
        const std::string sign = key.substr(0, key.find(' '));
        size_t at = 0;
        for (int k = 0; k < 3; ++k) at = key.find(' ', at) + 1;
        return {sign == "mast" ? "masts" : sign == "factory" ? "a works" : sign == "anchor" ? "a harbour" : sign == "train" ? "a railway" : sign, key.substr(at)};
    }
    std::string programme(const std::string& id) const { const int p = c.lab ? c.lab.data->programme(id) : -1; return p < 0 ? id : c.lab.data->programmes[size_t(p)].name; }
    // Of "4.36 49.13 Mourmelon = 1st Armoured Division = French armoured division": where, and its name.
    static std::pair<std::string, std::string> founds(const std::string& key) {
        const size_t is = key.find(" = "), then = key.find(" = ", is + 3);
        size_t at = 0;
        for (int k = 0; k < 2; ++k) at = key.find(' ', at) + 1;
        return {key.substr(at, is - at), key.substr(is + 3, then - is - 3)};
    }
    std::string coin(int millions) const {
        const nation::Names& n = books()->files->data->names;
        const double v = std::abs(millions) * (n.german ? 1.0 : n.rate);
        if (v < 0.95) return thousands(std::max(1, int(v * 100 + 0.5)) * 10) + ",000 " + (n.german ? "Reichsmark" : n.money);        // "80,000 pounds"
        const int whole = v >= 20 ? int(v / 5 + 0.5) * 5 : std::max(1, int(v + 0.5));
        return thousands(whole) + " million " + (n.german ? "Reichsmark" : n.money);
    }
    // What an answer does, in the words of his staffs: the paper names whatever the program reckons with.
    std::string does(const std::vector<states::Effect>& effects) const {
        using E = states::Effect;
        std::string t;
        auto time = [](const E& e) { return e.quarters < 0 ? " for " + std::to_string(-e.quarters) + " days" : e.quarters == 4 ? std::string(" for a year") : e.quarters == 8 ? " for two years" : e.quarters == 12 ? " for three years" : e.quarters ? " for " + std::to_string(e.quarters * 3) + " months" : ""; };
        auto more = [](int n) { return std::to_string(std::abs(n)) + (n > 0 ? " % more" : " % less"); };
        const bool tap = std::any_of(effects.begin(), effects.end(), [](auto& e) { return e.kind == E::Dial && e.key == "route.oil_america"; });
        for (auto& e : effects) {
        if (tap && e.kind == E::Dial && e.key.ends_with("_america") && e.key != "route.oil_america") continue;        // four pipes and one word
        if (e.books() && !books()) continue;                    // it waits for the books of this country, and does nothing until then
        if (e.kind == E::Dial && books()->economy.dial(e.key[0] == '=' ? e.key.substr(1) : e.key).first < 0) continue;      // books of another start, without that trade
        const size_t before = t.size();
        switch (e.kind) {
        case E::Wait: t += " The question comes back in " + std::to_string(e.value) + " days."; break;
        case E::Instead: t += " We do this instead of the other."; break;
        case E::Pace: t += " " + (e.a == me ? std::string("We raise our") : upper(the(e.a)) + " raises its") + " new divisions " + std::to_string(std::abs(e.value)) + " % " + (e.value > 0 ? "faster" : "more slowly") + time(e) + "."; break;
        case E::Word: t += " We are bound more firmly to " + the(e.a) + ", and everybody will know it."; break;
        case E::Press: t += " " + upper(the(e.a)) + " will stand alone when demands are made on it."; break;
        case E::Alarm: t += " " + (e.a < 0 ? "Every government" : upper(the(e.a))) + (e.value > 0 ? " trusts us less" : " trusts us more") + (std::abs(e.value) >= 10 ? ", and by a great deal." : "."); break;
        case E::Guard: t += e.value > 0 ? " We are more on our guard against " + (e.a < 0 ? "everybody" : the(e.a)) + "." : " We are less on our guard against " + (e.a < 0 ? "others" : the(e.a)) + "."; break;
        case E::Drill: t += e.value > 0 ? " Every division is better trained" + std::string(e.value >= 60 ? ", and clearly so." : ".") : std::string(" The divisions learn less for a time."); break;
        case E::Staff: t += e.value < 100 ? " Orders reach the troops " + std::to_string(100 - e.value) + " % faster." : " Orders take " + std::to_string(e.value - 100) + " % longer to reach the troops."; break;
        case E::Works: t += " Field works stand along the border with " + the(e.a) + (e.value >= 700 ? ", wire, mines and concrete." : ", trenches and wire."); break;
        case E::Send: t += " " + std::to_string(e.value) + " more divisions are meant for " + the(e.a) + "."; break;
        case E::Stake: { const auto& q = d.questions[size_t(e.a)]; const std::string about = d.attack(e.a) ? "an attack on " + the(q.target) : low(q.title); t += e.value > 0 ? " Our government will go further over " + about + "." : " Our government will do less over " + about + "."; break; }
        case E::Rest: { const auto& a = d.acts[size_t(e.a)]; t += a.what == states::Row::Claim ? " Our government raises no claim any more: " + low(d.questions[size_t(a.about[0])].title) + "." : " Our government will not come to this by itself any more: " + a.text + "."; break; }
        case E::Urge: {
            const auto& a = d.acts[size_t(e.a)];
            if (a.power != me || (!a.lead && !a.desk && !a.own && a.what == states::Row::Mark)) t += (e.value > 0 ? " It makes this more likely: " : " It makes this less likely: ") + low(a.text) + ".";       // nobody's to decide
            else t += std::string(" Our government will come back ") + (e.value > 0 ? "sooner" : "later, if at all,") + " with this: " + (a.what == states::Row::Claim ? low(d.questions[size_t(a.about[0])].title) : a.text) + ".";
            break;
        }
        case E::Favour: t += " " + (e.a < 0 ? "Everybody" : upper(the(e.a))) + " will remember that we have " + e.key + ". It counts whenever we ask it for something."; break;
        case E::Drop: t += " We drop our claim: " + low(d.questions[size_t(e.a)].title) + "."; break;
        case E::Firm: t += " " + upper(the(e.a)) + (e.value > 0 ? " will stand firmer in a crisis." : " will stand less firm in a crisis."); break;
        case E::Pledge: t += " " + upper(the(e.a)) + " gives us its word" + (e.against >= 0 ? " against " + the(e.against) : "") + "."; break;
        case E::Renounce: t += " We take back what we promised " + the(e.a) + ", and everybody will see it."; break;
        case E::War: t += " We are at war with " + the(e.a) + "."; break;
        case E::Anew: t += " Others judge our word anew: what the old government broke no longer counts."; break;
        case E::Within: {
            const int n = std::abs(e.value);
            const bool up = e.value > 0;
            const std::string many = thousands(n);
            t += e.key == "loyal" ? std::string(up ? " If officers rise, more garrisons will hesitate, and more will stay with us." : " If officers rise, fewer garrisons will stay with us.")
               : e.key == "men" ? up ? " Some " + many + " more men are under arms." : " Some " + many + " men go home."
               : e.key == "guns" ? " " + std::to_string(n) + (up ? " more guns for our troops." : " guns fewer for our troops.")
               : e.key == "gold" ? up ? " " + std::to_string(n) + " tonnes of gold more in the treasury." : " It takes " + std::to_string(n) + " tonnes of gold that could have bought arms."
               : e.key == "theirs" ? up ? " Some " + many + " more men go to the others." : " Some " + many + " men fewer go to the others."
               : e.key == "militia" ? up ? std::string(" Where fighting comes near a town, more of its people take a rifle for us.") : " Where fighting comes near a town, fewer of its people take a rifle for us."
               : e.key == "hours" ? up ? " Orders take " + std::to_string(n) + " hours longer, for there are more who have to agree." : " Orders reach the troops " + std::to_string(n) + " hours sooner."
               : up ? std::string(" Our troops fight as one army, and better.") : " Our troops fight worse for a time.";
            break;
        }
        case E::Goods: {                                        // several shipments of one thing are said once
            static const std::pair<const char*, const char*> names[] = {{"grain", "wheat and maize"}, {"petrol", "petrol"}, {"diesel", "diesel"}, {"avgas", "aviation spirit"}, {"fueloil", "fuel oil"}, {"coal", "coal"}, {"ore", "iron ore"}, {"steel", "steel"}, {"copper", "copper"}, {"rubber", "rubber"}, {"aluminium", "aluminium"}};
            int all = 0, last = 0, ships = 0;
            bool first = true;
            for (auto& o : effects) if (o.kind == E::Goods && o.key == e.key && (o.value > 0) == (e.value > 0)) first &= &o >= &e, all += o.value, ++ships, last = std::max(last, E::days(o.in));
            if (!first) continue;
            std::string name = e.key;
            for (auto& [id, word] : names) if (e.key == id) name = word;
            t += (all > 0 ? " " : " We deliver ") + thousands(std::abs(all) * 1000) + " tonnes of " + name + (all > 0 ? ships > 1 ? " come, the last of it in " + std::to_string(last) + " days." : last ? " come in " + std::to_string(last) + " days." : " come at once." : last ? ", the last of it in " + std::to_string(last) + " days." : " at once.");
            continue;
        }
        case E::Gold: t += std::string(e.value > 0 ? " We gain " : " It costs ") + coin(e.value) + " in gold and foreign currency."; break;
        case E::Troops: { size_t at = 0; for (int k = 0; k < 2; ++k) at = e.key.find(' ', at) + 1; t += " " + std::to_string(e.value) + (e.value > 1 ? " divisions go to " : " division goes to ") + e.key.substr(at) + " and" + (e.value > 1 ? " have their" : " has its") + " garrison there."; break; }
        case E::Dig: { size_t at = 0; for (int k = 0; k < 3; ++k) at = e.key.find(' ', at) + 1; t += std::string(e.value >= 700 ? " Wire, mines and concrete" : e.value >= 400 ? " Trenches, wire and small works of concrete" : " Trenches and wire") + " go up around " + e.key.substr(at) + ". They stay there."; break; }
        case E::Raise: { const auto [place, name] = founds(e.key); t += " " + name + " is raised at " + place + "."; break; }
        case E::Landmark: { const auto [what, where] = landmark(e.key); t += " " + upper(what) + (what.ends_with('s') && !what.ends_with("works") ? " stand" : " stands") + " at " + where + "."; break; }
        case E::Study: t += " " + programme(e.key) + ": " + std::to_string(std::abs(e.value) / 10) + " % " + (e.value > 0 ? "less" : "more") + " work is left for our laboratories."; break;
        case E::Afield:
            t += e.key == "strikes" ? " Overseas we attack with " + std::to_string(e.value) + " % of what we could" + time(e) + "."
               : e.key == "called" ? " We call up " + std::to_string(e.value) + " % of the men we would for the war overseas" + time(e) + "."
               : e.key == "halt" ? " Our armies overseas stop where they stand and attack nowhere" + time(e) + "."
               : " There is oil in store for " + std::to_string(std::abs(e.value)) + (e.value > 0 ? " days more." : " days less.");
            break;
        case E::Strength: t += " Our divisions keep " + std::to_string(e.value) + " % of their men with the colours."; break;
        case E::Again: case E::kKinds: break;
        case E::Will: t += e.value > 0 ? " The country will be more resolute in a crisis." : " The country will be less resolute in a crisis."; break;
        case E::Offer: if (d.acts[size_t(d.offers[size_t(e.a)].row)].power == me) { t += (e.value > 0 ? " Our government leans more towards this: " : " Our government leans less towards this: ") + low(d.offers[size_t(e.a)].text.substr(0, d.offers[size_t(e.a)].text.find(", which"))) + "."; break; } t += e.value > 0 ? " Moscow will be more inclined to choose us." : " Moscow will be less inclined to choose us."; break;
        case E::Done: t += " " + d.acts[size_t(e.a)].text + "."; break;
        case E::Call: t += e.value >= 3 ? " The whole army is mobilised." : e.value == 2 ? " Some of the reservists are called up." : " The border is manned."; break;
        case E::Dial: {
            static const std::pair<const char*, const char*> names[] = {{"floor.tanks", "Tank factories"}, {"floor.planes", "Aircraft factories"}, {"floor.guns", "Gun factories"}, {"floor.ammo", "Shell factories"}, {"floor.trucks", "Lorry factories"}, {"floor.ships", "Shipyards"},
                {"steel.tanks", "Steel for tanks"}, {"steel.planes", "Metal for aircraft"}, {"steel.ammo", "Steel for shells"}, {"steel.guns", "Steel for guns"}, {"invest.floor", "New factories"}, {"abroad.arms", "Weapons from abroad"}, {"comb", "Workers moved to arms factories"}, {"protect", "Skilled workers kept out of the army"}, {"spares", "Engines and spare parts"}, {"callup.army", "Recruits for the army"}, {"mix.leo45", "Modern bombers"}, {"mix.ms406", "Modern fighters"}, {"mix.b210", "Bloch 210 bombers"}, {"freeexport", "Exports sold for foreign currency"}, {"steel.civil", "Steel for civilian goods"},
                {"steel.building", "Steel for building"}, {"steel.ships", "Steel for ships"}, {"steel.export", "Steel for exports"}, {"floor.trucks", "Lorry factories"}, {"invest.synthetic", "Plants that make petrol from coal"}, {"invest.oremines", "New ore mines"}, {"invest.steelworks", "New steelworks"}, {"invest.powder", "New powder works"},
                {"abroad.food", "Food bought abroad"}, {"abroad.ore", "Ore bought abroad"}, {"abroad.metals", "Metals bought abroad"}, {"abroad.oil", "Oil bought abroad"}, {"abroad.fibres", "Cotton and wool bought abroad"}, {"release", "Stocks held back"}, {"plan.most", "New divisions in a year"},
                {"mix.uboat", "Submarines"}, {"mix.destroyer", "Large ships"}, {"mix.bf109", "Fighters"}, {"mix.he111", "Medium bombers"}, {"mix.do17", "Light bombers"}, {"mix.ju87", "Dive bombers"}, {"mix.pz3h", "Tanks with the short gun"}, {"mix.pz3l", "Tanks with the long gun"}, {"mix.pz4", "Panzer IV"},
                {"route.germany_grain", "Grain for Germany"}, {"route.germany_oil", "Oil for Germany"}, {"route.germany_petrol", "Petrol for Germany"}, {"route.spain_tanks", "Tanks for Spain"}, {"route.spain_fighters", "Fighters for Spain"}, {"route.spain_bombers", "Bombers for Spain"}, {"route.spain_guns", "Guns for Spain"}, {"route.spain_lorries", "Lorries for Spain"},
                {"route.china_fighters", "Fighters for China"}, {"route.china_bombers", "Bombers for China"}, {"route.coal_britain", "Coal from Britain"}, {"route.coal_ruhr_rail", "Coal from the Ruhr"}, {"route.coal_ruhr", "Coke from the Ruhr"}, {"route.curtiss", "Fighters from America"}, {"route.martin", "Bombers from America"}, {"route.fueloil", "Fuel oil from abroad"}, {"route.aircraft_out", "Aircraft sold abroad"},
                {"route.oil_america", "Oil and petrol from America"}, {"route.avgas_america", "Aviation spirit from America"}, {"route.gasoil_america", "Diesel from America"}, {"route.fueloil_america", "Fuel oil from America"}, {"route.grain_plate", "Wheat from the River Plate"}, {"route.ore_britain", "Ore sold to Britain"}, {"route.ore_germany", "Ore sold to Germany"},
                {"route.rubber", "Rubber from abroad"}, {"rail.food", "Wagons for food"}, {"rail.coal", "Wagons for coal"}, {"rail.industry", "Wagons for the factories"}, {"rail.army", "Wagons for the army"}, {"fuel.petrol.civil", "Petrol for farms and towns"}, {"fuel.petrol.army", "Petrol for the army"}, {"route.trucks_in", "Lorries from abroad"}, {"freeexport", "Exports sold for foreign currency"}, {"route.hudsons", "Aircraft bought in America"}, {"floor.rail", "Railway works"},
                {"route.scrap", "Scrap iron from abroad"}, {"route.petrol", "Petrol from abroad"}, {"route.trucks_out", "Lorries for farms and trade"}, {"route.china_bombers", "Bombers for China"}, {"mix.hurricane", "Fighters"}, {"mix.wellington", "Bombers"}, {"mix.sousmarin", "Submarines"}, {"mix.sommergibile", "Submarines"}, {"mix.c200", "Modern fighters"}, {"mix.l3", "Tankettes"}, {"mix.trainer", "Training aircraft"}, {"abroad.rest", "Other goods bought abroad"}, {"abroad.food", "Food bought abroad"}};
            const std::string key = e.key.substr(e.key[0] == '=');
            std::string name = key;
            for (auto& [id, word] : names) if (key == id) name = word;
            if (key == "week") { t += " The working week is " + std::to_string(e.value) + " hours" + time(e) + "."; break; }
            if (key == "money") { t += " Our currency keeps " + (e.value >= 1000 ? std::string("its value in gold") : std::to_string(e.value / 10) + " % of its value in gold") + time(e) + "."; break; }
            if (key == "plan.most") { t += e.value ? " No more than " + std::to_string(e.value) + " new divisions a year" + time(e) + "." : " No new divisions" + time(e) + "."; break; }
            t += " " + name + ": " + (e.key[0] == '=' ? "factories of their own" : e.value <= 0 ? std::string("none") : more(e.value - 100)) + time(e) + ".";
        }
        }
        if (e.in && t.size() > before) t += " This begins in " + (e.in < 0 ? std::to_string(-e.in) + " days." : std::to_string(e.in * 3) + " months.");
        }
        return t;
    }
    // The same as short as it goes, for an answer on a paper; what has no short form stays a sentence of its price.
    Memo::Answer answer(const std::string& word, std::string price, const std::vector<states::Effect>& effects) const {
        using E = states::Effect;
        Memo::Answer a{word, "", {}};
        auto points = [](int n) { return std::string(n > 0 ? "+" : "-") + std::to_string(std::abs(n)); };
        const bool tap = std::any_of(effects.begin(), effects.end(), [](auto& e) { return e.kind == E::Dial && e.key == "route.oil_america"; });
        auto time = [](const E& e) { return e.quarters < 0 ? std::to_string(-e.quarters) + " days" : e.quarters == 4 ? std::string("a year") : e.quarters == 8 ? std::string("two years") : e.quarters ? std::to_string(e.quarters * 3) + " months" : std::string(); };
        for (auto& e : effects) {
            if (e.books() && !books()) continue;
            if (tap && e.kind == E::Dial && e.key.ends_with("_america") && e.key != "route.oil_america") continue;
            std::string said = does({e});
            if (said.size() < 2) continue;
            said.erase(0, 1);
            const std::string later = e.in <= -60 && e.in % 30 == 0 ? " in " + std::to_string(-e.in / 30) + " months" : e.in < 0 ? " in " + std::to_string(-e.in) + " days" : e.in ? " in " + std::to_string(e.in * 3) + " months" : "", who = e.a >= 0 && (e.kind == E::Alarm || e.kind == E::Favour || e.kind == E::Guard) ? d.powers[size_t(e.a)].name : "";
            Memo::Sign s{"", who, said, e.value > 0};
            switch (e.kind) {
            case E::Alarm: s.text = (e.a < 0 ? "Everybody " : "") + points(-e.value) + later, s.good = e.value < 0; break;
            case E::Favour: s.text = "will remember it " + points(e.value); break;
            case E::Guard: s.text = "our guard " + points(e.value); break;
            case E::Will: s.text = "Resolve " + points(e.value) + later; break;
            case E::Drill: s.text = "Divisions " + std::to_string(std::max(1, (std::abs(e.value) + 5) / 10)) + (e.value > 0 ? " % better" : " % worse"); break;
            case E::Staff: s.text = "Orders " + std::to_string(std::abs(e.value - 100)) + (e.value > 100 ? " % slower" : " % faster"), s.good = e.value < 100; break;
            case E::Afield:
                s.text = (e.key == "strikes" ? "Attacks overseas " + std::to_string(e.value) + " %" : e.key == "called" ? "Men for overseas " + std::to_string(e.value) + " %" : e.key == "halt" ? std::string("No attacks overseas") : "Oil " + std::string(e.value > 0 ? "+" : "-") + std::to_string(std::abs(e.value)) + " days") + later;
                s.good = e.key == "oil" ? e.value > 0 : e.key != "halt" && e.value >= 100;
                break;
            case E::Strength: s.text = "Divisions at " + std::to_string(e.value) + " % of their men", s.good = e.value >= 60; break;
            case E::Troops: { size_t at = 0; for (int k = 0; k < 2; ++k) at = e.key.find(' ', at) + 1; s.text = std::to_string(e.value) + (e.value > 1 ? " divisions to " : " division to ") + e.key.substr(at); break; }
            case E::Offer: { const auto& o = d.offers[size_t(e.a)]; const bool own = d.acts[size_t(o.row)].power == me; s.text = std::string(own ? "Towards " : "Moscow towards ") + char(o.text[0] | 32) + o.text.substr(1, o.text.find(", which") - 1) + " " + points(e.value); break; }
            case E::Landmark: { const auto [what, where] = landmark(e.key); s.text = upper(what) + " at " + where + later; break; }
            case E::Study: s.text = programme(e.key) + (e.value > 0 ? ", " + std::to_string(e.value / 10) + " % sooner" : ", " + std::to_string(-e.value / 10) + " % later") + later; break;
            case E::Dig: { size_t at = 0; for (int k = 0; k < 3; ++k) at = e.key.find(' ', at) + 1; s.text = "Works around " + e.key.substr(at) + later; break; }
            case E::Raise: s.text = "+1 division at " + founds(e.key).first + later; break;
            case E::Gold: s.text = (e.value > 0 ? "+" : "-") + coin(e.value) + later; break;
            case E::Pace: s.text = (e.a == me ? std::string("New divisions ") : "Its new divisions ") + std::to_string(std::abs(e.value)) + (e.value > 0 ? " % sooner" : " % later") + (e.quarters ? ", " + time(e) : ""), s.country = e.a == me ? "" : d.powers[size_t(e.a)].name;
                if (e.a != me) for (auto& o : effects) if (o.kind == E::Alarm && o.a == e.a && o.value > 0) s.good = e.value < 0;         // it arms because it no longer trusts us
                break;
            case E::Send: s.country = d.powers[size_t(e.a)].name, s.text = std::to_string(e.value) + " more divisions for it"; break;
            case E::War: s.country = name(e.a), s.text = "at war with us", s.good = false; break;
            case E::Done: if (const auto& row = d.acts[size_t(e.a)]; row.what == states::Row::Join) s.country = name(row.about[0]), s.text = "at war with us, and whoever stands by it", s.good = false; break;
            case E::Works: s.country = d.powers[size_t(e.a)].name, s.text = "field works at its border"; break;
            case E::Goods: {
                int all = 0;
                bool first = true;
                for (auto& o : effects) if (o.kind == E::Goods && o.key == e.key && (o.value > 0) == (e.value > 0)) first &= &o >= &e, all += o.value;
                if (!first) continue;
                std::vector<E> same;                            // the shipments are said together
                for (auto& o : effects) if (o.kind == E::Goods && o.key == e.key && (o.value > 0) == (e.value > 0)) same.push_back(o);
                s.hint = does(same).substr(1);
                static const std::map<std::string, const char*> names{{"grain", "wheat"}, {"avgas", "aviation spirit"}, {"fueloil", "fuel oil"}, {"ore", "iron ore"}};
                const auto it = names.find(e.key);
                s.text = (all > 0 ? "+" : "-") + thousands(std::abs(all) * 1000) + " t " + (it == names.end() ? e.key : it->second);
                break;
            }
            case E::Dial: {                                     // "Ore sold to Germany: 70 % more for a year."
                const std::string key = e.key.substr(e.key[0] == '='), so_long = e.quarters ? ", " + time(e) : "";
                if (key == "week") { s.text = std::to_string(e.value) + " hours a week" + so_long + later, s.good = e.value >= 48; break; }
                if (key == "plan.most") { s.text = (e.value ? "At most " + std::to_string(e.value) : std::string("No")) + " new divisions a year" + so_long + later, s.good = false; break; }
                const size_t colon = said.find(": ");
                if (colon == said.npos || e.key[0] == '=') break;
                s.text = said.substr(0, colon) + " " + points(e.value - 100) + " %" + (e.quarters ? ", " + time(e) : "") + later, s.good = e.value >= 100;
                break;
            }
            default: break;
            }
            if (s.text.empty()) price += (price.empty() ? "" : " ") + said; else a.signs.push_back(std::move(s));
        }
        // Who trusts us more or less stands first, the gains before the losses.
        std::stable_sort(a.signs.begin(), a.signs.end(), [](auto& x, auto& y) { return (x.country.empty() ? 2 : 0) + !x.good < (y.country.empty() ? 2 : 0) + !y.good; });
        a.price = std::move(price);
        return a;
    }
    // How the country stands, for a letter: what its people eat, now and before the next harvest, and what it runs on.
    std::vector<Memo::Sign> stands(const states::Data::Matter& m) const {
        const bool army = m.weight >= 80, oil = std::any_of(m.answers.begin(), m.answers.end(), [](auto& a) { return std::any_of(a.effects.begin(), a.effects.end(), [](auto& e) { return e.key.find("petrol") != e.key.npos || e.key.find("oil") != e.key.npos; }); });
        std::vector<Memo::Sign> l;
        if (!books()) return l;
        const nation::Economy& e = books()->economy;
        const auto& s = v.side[me];
        if (s.bread < 95) {
            const nation::Date t = nation::dateOf(e.today());
            const int year = t.year + (t.month > 5), then = nation::foresee(*books()->files, e, books()->following != 0, nation::dayOf({year, 7, 1}) - e.today(), nation::usual(e, books()->asked)).ration / 10;
            l.push_back({"Bread " + std::to_string(s.bread) + (year > t.year ? " %, in June " + std::to_string(year) + ": " : " %, in June: ") + std::to_string(then) + " %", "", "Of what the people need. In June as things stand today, before the next harvest is in.", s.bread >= 80});
        }
        if (s.petrol < 90 || (s.petrol < 365 && (oil || s.bread < 95))) l.push_back({"Petrol for " + std::to_string(s.petrol) + " days", "", "At the rate of last month.", s.petrol >= 90});
        if (s.trains < 90) l.push_back({"Trains for " + std::to_string(s.trains) + " % of the loads", "", "What the railway moved last month of what waited.", false});
        if (army) {
            int64_t full = 0;
            for (auto& u : c.units) if (u.nation == c.player && !u.gone_()) full += c.types[size_t(u.type)].men;
            l.push_back({std::to_string(s.day30 / 10) + " full divisions in a month", "", "What we could have in the field thirty days after an order, counted in divisions of full strength. With all their men our divisions would be worth " + std::to_string(full / 15000) + ".", s.day30 * 2500 >= full});          // three fifths and more
        }
        return l;
    }
    std::string back(const std::string& him) const { return " We would then demand that " + him + " withdraw within four days, and it could come to war."; }
    std::string days(int n) const { return n == 1 ? "one day" : std::to_string(n) + " days"; }
};
// What his own state calls it. The words about a step in a crisis fit any state, and are taken from the first list where his own has none.
const states::Data::Text* text(const states::Data& d, int me, const std::string& id) {
    const states::Data::Text* any = nullptr;
    for (auto& t : d.papers) if (t.id == id) { if (t.power == me) return &t; if (id.starts_with("order.")) any = any ? any : &t; }
    return any;
}
// Who asks him, as his country calls it that day (data/countries/<ID>/words.tsv).
std::string office(const states::Data& d, int me, int day) {
    if (d.powers[size_t(me)].id == "DE") return "the Chancellery";
    const std::string& s = nation::Speech::of(d.countries, d.home(me))(day, "government");
    return s.empty() ? "the government" : s;
}
}  // namespace

// The middle of the land it is about, on land of it; else the capital of whoever it is asked of.
bool placeOf(const Campaign& c, int question, double& x, double& y) {
    if (!c.cabinets || !c.ground || question < 0 || size_t(question) >= c.cabinets.gives.size()) return false;
    const auto& gives = c.cabinets.gives[size_t(question)];
    double n = 0, sx = 0, sy = 0, best = 1e18;
    auto ours = [&](int k) { return !c.ground->area.empty() && std::find(gives.begin(), gives.end(), c.ground->area[size_t(k)]) != gives.end(); };
    if (!gives.empty()) for (int k : c.ground->landCells) if (ours(k)) sx += c.ground->mapX(k), sy += c.ground->mapY(k), ++n;
    if (n > 0) { for (int k : c.ground->landCells) if (ours(k)) if (const double d = std::hypot(c.ground->mapX(k) - sx / n, c.ground->mapY(k) - sy / n); d < best) best = d, x = c.ground->mapX(k), y = c.ground->mapY(k); return true; }
    const int target = c.cabinets.data->questions[size_t(question)].target;
    if (target >= 0) for (auto& t : c.ground->cities) if (t.capital && t.country == c.cabinets.nation[size_t(target)]) return x = c.ground->mapX(t.cell), y = c.ground->mapY(t.cell), true;
    return false;
}

namespace {
// The paper about one act of his own state, due on that day.
Memo paper(const Campaign& c, const Desk& k, const States::Paper& a, bool full = true) {
    int then = -1;                                              // divisions fit for war if it waits
    auto waits = [&] {
        if (!full) return std::string();                        // the reckoning ahead takes some milliseconds
        if (!k.books()) return std::string("The others are arming too.");
        // The books say how much better men, weapons and stores will be; how many full divisions that is, is counted as everywhere else.
        const int now = k.v.side[k.me].day30 / 10;
        if (then < 0) then = now * nation::might(nation::project(k.books()->economy, k.books()->economy.policy, kLater, nation::usual(k.books()->economy, k.books()->asked))).fit / std::max(1, nation::might(k.books()->economy).fit);
        return then > now ? "By then our army should have the strength of " + std::to_string(then) + " full divisions instead of " + std::to_string(now) + ", but the others are arming too." : std::string("Our army will be no stronger by then.");
    };
    const auto& r = k.d.acts[size_t(a.row)];
    const bool claims = r.what == states::Row::Claim;
    const states::Data::Text* t = text(k.d, k.me, r.id);
    Memo m;
    for (auto& e : r.effects) if (e.kind == states::Effect::Troops && !m.placed) {          // it sends somebody somewhere: that is shown
        char* end = nullptr;
        const double lon = std::strtod(e.key.c_str(), &end), lat = std::strtod(end, &end);
        map::project(lon, lat, m.x, m.y), m.placed = true, m.sign = "tents", m.place = *end ? end + 1 : "";
    }
    m.id = "act:" + r.id + ":" + std::to_string(a.due), m.due = a.due * 24;
    m.title = t ? t->title : claims ? upper(k.d.questions[size_t(r.about[0])].title) : r.text;
    m.text = t ? t->text : k.s.asksFor(a.row) ? upper(office(k.d, k.me, k.c.speechDay(k.c.player, k.v.day))) + " proposes this: " + r.text + "." : "Nobody has proposed it, but it can be done: " + r.text + ".";
    std::vector<int> who;
    std::string yes = "On " + on(a.due) + ".", no = claims ? "We make no claim. The question returns in four to nine months." : "Nothing is done. The proposal returns in four to nine months.";
    if (claims) {
        for (int q : r.about) if (!m.placed) m.placed = placeOf(c, q, m.x, m.y);
        for (int q : r.about) m.text += "\n" + k.missions(q, false, who);
        const auto& q = k.d.questions[size_t(r.about[0])];
        if (q.form == states::Question::Demand) {
            yes = "We make the demand on " + on(a.due) + " and set " + calendar::words(k.s.daySet(r.about[0], a.due)) + " as the last day for an answer.";
            if (const int64_t men = k.callable(1); q.days > 10 && men > 1000) yes += " Until then we call up reservists, " + thousands(men / 1000 * 1000) + " men to begin with.";
        } else if (q.form == states::Question::March) yes = "The troops march on " + on(a.due) + "." + (q.target >= 0 ? " If " + k.the(q.target) + " fights, it is war." : "") + (Campaign::playerDecides ? " If anyone demands that they withdraw, you decide." : "");
        m.text += "\n" + k.army(who);
    } else yes = "It is done on " + on(a.due) + "." + k.does(r.effects);
    if (!Campaign::playerDecides) yes += k.trust(r.id);         // whoever decides sees it as signs
    if (r.what == states::Row::Choose) {                    // several ways, and the one that would be taken without him
        const int first = k.s.would(a.row);
        int n = 0;
        for (int o : k.s.offers(a.row)) { m.answers.push_back({k.d.offers[size_t(o)].text, "On " + on(a.due) + "."}); if (o == first) m.standing = n; ++n; }
        m.answers.push_back({"Not yet", "The question returns in three months, if there is still a choice to make."});
        if (!Campaign::playerDecides) m.text += "\n" + upper(office(k.d, k.me, k.c.speechDay(k.c.player, k.v.day))) + " has decided: " + m.answers[size_t(m.standing)].word + ".", m.answers.clear();
        return m;
    }
    if (full && k.s.own(a.row)) {                               // he has begun it himself, and is not asked again whether he wants to
        m.quiet = true, m.text += "\nThis was your own idea, and it is under way.";
        if (Campaign::playerDecides) m.answers = {{"Continue", yes}, {"Stop it", "Nothing comes of it. You can begin again at any time."}};
        return m;
    }
    // The researchers' word for the way between yes and no stands only where the program knows what it does.
    const bool between = !r.middle.empty() && (!r.middleBooks || k.books());
    if (Campaign::playerDecides) {
        const std::string first = t && !t->yes.empty() ? t->yes : "Let it go ahead", word = between && t && !t->later.empty() ? t->later : "Not yet", none = t && !t->no.empty() ? t->no : "No";
        const bool waits_ = std::any_of(r.middle.begin(), r.middle.end(), [](auto& e) { return e.kind == states::Effect::Wait || e.kind == states::Effect::Instead; });
        m.answers = {claims ? Memo::Answer{first, yes, {}} : k.answer(first, "It is done on " + on(a.due) + ".", r.effects),
            between ? k.answer(word, waits_ ? "" : "It is done in this way on " + on(a.due) + ".", r.middle) : Memo::Answer{word, "The question returns in three months. " + waits(), {}},
            r.refuse.empty() ? Memo::Answer{none, no, {}} : k.answer(none, std::any_of(r.refuse.begin(), r.refuse.end(), [](auto& e) { return e.kind == states::Effect::War || e.kind == states::Effect::Done; }) ? "Tomorrow morning." : "It is not done, and the question does not return.", r.refuse)};
        // What the deed itself does to the trust of others, and what a claim of ours does before anybody has answered.
        k.judged(r.id, m.answers[0].signs);
        if (claims) for (int q : r.about) k.judged((k.d.questions[size_t(q)].form == states::Question::March ? "march:" : "demand:") + k.d.questions[size_t(q)].id, m.answers[0].signs);
    }
    else m.text += "\n" + yes;
    return m;
}
}  // namespace

// Who would go to an ally over the sea, who stays, by which way, and when the first is there.
static Dispatch sending(const Campaign& c, const Overseas& f, const Campaign::Weighed& w, int many) {
    Dispatch s;
    std::vector<std::string> names;
    int men = 0, unit = -1;
    std::vector<int> all = w.fit, ready;
    all.insert(all.end(), w.soon.begin(), w.soon.end());
    for (int i : all) if (int(names.size()) < many && c.types[size_t(c.units[size_t(i)].type)].men >= 9000) s.names.push_back(c.units[size_t(i)].name), ready.push_back(c.units[size_t(i)].state == State::Mobilising ? c.units[size_t(i)].ready / 24 + 1 : 0), names.push_back((std::isdigit(static_cast<unsigned char>(c.units[size_t(i)].name[0])) ? "the " : "") + c.units[size_t(i)].name), men += c.units[size_t(i)].men, unit = unit < 0 ? i : unit;
    const int stay = std::max(0, w.home / 10 + int(w.soon.size()) - int(names.size()));
    s.who = "The General Staff would send " + (names.empty() ? std::string("whichever is ready first") : listed(names)) + (men ? ", " + thousands(men / 1000 * 1000) + " men" : "") + ". That leaves " + (stay ? std::to_string(stay) + (stay == 1 ? " trained division" : " trained divisions") : std::string("no trained division")) + " at home, and " + std::to_string(std::max(0, (w.raw + w.forming) / 10 - int(w.soon.size()))) + " still in training.";
    int sails = 0;
    s.way = "They sail as soon as there are ships and depots";
    if (unit >= 0 && f.place >= 0) if (const auto r = c.considerVoyage(unit, f.quay >= 0 ? f.quay : f.place, true); r.to >= 0) {
        s.way = "They go by way of " + english(c.sea.book->ports[size_t(r.to)].name);
        if (r.lands) sails = (r.lands + 23) / 24, s.way += ", and the first is ashore about " + std::to_string(sails) + " days after its order";
        s.way += ". " + (r.men ? "The admirals expect to lose " + std::to_string(r.men) + " men in a thousand on the way" : std::string("The admirals expect no losses on the way"));
    }
    if (!f.begun()) s.way += ". The depots have to be set up first, so the first division sails in about two weeks";
    for (size_t i = 0; i < s.names.size(); ++i) s.ashore.push_back(std::max({c.hour / 24, ready[i], c.depotDay(f, w, int(i) + 1)}) + std::max(6, sails) + 2);
    return s;
}
// "It takes 0 division to hold it, and 0 are there": Luxembourg.
static std::string garrison(int need, int there) {
    if (!need) return there ? "It would stay quiet without the divisions that are there." : "It takes no division to hold it as things are.";
    return "It takes " + (need == 1 ? std::string("one division") : std::to_string(need) + " divisions") + " to hold it as things are, and " + (!there ? "none is" : there == 1 ? std::string("one is") : std::to_string(there) + " are") + " there.";
}
// An ally over the sea asks for divisions: allies.cpp. Nothing goes without his word.
static Memo plea(const Campaign& c, const Overseas& f) {
    const auto w = c.weighAlly(c.player, f.host);
    const std::string him = c.city(f.host), land = c.nations[f.host].name;
    Memo m;
    m.id = "ally:" + std::to_string(int(f.host)) + ":" + std::to_string(f.until), m.due = f.until, m.standing = 1, m.calm = true;
    m.title = him + " asks for " + (f.wants == 1 ? "a division" : std::to_string(f.wants) + " divisions");
    m.placed = f.place >= 0;
    if (m.placed) m.x = c.ground->mapX(f.place), m.y = c.ground->mapY(f.place);
    const Dispatch go = sending(c, f, w, f.wants);
    m.text = std::string(w.pressed ? "The front in " + land + " is broken, and " + him + " asks for every division we can send." : him + " asks us to send troops to fight beside its own.") + (w.there >= 20 ? " " + std::to_string(w.there / 10) + " of our divisions are there already." : w.there >= 10 ? " One of our divisions is there already." : w.coming > 0 ? " The first of ours are on their way." : " None of ours is there yet.");
    m.text += "\n" + go.who;
    const bool one = go.names.size() == 1;
    m.answers = {{one ? "Send it" : "Send them", (one ? phrase::swapped(phrase::swapped(go.way, "They go ", "It goes "), "the first is ashore", "is ashore") : go.way) + (one ? ". It will hold part of the front there and stay under your command." : ". They will hold part of the front there and stay under your command.")}, {"Not now", "Nobody sails. " + him + " will ask again in two months, or when its front breaks."}};
    return m;
}

Dispatch dispatch(const Campaign& c, uint8_t ally, int many) {
    Overseas to;
    if (!c.maySend(ally, &to)) if (const Overseas* f = c.force(c.player, ally)) to = *f;
    return sending(c, to, c.weighAlly(c.player, ally), many);
}

std::vector<Memo> memos(const Campaign& c) {
    std::vector<Memo> out;
    if (!c.cabinets || !c.player || c.cabinets.power[c.player] < 0) return out;
    if (Campaign::playerDecides) for (auto& f : c.overseas) if (f.nation == c.player && f.wants > 0) out.push_back(plea(c, f));
    // His own country is at war with itself, and it is the first days: which half does he lead?
    if (Campaign::playerDecides) if (const Split* s = c.choice()) {
        const Schism* row = c.rowOf(*s);
        const std::string me_ = row && !row->was.empty() ? row->was : c.nations[s->half[0]].name, &they = c.nations[s->half[1]].name;
        // What each of them has, as it stands tonight.
        std::string has[2];
        int64_t men[2] = {}, skill[2] = {}, tons[2] = {};
        for (auto& u : c.units) if (const int k = s->side(u.nation); k >= 0 && !u.gone_()) men[k] += u.men, skill[k] += int64_t(u.men) * u.experience;
        for (auto& q : c.sea.ships) if (const int k = s->side(q.nation); k >= 0 && !q.gone()) tons[k] += q.tons;
        for (int k : {0, 1}) {
            std::vector<std::string> l = {"some " + std::to_string((men[k] + 5000) / 10000 * 10) + ",000 men who can fight"};
            if (tons[k] > tons[1 - k] * 3 / 2) l.push_back("most of the fleet");
            if (s->chest[k].gold > s->chest[1 - k].gold) l.push_back("the gold");
            if (men[0] && men[1] && skill[k] / men[k] > skill[1 - k] / men[1 - k] + 20) l.push_back("the better trained troops");
            has[k] = listed(l);
        }
        Memo m;
        m.id = "side:" + std::to_string(s->since), m.due = (s->since + Campaign::kChooses + 1) * 24, m.standing = 0, m.title = "Two governments";
        m.text = (row ? row->text + ". " : std::string()) + "From tonight there are two states in this country, and each calls the other the rebels.\nThe government has " + has[0] + ". The others have " + has[1] + "."
            "\nYou lead one of the two from now on, and cannot change again. What each of them does to people stands in the record every month, and neither is yours to order or to stop.";
        m.answers = {{"Lead " + me_, (row && !row->lead.empty() ? row->lead : std::string("You go on as the government there was, with whoever is loyal")) + "."}, {"Lead " + they, "You take over the forces of those who have risen. " + upper(me_) + " is your enemy then, and led by others."}};
        out.push_back(std::move(m));
    }
    // Somebody next door has been attacked and calls us: inward.cpp.
    if (Campaign::playerDecides && c.inward.since > 0 && c.inward.said < 0 && c.courses) {
        const auto& in = c.inward;
        auto days = [](int n) { return n == 1 ? std::string("a day") : std::to_string(n) + " days"; };
        Memo m;
        for (auto& k : *c.courses) if (k.nation == c.player && k.host == in.host && k.word == "-") {
            const size_t bar = k.text.find('|');
            m.title = k.text.substr(0, bar), m.text = k.text.substr(bar + 1);
            if (const size_t at = m.text.find("{n}"); at != std::string::npos) m.text.replace(at, 3, std::to_string(in.divisions));
        }
        m.id = "inward:" + std::to_string(int(in.host)) + ":" + std::to_string(in.since), m.due = in.until, m.standing = c.silently();
        if (const int at = c.seat(in.host); at >= 0) m.placed = true, m.x = c.ground->mapX(at), m.y = c.ground->mapY(at);
        for (auto& w : in.ways) {
            const auto& k = (*c.courses)[size_t(w.course)];
            std::string t = k.text;
            if (!k.river.empty()) t += " " + k.river;
            if (w.divisions) {
                std::vector<std::string> l;
                for (int32_t h : w.hqs) l.push_back(c.hqs[size_t(h)].name.substr(0, c.hqs[size_t(h)].name.find(" (")));
                t += " " + listed(l) + ": " + (w.divisions == 1 ? "one division" : std::to_string(w.divisions) + " divisions") + ", there in " + (w.first == w.last ? "" : std::to_string(w.first) + " to ") + days(w.last) + "."
                    + (w.foe ? " Nearest enemy we know of: " + std::to_string(w.foe) + " km from that line." : " We know of no enemy near that line.");
            }
            m.answers.push_back({k.word, t});
        }
        out.push_back(std::move(m));
    }
    // A land has come under our troops: who governs there is for him to say. What each of them means is said at once; nothing else is his to order there.
    if (Campaign::playerDecides && c.affairs) for (auto& h : c.affairs.holds) if (h.by == c.cabinets.power[c.player] && !h.asked && c.hour / 24 - h.since >= Campaign::kAskHold) {
        states::States s = c.cabinets.states;
        s.player = c.cabinets.power[c.player];
        Memo m;
        const std::string land = s.the(h.of);
        m.id = "hold:" + std::to_string(int(h.of)) + ":" + std::to_string(h.since), m.due = (h.since + Campaign::kAskHold + 14) * 24, m.title = "Who governs " + land + "?", m.standing = int(h.rule), m.calm = m.waits = true;
        int people = 0;
        for (size_t a = 1; a < c.affairs.land.size(); ++a) if (c.affairs.land[a] >= 0) for (int q : c.ground->landCells) if (c.ground->area[size_t(q)] == a) { if (c.law[size_t(q)] == c.cabinets.nation[size_t(h.of)]) people += c.affairs.data->lands[size_t(c.affairs.land[a])].people; break; }
        // It is asked when a fifth of the land is ours: its army may still be fighting.
        const uint8_t his = h.of >= 0 ? c.cabinets.nation[size_t(h.of)] : uint8_t(0);
        const bool fights = his && !c.nations[his].fallen && std::any_of(c.units.begin(), c.units.end(), [&](auto& u) { return u.nation == his && u.inField() && u.cell >= 0 && c.law[size_t(u.cell)] == his; });
        m.text = "Our troops hold " + std::string(fights ? "part of " : "") + (h.of >= 0 ? land : std::string("the country")) + (fights ? ", and its army still fights. " : ". ") + (people >= 1000 ? "Some " + std::to_string((people + 500) / 1000) + " million people live " + (fights ? "in the country. " : "there. ") : std::string()) + garrison((h.need + 9) / 10, h.there / 10);
        m.text += "\nHow many will be needed in a year depends on what is done there, on the war, and on who governs.";
        m.answers = {{"The army", "Orders are carried out, and nobody has to be found for it. The works stand still oftener."},
                     {"A commissioner of ours", "He answers to us alone. More comes out of the works, and more people will hate him than an army that is only there."},
                     {"Its own offices, watched", "Its mayors and its police go on, and know everybody. Fewer resist, as long as they are not asked for what no mayor of theirs can sign."},
                     {"A government of our choice", "Those who take office under us are traitors to the rest. It signs what we lay before it, and resistance grows."}};
        out.push_back(std::move(m));
    }
    const auto asks = c.asks();
    const auto choices = c.cabinets.states.choices();
    const auto before = c.cabinets.states.before();
    const auto& talks = c.cabinets.states.talks();
    if (asks.empty() && choices.empty() && before.matter < 0 && std::none_of(talks.begin(), talks.end(), [&](auto& t) { return !t.said && t.deal.to == c.cabinets.power[c.player]; })) return out;
    const Desk k{c, *c.cabinets.data, c.cabinets.states, c.cabinets.power[c.player], c.view()};
    for (auto& a : asks) out.push_back(paper(c, k, a));
    if (before.matter >= 0) {                                   // the question of the quarter: data/countries/<ID>/questions.tsv
        const auto& q = k.d.matters[size_t(before.matter)];
        Memo m;
        m.id = "matter:" + q.id + ":" + std::to_string(before.due), m.due = before.due * 24, m.title = q.topic, m.text = q.text;
        if (q.letter) {                                         // somebody writes: data/countries/<ID>/letters.txt
            for (auto& [when, said] : q.recalls) if (k.s.holds(when)) m.text += "\n" + said;
            m.from = q.writer, m.flag = q.by == k.me ? "" : q.by >= 0 ? k.d.powers[size_t(q.by)].name : q.land, m.place = q.place, m.sign = q.sign, m.placed = !q.place.empty();
            if (m.placed) map::project(q.lon, q.lat, m.x, m.y);
            m.stands = k.stands(q);
            for (size_t i = 0; i < q.answers.size(); ++i) if (!q.answers[i].missing.empty() && !k.s.offered(before.matter, int(i))) m.text += "\n" + q.answers[i].missing;
        }
        int star = -1;
        for (size_t i = 0; i < q.answers.size(); ++i) if (const auto& a = q.answers[i]; k.s.offered(before.matter, int(i))) star = int(i) == q.star ? int(m.answers.size()) : star, m.answers.push_back(k.answer(a.word, a.price + (a.price.ends_with('.') || a.price.empty() ? "" : "."), a.effects));
        // What comes without him is not marked as history's: it is what his government would do. Where nothing was decided, that is an answer of its own.
        m.standing = star;
        if (q.star < 0) m.standing = int(m.answers.size()), m.answers.push_back({"Leave things as they are", "Nothing changes for now, and the question does not return."});
        if (!Campaign::playerDecides) m.answers.clear();
        out.push_back(std::move(m));
    }
    for (auto& t : talks) if (!t.said && t.deal.to == k.me) {   // another government proposes something
        Memo m;
        const std::string him = k.the(t.deal.by);
        m.id = "deal:" + std::to_string(t.id) + ":" + std::to_string(t.due), m.due = t.due * 24, m.standing = 1, m.waits = t.deal.kind != states::Deal::Join && t.deal.kind != states::Deal::Peace;
        m.title = upper(him) + " " + k.s.asks(t.deal);
        std::string why;
        int n = 0;
        for (auto& x : k.s.reasons(t.deal)) if (n++ < 3) why += " " + x.text + ".";
        m.text = "Why it does so:" + why;
        const auto own = k.s.weigh(t.deal, true);
        m.text += "\n" + upper(office(k.d, k.me, k.c.speechDay(k.c.player, k.v.day))) + (own.yes() ? " advises you to agree." : " advises you to refuse.");
        n = 0;
        for (auto& x : own.terms) if ((x.weight > 0) == own.yes() && n++ < 2) m.text += " " + x.text + ".";
        m.answers = {{"Agree", k.s.costOf(t.deal)}, {"Refuse", "Nothing is signed. It will not ask again this year unless things change."}};
        if (t.deal.kind == states::Deal::Alliance || t.deal.kind == states::Deal::AskWord) if (!k.s.pact(k.me, t.deal.by)) m.answers.push_back({"Offer a pact of non-aggression instead", "It answers within a few days. We would not have to fight for it."});
        if (!Campaign::playerDecides) m.answers.clear();
        out.push_back(std::move(m));
    }
    for (auto& a : choices) {
        // An attack that lies before him already, or that he has ordered, is not asked for twice.
        if (a.kind == States::Choice::Day && a.with >= 0 && std::any_of(c.timeline.begin(), c.timeline.end(), [&](const Turn& t) { return !t.done && t.nation == c.player && t.what == Turn::Enter && t.against == c.cabinets.nation[size_t(a.with)] && t.choice >= 0; })) continue;
        const auto& q = k.d.questions[size_t(a.question)];
        if (a.kind == States::Choice::Stand) {                  // somebody else's war: his own government would go to war over it
            const auto& crisis = k.s.crisis(a.question);
            const std::string him = k.the(a.with), victim = q.target >= 0 ? k.the(q.target) : "";
            const bool word = q.target >= 0 && k.s.vouched(k.me, a.question, a.with);
            const states::Data::Text* t = text(k.d, k.me, "order.stand");
            Memo m;
            std::vector<int> who = {a.with};
            m.id = "order:" + q.id + ":stand:" + std::to_string(a.due), m.due = a.due * 24, m.standing = 0, m.placed = placeOf(c, a.question, m.x, m.y);
            m.title = victim.empty() ? "War with " + him + "?" : "War for " + victim + "?";
            m.text = victim.empty() ? upper(him) + " has been told to withdraw its troops, and has not done so." : upper(him) + (crisis.moved < k.v.day ? " attacked " + victim + " on " + on(crisis.moved) : " has attacked " + victim + " today") + ".";
            m.text += (word ? " We have promised to defend " + victim + "." : " We are bound by no promise.") + std::string(t ? " " + t->text : "");
            m.text += "\n" + k.missions(a.question, true, who, true) + "\n" + k.army(who);
            m.text += "\nUnless you decide otherwise, " + office(k.d, k.me, k.c.speechDay(k.c.player, k.v.day)) + " will declare war on " + on(a.due) + ".";
            Desk::Signs fight, late, never;
            fight.push_back({"at war with us", k.name(a.with), upper(him) + " is our enemy from that day on.", false});
            if (q.target >= 0) fight.push_back({"does not fight alone", k.name(q.target), upper(victim) + " knows that we come.", true}), late.push_back({"fights alone until then", k.name(q.target), upper(victim) + " fights on alone for three days more.", false}), never.push_back({word ? "never believes us again" : "fights without us", k.name(q.target), word ? upper(victim) + " will never trust our word again." : upper(victim) + " has no promise of ours, and gets no help.", false});
            if (q.target >= 0) { int n = 0; for (int p : k.s.wouldFight(a.with, q.target)) if (p != k.me && p != q.target && n++ < 3) fight.push_back({"fights beside us", k.name(p), "Our embassies expect " + k.the(p) + " to go to war as well.", true}); }
            if (word) late.push_back({"Our word -25 %, half a year", "", "Everybody sees us hesitate. For half a year whatever we have promised to anybody counts a quarter less.", false}), never.push_back({"Our word -100 %, half a year", "", "For half a year nobody believes anything that we have promised, to whomever it was.", false});
            never.push_back({"Peace", "", "Nobody shoots at us, for now.", true});
            m.answers = {{word ? "Keep our word" : "Declare war", "We are at war with " + him + " from " + on(a.due) + ".", fight}};
            if (!k.s.waited(a.question)) m.answers.push_back({"Wait three days", victim.empty() ? "They may still withdraw. The others see that we hesitate." : word ? "They may still withdraw. Everybody sees us hesitate." : "They may still withdraw.", late});
            m.answers.push_back({"Stay out", word ? "We stay at peace and break our word." : "We stay at peace.", never});
            if (!Campaign::playerDecides) m.text += "\n" + upper(office(k.d, k.me, k.c.speechDay(k.c.player, k.v.day))) + " has decided: " + m.answers[0].word + ".", m.answers.clear();
            out.push_back(std::move(m));
            continue;
        }
        if (a.kind == States::Choice::Answer) {                 // a demand on his own country, the terms of a conference about it, or troops that walk in: refuse, or give way
            const auto& crisis = k.s.crisis(a.question);
            const std::string him = k.the(a.with), what = low(q.title), office_ = office(k.d, k.me, k.c.speechDay(k.c.player, k.v.day));
            const bool table = crisis.stage == States::Conference, marched = crisis.stage == States::Marched;
            const states::Data::Text* t = text(k.d, k.me, "answer." + q.id);
            Memo m;
            std::vector<int> who = {a.with};
            m.id = "order:" + q.id + ":answer:" + std::to_string(a.due), m.due = a.due * 24, m.standing = a.force ? 0 : 1, m.placed = placeOf(c, a.question, m.x, m.y);
            m.title = t ? t->title : table ? "The terms of the conference: " + what : marched ? upper(him) + " marches in" : upper(him) + " demands " + what;
            m.text = table ? (crisis.host >= 0 ? upper(k.the(crisis.host)) + " has called a conference, and its terms lie before us: " : std::string("The terms of the conference lie before us: ")) + what + "."
                   : marched ? upper(him) + "'s troops have crossed our border." : upper(him) + " wants " + what + ", and an answer by " + on(crisis.due) + ".";
            if (t) m.text += " " + t->text;
            m.text += "\n" + k.missions(a.question, true, who) + "\n" + k.army(who);
            m.text += "\nUnless you decide otherwise, " + office_ + (a.force ? marched ? " will give the order to resist" : " will refuse" : marched ? " will let them march" : " will give way") + " on " + on(a.due) + ".";
            Desk::Signs no, yes;
            if (marched) no.push_back({"at war with us", k.name(a.with), upper(him) + " is our enemy from that day on.", false});
            else no.push_back({"may attack us", k.name(a.with), "If it means what it says, there is war when its day has come.", false});
            int n = 0;
            for (int p : k.s.wouldFight(a.with, k.me)) if (p != k.me && n++ < 3) no.push_back({"fights beside us", k.name(p), "Our embassies expect " + k.the(p) + " to go to war for us.", true});
            if (!q.gives.empty()) yes.push_back({"we lose land", "", upper(what) + " is lost to us, with everybody who lives there" + (q.zones ? ", within " + k.days(q.zones) : std::string()) + ".", false});
            yes.push_back({"peace", k.name(a.with), "Nobody shoots at us, for now.", true});
            if (!q.gives.empty() && k.s.mayFall(k.me)) yes.push_back({"the government may fall", "", "Whoever gives land away without a fight may not govern for long.", false});
            m.answers = {{marched ? "Resist" : table ? "Reject the terms" : "Refuse", marched ? "The army fights from tomorrow." : table ? "The talks go on, and the day that was set still counts." : "The talks go on until the day that was set. It may take by force what it does not get.", no},
                         {marched ? "Let them march" : table ? "Accept the terms" : "Give way", marched ? "Our troops stay in their barracks." : q.gives.empty() ? "We sign what is asked of us." : "The land is handed over" + (q.zones ? " within " + k.days(q.zones) : std::string(" at once")) + ", without a shot.", yes}};
            if (!Campaign::playerDecides) m.answers.clear();
            out.push_back(std::move(m));
            continue;
        }
        if (a.kind == States::Choice::Case) {                   // a crisis of others begins that concerns him, and his government does not mean to go far
            const auto& crisis = k.s.crisis(a.question);
            const std::string him = k.the(a.with), victim = q.target >= 0 ? k.the(q.target) : "";
            const bool talks = crisis.stage < States::Marched, word = q.target >= 0 && k.s.vouched(k.me, a.question, a.with);
            const states::Data::Text* t = text(k.d, k.me, "case." + q.id);
            Memo m;
            std::vector<int> who = {a.with};
            m.id = "order:" + q.id + ":case:" + std::to_string(a.due), m.due = a.due * 24, m.standing = 0, m.placed = placeOf(c, a.question, m.x, m.y);
            m.title = t ? t->title : upper(q.title);
            m.text = talks && !victim.empty() ? upper(him) + " has made a demand on " + victim + ": " + low(q.title) + (crisis.stage == States::Talks ? ". It wants an answer by " + on(crisis.due) + "." : ".") : upper(him) + " has marched into " + low(q.title) + ".";
            if (word) m.text += " We have promised to defend " + victim + ".";
            else if (q.target < 0) m.text += " We signed a treaty that forbids it.";
            if (t) m.text += " " + t->text;
            m.text += "\n" + k.missions(a.question, true, who) + "\n" + k.army(who);
            m.answers = {{a.rung >= 2 ? "Man the border" : a.rung == 1 ? "Protest" : "Wait and see", upper(office(k.d, k.me, k.c.speechDay(k.c.player, k.v.day))) + " would go no further for now. If things get worse, you will be asked again."}};
            for (auto [question, rung] : k.s.steps()) if (question == a.question) {
                const int64_t men = k.callable(rung >= 4 ? 99 : 1);
                Desk::Signs signs;
                k.men(men, signs), signs.push_back({"sees it", k.name(a.with), upper(him) + " will see it and may call up more of its own men.", false});
                if (!victim.empty()) signs.push_back({"takes heart", k.name(q.target), upper(victim) + " sees that somebody is behind it.", true});
                m.answers.push_back({rung >= 4 ? "Mobilise" : "Call up reservists", rung >= 4 ? "Everybody who has served goes to his division." + (talks ? "" : k.back(him)) : "The youngest reservists go to their divisions.", signs});
            }
            if (!Campaign::playerDecides) m.answers.clear();
            out.push_back(std::move(m));
            continue;
        }
        if (a.kind == States::Choice::Raise || a.kind == States::Choice::Host) {        // the steps before war in a crisis of others
            const auto& crisis = k.s.crisis(a.question);
            const bool host = a.kind == States::Choice::Host, all = a.rung >= 4;
            const std::string him = k.the(a.with), victim = q.target >= 0 ? k.the(q.target) : "";
            const bool word = q.target >= 0 && k.s.vouched(k.me, a.question, a.with), talks = crisis.stage < States::Marched;
            const states::Data::Text* t = text(k.d, k.me, host ? "order.host" : all ? "order.mobilise" : "order.call");
            Memo m;
            std::vector<int> who = {a.with};
            m.id = "order:" + q.id + (host ? ":host:" : ":raise:") + std::to_string(a.due), m.due = a.due * 24, m.standing = 0, m.placed = placeOf(c, a.question, m.x, m.y);
            m.title = (t ? t->title : host ? "A conference?" : all ? "General mobilisation" : "Call up reservists") + ": " + low(q.title);
            m.text = talks && !victim.empty() ? upper(him) + " has made a demand on " + victim + ": " + low(q.title) + (crisis.stage == States::Talks ? ". It wants an answer by " + on(crisis.due) + "." : ".") : upper(him) + " has marched into " + low(q.title) + ".";
            if (word) m.text += " We have promised to defend " + victim + ".";
            if (t) m.text += " " + t->text;
            m.text += "\n" + k.missions(a.question, true, who) + "\n" + k.army(who);
            if (host) m.answers = {{t && !t->yes.empty() ? t->yes : "Invite them", "While the conference sits, the deadline does not count. It will offer part of what is demanded, and " + victim + " will be told to accept."},
                                   {t && !t->no.empty() ? t->no : "Do not", "The deadline stands. Perhaps nobody else will offer to mediate."}};
            else {
                const int64_t men = k.callable(all ? 99 : 1);
                Desk::Signs signs;
                k.men(men, signs), signs.push_back({"sees it", k.name(a.with), upper(him) + " will see it and may call up more of its own men.", false});
                if (!victim.empty()) signs.push_back({"takes heart", k.name(q.target), upper(victim) + " sees that somebody is behind it.", true});
                m.answers = {{t && !t->yes.empty() ? t->yes : "Call them up", (all ? "Everybody who has served goes to his division." : "The youngest reservists go to their divisions.") + (all && !talks ? k.back(him) : ""), signs},
                             {t && !t->no.empty() ? t->no : "Do not", std::string(all ? "Those under arms stay there; nobody else is called up." : "We man the border and call nobody up.") + (word ? " Everybody will see that we go no further, and " + victim + " first of all." : std::string(" Everybody will see that we go no further."))}};
            }
            m.text += "\nUnless you decide otherwise, " + office(k.d, k.me, k.c.speechDay(k.c.player, k.v.day)) + (host ? " will send the invitations" : all ? " will mobilise" : " will call them up") + " on " + on(a.due) + ".";
            if (!Campaign::playerDecides) m.answers.clear();
            out.push_back(std::move(m));
            continue;
        }
        if (a.kind == States::Choice::Sue) {                    // his own government would ask the enemy for terms
            const std::string him = k.the(a.with);
            auto ending = states::Data::Ending::Title;
            bool word = false;
            if (k.d.attack(a.question)) { const auto e = k.s.ending(k.me, a.with); if (e.kind != states::Data::Ending::Title) ending = e.kind, word = !e.bound.empty() && k.s.holds(e.bound); }
            const states::Data::Text* t = text(k.d, k.me, "order.sue");
            const auto& side = k.v.side[k.me];
            Memo m;
            m.id = "order:" + q.id + ":sue:" + std::to_string(a.due), m.due = a.due * 24, m.standing = 0;
            m.title = t ? t->title : "Ask " + him + " for terms?";
            m.text = "We have lost " + std::to_string(side.lost / 10) + " % of the men we called up" + (side.land >= 10 ? ", and the enemy holds " + std::to_string(side.land / 10) + " % of the country" : "") + (side.capital ? "." : ". The capital has fallen.") + (word ? " We have promised not to make peace alone." : "") + (t ? " " + t->text : "");
            m.text += "\nUnless you decide otherwise, " + office(k.d, k.me, k.c.speechDay(k.c.player, k.v.day)) + " will ask for terms on " + on(a.due) + ".";
            m.answers = {{"Ask for terms", !c.affairs && ending == states::Data::Ending::Title ? "There is peace, and " + him + " gets what it demanded: " + low(q.title) + "." : c.affairs && ending != states::Data::Ending::Arms ? "The delegates sit down today, and " + him + " lays down its terms. Nothing is signed that you do not sign." : ending == states::Data::Ending::Truce ? "The fighting stops, and the war is over for us. The enemy stays where he stands; our army goes home." : "Our army lays down its arms and goes into captivity, and the country is occupied. The war is over for us."},
                         {"Fight on", "The army fights with what it has left. The question returns in two weeks."}};
            if (!Campaign::playerDecides) m.answers.clear();
            out.push_back(std::move(m));
            continue;
        }
        const std::string with = a.with >= 0 ? k.the(a.with) : "", target = q.target >= 0 ? k.the(q.target) : "";
        static const char* const kind[] = {"day", "offer", "back", "terms"};
        const states::Data::Text* t = text(k.d, k.me, std::string("order.") + kind[a.kind]);
        Memo m;
        m.id = "order:" + q.id + ":" + kind[a.kind] + ":" + std::to_string(a.due), m.due = a.due * 24, m.standing = a.force ? 0 : 1, m.placed = placeOf(c, a.question, m.x, m.y);
        if (a.kind == States::Choice::Terms) {
            // What our staff is content with is settled by the table (data/states/terms.tsv): an armistice, or arms laid down.
            auto ending = states::Data::Ending::Title;
            if (k.d.attack(a.question)) if (const auto e = k.s.ending(a.with, k.me); e.kind != states::Data::Ending::Title) ending = e.kind;
            m.title = upper(with) + " asks for terms", m.text = t ? t->text : upper(with) + " asks on what terms the fighting could end.";
            m.text += ending == states::Data::Ending::Title ? " Our staff would be content with " + low(q.title) + "." : ending == states::Data::Ending::Arms ? " Our staff wants its army to lay down its arms and the country to be occupied." : " Our staff would be content with an armistice.";
            int64_t men = 0;
            int left = 0;
            if (const uint8_t n = c.cabinets.nation[size_t(a.with)]) for (auto& r : c.sightings(c.player)) if (r.nation == n) ++left, men += r.men;
            if (left) m.text += "\nWe still know of " + std::to_string(left) + (left == 1 ? " of its divisions" : " of its divisions") + (men > 1000 ? ", with some " + thousands(men / 1000 * 1000) + " men." : ".");
            m.answers = {{"Refuse", "The war goes on. It may ask again after some weeks."},
                         {c.affairs && ending != states::Data::Ending::Arms ? "Sit down with it" : "Grant terms", c.affairs && ending != states::Data::Ending::Arms ? "The delegates meet today, and we lay down the terms. Until something is signed the war goes on." : ending == states::Data::Ending::Title ? "There is peace in return for " + low(q.title) + ". The rest of the country is left alone."
                                        : ending == states::Data::Ending::Arms ? "Its army lays down its arms and goes into captivity, and we occupy the country. Its government may carry on abroad."
                                                                               : "There is an armistice. We stay where we stand, and its army goes home."}};
            if (!Campaign::playerDecides) m.text += "\n" + upper(office(k.d, k.me, k.c.speechDay(k.c.player, k.v.day))) + " has decided: " + m.answers[size_t(m.standing)].word + ".", m.answers.clear();
            out.push_back(std::move(m));
            continue;
        }
        std::vector<int> who;
        const std::string says = k.missions(a.question, true, who), rests = "The reservists go home, and everybody has seen it. The claim can be made again after four to nine months.";
        if (a.kind == States::Choice::Day) {
            m.title = (t ? t->title : std::string("The deadline has passed")) + ": " + low(q.title);
            m.text = (t ? t->text : upper(target) + " has not given way. Our deadline is " + on(a.due) + ".") + "\n" + says + "\n" + k.army(who);
            Desk::Signs signs;
            if (q.target >= 0) k.war(q.target, signs);
            k.judged("fought:" + q.id, signs);
            m.answers = {{"March", "It is war with " + target + ", and with everybody who stands by it.", signs}, {"Drop the claim", rests, {}}};
        } else if (a.kind == States::Choice::Offer) {
            m.title = (t ? t->title : std::string("The offer of the conference")) + ": " + low(q.title);
            m.text = (t ? t->text : upper(target) + " accepts the terms of the conference" + (with.empty() ? "" : " that " + with + " has called") + ".") + "\n" + says + "\n" + k.army(who);
            Desk::Signs signs, peace;
            if (q.target >= 0) k.war(q.target, signs);
            k.judged("fought:" + q.id, signs), k.judged("settled:" + q.id, peace);
            m.answers = {{"March all the same", "It is war with " + target + ", although it has accepted. Nobody abroad will find an excuse for that.", signs},
                         {"Accept", q.gives.empty() ? "We get what we demanded without a shot." : "The land is handed over" + (q.zones ? " within " + k.days(q.zones) : std::string(" at once")) + ", without a shot." + (q.signs ? " We sign that we have no further claims." : ""), peace}};
        } else if (a.kind == States::Choice::Back) {
            m.title = upper(with) + " demands that we withdraw";
            m.text = (t ? t->text : upper(with) + " has mobilised and gives us until " + on(a.due) + " to withdraw our troops.") + "\n" + says + "\n" + k.army(who);
            Desk::Signs signs;
            if (a.with >= 0) signs.push_back({"at war with us in a week", k.name(a.with), "If " + with + " means it.", false});
            m.answers = {{"Stay", "If they mean it, it is war within a week.", signs}, {"Withdraw", "The troops march back. " + rests, {}}};
        }
        if (!Campaign::playerDecides) m.text += "\n" + upper(office(k.d, k.me, k.c.speechDay(k.c.player, k.v.day))) + " has decided: " + m.answers[size_t(m.standing)].word + ".", m.answers.clear();
        out.push_back(std::move(m));
    }
    return out;
}

std::vector<Consequence> effectsSaid(const Campaign& c, const std::vector<states::Effect>& l) {
    std::vector<Consequence> out;
    if (!c.cabinets || !c.player || c.cabinets.power[c.player] < 0) return out;
    const Desk k{c, *c.cabinets.data, c.cabinets.states, c.cabinets.power[c.player], {}};
    using E = states::Effect;
    auto points = [](int n) { return " (" + std::string(n > 0 ? "+" : "") + std::to_string(n) + ")"; };
    // What belongs together is said once: works and the steel for them, claims that are given up, those who trust us more.
    auto twin = [&](const E& e, const char* a, const char* b) { return e.kind == E::Dial && e.key.starts_with(a) && std::any_of(l.begin(), l.end(), [&](const E& o) { return o.kind == E::Dial && o.key == b + e.key.substr(std::string(a).size()) && o.value == e.value && o.quarters == e.quarters && o.in == e.in; }); };
    std::vector<std::string> claims, attacks, more, less, bound, pledged;
    std::vector<int> moreBy, lessBy;
    int against = -2;                                           // all of them against the same one
    for (auto& e : l) {
        if (e.kind == E::Rest && k.d.acts[size_t(e.a)].what == states::Row::Claim) for (int q : k.d.acts[size_t(e.a)].about) k.d.attack(q) ? attacks.push_back(k.the(k.d.questions[size_t(q)].target)) : claims.push_back(low(k.d.questions[size_t(q)].title));
        if (e.kind == E::Alarm && e.a >= 0 && !e.in) (e.value > 0 ? less : more).push_back(k.the(e.a)), (e.value > 0 ? lessBy : moreBy).push_back(-e.value);
        if (e.kind == E::Word) bound.push_back(k.the(e.a) + points(e.value));
        if (e.kind == E::Pledge) pledged.push_back(k.the(e.a) + points(e.value)), against = against == -2 || against == e.against ? e.against : -1;
    }
    if (!attacks.empty()) claims.push_back((attacks.size() > 1 ? "attacks on " : "an attack on ") + listed(attacks));
    // Who trusts us more or less, and by how much: once for all of them where it is the same.
    auto trust = [&](const std::vector<std::string>& who, const std::vector<int>& by, const char* word) {
        const bool same = std::all_of(by.begin(), by.end(), [&](int x) { return x == by[0]; });
        std::vector<std::string> each;
        for (size_t i = 0; i < who.size(); ++i) each.push_back(who[i] + (same ? "" : points(by[i])));
        return upper(listed(each)) + (who.size() > 1 ? " trust us " : " trusts us ") + word + (same ? points(by[0]) : "") + ".";
    };
    bool claimed = false, trusted[2] = {}, given = false, had = false;
    for (auto& e : l) {
        if (twin(e, "steel.", "floor.")) continue;
        if (e.kind == E::Works && c.border(c.player, Nations{c.cabinets.nation[size_t(e.a)]}).pieces.empty()) continue;        // no border, no works
        if (e.kind == E::Dial && e.key.starts_with("route.") && e.key.ends_with("_america") && e.key != "route.oil_america") continue;          // the tap has four pipes and one word
        if (e.kind == E::Drop && std::any_of(l.begin(), l.end(), [&](const E& o) { return o.kind == E::Rest && k.d.acts[size_t(o.a)].what == states::Row::Claim && k.d.acts[size_t(o.a)].about[0] == e.a; })) continue;
        if (e.kind == E::Rest && k.d.acts[size_t(e.a)].what == states::Row::Claim && claims.size() > 1) { if (!std::exchange(claimed, true)) out.push_back({"Our government gives up its claims: " + listed(claims) + ".", true}); continue; }
        if (e.kind == E::Word) { if (!std::exchange(given, true)) out.push_back({"We are bound more firmly to " + listed(bound) + ", and everybody will know it.", true}); continue; }
        if (e.kind == E::Pledge) { if (!std::exchange(had, true)) out.push_back({upper(listed(pledged)) + (pledged.size() > 1 ? " give" : " gives") + " us " + (pledged.size() > 1 ? "their" : "its") + " word" + (against >= 0 ? " against " + k.the(against) : "") + ".", true}); continue; }
        if (e.kind == E::Alarm && e.a >= 0 && !e.in) { if (!std::exchange(trusted[e.value > 0], true)) out.push_back({e.value > 0 ? trust(less, lessBy, "less") : trust(more, moreBy, "more"), e.value < 0}); continue; }
        std::string t = k.does({e});
        if (t.size() < 2) continue;
        if (twin(e, "floor.", "steel.")) if (const size_t i = t.find(":"); i != t.npos) t.insert(i, " and their steel");
        bool good = e.value >= 0;
        // A size wherever the rules have one: points of what governments weigh, or how much better a division fights.
        auto sized = [&](const std::string& what) { const size_t at = t.find_last_not_of('.'); if (at != t.npos) t.insert(at + 1, what); };
        switch (e.kind) {
        case E::Alarm: good = e.value < 0, sized(points(-e.value)); break;
        case E::Will: case E::Stake: case E::Firm: case E::Offer: case E::Guard: sized(points(e.value)); break;
        case E::Urge: sized(points(e.value)), good = true; break;
        case E::Favour: { const std::string end = ". It counts whenever we ask it for something."; if (const size_t i = t.find(end); i != t.npos) t = t.substr(0, i) + ": it counts" + points(e.value) + " whenever we ask it for something."; break; }
        case E::Drill: t = e.value > 0 ? " Every division fights about " + std::to_string(std::max(1, (e.value + 5) / 10)) + " % better." : " The divisions learn less for a time: about " + std::to_string(std::max(1, (5 - e.value) / 10)) + " % worse in a fight."; break;
        case E::Works: sized(", " + std::to_string(e.value / 10) + " % of what men can build there"); break;
        case E::Staff: good = e.value < 100; break;
        case E::Within: good = (e.value > 0) != (e.key == "hours" || e.key == "theirs"); break;
        case E::Dial: good = e.key[0] == '=' || e.value >= 100; break;
        case E::Renounce: case E::War: case E::Press: good = false; break;
        case E::Goods: case E::Gold: good = e.value > 0; break;
        default: good = true;
        }
        if (e.kind == E::Pace) good = e.value > 0;
        out.push_back({t.substr(1), good});
    }
    std::stable_partition(out.begin(), out.end(), [](auto& x) { return x.good; });
    return out;
}
std::string outcome(const Campaign& c, int row) {
    if (!c.cabinets || row < 0 || !c.player || c.cabinets.power[c.player] < 0) return "";
    const auto& r = c.cabinets.data->acts[size_t(row)];
    if (r.step >= 0) { std::string t; for (auto& x : effectsSaid(c, c.cabinets.data->steps[size_t(r.step)].gives)) t += " " + x.text; return t; }         // a step of a path tells what its page has told
    return r.own ? Desk{c, *c.cabinets.data, c.cabinets.states, c.cabinets.power[c.player], {}}.does(r.effects) : "";
}
std::vector<Could> could(const Campaign& c) {
    std::vector<Could> out;
    if (!Campaign::playerDecides || !c.cabinets || !c.player || c.cabinets.power[c.player] < 0) return out;
    const Desk k{c, *c.cabinets.data, c.cabinets.states, c.cabinets.power[c.player], c.view()};
    static const char* const word[] = {"", "", "", "call", "mobilise"};
    for (auto [q, rung] : k.s.steps()) {
        const auto& crisis = k.s.crisis(q);
        const int64_t men = k.callable(rung >= 4 ? 99 : 1);
        std::vector<int> who = {crisis.claimant};
        Could x;
        x.id = std::string(word[rung]) + ":" + k.d.questions[size_t(q)].id, x.days = 1;
        x.title = std::string(rung >= 4 ? "Mobilise" : "Call up reservists") + ": " + low(k.d.questions[size_t(q)].title);
        x.text = (crisis.limit && rung >= crisis.limit ? "The government proposed it, and you refused. " : "The government has not proposed it. ") + k.missions(q, true, who);
        x.price = (men > 1000 ? thousands(men / 1000 * 1000) + " men leave their work. " : std::string()) + upper(k.the(crisis.claimant)) + " will see it and may call up more of its own men." + (rung >= 4 && crisis.stage == States::Marched ? k.back(k.the(crisis.claimant)) : "");
        out.push_back(std::move(x));
    }
    // Allies over the sea, who could send troops or have some here: allies.cpp. The answer comes in two days.
    for (int n = 1; n < c.here(); ++n) if (const uint8_t ally = uint8_t(n); c.mayBeg(ally, Overseas::More) || c.mayBeg(ally, Overseas::Place)) {
        const std::string him = c.city(ally), id = std::to_string(n);
        const Overseas* f = c.force(ally, c.player);
        int there = 0, way = f ? int(f->bound.size()) : 0;
        for (auto& u : c.units) if (u.nation == ally && c.types[size_t(u.type)].men >= 9000) if (const int k = c.guest(u); k >= 0) there += c.overseas[size_t(k)].host == c.player;
        if (c.mayBeg(ally, Overseas::More)) {
            Could x;
            x.id = "more:" + id, x.days = 2, x.title = "Ask " + him + " for more divisions";
            x.text = there || way ? (there ? std::to_string(there) + " of its divisions " + (there == 1 ? "is" : "are") : std::string("None of its divisions is")) + " with us" + (way ? ", and " + std::to_string(way) + (way == 1 ? " is" : " are") + " on the way" : "") + "." : "None of its divisions is with us.";
            if (f && f->hq >= 0 && f->why != Overseas::Sends) x.text += " It is sending no more for now: " + std::string(words(f->why)) + ".";
            x.price = "It answers in two days. After that we cannot ask again for two months, unless our front breaks.";
            out.push_back(std::move(x));
        }
        if (c.mayBeg(ally, Overseas::Place)) {
            Could x;
            x.id = "place:" + id, x.days = 2, x.title = "Give " + him + "'s army another part of our front", x.point = true;
            x.text = "The " + c.hqs[size_t(f->hq)].name + " holds the front " + (f->from >= 0 && f->to >= 0 ? "from " + c.place(f->from) + " to " + c.place(f->to) : "near " + c.place(c.hqs[size_t(f->hq)].cell)) + ". Choose another place on our border or front.";
            x.price = "It answers in two days. It will not go far from its harbours, and will take no more than it can hold.";
            out.push_back(std::move(x));
        }
    }
    // By the name of the land: one that fights beside us and has no government among those that decide is no power, and asking for its name as one ended the program on the day Italy went to war.
    auto landOf = [&](uint8_t n) { const std::string& s = c.nations[n].name; return s.starts_with("United ") || s.starts_with("Soviet ") || s == "Netherlands" ? "the " + s : s; };
    // And ours to an ally over the sea, before he has asked: how many, and when, is for the player to say.
    for (int n = 1; n < c.here(); ++n) if (Overseas to; const int most = c.maySend(uint8_t(n), &to)) {
        const auto w = c.weighAlly(c.player, uint8_t(n));
        const Dispatch go = sending(c, to, w, std::min(most, 2));
        Could x;
        x.id = "send:" + std::to_string(n), x.days = go.ashore.empty() ? 14 : std::max(1, go.ashore[0] - c.hour / 24);
        x.title = "Send divisions to " + landOf(uint8_t(n));
        x.text = (w.there >= 10 ? std::to_string(w.there / 10) + " of our divisions are there already. " : std::string("None of our divisions is there yet. ")) + std::to_string(most) + (most == 1 ? " trained division could go." : " trained divisions could go.") + " " + go.way + ".";
        x.price = "You say how many go, and under whose command.";
        out.push_back(std::move(x));
    }
    for (auto& f : c.overseas) if (f.nation == c.player && f.begun() && !f.over && !c.nations[f.host].fallen && !c.maySend(f.host)) {
        Could x;                                                // they are under way: how it stands, and how many more
        x.id = "send:" + std::to_string(int(f.host)), x.days = 1, x.title = "Our divisions for " + landOf(f.host);
        x.text = f.agreed ? std::to_string(f.agreed) + (f.agreed == 1 ? " has" : " have") + " still to sail." : "All that were promised have sailed.", x.price = "Who is there, who is on the way, and how many more go.";
        out.push_back(std::move(x));
    }
    // Any ally who has a front with our enemy: that he attacks by a day. offensive.cpp
    for (int n = 1; n < c.here(); ++n) if (const uint8_t ally = uint8_t(n); c.mayAsk(ally)) for (int days : {21, 49}) {
        Could x;
        x.id = "attack:" + std::to_string(n) + ":" + std::to_string(days), x.days = 2, x.title = "Ask " + c.city(ally) + " to attack by " + calendar::words(c.hour / 24 + days);
        if (const auto p = c.offensive(ally)) x.text = "Its staff is studying the front " + c.beside(p.s.place) + ". " + upper(c.because(p, p.u.all() >= 500)) + ".";
        x.price = "It answers in two days with a day and a place, or says why not. It may want us to attack too. After that we cannot ask again for four weeks.";
        out.push_back(std::move(x));
    }
    if (c.mayExercise()) {
        Could x;
        x.id = "drill:0", x.days = 35, x.title = "Hold manoeuvres", x.point = true;
        x.text = "Choose a place. The nearest divisions, six at most, come there by rail and on foot, train together for three weeks and go home again. Each division goes once in ten months.";
        x.price = "They fight some 5 % better afterwards and use up shells. A neighbour within 80 km takes note. If war breaks out meanwhile, they are far from their depots.";
        out.push_back(std::move(x));
    }
    if (c.mayFortify()) {
        Could x;
        x.id = "dig:0", x.days = 100, x.title = "Fortify part of the border", x.point = true;
        x.text = "Choose a place in our own country, no farther than forty kilometres from a border. For a hundred days builders and soldiers dig there, for twenty-six kilometres round it: trenches, wire, and concrete at the crossroads. The works stay.";
        x.price = "Whoever attacks there later runs into them. For half a year we build fewer guns and raise our divisions a little later, and the neighbour is on his guard.";
        out.push_back(std::move(x));
    }
    if (c.mayVisit()) {
        Could x;
        x.id = "visit:0", x.days = 14, x.title = "Send ships on a visit", x.point = true;
        x.text = "Choose a harbour abroad. The nearest cruiser or battleship that can be spared sails there, lies in the harbour for five days, with flags and open gangways, and comes home.";
        x.price = "That country trusts us a little more, the more the less it did before. Whoever is asking something of it just then will not like to see us there. If war breaks out meanwhile, she is where she is.";
        out.push_back(std::move(x));
    }
    for (int r : k.s.may()) {
        const auto& a = k.d.acts[size_t(r)];
        const int days = k.s.leadOf(r);
        Memo m = paper(c, k, {r, k.v.day + days}, false);
        Could x;
        x.id = "do:" + a.id, x.title = m.title, x.text = m.text, x.days = days;
        x.price = a.what == states::Row::Choose ? "There is more than one way. The paper sets them out." : m.answers.empty() ? "" : m.answers[0].price;
        if (a.what != states::Row::Choose && !m.answers.empty()) x.word = m.answers[0].word;
        if (a.what != states::Row::Choose && !m.answers.empty()) x.signs = m.answers[0].signs;           // what it brings and costs, in numbers
        out.push_back(std::move(x));
    }
    return out;
}
bool undertake(Campaign& c, const std::string& id, std::string* why) {
    auto no = [&](const char* w) { if (why) *why = w; return false; };
    if (!Campaign::playerDecides || !c.cabinets) return no("Your government decides this.");
    const auto& d = *c.cabinets.data;
    const size_t colon = id.find(':');
    if (colon == std::string::npos) return no("That is not possible any more.");
    const std::string what = id.substr(0, colon), of = id.substr(colon + 1);
    if (what == "attack") {                                     // "attack:NATION:DAYS"
        const size_t second = of.find(':');
        return second == std::string::npos ? no("That is not possible any more.") : c.askAttack(uint8_t(std::atoi(of.c_str())), c.hour + 24 * std::clamp(std::atoi(of.c_str() + second + 1), 0, 365), why);
    }
    if (what == "send") {                                       // "send:NATION:MANY"
        const size_t second = of.find(':');
        const int many = second == std::string::npos ? -1 : std::atoi(of.c_str() + second + 1);
        return (many == 0 ? c.keepHome(uint8_t(std::atoi(of.c_str()))) : c.sendTo(uint8_t(std::atoi(of.c_str())), many)) || no("They cannot go now.");
    }
    if (what == "more") return c.beg(uint8_t(std::atoi(of.c_str())), Overseas::More, -1, -1, why);
    if (what == "place") {                                      // "place:NATION:SQUARE"
        const size_t second = of.find(':');
        const uint8_t ally = uint8_t(std::atoi(of.c_str()));
        const auto ends = second == std::string::npos ? std::vector<int32_t>{} : c.around(ally, std::atoi(of.c_str() + second + 1));
        return ends.empty() ? no("Choose a place on our border or front.") : c.beg(ally, Overseas::Place, ends[0], ends[1], why);
    }
    if (what == "step") return c.cabinets.states.begin(d.step(of)) || no("It is no longer possible: something it depends on has changed.");
    if (what == "leave") return c.cabinets.states.leave(d.path(of)) || no("We are not on that path.");
    if (what == "drill") {                                      // "drill:0:SQUARE"
        const size_t second = of.find(':');
        return second == std::string::npos ? no("Choose a place in our country.") : c.exercise(std::atoi(of.c_str() + second + 1), why);
    }
    if (what == "dig" || what == "visit") {                     // "dig:0:SQUARE", "visit:0:SQUARE"
        const size_t second = of.find(':');
        const int cell = second == std::string::npos ? -1 : std::atoi(of.c_str() + second + 1);
        if (cell < 0 || size_t(cell) >= c.ground->size()) return no(what == "dig" ? "Choose a place in our own country." : "Choose a harbour abroad.");
        return what == "dig" ? c.fortify(cell, why) : c.sendVisit(c.ground->mapX(cell), c.ground->mapY(cell), why);
    }
    if (what == "do") return c.cabinets.states.undertake(d.row(of)) || no("It is no longer possible: something it depends on has changed.");
    const int q = d.question(of);
    return (q >= 0 && c.cabinets.states.step(q, what == "mobilise" ? 4 : 3)) || no("The crisis is over, or the men have been called up already.");
}

bool sign(Campaign& c, const std::string& id, int answer) {
    if (!Campaign::playerDecides || !c.cabinets) return false;
    const auto& d = *c.cabinets.data;
    for (auto& f : c.overseas) if (f.nation == c.player && f.wants > 0 && "ally:" + std::to_string(int(f.host)) + ":" + std::to_string(f.until) == id) return c.agree(f.host, answer == 0);
    if (const auto b = c.cabinets.states.before(); b.matter >= 0 && "matter:" + d.matters[size_t(b.matter)].id + ":" + std::to_string(b.due) == id) {
        int which = -1, n = 0;                                  // those that wait for the books of his country are not on the paper
        for (size_t i = 0; i < d.matters[size_t(b.matter)].answers.size(); ++i) if (c.cabinets.states.offered(b.matter, int(i)) && n++ == answer) which = int(i);
        c.cabinets.states.settle(b.matter, which);
        return true;
    }
    if (id.starts_with("inward:")) return "inward:" + std::to_string(int(c.inward.host)) + ":" + std::to_string(c.inward.since) == id && c.goesIn(answer);
    if (id.starts_with("side:")) { if (!c.choice() || answer < 0 || answer > 1) return false; c.choose(answer == 1); return true; }
    if (id.starts_with("hold:")) {
        for (auto& h : c.affairs.holds) if (h.by == c.cabinets.power[c.player] && !h.asked && "hold:" + std::to_string(int(h.of)) + ":" + std::to_string(h.since) == id) {
            if (answer < 0 || answer > 3) return false;
            if (int(h.rule) == answer) h.asked = true; else c.administer(c.cabinets.nation[size_t(h.of)], peace::Hold::Rule(answer));
            return true;
        }
        return false;
    }
    if (id.starts_with("deal:")) {
        for (auto& t : c.cabinets.states.talks()) if (!t.said && t.deal.to == c.cabinets.power[c.player] && "deal:" + std::to_string(t.id) + ":" + std::to_string(t.due) == id) {
            const states::Deal d = t.deal;
            c.cabinets.states.show(c.view());
            if (!c.cabinets.states.reply(t.id, answer == 0)) return false;
            if (answer == 2) c.cabinets.states.propose({states::Deal::Pact, d.to, d.by});
            return true;
        }
        return false;
    }
    for (auto& a : c.asks()) if ("act:" + d.acts[size_t(a.row)].id + ":" + std::to_string(a.due) == id) {
        if (d.acts[size_t(a.row)].what == states::Row::Choose) {
            const auto l = c.cabinets.states.offers(a.row);
            if (answer < 0 || answer > int(l.size())) return false;
            if (answer < int(l.size())) c.cabinets.states.choose(a.row, l[size_t(answer)]);
            c.answer(a.row, answer < int(l.size()) ? states::Reply::Go : states::Reply::Later, kLater);
            return true;
        }
        if (c.cabinets.states.own(a.row)) { if (answer) c.cabinets.states.stop(a.row); else c.answer(a.row, states::Reply::Go); return true; }
        if (answer == 0) c.answer(a.row, states::Reply::Go);    // done on its day all the same: the preparation takes as long whether he signs early or late
        if (answer == 1) c.cabinets.states.middle(a.row);
        if (answer == 2) c.answer(a.row, states::Reply::No);
        return true;
    }
    static const char* const kind[] = {"day", "offer", "back", "terms", "stand", "raise", "host", "sue", "case", "answer"};
    for (auto& a : c.cabinets.states.choices()) if ("order:" + d.questions[size_t(a.question)].id + ":" + kind[a.kind] + ":" + std::to_string(a.due) == id) {
        if (a.kind == States::Choice::Case && answer > 0) {
            int n = 0;
            for (auto [question, rung] : c.cabinets.states.steps()) if (question == a.question && ++n == answer) return c.cabinets.states.step(question, rung);
            return false;
        }
        // To the table at once, and not with the next morning.
        if (c.affairs && ((a.kind == States::Choice::Sue && answer == 0) || (a.kind == States::Choice::Terms && answer == 1))) {
            const int me = c.cabinets.power[c.player], loser = a.kind == States::Choice::Sue ? me : a.with, victor = a.kind == States::Choice::Sue ? a.with : me;
            if (c.cabinets.states.ending(loser, victor).kind != states::Data::Ending::Arms && c.openTable(c.cabinets.nation[size_t(loser)], c.cabinets.nation[size_t(victor)])) { c.cabinets.states.seated(loser); return true; }
        }
        if (a.kind == States::Choice::Stand && answer == 1 && !c.cabinets.states.waited(a.question)) c.cabinets.states.wait(a.question);
        else c.cabinets.states.order(a.question, a.kind, answer == 0);
        return true;
    }
    return false;
}
}  // namespace campaign
