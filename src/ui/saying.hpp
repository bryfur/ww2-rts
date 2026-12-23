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
    return s;
}

// "Works for tanks: 25 parts in a hundred less for three years. Steel for tanks: 25 parts in a hundred less for three years." is "25 % less for three years: works for tanks,
// steel for tanks." What has the same measure is told together, in the place of the first.
inline std::string shares(const std::string& t) {
    static const std::string kParts = " parts in a hundred ";
    if (t.find(" parts in a hundred") == std::string::npos) return t;
    std::vector<std::string> out;
    std::map<std::string, size_t> at;                           // [measure]: its place
    for (size_t i = 0; i < t.size();) {
        size_t e = t.find(". ", i);
        if (e == std::string::npos) e = t.size() - (t.back() == '.');
        std::string one = t.substr(i, e - i);
        i = e + 2;
        const size_t colon = one.find(": "), parts = one.find(kParts);
        const bool dial = colon != std::string::npos && parts != std::string::npos && parts > colon && one.find_first_not_of("0123456789", colon + 2) == parts;
        if (dial) {
            const std::string measure = one.substr(colon + 2, parts - colon - 2) + " % " + one.substr(parts + kParts.size());
            std::string what = one.substr(0, colon);
            what[0] = char(what[0] | 32);
            if (const auto k = at.find(measure); k != at.end()) { out[k->second] += ", " + what; continue; }
            at[measure] = out.size(), one = measure + ": " + what;
        }
        for (size_t k; (k = one.find(" parts in a hundred")) != std::string::npos;) one.replace(k, 19, " %");
        out.push_back(one);
    }
    std::string s;
    for (auto& k : out) s += (s.empty() ? "" : " ") + k + ".";
    return s;
}
}  // namespace ui
