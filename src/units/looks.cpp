#include "looks.hpp"
#include "kin.hpp"
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <vector>

namespace units {
int dayOf(const std::string& date) {
    int day = kWarDay;
    if (!calendar::read(date.c_str(), day)) fprintf(stderr, "looks.tsv: %s is no date\n", date.c_str());
    return day;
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
std::vector<bool> made;                                         // by look: is there a model; empty: nobody has said
}  // namespace

bool (*wagonNamed)(const std::string&, uint16_t&, float&) = nullptr;
uint16_t lookOf(const std::string& name, const std::string& whose, int day) {
    const std::string& nation = kin::of(whose, day);
    for (auto& l : table().lines) if (day >= l.from && day < l.until && name.find(l.part) != std::string::npos && (l.nation == "*" || nation.empty() || l.nation == nation) && (made.empty() || made[l.look])) return l.look;
    return 0;
}
std::vector<uint16_t> looksOf(const std::string& whose, int day) {
    const std::string& nation = kin::of(whose, day);
    std::vector<uint16_t> out;
    for (auto& l : table().lines) if (l.nation == nation && day >= l.from && day < l.until && std::find(out.begin(), out.end(), l.look) == out.end()) out.push_back(l.look);
    return out;
}
void looksMade(std::vector<bool> there) { made = std::move(there); }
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
