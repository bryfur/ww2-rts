#include "looks.hpp"
#include <fstream>
#include <sstream>
#include <vector>

namespace units {
namespace {
struct Line { std::string part, nation, model; uint16_t look; };
struct Table {
    std::vector<Line> lines;
    std::vector<std::string> names{""};
    Table() {
        std::ifstream in("data/units/looks.tsv");
        bool head = true;
        for (std::string l; std::getline(in, l);) {
            if (l.empty() || l[0] == '#') continue;
            if (head) { head = false; continue; }
            std::istringstream cells(l);
            Line one;
            if (!std::getline(cells, one.part, '\t') || !std::getline(cells, one.nation, '\t') || !std::getline(cells, one.model, '\t')) continue;
            size_t k = 1;
            while (k < names.size() && names[k] != one.model) ++k;
            if (k == names.size()) names.push_back(one.model);
            one.look = uint16_t(k), lines.push_back(one);
        }
    }
};
const Table& table() { static const Table t; return t; }
}  // namespace

uint16_t lookOf(const std::string& name, const std::string& nation) {
    for (auto& l : table().lines) if (name.find(l.part) != std::string::npos && (l.nation == "*" || nation.empty() || l.nation == nation)) return l.look;
    return 0;
}
const std::string& lookName(uint16_t look) { return table().names[look < table().names.size() ? look : 0]; }
int looks() { return int(table().names.size()); }
}  // namespace units
