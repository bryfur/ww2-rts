#include "chancellery.hpp"
#include "nation/speech.hpp"
#include "calendar.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>

namespace campaign {
namespace {
using states::States;
constexpr int kLater = 90;                                      // days "not yet" puts an act off. Ours: a season
std::string thousands(int64_t v) { std::string s = std::to_string(v); for (int i = int(s.size()) - 3; i > 0; i -= 3) s.insert(size_t(i), ","); return s; }
std::string listed(const std::vector<std::string>& l) { std::string s; for (size_t i = 0; i < l.size(); ++i) s += (!i ? "" : i + 1 == l.size() ? " and " : ", ") + l[i]; return s; }
std::string upper(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32); return s; }
std::string low(std::string s) { if (s.size() > 4 && s.compare(0, 4, "The ") == 0) s[0] = 't'; return s; }

struct Desk {
    const Campaign& c;
    const states::Data& d;
    const States& s;
    int me;
    states::View v;
    int16_t claims(int question) const { return d.questions[size_t(question)].claimant >= 0 ? int16_t(d.questions[size_t(question)].claimant) : int16_t(me); }

    // Whoever does more than protest, and whose land it is, by our diplomats: the most dangerous first, never more than three. One paragraph: the sheet has to fit a small screen.
    std::string missions(int question, bool now, std::vector<int>& who) const {
        struct Line { int weight, power; std::string text; };
        std::vector<Line> l;
        std::vector<std::string> words;
        const int target = d.questions[size_t(question)].target;
        for (int p = 0; p < int(d.powers.size()); ++p) if (p != me && c.cabinets.nation[size_t(p)] && !v.side[p].beaten) {
            const States::Report r = now ? s.report(p, question) : s.forecast(p, question);
            if (r.stand == 1 && p != target) words.push_back(the(p));
            if (r.stand < 2 && p != target) continue;
            static const char* const sure[] = {" (a guess).", " (likely).", "."};
            l.push_back({r.stand * 1000 + (p == target ? 500 : 0) + d.powers[size_t(p)].weight, p, r.text.substr(0, r.text.find_last_not_of('.') + 1) + sure[r.sure]});
        }
        std::stable_sort(l.begin(), l.end(), [](auto& a, auto& b) { return a.weight > b.weight; });
        if (l.size() > 3) l.resize(3);
        if (words.size() > 3) words.resize(3), words.back() = "others";
        std::string t = l.empty() ? "" : "Our missions report:";
        for (auto& x : l) t += " " + x.text, who.push_back(x.power);
        if (!words.empty()) t += (t.empty() ? "" : " ") + (t.empty() ? "Our missions expect no more than words, from " + listed(words) : upper(listed(words)) + (words.size() == 1 ? " protests" : " protest")) + ".";
        return t.empty() ? "Our missions expect no more than words." : t;
    }
    const Country* books() const { return c.books(c.player); }
    // What we have, and what they could have, as our own staff counts it: in divisions of full strength, thirty days after an order.
    std::string army(const std::vector<int>& who) const {
        std::vector<std::string> l = {"we could have " + std::to_string(v.side[me].day30 / 10) + " in the field"};
        for (int p : who) if (l.size() < 4 && !v.side[p].beaten && v.side[p].day30 >= 10) l.push_back(the(p) + " " + std::to_string(v.side[p].day30 * d.powers[size_t(me)].sees / 1000));
        const std::string all = " Thirty days after an order " + listed(l) + ".";
        if (!books()) {                                         // no economy is kept for this state: then what stands on the map
            int n = 0;
            int64_t men = 0;
            for (auto& u : c.units) if (u.nation == c.player && !u.gone_()) men += u.men, n += c.types[size_t(u.type)].kind != Type::Fortress;
            return "The army has " + std::to_string(n) + " divisions and brigades with " + thousands(men / 1000 * 1000) + " men." + all;
        }
        const nation::Economy& e = books()->economy;
        const auto us = nation::might(e);
        const auto now = e.now();
        int raising = 0;
        for (auto& f : e.formations()) if (const auto& type = e.data->types[size_t(f.type)]; f.stage == nation::Formation::Forming && type.division && !type.wave) ++raising;
        int64_t shells = 0;
        for (int64_t k : now.shellStock) shells += k;
        std::string t = "The army has " + std::to_string(us.divisions) + " divisions, worth " + std::to_string(us.fit) + " full ones" + (raising ? ", and raises " + std::to_string(raising) + " more" : "") + "; " + thousands(shells / 1000000 * 1000) + " t of shells"
            + (now.led && now.led < 950 ? "; " + std::to_string(now.led / 10) + " of every hundred officers it needs" : "") + ".";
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
        return l.empty() ? "" : " " + upper(listed(l)) + (l.size() == 1 ? " trusts" : " trust") + " us less for it.";
    }
    std::string the(int p) const { const std::string& n = d.powers[size_t(p)].name; return n.starts_with("United ") || n.starts_with("Soviet ") || n == "Netherlands" ? "the " + n : n; }
    // What an answer does, in the words of his staffs: the paper names whatever the program reckons with.
    std::string does(const std::vector<states::Effect>& effects) const {
        using E = states::Effect;
        std::string t;
        auto time = [](const E& e) { return e.quarters == 4 ? std::string(" for a year") : e.quarters == 8 ? " for two years" : e.quarters == 12 ? " for three years" : e.quarters ? " for " + std::to_string(e.quarters * 3) + " months" : ""; };
        auto more = [](int n) { return std::to_string(std::abs(n)) + (n > 0 ? " parts in a hundred more" : " parts in a hundred less"); };
        for (auto& e : effects) {
        const size_t before = t.size();
        switch (e.kind) {
        case E::Wait: t += " It comes back in " + std::to_string(e.value) + " days."; break;
        case E::Instead: t += " This, and not the other."; break;
        case E::Pace: t += " " + upper(the(e.a)) + " raises its divisions " + std::to_string(std::abs(e.value)) + " parts in a hundred " + (e.value > 0 ? "faster" : "more slowly") + time(e) + "."; break;
        case E::Word: t += " We are bound to " + the(e.a) + " more firmly than now, and the others will reckon with it."; break;
        case E::Press: t += " " + upper(the(e.a)) + " will stand alone when it is asked for something."; break;
        case E::Alarm: t += " " + upper(the(e.a)) + (e.value > 0 ? " trusts us less." : " trusts us more."); break;
        case E::Will: t += e.value > 0 ? " The country will stand firmer." : " The country will stand less firmly in a crisis."; break;
        case E::Offer: t += e.value > 0 ? " Moscow will find it easier to choose us." : " Moscow will find it harder to choose us."; break;
        case E::Done: t += " " + d.acts[size_t(e.a)].text + "."; break;
        case E::Call: t += e.value >= 3 ? " Everybody is called up." : e.value == 2 ? " A part of the reservists is called up." : " The border is manned."; break;
        case E::Dial: {
            static const std::pair<const char*, const char*> names[] = {{"floor.tanks", "Works for tanks"}, {"floor.planes", "Works for aircraft"}, {"floor.guns", "Works for guns"}, {"floor.ammo", "Works for shells"}, {"floor.trucks", "Works for lorries"}, {"floor.ships", "Yards"},
                {"steel.tanks", "Steel for tanks"}, {"steel.planes", "Metal for aircraft"}, {"steel.ammo", "Steel for shells"}, {"steel.guns", "Steel for guns"}, {"invest.floor", "New workshops"}, {"abroad.arms", "Weapons from abroad"}, {"comb", "Workers moved to the arms works"}, {"protect", "Skilled men kept from the army"}, {"spares", "Engines and spare parts"}, {"callup.army", "Recruits for the army"}, {"mix.leo45", "Modern bombers"}, {"mix.ms406", "Modern fighters"}, {"mix.b210", "Bloch 210 bombers"}, {"freeexport", "Exports sold for free currency"}, {"steel.civil", "Steel for civil trades"}};
            const std::string key = e.key.substr(e.key[0] == '=');
            std::string name = key;
            for (auto& [id, word] : names) if (key == id) name = word;
            if (key == "week") { t += " Men work " + std::to_string(e.value) + " hours a week" + time(e) + "."; break; }
            if (key == "money") { t += " Our money keeps " + (e.value >= 1000 ? std::string("its worth in gold") : std::to_string(e.value / 10) + " parts in a hundred of its worth in gold") + time(e) + "."; break; }
            t += " " + name + ": " + (e.key[0] == '=' ? "a share of the works of their own" : more(e.value - 100)) + time(e) + ".";
        }
        }
        if (e.in && t.size() > before) t += " That begins in " + std::to_string(e.in * 3) + " months.";
        }
        return t;
    }
    std::string back(const std::string& him) const { return " Then we demand that " + him + " goes back within four days, and it may come to war."; }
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
    const std::string& s = nation::Speech::of(d.countries, d.powers[size_t(me)].id)(day, "government");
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
        if (!k.books()) return std::string("The others arm too.");
        if (then < 0) then = nation::might(nation::project(k.books()->economy, k.books()->economy.policy, kLater, nation::usual(k.books()->economy, k.books()->asked))).fit;
        const int now = nation::might(k.books()->economy).fit;
        return then > now ? "Our army should be as strong as " + std::to_string(then) + " full divisions by then, instead of " + std::to_string(now) + ". The others arm too." : std::string("Our army will not be stronger by then.");
    };
    const auto& r = k.d.acts[size_t(a.row)];
    const bool claims = r.what == states::Row::Claim;
    const states::Data::Text* t = text(k.d, k.me, r.id);
    Memo m;
    m.id = "act:" + r.id + ":" + std::to_string(a.due), m.due = a.due * 24;
    m.title = t ? t->title : claims ? upper(k.d.questions[size_t(r.about[0])].title) : r.text;
    m.text = t ? t->text : k.s.asksFor(a.row) ? upper(office(k.d, k.me, k.v.day)) + " wants this: " + r.text + "." : "It can be done, though nobody has asked for it: " + r.text + ".";
    std::vector<int> who;
    std::string yes = "On " + calendar::words(a.due) + ".", no = claims ? "The claim rests. It is raised again after four to nine months." : "It is asked for again after four to nine months.";
    if (claims) {
        for (int q : r.about) if (!m.placed) m.placed = placeOf(c, q, m.x, m.y);
        for (int q : r.about) m.text += "\n" + k.missions(q, false, who);
        const auto& q = k.d.questions[size_t(r.about[0])];
        if (q.form == states::Question::Demand) {
            yes = "The demand is made on " + calendar::words(a.due) + ", and the day set is " + calendar::words(k.s.daySet(r.about[0], a.due)) + ".";
            if (const int64_t men = k.callable(1); q.days > 10 && men > 1000) yes += " Before that day reservists are called up, " + thousands(men / 1000 * 1000) + " men at first.";
        } else if (q.form == states::Question::March) yes = "The troops march on " + calendar::words(a.due) + "." + (q.target >= 0 ? " If " + k.the(q.target) + " fights, it is war." : "") + (Campaign::playerDecides ? " If somebody names a day by which they have to go back, you will be asked." : "");
        m.text += "\n" + k.army(who);
    } else yes = "Done on " + calendar::words(a.due) + "." + k.does(r.effects);
    yes += k.trust(r.id);
    if (r.what == states::Row::Choose) {                    // several ways, and the one that would be taken without him
        const int first = k.s.would(a.row);
        int n = 0;
        for (int o : k.s.offers(a.row)) { m.answers.push_back({k.d.offers[size_t(o)].text, "On " + calendar::words(a.due) + "."}); if (o == first) m.standing = n; ++n; }
        m.answers.push_back({"Not yet", "It comes back in three months, if there is still something to choose."});
        if (!Campaign::playerDecides) m.text += "\n" + upper(office(k.d, k.me, k.v.day)) + " has decided: " + m.answers[size_t(m.standing)].word + ".", m.answers.clear();
        return m;
    }
    if (full && k.s.own(a.row)) {                               // he has begun it himself, and is not asked again whether he wants to
        m.quiet = true, m.text += "\nYou have begun this. Nobody asked for it.";
        if (Campaign::playerDecides) m.answers = {{"Go on", yes}, {"Stop it", "Nothing happens. It can be begun again any day."}};
        return m;
    }
    // The researchers' word for the way between yes and no stands only where the program knows what it does.
    const bool between = !r.middle.empty() && (!r.middleBooks || k.books());
    if (Campaign::playerDecides) m.answers = {{t && !t->yes.empty() ? t->yes : "Let it go ahead", yes},
        {between && t && !t->later.empty() ? t->later : "Not yet", between ? k.does(r.middle).substr(1) : "It comes back in three months. " + waits()}, {t && !t->no.empty() ? t->no : "No", no}};
    else m.text += "\n" + yes;
    return m;
}
}  // namespace

// An ally over the sea asks for divisions: allies.cpp. Nothing goes without his word.
static Memo plea(const Campaign& c, const Overseas& f) {
    const auto w = c.weighAlly(c.player, f.host);
    const std::string him = c.city(f.host), land = c.nations[f.host].name;
    Memo m;
    m.id = "ally:" + std::to_string(int(f.host)) + ":" + std::to_string(f.until), m.due = f.until, m.standing = 1, m.calm = true;
    m.title = him + " asks for " + (f.wants == 1 ? "a division" : std::to_string(f.wants) + " divisions");
    m.placed = f.place >= 0;
    if (m.placed) m.x = c.ground->mapX(f.place), m.y = c.ground->mapY(f.place);
    std::vector<std::string> names;
    int men = 0, unit = -1;
    for (int i : w.fit) if (int(names.size()) < f.wants && c.types[size_t(c.units[size_t(i)].type)].men >= 9000) names.push_back((std::isdigit(static_cast<unsigned char>(c.units[size_t(i)].name[0])) ? "the " : "") + c.units[size_t(i)].name), men += c.units[size_t(i)].men, unit = unit < 0 ? i : unit;
    m.text = std::string(w.pressed ? "The front in " + land + " is broken, and " + him + " asks for whoever can come." : land + " asks for our troops beside its own.") + (w.there >= 10 ? " " + std::to_string(w.there / 10) + " of our divisions are there." : " None of ours is there yet.");
    const int stay = std::max(0, w.home / 10 - int(names.size()));
    m.text += "\nOur staff would send " + (names.empty() ? std::string("whoever is ready first") : listed(names)) + (men ? ", " + thousands(men / 1000 * 1000) + " men" : "") + ". " + (stay ? std::to_string(stay) + (stay == 1 ? " trained division stays" : " trained divisions stay") : std::string("No other trained division stays")) + " at home, beside " + std::to_string((w.raw + w.forming) / 10) + " that are still in training.";
    std::string yes = "They sail as ships and depots allow";
    if (unit >= 0 && f.place >= 0) if (const auto r = c.considerVoyage(unit, f.quay >= 0 ? f.quay : f.place, true); r.to >= 0) {
        yes = "By " + c.sea.book->ports[size_t(r.to)].name;
        if (r.lands) yes += ", the first ashore about " + std::to_string((r.lands + 23) / 24) + " days after it is called to the quay";
        yes += ". " + (r.men ? "The admirals reckon to lose " + std::to_string(r.men) + " men of a thousand on the way" : std::string("The admirals expect no losses on the way"));
    }
    if (!f.begun()) yes += ". First come the depots: the first division sails in some three weeks";
    m.answers = {{names.size() == 1 ? "Send it" : "Send them", yes + ". They hold a stretch of the front there, and are yours to order about like any others."}, {"Not now", "Nobody sails. " + him + " asks again in two months, or when its front breaks."}};
    return m;
}

std::vector<Memo> memos(const Campaign& c) {
    std::vector<Memo> out;
    if (!c.cabinets || !c.player || c.cabinets.power[c.player] < 0) return out;
    if (Campaign::playerDecides) for (auto& f : c.overseas) if (f.nation == c.player && f.wants > 0) out.push_back(plea(c, f));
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
        for (auto& a : q.answers) m.answers.push_back({a.word, a.price + (a.price.ends_with('.') ? "" : ".") + k.does(a.effects)});
        // What comes without him is not marked as history's: it is what his government would do. Where nothing was decided, that is an answer of its own.
        m.standing = q.star;
        if (q.star < 0) m.standing = int(m.answers.size()), m.answers.push_back({"Leave it as it is", "Nothing changes for now, and nobody asks again."});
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
        m.text = "Its reasons:" + why;
        const auto own = k.s.weigh(t.deal, true);
        m.text += "\n" + upper(office(k.d, k.me, k.v.day)) + (own.yes() ? " would agree." : " would not.");
        n = 0;
        for (auto& x : own.terms) if ((x.weight > 0) == own.yes() && n++ < 2) m.text += " " + x.text + ".";
        m.answers = {{"Agree", k.s.costOf(t.deal)}, {"Say no", "Nothing is signed. It will not ask the same again this year, unless the world changes."}};
        if (t.deal.kind == states::Deal::Alliance || t.deal.kind == states::Deal::AskWord) if (!k.s.pact(k.me, t.deal.by)) m.answers.push_back({"Offer a pact not to attack each other instead", "It answers within some days. We would not have to fight for it."});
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
            m.text = victim.empty() ? upper(him) + " stays where it has marched, in spite of the day that was named." : upper(him) + " has attacked " + victim + (crisis.moved < k.v.day ? " on " + calendar::words(crisis.moved) : " today") + ".";
            m.text += (word ? " We have promised " + victim + " to stand by it." : " We have promised nobody anything here.") + std::string(t ? " " + t->text : "");
            m.text += "\n" + k.missions(a.question, true, who) + "\n" + k.army(who);
            m.text += "\n" + upper(office(k.d, k.me, k.v.day)) + " will declare war on " + calendar::words(a.due) + " if nothing else is ordered.";
            m.answers = {{word ? "Stand by our word" : "Declare war", "We are at war with " + him + " from " + calendar::words(a.due) + "."}};
            if (!k.s.waited(a.question)) m.answers.push_back({"Wait three days", word ? upper(victim) + " fights without us until then, and for half a year our word counts for less everywhere." : "They may still go back. " + (victim.empty() ? std::string("The others see that we hesitate.") : upper(victim) + " fights without us until then.")});
            m.answers.push_back({"Stay out", word ? "No war for us. Our word is broken: for half a year nobody will rely on another, and " + victim + " never again." : "No war for us."});
            if (!Campaign::playerDecides) m.text += "\n" + upper(office(k.d, k.me, k.v.day)) + " has decided: " + m.answers[0].word + ".", m.answers.clear();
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
            m.text = talks && !victim.empty() ? upper(him) + " wants of " + victim + ": " + low(q.title) + (crisis.stage == States::Talks ? ". The day it has set is " + calendar::words(crisis.due) + "." : ".") : upper(him) + " has marched: " + low(q.title) + ".";
            if (word) m.text += " We have promised " + victim + " to stand by it.";
            else if (q.target < 0) m.text += " We have signed that this shall not be.";
            if (t) m.text += " " + t->text;
            m.text += "\n" + k.missions(a.question, true, who) + "\n" + k.army(who);
            m.answers = {{a.rung >= 2 ? "Man the border" : a.rung == 1 ? "Protest" : "Say nothing yet", upper(office(k.d, k.me, k.v.day)) + " means to go no further for now. If things grow worse, you are asked again."}};
            for (auto [question, rung] : k.s.steps()) if (question == a.question) {
                const int64_t men = k.callable(rung >= 4 ? 99 : 1);
                m.answers.push_back({rung >= 4 ? "Mobilise" : "Call up reservists", (men > 1000 ? thousands(men / 1000 * 1000) + " men leave their work. " : std::string()) + upper(him) + " will see it, and may call up more of its own." + (rung >= 4 && !talks ? k.back(him) : "")});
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
            m.title = (t ? t->title : host ? "A conference?" : all ? "General mobilisation" : "Reservists to the frontier") + ": " + low(q.title);
            m.text = talks && !victim.empty() ? upper(him) + " wants of " + victim + ": " + low(q.title) + (crisis.stage == States::Talks ? ". The day it has set is " + calendar::words(crisis.due) + "." : ".") : upper(him) + " has marched: " + low(q.title) + ".";
            if (word) m.text += " We have promised " + victim + " to stand by it.";
            if (t) m.text += " " + t->text;
            m.text += "\n" + k.missions(a.question, true, who) + "\n" + k.army(who);
            if (host) m.answers = {{t && !t->yes.empty() ? t->yes : "Invite them", "The day set does not count while they sit. The conference will offer a part of what is asked, and " + victim + " will be told to accept it."},
                                   {t && !t->no.empty() ? t->no : "Do not", "The day set stands. Nobody else may offer a table."}};
            else {
                const int64_t men = k.callable(all ? 99 : 1);
                m.answers = {{t && !t->yes.empty() ? t->yes : "Call them up", (men > 1000 ? thousands(men / 1000 * 1000) + " men leave their work, most of them within two weeks. " : std::string()) + upper(him) + " will see it, and so will " + (victim.empty() ? "the others" : victim) + "." + (all && !talks ? k.back(him) : "")},
                             {t && !t->no.empty() ? t->no : "Do not", std::string(all ? "Whoever is under arms stays there; nobody else is called." : "We man the border and call nobody.") + " Everybody will see that we go no further" + (word ? ", " + victim + " first." : ".")}};
            }
            m.text += "\n" + upper(office(k.d, k.me, k.v.day)) + (host ? " will send the invitation" : all ? " will mobilise" : " will call them up") + " on " + calendar::words(a.due) + " if nothing else is ordered.";
            if (!Campaign::playerDecides) m.answers.clear();
            out.push_back(std::move(m));
            continue;
        }
        if (a.kind == States::Choice::Sue) {                    // his own government would ask the enemy for terms
            const std::string him = k.the(a.with);
            auto ending = states::Data::Ending::Title;
            bool word = false;
            if (size_t(a.question) >= k.d.table) for (auto& e : k.d.endings) if ((e.victor < 0 || e.victor == a.with) && (e.loser < 0 || e.loser == k.me) && e.kind != states::Data::Ending::Title) { ending = e.kind, word = !e.bound.empty() && k.s.holds(e.bound); break; }
            const states::Data::Text* t = text(k.d, k.me, "order.sue");
            const auto& side = k.v.side[k.me];
            Memo m;
            m.id = "order:" + q.id + ":sue:" + std::to_string(a.due), m.due = a.due * 24, m.standing = 0;
            m.title = t ? t->title : "Ask " + him + " for terms?";
            m.text = "Of every hundred men who were called up " + std::to_string(side.lost / 10) + " are dead, taken or gone" + (side.capital ? "" : ", and the capital is lost") + ". " + std::to_string(side.land / 10) + " parts in a hundred of the country are in the enemy's hands." + (word ? " We have given our word not to make peace alone." : "") + (t ? " " + t->text : "");
            m.text += "\n" + upper(office(k.d, k.me, k.v.day)) + " will ask on " + calendar::words(a.due) + " if nothing else is ordered.";
            m.answers = {{"Ask for terms", ending == states::Data::Ending::Title ? "Peace, and " + him + " gets what it asked for: " + low(q.title) + "." : ending == states::Data::Ending::Truce ? "The shooting stops. Each stays where he stands, our army goes home, and the war is over for us." : "Our army lays down its arms and goes into captivity, and the country is occupied. The war is over for us."},
                         {"Fight on", "The army fights with what it has. The question comes back in two weeks."}};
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
            if (size_t(a.question) >= k.d.table) for (auto& e : k.d.endings) if ((e.victor < 0 || e.victor == k.me) && (e.loser < 0 || e.loser == a.with) && e.kind != states::Data::Ending::Title) { ending = e.kind; break; }
            m.title = upper(with) + " asks for terms", m.text = t ? t->text : upper(with) + " asks on what terms the fighting may end.";
            int64_t men = 0;
            int left = 0;
            if (const uint8_t n = c.cabinets.nation[size_t(a.with)]) for (auto& r : c.sightings(c.player)) if (r.nation == n) ++left, men += r.men;
            if (left) m.text += "\nWe still know of " + std::to_string(left) + " of its divisions" + (men > 1000 ? ", with some " + thousands(men / 1000 * 1000) + " men." : ".");
            m.answers = {{"Fight on", "The war goes on. It may ask again after some weeks."},
                         {"Grant them", ending == states::Data::Ending::Title ? "Peace, for this: " + low(q.title) + ". The rest of the country is left alone."
                                        : ending == states::Data::Ending::Arms ? "Its army lays down its arms and goes into captivity, and we occupy the country. Its government may go on abroad."
                                                                               : "An armistice. Each stays where he stands, and its army goes home."}};
            if (!Campaign::playerDecides) m.text += "\n" + upper(office(k.d, k.me, k.v.day)) + " has decided: " + m.answers[size_t(m.standing)].word + ".", m.answers.clear();
            out.push_back(std::move(m));
            continue;
        }
        std::vector<int> who;
        const std::string says = k.missions(a.question, true, who), rests = "The reservists go home. The others have seen it. It can be raised again after four to nine months.";
        if (a.kind == States::Choice::Day) {
            m.title = (t ? t->title : std::string("The day has come")) + ": " + low(q.title);
            m.text = (t ? t->text : upper(target) + " has not given way. The day we have set is " + calendar::words(a.due) + ".") + "\n" + says + "\n" + k.army(who);
            m.answers = {{"March on that day", "It is war with " + target + ", and with everybody who stands by it."}, {"Let the claim rest", rests}};
        } else if (a.kind == States::Choice::Offer) {
            m.title = (t ? t->title : std::string("What the conference offers")) + ": " + low(q.title);
            m.text = (t ? t->text : upper(target) + " accepts what the conference " + (with.empty() ? "" : "called by " + with + " ") + "offers.") + "\n" + says + "\n" + k.army(who);
            m.answers = {{"March all the same", "It is war with " + target + " in spite of an offer that it has accepted. Nobody abroad will find an excuse for that."},
                         {"Accept", q.gives.empty() ? "What was asked is given, without a shot." : "The land is handed over" + (q.zones ? " within " + k.days(q.zones) : std::string(" at once")) + ", without a shot." + (q.signs ? " We sign that this is all we ask." : "")}};
        } else if (a.kind == States::Choice::Back) {
            m.title = upper(with) + " demands that we go back";
            m.text = (t ? t->text : upper(with) + " has mobilised and gives us until " + calendar::words(a.due) + " to withdraw our troops.") + "\n" + says + "\n" + k.army(who);
            m.answers = {{"Stay", "If they mean it, it is war within a week."}, {"Go back", "The troops march back. " + rests}};
        }
        if (!Campaign::playerDecides) m.text += "\n" + upper(office(k.d, k.me, k.v.day)) + " has decided: " + m.answers[size_t(m.standing)].word + ".", m.answers.clear();
        out.push_back(std::move(m));
    }
    return out;
}

std::string outcome(const Campaign& c, int row) {
    if (!c.cabinets || row < 0 || !c.player || c.cabinets.power[c.player] < 0) return "";
    const auto& r = c.cabinets.data->acts[size_t(row)];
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
        x.text = (crisis.limit && rung >= crisis.limit ? "Our government wanted it, and was told no. " : "Our government does not want it. ") + k.missions(q, true, who);
        x.price = (men > 1000 ? thousands(men / 1000 * 1000) + " men leave their work. " : std::string()) + upper(k.the(crisis.claimant)) + " will see it, and may call up more of its own." + (rung >= 4 && crisis.stage == States::Marched ? k.back(k.the(crisis.claimant)) : "");
        out.push_back(std::move(x));
    }
    // Allies over the sea, who could send troops or have some here: allies.cpp. The answer comes in two days.
    for (int n = 1; n < kNations; ++n) if (const uint8_t ally = uint8_t(n); c.mayBeg(ally, Overseas::More) || c.mayBeg(ally, Overseas::Place)) {
        const std::string him = c.city(ally), id = std::to_string(n);
        const Overseas* f = c.force(ally, c.player);
        int there = 0, way = f ? int(f->bound.size()) : 0;
        for (auto& u : c.units) if (u.nation == ally && c.types[size_t(u.type)].men >= 9000) if (const int k = c.guest(u); k >= 0) there += c.overseas[size_t(k)].host == c.player;
        if (c.mayBeg(ally, Overseas::More)) {
            Could x;
            x.id = "more:" + id, x.days = 2, x.title = "Ask " + him + " for more divisions";
            x.text = there || way ? std::to_string(there) + " of its divisions " + (there == 1 ? "is" : "are") + " with us" + (way ? ", and " + std::to_string(way) + (way == 1 ? " is" : " are") + " told off to come" : "") + "." : "None of its divisions is with us.";
            if (f && f->hq >= 0 && f->why != Overseas::Sends) x.text += " It sends no more just now: " + std::string(words(f->why)) + ".";
            x.price = "It answers in two days, and what it promises it means to keep. It will not be asked the same again for two months, unless our front breaks.";
            out.push_back(std::move(x));
        }
        if (c.mayBeg(ally, Overseas::Place)) {
            Could x;
            x.id = "place:" + id, x.days = 2, x.title = "Give " + him + "'s army a stretch of our front", x.point = true;
            x.text = "The " + c.hqs[size_t(f->hq)].name + " stands " + (f->from >= 0 && f->to >= 0 ? "from " + c.place(f->from) + " to " + c.place(f->to) : "near " + c.place(c.hqs[size_t(f->hq)].cell)) + ". Point at another place of our border or front.";
            x.price = "It answers in two days. It will not go far from its harbours, and takes no more than it can hold.";
            out.push_back(std::move(x));
        }
    }
    // Any ally who has a front with our enemy: that he attacks by a day. offensive.cpp
    for (int n = 1; n < kNations; ++n) if (const uint8_t ally = uint8_t(n); c.mayAsk(ally)) for (int days : {21, 49}) {
        Could x;
        x.id = "attack:" + std::to_string(n) + ":" + std::to_string(days), x.days = 2, x.title = "Ask " + c.city(ally) + " to attack by " + calendar::words(c.hour / 24 + days);
        if (const auto p = c.offensive(ally)) x.text = "Its staff looks at the front " + c.beside(p.s.place) + ". " + upper(c.because(p, p.u.all() >= 500)) + ".";
        x.price = "It answers in two days, with a day and a place, or says why not. It may ask that we attack too. It will not be asked the same again for four weeks.";
        out.push_back(std::move(x));
    }
    for (int r : k.s.may()) {
        const auto& a = k.d.acts[size_t(r)];
        const int days = k.s.leadOf(r);
        Memo m = paper(c, k, {r, k.v.day + days}, false);
        Could x;
        x.id = "do:" + a.id, x.title = m.title, x.text = m.text, x.days = days;
        x.price = a.what == states::Row::Choose ? "There is more than one way: the paper has them." : m.answers.empty() ? "" : m.answers[0].price;
        out.push_back(std::move(x));
    }
    return out;
}
bool undertake(Campaign& c, const std::string& id, std::string* why) {
    auto no = [&](const char* w) { if (why) *why = w; return false; };
    if (!Campaign::playerDecides || !c.cabinets) return no("The government decides this.");
    const auto& d = *c.cabinets.data;
    const size_t colon = id.find(':');
    if (colon == std::string::npos) return no("There is no such thing to do.");
    const std::string what = id.substr(0, colon), of = id.substr(colon + 1);
    if (what == "attack") {                                     // "attack:NATION:DAYS"
        const size_t second = of.find(':');
        return second == std::string::npos ? no("There is no such thing to do.") : c.askAttack(uint8_t(std::atoi(of.c_str())), c.hour + 24 * std::clamp(std::atoi(of.c_str() + second + 1), 0, 365), why);
    }
    if (what == "more") return c.beg(uint8_t(std::atoi(of.c_str())), Overseas::More, -1, -1, why);
    if (what == "place") {                                      // "place:NATION:SQUARE"
        const size_t second = of.find(':');
        const uint8_t ally = uint8_t(std::atoi(of.c_str()));
        const auto ends = second == std::string::npos ? std::vector<int32_t>{} : c.around(ally, std::atoi(of.c_str() + second + 1));
        return ends.empty() ? no("Point at a place of our border or front.") : c.beg(ally, Overseas::Place, ends[0], ends[1], why);
    }
    if (what == "do") return c.cabinets.states.undertake(d.row(of)) || no("It cannot be done any more: something it needs has changed.");
    const int q = d.question(of);
    return (q >= 0 && c.cabinets.states.step(q, what == "mobilise" ? 4 : 3)) || no("That crisis is over, or the men are called up already.");
}

bool sign(Campaign& c, const std::string& id, int answer) {
    if (!Campaign::playerDecides || !c.cabinets) return false;
    const auto& d = *c.cabinets.data;
    for (auto& f : c.overseas) if (f.nation == c.player && f.wants > 0 && "ally:" + std::to_string(int(f.host)) + ":" + std::to_string(f.until) == id) return c.agree(f.host, answer == 0);
    if (const auto b = c.cabinets.states.before(); b.matter >= 0 && "matter:" + d.matters[size_t(b.matter)].id + ":" + std::to_string(b.due) == id) {
        c.cabinets.states.settle(b.matter, answer < int(d.matters[size_t(b.matter)].answers.size()) ? answer : -1);
        return true;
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
    static const char* const kind[] = {"day", "offer", "back", "terms", "stand", "raise", "host", "sue", "case"};
    for (auto& a : c.cabinets.states.choices()) if ("order:" + d.questions[size_t(a.question)].id + ":" + kind[a.kind] + ":" + std::to_string(a.due) == id) {
        if (a.kind == States::Choice::Case && answer > 0) {
            int n = 0;
            for (auto [question, rung] : c.cabinets.states.steps()) if (question == a.question && ++n == answer) return c.cabinets.states.step(question, rung);
            return false;
        }
        if (a.kind == States::Choice::Stand && answer == 1 && !c.cabinets.states.waited(a.question)) c.cabinets.states.wait(a.question);
        else c.cabinets.states.order(a.question, a.kind, answer == 0);
        return true;
    }
    return false;
}
}  // namespace campaign
