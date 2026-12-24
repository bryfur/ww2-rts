// The rules of research and doctrine, in seconds: history without luck is history to the day; with luck it is history on the average; nothing is for nothing; a file goes on as the war did.
#include "research.hpp"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
using namespace research;
static int bad = 0, done = 0;
static void check(bool ok, const std::string& what) { ++done; if (!ok) ++bad, printf("NOT SO: %s\n", what.c_str()); }
struct Writer { std::vector<uint8_t> out; bool ok = true; static constexpr bool reading = false; template <class T> void number(T& v) { auto* p = reinterpret_cast<const uint8_t*>(&v); out.insert(out.end(), p, p + sizeof v); } };
struct Reader { const uint8_t *p, *end; bool ok = true; static constexpr bool reading = true; template <class T> void number(T& v) { if (size_t(end - p) < sizeof v) { ok = false, v = T{}; return; } std::memcpy(&v, p, sizeof v), p += sizeof v; } };
static World world(const Data& d, int day) {
    World w;
    w.day = day, w.of.resize(d.countries.size());
    for (size_t k = 0; k < w.of.size(); ++k) w.of[k].war = day >= d.countries[k].war && day <= d.countries[k].until;
    return w;
}
int main(int, char** v) {
    auto d = std::make_shared<Data>();
    std::string error, folder = "data/research";
    if (!std::filesystem::exists(folder)) folder = std::filesystem::path(v[0]).parent_path().string() + "/../data/research";
    if (!load(folder, *d, error)) return printf("%s\n", error.c_str()), 1;
    const int start = calendar::dayOf(1936, 1, 1), war = calendar::dayOf(1939, 9, 1), end = calendar::dayOf(1945, 5, 8), n = int(d->programmes.size());

    // The tables.
    int in[kFields] = {}, told[kFields] = {};
    for (int p = 0; p < n; ++p) {
        const Programme& P = d->programmes[size_t(p)];
        ++in[P.field];
        for (auto& r : d->rows) if (r.programme == p) { ++told[P.field]; break; }
        check(!P.gives.empty() || !P.after.empty(), P.id + " gives something, or leads to something");
        for (const char* never : {"V-2", "V-1", "atom", "gas grenade", "poison"}) check((P.name + P.line + P.tells).find(never) == std::string::npos, P.id + " is none of those that are not here");
    }
    for (int f = 0; f < kFields; ++f) check(in[f] >= 12 && in[f] <= 20 && told[f] >= 10, std::string(kFieldId[f]) + " has twelve to twenty programmes");
    for (auto& a : d->ways) {
        int plus = 0, minus = 0;
        for (auto& g : a.gives) plus += g.by > 0, minus += g.by < 0;
        check(plus && minus, a.id + " gives something and takes something");
        for (auto& b : d->ways) if (&a != &b && a.arm == b.arm) {
            auto of = [](const Way& w, int m) { int x = 0; for (auto& g : w.gives) if (g.what == m) x += g.by; return x; };
            bool worse = false;
            for (int m = 0; m < kMeasures; ++m) worse |= of(a, m) < of(b, m);
            check(worse, a.id + " is not better than " + b.id + " in everything");
        }
    }

    // History to the day, and every measure as it was, from both starts.
    for (int from : {start, war}) {
        Research r;
        r.luck = false, r.begin(d, from, 7);
        int off = 0, days = 0;
        for (int t = from; t <= end; ++t) {
            r.step(world(*d, t));
            for (auto& row : d->rows) if (row.gift && row.begun == t) r.lend(row.country, row.programme);        // history's gifts, on history's day
            for (int c = 0; c < int(d->countries.size()); ++c) if (t <= d->countries[size_t(c)].until) for (int m = 0; m < kMeasures; ++m) off += r.edge(c, Measure(m)) != 1000;
        }
        for (auto& row : d->rows) if (row.ready <= end) { const Have* h = r.has(row.country, row.programme); if (!h || h->day != row.ready) ++days, printf("  %s %s: %d days off\n", d->countries[size_t(row.country)].id.c_str(), d->programmes[size_t(row.programme)].id.c_str(), h ? h->day - row.ready : -9999); }
        check(!days, "without luck everything is ready on its day"), check(!off, "and changes nothing (" + std::to_string(off) + ")");
    }
    // With luck: the same on the average.
    int64_t sum = 0, many = 0, far = 0;
    for (uint64_t s = 1; s <= 12; ++s) {
        Research r;
        r.begin(d, start, s);
        for (int t = start; t <= end; ++t) { r.step(world(*d, t)); for (auto& row : d->rows) if (row.gift && row.begun == t) r.lend(row.country, row.programme); }
        for (auto& row : d->rows) if (row.ready > start && row.ready <= end - 200) if (const Have* h = r.has(row.country, row.programme)) sum += h->day - row.ready, far = std::max<int64_t>(far, std::abs(h->day - row.ready)), ++many;
    }
    printf("with luck: %lld programmes, %+.1f days on the average, at most %lld\n", static_cast<long long>(many), double(sum) / double(std::max<int64_t>(1, many)), static_cast<long long>(far));
    check(std::llabs(sum) < many * 12, "with luck it is history on the average");

    // Somebody plays.
    for (const char* id : {"DE", "GB", "FR", "SU", "IT", "ES"}) for (int from : {start, war}) if (from == war || std::string(id) != "ES") {        // Spain can be led from September 1939
        Research r;
        r.begin(d, from, 3), r.led = d->country(id), r.step(world(*d, from));
        const auto p = r.proposals();
        check(p.size() >= 2, std::string(id) + ": his staff has two proposals on the first day");
        check(r.teams(r.led) >= (std::string(id) == "ES" ? 1 : 3), std::string(id) + " has its teams");
        if (p.empty()) continue;
        const Span s = r.span(r.led, p[0].programme);
        const bool runs = r.run(r.led, p[0].programme) != nullptr;         // the ministries are at it: then a team brings it sooner
        check(s.last > s.first && s.first > from && (runs ? r.span(r.led, p[0].programme, 1).last < s.last && r.team(p[0].programme, 1) : r.start(p[0].programme)) && r.busy(r.led) == 1, std::string(id) + ": his team can go to the first of them today");
    }
    Research r;
    r.begin(d, war, 5), r.led = d->country("DE"), r.step(world(*d, war));
    const int c = r.led, tiger = d->programme("heavy"), pen = d->programme("penicillin"), jet = d->programme("jet");
    const Span plan = r.planSpan(c, tiger);
    check(r.slower(c) == 1000, "without his teams the ministries are as fast as in history");
    check(r.start(tiger) && !r.start(tiger), "one begins once");
    const Span early = r.span(c, tiger);                        // of 600 days three fifths are lost: what it is made of has to be found first
    check((early.first + early.last) / 2 < (plan.first + plan.last) / 2 - 90, "begun twenty months sooner it is there months sooner");
    check((early.first + early.last) / 2 > (plan.first + plan.last) / 2 - 500, "but not by all of them");
    check(r.slower(c) < 1000, "what his team does, the others lack");
    check(r.start(pen), "penicillin"), check(r.busy(c) == 2, "two teams are at work");
    const int alone = r.span(c, pen).last;
    check(r.team(pen, 1) && r.span(c, pen).last < alone, "a second team shortens it"), check((r.span(c, pen).last - war) * 2 > alone - war, "but not to the half");
    while (r.busy(c) < r.teams(c)) { bool any = false; for (int p = 0; p < n && !any; ++p) any = r.start(p); if (!any) break; }
    check(r.can(c, d->programme("bridge")) != Can::Begin, "no more than there are teams");
    check(r.has(c, jet) == nullptr, "no jet in 1939");
    r.take(d->way("line")), check(r.learnt(c, Defence) == 0, "a new way has to be learnt");
    for (int t = war + 1; t < war + 200; ++t) r.step(world(*d, t));
    Writer w;
    r.visit(w);
    Research q;
    q.data = d;
    q.led = -1;
    Reader in_{w.out.data(), w.out.data() + w.out.size()};
    q.visit(in_);
    check(in_.ok && in_.p == in_.end && q.hash() == r.hash(), "a file holds all of it");
    for (int t = war + 200; t < war + 900; ++t) r.step(world(*d, t)), q.step(world(*d, t));
    check(q.hash() == r.hash(), "and goes on as the war it was made of");
    check(r.has(c, tiger) != nullptr, "the heavy tank is there by February 1942");
    check(r.edge(c, Tank) > 1000 && r.edge(c, Stand) > 1000 && r.edge(c, Spare) < 1000, "and it is felt");
    int late = 0;
    for (auto& row : d->rows) if (row.country == c && row.begun > war && row.ready < war + 900) if (const Have* h = r.has(c, row.programme); !h || h->day > row.ready) ++late;
    check(late > 2, "the ministries' programmes come later for it");
    const int m[3] = {39, 32, 24}, k[3] = {106, 96, 85};
    check(Research::metres(m, 70) == 0 && Research::metres(k, 70) > 1500 && Research::metres(m, 30) > 500, "a gun goes through a plate from so far");
    printf("%d checks, %d not so; %zu programmes, %zu rows of history\n", done, bad, d->programmes.size(), d->rows.size());
    return bad != 0;
}
