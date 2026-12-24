// What a country develops if nobody interferes, beside history: research [--country DE] [--from 1936-01-01] [--until 1945-05-08] [--seed N] [--load]   load: how many programmes each carries at a time
#include "research.hpp"
#include <cstdio>
#include <cstring>
#include <filesystem>
using namespace research;
int main(int n, char** v) {
    std::string who = "DE", from = "1936-01-01", until = "1945-05-08", error;
    uint64_t seed = 1;
    bool load_ = false;
    for (int i = 1; i < n; ++i) {
        const std::string a = v[i];
        if (a == "--load") load_ = true;
        else if (i + 1 < n && a == "--country") who = v[++i];
        else if (i + 1 < n && a == "--from") from = v[++i];
        else if (i + 1 < n && a == "--until") until = v[++i];
        else if (i + 1 < n && a == "--seed") seed = std::strtoull(v[++i], nullptr, 10);
        else return fprintf(stderr, "research [--country DE] [--from 1936-01-01] [--until 1945-05-08] [--seed N] [--load]\n"), 2;
    }
    auto d = std::make_shared<Data>();
    std::string folder = "data/research";
    if (!std::filesystem::exists(folder)) folder = std::filesystem::path(v[0]).parent_path().string() + "/../data/research";
    if (!load(folder, *d, error)) return fprintf(stderr, "%s\n", error.c_str()), 1;
    int a = 0, b = 0;
    if (!calendar::read(from.c_str(), a) || !calendar::read(until.c_str(), b)) return 2;
    if (load_) {
        for (size_t c = 0; c < d->countries.size(); ++c) { printf("%s", d->countries[c].id.c_str()); for (int y = 1936; y <= 1945; ++y) { int m = 0; for (auto& r : d->rows) m += r.country == int(c) && r.begun <= calendar::dayOf(y, 1, 1) && r.ready > calendar::dayOf(y, 1, 1); printf(" %3d", m); } printf("\n"); }
        return 0;
    }
    const int c = d->country(who);
    if (c < 0) return 2;
    Research r;
    r.begin(d, a, seed);
    for (int t = a; t <= b; ++t) {
        World w;
        w.day = t, w.of.resize(d->countries.size());
        for (size_t k = 0; k < w.of.size(); ++k) w.of[k].war = t >= d->countries[k].war && t <= d->countries[k].until;
        r.step(w);
    }
    int64_t off = 0, many = 0, wide = 0;
    for (auto& row : d->rows) if (row.country == c && row.ready > a) {
        const Have* h = r.has(c, row.programme);
        printf("%-14s %-40.40s %s  %s", d->programmes[size_t(row.programme)].id.c_str(), row.title.c_str(), calendar::words(row.ready).c_str(), h ? "" : "not yet\n");
        if (h) printf("%+5d days%s\n", h->day - row.ready, h->faults ? ", with faults" : ""), off += h->day - row.ready, wide += std::abs(h->day - row.ready), ++many;
    }
    if (many) printf("%lld programmes, mean %+lld days, %lld days from history's day on the average\n", static_cast<long long>(many), static_cast<long long>(off / many), static_cast<long long>(wide / many));
}
