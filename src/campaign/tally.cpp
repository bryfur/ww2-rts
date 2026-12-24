// How many we are. One count of an army, for every page, paper, slip and letter that speaks of it: three hands had three sums (104 divisions on one page, 95 on another, 74 in a list), and
// in a game about reading reports that is where trust is lost. The words are part of it: a division is what its army calls one, whatever its size; brigades, regiments, garrisons and
// frontier guards stand beside them and are never among them. "The strength of so many full divisions" is another number, men and not bodies of troops, and is always said so. out/test_truth
#include "campaign.hpp"
#include <algorithm>
#include <cctype>

namespace campaign {
bool Type::division() const {
    if (counts < 0) counts = int8_t(counted());                 // asked for every division of an army in every picture
    return counts;
}
bool Type::counted() const {
    std::string of = staffs();
    for (char& c : of) c = char(std::tolower(static_cast<unsigned char>(c)));
    if (of.find("division") != of.npos) return true;            // "Soviet cavalry division", with its 6,600 men
    if (local || kind == Fortress || men < 9000) return false;
    for (const char* small : {"brigade", "regiment", "battalion", "garrison", "sector", "region", "levies", "guerrilla", "troops", "works"}) if (of.find(small) != of.npos) return false;
    return true;                                                // "Chinese central corps"
}

void Campaign::enters(Tally& r, const Unit& u) const {
    const Type& t = types[size_t(u.type)];
    const bool whole = t.division() || (r.columns && t.kind != Type::Fortress);
    ++(whole ? r.divisions : r.smaller), r.men += u.men, r.full += std::max(u.start, u.men);
    if (whole) r.coming += u.ready > hour && u.ready < kNever, r.asleep += u.ready >= kNever;
}
Tally Campaign::tally(uint8_t nation) const {
    Tally r;
    r.columns = formation(nation) != "division";
    for (auto& u : units) if (u.nation == nation && !u.gone_()) enters(r, u);
    if (const Country* k = books(nation)) for (auto& f : k->economy.formations()) if (const auto& t = k->economy.data->types[size_t(f.type)]; f.stage == nation::Formation::Forming && t.division && !t.wave) ++r.raising;
    return r;
}
Tally Campaign::tally(const std::vector<int>& who) const {
    Tally r;
    r.columns = !splits.empty() && !who.empty() && formation(units[size_t(who[0])].nation) != "division";
    for (int i : who) if (!units[size_t(i)].gone_()) enters(r, units[size_t(i)]);
    return r;
}

// The strength of so many full divisions of 15,000 men, in tenths, that could stand in the field some days after an order to mobilise, thirty at the most. For thirty days it is what the
// governments reckon with (View::day30), and nobody has a sum of his own.
int Campaign::fields(uint8_t nation, int days) const { return int((soon(days)[nation] + listed(nation, days)) * 10 / 15000); }

int Campaign::reckons(uint8_t by, uint8_t of, int days) const {
    if (!cabinets || cabinets.power[by] < 0 || cabinets.power[of] < 0) return fields(of, days) / 10;
    const auto& v = cabinets.states.view();
    const int p = cabinets.power[by], q = cabinets.power[of], month = std::max(1, v.side[q].day30 > 0 ? int(v.side[q].day30) : fields(of, 30)), there = days >= 30 ? month : std::min(fields(of, days), month);
    if (by == of || friends(by, of)) return there / 10;
    const int told = v.seen[p][q] ? v.seen[p][q] : month * cabinets.data->powers[size_t(p)].sees / 1000;
    const int n = int(int64_t(there) * told / month);
    return n < 120 ? n / 10 : (n + 25) / 50 * 5;
}

// ---- What comes by sea ------------------------------------------------------------------------------------------------
Cargo Campaign::cargo(uint8_t nation) const {
    Cargo out;
    const Country* k = books(nation);
    if (!k || !k->files) return out;
    const auto& eco = k->economy;
    const auto& d = *k->files->data;
    const int month = nation::monthOf(eco.today());
    for (size_t i = 0; i < d.routes.size(); ++i) if (const auto& r = d.routes[i]; !r.sea.empty()) {
        const bool sails = eco.sailed(int(i));
        out.spoken |= sails;
        const int64_t n = r.design < 0 && eco.running(int(i)) ? eco.asked(i, month) : 0;
        if (n <= 0) continue;
        const int64_t comes = sails ? n * std::clamp(sea.flow(r.sea), 0, 1000) / 1000 : n;
        out.plan += n, out.comes += comes, out.goods[size_t(r.mat)].first += n, out.goods[size_t(r.mat)].second += comes;
        if (sails) { const auto p = sea.missing(r.sea); out.waits += n * p.waits / 1000, out.stopped += n * p.stopped / 1000, out.sunk += n * p.sunk / 1000; }
    }
    return out;
}
std::string Cargo::why() const {
    if (percent() >= 97) return "";
    return waits >= stopped && waits >= sunk ? "the other ships wait for convoys" : stopped >= sunk ? "the enemy's fleet stops the others" : "the others are sunk";
}

std::string Tally::words() const {
    auto many = [](int n, const char* one, const char* more) { return n == 1 ? std::string("one ") + one : std::to_string(n) + " " + more; };
    const std::string first = columns ? many(divisions, "column", "columns") : many(divisions, "division", "divisions");
    if (!smaller) return first;
    const std::string rest = many(smaller, "brigade or garrison", "brigades and garrisons");
    return divisions ? first + " and " + rest : rest;
}
}  // namespace campaign
