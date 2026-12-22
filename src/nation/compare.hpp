// Runs the war economy with historical decisions and sets it beside the sourced figures.
#pragma once
#include "nation/nation.hpp"
#include <functional>

namespace nation {

std::string monthName(int month);                               // "1940-05"
// The value of one series of history.tsv in one month of a run. False if the run has no such series.
bool value(const Economy& e, const Month& m, const std::string& series, double& v);
bool atEnd(const std::string& series);                          // a stock or a strength: the last month counts, not the mean

bool follows(const std::string& series);                       // comes out of the rules, and was not put in or fitted

struct Row { std::string series; int from, to; double history, run; const Series* source; };
struct Comparison { std::vector<Row> rows; std::string text; };
Comparison compare(const Economy& e, const Files& f);

// The whole war to a day; `each` may change the policy every morning, after the historical decisions.
Economy run(const Files& f, int until, const std::function<void(Economy&)>& each = {});

bool fit(const std::string& folder, const Files& f);            // rewrites the rows marked "fit" in choices_history.tsv

}  // namespace nation
