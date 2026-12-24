// Sentences that the program puts together, so that they read as if written: docs/words.md. Only words: no war, no state.
#pragma once
#include <algorithm>
#include <cctype>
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
        for (const char* who : {"it ", "they ", "we "}) if (s.starts_with(who) && r.starts_with(who)) same = std::string(who).size();
        s += s.empty() ? r : same ? " and " + r.substr(same) : ", and " + r;
    }
    return s;
}
// A reason of one country as that of several: "they gave Poland their word", "their generals think Germany too strong".
inline std::string theirs(std::string s) {
    for (auto [a, b] : {std::pair{"it does not ", "they do not "}, {"it no longer trusts ", "they no longer trust "}, {"it is ", "they are "}, {"it gave ", "they gave "}, {"its own border is ", "their own borders are "}, {"it has ", "they have "}}) if (s.starts_with(a)) s = swapped(s, a, b);
    for (auto [a, b] : {std::pair{" its ", " their "}, {" pressing it ", " pressing them "}, {" beside it", " beside them"}}) s = swapped(s, a, b);
    return s.starts_with("its ") ? "their " + s.substr(4) : s;
}
// What one country does, said of several: " is manning its border" is " are manning their borders".
inline std::string plural(std::string s) {
    for (auto [a, b] : {std::pair{" is ", " are "}, {" has ", " have "}, {" stands ", " stand "}, {" protests", " protest"}, {" looks on", " look on"}, {" its border", " their borders"}, {" its mind", " their minds"}}) s = swapped(s, a, b);
    return s;
}
// What a state does, said by itself: " declares war on Poland" is " declare war on Poland". Only the first word, and only the present.
inline std::string verb(std::string s) {
    const size_t a = s.find_first_not_of(' '), b = a == std::string::npos ? a : std::min(s.find_first_of(" ,.:", a), s.size());
    if (a == std::string::npos) return s;
    const std::string w = s.substr(a, b - a);
    for (auto [one, we] : {std::pair{"is", "are"}, {"has", "have"}, {"does", "do"}, {"was", "were"}}) if (w == one) return s.replace(a, b - a, we);
    if (w.size() < 3 || w.back() != 's' || w == "always" || w == "perhaps") return s;
    if (w.ends_with("ies")) return s.replace(a, b - a, w.substr(0, w.size() - 3) + "y");
    return s.replace(a, b - a, w.substr(0, w.size() - (w.ends_with("shes") || w.ends_with("ches") || w.ends_with("sses") || w.ends_with("xes") || w.ends_with("oes") ? 2 : 1)));
}
// The same with everything that is its own: " keeps its word" is " keep our word". Where "its" is somebody else's, take verb().
inline std::string ours(std::string s) {
    s = verb(std::move(s));
    for (auto [a, b] : {std::pair{" and calls up ", " and call up "}, {" and brings ", " and bring "}, {" and sends ", " and send "}, {" and takes ", " and take "}, {" and gives ", " and give "}, {" and orders ", " and order "}, {" and lays ", " and lay "}, {" and prepares ", " and prepare "}}) if (const size_t i = s.find(a); i != std::string::npos) s.replace(i, std::string(a).size(), b);          // a second verb: the few that the tables use
    for (auto [a, b] : {std::pair{" its ", " our "}, {" it says", " we say"}, {" itself", " ourselves"}}) for (size_t i = 0; (i = s.find(a, i)) != std::string::npos;) s.replace(i, std::string(a).size(), b);
    return s;
}
// A reason of a country as its own: "we gave Poland our word".
inline std::string our(const std::string& s) {
    std::string t = theirs(s);
    if (t.starts_with("they ")) t = "we " + t.substr(5); else if (t.starts_with("their ")) t = "our " + t.substr(6);
    for (auto [a, b] : {std::pair{" their ", " our "}, {" them", " us"}}) t = swapped(t, a, b);
    return t;
}
// Where an attack goes: "Attack towards Radom", "Attack north of Radom".
inline std::string towards(const std::string& place) { return (!place.empty() && place[0] >= 'a' && place[0] <= 'z' ? "Attack " : "Attack towards ") + place; }
// A sentence of a table, read in the country it names: "Britain guarantees Poland" is "We guarantee Poland", "Italy declares war on France and Britain" is "Italy declares war on us and Britain".
inline std::string toUs(std::string s, const std::string& name) {
    if (s.starts_with(name + " and ")) s = "We" + s.substr(name.size());
    else if (s.starts_with(name + " ")) s = "We" + ours(s.substr(name.size()));
    else if (const size_t i = s.find(" and " + name + " "); i != std::string::npos && s.find(' ') == i) s = "We and " + s.substr(0, i) + s.substr(i + 5 + name.size());
    for (const char* before : {" with ", " on ", " to ", " from ", " against ", " and ", " attacks ", " guarantees ", " fights ", " for ", " of "}) {
        const std::string whole = before + name;
        if (const size_t i = s.find(whole), e = i + whole.size(); i != std::string::npos && (e == s.size() || (!std::isalpha(static_cast<unsigned char>(s[e])) && s[e] != '\''))) s = s.replace(i, whole.size(), std::string(before) + "us");
    }
    return s;
}
}  // namespace phrase
