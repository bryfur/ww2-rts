// Reads data/command/doctrine.tsv: the only part of this library that touches files.
#include "command.hpp"
#include <cstdlib>
#include <fstream>

namespace command {
bool read(const std::string& file, std::vector<Doctrine>& out, std::string& error) {
    std::ifstream in(file);
    if (!in) { error = "cannot read " + file; return false; }
    std::vector<std::string> columns;
    std::string s;
    out.clear();
    for (int n = 1; std::getline(in, s); ++n) {
        if (!s.empty() && s.back() == '\r') s.pop_back();
        if (s.empty() || s[0] == '#') continue;
        std::vector<std::string> cells;
        for (size_t at = 0;;) { const size_t e = s.find('\t', at); cells.push_back(s.substr(at, e - at)); if (e == std::string::npos) break; at = e + 1; }
        if (columns.empty()) { columns = cells; continue; }
        const std::string where = file + ":" + std::to_string(n) + ": ";
        if (cells.size() != columns.size()) { error = where + std::to_string(cells.size()) + " columns instead of " + std::to_string(columns.size()); return false; }
        Doctrine d;
        for (size_t k = 0; k < cells.size(); ++k) {
            const std::string& c = columns[k];
            const int v = std::atoi(cells[k].c_str());
            if (c == "id") d.id = cells[k]; else if (c == "reason") d.reason = cells[k];
            else if (c == "safe") d.safe = int16_t(v); else if (c == "works") d.works = int16_t(v); else if (c == "home") d.home = int16_t(v); else if (c == "ships") d.ships = int16_t(v);
            else { error = file + ": nobody knows the column " + c; return false; }
        }
        if (d.id.empty() || d.safe < 50 || d.safe > 300 || d.works < 0 || d.works > 300 || d.home < 0 || d.home > 60 || d.ships < 0 || d.ships > 1000) { error = where + "a number out of its range"; return false; }
        for (auto& o : out) if (o.id == d.id) { error = where + d.id + " has two rows"; return false; }
        out.push_back(std::move(d));
    }
    if (of(out, "*").id != "*") { error = file + ": no row *"; return false; }
    return true;
}
}  // namespace command
