// What calls him, and how loudly. Red with a number on the button Army: somebody waits for his answer. Everything else he could look after (an objective, idle factories, free teams of
// research, the next step of a path, a decision he has not read) has one small blue point between them: the first of these that he has not seen to, and the next one only a day after he has
// opened the page of the last. On the first morning there is none: what is asked of him then lies beside the map (steps.cpp).
// And whoever opens a page finds the clock standing until he closes it, whichever page it is; what ran before runs on then.
#include "ui.hpp"

namespace ui {
using namespace campaign;

bool Ui::pageLies() const { return works_.open || lab_.open || pathsOpen_ || couldOpen_ || ordersOpen_ || seaPage_ || airPage_ || tonight_; }

void Ui::holdPages(app::Game& g) {
    const bool lies = pageLies();
    if (lies && !pageLay_) pageRan_ = ranLast_ && !run_.on, g.paused = true;
    else if (lies && !g.paused) pageRan_ = false;               // he has started it himself behind the page
    else if (!lies && pageLay_ && std::exchange(pageRan_, false) && g.paused && !modal() && !ask_ && !pool_ && !lull_ && !slips_.his()) g.paused = false;
    pageLay_ = lies, ranLast_ = !g.paused;
}

const std::string& Ui::nudge(app::Game& g) {
    static const std::string none;
    if (!g.war || !g.front || !g.nation || !begun_) return none;
    const Campaign& c = *g.war;
    struct Want { const char* key; int first; bool open, is; };     // first: not before this day of the war
    const bool peace = !c.war(g.nation);
    if (couldOpen_) for (auto& x : could_) couldSeen_.insert(x.id);
    const bool open[] = {aims_, works_.open, lab_.open, pathsOpen_, couldOpen_};
    if (nudgeHour_ == c.hour && nudgeWar_ == g.wars && std::none_of(std::begin(open), std::end(open), [](bool o) { return o; })) return nudge_;
    if (nudgeWar_ != g.wars) nudge_.clear(), nudgeRest_ = -1;
    nudgeHour_ = c.hour, nudgeWar_ = g.wars;
    const Country* books = booksOf(g);
    const bool paths = c.cabinets && c.cabinets.power[g.nation] >= 0 && std::any_of(c.cabinets.data->paths.begin(), c.cabinets.data->paths.end(), [&](auto& q) { return q.here && q.power == c.cabinets.power[g.nation]; });
    const Want all[] = {
        {"aims", 1, open[0], book_.running() < aims::Book::kMost && std::any_of(aimOffers_.begin(), aimOffers_.end(), [&](auto& o) { return !aimsSeen_.count(o.aim.id); })},
        {"books", 2, open[1], books && !books->economy.running()},
        {"lab", 4, open[2], labFree(g) > 0},
        {"paths", 7, open[3], paths && pathsFresh(g)},
        {"could", 10, open[4], std::any_of(could_.begin(), could_.end(), [&](auto& x) { return !couldSeen_.count(x.id); })},
    };
    nudge_.clear();
    const int day = (c.hour - c.start) / 24, slow = peace ? 3 : 1;
    for (auto& w : all) {
        const std::string key = w.key;
        if (!w.is) { nudged_.erase(key); continue; }            // done: the next time it is news again
        if (w.open) { if (!nudged_.count(key)) nudgeRest_ = c.hour + 24 * slow; nudged_[key] = c.hour; continue; }
        if (nudge_.empty() && c.hour >= nudgeRest_ && day >= w.first * slow && !(nudged_.count(key) && c.hour - nudged_[key] < 60 * 24)) nudge_ = key;
    }
    return nudge_;
}
}  // namespace ui
