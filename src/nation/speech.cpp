#include "speech.hpp"
#include "calendar.hpp"
#include <fstream>
#include <map>
#include <memory>
#include <mutex>

namespace nation {
const Speech& Speech::of(const std::string& countries, const std::string& id) {
    static std::mutex door;
    static std::map<std::string, std::unique_ptr<Speech>> all;
    const std::lock_guard<std::mutex> hold(door);
    auto& s = all[countries + "/" + id];
    if (s) return *s;
    s = std::make_unique<Speech>();
    std::ifstream in(countries + "/" + id + "/words.tsv");
    for (std::string l; std::getline(in, l);) {
        if (l.empty() || l[0] == '#' || l.starts_with("from\t")) continue;
        if (l.back() == '\r') l.pop_back();
        std::string f[4];
        size_t at = 0;
        for (auto& t : f) { const size_t e = std::min(l.find('\t', at), l.size()); t = at < l.size() ? l.substr(at, e - at) : "", at = e + 1; }
        Row r{-1000000, 1000000, f[2], f[3]};
        if (!f[0].empty() && !calendar::read(f[0].c_str(), r.from)) continue;
        if (!f[1].empty() && !calendar::read(f[1].c_str(), r.until)) continue;
        s->rows_.push_back(std::move(r));
    }
    return *s;
}
const std::string& Speech::operator()(int day, const std::string& key) const {
    static const std::string none;
    const Row* best = nullptr;                                  // of two that hold, the one that began later
    for (auto& r : rows_) if (r.key == key && r.from <= day && day <= r.until && (!best || r.from >= best->from)) best = &r;
    return best ? best->text : none;
}
std::string Speech::bare(int day, const std::string& key) const {
    std::string s = (*this)(day, key);
    if (s.starts_with("the ") || s.starts_with("The ")) s.erase(0, 4);
    return s;
}
}  // namespace nation
