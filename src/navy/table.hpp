// Text files with tabs, # for remarks, the first line naming the columns.
#pragma once
#include <cstdlib>
#include <fstream>
#include <map>
#include <string>
#include <vector>

namespace navy {
inline std::vector<std::string> split(const std::string& l, char by) {
    std::vector<std::string> v;
    for (size_t a = 0;;) {
        const size_t b = l.find(by, a);
        v.push_back(l.substr(a, b == std::string::npos ? b : b - a));
        if (b == std::string::npos) return v;
        a = b + 1;
    }
}
struct Table {
    std::map<std::string, size_t> column;
    std::vector<std::vector<std::string>> rows;
    bool read(const std::string& path) {
        std::ifstream f(path);
        for (std::string l; std::getline(f, l);) {
            if (!l.empty() && l.back() == '\r') l.pop_back();
            if (l.empty() || l[0] == '#') continue;
            auto v = split(l, '\t');
            if (column.empty()) for (size_t i = 0; i < v.size(); ++i) column[v[i]] = i;
            else rows.push_back(std::move(v));
        }
        return !column.empty();
    }
    std::string text(const std::vector<std::string>& r, const char* c) const { auto it = column.find(c); return it == column.end() || it->second >= r.size() ? std::string() : r[it->second]; }
    double number(const std::vector<std::string>& r, const char* c, double otherwise = 0) const {
        const std::string s = text(r, c);
        char* end;
        const double v = std::strtod(s.c_str(), &end);
        return end == s.c_str() ? otherwise : v;
    }
};
inline std::vector<std::pair<double, double>> places(const std::string& s) {         // "18.67 54.40;18.70 54.41"
    std::vector<std::pair<double, double>> out;
    for (auto& p : split(s, ';')) { double lon, lat; if (std::sscanf(p.c_str(), "%lf %lf", &lon, &lat) == 2) out.push_back({lon, lat}); }
    return out;
}
}  // namespace navy
