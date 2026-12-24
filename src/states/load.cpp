// Reads data/states/*.tsv: the only part of this library that touches files. A name or a fact nobody knows stops the program: it would be a
// condition that is never met, and nobody would notice.
#include "states.hpp"
#include "table.hpp"
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>

namespace states {
namespace {
bool month(const std::string& s, int& m) { int y = 0, k = 0; if (std::sscanf(s.c_str(), "%d-%d", &y, &k) != 2 || k < 1 || k > 12) return false; m = calendar::monthOf(calendar::dayOf(y, k, 1)); return true; }
}  // namespace

static Question attackOn(const Power& p, int number) {
    Question q;
    q.id = "on:" + p.id, q.title = p.name, q.target = number, q.form = Question::Attack, q.want = 25;
    return q;
}
static void fill(Data& d, size_t upTo) { Question none; none.form = Question::Attack; if (d.questions.size() < upTo) d.questions.resize(upTo, none); }
int Data::add(Power p) {
    if (!room()) return -1;
    const int n = int(powers.size());
    powers.push_back(std::move(p)), fill(*this, size_t(on(n)) + 1), questions[size_t(on(n))] = attackOn(powers.back(), n);
    return n;
}
int Data::half(Power p) {
    const int n = rifted(rifts.size());
    if (n >= kPowers || own() > kHalf) return -1;
    if (rifts.empty()) tabled = powers.size();
    powers.resize(size_t(n) + 1);
    powers[size_t(n)] = std::move(p), fill(*this, size_t(on(n)) + 1), questions[size_t(on(n))] = attackOn(powers[size_t(n)], n);
    return n;
}
bool Data::add(Question q) {
    fill(*this, size_t(kLater));
    if (questions.size() >= size_t(kQuestions)) return false;
    asked.push_back(questions.size()), questions.push_back(std::move(q));
    return true;
}

bool parse(const Data& d, const std::string& text, Facts& out, std::string& error) {
    out.clear();
    for (auto& all : split(text, ',')) { const auto each = split(all, '|'); for (size_t k = 0; k < each.size(); ++k) {
        std::string w = each[k];
        Fact f;
        f.either = k + 1 < each.size();
        if (w[0] == '!') f.no = true, w.erase(0, 1);
        const size_t colon = w.find(':');
        const std::string word = colon == std::string::npos ? "" : w.substr(0, colon), of = colon == std::string::npos ? w : w.substr(colon + 1);
        const size_t dash = of.find('-');
        const std::string a = of.substr(0, dash), b = dash == std::string::npos ? "" : of.substr(dash + 1);
        auto bad = [&] { error = "nobody knows the fact '" + w + "'"; return false; };
        static const std::map<std::string, Fact::Kind> crises = {{"open", Fact::Open}, {"tried", Fact::Tried}, {"settled", Fact::Settled}, {"held", Fact::Held}, {"fought", Fact::Fought}, {"dropped", Fact::Dropped}};
        static const std::map<std::string, Fact::Kind> sides = {{"war", Fact::AtWar}, {"beaten", Fact::Beaten}, {"losing", Fact::Losing}, {"lost", Fact::Lost}, {"broken", Fact::Broken}, {"word", Fact::Word}, {"level", Fact::Level}, {"short", Fact::Short},
            {"bread", Fact::Bread}, {"trains", Fact::Trains}, {"petrol", Fact::Petrol}, {"army", Fact::Army}, {"wary", Fact::Wary}, {"stands", Fact::Stands}, {"within", Fact::Inside}, {"anew", Fact::Anew}};
        if (word.empty()) {
            if (const int r = d.row(of); r >= 0) f.kind = Fact::Done, f.a = int16_t(r);
            else if (const int o = d.offer(of); o >= 0) f.kind = Fact::Chosen, f.a = int16_t(o);
            else return bad();
        } else if (auto c = crises.find(word); c != crises.end()) {
            if ((f.a = int16_t(d.question(of))) < 0) return bad();
            f.kind = c->second;
        } else if (auto s = sides.find(word); s != sides.end()) {
            f.kind = s->second;
            if ((f.a = int16_t(d.power(a))) < 0) return bad();
            if (f.kind == Fact::AtWar && !b.empty()) f.kind = Fact::War;
            if (f.kind == Fact::Wary) {                         // "wary:GB-ES-30": it mistrusts it by 30 points or more
                const size_t second = b.find('-');
                const int of_ = d.power(b.substr(0, second)), points = second == std::string::npos ? 0 : std::atoi(b.c_str() + second + 1);
                if (of_ < 0 || points < 1 || points > 80) return bad();
                f.b = int16_t(of_ + points * kPowers);
            } else if (f.kind == Fact::War || f.kind == Fact::Word || f.kind == Fact::Stands) { if ((f.b = int16_t(d.power(b))) < 0) return bad(); }
            else if (f.kind == Fact::Lost || f.kind == Fact::Level || f.kind == Fact::Bread || f.kind == Fact::Trains || f.kind == Fact::Petrol || f.kind == Fact::Army) { if (b.empty() || !std::isdigit(static_cast<unsigned char>(b[0]))) return bad(); f.b = int16_t(std::atoi(b.c_str())); }
            else if (!b.empty()) return bad();
        } else if (word == "said") {                            // "said:es_cotton": that letter has been answered; "said:es_cotton-2": with its second answer
            if ((f.a = int16_t(d.letter(a))) < 0 || (!b.empty() && !std::isdigit(static_cast<unsigned char>(b[0])))) return bad();
            f.kind = Fact::Said, f.b = int16_t(b.empty() ? 0 : std::atoi(b.c_str()));
        } else if (word == "season") {
            f.kind = Fact::Season, f.a = int16_t(std::atoi(a.c_str())), f.b = int16_t(std::atoi(b.c_str()));
            if (f.a < 1 || f.b > 12 || f.a > f.b) return bad();
        } else if (word == "from") {
            int day;
            if (!calendar::read(of.c_str(), day) || day < 0 || day > 32000) return bad();
            f.kind = Fact::From, f.a = int16_t(day);
        } else return bad();
        out.push_back(f);
    } }
    return true;
}
// Words for what an answer, an act or a step of a path does, separated by semicolons.
bool effects(const Data& d, int p, const std::string& words, std::vector<Effect>& out, std::string& why) {
    auto bad = [&](const std::string& what) { why = what; return false; };
    for (auto& w : split(words, ';')) {
        std::vector<std::string> t;
        for (auto& x : split(w, ' ')) if (!x.empty()) t.push_back(x);
        if (t.empty()) continue;
        Effect e;
        using E = Effect;
        auto power = [&] { return t.size() > 1 && (e.a = d.power(t[1])) >= 0; };
        auto anybody = [&] { return t.size() > 1 && (t[1] == "*" || (e.a = d.power(t[1])) >= 0); };
        auto value = [&](size_t k) { if (t.size() <= k) return false; e.value = std::atoi(t[k].c_str()); return e.value != 0 || t[k] == "0"; };
        if (t[0] == "favour") {                                 // "favour PL 8 lent it money for its army": the rest is a sentence
            e.kind = E::Favour;
            if (!anybody() || !value(2) || t.size() < 5) return bad("a favour to whom, how much, and what was it: " + w);
            for (size_t k = 3; k < t.size(); ++k) e.key += (k > 3 ? " " : "") + t[k];
            out.push_back(e);
            continue;
        }
        if (t.size() >= 3 && t[t.size() - 2] == "in") { if ((e.in = std::atoi(t.back().c_str())) < 1) return bad("in how many quarters: " + w); if (t.back().back() == 'd') e.in = -e.in; t.resize(t.size() - 2); }
        if (t.size() >= 3 && t[t.size() - 2] == "for") { if ((e.quarters = std::atoi(t.back().c_str())) < 1) return bad("for how many quarters: " + w); if (t.back().back() == 'd') e.quarters = -e.quarters; t.resize(t.size() - 2); }
        bool ok = false;
        if (t[0] == "pace") e.kind = E::Pace, ok = power() && value(2) && e.quarters;
        else if (t[0] == "word") e.kind = E::Word, ok = power() && value(2) && (t.size() < 4 || (e.against = d.power(t[3])) >= 0);
        else if (t[0] == "press") e.kind = E::Press, ok = power();
        else if (t[0] == "alarm") e.kind = E::Alarm, ok = anybody() && value(2);
        else if (t[0] == "guard") e.kind = E::Guard, ok = anybody() && value(2);
        else if (t[0] == "will") e.kind = E::Will, ok = value(1);
        else if (t[0] == "offer") { e.kind = E::Offer; ok = t.size() == 3 && value(2) && (e.a = d.offer(t[1])) >= 0; }
        else if (t[0] == "fact") { e.kind = E::Done; ok = t.size() == 2 && (e.a = d.row(t[1])) >= 0 && d.acts[size_t(e.a)].power == p && !d.acts[size_t(e.a)].told; }
        else if (t[0] == "wait") e.kind = E::Wait, ok = value(1) && e.value > 0;
        else if (t[0] == "instead") e.kind = E::Instead, ok = t.size() == 1;
        else if (t[0] == "call") e.kind = E::Call, ok = value(1);
        else if (t[0] == "drill") e.kind = E::Drill, ok = value(1);
        else if (t[0] == "staff") e.kind = E::Staff, ok = value(1) && e.value > 0;
        else if (t[0] == "works") e.kind = E::Works, ok = power() && value(2) && e.value > 0;
        else if (t[0] == "send") e.kind = E::Send, ok = power() && value(2) && e.value > 0;
        else if (t[0] == "stake") e.kind = E::Stake, ok = t.size() == 3 && value(2) && (e.a = d.question(t[1])) >= 0;
        else if (t[0] == "drop") e.kind = E::Drop, ok = t.size() == 2 && (e.a = d.question(t[1])) >= 0;
        else if (t[0] == "rest") e.kind = E::Rest, ok = t.size() == 2 && (e.a = d.row(t[1])) >= 0 && d.acts[size_t(e.a)].power == p;
        else if (t[0] == "urge") e.kind = E::Urge, ok = t.size() == 3 && value(2) && (e.a = d.row(t[1])) >= 0 && d.acts[size_t(e.a)].power == p;
        else if (t[0] == "pledge") e.kind = E::Pledge, ok = power() && value(2) && (t.size() < 4 || (e.against = d.power(t[3])) >= 0);
        else if (t[0] == "firm") e.kind = E::Firm, ok = power() && value(2);
        else if (t[0] == "renounce") e.kind = E::Renounce, ok = t.size() == 2 && power();
        else if (t[0] == "war") e.kind = E::War, ok = t.size() == 2 && power();
        else if (t[0] == "within") { e.kind = E::Within; ok = t.size() == 3 && value(2) && (t[1] == "loyal" || t[1] == "men" || t[1] == "guns" || t[1] == "militia" || t[1] == "hours" || t[1] == "skill" || t[1] == "gold" || t[1] == "theirs"); if (ok) e.key = t[1]; }
        else if (t[0] == "strength") e.kind = E::Strength, ok = t.size() == 2 && value(1) && e.value >= 10 && e.value <= 100;
        else if (t[0] == "troops") {                            // "troops 2 -5.45 36.13 Algeciras"
            e.kind = E::Troops, ok = t.size() >= 5 && value(1) && e.value > 0;
            for (size_t k = 2; ok && k < t.size(); ++k) e.key += (k > 2 ? " " : "") + t[k];
        }
        else if (t[0] == "gold") e.kind = E::Gold, ok = t.size() == 2 && value(1);
        else if (t[0] == "goods") {                             // "goods grain 30 in 60d"
            static const char* const known[] = {"coal", "ore", "steel", "copper", "aluminium", "rubber", "avgas", "petrol", "diesel", "fueloil", "grain"};
            e.kind = E::Goods, ok = t.size() == 3 && value(2) && std::any_of(std::begin(known), std::end(known), [&](const char* k) { return t[1] == k; });
            if (ok) e.key = t[1];
        }
        else if (t[0] == "anew") e.kind = E::Anew, ok = t.size() == 1;
        else if (t[0] == "dial") { e.kind = E::Dial; ok = t.size() == 3 && (t[2][0] == '=' || t[2].back() == '%'); if (ok) e.key = (t[2][0] == '=' ? "=" : "") + t[1], e.value = std::atoi(t[2].c_str() + (t[2][0] == '=')); }
        if (!ok) return bad("nobody knows this effect: " + w);
        out.push_back(e);
    }
    return true;
}

bool read(const std::string& folder, const std::string& start, Data& d, std::string& error) {
    d = {};
    d.start = start, d.countries = folder + "/../countries";
    Table t;
    auto open = [&](const char* name) { return t.read(folder + "/" + name, error); };
    auto fail = [&](size_t row, const std::string& what) { error = t.where(row) + what; return false; };
    auto facts = [&](size_t row, const std::string& text, Facts& out) { std::string why; if (parse(d, text, out, why)) return true; return fail(row, why); };

    if (!open("powers.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Power p;
        p.id = t.at(i, "id"), p.name = t.at(i, "name"), p.will = t.number(i, "will"), p.abroad = t.number(i, "abroad"), p.dread = t.number(i, "dread"), p.weight = t.number(i, "weight") * 10, p.sees = t.number(i, "sees"), p.bold = t.number(i, "bold"), p.haste = t.number(i, "haste"), p.attack = t.number(i, "attack");
        d.powers.push_back(p);
    }
    if (d.powers.size() > size_t(kHalf)) { error = "more powers than there is room for"; return false; }
    for (size_t i = 0; i < t.rows.size(); ++i) {                // these name each other
        for (auto& w : split(t.at(i, "leans"), ' ')) { const int p = d.power(w); if (p < 0) return fail(i, "no power " + w); d.powers[i].leans.push_back(p); }
        for (auto& w : split(t.at(i, "alarm"), ' ')) { const size_t c = w.find(':'); const int p = d.power(w.substr(0, c)); if (p < 0 || c == std::string::npos) return fail(i, "alarm of whom: " + w); d.powers[i].wary.push_back({p, std::atoi(w.c_str() + c + 1)}); }
    }
    if (!open("questions.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Question q;
        const std::string form = t.at(i, "form");
        q.id = t.at(i, "id"), q.title = t.at(i, "title"), q.claimant = d.power(t.at(i, "claimant")), q.target = d.power(t.at(i, "target")), q.days = t.number(i, "days"), q.signs = t.number(i, "signs") != 0, q.limited = t.number(i, "limited"), q.zones = t.number(i, "zones"), q.want = t.number(i, "want"), q.gives = split(t.at(i, "gives"), ';');
        if (q.claimant < 0 || (q.target < 0 && !t.at(i, "target").empty()) || (form != "march" && form != "demand") || (form == "demand" && (q.days < 1 || q.target < 0))) return fail(i, "claimant, target, form or days");
        q.form = form == "march" ? Question::March : Question::Demand;
        d.questions.push_back(q);
    }
    d.table = d.questions.size(), d.first = d.powers.size();
    for (size_t q = 0; q < d.table; ++q) d.asked.push_back(q);
    for (size_t p = 0; p < d.first; ++p) d.questions.push_back(attackOn(d.powers[p], int(p)));        // an open attack, on anybody by anybody
    if (d.questions.size() > size_t(Data::kOn) + d.first) { error = "more questions of data/states than there is room for"; return false; }
    if (!open("stakes.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        const int q = d.question(t.at(i, "question")), p = d.power(t.at(i, "power"));
        if (q < 0 || p < 0) return fail(i, "no such question or power");
        d.questions[size_t(q)].stake[p] = t.number(i, "size"), d.questions[size_t(q)].word[p] = t.number(i, "word");
    }
    // Acts and offers name each other in their conditions, so the names come first.
    Table offers;
    if (!open("acts.tsv") || !offers.read(folder + "/offers.tsv", error)) return false;
    auto act = [&](const Table& t, size_t i) {
        auto fail = [&](size_t row, const std::string& what) { error = t.where(row) + what; return false; };
        Row r;
        const std::string what = t.at(i, "do");
        static const std::map<std::string, Row::Do> does = {{"mark", Row::Mark}, {"deed", Row::Mark}, {"own", Row::Mark}, {"dated", Row::Mark}, {"claim", Row::Claim}, {"vouch", Row::Vouch}, {"join", Row::Join}, {"choose", Row::Choose}};
        r.id = t.at(i, "id"), r.text = t.at(i, "text"), r.power = d.power(t.at(i, "power")), r.size = t.number(i, "size"), r.aim = t.number(i, "aim"), r.lead = t.number(i, "lead"), r.desk = t.number(i, "desk"), r.told = what == "deed", r.own = what == "own", r.dated = what == "dated";
        if (r.told && r.lead) return fail(i, "a deed has no lead: nobody is asked about it");
        if (r.power < 0 || !does.count(what) || d.row(r.id) >= 0 || !month(t.at(i, "month"), r.month)) return fail(i, "power, deed or month, or an id that is there twice");
        r.what = does.at(what);
        for (auto& w : split(t.at(i, "about"), ',')) { const int x = r.what == Row::Claim ? d.question(w) : d.power(w); if (x < 0) return fail(i, "about what: " + w); r.about.push_back(x); }
        if (!t.at(i, "against").empty() && (r.what != Row::Vouch || (r.against = d.power(t.at(i, "against"))) < 0)) return fail(i, "a word against whom?");
        if (r.about.empty() != (r.what == Row::Mark || r.what == Row::Choose)) return fail(i, "about whom or what?");
        d.acts.push_back(r);
        return true;
    };
    for (size_t i = 0; i < t.rows.size(); ++i) if (!act(t, i)) return false;
    // What governments resolve about their own armies, and what the raising of divisions waits for. Whoever begins in September 1939 finds nearly all of it done.
    // How much each wants it is not known: 35 points, so that by itself it comes about once in three years, and within some months when the world and the season are as they were. Ours. Germany's are the player's.
    Table armies;
    const size_t own = d.acts.size();
    {
        if (!armies.read(folder + "/../oob/decisions.tsv", error)) return false;
        for (size_t i = 0; i < armies.rows.size(); ++i) if (const int p = d.power(armies.at(i, "power")); p >= 0) {
            Row r;
            r.id = armies.at(i, "id"), r.text = armies.at(i, "what"), r.power = p, r.aim = armies.at(i, "power") == "DE" ? -900 : 35, r.desk = armies.at(i, "power") == "DE" ? 0 : 10, r.army = true;
            if (d.row(r.id) >= 0 || !month(armies.at(i, "month"), r.month)) { error = armies.where(i) + "month, or an id that is there twice"; return false; }
            d.acts.push_back(r);
            if (start >= "1939") if (const int day = calendar::dayOf(calendar::dateOfMonth(r.month)); r.month <= calendar::monthOf(calendar::dayOf(1939, 9, 1))) d.done.push_back({r.id, day});
        }
    }
    for (size_t r = 0; r < d.acts.size(); ++r) d.acts[r].dice = int(r);
    // And what single states have beside that, each in its own folder. Their luck hangs on their name and not on their place, so that a new act changes nobody else's.
    std::vector<std::pair<size_t, Table>> states;              // the first of its rows, and the file
    for (auto& p : d.powers) {
        Table more;
        std::string none;
        if (!more.read(folder + "/../countries/" + p.id + "/acts.tsv", none)) continue;
        const size_t first = d.acts.size();
        for (size_t i = 0; i < more.rows.size(); ++i) {
            if (!act(more, i)) return false;
            uint32_t h = 2166136261u;
            for (char c : d.acts.back().id) h = (h ^ uint8_t(c)) * 16777619u;
            d.acts.back().dice = 1000 + int(h % 1000000u);
            if (d.acts.back().power != int(&p - d.powers.data())) { error = more.where(i) + "an act of another state"; return false; }
        }
        states.push_back({first, std::move(more)});
    }
    if (!pathsNamed(folder, d, error) || !lettersNamed(folder, d, error)) return false;
    for (size_t i = 0; i < offers.rows.size(); ++i) if (offers.at(i, "if").empty()) {
        Offer o;
        o.id = offers.at(i, "id"), o.text = offers.at(i, "text"), o.points = offers.number(i, "points"), o.row = d.row(offers.at(i, "act"));
        if (o.row < 0 || d.acts[size_t(o.row)].what != Row::Choose) { error = offers.where(i) + "no such act"; return false; }
        d.offers.push_back(o);
    }
    for (size_t i = 0; i < t.rows.size(); ++i) if (!facts(i, t.at(i, "needs"), d.acts[i].needs) || !facts(i, t.at(i, "like"), d.acts[i].like)) return false;
    for (size_t i = 0, k = own; i < armies.rows.size(); ++i) if (d.power(armies.at(i, "power")) >= 0) {
        std::string why;
        if (!parse(d, armies.at(i, "needs"), d.acts[k].needs, why) || !parse(d, armies.at(i, "like"), d.acts[k].like, why)) { error = armies.where(i) + why; return false; }
        ++k;
    }
    for (auto& [first, more] : states) for (size_t i = 0; i < more.rows.size(); ++i) {
        std::string why;
        if (!parse(d, more.at(i, "needs"), d.acts[first + i].needs, why) || !parse(d, more.at(i, "like"), d.acts[first + i].like, why)) { error = more.where(i) + why; return false; }
    }
    for (size_t i = 0; i < offers.rows.size(); ++i) if (!offers.at(i, "if").empty()) {
        Facts f;
        std::string why;
        bool any = false;
        if (!parse(d, offers.at(i, "if"), f, why)) { error = offers.where(i) + why; return false; }
        for (auto& o : d.offers) if (o.id == offers.at(i, "id") && o.row == d.row(offers.at(i, "act"))) o.more.push_back({f, offers.number(i, "points")}), any = true;
        if (!any) { error = offers.where(i) + "adds to an offer that is not there"; return false; }
    }
    for (auto& a : d.acts) if ((a.told || a.dated) && (a.needs.size() != 1 || a.needs[0].kind != Fact::From || a.needs[0].no)) { error = "a deed, or what is dated, has a day and nothing else: " + a.id; return false; }
    if (!open("promises.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        const auto of = split(t.at(i, "start"), ',');
        Promise p{d.power(t.at(i, "by")), d.power(t.at(i, "to")), t.at(i, "against").empty() ? -1 : d.power(t.at(i, "against")), t.number(i, "size")};
        if (p.by < 0 || p.to < 0 || (p.against < 0 && !t.at(i, "against").empty())) return fail(i, "whose word, to whom?");
        if (!t.at(i, "while").empty()) {
            Facts f;
            if (!facts(i, t.at(i, "while"), f)) return false;
            p.needs = int(d.conditions.size()), d.conditions.push_back(f);
        }
        if (std::find(of.begin(), of.end(), start) != of.end()) d.promises.push_back(p);
    }
    if (!open("shifts.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        const std::string who = t.at(i, "power"), about = t.at(i, "about"), id = t.at(i, "event");
        Shift s{id, who == "*" ? -1 : d.power(who), about.empty() ? -1 : d.power(about), t.number(i, "alarm"), t.number(i, "will"), t.number(i, "dread")};
        const size_t colon = id.find(':');
        const std::string word = id.substr(0, colon), of = colon == std::string::npos ? "" : id.substr(colon + 1);
        const bool known = colon == std::string::npos ? d.row(id) >= 0 || d.offer(id) >= 0 : word == "broken" || word == "newclaim" ? d.power(of) >= 0 : (word == "demand" || word == "march" || word == "fought" || word == "settled") && d.question(of) >= 0;
        if (!known || (s.power < 0 && who != "*") || (s.about < 0 && !about.empty())) return fail(i, "nobody knows this event or power");
        d.shifts.push_back(s);
    }
    if (!open("troubles.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Trouble x;
        x.power = d.power(t.at(i, "power")), x.size = t.number(i, "size"), x.text = t.at(i, "text");
        if (x.power < 0 || !calendar::read(t.at(i, "from").c_str(), x.from) || !calendar::read(t.at(i, "until").c_str(), x.until)) return fail(i, "power or dates");
        if (!facts(i, t.at(i, "needs"), x.needs)) return false;
        d.troubles.push_back(x);
    }
    if (!open("terms.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        static const std::map<std::string, Data::Ending::Kind> kinds = {{"title", Data::Ending::Title}, {"truce", Data::Ending::Truce}, {"arms", Data::Ending::Arms}, {"nothing", Data::Ending::Nothing}};
        const std::string v = t.at(i, "victor"), l = t.at(i, "loser"), k = t.at(i, "kind"), q = t.at(i, "question");
        Data::Ending e;
        e.victor = v == "*" ? -1 : d.power(v), e.loser = l == "*" ? -1 : d.power(l), e.question = q.empty() ? -1 : d.question(q), e.after = t.number(i, "after"), e.price = t.number(i, "price");
        if (!kinds.count(k) || (e.victor < 0 && v != "*") || (e.loser < 0 && l != "*")) return fail(i, "victor, loser or kind");
        e.kind = kinds.at(k);
        if ((e.kind == Data::Ending::Title) != (e.question >= 0)) return fail(i, "peace over which question?");
        if (!t.at(i, "bound").empty()) { if (!facts(i, t.at(i, "bound"), e.bound)) return false; e.less = t.number(i, "less"); }
        d.endings.push_back(e);
    }
    if (d.endings.size() > 255) { error = "too many endings"; return false; }
    if (!open("papers.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        const std::string id = t.at(i, "id");
        if (d.row(id) < 0 && id != "order.day" && id != "order.offer" && id != "order.back" && id != "order.terms") return fail(i, "a paper about no act");
        if (t.at(i, "title").empty() || t.at(i, "text").empty()) return fail(i, "a paper without a title or a text");
        d.papers.push_back({id, t.at(i, "title"), t.at(i, "text"), d.power("DE"), "", "", ""});
    }
    // The other states that can be led have their own (docs/countries.md). A paper there may be about an act this program does not have yet: then nobody lays it on the desk.
    for (size_t p = 0; p < d.powers.size(); ++p) {
        std::string none;
        if (!t.read(folder + "/../countries/" + d.powers[p].id + "/papers.tsv", none)) continue;
        for (size_t i = 0; i < t.rows.size(); ++i) if (!t.at(i, "title").empty()) d.papers.push_back({t.at(i, "id"), t.at(i, "title"), t.at(i, "text"), int(p), t.at(i, "yes"), t.at(i, "later"), t.at(i, "no")});
    }
    // The questions of each quarter, of states that have said what their answers do.
    for (size_t p = 0; p < d.powers.size(); ++p) {
        Table text, act;
        std::string none;
        const std::string at = folder + "/../countries/" + d.powers[p].id + "/";
        if (!act.read(at + "effects.tsv", none)) continue;
        text.read(at + "questions.tsv", none);
        for (size_t i = 0; i < act.rows.size(); ++i) {
            auto bad = [&](const std::string& what) { error = act.where(i) + what; return false; };
            if (act.at(i, "quarter") == "act") {                // the middle answer to one of its acts
                const int row = d.row(act.at(i, "topic"));
                std::string why;
                if (row < 0 || d.acts[size_t(row)].power != int(p)) return bad("no such act of this state");
                Row& a = d.acts[size_t(row)];
                const int n = act.number(i, "choice");
                if (n < 1 || n > 3 || !effects(d, int(p), act.at(i, "effects"), n == 1 ? a.effects : n == 2 ? a.middle : a.refuse, why)) return bad("an answer to an act: " + why);
                // But where the troops of a player's state go he sees on the map; in a world that nobody leads they have no garrison to change.
                if (n == 1 && !a.own && !std::all_of(a.effects.begin(), a.effects.end(), [](auto& e) { return e.kind == Effect::Troops || e.kind == Effect::Strength; })) return bad(n == 1 && !a.own ? "what a government did by itself is in the world already" : "an answer to an act: " + why);
                if (n == 3) { if (a.refuse.empty()) return bad("a no that changes nothing needs no row"); continue; }
                const auto& done = n == 1 ? a.effects : a.middle;
                const bool books = !done.empty() && std::all_of(done.begin(), done.end(), [](auto& e) { return e.books(); });
                a.needsBooks |= n == 1 && books;
                if (n == 2) a.middleText = act.at(i, "text"), a.middleBooks = books;
                if (n == 2 && a.middleText.empty() && std::none_of(a.middle.begin(), a.middle.end(), [](auto& e) { return e.kind == Effect::Wait || e.kind == Effect::Instead; })) return bad("the act is done in another way: what is told of it?");
                continue;
            }
            const std::string quarter = act.at(i, "quarter"), topic = act.at(i, "topic");
            size_t row = 0;
            while (row < text.rows.size() && (text.at(row, "quarter") != quarter || text.at(row, "topic") != topic)) ++row;
            if (row == text.rows.size()) return bad("no such question: " + quarter + " " + topic);
            std::string digits;
            for (char c : quarter) if (std::isdigit(static_cast<unsigned char>(c))) digits += c;       // 1936Q1 or 1936-Q1
            if (digits.size() != 5 || digits[4] < '1' || digits[4] > '4') return bad("which quarter?");
            const std::string id = d.powers[p].id + ":" + digits + ":" + topic;
            if (d.matters.empty() || d.matters.back().letter || d.matters.back().id != id) {
                Data::Matter m;
                m.power = int(p), m.id = id, m.topic = topic, m.text = text.at(row, "text"), m.from = calendar::dayOf(std::atoi(digits.substr(0, 4).c_str()), (digits[4] - '1') * 3 + 1, 1), m.star = -1;
                std::string why;
                if (!parse(d, act.at(i, "needs"), m.needs, why)) return bad(why);
                d.matters.push_back(m);
            }
            auto& m = d.matters.back();
            // The answer itself stands in questions.tsv: "*What one can do: what it costs || ...", the star being what history chose.
            std::string all = text.at(row, "choices");
            const int n = act.number(i, "choice");
            for (int k = 1; k < n; ++k) { const size_t e = all.find("||"); if (e == std::string::npos) return bad("no such answer"); all = all.substr(e + 2); }
            all = all.substr(0, all.find("||"));
            while (!all.empty() && all.back() == ' ') all.pop_back();
            while (!all.empty() && all.front() == ' ') all.erase(0, 1);
            const bool star = !all.empty() && all[0] == '*';
            if (star) all.erase(0, 1);
            const size_t colon = all.find(": ");
            if (n < 1 || colon == std::string::npos) return bad("the answer has no price");
            Data::Matter::Answer a{all.substr(0, colon), all.substr(colon + 2), {}, false, {}, {}, {}};
            a.price[0] = char(std::toupper(static_cast<unsigned char>(a.price[0])));
            if (std::string why; !effects(d, int(p), act.at(i, "effects"), a.effects, why)) return bad(why);
            a.books = !a.effects.empty() && std::all_of(a.effects.begin(), a.effects.end(), [](auto& e) { return e.books(); });
            if (star) m.star = int(m.answers.size());
            m.answers.push_back(a);
        }
    }
    for (auto& a : d.acts) if (a.own && a.step < 0 && a.effects.empty()) { error = "acts.tsv: " + a.id + " changes nothing"; return false; }
    for (auto& m : d.matters) if (!m.letter) {
        int real = 0;
        for (auto& a : m.answers) real += !a.effects.empty();
        if (m.star >= 0 && !m.answers[size_t(m.star)].effects.empty()) { error = "effects.tsv: " + m.id + ": what history chose is in the world already, it has no effect"; return false; }
        if (m.answers.size() < 2 || real + 1 < int(m.answers.size())) { error = "effects.tsv: " + m.id + " has answers that change nothing"; return false; }        // one of them may be to leave things as they are
    }
    if (!open("grounds.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        const std::string kind = t.at(i, "kind");
        Data::Ground g{d.power(t.at(i, "power")), d.power(t.at(i, "about")), t.number(i, "size"), kind == "wants", {}, t.at(i, "text")};
        if ((kind == "apart") != (g.power == g.about)) return fail(i, "who keeps apart names himself, and nobody else does");
        if (g.power < 0 || g.about < 0 || g.text.empty() || (kind != "wants" && kind != "ground" && kind != "apart")) return fail(i, "kind, power, about whom or text");
        if (!t.at(i, "while").empty() && !facts(i, t.at(i, "while"), g.needs)) return false;
        d.grounds.push_back(g);
    }
    if (!open("leaders.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Data::Leader l{d.power(t.at(i, "power")), 0, INT32_MAX, t.at(i, "who")};
        if (l.power < 0 || (!t.at(i, "from").empty() && !calendar::read(t.at(i, "from").c_str(), l.from)) || (!t.at(i, "until").empty() && !calendar::read(t.at(i, "until").c_str(), l.until))) return fail(i, "power or dates");
        d.leaders.push_back(l);
    }
    if (!open("done.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) if (t.at(i, "start") == start) {
        Facts f;
        Data::Begun b{t.at(i, "fact"), 0};
        if (!facts(i, b.fact, f)) return false;
        if (!calendar::read(t.at(i, "day").c_str(), b.day)) return fail(i, "bad date");
        d.done.push_back(b);
    }
    std::stable_sort(d.done.begin(), d.done.end(), [](auto& a, auto& b) { return a.day < b.day; });
    return pathsRead(folder, d, error) && lettersRead(folder, d, error);
}
}  // namespace states
