#include "looks.hpp"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <vector>

namespace units {
int dayOf(const std::string& date) {
    int y = 1939, m = 9, d = 1;
    std::sscanf(date.c_str(), "%d-%d-%d", &y, &m, &d);
    auto days = [](int y, int m, int d) { y -= m <= 2; const int e = y / 400, o = y - e * 400, k = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1; return e * 146097 + o * 365 + o / 4 - o / 100 + k; };        // of the calendar
    return days(y, m, d) - days(1939, 9, 1);
}
namespace {
struct Line { std::string part, nation, model; uint16_t look; int from = -1000000, until = 1000000; };
struct Table {
    std::vector<Line> lines;
    std::vector<std::string> names{""};
    std::vector<int> days;                              // on which something changes, in order
    Table() {
        std::ifstream in("data/units/looks.tsv");
        bool head = true;
        for (std::string l; std::getline(in, l);) {
            if (l.empty() || l[0] == '#') continue;
            if (head) { head = false; continue; }
            std::istringstream cells(l);
            Line one;
            if (!std::getline(cells, one.part, '\t') || !std::getline(cells, one.nation, '\t') || !std::getline(cells, one.model, '\t')) continue;
            for (std::string from, until; std::getline(cells, from, '\t');) {
                std::getline(cells, until, '\t');
                if (!from.empty()) one.from = dayOf(from), days.push_back(one.from);
                if (!until.empty()) one.until = dayOf(until), days.push_back(one.until);
                break;
            }
            size_t k = 1;
            while (k < names.size() && names[k] != one.model) ++k;
            if (k == names.size()) names.push_back(one.model);
            one.look = uint16_t(k), lines.push_back(one);
        }
        std::sort(days.begin(), days.end()), days.erase(std::unique(days.begin(), days.end()), days.end());
    }
};
const Table& table() { static const Table t; return t; }
}  // namespace

uint16_t lookOf(const std::string& name, const std::string& nation, int day) {
    for (auto& l : table().lines) if (day >= l.from && day < l.until && name.find(l.part) != std::string::npos && (l.nation == "*" || nation.empty() || l.nation == nation)) return l.look;
    return 0;
}
int looksAge(int day) { auto& d = table().days; return int(std::upper_bound(d.begin(), d.end(), day) - d.begin()); }
const std::string& lookName(uint16_t look) { return table().names[look < table().names.size() ? look : 0]; }
int looks() { return int(table().names.size()); }
std::vector<std::string>& actNames() { static std::vector<std::string> names{""}; return names; }
uint16_t actOf(const std::string& name) {
    auto& n = actNames();
    for (size_t k = 1; k < n.size(); ++k) if (n[k] == name) return uint16_t(k);
    n.push_back(name);
    return uint16_t(n.size() - 1);
}

}  // namespace units
