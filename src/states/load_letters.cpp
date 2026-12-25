// data/countries/<ID>/letters.txt: who writes to a government that others court, and when (docs/questions.md, section 6). One line, one thing: a word, a space, the rest.
// A letter is a Data::Matter like the questions of a quarter: it lies on the same desk, one paper at a time, and is answered in the same way. It has no quarter of its own, only what has to be so.
// Read twice: first the names, so that every condition can speak of what a letter was answered; then what they need and do.
#include "states.hpp"
#include "table.hpp"
#include "lines.hpp"
#include <algorithm>
#include <cstdlib>

namespace states {
namespace {
std::string fileOf(const std::string& folder, const Data& d, size_t p) { return folder + "/../countries/" + d.powers[p].id + "/letters.txt"; }
}  // namespace

int Data::letter(const std::string& id) const { for (size_t i = 0; i < matters.size(); ++i) if (matters[i].letter && matters[i].id == id) return int(i); return -1; }

bool lettersNamed(const std::string& folder, Data& d, size_t from, std::string& error) {
    for (size_t p = from; p < d.powers.size(); ++p) {
        std::vector<Line> l;
        const std::string file = fileOf(folder, d, p);
        if (!lines(file, l)) continue;
        bool other = false;
        for (auto& x : l) if (x.word == "half") other = x.rest == "other"; else if (x.word == "letter") {
            if (x.rest.empty() || d.letter(x.rest) >= 0 || d.row(x.rest) >= 0) return error = file + ":" + std::to_string(x.number) + ": a letter without a name, or one that is there twice", false;
            Data::Matter m;
            m.letter = true, m.other = other, m.id = x.rest, m.power = int(p), m.star = -1, m.dice = 931;
            for (char c : m.id) m.dice = int((uint32_t(m.dice) * 33 + uint8_t(c)) & 0xfffffff);
            d.matters.push_back(m);
        }
    }
    return true;
}

bool lettersRead(const std::string& folder, Data& d, std::string& error) {
    for (size_t p = 0; p < d.powers.size(); ++p) {
        std::vector<Line> l;
        const std::string file = fileOf(folder, d, p);
        if (!lines(file, l)) continue;
        Data::Matter* m = nullptr;
        Data::Matter::Answer* a = nullptr;
        bool other = false;
        Facts every;                                            // what has to be so for all of them: this government, and not the one before it
        for (auto& x : l) {
            std::string why;
            auto bad = [&](const std::string& what) { error = file + ":" + std::to_string(x.number) + ": " + what; return false; };
            auto facts = [&](std::string text, Facts& out) { std::erase(text, ' '); return parse(d, text, out, why); };
            if (x.word == "letter") { m = &d.matters[size_t(d.letter(x.rest))], a = nullptr, m->needs = every; continue; }
            if (x.word == "half") {                             // "half other": those below are written to the half that has broken away, until "half own"
                if (x.rest != "other" && x.rest != "own") return bad("half other, or half own");
                other = x.rest == "other", every.clear(), m = nullptr, a = nullptr;
                continue;
            }
            if (x.word == "every") { if (!facts(x.rest, every)) return bad(why); m = nullptr, a = nullptr; continue; }          // holds for all that follow, until the next: "every !war:FR", and further down "every war:FR"
            if (x.word == "post" && !m) {                       // "post 14-26": days between two letters; below "every war:FR" those of its own war, which are else the same; below "every exile:PL" those to a government abroad
                const bool own = std::any_of(every.begin(), every.end(), [&](const Fact& f) { return f.kind == Fact::AtWar && f.a == int(p) && !f.no; });
                const bool away = std::any_of(every.begin(), every.end(), [&](const Fact& f) { return f.kind == Fact::Exile && f.a == int(p) && !f.no; });
                auto& q = other ? d.risen[p] : away ? d.abroad[p] : own ? d.fights[p] : d.post[p];
                if (std::sscanf(x.rest.c_str(), "%d-%d", &q.least, &q.most) != 2 || q.least < 3 || q.most < q.least || q.most > 90) return bad("how many days between two letters? 14-26");
                if (!own && !other && !away) d.fights[p] = q;
                continue;
            }
            if (x.word == "opening" && !m) {                    // "opening 1936 100 7-11": in the first hundred days of the start of 1936 so many between two papers
                Data::Post q;
                char year[8] = "";
                if (std::sscanf(x.rest.c_str(), "%7s %d %d-%d", year, &q.days, &q.least, &q.most) != 4 || q.days < 1 || q.days > 200 || q.least < 2 || q.most < q.least || q.most > 30) return bad("in which start, for how long, how many days between two papers? 1936 100 7-11");
                if (d.start.starts_with(year)) d.opening[p] = q;
                continue;
            }
            if (!m) return bad("what stands before the first letter?");
            if (x.word == "answer") { m->answers.push_back({x.rest, "", {}, false, {}, {}, {}}), a = &m->answers.back(); continue; }
            if (a) {
                if (x.word == "stands") { if (m->star >= 0) return bad("two answers that stand"); m->star = int(m->answers.size()) - 1; }
                else if (x.word == "if") { if (!facts(x.rest, a->when)) return bad(why); }
                else if (x.word == "else") a->missing = x.rest;     // what the letter says while that does not hold: "He does not ask for our word."
                else if (x.word == "costs") a->price = x.rest;
                else if (x.word == "told") a->told = x.rest;
                else if (x.word == "gives") { if (!effects(d, int(p), x.rest, a->effects, why)) return bad(why); a->books = !a->effects.empty() && std::all_of(a->effects.begin(), a->effects.end(), [](auto& e) { return e.books(); }) && a->price.empty(); }
                else return bad("an answer has no '" + x.word + "'");
                continue;
            }
            if (x.word == "from" && other && d.power(x.rest) == int(p)) m->by = -1, m->land.clear();         // one of its own offices, and not one of the state it fights
            else if (x.word == "from") m->by = d.power(x.rest), m->land = x.rest;      // "GB"; or a country that has no government in these tables: "United States"
            else if (x.word == "writer") m->writer = x.rest;
            else if (x.word == "title") m->topic = x.rest;
            else if (x.word == "text") m->text += (m->text.empty() ? "" : "\n") + x.rest;
            else if (x.word == "recall") {                      // "recall said:fr_colonel-1 = The division at Mourmelon played the enemy."
                const size_t is = x.rest.find(" = ");
                Facts f;
                if (is == std::string::npos || !facts(x.rest.substr(0, is), f)) return bad(why + ": what has to be so = what it says then");
                m->recalls.push_back({f, x.rest.substr(is + 3)});
            } else if (x.word == "source") m->source = x.rest;
            else if (x.word == "need") { Facts f; if (!facts(x.rest, f)) return bad(why); m->needs.insert(m->needs.end(), f.begin(), f.end()); }
            else if (x.word == "weight") m->weight = std::atoi(x.rest.c_str());
            else if (x.word == "days") m->days = std::atoi(x.rest.c_str());
            else if (x.word == "again") m->again = std::atoi(x.rest.c_str());
            else if (x.word == "comes") { if (!effects(d, int(p), x.rest, m->comes, why)) return bad(why); }
            else if (x.word == "more") {                        // "more 15 bread:ES-75"
                const size_t gap = x.rest.find(' ');
                Facts f;
                if (gap == std::string::npos || !facts(x.rest.substr(gap), f)) return bad(why + ": points, and when");
                m->more.push_back({f, std::atoi(x.rest.c_str())});
            } else if (x.word == "place") {                     // "place -4.49 41.92 Venta de Baños": where it is seen on the map while it lies there
                char* end = nullptr;
                m->lon = std::strtod(x.rest.c_str(), &end), m->lat = std::strtod(end, &end);
                while (*end == ' ') ++end;
                m->place = end;
                if (m->place.empty() || (m->lon == 0 && m->lat == 0)) return bad("where is that: degrees east, degrees north, the name");
            } else if (x.word == "sign") {                      // what is drawn there (src/ui/letters.cpp; the ship is a sinking one)
                static const char* const drawn[] = {"train", "pit", "bread", "tents", "ship", "anchor", "factory", "bunker", "plane", "gold", "crowd", "mast"};
                if (std::none_of(std::begin(drawn), std::end(drawn), [&](const char* d) { return x.rest == d; })) return bad("nobody can draw the sign '" + x.rest + "'");
                m->sign = x.rest;
            } else return bad("a letter has no '" + x.word + "'");
        }
    }
    for (auto& m : d.matters) if (m.letter) {
        auto bad = [&](const std::string& what) {
            const std::string file = fileOf(folder, d, size_t(m.power));
            std::vector<Line> l;
            lines(file, l);
            const auto at = std::find_if(l.begin(), l.end(), [&](const Line& x) { return x.word == "letter" && x.rest == m.id; });
            return error = file + ":" + std::to_string(at == l.end() ? 0 : at->number) + ": " + m.id + " " + what, false;
        };
        if (m.writer.empty() || m.topic.empty() || m.text.empty() || m.source.empty()) return bad("has nobody who writes it, no title, text or source");
        if (m.answers.size() < 2 || m.answers.size() > 4 || m.star < 0) return bad("has no answers, or none that stands when nobody answers");
        if (!m.answers[size_t(m.star)].when.empty()) return bad("has a standing answer that is not always there");
        int real = 0;
        for (auto& q : m.answers) { real += !q.effects.empty(); if (q.price.empty()) return bad("has an answer without a price: " + q.word); if (q.when.empty() != q.missing.empty()) return bad("has an answer that can be missing, and does not say why: " + q.word); }
        if (real + 1 < int(m.answers.size())) return bad("has answers that change nothing");
        if (m.days < 3 || m.days > 60) return bad("lies there for how long?");
    }
    return true;
}
}  // namespace states
