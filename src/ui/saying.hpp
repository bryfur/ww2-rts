// Sentences of the staffs, said shorter or righter on a slip than whoever wrote them could know. Only words: no war, no graphics. test_slips
#pragma once
#include <map>
#include <string>
#include <vector>

namespace ui {
// "24 km from south-west of Modlin" is "24 km from a point south-west of Modlin"
inline std::string plain(std::string s) {
    for (const char* before : {" from ", " before ", " reached ", " on ", "is held up "}) for (const char* side : {"north", "south", "east", "west"}) for (size_t i = 0; (i = s.find(std::string(before) + side, i)) != std::string::npos;) {
        i += std::string(before).size();
        const size_t of = s.find(" of ", i), space = s.find(' ', i);
        if (of != std::string::npos && of == space) s.insert(i, "a point "), i += 8;       // "south-west of Modlin", and not "South Tyrol" or "west by rail"
    }
    for (size_t i = 0; (i = s.find(" tons", i)) != std::string::npos; i += 5) {             // "2100 tons" is "2,100 tons"
        size_t from = i;
        while (from && s[from - 1] >= '0' && s[from - 1] <= '9') --from;
        for (size_t k = i; k > from + 3;) k -= 3, s.insert(k, ","), ++i;
    }
    return s;
}

// An order for a narrow line, shorter step by step: "within 120 km of Essen" is "near Essen", and what is kept back is left out.
inline std::string orderBrief(std::string s) {
    if (const size_t a = s.find("within "), b = a == std::string::npos ? a : s.find(" km of ", a); b != std::string::npos) return s.replace(a, b + 7 - a, "near ");
    if (const size_t a = s.find(", with "), b = a == std::string::npos ? a : s.find(" kept back", a); b != std::string::npos) return s.erase(a, b + 10 - a);
    return s;
}

// "Tank factories: 25 % less for three years. Steel for tanks: 25 % less for three years." is "25 % less for three years: tank factories and steel for tanks."
// What has the same measure is told together, in the place of the first.
inline std::string shares(const std::string& t) {
    if (t.find(" % ") == std::string::npos) return t;
    struct One { std::string text; std::vector<std::string> what; };
    std::vector<One> out;
    std::map<std::string, size_t> at;                           // [measure]: its place
    for (size_t i = 0; i < t.size();) {
        size_t e = t.find(". ", i);
        if (e == std::string::npos) e = t.size() - (t.back() == '.');
        const std::string one = t.substr(i, e - i);
        i = e + 2;
        const size_t colon = one.find(": "), parts = one.find(" % ");
        if (colon == std::string::npos || parts == std::string::npos || parts < colon || one.find_first_not_of("0123456789", colon + 2) != parts) { out.push_back({one, {}}); continue; }
        const std::string measure = one.substr(colon + 2);
        std::string what = one.substr(0, colon);
        if (!what.starts_with("Bloch")) what[0] = char(what[0] | 32);
        if (const auto k = at.find(measure); k != at.end()) out[k->second].what.push_back(what);
        else at[measure] = out.size(), out.push_back({measure, {what}});
    }
    std::string s;
    for (auto& k : out) {
        s += (s.empty() ? "" : " ") + k.text;
        for (size_t i = 0; i < k.what.size(); ++i) s += (!i ? ": " : i + 1 == k.what.size() ? " and " : ", ") + k.what[i];
        s += ".";
    }
    return s;
}
}  // namespace ui
