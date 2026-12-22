#include "chancellery.hpp"
#include "calendar.hpp"
#include <algorithm>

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

    // Whoever does more than protest, by our diplomats, the most dangerous first; never more than five lines.
    std::string missions(int question, bool now, std::vector<int>& who) const {
        std::vector<std::pair<int, std::string>> l;
        for (int p = 0; p < int(d.powers.size()); ++p) if (p != me && c.cabinets.nation[size_t(p)]) {
            const States::Report r = now ? s.report(p, question) : s.forecast(p, question);
            if (r.stand < 1 && p != d.questions[size_t(question)].target) continue;
            static const char* const sure[] = {" That is a guess.", " That is likely.", ""};
            l.push_back({r.stand * 100 + (p == d.questions[size_t(question)].target ? 50 : 0) + d.powers[size_t(p)].weight / 100, r.text + sure[r.sure]});
            who.push_back(p);
        }
        std::vector<size_t> order(l.size());
        for (size_t i = 0; i < l.size(); ++i) order[i] = i;
        std::stable_sort(order.begin(), order.end(), [&](size_t a, size_t b) { return l[a].first > l[b].first; });
        std::string t;
        std::vector<int> kept;
        for (size_t i : order) if (kept.size() < 5) t += (t.empty() ? "" : "\n") + l[i].second, kept.push_back(who[i]);
        who = kept;
        return t.empty() ? "Our missions expect protests and no more." : t;
    }
    // What we have, and what they could have, as our own staff counts it: in divisions of full strength, thirty days after an order.
    std::string army(const std::vector<int>& who) const {
        const auto us = nation::might(c.home.economy);
        const auto now = c.home.economy.now();
        int raising = 0, lists = 0;
        for (auto& f : c.home.economy.formations()) if (const auto& type = c.home.economy.data->types[size_t(f.type)]; f.stage == nation::Formation::Forming && type.division) (type.wave ? lists : raising) += 1;
        std::string t = "The army has " + std::to_string(us.divisions) + " divisions, as strong as " + std::to_string(us.fit) + " that are full, armed and trained";
        if (raising) t += "; " + (raising == 1 ? std::string("one more is") : std::to_string(raising) + " more are") + " being raised";
        if (lists) t += "; " + std::to_string(lists) + " of the reserve are weapons in a store and a list of names";
        int64_t shells = 0;
        for (int64_t k : now.shellStock) shells += k;
        t += ". " + thousands(shells / 1000000 * 1000) + " t of shells are in store.";
        if (now.led && now.led < 950) t += " Of a hundred officers it needs it has " + std::to_string(now.led / 10) + ".";
        std::vector<std::string> l;
        for (int p : who) if (l.size() < 3 && !v.side[p].beaten && v.side[p].day30 >= 10) l.push_back(the(p) + " " + std::to_string(v.side[p].day30 * d.powers[size_t(me)].sees / 1000));
        t += " Thirty days after an order we could have " + std::to_string(v.side[me].day30 / 10) + " divisions in the field";
        return t + (l.empty() ? "." : "; we reckon with " + listed(l) + ".");
    }
    // Men who have not been called yet, up to this wave: they come out of the works and from the farms.
    int64_t callable(int upTo) const {
        int64_t men = 0;
        for (auto& u : c.units) if (u.nation == c.player && !u.gone_() && u.ready >= Campaign::kNever && u.wave >= 0 && u.wave <= upTo) men += std::max(0, u.start - u.men);
        return men;
    }
    std::string trust(const std::string& event) const {         // who thinks worse of us for it
        std::vector<std::string> l;
        for (auto& k : d.shifts) if (k.event == event && k.about == me && k.alarm > 0 && k.power >= 0 && k.power != me) l.push_back(the(k.power));
        return l.empty() ? "" : " " + upper(listed(l)) + (l.size() == 1 ? " trusts" : " trust") + " us less for it.";
    }
    std::string the(int p) const { const std::string& n = d.powers[size_t(p)].name; return n.starts_with("United ") || n.starts_with("Soviet ") || n == "Netherlands" ? "the " + n : n; }
    std::string days(int n) const { return n == 1 ? "one day" : std::to_string(n) + " days"; }
};
const states::Data::Text* text(const states::Data& d, const std::string& id) { for (auto& t : d.papers) if (t.id == id) return &t; return nullptr; }
}  // namespace

std::vector<Memo> memos(const Campaign& c) {
    std::vector<Memo> out;
    if (!c.cabinets || !c.player || c.cabinets.power[c.player] < 0 || !c.home || c.home.nation != c.player) return out;
    const auto asks = c.asks();
    const auto choices = c.cabinets.states.choices();
    if (asks.empty() && choices.empty()) return out;
    const Desk k{c, *c.cabinets.data, c.cabinets.states, c.cabinets.power[c.player], c.view()};
    int then = -1;                                              // divisions fit for war if it waits
    auto waits = [&] {
        if (then < 0) then = nation::might(nation::project(c.home.economy, c.home.economy.policy, kLater, nation::usual(c.home.economy, c.home.asked))).fit;
        const int now = nation::might(c.home.economy).fit;
        return then > now ? "Our army should be as strong as " + std::to_string(then) + " full divisions by then, instead of " + std::to_string(now) + ". The others arm too." : std::string("Our army will not be stronger by then.");
    };
    for (auto& a : asks) {
        const auto& r = k.d.acts[size_t(a.row)];
        const bool claims = r.what == states::Row::Claim;
        const states::Data::Text* t = text(k.d, r.id);
        Memo m;
        m.id = "act:" + r.id + ":" + std::to_string(a.due), m.due = a.due * 24;
        m.title = t ? t->title : claims ? upper(k.d.questions[size_t(r.about[0])].title) : r.text;
        m.text = t ? t->text : "The Chancellery wants this: " + r.text + ".";
        std::vector<int> who;
        std::string yes = "On " + calendar::words(a.due) + ".", no = claims ? "The claim rests. It is raised again after four to nine months." : "It is asked for again after four to nine months.";
        if (claims) {
            for (int q : r.about) m.text += "\n" + k.missions(q, false, who);
            const auto& q = k.d.questions[size_t(r.about[0])];
            if (q.form == states::Question::Demand) {
                yes = "The demand is made on " + calendar::words(a.due) + ", and the day set is " + calendar::words(k.s.daySet(r.about[0], a.due)) + ".";
                if (const int64_t men = k.callable(1); q.days > 10 && men > 1000) yes += " Before that day reservists are called up, " + thousands(men / 1000 * 1000) + " men at first.";
            } else if (q.form == states::Question::March) yes = "The troops march on " + calendar::words(a.due) + "." + (q.target >= 0 ? " If " + k.the(q.target) + " fights, it is war." : "") + (Campaign::playerDecides ? " If somebody names a day by which they have to go back, you will be asked." : "");
            m.text += "\n" + k.army(who);
        } else yes = "It begins on " + calendar::words(a.due) + ".";
        yes += k.trust(r.id);
        if (Campaign::playerDecides) m.answers = {{"Let it go ahead", yes}, {"Not yet", "It comes back in three months. " + waits()}, {"No", no}};
        else m.text += "\n" + yes;
        out.push_back(std::move(m));
    }
    for (auto& a : choices) {
        const auto& q = k.d.questions[size_t(a.question)];
        const std::string with = a.with >= 0 ? k.the(a.with) : "", target = q.target >= 0 ? k.the(q.target) : "";
        static const char* const kind[] = {"day", "offer", "back", "terms"};
        const states::Data::Text* t = text(k.d, std::string("order.") + kind[a.kind]);
        Memo m;
        m.id = "order:" + q.id + ":" + kind[a.kind] + ":" + std::to_string(a.due), m.due = a.due * 24, m.standing = a.force ? 0 : 1;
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
        } else continue;                                        // terms: not yet
        if (!Campaign::playerDecides) m.text += std::string("\nThe Chancellery has decided: ") + m.answers[size_t(m.standing)].word + ".", m.answers.clear();
        out.push_back(std::move(m));
    }
    return out;
}

bool sign(Campaign& c, const std::string& id, int answer) {
    if (!Campaign::playerDecides || !c.cabinets) return false;
    const auto& d = *c.cabinets.data;
    for (auto& a : c.asks()) if ("act:" + d.acts[size_t(a.row)].id + ":" + std::to_string(a.due) == id) {
        if (answer == 0) c.answer(a.row, states::Reply::Go);    // done on its day all the same: the preparation takes as long whether he signs early or late
        if (answer == 1) c.answer(a.row, states::Reply::Later, kLater);
        if (answer == 2) c.answer(a.row, states::Reply::No);
        return true;
    }
    static const char* const kind[] = {"day", "offer", "back", "terms"};
    for (auto& a : c.cabinets.states.choices()) if ("order:" + d.questions[size_t(a.question)].id + ":" + kind[a.kind] + ":" + std::to_string(a.due) == id) {
        c.cabinets.states.order(a.question, a.kind, answer == 0);
        return true;
    }
    return false;
}
}  // namespace campaign
