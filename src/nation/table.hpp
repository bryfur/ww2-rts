// Tables with tabs between their cells, as all of data/ is written: for load.cpp and lands.cpp alone.
#pragma once
#include "nation/nation.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace nation {
struct Table {
    std::string file;
    std::vector<std::string> columns;
    std::vector<std::vector<std::string>> rows;
    std::vector<int> line;
    mutable std::string wrong;                                  // the first cell that is not what it should be
    bool read(const std::string& path, std::string& error, const Shelf* shelf = nullptr) {            // shelf: it lies there under the last part of its path, and on no disk
        std::ifstream disk;
        std::istringstream made;
        if (shelf) { const auto at = shelf->find(path.substr(path.rfind('/') + 1)); if (at == shelf->end()) { error = "the rule makes no " + path; return false; } made.str(at->second); }
        else if (disk.open(path); !disk) { error = "cannot read " + path; return false; }
        std::istream& in = shelf ? static_cast<std::istream&>(made) : disk;
        file = path;
        std::string s;
        for (int n = 1; std::getline(in, s); ++n) {
            if (!s.empty() && s.back() == '\r') s.pop_back();
            if (s.empty() || s[0] == '#') continue;
            std::vector<std::string> cells;
            for (size_t at = 0;;) { size_t e = s.find('\t', at); cells.push_back(s.substr(at, e - at)); if (e == std::string::npos) break; at = e + 1; }
            if (columns.empty()) columns = cells; else cells.resize(columns.size()), rows.push_back(cells), line.push_back(n);
        }
        return true;
    }
    const std::string& at(size_t row, const char* column) const {
        static const std::string none;
        auto c = std::find(columns.begin(), columns.end(), column);
        return c == columns.end() ? none : rows[row][size_t(c - columns.begin())];
    }
    double number(size_t row, const char* column) const {       // empty is 0; anything else must be a number to its end
        const std::string& s = at(row, column);
        char* end = nullptr;
        const double v = std::strtod(s.c_str(), &end);
        if ((*end != 0 || !std::isfinite(v)) && wrong.empty()) wrong = where(row) + ": '" + s + "' in " + column + " is not a number";
        return v;
    }
    int64_t scaled(size_t row, const char* column = "value") const;
    std::string where(size_t row) const { return file + ":" + std::to_string(line[row]); }
};

// Everything in the economy is kept in kilograms, heads, thousandths of a mark and so on; the files say what they mean.
inline int64_t scaled(double v, const std::string& unit, bool& known) {
    static const std::pair<const char*, double> units[] = {{"t", 1e3}, {"kt", 1e6}, {"Mt", 1e9}, {"thousand", 1e3}, {"million", 1e6}, {"MRM", 1e3}, {"kRM", 1}};
    for (auto& u : units) if (unit == u.first) return int64_t(std::llround(v * u.second));
    known = unit.empty();
    return int64_t(std::llround(v));
}
inline int64_t Table::scaled(size_t row, const char* column) const {
    bool known = true;
    const int64_t v = nation::scaled(number(row, column), at(row, "unit"), known);
    if (!known && wrong.empty()) wrong = where(row) + ": unknown unit '" + at(row, "unit") + "'";
    return v;
}
}  // namespace nation
