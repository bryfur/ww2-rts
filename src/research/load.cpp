// Reads data/research/*.tsv: the only part of this library that touches files. A name nobody knows is an error.
#include "research.hpp"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace research {
const char* const kFieldId[kFields] = {"tanks", "guns", "aircraft", "ships", "radio", "home"};
const char* const kMeasureId[kMeasures] = {"tank", "antitank", "guns", "foot", "fighter", "bomber", "warning", "submarine", "escort", "ship", "read", "talk", "heal", "bridge", "tankworks", "planeworks", "shipworks", "fuel", "rubber",
    "together", "spread", "pursue", "setpiece", "quickfire", "stand", "spare", "step", "orders", "sweep", "cover", "support", "rails", "convoy", "hunt"};
const char* const kArmId[kArms] = {"armour", "artillery", "defence", "orders", "fighters", "bombers", "sea"};
namespace {
struct Table {
    std::string file;
    std::vector<std::string> columns;
    std::vector<std::vector<std::string>> rows;
    std::vector<int> line;
    bool read(const std::string& path, std::string& error) {
        std::ifstream in(path);
        if (!in) { error = "cannot read " + path; return false; }
        file = path;
        std::string s;
        for (int n = 1; std::getline(in, s); ++n) {
            if (!s.empty() && s.back() == '\r') s.pop_back();
            if (s.empty() || s[0] == '#') continue;
            std::vector<std::string> cells;
            for (size_t at = 0;;) { const size_t e = s.find('\t', at); cells.push_back(s.substr(at, e - at)); if (e == std::string::npos) break; at = e + 1; }
            if (columns.empty()) { columns = cells; continue; }
            if (cells.size() != columns.size()) { error = file + ":" + std::to_string(n) + ": " + std::to_string(cells.size()) + " columns instead of " + std::to_string(columns.size()); return false; }
            rows.push_back(cells), line.push_back(n);
        }
        return true;
    }
    const std::string& at(size_t row, const char* column) const {
        static const std::string none;
        auto c = std::find(columns.begin(), columns.end(), column);
        return c == columns.end() ? none : rows[row][size_t(c - columns.begin())];
    }
    int number(size_t row, const char* column) const { return std::atoi(at(row, column).c_str()); }
    std::string where(size_t row) const { return file + ":" + std::to_string(line[row]) + ": "; }
};
std::vector<std::string> split(const std::string& s, char by) {
    std::vector<std::string> out;
    std::string one;
    for (std::istringstream in(s); std::getline(in, one, by);) if (!one.empty()) out.push_back(one);
    return out;
}
// YYYY-MM or YYYY-MM-DD; also in the years before the calendar begins.
bool date(const std::string& s, int& day) {
    int y = 0, m = 1, d = 1;
    if (std::sscanf(s.c_str(), "%d-%d-%d", &y, &m, &d) < 2 || y < 1900 || y > 1950 || m < 1 || m > 12 || d < 1 || d > 31) return false;
    day = calendar::dayOf(y, m, d);
    return true;
}
template <size_t N> int among(const char* const (&names)[N], const std::string& s) { for (size_t i = 0; i < N; ++i) if (s == names[i]) return int(i); return -1; }
bool gains(const std::string& s, std::vector<Gain>& out, std::string& wrong) {
    for (auto& g : split(s, ';')) {
        const size_t e = g.rfind(' ');
        const int m = e == std::string::npos ? -1 : among(kMeasureId, g.substr(0, e));
        if (m < 0) { wrong = "no measure " + g; return false; }
        out.push_back({Measure(m), std::atoi(g.c_str() + e)});
    }
    return true;
}
bool facts(const std::string& s, Row& r, std::string& wrong) {
    for (auto& f : split(s, ';')) {
        const size_t e = f.find('=');
        const std::string k = f.substr(0, e), v = e == std::string::npos ? "" : f.substr(e + 1);
        Facts& x = r.facts;
        if (k == "pierce") { if (std::sscanf(v.c_str(), "%d/%d/%d", &x.pierce[0], &x.pierce[1], &x.pierce[2]) != 3) { wrong = "three numbers: " + f; return false; } }
        else if (k == "close") { if (std::sscanf(v.c_str(), "%d:%d", &x.close, &x.from) != 2) { wrong = "two numbers: " + f; return false; } }
        else if (k == "front") x.front = std::atoi(v.c_str());
        else if (k == "road") x.road = std::atoi(v.c_str());
        else if (k == "speed") x.speed = std::atoi(v.c_str());
        else if (k == "reach") x.reach = std::atoi(v.c_str());
        else if (k == "bombs") x.bombs = std::atoi(v.c_str());
        else if (k == "range") x.range = int(std::atof(v.c_str()) * 10 + 0.5);
        else if (k == "sees") x.sees = std::atoi(v.c_str());
        else if (k == "rate") x.rate = std::atoi(v.c_str());
        else if (k == "faults") r.faults = std::atoi(v.c_str());
        else if (k == "gift") r.gift = std::atoi(v.c_str()) != 0;
        else { wrong = "no such fact: " + f; return false; }
    }
    return true;
}
}  // namespace

int Data::programme(std::string_view id) const { for (size_t i = 0; i < programmes.size(); ++i) if (programmes[i].id == id) return int(i); return -1; }
int Data::country(std::string_view id) const { for (size_t i = 0; i < countries.size(); ++i) if (countries[i].id == id) return int(i); return -1; }
int Data::way(std::string_view id) const { for (size_t i = 0; i < ways.size(); ++i) if (ways[i].id == id) return int(i); return -1; }

bool load(const std::string& folder, Data& d, std::string& error) {
    d = {};
    Table t, land, h, w, k;
    std::string wrong;
    if (!t.read(folder + "/programmes.tsv", error) || !land.read(folder + "/countries.tsv", error) || !h.read(folder + "/history.tsv", error) || !w.read(folder + "/doctrine.tsv", error) || !k.read(folder + "/habits.tsv", error)) return false;
    auto fail = [&](const Table& q, size_t i, const std::string& why) { error = q.where(i) + why; return false; };
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Programme p;
        p.id = t.at(i, "id"), p.name = t.at(i, "name"), p.line = t.at(i, "line"), p.tells = t.at(i, "tells"), p.sketch = t.at(i, "sketch"), p.wrong = t.at(i, "wrong");
        const int f = among(kFieldId, t.at(i, "field"));
        if (f < 0) return fail(t, i, "no field " + t.at(i, "field"));
        p.field = Field(f), p.days = t.number(i, "days"), p.risk = t.number(i, "risk");
        if (p.days < 30 || p.risk < 0 || p.risk > 900 || !date(t.at(i, "ripe"), p.ripe)) return fail(t, i, "days, risk or ripe");
        if (!gains(t.at(i, "gives"), p.gives, wrong)) return fail(t, i, wrong);
        const auto takes = split(t.at(i, "takes"), ' ');
        if (takes.size() == 2) p.shop = takes[0], p.takes = std::atoi(takes[1].c_str());
        if (d.programme(p.id) >= 0) return fail(t, i, "twice");
        d.programmes.push_back(std::move(p));
    }
    for (size_t i = 0; i < t.rows.size(); ++i) for (auto& n : split(t.at(i, "needs"), ',')) {
        const int p = d.programme(n);
        if (p < 0 || p == int(i)) return fail(t, i, "it needs " + n);
        d.programmes[i].needs.push_back(p), d.programmes[size_t(p)].after.push_back(int(i));
    }
    for (size_t i = 0; i < land.rows.size(); ++i) {
        Country c;
        c.id = land.at(i, "id"), c.name = land.at(i, "name"), c.away = !land.at(i, "away").empty(), c.closed = !land.at(i, "closed").empty();
        if (!land.at(i, "war").empty() && !date(land.at(i, "war"), c.war)) return fail(land, i, "war");
        if (!land.at(i, "until").empty() && !date(land.at(i, "until"), c.until)) return fail(land, i, "until");
        for (auto& q : split(land.at(i, "teams"), ';')) { int day = 0; const size_t e = q.find(':'); if (e == std::string::npos || !date(q.substr(0, e), day)) return fail(land, i, "teams"); c.teams.push_back({day, std::atoi(q.c_str() + e + 1)}); }
        d.countries.push_back(std::move(c));
    }
    if (d.countries.size() > 32) { error = "more than 32 countries"; return false; }
    for (size_t i = 0; i < land.rows.size(); ++i) for (auto& q : split(land.at(i, "friends"), ';')) {
        int day = 0;
        const size_t e = q.find(':');
        const int o = d.country(q.substr(0, e));
        if (o < 0 || e == std::string::npos || !date(q.substr(e + 1), day)) return fail(land, i, "friends: " + q);
        d.countries[i].friends.push_back({o, day});
    }
    for (size_t i = 0; i < h.rows.size(); ++i) {
        Row r;
        r.country = d.country(h.at(i, "country")), r.programme = d.programme(h.at(i, "programme"));
        if (r.country < 0 || r.programme < 0) return fail(h, i, "no such country or programme");
        if (!date(h.at(i, "begun"), r.begun) || !date(h.at(i, "ready"), r.ready) || r.ready < r.begun + 20) return fail(h, i, "begun and ready");
        r.title = h.at(i, "title"), r.who = h.at(i, "who"), r.source = h.at(i, "source"), r.confidence = h.at(i, "confidence"), r.truth = h.at(i, "truth"), r.designs = split(h.at(i, "design"), ',');
        if (!facts(h.at(i, "facts"), r, wrong)) return fail(h, i, wrong);
        d.rows.push_back(std::move(r));
    }
    std::stable_sort(d.rows.begin(), d.rows.end(), [](auto& a, auto& b) { return a.country != b.country ? a.country < b.country : a.begun < b.begun; });
    d.row.assign(d.countries.size() * d.programmes.size(), -1);
    for (size_t i = 0; i < d.rows.size(); ++i) {
        int& at = d.row[size_t(d.rows[i].country) * d.programmes.size() + size_t(d.rows[i].programme)];
        if (at >= 0) { error = "history.tsv: twice: " + d.countries[size_t(d.rows[i].country)].id + " " + d.programmes[size_t(d.rows[i].programme)].id; return false; }
        at = int(i);
    }
    for (size_t i = 0; i < w.rows.size(); ++i) {
        Way q;
        const int a = among(kArmId, w.at(i, "arm"));
        q.id = w.at(i, "id"), q.name = w.at(i, "name"), q.line = w.at(i, "line"), q.tells = w.at(i, "tells"), q.days = w.number(i, "months") * 30;
        if (a < 0 || q.days <= 0 || !gains(w.at(i, "gives"), q.gives, wrong)) return fail(w, i, "arm, months or gives " + wrong);
        q.arm = Arm(a);
        if (!w.at(i, "needs").empty() && (q.needs = d.programme(w.at(i, "needs"))) < 0) return fail(w, i, "it needs " + w.at(i, "needs"));
        d.ways.push_back(std::move(q));
    }
    for (size_t i = 0; i < k.rows.size(); ++i) {
        Habit q;
        q.country = d.country(k.at(i, "country")), q.way = d.way(k.at(i, "way"));
        if (q.country < 0 || q.way < 0 || !date(k.at(i, "from"), q.from) || !date(k.at(i, "learnt"), q.learnt) || q.learnt <= q.from) return fail(k, i, "country, way or days");
        d.habits.push_back(q);
    }
    std::stable_sort(d.habits.begin(), d.habits.end(), [](auto& a, auto& b) { return a.country != b.country ? a.country < b.country : a.from < b.from; });
    return true;
}
}  // namespace research
