// The long aims (paths.cpp): every path walked by a player who begins whatever can be begun, in some worlds, and where it ends; and what governments led by the computer make of theirs. On rough armies, in seconds.
//   out/test_paths [data/states] [ID] [worlds]       ID: one country, told step by step
#include "rough.hpp"
#include <cstdio>
#include <map>
#include <thread>
using namespace states;

namespace {
struct Bytes { std::vector<uint8_t> all; size_t at = 0; bool ok = true, reading = false; states::Seats powers; void one(void* p, size_t n) { auto* b = static_cast<uint8_t*>(p); if (!reading) all.insert(all.end(), b, b + n); else if (at + n > all.size()) ok = false; else std::copy_n(all.begin() + long(at), n, b), at += n; } template <class T> void number(T& x) { one(&x, sizeof x); } };
// Who has a border with whom: on the map the campaign says it.
void borders(Rough& w) {
    static const char* const pairs[] = {"DE FR", "DE PL", "DE CZ", "DE AT", "DE BE", "DE NL", "DE LU", "DE DK", "DE CH", "DE LT", "FR BE", "FR LU", "FR CH", "FR IT", "FR ES", "IT AT", "IT YU", "IT CH", "AT CZ", "AT HU", "AT YU", "AT CH", "CZ PL", "CZ HU", "CZ RO", "PL SU", "PL RO", "PL LT", "PL LV", "SU FI", "SU EE", "SU LV",
        "SU RO", "RO HU", "RO YU", "RO BG", "YU HU", "YU BG", "YU GR", "YU AL", "GR BG", "GR AL", "GR TR", "BG TR", "ES GB", "NO SE", "NO FI", "SE FI", "EE LV", "LV LT", "BE NL", "BE LU", "HU AT"};
    for (const char* x : pairs) { const int a = w.p(std::string(x, 2).c_str()), b = w.p(std::string(x + 3, 2).c_str()); w.view.near[a] |= bit(b), w.view.near[b] |= bit(a); }
}
}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    int failures = 0;
    auto check = [&](bool ok, const std::string& what, double got) { printf("%s  %-92s %.1f\n", ok ? "ok  " : "FAIL", what.c_str(), got), failures += !ok; };
    const std::string folder = argc > 1 ? argv[1] : "data/states", one = argc > 2 && std::string(argv[2]) != "all" ? argv[2] : "";
    const int worlds = argc > 3 ? std::atoi(argv[3]) : 4, shown = argc > 4 ? std::atoi(argv[4]) : 2;            // shown: of so many every step is told
    std::string error;
    int64_t strong[kPowers] = {}, grows[kPowers] = {};
    std::shared_ptr<Data> start[2] = {std::make_shared<Data>(), std::make_shared<Data>()};
    // Japan and China have paths too; they are walked when they are named, for with them Europe's governments have others to look at.
    if (const std::string of = folder + "/../world/states/powers.tsv"; !one.empty()) if (std::ifstream in(of); in) for (std::string l; std::getline(in, l);) if (l.starts_with(one + "\t")) start[0]->world = start[1]->world = true;
    if (!read(folder, "1936-01-01", *start[0], error) || !read(folder, "1939-09-01", *start[1], error) || !Rough::numbers(folder, *start[0], strong, grows, error)) return printf("FAIL  %s\n", error.c_str()), 1;
    const int first[2] = {0, calendar::dayOf(1939, 9, 1)}, end = calendar::dayOf(1942, 6, 1);
    int walked = 0, won = 0, bad = 0, dead = 0;
    for (int at : {0, 1}) for (size_t k = 0; k < start[at]->paths.size(); ++k) {
        const auto& d = start[at];
        const auto& q = d->paths[k];
        if (!q.here || (!one.empty() && d->powers[size_t(q.power)].id != one)) continue;
        std::map<std::string, int> ends;
        int most = 0, days = 0, wins = 0, steps = 0;
        for (int s = 1; s <= worlds; ++s) {
            Rough w;
            w.states.player = q.power, w.begin(d, first[at], uint64_t(s) * 7919, strong, grows), borders(w);
            std::string last = "nothing could be begun";
            int done = 0;
            for (int i : q.steps) done += w.states.here(i) && w.states.stepped(i);
            const int before = done;
            while (w.view.day < end && w.states.walk(int(k)).state != States::Walk::Failed && w.states.walk(int(k)).state != States::Walk::Done && !w.view.side[q.power].beaten) {
                w.states.books = true;
                const int n = w.states.next(int(k));
                if (n < 0) break;
                if (!one.empty() && s <= shown && w.states.stride(n).state == States::Stride::Going && w.states.stride(n).due == w.view.day) for (auto& x : w.states.asked(n)) { if (const Deal deal = w.states.deal(q.power, x); deal.kind != Deal::kKinds) {       // what the one who is asked weighs
                    const auto a = w.states.weigh(deal, true);
                    printf("            %s: %d;", d->powers[size_t(x.to)].id.c_str(), a.sum / 10);
                    for (auto& t : a.terms) printf(" %+d %s;", t.weight / 10, t.text.c_str());
                    printf("\n");
                } else printf("            %s cannot be asked%s\n", d->powers[size_t(x.to)].id.c_str(), w.states.granted(q.power, x) ? ": it is so already" : ""); }

                if (const std::string why = w.states.shut(n); why.empty()) { if (w.states.begin(n) && !one.empty() && s <= shown) printf("      %s  begins %s\n", calendar::words(w.view.day).c_str(), d->steps[size_t(n)].title.c_str()); last = "stopped at " + d->steps[size_t(n)].title; }
                else if (w.states.stride(n).state == States::Stride::Nothing || w.states.stride(n).state == States::Stride::Refused) last = d->steps[size_t(n)].title + ": " + why;
                if (q.id == "de_officers") for (auto& c : w.states.choices()) if (c.kind <= States::Choice::Back) w.states.order(c.question, c.kind, true);       // he lets it come to the last day, for only then have the officers their reason. Everybody else is silent
                for (auto& a : w.day()) if (!one.empty() && s <= shown && ((a.what == What::War && (a.by == q.power || a.about == q.power)) || a.what == What::Step || (a.what == What::Word && (a.by == q.power || a.about == q.power)))) printf("      %s  %s\n", calendar::words(a.day).c_str(), a.text.c_str());
                if (w.view.day % 97 == 0) {                     // out of a file in the middle of it
                    Rough v = w;
                    Bytes b;
                    w.states.visitPaths(b), b.reading = true;
                    v.states.forgetPaths(), v.states.visitPaths(b, true);
                    Bytes again;
                    v.states.visitPaths(again);
                    bad += !b.ok || b.at != b.all.size() || !v.states.soundPaths() || again.all != b.all;
                }
            }
            done = 0;
            for (int i : q.steps) done += w.states.here(i) && w.states.stepped(i);
            if (w.states.walk(int(k)).state == States::Walk::Failed) last = "FAILED: " + w.states.barred(int(k));
            if (w.states.walk(int(k)).state == States::Walk::Done || w.states.next(int(k)) < 0) last = "won", ++wins, days += w.view.day;
            ++ends[last], most = std::max(most, done), steps += done - before;
        }
        int size = 0;
        for (int i : q.steps) size += d->steps[size_t(i)].start.empty() || d->start.starts_with(d->steps[size_t(i)].start);
        printf("%s %s  %-32s %d of %d worlds to the end%s, %d of its %d steps at most, %.1f begun and done in each\n", d->start.substr(0, 4).c_str(), d->powers[size_t(q.power)].id.c_str(), q.title.c_str(), wins, worlds, wins ? (" about " + calendar::words(days / wins)).c_str() : "", most, size, double(steps) / worlds);
        for (auto& [why, n] : ends) if (why != "won") printf("        %d x %s\n", n, why.c_str());
        ++walked, won += wins > 0, dead += !steps && !q.history;
    }
    check(!bad, "paths written and read again on the way: different", bad);
    if (!one.empty()) return failures != 0;
    check(walked >= 35 && won * 10 >= walked * 6, "paths walked " + std::to_string(walked) + ", of which somebody came to the end of", won);
    // Governments led by the computer: how often one leaves history's path, and what becomes of the marks. The same worlds with nobody choosing.
    const int runs = 120;
    std::vector<std::map<std::string, int>> of(6);
    std::vector<std::thread> crew;
    for (size_t t = 0; t < of.size(); ++t) crew.emplace_back([&, t] {
        for (int s = int(t); s < runs; s += int(of.size())) for (int with : {0, 1}) {
            Rough w;
            w.states.keepsTo = !with, w.begin(start[0], 0, uint64_t(s) + 20001, strong, grows), borders(w);
            while (w.view.day < calendar::dayOf(1941, 1, 1)) w.day();
            auto& m = of[t];
            const std::string x = with ? "b " : "a ";
            const auto& d = *start[0];
            for (size_t p = 0; p < d.powers.size(); ++p) if (const int c = w.states.course(int(p)); c >= 0) ++m["path " + d.powers[p].id + " " + d.paths[size_t(c)].title + (w.states.walk(c).state == States::Walk::Done ? ", to its end" : "")];
            m[x + "Austria taken"] += w.states.crisis(d.question("austria")).stage == States::Taken;
            m[x + "border lands settled"] += w.states.crisis(d.question("sudetenland")).stage == States::Settled;
            m[x + "war over the border lands"] += w.states.crisis(d.question("sudetenland")).fought;
            m[x + "guarantee to Poland"] += w.states.since("guarantee") >= 0;
            m[x + "pact with Moscow"] += w.states.since("pactberlin") >= 0;
            const Bits west = bit(d.power("FR")) | bit(d.power("GB"));
            m[x + "Germany at war with the West by 1941, or was"] += (w.view.side[d.power("DE")].foes & west) || w.view.side[d.power("FR")].beaten || w.view.side[d.power("DE")].beaten;
        }
    });
    for (auto& c : crew) c.join();
    std::map<std::string, int> sum;
    for (auto& m : of) for (auto& [k, n] : m) sum[k] += n;
    int left = 0;
    for (auto& [k, n] : sum) if (k[0] == 'p') printf("      %3d of %d  %s\n", n, runs, k.c_str() + 5), left += n;
    int off = 0;
    for (auto& [k, n] : sum) if (k[0] == 'a') { const int b = sum["b " + k.substr(2)]; printf("      %-50s without paths %3d, with them %3d\n", k.c_str() + 2, n, b), off = std::max(off, std::abs(n - b)); }
    check(left > runs / 50 && off * 100 <= runs * 12, "governments that leave history's path, of " + std::to_string(runs) + " worlds: " + std::to_string(left) + "; the farthest a mark moves by it, of a hundred", off * 100.0 / runs);
    return printf("%s\n", failures ? "FAILED" : "all right"), failures != 0;
}
