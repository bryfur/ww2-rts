// How a state speaks: data/countries/<ID>/words.tsv. Words change with the day: a cabinet becomes a war cabinet.
#pragma once
#include <string>
#include <vector>

namespace nation {
class Speech {
public:
    static const Speech& of(const std::string& countries, const std::string& id);          // the folder data/countries, and "FR"; read once. Empty if there is no such file
    const std::string& operator()(int day, const std::string& key) const;                   // the word of that day of the calendar, "the Quai d'Orsay"; "" if it has none
    std::string bare(int day, const std::string& key) const;                                // without its article, for the head of a paper: "Quai d'Orsay"
    bool empty() const { return rows_.empty(); }
private:
    struct Row { int from, until; std::string key, text; };
    std::vector<Row> rows_;
};
}  // namespace nation
