// data/countries/<ID>/paths.txt: the long aims of a country and the steps that lead there (docs/paths.md has the words). One line, one thing: a word, a space, the rest.
// Read twice: first the names, so that every table of data/states can speak of a step that has been done; then what they need and do.
#include "states.hpp"
#include "lines.hpp"
#include "table.hpp"

namespace states {
namespace {
std::string fileOf(const std::string& folder, const Data& d, size_t p) { return folder + "/../countries/" + d.powers[p].id + "/paths.txt"; }
// "data/countries/FR/paths.txt:120: ": the line in which this step or path begins.
std::string lineOf(const std::string& folder, const Data& d, int path, const char* word, const std::string& id) {
    const std::string file = fileOf(folder, d, size_t(d.paths[size_t(path)].power));
    std::vector<Line> l;
    lines(file, l);
    for (auto& x : l) if (x.word == word && x.rest.starts_with(id)) return file + ":" + std::to_string(x.number) + ": ";
    return file + ": ";
}
bool ours(const Data& d, const std::string& start) { return start.empty() || d.start.starts_with(start); }
}  // namespace

int Data::step(const std::string& id) const { for (size_t i = 0; i < steps.size(); ++i) if (steps[i].id == id) return int(i); return -1; }
int Data::path(const std::string& id) const { for (size_t i = 0; i < paths.size(); ++i) if (paths[i].id == id) return int(i); return -1; }

bool pathsNamed(const std::string& folder, Data& d, size_t from, std::string& error) {
    for (size_t p = from; p < d.powers.size(); ++p) {
        std::vector<Line> l;
        const std::string file = fileOf(folder, d, p);
        if (!lines(file, l)) continue;
        for (auto& x : l) {
            auto bad = [&](const std::string& what) { error = file + ":" + std::to_string(x.number) + ": " + what; return false; };
            if (x.word == "path") {
                if (d.path(x.rest) >= 0) return bad("a path that is there twice");
                Data::Path q;
                q.id = x.rest, q.power = int(p), d.paths.push_back(q);
            } else if (x.word == "step") {
                if (d.paths.empty() || d.paths.back().power != int(p) || d.row(x.rest) >= 0) return bad("a step of no path, or a name that is there twice");
                Data::Step s;
                s.id = x.rest, s.path = int(d.paths.size()) - 1, s.row = int(d.acts.size()), d.paths.back().steps.push_back(int(d.steps.size()));
                Row r;
                r.id = x.rest, r.power = int(p), r.own = true, r.step = int(d.steps.size()), r.dice = 2000000 + int(d.steps.size());
                d.acts.push_back(r), d.steps.push_back(s);
            }
        }
    }
    return true;
}

bool pathsRead(const std::string& folder, Data& d, std::string& error) {
    for (size_t p = 0; p < d.powers.size(); ++p) {
        std::vector<Line> l;
        const std::string file = fileOf(folder, d, p);
        if (!lines(file, l)) continue;
        Data::Path* q = nullptr;
        Data::Step* s = nullptr;
        for (auto& x : l) {
            std::string why;
            auto bad = [&](const std::string& what) { error = file + ":" + std::to_string(x.number) + ": " + what; return false; };
            auto facts = [&](std::string text, Facts& out) { std::erase(text, ' '); return parse(d, text, out, why); };
            // "level:FR-3 = France has mobilised"
            const size_t is = x.rest.find(" = ");
            const std::string left = x.rest.substr(0, is), right = is == std::string::npos ? "" : x.rest.substr(is + 3);
            if (x.word == "path") { q = &d.paths[size_t(d.path(x.rest))], s = nullptr; continue; }
            if (x.word == "step") { s = &d.steps[size_t(d.step(x.rest))]; continue; }
            if (!q) return bad("what stands before the first path?");
            if (!s) {
                if (x.word == "title") q->title = x.rest;
                else if (x.word == "aim") q->aim = x.rest;
                else if (x.word == "text") q->text += (q->text.empty() ? "" : "\n") + x.rest;
                else if (x.word == "wanted") q->wanted = x.rest;
                else if (x.word == "won") q->won = x.rest;
                else if (x.word == "picture") q->picture = x.rest;
                else if (x.word == "history") q->history = true;
                else if (x.word == "start") for (int i : q->steps) d.steps[size_t(i)].start = x.rest;
                else if (x.word == "source") {}
                else if (x.word == "against") { for (auto& w : split(x.rest, ' ')) { const int o = d.path(w); if (o < 0) return bad("no path " + w); q->against.push_back(o); } }
                else if (x.word == "weight") q->weight = std::atoi(x.rest.c_str());
                else if (x.word == "more") {                    // "more 15 open:sudetenland"
                    const size_t gap = x.rest.find(' ');
                    Facts f;
                    if (gap == std::string::npos || !facts(x.rest.substr(gap), f)) return bad(why + ": points, and when");
                    q->more.push_back({f, std::atoi(x.rest.c_str())});
                } else if (x.word == "fails") {
                    Facts f;
                    if (right.empty() || !facts(left, f)) return bad(why + ": when it fails, and what is told");
                    q->fails.push_back({f, right});
                } else return bad("a path has no '" + x.word + "'");
                continue;
            }
            if (x.word == "title") s->title = x.rest;
            else if (x.word == "text") s->text += (s->text.empty() ? "" : "\n") + x.rest;
            else if (x.word == "told") s->told = x.rest;
            else if (x.word == "lost") s->lost = x.rest;
            else if (x.word == "page") s->page = x.rest;
            else if (x.word == "leader") s->leader = x.rest;
            else if (x.word == "start") s->start = x.rest;
            else if (x.word == "record") s->record = x.rest;
            else if (x.word == "ends") s->ends = true;
            else if (x.word == "soft") s->soft = true;
            else if (x.word == "days") s->days = std::atoi(x.rest.c_str());
            else if (x.word == "enough") s->enough = std::atoi(x.rest.c_str());
            else if (x.word == "source") s->source = x.rest;
            else if (x.word == "act") { if ((s->act = d.row(x.rest)) < 0 || d.acts[size_t(s->act)].power != int(p)) return bad("no such act of this state"); }
            else if (x.word == "when") { if (!facts(x.rest, s->when)) return bad(why); }
            else if (x.word == "need") {
                Facts f;
                if (!facts(left, f) || f.empty()) return bad(why + ": what has to be so");
                f.back().either = false;
                s->needs.push_back({f, right});
            } else if (x.word == "takes") { if (!effects(d, int(p), x.rest, s->takes, why)) return bad(why); }
            else if (x.word == "gives") { if (!effects(d, int(p), x.rest, s->gives, why)) return bad(why); }
            else if (x.word == "ask") {
                static const std::pair<const char*, int> kinds[] = {{"word", Deal::AskWord}, {"alliance", Deal::Alliance}, {"pact", Deal::Pact}, {"passage", Deal::Passage}, {"join", Deal::Join}, {"peace", Deal::Peace}};
                const auto w = split(x.rest, ' ');
                Data::Ask a;
                a.kind = Deal::kKinds;
                if (w.size() == 2) for (auto& [name, kind] : kinds) if (w[0] == name) a.kind = uint8_t(kind);
                if (a.kind == Deal::kKinds || (w[1] != "*" && (a.to = int8_t(d.power(w[1]))) < 0) || (a.to < 0 && a.kind != Deal::Peace)) return bad("what is asked, and of whom");
                s->asks.push_back(a);
            } else if (x.word == "odds") {                      // "odds 30", "odds +25 level:FR-3 = France has mobilised"
                if (x.rest[0] != '+' && x.rest[0] != '-') s->odds = std::atoi(x.rest.c_str());
                else {
                    const size_t gap = left.find(' ');
                    Facts f;
                    if (gap == std::string::npos || !facts(left.substr(gap), f)) return bad(why + ": how much, and when");
                    s->more.push_back({f, std::atoi(left.c_str()), right});
                }
            } else return bad("a step has no '" + x.word + "'");
        }
    }
    for (auto& s : d.steps) {
        Row& r = d.acts[size_t(s.row)];
        r.text = s.told.empty() ? s.title : s.told, r.effects = s.gives;
        const bool by_itself = s.act >= 0 || !s.when.empty();
        if (s.title.empty() || s.text.empty() || (!by_itself && (s.days < 1 || s.told.empty()))) return error = lineOf(folder, d, s.path, "step", s.id) + "step " + s.id + " has no title, text, days or told", false;
        if (!by_itself && s.gives.empty() && s.takes.empty() && s.asks.empty() && !s.ends && !s.soft) {          // then somebody has to speak of it
            bool named = false;
            for (auto& o : d.steps) for (auto& m : o.more) for (auto& f : m.when) named |= f.kind == Fact::Done && f.a == s.row;
            if (!named) return error = lineOf(folder, d, s.path, "step", s.id) + "step " + s.id + " changes nothing", false;
        }
        if (s.ends && s.record.empty()) return error = lineOf(folder, d, s.path, "step", s.id) + "step " + s.id + " ends a regime, and nothing is said of what it did", false;
        if (s.odds < 100 && s.lost.empty()) return error = lineOf(folder, d, s.path, "step", s.id) + "step " + s.id + " can fail, and nothing is told of it", false;
    }
    for (auto& q : d.paths) if (q.title.empty() || q.aim.empty() || q.text.empty() || q.wanted.empty() || q.steps.empty()) return error = lineOf(folder, d, int(&q - d.paths.data()), "path", q.id) + "path " + q.id + " has no title, aim, text, steps, or nobody who wanted it", false;
    // A path of which nothing is of this start is not there. The numbers of the others stay.
    for (auto& q : d.paths) q.here = std::any_of(q.steps.begin(), q.steps.end(), [&](int i) { return ours(d, d.steps[size_t(i)].start); });
    return true;
}
}  // namespace states
