// A table of data/: columns separated by tabs, # before a remark. For load.cpp and load_paths.cpp, the only parts of this library that touch files.
#pragma once
#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace states {
struct Table {
    std::string file;
    std::vector<std::string> columns;
    std::vector<std::vector<std::string>> rows;
    std::vector<int> line;
    bool read(const std::string& path, std::string& error) {
        *this = {};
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
inline std::vector<std::string> split(const std::string& s, char by) {
    std::vector<std::string> out;
    std::string one;
    for (std::istringstream in(s); std::getline(in, one, by);) if (!one.empty()) out.push_back(one);
    return out;
}
}  // namespace states
