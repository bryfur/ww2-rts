// Reads data/peace/*.tsv: the only part of this library that touches files.
#include "peace.hpp"
#include "states/table.hpp"
#include <map>

namespace peace {
bool read(const std::string& folder, const states::Data& powers, Data& d, std::string& error) {
    d = {};
    states::Table t;
    auto fail = [&](size_t row, const std::string& what) { error = t.where(row) + what; return false; };
    if (!t.read(folder + "/lands.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Land l;
        l.name = t.at(i, "area"), l.say = t.at(i, "say"), l.who = t.at(i, "who"), l.fate = t.at(i, "fate"), l.many = t.number(i, "many") > 0, l.people = t.number(i, "people"), l.jews = t.number(i, "jews");
        if (const std::string of = t.at(i, "of"); !of.empty() && (l.of = int8_t(powers.power(of))) < 0) return fail(i, "no power " + of);
        for (auto& w : states::split(t.at(i, "folk"), ' ')) {
            const size_t c = w.find(':');
            const int p = powers.power(w.substr(0, c)), part = c == std::string::npos ? 0 : std::atoi(w.c_str() + c + 1);
            if (p < 0 || part < 1 || part > 100) return fail(i, "whose people: " + w);
            l.folk.push_back({int8_t(p), int16_t(part)});
        }
        if (l.name.empty() || l.say.empty() || l.who.empty() || l.people < 1) return fail(i, "a land without a name or people");
        d.lands.push_back(std::move(l));
    }
    if (!t.read(folder + "/wants.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        static const std::map<std::string, Want::Kind> kinds = {{"whole", Want::Whole}, {"some", Want::Some}, {"empty", Want::Empty}};
        Want w;
        w.by = int8_t(powers.power(t.at(i, "by"))), w.of = int8_t(powers.power(t.at(i, "of"))), w.size = int16_t(t.number(i, "size")), w.text = t.at(i, "text");
        if (w.by < 0 || w.of < 0 || !kinds.count(t.at(i, "kind"))) return fail(i, "by, of or kind");
        w.kind = kinds.at(t.at(i, "kind"));
        if (w.kind != Want::Whole && (w.land = int16_t(d.land(t.at(i, "land")))) < 0) return fail(i, "no land " + t.at(i, "land"));
        if (std::string why; !states::parse(powers, t.at(i, "while"), w.needs, why)) return fail(i, why);
        d.wants.push_back(std::move(w));
    }
    if (!t.read(folder + "/occupiers.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        const Deed w{int8_t(powers.power(t.at(i, "by"))), int8_t(powers.power(t.at(i, "of"))), t.number(i, "after"), int16_t(t.number(i, "points")), t.at(i, "text")};
        if (w.by < 0 || w.of < 0 || w.points < 1 || w.text.empty()) return fail(i, "by, of, points or text");
        d.deeds.push_back(w);
    }
    if (!t.read(folder + "/unions.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Union u;
        u.a = int8_t(powers.power(t.at(i, "a"))), u.b = int8_t(powers.power(t.at(i, "b")));
        if (u.a < 0 || u.b < 0 || u.a == u.b) return fail(i, "which two states?");
        if (std::string why; !states::parse(powers, t.at(i, "while"), u.needs, why)) continue;
        d.unions.push_back(std::move(u));
    }
    for (const char* file : {"/goods.tsv", "/../world/goods.tsv"}) {         // those of the powers beyond the chart behind the others
    if (powers.beyond <= powers.first && file[1] == '.') break;
    if (!t.read(folder + file, error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        static const char* const mats[] = {"coal", "ore", "steel", "copper", "aluminium", "rubber", "explosive", "avgas", "petrol", "diesel", "fueloil", "grain"};
        Good g;
        g.from = int8_t(powers.power(t.at(i, "from"))), g.tons = t.number(i, "tons"), g.price = t.number(i, "price"), g.text = t.at(i, "text"), g.mat = 255;
        for (size_t m = 0; m < std::size(mats); ++m) if (t.at(i, "good") == mats[m]) g.mat = uint8_t(m);
        if (g.from < 0 || g.mat == 255 || g.tons < 1 || g.price < 1 || g.text.empty()) return fail(i, "from, good, tons or price");
        d.goods.push_back(g);
    }
    }
    if (!t.read(folder + "/sources.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        const Source s{int8_t(powers.power(t.at(i, "from"))), t.at(i, "books"), t.at(i, "route")};
        if (s.power < 0) return fail(i, "no power " + t.at(i, "from"));
        d.sources.push_back(s);
    }
    if (!t.read(folder + "/regimes.tsv", error)) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Regime r;
        r.power = int8_t(powers.power(t.at(i, "power"))), r.asks = t.number(i, "asks") > 0, r.votes = t.number(i, "votes") > 0, r.hunts = !t.at(i, "hunts").empty(), r.text = t.at(i, "text"), r.stays = t.at(i, "stays");
        if (r.power < 0) return fail(i, "no power " + t.at(i, "power"));
        if (std::string why; !states::parse(powers, t.at(i, "while"), r.needs, why)) continue;       // about something this program does not have
        d.regimes.push_back(std::move(r));
    }
    return true;
}
}  // namespace peace
