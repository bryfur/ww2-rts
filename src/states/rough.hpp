// A world of rough numbers for governments to look at, so that they can be run without a map, by the thousand: out/states and the tests.
// Its armies are data/states/rough.tsv and grow by the pace the governments themselves give their programmes. Germany's orders, its purse and how
// long a small war lasts are guessed here, in plain sight; what they were guessed after is said beside them. In the game the campaign and the
// economy take their place. So months that come out of this world prove little; what governments answer to a move uses none of the dates in it.
#pragma once
#include "states.hpp"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace states {
struct Rough {
    std::shared_ptr<const Data> data;
    States states;
    View view;
    int64_t strength[kPowers] = {}, growth[kPowers] = {};       // thousandths of a division; the same a year
    int64_t purse = 88000, order = 0;                          // thousands of RM; thousandths of a division still to come from the last autumn order
    bool arms = true;                                           // false: the player raises nothing new
    uint64_t seed = 1;
    std::vector<Act> diary;
    int DE = 0, GB = 0;

    static bool numbers(const std::string& folder, const Data& d, int64_t (&s)[kPowers], int64_t (&g)[kPowers], std::string& error) {
        std::ifstream in(folder + "/rough.tsv");
        if (!in) return error = "cannot read rough.tsv", false;
        for (std::string l; std::getline(in, l);) {
            if (l.empty() || l[0] == '#') continue;
            std::istringstream w(l);
            std::string id;
            int a = 0, b = 0;
            if (!(w >> id >> a >> b)) continue;                 // the head
            const int p = d.power(id);
            if (p < 0) return error = "rough.tsv: no power " + id, false;
            s[p] = a * 1000, g[p] = b * 1000;
        }
        return true;
    }
    void begin(std::shared_ptr<const Data> d, int day, uint64_t s, const int64_t (&strong)[kPowers], const int64_t (&grows)[kPowers]) {
        data = d, seed = s, DE = d->power("DE"), GB = d->power("GB");
        std::copy(strong, strong + kPowers, strength), std::copy(grows, grows + kPowers, growth);
        states.begin(d, day, s);
        view = {}, view.day = day, diary.clear();
        if (day > 1000) {                                       // a start in 1939: grown at a hundred per cent, and Germany as it stood
            for (size_t p = 0; p < d->powers.size(); ++p) strength[p] += growth[p] * day / 365;
            strength[DE] = 103000, strength[d->power("AT")] = 0, strength[d->power("CZ")] = 0, purse = 30000;
            view.side[d->power("AT")].beaten = view.side[d->power("CZ")].beaten = true;
        }
        if (beyond()) {                                         // somebody leads Japan or China: then those beyond the chart have armies as well, and the war that is on there is on
            static const struct { const char* id; int strong, grows; } far[] = {{"JP", 26, 7}, {"CN", 24, 0}, {"MCK", 5, 1}, {"US", 9, 3}, {"MN", 1, 0}, {"SHN", 2, 0}, {"KWS", 4, 0}, {"SZC", 4, 0}, {"CCP", 1, 1}};       // divisions of ours, by what theirs are worth, and more a year; ours, near what Campaign::view says of them
            for (auto& f : far) if (const int q = d->power(f.id); q >= 0) strength[q] = f.strong * 1000 + int64_t(f.grows) * 1000 * day / 365, growth[q] = f.grows * 1000;
            for (auto& b : d->done) if (b.day <= day && b.fact.starts_with("war:")) if (const auto w = b.fact.substr(4); w.find('-') != std::string::npos) if (const int x = d->power(w.substr(0, w.find('-'))), y = d->power(w.substr(w.find('-') + 1)); x >= 0 && y >= 0 && (d->far(x) || d->far(y))) view.side[x].foes |= bit(y), view.side[y].foes |= bit(x);
            if (const int cn = d->power("CN"); view.side[cn].foes.has(d->power("JP"))) view.side[cn].lost = kStays, view.side[cn].land = 170, view.side[cn].capital = false;
        }
        show();
    }
    static constexpr int kStays = 340;                          // thousandths of China's army that are gone when the front comes to rest, after some five months. In the game src/campaign/afield.cpp tells it
    bool beyond() const { return states.player >= 0 && data->far(states.player); }
    // The war in China without its fronts: the coast and the capital are lost within months, the west holds. And the oil of whoever is cut off from it.
    void afield() {
        const int jp = data->power("JP"), cn = data->power("CN");
        if (Side& c = view.side[cn]; c.foes.has(jp) && c.lost < kStays) c.lost = int16_t(std::min(kStays, c.lost + 2 + view.day % 3 / 2)), c.land = int16_t(c.lost / 2), c.capital = c.capital && c.lost < 260;
        states.refusedTerms(cn, 30);                            // by the rough table of terms it would lay down its arms with a third of its army gone. Chungking never asked
        if (const int32_t stop = states.since("oilstop"); stop >= 0) view.side[jp].petrol = int16_t(std::max(0, 600 - (view.day - stop)));
    }
    int p(const char* id) const { return data->power(id); }
    int luck(int k) const { uint64_t h = seed * 0x9e3779b97f4a7c15ull ^ uint64_t(uint32_t(k)) * 0xbf58476d1ce4e5b9ull; h ^= h >> 29, h *= 0x94d049bb133111ebull, h ^= h >> 32; return int(h % 1000); }
    void show() {
        for (size_t i = 0; i < data->powers.size(); ++i) view.side[i].day30 = int32_t(strength[i] / 100);
        view.side[DE].purse = int16_t(std::clamp<int64_t>(purse / 9000, 0, 24));
        // What its staff would say of an attack on France, by the count of divisions alone: two thirds of its own against less than half of theirs and two thirds of the neutrals'. No
        // map, no works: straight over the border it always looks worse here. The shares are guessed after what src/campaign/resolve.cpp makes of the real map.
        const int FR = data->power("FR");
        int64_t theirs = 0, between = 0;
        for (const char* n : {"FR", "GB"}) theirs += view.side[data->power(n)].day30;
        for (const char* n : {"BE", "NL", "LU"}) if (const auto& m = view.side[data->power(n)]; !m.beaten) between += m.day30;
        Outlook& o = view.outlook[DE];
        o = {};
        if (view.side[DE].foes.has(FR) && !view.side[FR].beaten && !view.side[DE].beaten) {
            const double odds = 100 * std::log2(std::max(1.0, 0.65 * double(view.side[DE].day30)) / std::max(1.0, 0.45 * double(theirs) + 0.7 * double(between)));
            o.foe = int8_t(FR), o.around = int16_t(std::clamp(odds, -900.0, 900.0)), o.through = int16_t(o.around - 100);
        }
    }
    // What the stand-in raises from each October on, thousandths of divisions, as far as men and currency go. Set after what nation's economy of 1936 gives
    // under history's allotments: some 75 that can march in a month in October 1938, 105 in September 1939. In a peace that goes on that economy gives far less: its currency lies at the
    // floor, steel falls by an eighth from 1938 to 1941, and 46 divisions of the peace army become 68 in three years.
    int64_t wish(int year) const { return year <= 1936 ? 16000 : year == 1937 ? 16000 : year == 1938 ? 40000 : view.side[DE].foes ? 32000 : 12000; }
    std::vector<Act> day() {
        const calendar::Date d = calendar::dateOf(view.day);
        for (size_t i = 0; i < data->powers.size(); ++i) if (int(i) != DE && !view.side[i].beaten) strength[i] += (growth[i] + (int(i) == GB && states.since("conscription") >= 0 ? 14000 : 0)) * states.pace(int(i)) / 100 / 365;       // 32 divisions planned in February 1939, 55 in August for 1941
        if (d.month == 10 && d.day == 1 && arms) order += wish(d.year);
        const int64_t come = std::min(order, order / 200 + 20);
        order -= come, strength[DE] += come;
        // Free currency: 45 million RM asked in a month, 36 earned (docs/prewar.md, section 4.4). In nation's economy too it lies at the floor from 1936 on;
        // what that costs in divisions is in wish() already.
        if (d.day == 1) purse = std::max<int64_t>(0, purse - 9000);
        // Wars. The weaker loses its army at a pace that follows the odds: Poland's was gone in five weeks.
        for (size_t a = 0; a < data->powers.size(); ++a) for (size_t b = 0; b < data->powers.size(); ++b) if (view.side[a].foes.has(b) && !view.side[a].beaten && !view.side[b].beaten) fight(int(a), int(b));
        if (beyond()) afield();
        show();
        auto acts = states.morning(view);
        for (auto& x : acts) apply(x);
        diary.insert(diary.end(), acts.begin(), acts.end());
        ++view.day;
        return acts;
    }
    Bits contact(int a) const {                                 // whom it can reach at all
        Bits b;
        static const std::pair<const char*, const char*> near[] = {{"DE", "PL FR CZ AT BE NL LU DK NO LT YU GR SU"}, {"SU", "PL FI EE LV LT RO DE"}, {"IT", "FR AL GR YU"}, {"HU", "CZ RO YU"}, {"PL", "CZ LT"}, {"BG", "RO GR"}};
        for (auto& [x, l] : near) { std::istringstream w(l); for (std::string y; w >> y;) { if (p(x) == a) b |= bit(p(y.c_str())); if (p(y.c_str()) == a) b |= bit(p(x)); } }
        return b;
    }
    void fight(int a, int b) {                                  // a attacks b
        if (!(contact(a).has(b))) return;
        // Between Germany and the West stand the works: nobody gets through them before Belgium is in it, and whoever sits behind them is no help to those who fight elsewhere.
        const auto behind = [&](int o) { return o == p("FR") || o == p("GB"); };
        const bool shut = !(view.side[p("BE")].beaten || view.side[p("BE")].foes.has(DE)), west = a == DE && behind(b);
        if (shut && (west || (b == DE && behind(a)))) return;
        int64_t mine = strength[a], his = strength[b];
        for (size_t o = 0; o < data->powers.size(); ++o) if (int(o) != a && view.side[o].foes.has(b) && (contact(int(o)).has(b)) && !(shut && b == DE && behind(int(o)))) mine += strength[o];
        if (west) his += std::min<int64_t>(strength[p("GB")], 13000);          // what Britain had in France by May 1940
        const int64_t odds = mine * 1000 / std::max<int64_t>(1, his);
        if (odds < 1050) return;
        const int days = std::clamp<int>(int(60000 / odds) + 12 + luck(a * 64 + b + 7) / 50, 3, 400);
        Side& s = view.side[b];
        s.lost = int16_t(std::min(1000, s.lost + 1000 / days)), s.land = s.lost;
        if (s.lost >= 550) s.capital = false;
        if (s.lost >= 990) {                                    // and it is over for everybody who fought it
            s.beaten = true, s.foes = {};
            for (auto& o : view.side) o.foes &= ~bit(b);
        }
    }
    void apply(const Act& a) {
        auto level = [&](int who, Level l) { if (who >= 0 && view.side[who].level < l) view.side[who].level = l; };
        switch (a.what) {
        case What::Cover: level(a.by, Level::Cover); break;
        case What::Partial: level(a.by, Level::Partial); break;
        case What::General: level(a.by, Level::General); break;
        case What::StandDown: view.side[a.by].level = Level::Peace; break;
        case What::War: view.side[a.by].foes |= bit(a.about), view.side[a.about].foes |= bit(a.by), level(a.by, Level::General), level(a.about, Level::General); break;
        case What::Settle: {
            const std::string& q = data->questions[size_t(a.question)].id;
            const int cz = p("CZ"), at = p("AT");
            if (q == "austria") strength[DE] += strength[at] * 8 / 10, strength[at] = 0, view.side[at].beaten = true;
            if (q == "sudetenland") strength[cz] = strength[cz] * 45 / 100;          // the works are lost, and a third of the men
            if (q == "prague" || q == "on:CZ") strength[cz] = 0, view.side[cz].beaten = true;
            if (a.about >= 0 && data->questions[size_t(a.question)].form == Question::Attack) view.side[a.about].beaten = true;
            break;
        }
        case What::Peace: if (a.about >= 0) view.side[a.by].foes &= ~bit(a.about), view.side[a.about].foes &= ~bit(a.by); break;          // as Campaign::peaceAlone
        case What::Truce: case What::LayDown:
            view.side[a.by].beaten = true, view.side[a.by].foes = {};
            for (auto& o : view.side) o.foes &= ~bit(a.by);
            break;
        default: break;
        }
        if (a.what == What::Settle && a.about >= 0 && states.crisis(a.question).fought && (states.crisis(a.question).stage == States::Settled || data->questions[size_t(a.question)].limited == 1)) view.side[a.by].foes &= ~bit(a.about), view.side[a.about].foes &= ~bit(a.by);
    }
};
}  // namespace states
