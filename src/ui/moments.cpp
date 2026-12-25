// The front page for the great events: a newspaper of our own lies on the table when a war is declared, a capital falls or an army is lost. It comes rarely and stops the clock.
// The words are data/ui/pages.tsv, the photographs data/pictures (pictures.tsv says what each shows). Here is decided when a page comes, what is true, and how it looks.
// Crimes never come here, and no picture of one is ever made up: record.cpp tells them, in words alone.
#include "ui.hpp"
#include "nation/nation.hpp"
#include "sound/cue.hpp"
#include <SDL3/SDL_filesystem.h>
#include <cmath>
#include <cstring>
#include <fstream>

namespace ui {
using namespace campaign;
namespace {
constexpr uint32_t kNews = rgb(0xe3ded0), kPrint = rgb(0x26231d), kPale = rgb(0x6d675a);        // newsprint is paler and greyer than the paper of the staffs

std::string folder(const char* what) { return nation::findData(SDL_GetBasePath() ? std::string(SDL_GetBasePath()) + "ww2" : "ww2") + "/../" + what; }
std::vector<std::vector<std::string>> table(const std::string& file, size_t columns) {
    std::vector<std::vector<std::string>> out;
    std::ifstream in(file);
    bool head = true;
    for (std::string line; std::getline(in, line);) {
        if (line.empty() || line[0] == '#') continue;
        std::vector<std::string> f(1);
        for (char c : line) if (c == '\t') f.emplace_back(); else if (c != '\r') f.back() += c;
        f.resize(columns);
        if (!std::exchange(head, false)) out.push_back(std::move(f));
    }
    if (out.empty()) fprintf(stderr, "cannot read %s\n", file.c_str());
    return out;
}
const std::vector<std::vector<std::string>>& pages() { static const auto t = table(folder("ui/pages.tsv"), 4); return t; }          // key, part, needs, text
const std::vector<std::vector<std::string>>& pictures() { static const auto t = table(folder("pictures/pictures.tsv"), 6); return t; }        // name, shows, whose, season, place, caption
std::vector<std::string> split(const std::string& s, char at) {
    std::vector<std::string> out;
    for (size_t i = 0; i < s.size();) { const size_t e = std::min(s.find(at, i), s.size()); if (e > i) out.push_back(s.substr(i, e - i)); i = e + 1; }
    return out;
}
std::string number(int n) {
    static const char* const word[] = {"no", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve"};
    return n >= 0 && n < 13 ? word[n] : thousands(n);
}
std::string rough5(int n) { return std::to_string((n + 2) / 5 * 5); }        // of the enemy's divisions nobody knows more
std::string rough(int64_t n) { return thousands(n < 100 ? n : n < 5000 ? (n + 50) / 100 * 100 : n < 100000 ? (n + 500) / 1000 * 1000 : (n + 5000) / 10000 * 10000); }
std::string ordinal(int n) {
    static const char* const word[] = {"", "first", "second", "third", "fourth", "fifth", "sixth", "seventh", "eighth", "ninth", "tenth", "eleventh", "twelfth"};
    if (n < 13) return word[n];
    const int t = n % 100, u = n % 10;
    return std::to_string(n) + (t > 10 && t < 14 ? "th" : u == 1 ? "st" : u == 2 ? "nd" : u == 3 ? "rd" : "th");
}
}  // namespace
// The map writes towns as their own people do; what is said in a sentence says them in English, wherever a word of ours is one of these.
std::string english(std::string t) {
    static const std::pair<const char*, const char*> kNames[] = {{"Warszawa", "Warsaw"}, {"København", "Copenhagen"}, {"Roma", "Rome"}, {"Lisboa", "Lisbon"}, {"Praha", "Prague"}, {"Wien", "Vienna"}, {"Beograd", "Belgrade"}, {"București", "Bucharest"}, {"İstanbul", "Istanbul"},
        {"Bruxelles", "Brussels"}, {"Den Haag", "The Hague"}, {"Moskva", "Moscow"}, {"München", "Munich"}, {"Köln", "Cologne"}, {"Nürnberg", "Nuremberg"}, {"Hannover", "Hanover"}, {"Torino", "Turin"}, {"Milano", "Milan"}, {"Napoli", "Naples"}, {"Genova", "Genoa"},
        {"Venezia", "Venice"}, {"Firenze", "Florence"}, {"Göteborg", "Gothenburg"}, {"Antwerpen", "Antwerp"}, {"Gent", "Ghent"}, {"Sevilla", "Seville"}, {"Tiranë", "Tirana"}, {"Athína", "Athens"}, {"Thessaloniki", "Salonika"}};
    auto letter = [&](size_t i) { return i < t.size() && (std::isalpha(uint8_t(t[i])) || uint8_t(t[i]) >= 0x80); };
    for (auto [own, ours] : kNames) for (size_t i = 0; (i = t.find(own, i)) != t.npos;) {
        const size_t e = i + std::strlen(own);
        if ((i && letter(i - 1)) || letter(e)) { i = e; continue; }
        t.replace(i, e - i, ours), i += std::strlen(ours);
    }
    return t;
}
namespace {
std::string list(const std::vector<std::string>& a) {
    std::string out;
    for (size_t i = 0; i < a.size(); ++i) out += (i ? i + 1 == a.size() ? " and " : ", " : "") + a[i];
    return out;
}
// "{Who} [declares|declare] war on us": words filled in, and the verb that goes with one or with several. Nothing, if a word is not known.
std::string fill(const std::string& t, const std::map<std::string, std::string>& known, bool many) {
    std::string out;
    for (size_t i = 0; i < t.size();) {
        if (t[i] == '{') {
            const size_t e = t.find('}', i);
            const auto k = known.find(t.substr(i + 1, e - i - 1));
            if (e == t.npos || k == known.end() || k->second.empty()) return "";
            out += k->second, i = e + 1;
        } else if (t[i] == '[') {
            const size_t bar = t.find('|', i), e = t.find(']', i);
            out += many ? t.substr(bar + 1, e - bar - 1) : t.substr(i + 1, bar - i - 1), i = e + 1;
        } else out += t[i++];
    }
    return out;
}
int rankOf(const std::string& key) {                             // which of two that come in one hour has the headline
    static const char* const order[] = {"treaty.ours", "treaty.others", "broken", "freed", "falls.us", "capital.ours", "war.within.ours", "war.on_us", "war.by_us", "falls.foe", "falls.friend", "capital.theirs", "capital.friend", "war.turns", "war.with_us", "war.on_friend", "lost.ours", "shut.ours", "capital.free",
        "shore.lost.ours", "shore.ours", "shore.on_us", "away.ours", "lost.theirs", "shut.theirs", "shore.lost.theirs", "away.theirs", "battle.lost", "battle.won", "exile", "falls.others", "war.within", "within.over", "war.others", "capital.others", "lands.ours", "lands.friend", "leaves.friend"};
    if (key.starts_with("path.")) return 99;
    for (int i = 0; i < int(std::size(order)); ++i) if (key == order[i]) return 100 - i;
    return 0;
}
}  // namespace

std::string pictureFolder() { return folder("pictures"); }

// ---- What is true ---------------------------------------------------------------------------------------------------------
static Nations foesThen(const std::vector<Nation>& books, uint8_t n) { return n < books.size() ? books[n].foes : Nations{}; }

bool Ui::tellStory(app::Game& g, Story s) {
    const Campaign& c = *g.war;
    const uint8_t me = g.nation, who = s.who.empty() ? 0 : uint8_t(s.who[0]), whom = uint8_t(std::max(0, s.whom));
    auto& k = s.known;
    auto put = [&](const char* word, std::string text) { if (!text.empty()) k.emplace(word, std::move(text)); };
    auto both = [&](const std::string& word, const std::string& text) { put(word.c_str(), text); std::string big = word; big[0] = char(big[0] - 32); put(big.c_str(), capital(text)); };
    std::vector<std::string> names;
    int64_t army = 0;
    for (int n : s.who) names.push_back(the(c.nations[size_t(n)].name)), army += std::max(0, c.nations[size_t(n)].start - c.nations[size_t(n)].dead - c.nations[size_t(n)].prisoners - c.nations[size_t(n)].interned);
    if (who) {
        both("who", list(names)), both("whose", list(names)), both("people", people(c.nations[who].name));
        if (army > 5000) put("army", rough(army));
    }
    const int hour = c.hour % 24;
    put("when", hour < 6 ? "before dawn" : hour < 12 ? "this morning" : hour < 18 ? "this afternoon" : "this evening");
    if (const Nation& us = c.nations[me]; me && us.start > 5000) put("ourarmy", rough(us.start - us.dead - us.prisoners - us.interned));
    if (const int day = c.warAge() / 24 + 1; day > 1) put("day", ordinal(day));
    if (whom) {
        std::vector<int> all = s.more;                          // the greatest first
        all.push_back(whom), std::stable_sort(all.begin(), all.end(), [&](int a, int b) { return c.nations[size_t(a)].start > c.nations[size_t(b)].start; });
        std::vector<std::string> l;
        int64_t m = 0;
        for (int i : all) { const Nation& w = c.nations[size_t(i)]; l.push_back(the(w.name)), m += std::max(0, w.start - w.dead - w.prisoners - w.interned); }
        both("whom", list(l));
        if (m > 5000) put("army2", rough(m));
        if (all.size() > 1) s.facts.insert("several");
    }
    // Who else is at war on our side, and against us.
    std::vector<std::string> friends, foes;
    for (size_t i = 1; i < c.nations.size(); ++i) if (int(i) != me && !c.nations[i].fallen && c.war(uint8_t(i)) && !c.keeper(uint8_t(i)) && std::find(s.who.begin(), s.who.end(), int(i)) == s.who.end()) {
        if (c.friends(me, uint8_t(i)) && (c.nations[i].foes & c.nations[me].foes)) friends.push_back(the(c.nations[i].name));
        else if (c.enemies(me, uint8_t(i))) foes.push_back(the(c.nations[i].name));
    }
    if (!friends.empty()) both("friends", list(friends) + (friends.size() > 1 ? " are" : " is"));
    if (!foes.empty()) both("foes", list(foes) + (foes.size() > 1 ? " are" : " is"));
    if (c.war(me)) s.facts.insert("war");
    if (!c.war(me) && warWord_ >= 0 && c.hour - warWord_ < 4 * 24 && c.hour >= warWord_) s.facts.insert("coming");
    if (friends.empty()) s.facts.insert("alone");
    if (c.cabinets && whom && whom != me && who) {
        const int us = c.cabinets.power[me], him = c.cabinets.power[whom], by = c.cabinets.power[who];
        if (us >= 0 && him >= 0 && by >= 0 && c.cabinets.states.pledged(us, him, by) >= 12) s.facts.insert("vow");
        if (idOf(c, me) == "SU" && whom && idOf(c, whom) == "PL" && idOf(c, who) == "DE" && !c.war(me) && c.cabinets.states.since("pactberlin") >= 0) s.facts.insert("spoils");       // the secret protocol of 23 August 1939
    }
    if (who && c.friends(me, who)) s.facts.insert("friend");
    if (who && c.enemies(me, who)) s.facts.insert("foe");
    if (c.cabinets && s.key == "war.on_us" && who && c.cabinets.power[me] >= 0 && c.cabinets.power[who] >= 0) {
        std::vector<std::string> word;
        for (size_t i = 1; i < c.nations.size(); ++i) if (int(i) != me && !c.nations[i].fallen && !c.enemies(uint8_t(i), who) && !c.enemies(me, uint8_t(i)) && c.cabinets.power[i] >= 0 && c.cabinets.states.pledged(c.cabinets.power[i], c.cabinets.power[me], c.cabinets.power[who]) >= 12) word.push_back(the(c.nations[i].name));
        if (!word.empty()) s.facts.insert("pledged"), both("pledged", list(word) + (word.size() > 1 ? " have" : " has"));
    }
    // Where the two meet, and how many of ours stand near it.
    const bool war = s.key.starts_with("war.");
    if (war) {
        const uint8_t a = s.key == "war.with_us" || s.key == "war.on_friend" || s.key == "war.others" || s.key == "war.turns" ? who : me, b = s.key == "war.by_us" ? uint8_t(std::max(0, s.whom)) : a == me ? who : whom;
        std::vector<int> seam;
        const Ground& q = *c.ground;
        // Its own land, and that of a friend on which its troops stand: Italy's stood in Albania, and Greece had "no border with us".
        std::vector<uint8_t> camp(c.nations.size());
        for (auto& u : c.units) if (u.nation == a && u.inField() && u.cell >= 0 && c.friends(a, c.owner[size_t(u.cell)])) camp[c.owner[size_t(u.cell)]] = 1;
        auto of = [&](int cell, uint8_t n) { const uint8_t o = c.owner[size_t(cell)]; return o == n || (n == a && o < camp.size() && camp[o]); };
        for (int cell : q.landCells) if (of(cell, b)) for (int d = 0; d < 8; ++d) if (const int n = q.step(cell, d); n >= 0 && of(n, a)) { seam.push_back(cell); break; }
        if (!seam.empty()) {
            s.facts.insert("border");
            double x = 0, y = 0;
            for (int cell : seam) x += q.mapX(cell), y += q.mapY(cell);
            x /= double(seam.size()), y /= double(seam.size());
            const int mid = *std::min_element(seam.begin(), seam.end(), [&](int e, int f) { return std::hypot(q.mapX(e) - x, q.mapY(e) - y) < std::hypot(q.mapX(f) - x, q.mapY(f) - y); });
            s.at = {q.mapX(mid), q.mapY(mid)}, s.far = std::clamp(double(seam.size()) * 8000 * 0.9, 350e3, 1.6e6);
            if (a == me) {
                int near = 0, behind = 0;
                for (auto& u : c.units) if (u.nation == me && !u.gone_() && u.cell >= 0 && c.types[size_t(u.type)].men >= 9000) std::any_of(seam.begin(), seam.end(), [&](int e) { return q.apart(e, u.cell) <= 8; }) ? ++near : ++behind;
                if (near) both("ours", number(near) + (near == 1 ? " division stands" : " divisions stand"));
                if (near) both("behind", number(behind));
                int seen = 0;
                for (auto& u : c.sightings(me)) if (!u.brigade && std::find(s.who.begin(), s.who.end(), int(u.nation)) != s.who.end() && u.cell >= 0 && std::any_of(seam.begin(), seam.end(), [&](int e) { return q.apart(e, u.cell) <= 12; })) ++seen;
                if (seen > 9) both("seen", "about " + rough5(seen)); else if (seen > 2) both("seen", number(seen));
            }
        }
    }
    if (war && !s.facts.count("border")) {                      // no land where they meet: the button leads to the country itself
        const uint8_t there = s.key == "war.by_us" && whom ? whom : who;
        for (auto& k : c.ground->cities) if (k.capital && k.country == there) s.at = {c.ground->mapX(k.cell), c.ground->mapY(k.cell)}, s.far = 1.4e6;
    }
    const uint8_t loser = s.key.starts_with("capital.") ? whom : who;
    if (loser && !war) {                                        // a country that is beaten, or about to be
        const Nation& n = c.nations[loser];
        const auto& books = mornings_.empty() ? c.nations : mornings_.back().nations;           // as things stood this morning: an armistice wipes out who fought whom
        const int since = n.warSince >= 0 ? n.warSince : loser < books.size() ? books[loser].warSince : -1;
        if (since >= 0) put("days", say("%d days", std::max(1, (c.hour - since) / 24 + 1)));
        int64_t land = 0, held = 0;
        for (int cell : c.ground->landCells) if (c.ground->home[size_t(cell)] == loser) ++land, held += c.owner[size_t(cell)] == loser;
        if (land) put("share", std::to_string(int(100 * held / land)));
        if (loser == me) {
            int64_t cost = 0;
            for (size_t i = 1; i < c.nations.size(); ++i) if (c.enemies(me, uint8_t(i)) || (i < 64 && account_.foes.has(i))) cost += c.nations[i].dead;
            if (cost > 200) put("theirdead", rough(cost));
        } else if (n.dead > 200) put("theirdead", rough(n.dead));       // an ally does not report them to the last man either
        if (n.prisoners > 200) both("theirtaken", "about " + rough(n.prisoners));
        const Nation& us = c.nations[me];
        auto own = [](int64_t n) { return thousands(n < 10000 ? n : (n + 50) / 100 * 100); };        // no staff knows its dead of a month to the last man
        // Of a war within the war only the other side's dead are known by themselves: "the war has cost us 76,900, and the enemy about 3,000", said the paper on the day Amsterdam fell, and meant Poland's too.
        // Nor where others did nearly all of it: "it has cost us 830, and the enemy about 190,000", read Moscow of Poland in October 1939.
        const int64_t mine = us.dead - account_.before.dead;
        bool others = false;
        for (size_t i = 1; i < c.nations.size() && i < 64; ++i) others |= int(i) != me && loser < books.size() && (books[loser].foes.has(int(i)) || c.enemies(uint8_t(i), loser)) && c.nations[i].dead > mine * 4;
        const bool late = loser != me && ((since >= 0 && us.warSince >= 0 && since > us.warSince + 20 * 24) || (others && n.dead > mine * 20));
        if (late) s.facts.insert("late");
        if (!late && us.dead - account_.before.dead > 50) put("ourdead", own(us.dead - account_.before.dead));
        if (us.prisoners - account_.before.prisoners > 50) both("ourtaken", own(us.prisoners - account_.before.prisoners));
        int left = 0, inside = 0;
        if (loser == me || c.friends(me, loser)) { for (auto& u : c.units) left += u.nation == loser && !u.gone_() && u.men > 2000; }
        else for (auto& [unit, q] : seen_) left += q.nation == loser && !q.brigade && !q.old && !q.peacetime;       // divisions, and seen in these days: 38 were said to fight on when the war had four days to go
        if (left) both("left", number(left));
        if (loser == me && left && s.key == "capital.ours") {   // the button leads to what is left of the army, not to the town
            std::vector<int> field;
            for (size_t i = 0; i < c.units.size(); ++i) if (const Unit& u = c.units[i]; u.nation == me && u.inField() && u.men > 2000) field.push_back(int(i));
            if (!field.empty()) s.at = middle(g, field), s.far = 600e3;
        }
        for (auto& u : c.units) inside += u.nation == me && u.inField() && u.cell >= 0 && c.ground->home[size_t(u.cell)] == loser;
        if (inside) both("free", number(inside));
    }
    s.many = s.who.size() > 1;
    auto rows = [&](const char* part, size_t most, bool once = true) {
        std::vector<std::string> out;
        for (auto& r : pages()) {
            if (r[0] != s.key || r[1] != part) continue;
            bool fits = true;
            for (auto& q : split(r[2], ' ')) if (q != "-") fits &= q[0] == '!' ? !s.facts.count(q.substr(1)) : s.facts.count(q) > 0;
            if (std::string t = fits ? fill(r[3], k, s.many) : ""; !t.empty()) { out.push_back(std::move(t)); if (out.size() >= most || once) break; }
        }
        return out;
    };
    auto one = [&](const char* part) { auto r = rows(part, 1); return r.empty() ? std::string() : r[0]; };
    s.head = one("head");
    if (s.head.empty()) return false;
    s.text = rows("text", 4, false), s.brief = one("brief"), s.means = one("means"), s.go = one("go");
    s.hour = c.hour, s.rank = rankOf(s.key);
    const uint8_t shown = s.shows ? uint8_t(s.shows) : who;
    pictureFor(g, s, one("picture"), shown);
    if (s.at.x == 0 && s.at.y == 0 && !s.go.empty() && s.town >= 0) s.at = {c.ground->mapX(s.town), c.ground->mapY(s.town)}, s.far = 180e3;

    // Two of one hour share a page: several who do the same, or the greater above and the other below.
    const bool drawn = !stories_.empty() && stories_[0].drawn;
    if (!stories_.empty() && stories_.back().hour == c.hour) {
        Story& last = stories_.back();
        if (last.key == s.key && last.whom == s.whom && !drawn && s.key.starts_with("war.")) {
            Story joined;
            joined.key = s.key, joined.who = last.who, joined.whom = last.whom, joined.shows = last.shows, joined.also = last.also;
            for (const char* f : {"attack", "undeclared"}) if (last.facts.count(f) && s.facts.count(f)) joined.facts.insert(f);
            if (std::find(joined.who.begin(), joined.who.end(), int(who)) == joined.who.end()) joined.who.push_back(who);
            stories_.pop_back();
            return tellStory(g, std::move(joined));
        }
        // And one who falls upon several in one night: "Luxembourg lays down its arms" was the headline of 10 May 1940, with "at war with the Netherlands too, with Luxembourg too, with Belgium too" in small print beside it.
        if (last.key == s.key && last.whom != s.whom && !drawn && (s.key == "war.on_friend" || s.key == "war.others" || s.key == "war.by_us") && (s.key == "war.by_us" || last.who == s.who) && last.facts.count("attack") == s.facts.count("attack") && last.facts.count("undeclared") == s.facts.count("undeclared")) {
            Story joined;
            joined.key = s.key, joined.who = last.who, joined.whom = last.whom, joined.more = last.more, joined.shows = last.shows, joined.also = last.also;
            for (const char* f : {"attack", "undeclared"}) if (s.facts.count(f)) joined.facts.insert(f);
            joined.more.push_back(s.whom);
            if (s.key == "war.by_us") joined.who.push_back(who);
            stories_.pop_back();
            return tellStory(g, std::move(joined));
        }
        if (s.rank > last.rank && !drawn) { s.also = last.also; if (!last.brief.empty()) s.also.push_back(last.brief); last = std::move(s); }
        else if (s.key == "war.with_us" && std::any_of(last.text.begin(), last.text.end(), [&](auto& t) { return t.find(names[0]) != t.npos; })) {}        // it stands there already
        else if (last.also.size() < 3 && !s.brief.empty()) last.also.push_back(s.brief);
        else stories_.push_back(std::move(s));
        return true;
    }
    stories_.push_back(std::move(s));
    return true;
}

// The photograph that fits: what it shows, whose troops, which season and place; and not one of the last.
void Ui::pictureFor(app::Game& g, Story& s, const std::string& wants, uint8_t shown) {
    const Campaign& c = *g.war;
    const auto subjects = split(wants, ' ');
    const std::string id = shown ? idOf(c, shown) : "", town = s.town >= 0 ? s.townName : "";
    const int month = calendar::dateOf(c.hour / 24).month;
    const bool cold = month == 12 || month <= 2, bareTime = month >= 11 || month <= 3;
    int best = -1000;
    for (auto& p : pictures()) {
        int score = 0;
        const auto shows = split(p[1], ' ');
        for (size_t i = 0; i < subjects.size(); ++i) if (std::find(shows.begin(), shows.end(), subjects[i]) != shows.end()) { score = 40 - 6 * int(i); break; }
        if (!score) continue;
        const auto whose = split(p[2], ' ');
        if (p[2] == "*") score += 1;
        else if (std::find(whose.begin(), whose.end(), id) != whose.end()) score += 9;
        else continue;
        if (s.key.empty()) {}                                   // on the page of the divisions no season matters
        else if ((p[3] == "winter" && !cold) || (p[3] == "summer" && bareTime) || (p[3] == "late" && !bareTime)) continue;
        if (p[3] == "winter" || p[3] == "late") score += s.key.empty() ? -12 : 5;
        if (p[4] != "-" && !p[4].empty()) { if (p[4] != town) continue; score += 30; }
        const auto used = std::find(shownLately_.rbegin(), shownLately_.rend(), p[0]);
        if (used != shownLately_.rend()) score -= std::max(0, 24 - 4 * int(used - shownLately_.rbegin()));
        score = score * 16 + int((std::hash<std::string>()(p[0]) ^ size_t(c.hour) * 2654435761u) >> 7 & 15);
        if (score > best) best = score, s.picture = p[0], s.caption = p[5];
    }
    if (s.picture.empty()) return;
    shownLately_.push_back(s.picture);
    if (shownLately_.size() > 12) shownLately_.erase(shownLately_.begin());
    photos_.place(s.picture);
}

// By the words of who writes such an event: states.cpp, data/states/acts.tsv, data/world/states/acts.tsv.
static bool declared(const Event& e) {
    for (const char* w : {"eclares war", "oes to war with ", "nto the war with ", "s now at war with "}) if (e.text.find(w) != e.text.npos) return true;
    return false;
}
// A small country without an army on this map declares itself for a war that is on already: a line in the diary, no front page, and the clock goes on.
bool Ui::follows(const Campaign& c, const Event& e) {
    const int p = c.cabinets && e.what == Event::War ? c.cabinets.power[e.nation] : -1;
    return p >= 0 && e.nation != c.player && declared(e) && c.cabinets.data->powers[size_t(p)].weight <= 100 && c.nations[e.nation].start < 250000 && c.seat(e.nation) < 0;
}

// An event of the war that belongs on the front page. False: it is told as all others are.
bool Ui::great(app::Game& g, const Event& e, const std::string& why) {
    if (unseen_ > 5) return false;                              // no interface is drawn (--bare, films and measurements): nobody could put the page away
    const Campaign& c = *g.war;
    const uint8_t me = g.nation;
    const auto& books = mornings_.empty() ? c.nations : mornings_.back().nations;
    Story s;
    s.who = {e.nation}, s.whom = e.other;
    if (!why.empty()) s.known["why"] = why;
    switch (e.what) {
    case Event::War: {
        if (!e.other || !e.nation || ((e.other == me || e.nation == me) && warHolds_[WarDeclared] != 2)) return false;         // he does not want to be stopped for it
        const bool with = c.enemies(me, e.other), against = c.enemies(me, e.nation);
        if (const campaign::Split* h = c.splitOf(e.nation); h && h->half[1] == e.nation && h->half[0] == e.other) {     // a country at war with itself: split.cpp
            s.key = e.other == me ? "war.within.ours" : "war.within", s.shows = e.other;
            s.known["why"] = e.text + (e.text.ends_with('.') ? "" : ".");
            if (const auto* r = c.rowOf(*h)) { if (r->regime) s.facts.insert("regime"); if (r->tabled()) s.facts.insert("columns"); }
            // The largest towns of each, by name.
            for (int k : {0, 1}) {
                std::vector<const City*> towns;
                for (auto& t : c.ground->cities) if (!t.suburb && t.people >= 40 && c.owner[size_t(t.cell)] == h->half[k] && (c.seat(h->half[k]) < 0 || c.ground->byLand(t.cell, c.seat(h->half[k])))) towns.push_back(&t);
                std::stable_sort(towns.begin(), towns.end(), [](auto* a, auto* b) { return a->people > b->people; });
                std::vector<std::string> names;
                for (size_t i = 0; i < towns.size() && i < 4; ++i) names.push_back(english(towns[i]->name));
                if (!names.empty()) s.known[k ? "towns2" : "towns1"] = list(names), s.known[k ? "Towns2" : "Towns1"] = list(names);
            }
            for (int k : {0, 1}) { int64_t men = 0; for (auto& u : c.units) if (u.nation == h->half[k] && !u.gone_()) men += u.men; if (men >= 5000) s.known[k ? "army" : "army2"] = rough(men); }
            int64_t cut = 0;                                    // the men that the sea keeps from it
            for (auto& u : c.units) if (u.nation == e.nation && !u.gone_() && u.cell >= 0 && c.types[size_t(u.type)].kind != Type::Fortress && c.seat(e.nation) >= 0 && !c.ground->byLand(u.cell, c.seat(e.nation))) cut += u.men;
            if (cut >= 5000) s.known["Oversea"] = "Some " + rough(cut);
            if (const int at = c.seat(e.other); at >= 0) s.town = at, s.at = {c.ground->mapX(at), c.ground->mapY(at)}, s.far = 1500e3;
            break;
        }
        auto beside = [&](uint8_t a, uint8_t b) { return a < books.size() && books[a].friends.has(b) && (books[a].foes & foesThen(books, b)); };
        s.key = e.other == me ? "war.on_us" : e.nation == me ? "war.by_us" : beside(e.nation, e.other) ? "war.turns" : with && !against ? "war.with_us" : c.friends(me, e.other) && c.war(me) ? "war.on_friend" : "war.others";
        if (s.key == "war.by_us") s.who = {e.other}, s.shows = me;
        if (s.key == "war.on_us") s.shows = me;
        if (!declared(e)) s.facts.insert("undeclared");
        if (s.facts.count("undeclared") || (e.nation < c.nations.size() && std::any_of(c.units.begin(), c.units.end(), [&](auto& u) { return u.nation == e.nation && u.inField() && u.cell >= 0 && c.ground->home[size_t(u.cell)] == e.other; }))) s.facts.insert("attack");
        if (follows(c, e)) return false;
        if (s.key == "war.others") {                            // of strangers' wars those that matter: a great power's, or a neighbour's
            const int64_t men = std::max(c.nations[e.nation].start, c.nations[e.other].start);
            if (men < 250000) return false;
        }
        break;
    }
    case Event::TownFalls: {
        const City* town = nullptr;
        for (auto& k : c.ground->cities) if (k.capital && k.cell == e.cell) town = &k;
        if (!town) return false;
        const uint8_t home = town->country;
        s.whom = home, s.town = e.cell, s.townName = english(town->name), s.known["town"] = s.known["Town"] = s.townName, s.known["Takers"] = people(c.nations[e.nation].name);
        // "Belgian troops have taken back the capital of Belgium", when France's had: whose they are stands in the event.
        if (const size_t by = e.text.find(" is freed by "); by != std::string::npos) for (size_t i = 1; i < c.nations.size(); ++i) if (e.text.ends_with(" is freed by " + c.nations[i].name)) s.known["Takers"] = int(i) == me ? "Our" : people(c.nations[i].name), s.shows = int(i);
        s.known["people"] = people(c.nations[home].name), s.known["whose"] = the(c.nations[home].name), s.known["Whose"] = capital(the(c.nations[home].name));
        const bool freed = e.nation == home || c.friends(home, e.nation);
        if (!freed && c.nations[home].fallen) return false;     // its army has laid down its arms already: "if Belgium gives up", said the page about Brussels, ten hours after the page that told it
        if (!freed && e.nation != me && home != me && !c.enemies(me, home) && !c.friends(me, home) && !c.enemies(me, e.nation) && c.nations[home].start < 60000) return false;
        s.key = freed ? "capital.free" : home == me ? "capital.ours" : c.enemies(me, home) || (foesThen(books, me).has(home)) ? "capital.theirs" : c.friends(me, home) ? "capital.friend" : "capital.others";
        if (!s.shows) s.shows = home == me && !freed ? me : e.nation;
        break;
    }
    case Event::Treaty: {                                       // campaign/treaty.cpp: what was signed, in its own words
        const peace::Treaty* r = nullptr;
        for (auto& t : c.affairs.treaties) if (t.id == e.squadron) r = &t;
        if (!r || !c.cabinets) return false;
        const int us = c.cabinets.power[me];
        const bool first = us >= 0 && (r->first.has(us)), ours = first || (us >= 0 && (r->second.has(us)));
        s.key = ours ? "treaty.ours" : "treaty.others", s.who = {e.nation == me ? int(e.other) : int(e.nation)}, s.whom = e.nation == me || !first ? me : int(e.other), s.shows = me;
        if (!ours) s.whom = e.other;
        if (r->armistice) s.facts.insert("truce");
        s.facts.insert(first ? "won" : "lost"), s.facts.insert(r->hardest() >= 400 ? "hard" : r->hardest() < 120 ? "mild" : "fair");
        std::vector<std::pair<int, int>> order;                 // land first, then who governs, the army, the rest
        static const int weight[] = {0, 2, 4, 1, 5, 3, 3, 6, 7};
        for (size_t i = 0; i < r->draft.size() && i < r->lines.size(); ++i) order.push_back({weight[int(r->draft[i].kind)], int(i)});
        std::sort(order.begin(), order.end());
        for (size_t i = 0; i < order.size() && i < 4; ++i) s.known["article" + std::to_string(i + 1)] = r->lines[size_t(order[i].second)] + ".";
        if (order.size() > 4) s.known["more"] = number(int(order.size()) - 4);
        s.town = e.cell;
        break;
    }
    case Event::Exile: {                                        // a government goes abroad: an ally's, or one of a country we have taken
        const peace::Exile* x = c.exileOf(e.nation);
        if (!x || (e.nation != me && !c.friends(me, e.nation) && !c.enemies(me, e.nation))) return false;
        s.key = "exile", s.shows = e.other;
        s.facts.insert(e.nation == me ? "ours" : e.other == me ? "guest" : c.enemies(me, e.nation) ? "hostile" : "ally");
        s.known["seat"] = english(c.city(e.other));
        if (x->men >= 1000) s.known["men"] = rough(x->men);
        if (x->ships >= 20) s.known["tons"] = thousands(x->ships) + ",000";
        s.town = e.cell;
        break;
    }
    case Event::Freed: {
        if (e.nation != me && !c.friends(me, e.nation) && !c.enemies(me, e.other)) return false;
        s.key = "freed", s.shows = c.owner[size_t(std::max(0, c.seat(e.nation)))];
        for (auto& x : c.affairs.freed) if (x.land == e.nation && x.from == e.other) { s.known["held"] = say("%d", int(x.day - x.since)); if (x.host) s.known["seat"] = english(c.city(x.host)); }
        {   // how many live there, by the lands that are its own
            std::set<int> own;
            for (int q : c.ground->landCells) if (c.law[size_t(q)] == e.nation) own.insert(c.ground->area[size_t(q)]);
            int64_t all = 0;
            for (int a : own) if (size_t(a) < c.affairs.land.size() && c.affairs.land[size_t(a)] >= 0) all += c.affairs.data->lands[size_t(c.affairs.land[size_t(a)])].people;
            if (all >= 1000) s.known["souls"] = say("%.1f million", double(all) / 1000);
        }
        s.town = e.cell;
        break;
    }
    case Event::Broken:
        if (e.nation != me && e.other != me && !c.enemies(me, e.nation) && !c.friends(me, e.other)) return false;
        s.key = "broken", s.shows = e.nation;
        if (e.nation == me) s.facts.insert("ours");
        if (c.friends(e.nation, c.owner[size_t(std::max(0, c.seat(e.other)))])) s.facts.insert("march");
        s.town = e.cell;
        break;
    case Event::Fallen: {
        if (std::any_of(c.affairs.treaties.begin(), c.affairs.treaties.end(), [&](auto& t) { return t.id == e.squadron; })) return false;         // the page of the treaty tells it
        const Nations was = foesThen(books, me);
        for (auto& h : c.splits) if (h.half[0] == e.nation && !h.runs() && h.over == e.hour / 24 && e.text.starts_with("The war in ")) {       // and it is over: one is left
            s.key = "within.over", s.shows = e.nation, s.whom = 0, s.facts.insert(h.won == 1 ? "other" : "state");
            s.known["victor"] = the(h.won == 1 ? h.name : std::string("government"));
            if (const int d = h.over - h.since; true) s.known["long"] = d < 60 ? d < 14 ? std::string("a week") : say("%d weeks", d / 7) : say("%d months", d / 30);
            if (const auto* r = c.rowOf(h); r && r->regime) s.facts.insert("regime");
            break;
        }
        if (s.key.empty() && std::any_of(c.splits.begin(), c.splits.end(), [&](auto& h) { return (h.half[0] == e.nation || h.half[1] == e.nation) && (h.runs() || h.over == e.hour / 24); })) return false;         // the page of its end tells it
        if (!s.key.empty()) break;
        if (!c.nations[e.nation].foes) s.facts.insert("truce");
        s.key = e.nation == me ? "falls.us" : c.enemies(me, e.nation) || was.has(e.nation) || (account_.foes.has(e.nation) && account_.open) ? "falls.foe" : c.friends(me, e.nation) ? "falls.friend" : "falls.others";
        s.whom = 0, s.shows = e.nation;
        if (s.key == "falls.others" && c.nations[e.nation].start < 60000) return false;
        if (e.nation != me && c.nations[e.nation].start < 5000) return false;      // Luxembourg: no divisions of anybody's "fought there", and the page of the attack is the page of that day
        if (s.key == "falls.foe" || s.key == "falls.us") s.review = true;
        break;
    }
    case Event::Front: {
        if (e.nation != me || e.unit < 0 || e.hq >= 0) return false;         // front.cpp: divisions of ours are shut in; all other news of a front names a staff
        const int n = int(std::count_if(c.units.begin(), c.units.end(), [&](auto& u) { return u.nation == me && u.inField() && u.cell >= 0 && u.cut > 0 && c.types[size_t(u.type)].men >= 9000 && c.ground->apart(u.cell, e.cell) <= 12; }));
        if (n < 3) return false;
        s.key = "shut.ours", s.who = {me}, s.whom = 0, s.known["N"] = capital(number(n)), s.known["n"] = number(n), s.shows = me;
        const std::string at = c.place(e.cell);
        s.known["place"] = (at.find(" of ") != at.npos ? "" : "at ") + at;
        s.at = {c.ground->mapX(e.cell), c.ground->mapY(e.cell)}, s.far = 180e3;
        break;
    }
    case Event::Shore: {                                        // landing.cpp: a great landing, and a great coming away, with what they cost. The dead and those who are left stand first
        if (e.weight < 3 || e.cell < 0) return false;
        const bool ours = e.nation == me || c.friends(me, e.nation), away = e.text.find(" been brought away from ") != e.text.npos, failed = e.text.find(" has failed") != e.text.npos || e.text.find(" is lost") != e.text.npos, holds = e.text.find(" holds: ") != e.text.npos || e.text.find(" strip of sand: ") != e.text.npos || e.text.find(" is in the hands of ") != e.text.npos || e.text.find(" is in our hands: ") != e.text.npos;
        if (!away && !failed && !holds) return false;           // that the first men are ashore is a slip: how it ends nobody knows yet
        s.key = away ? ours ? "away.ours" : "away.theirs" : failed ? ours ? "shore.lost.ours" : "shore.lost.theirs" : ours ? "shore.ours" : "shore.on_us";
        s.who = {e.nation}, s.whom = e.other, s.shows = e.nation, s.town = e.cell, s.townName = "";
        const std::string at = c.place(e.cell);
        s.known["place"] = (at.find(" of ") != at.npos ? "" : "at ") + at;
        const size_t cut = holds ? e.text.find(": ") : failed ? e.text.find(". ") : e.text.npos;
        s.known["cost"] = capital(english(cut == e.text.npos ? e.text : e.text.substr(cut + 2))) + (e.text.back() == '.' ? "" : ".");
        s.at = {c.ground->mapX(e.cell), c.ground->mapY(e.cell)}, s.far = 150e3;
        break;
    }
    case Event::Arrives:
        if (e.weight == 3 && e.other == me && e.nation != me) {
            s.key = "leaves.friend", s.shows = e.nation;
            if (const size_t cut = e.text.find(": "); cut != e.text.npos) s.known["why"] = capital(e.text.substr(cut + 2)) + (e.text.back() == '.' ? "" : ".");
        }
        else if (e.weight == 2 && e.unit >= 0 && e.other && (e.nation == me || c.friends(me, e.nation))) {
            s.key = e.nation == me ? "lands.ours" : "lands.friend", s.shows = e.nation;
            s.known["unit"] = c.units[size_t(e.unit)].name;
            s.known["whose"] = the(c.nations[e.other].name);
            std::string at = c.place(e.cell);
            // They come over a quay, and it has a name: the diary said "at Le Havre", the front page "south of Le Havre".
            if (c.sea) for (auto& q : c.sea.book->ports) if (const int k = c.ground->cellAt(q.at.x, q.at.y); k >= 0 && c.ground->apart(k, e.cell) <= 1) { at = english(q.name); break; }
            s.known["place"] = (at.find(" of ") != at.npos ? "" : "at ") + at;
        } else return false;
        s.town = e.cell, s.townName = "";
        break;
    case Event::Fought: {                                       // a battle he has seen company by company: only a great one
        if (e.nation != me || e.weight < 2 || e.cell < 0) return false;
        s.key = c.friends(me, c.owner[size_t(e.cell)]) ? "battle.won" : "battle.lost", s.who = {me}, s.whom = 0, s.shows = me;
        const std::string at = c.place(e.cell);
        s.known["place"] = (at.find(" of ") != at.npos ? "" : "at ") + at;
        if (const size_t cut = e.text.find(": "); cut != e.text.npos) s.known["cost"] = capital(e.text.substr(cut + 2)) + (e.text.back() == '.' ? "" : ".");
        s.at = {c.ground->mapX(e.cell), c.ground->mapY(e.cell)}, s.far = 60e3;
        break;
    }
    default: return false;
    }
    // The page comes rarely: what is less than our own fate comes as a slip when its like was on the front page a day ago.
    const std::string key = s.key;
    if (rankOf(key) < rankOf("war.with_us") || (key == "war.with_us" && c.nations[e.nation].start < 250000)) {         // a great power that comes in on our side is no lesser news because another did so this morning
        for (auto& [what, when] : told_) if (what == key && c.hour - when.first < 36 && !(stories_.size() && stories_.back().hour == c.hour)) return false;
    }
    if (!tellStory(g, std::move(s))) return false;
    told_.push_back({key, {c.hour, std::max(0, e.cell)}});
    return true;
}

// Divisions lost one after another, or shut in together: an army that is no more. Looked at once an hour.
// A step of a path that all of Europe reads about, ours or another country's: src/states/paths.cpp. It is told in the hour after the governments have met.
void Ui::storyPaths(app::Game& g) {
    const Campaign& c = *g.war;
    if (!c.cabinets || !g.nation) return;
    for (auto& a : c.acts) if (a.what == states::What::Step && a.row >= 0 && a.day + 2 >= c.hour / 24 && a.day * 24 + 23 > warOldHour_) {
        const auto& row = c.cabinets.data->acts[size_t(a.row)];
        if (row.step < 0) continue;
        const auto& t = c.cabinets.data->steps[size_t(row.step)];
        const uint8_t who = c.cabinets.nation[size_t(row.power)];
        if (t.page.empty() || !who) continue;
        const bool lost = !a.due && c.cabinets.states.stride(row.step).state == states::States::Stride::Lost;
        if (!a.due && !lost) continue;
        Story s;
        s.key = t.page + (lost ? ".lost" : ""), s.who = {who}, s.whom = 0, s.shows = who;
        if (std::any_of(told_.begin(), told_.end(), [&](auto& x) { return x.first == s.key; })) continue;
        if (who == g.nation) s.facts.insert("ours"); else if (c.enemies(g.nation, who)) s.facts.insert("foe");
        for (auto& k : c.ground->cities) if (k.capital && k.country == who) s.town = k.cell, s.townName = english(k.name), s.known["town"] = s.townName;
        if (!t.leader.empty()) s.known["leader"] = t.leader;
        const std::string key = s.key;
        if (tellStory(g, std::move(s))) told_.push_back({key, {c.hour, 0}}), hush(g), g.report("war held: the front page, " + key);
    }
}
void Ui::storyHour(app::Game& g) {
    storyPaths(g);
    const Campaign& c = *g.war;
    const uint8_t me = g.nation;
    if (!me || !c.war(me)) return;
    std::erase_if(told_, [&](auto& t) { return c.hour - t.second.first > 12 * 24; });
    auto toldNear = [&](const std::string& what, int cell) { return std::any_of(told_.begin(), told_.end(), [&](auto& t) { return t.first == what && c.ground->apart(t.second.second, cell) < 25; }); };
    // Lost since three days, near one place.
    std::map<uint8_t, std::vector<const Event*>> lost;
    for (auto e = c.events.rbegin(); e != c.events.rend() && e->hour > c.hour - 72; ++e)
        if ((e->what == Event::Lost || e->what == Event::Interned) && e->weight > 0 && e->cell >= 0 && c.hears(me, *e) && (e->nation == me || c.enemies(me, e->nation)) && !c.nations[e->nation].fallen) lost[e->nation].push_back(&*e);
    for (auto& [n_, all] : lost) {
        const uint8_t n = n_;
        const std::string key = n == me ? "lost.ours" : "lost.theirs";
        const int whole = int(std::count_if(c.units.begin(), c.units.end(), [&](auto& u) { return u.nation == n && u.men > 3000; })), least = n == me ? std::max(3, whole / 20) : std::max(5, whole / 12);
        if (int(all.size()) < least || std::none_of(all.begin(), all.end(), [&](auto* a) { return a->hour > warOldHour_ + 1; })) continue;       // what had happened when the war was opened he knows
        for (auto* a : all) {
            std::vector<const Event*> near;
            for (auto* b : all) if (c.ground->apart(a->cell, b->cell) <= 12) near.push_back(b);
            if (int(near.size()) < least || toldNear(key, a->cell)) continue;
            const bool over = std::none_of(c.units.begin(), c.units.end(), [&](auto& u) { return u.nation == n && u.inField() && u.cut >= 24 && u.cell >= 0 && c.ground->apart(u.cell, a->cell) <= 12 && u.men > 3000; });
            if (!over) continue;                                // it goes on
            Story s;
            s.key = key, s.who = {n}, s.whom = 0, s.shows = n, s.at = {c.ground->mapX(a->cell), c.ground->mapY(a->cell)}, s.far = 180e3;
            s.known["n"] = number(int(near.size())), s.known["N"] = capital(number(int(near.size())));
            const std::string at = c.place(a->cell);
            s.known["place"] = (at.find(" of ") != at.npos ? "" : "at ") + at;
            std::vector<std::string> names;
            for (auto* b : near) if (b->unit >= 0 && names.size() < 3) { std::string name = c.units[size_t(b->unit)].name; if (const size_t i = name.find(" ("); i != name.npos) name.resize(i); names.push_back("the " + name); }
            if (n == me && near.size() <= 3) s.known["names"] = capital(list(names));
            int64_t taken = c.nations[n].prisoners;
            for (auto t = c.tolls.rbegin(); t != c.tolls.rend(); ++t) if (t->nation == n && t->day <= c.hour / 24 - 4) { taken -= t->prisoners; break; }
            if (taken > 1000) s.known["taken"] = rough(taken);
            told_.push_back({key, {c.hour, a->cell}});
            if (tellStory(g, std::move(s))) hush(g), g.report("war held: the front page, " + key);
            return;
        }
    }
    // Of theirs, those he has shut in: only divisions that have been seen.
    if (c.hour % 6) return;
    std::vector<int> shut;
    for (auto& [unit, k] : seen_) if (c.enemies(me, k.nation) && c.units[size_t(unit)].cut >= 24 && c.units[size_t(unit)].inField() && c.units[size_t(unit)].cell >= 0 && c.units[size_t(unit)].men > 3000) shut.push_back(unit);
    for (int a : shut) {
        const Unit& u = c.units[size_t(a)];
        int near = 0, ours = 0;
        int64_t men = 0;
        for (int b : shut) if (const Unit& o = c.units[size_t(b)]; o.nation == u.nation && c.ground->apart(u.cell, o.cell) <= 10) ++near, men += o.men;
        if (near < 5 || toldNear("shut.theirs", u.cell)) continue;
        for (auto& o : c.units) ours += o.nation == me && o.inField() && o.cell >= 0 && c.ground->apart(u.cell, o.cell) <= 12;
        if (ours < 3) continue;                                 // somebody else's
        Story s;
        s.key = "shut.theirs", s.who = {u.nation}, s.whom = 0, s.shows = me, s.at = {c.ground->mapX(u.cell), c.ground->mapY(u.cell)}, s.far = 180e3;
        s.known["N"] = capital(number(near)), s.known["n"] = number(near), s.known["men"] = rough(men);
        const std::string at = c.place(u.cell);
        s.known["place"] = (at.find(" of ") != at.npos ? "" : "at ") + at;
        told_.push_back({"shut.theirs", {c.hour, u.cell}});
        if (c.hour <= warOldHour_ + 6) continue;
        if (tellStory(g, std::move(s))) hush(g), g.report("war held: the front page, shut.theirs");
        return;
    }
}

// Where the paper is printed: the capital while it is ours, then the largest town still held, then with whoever fights beside us.
static std::string paperTown(const Campaign& c, uint8_t me) {
    const City* best = nullptr;
    auto worth = [&](const City& k) { return (k.capital ? 100000 : 0) + k.people; };
    for (auto& k : c.ground->cities) if (k.country == me && c.owner[size_t(k.cell)] == me && !c.nations[me].fallen && (!best || worth(k) > worth(*best))) best = &k;
    if (!best) for (auto& k : c.ground->cities) if (k.capital && k.country && k.country != me && c.friends(me, k.country) && c.owner[size_t(k.cell)] == k.country && !c.nations[k.country].fallen && (!best || c.nations[k.country].start > c.nations[best->country].start)) best = &k;
    return best ? english(best->name) : "";
}

// To look at the pages one after another, without waiting for a war to bring them: WW2_PAGE=shut.ours,lands.friend or all, in a game that a script plays. The country is the player's, the
// war as it stands, the figures out of it; only that it happened is not true.
void Ui::storyTry(app::Game& g) {
    static std::vector<std::string> keys = [] {
        const char* w = std::getenv("WW2_PAGE");
        std::vector<std::string> k = split(w ? w : "", ',');
        if (k.size() == 1 && k[0] == "all") { k.clear(); for (auto& r : pages()) if (r[1] == "head" && std::find(k.begin(), k.end(), r[0]) == k.end()) k.push_back(r[0]); }
        return k;
    }();
    if (!g.trace || keys.empty() || !stories_.empty() || !g.nation) return;
    const Campaign& c = *g.war;
    const uint8_t me = g.nation;
    int foe = 0, friend_ = 0, other = 0;
    for (size_t i = 1; i < c.nations.size(); ++i) if (int(i) != me && !c.nations[i].fallen && c.nations[i].start > 50000) (c.enemies(me, uint8_t(i)) ? foe : c.friends(me, uint8_t(i)) ? friend_ : other) = int(i);
    if (!foe) foe = other;
    if (!friend_) friend_ = other;
    Story s;
    s.key = keys.front(), keys.erase(keys.begin());
    if (s.key.ends_with("+")) {                                 // "war.on_friend+": one who falls upon three in one night, told one after the other, as it comes
        s.key.pop_back();
        for (size_t i = 1; i < c.nations.size() && i < 64; ++i) if (c.nations[i].name == "Germany") foe = int(i);
        for (const char* name : {"Luxembourg", "Belgium", "Netherlands"}) for (size_t i = 1; i < c.nations.size() && i < 64; ++i) if (c.nations[i].name == name) { Story one = s; one.who = {foe}, one.whom = int(i), one.shows = foe, one.facts = {"attack", "undeclared"}; tellStory(g, std::move(one)); }
        hush(g);
        return;
    }
    const std::string what = s.key.substr(s.key.find('.') + 1);
    const int him = what == "ours" || what == "us" ? me : what == "friend" ? friend_ : what == "others" || what == "free" ? other : foe;
    int seat = -1;
    for (auto& k : c.ground->cities) if (k.capital && k.country == him) seat = k.cell, s.townName = english(k.name);
    if (s.key.starts_with("war.")) s.who = {s.key == "war.with_us" ? friend_ : s.key == "war.others" ? other : foe}, s.whom = s.key == "war.on_us" ? me : s.key == "war.on_friend" ? friend_ : s.key == "war.others" ? friend_ : foe, s.shows = s.key == "war.by_us" || s.key == "war.on_us" ? me : s.who[0], s.facts = {"attack", "undeclared"};
    else if (s.key.starts_with("capital.")) s.who = {what == "ours" || what == "friend" ? foe : me}, s.whom = him, s.shows = s.who[0], s.town = seat, s.known = {{"Town", s.townName}, {"town", s.townName}, {"Takers", people(c.nations[size_t(s.who[0])].name)}, {"people", people(c.nations[size_t(him)].name)}, {"whose", the(c.nations[size_t(him)].name)}};
    else {
        s.who = {s.key.starts_with("lands.") || s.key.starts_with("leaves.") ? what == "ours" ? me : friend_ : him}, s.shows = s.who[0], s.town = seat, s.townName.clear();
        const std::string at = seat >= 0 ? c.place(seat) : "";
        s.known = {{"N", "Six"}, {"n", "six"}, {"place", "at " + at}, {"whose", the(c.nations[size_t(what == "ours" ? friend_ : me)].name)}, {"men", "78,000"}, {"seat", "Paris"}, {"held", "214"}, {"souls", "8.4 million"}, {"tons", "240,000"}, {"article1", "Austria is a free country again."}, {"article2", "Danzig is a free city again."}, {"article3", "Germany keeps an army of 36 divisions."}, {"article4", "All prisoners of war go home."}, {"taken", "52,000"}, {"cost", "The place is ours. 1,400 of our 21,000 lost, about 2,300 of theirs."}, {"names", "The 11th, the 24th and the 45th Infantry Division"}, {"unit", "1st Infantry Division"}};
        s.review = s.key == "falls.foe" || s.key == "falls.us";
        if (s.key == "exile" || s.key == "freed" || s.key == "broken" || s.key.starts_with("treaty.")) s.who = {foe}, s.whom = friend_, s.facts.insert(s.key == "exile" ? "hostile" : "won");
    }
    if (tellStory(g, std::move(s))) hush(g);
}

// ---- How it lies there ------------------------------------------------------------------------------------------------------
void Ui::storyLay(app::Game& g) {
    std::erase_if(stories_, [&](auto& s) { return !s.open && g.war->hour - s.hour > 48; });         // he was at a battle all the while: the diary has it
    storyTry(g);
    if (stories_.empty() || stories_[0].open || !aloft_ || !begun_ || fronts() || modal() || lead_.stage == Leading::Coming) return;
    Story& s = stories_[0];
    s.open = true, s.ran = !g.paused || newsAt_ == g.minutes(), g.paused = true, storyAt_ = time_;
    wire_.clear();
    if (g.trace) owed_.push_back({g.war->hour, s.head});
    sound::play(sound::Cue::Paper);
    const std::string& k = s.key;
    sound::event(k.starts_with("war.") ? sound::Event::War : k == "capital.ours" || k == "capital.friend" ? sound::Event::CapitalLost : k.starts_with("capital.") ? sound::Event::CapitalTaken : k.starts_with("falls.") ? sound::Event::Armistice : sound::Event::Silence);
}
void Ui::storyClose(app::Game& g, bool go) {
    if (stories_.empty() || !stories_[0].open) return;
    const Story s = std::move(stories_[0]);
    stories_.erase(stories_.begin());
    sound::eventOver();
    sound::play(sound::Cue::Paper);
    if (go && (s.at.x != 0 || s.at.y != 0)) g.lookAt(s.at.x, s.at.y, s.far > 0 ? s.far : 250e3);
    else if (!go && s.ran && stories_.empty() && !ask_ && !pool_ && !lull_ && !slips_.his()) g.paused = false;
}
bool Ui::storyKey(app::Game& g, int k) {
    if (stories_.empty() || !stories_[0].open) return false;
    if (k == SDLK_F11) return false;
    if (k == SDLK_SPACE) { stories_[0].ran = true, storyClose(g, false); if (stories_.empty()) g.paused = false; }
    else if (k == SDLK_RETURN || k == SDLK_ESCAPE) storyClose(g, false);
    return true;
}

namespace {
std::vector<std::string> broken(const Text& t, std::string_view w, const Text::Style& st, float width) {
    std::vector<std::string> out(1);
    while (!w.empty()) {
        const size_t n = std::min(w.find(' '), w.size());
        std::string next = out.back().empty() ? std::string(w.substr(0, n)) : out.back() + " " + std::string(w.substr(0, n));
        if (out.back().empty() || t.width(next, st) <= width) out.back() = std::move(next);
        else out.push_back(std::string(w.substr(0, n)));
        w.remove_prefix(std::min(n + 1, w.size()));
    }
    return out;
}
float print(Paint& p, float x, float y, std::string_view w, const Text::Style& st, Align a = Left) {
    const float n = p.t.width(w, st), at = a == Left ? x : a == Centre ? x - n / 2 : x - n;
    p.t.add(at, y, w, st);
    if (Paint::said) Paint::said->push_back({std::string(w), at, y});
    return n;
}
}  // namespace

// The photograph in its frame; the paper of the block shows as long as it has not come.
void Ui::photograph(Paint& p, Rect r, const std::string& name, uint32_t ink, uint32_t paper, bool print_) {
    const float want = (r.x1 - r.x0) / (r.y1 - r.y0), is = 1.5f, l = std::max(1.0f, p.s);
    float uv[4] = {0, 0, 1, 1};
    if (want > is) { const float h = is / want; uv[1] = (1 - h) * 0.45f, uv[3] = uv[1] + h; }
    else { const float w = want / is; uv[0] = (1 - w) / 2, uv[2] = uv[0] + w; }
    if (const int at = photos_.place(name); at >= 0) p.t.photo(r.x0, r.y0, r.x1, r.y1, at, uv, ink, paper, print_);
    else p.t.box(r.x0, r.y0, r.x1, r.y1, alpha(ink, 0.25f));
    if (!print_) p.t.frame(r.x0, r.y0, r.x1, r.y1, l, alpha(ink, 0.6f));
}

void Ui::pictured(Paint& p, app::Game& g, Rect r, const std::string& key) {
    auto [at, fresh] = clips_.try_emplace(key, "");
    if (fresh && g.war) for (auto& row : pages()) if (row[1] == "picture" && row[0] == key) {
        Story one;
        pictureFor(g, one, row[3], g.nation), at->second = one.picture;
    }
    if (!at->second.empty()) p.t.paper(r.x0, r.y0, r.x1, r.y1, rgb(0xf4eedd), 7 * p.s, p.s, 34), photograph(p, r, at->second, kInk, rgb(0xf4eedd), true);
}
// Beside a paper that decides something great lies a photograph: pages.tsv, the rows "paper.WORD", the word before the colon of the paper's id. Most papers have none.
void Ui::clipped(Paint& p, app::Game& g, Rect sheet, const std::string& id) {
    const float s = p.s, w = 270 * s, h = w / 1.5f, x = sheet.x0 - w + 34 * s, y = sheet.y0 + 30 * s;
    if (x < 300 * s || !g.war) return;                          // no room for it beside the armies
    auto [at, fresh] = clips_.try_emplace(id, "");
    if (fresh) for (auto& r : pages()) if (r[1] == "picture" && r[0] == "paper." + id.substr(0, id.find(':'))) {
        Story one;
        one.key = r[0], pictureFor(g, one, r[3], g.nation), at->second = one.picture;
    }
    if (!at->second.empty()) p.t.paper(x, y, x + w, y + h, rgb(0xf4eedd), 9 * s, s, 33), photograph(p, {x, y, x + w, y + h}, at->second, kInk, rgb(0xf4eedd), true);
}

void Ui::storySheet(Paint& p, app::Game& g) {
    if (stories_.empty() || !stories_[0].open) return;
    Story& it = stories_[0];
    it.drawn = true;
    Paint page = p;
    page.s *= std::clamp(std::min((p.v.h / p.s - 40) / 660, (p.v.w / p.s - 60) / 760), 1.0f, 1.32f);       // it is the one thing to look at: as large as the window lets it be
    storyPage(page, g, it);
}
void Ui::storyPage(Paint& p, app::Game& g, Story& it) {
    const Campaign& c = *g.war;
    const float s = p.s, l = std::max(1.0f, std::floor(s)), w = 760 * s, in = 44 * s;
    const int day = it.hour / 24;
    p.t.box(0, 0, p.v.w, p.v.h, rgb(0x100d0a, 130));
    hots_.push_back({{0, 0, p.v.w, p.v.h}, {}, {}});

    // How high it is: headline and columns first.
    const float wide = w - 2 * in;
    float size = 47;
    std::vector<std::string> head;
    for (; size > 27; size -= 1) { head = broken(p.t, it.head, {size * s, kPrint, 0, 0, Text::Headline}, wide); if (head.size() == 1 || (head.size() == 2 && size <= 40)) break; }
    if (head.size() == 2) for (float narrow = wide - 12 * s; narrow > wide / 2; narrow -= 12 * s) {       // two lines of about one length, not one word below
        auto even = broken(p.t, it.head, {size * s, kPrint, 0, 0, Text::Headline}, narrow);
        if (even.size() > 2) break;
        head = std::move(even);
    }
    const float high = float(head.size()) * size * 1.06f * s;
    const bool picture = !it.picture.empty();
    const float room = p.v.h - 48 * s;
    float pw = picture ? 440 * s : 0, ph = pw / 1.5f;
    const float gap = 22 * s, cw = picture ? wide - pw - gap : (wide - gap) / 2;
    Text::Style body{19 * s, kPrint, 0, 0, Text::Print};
    float step = 0, alsoHigh = 0, textHigh = 0;
    std::vector<std::string> lines;
    std::vector<size_t> begins;
    std::vector<std::vector<std::string>> also;
    for (float z = 19; z > 14; z -= 0.5f) {                     // as large as the column beside the photograph holds
        body.size = z * s, step = z * 1.25f * s, lines.clear(), begins.clear(), also.clear(), alsoHigh = 0;
        for (auto& t : it.text) { begins.push_back(lines.size()); for (auto& q : broken(p.t, t, body, cw - 1 * s)) lines.push_back(q); }
        for (auto& t : it.also) also.push_back(broken(p.t, t, body, cw)), alsoHigh += float(also.back().size()) * step + 6 * s;
        if (!also.empty()) alsoHigh += 30 * s;
        textHigh = picture ? float(lines.size()) * step + float(begins.size()) * 9 * s + alsoHigh : (float(lines.size()) / 2 + 1.5f) * step + alsoHigh;
        if (textHigh <= ph || !picture) break;
    }
    const std::vector<std::string> means = it.means.empty() ? std::vector<std::string>{} : p.wrap(it.means, 14.5f, wide - 24 * s - 190 * s);
    const float slip = (it.means.empty() ? 52 : std::max(74.0f, 40 + 19 * float(means.size()))) * s;
    const float above = 92 * s + high + 14 * s, below = 30 * s + slip + 22 * s;
    const float bodyHigh = std::max(picture ? ph + 20 * s : 0, textHigh);
    if (above + bodyHigh + below > room && picture && ph + 20 * s > textHigh) ph = std::max(textHigh - 20 * s, room - above - below - 20 * s);      // the picture gives way, not the text
    const float h = std::min(room, above + std::max(picture ? ph + 20 * s : 0, textHigh) + below);
    const float x0 = std::floor(p.v.w / 2 - w / 2), y0 = std::floor(p.v.h / 2 - h / 2), x = x0 + in, e = x0 + w - in;
    const Laid laid = lay(p, 31);
    p.t.paper(x0, y0, x0 + w, std::floor(y0 + h), kNews, 22 * s, s, 31);

    // The head of the paper.
    float y = y0 + 22 * s;
    p.t.box(x, y, e, y + 3 * l, kPrint), y += 36 * s;
    print(p, (x + e) / 2, y, "The Meridian", {31 * s, kPrint, 0, 0.02f, Text::Headline}, Centre);
    y += 9 * s, p.t.box(x, y, e, y + l, kPrint), y += 17 * s;
    static const char* const week[] = {"Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday", "Sunday"};
    const std::string home = paperTown(c, g.nation);
    const Text::Style small{12.5f * s, kPrint, 0, 0, Text::Print};
    print(p, x, y - 4 * s, (home.empty() ? "" : home + ", ") + week[((day + 2) % 7 + 7) % 7] + ", " + dateOf(day), small);
    print(p, e, y - 4 * s, "Special edition", small, Right);
    p.emblem((x + e) / 2, y - 8 * s, 10 * s, c.nations[g.nation].name);
    y += 3 * s, p.t.box(x, y, e, y + l, kPrint);

    // The headline over the whole page.
    y += (size * 0.98f + 8) * s;
    for (auto& q : head) print(p, (x + e) / 2, y, q, {size * s, kPrint, 0, 0, Text::Headline}, Centre), y += size * 1.06f * s;
    y += (14 - size * 0.62f) * s;
    const float top = y;

    // The photograph, and beside it what has happened.
    float cx = x;
    if (picture) {
        photograph(p, {std::floor(x), std::floor(top), std::floor(x + pw), std::floor(top + ph)}, it.picture, kPrint, kNews);
        print(p, x, top + ph + 14 * s, it.caption, {12 * s, kPale, 0, 0, Text::Print});
        cx = x + pw + gap, p.t.box(cx - gap / 2, top, cx - gap / 2 + l, top + std::max(ph, textHigh), alpha(kPrint, 0.35f));
    }
    y = top + body.size * 0.74f;
    size_t n = 0;
    const size_t half = picture ? lines.size() : (lines.size() + 1) / 2;
    for (size_t i = 0; i < lines.size(); ++i) {
        if (i && i == half) cx += cw + gap, y = top + body.size * 0.74f;
        if (n < begins.size() && begins[n] == i) { if (i && y > top + 13 * s) y += 9 * s; ++n; }
        print(p, cx, y, lines[i], body), y += step;
    }
    if (!also.empty()) {
        y += 2 * s, p.t.box(cx, y - 12 * s, cx + 40 * s, y - 12 * s + 2 * l, kPrint), y += 8 * s;
        print(p, cx, y, "Also today", {14 * s, kPrint, 0, 0, Text::Headline}), y += step;
        for (auto& t : also) { for (auto& q : t) print(p, cx, y, q, body), y += step; y += 6 * s; }
    }

    // What it is to him: a slip of his own staff, clipped to the paper, with the button that leads there.
    const float sy = y0 + h - 22 * s - slip;
    p.t.paper(std::floor(x - 14 * s), std::floor(sy), std::floor(e + 14 * s), std::floor(sy + slip), kPaper, 7 * s, s, 32);
    p.t.box(std::floor(x - 14 * s), std::floor(sy), std::floor(x - 14 * s) + 3 * l, std::floor(sy + slip), kRed);
    if (!means.empty()) {
        p.sign(x, sy + 19 * s, "What it means for us", 12, kFaint);
        for (size_t i = 0; i < means.size(); ++i) p.type(x, sy + (39 + 19 * float(i)) * s, means[i], 14.5f);
    }
    const float by = sy + slip / 2, bw = 158 * s, bh = 26 * s;
    if (!it.go.empty()) {
        const Rect first{e - bw, by - bh - 3 * s, e, by - 3 * s};
        button(p, first, it.go.c_str(), 0, false, [this, &g, review = it.review, lab = it.lab, foe = it.key == "falls.foe" && !it.who.empty() ? it.who[0] : 0] { storyClose(g, !review && lab < 0); if (review && !accountDue_) reviewOpen(g, foe); if (lab >= 0) { if (const int d = labDesign(g, lab); d >= 0) labOrder(g, d); else labOpen(g, lab); } }, kRed, "story:go");
        stamp(p, first, it.go, kRed);
        button(p, {e - bw, by + 3 * s, e, by + bh + 3 * s}, "Continue", 0, false, [this, &g] { storyClose(g, false); }, kInk, "story:on");
    } else button(p, {e - bw, by - bh / 2, e, by + bh / 2}, "Continue", 0, false, [this, &g] { storyClose(g, false); }, kInk, "story:on");
}
}  // namespace ui
