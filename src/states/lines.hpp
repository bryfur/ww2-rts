// A text of data/ in which one line says one thing: a word, a space, the rest; # before a remark. For load_paths.cpp and load_letters.cpp.
#pragma once
#include <fstream>
#include <string>
#include <vector>

namespace states {
struct Line { std::string word, rest; int number; };
inline bool lines(const std::string& file, std::vector<Line>& out) {
    out.clear();
    std::ifstream in(file);
    if (!in) return false;
    std::string s;
    for (int n = 1; std::getline(in, s); ++n) {
        while (!s.empty() && (s.back() == '\r' || s.back() == ' ')) s.pop_back();
        if (s.empty() || s[0] == '#') continue;
        const size_t gap = s.find(' ');
        out.push_back({s.substr(0, gap), gap == std::string::npos ? "" : s.substr(gap + 1), n});
    }
    return true;
}
}  // namespace states
