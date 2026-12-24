// Sentences that the program puts together, so that they read as if written: docs/words.md. Only words: no war, no state.
#pragma once
#include <string>
#include <utility>
#include <vector>

namespace phrase {
inline std::string big(std::string s) { if (!s.empty() && s[0] >= 'a' && s[0] <= 'z') s[0] = char(s[0] - 32); return s; }
// "France", "France and Belgium", "France, Belgium and others"
inline std::string listed(const std::vector<std::string>& l) { std::string s; for (size_t i = 0; i < l.size(); ++i) s += (!i ? "" : i + 1 == l.size() ? " and " : ", ") + l[i]; return s; }
inline std::string swapped(std::string s, const std::string& a, const std::string& b) { if (const size_t i = s.find(a); i != std::string::npos) s.replace(i, a.size(), b); return s; }
// Two reasons in one breath: "it gave Poland its word" and "it no longer trusts Germany" are "it gave Poland its word and no longer trusts Germany".
inline std::string reasons(const std::vector<std::string>& l) {
    std::string s;
    for (auto& r : l) {
        size_t same = 0;                                        // the subject they share
        for (const char* who : {"it ", "they "}) if (s.starts_with(who) && r.starts_with(who)) same = std::string(who).size();
        s += s.empty() ? r : same ? " and " + r.substr(same) : ", and " + r;
    }
    return s;
}
// A reason of one country as that of several: "they gave Poland their word", "their generals think Germany too strong".
inline std::string theirs(std::string s) {
    for (auto [a, b] : {std::pair{"it does not ", "they do not "}, {"it no longer trusts ", "they no longer trust "}, {"it is ", "they are "}, {"it gave ", "they gave "}, {"its own border is ", "their own borders are "}}) if (s.starts_with(a)) s = swapped(s, a, b);
    for (auto [a, b] : {std::pair{" its ", " their "}, {" pressing it ", " pressing them "}, {" beside it", " beside them"}}) s = swapped(s, a, b);
    return s.starts_with("its ") ? "their " + s.substr(4) : s;
}
// What one country does, said of several: " is manning its border" is " are manning their borders".
inline std::string plural(std::string s) {
    for (auto [a, b] : {std::pair{" is ", " are "}, {" has ", " have "}, {" stands ", " stand "}, {" protests", " protest"}, {" looks on", " look on"}, {" its border", " their borders"}, {" its mind", " their minds"}}) s = swapped(s, a, b);
    return s;
}
}  // namespace phrase
