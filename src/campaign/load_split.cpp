// data/split: countries that may split in two, and what is known of it. Read once for a start; split.cpp and levy.cpp go by it.
#include "campaign.hpp"
#include "kin.hpp"
#include "map/world.hpp"
#include "states/table.hpp"
#include <cmath>
#include <filesystem>

namespace campaign {
bool readSchisms(const Files& f, const Ground& g, const Campaign& c, std::vector<Schism>& out, std::string& error) {
    const std::string folder = f.own + "/../split";
    using states::Table;
    out.clear();
    if (!std::filesystem::exists(folder + "/splits.tsv")) return true;
    Table t;
    auto open = [&](Table& t, const char* name) { return t.read(folder + "/" + name, error); };
    auto place = [&](const Table& t, size_t i) { double x, y; map::project(std::atof(t.at(i, "lon").c_str()), std::atof(t.at(i, "lat").c_str()), x, y); return g.cellAt(x, y); };
    auto two = [](const std::string& s, auto& v) { int a = 0, b = 0; if (std::sscanf(s.c_str(), "%d %d", &a, &b) == 2) v[0] = a, v[1] = b; };
    auto side = [&](const Table& t, size_t i, uint8_t& s) { const std::string& w = t.at(i, "side"); if (w != "state" && w != "other") return error = t.where(i) + "state or other?", false; s = w == "other"; return true; };
    if (!open(t, "splits.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Schism s;
        s.id = t.at(i, "id"), s.act = t.at(i, "act"), s.country = t.at(i, "country"), s.other = t.at(i, "other"), s.adjective = t.at(i, "adjective"), s.power = t.at(i, "power"), s.like = t.at(i, "like"), s.seat = t.at(i, "seat"), s.seatState = t.at(i, "seat_state"), s.text = t.at(i, "text");
        for (size_t a = 0; a < t.at(i, "never").size();) { const std::string& w = t.at(i, "never"); const size_t e = std::min(w.find('|', a), w.size()); s.never.push_back(w.substr(a, e - a)), a = e + 1; }
        s.home = t.at(i, "home"), s.leaves = t.at(i, "leaves"), s.stays = std::atoi(t.at(i, "stays").c_str()), s.regime = t.at(i, "regime") == "other", s.chance = t.at(i, "chance").empty() ? 100 : std::atoi(t.at(i, "chance").c_str()), s.was = t.at(i, "was"), s.lead = t.at(i, "lead");
        s.leader = t.at(i, "leader_other"), s.colour = uint32_t(std::strtoul(t.at(i, "colour").c_str(), nullptr, 16));
        s.will[0] = t.number(i, "will_state"), s.will[1] = t.number(i, "will_other"), s.levy = t.number(i, "levy"), s.price = t.number(i, "price");
        two(t.at(i, "men"), s.men), two(t.at(i, "guns"), s.guns), two(t.at(i, "gold"), s.gold), two(t.at(i, "arms"), s.arms), two(t.at(i, "hours"), s.hours), two(t.at(i, "bold"), s.bold), two(t.at(i, "skill"), s.skill), s.army = t.number(i, "army"), s.militia = t.number(i, "militia");
        calendar::read(t.at(i, "like_from").c_str(), s.likeFrom);
        if (s.id.empty() || s.other.empty() || s.power.empty() || (c.cabinets && c.cabinets.data->row(s.act) < 0)) return error = t.where(i) + "id, name, or an act nobody knows: " + s.act, false;
        kin::add({s.other, s.like.empty() ? s.country : s.like, s.adjective, s.likeFrom, s.colour});
        // The foreign units, by the day on which they came after the act that sent them.
        if (const std::string file = t.at(i, "aid"); !file.empty()) {
            Table a, done;
            if (!a.read(f.oob + "/" + file, error) || !done.read(f.own + "/../states/done.tsv", error)) return false;
            for (size_t k = 0; k < a.rows.size(); ++k) {
                Schism::Aid x;
                x.act = a.at(k, "needs"), x.giver = a.at(k, "giver"), x.name = a.at(k, "unit"), x.plane = a.at(k, "equipment"), x.side = a.at(k, "to") == "rebels", x.cell = place(a, k), x.men = a.number(k, "men");
                x.planes = int16_t(a.number(k, "aircraft")), x.tanks = int16_t(a.number(k, "tanks")), x.guns = int16_t(a.number(k, "guns")), x.plane = x.plane.substr(0, x.plane.find_first_of(",;:"));
                const std::string kind = a.at(k, "kind");
                x.wing = x.planes >= 3 && kind != "maritime reconnaissance";
                x.role = kind == "transport" ? Role::Transport : kind == "bomber" ? Role::Bomber : kind == "ground attack" || kind == "dive bomber" ? Role::Dive : kind == "reconnaissance" ? Role::Recon : Role::Fighter;
                int came = 0, began = -1, until = 0;
                if (!calendar::read(a.at(k, "formed").c_str(), came)) continue;
                for (size_t q = 0; q < done.rows.size(); ++q) if (done.at(q, "fact") == x.act) calendar::read(done.at(q, "day").c_str(), began);
                if (began < 0 || (!x.wing && x.men < 1500 && !x.tanks && !x.guns)) continue;           // staffs, signallers and companies are in the numbers of the others
                x.after = std::max(1, came - began), x.stays = calendar::read(a.at(k, "until").c_str(), until) ? until - came : 1 << 20;
                s.aid.push_back(std::move(x));
            }
        }
        out.push_back(std::move(s));
    }
    auto find = [&](const Table& t, size_t i) -> Schism* { for (auto& s : out) if (s.id == t.at(i, "split")) return &s; error = t.where(i) + "no such split"; return nullptr; };
    if (!open(t, "towns.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Schism* s = find(t, i);
        Schism::Town w;
        if (!s || !side(t, i, w.side)) return false;
        w.name = t.at(i, "name"), w.cell = place(t, i), w.reach = float(std::atof(t.at(i, "reach").c_str())), w.with = t.at(i, "with"), w.doubt = int16_t(t.number(i, "doubt"));
        if (w.cell < 0 && !g.south()) continue;                 // the ground of a war begun before the map had the south
        if (w.cell < 0 || w.reach <= 0) return error = t.where(i) + "off the map, or no reach", false;
        s->towns.push_back(std::move(w));
    }
    if (!open(t, "staffs.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Schism* s = find(t, i);
        Schism::Staff w;
        if (!s || !side(t, i, w.side)) return false;
        w.id = t.at(i, "id"), w.name = t.at(i, "name"), w.leader = t.at(i, "leader"), w.commander = t.at(i, "commander"), w.cell = place(t, i);
        s->staffs.push_back(std::move(w));
    }
    if (!open(t, "kinds.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Schism* s = find(t, i);
        Schism::Kind w;
        if (!s || !side(t, i, w.side)) return false;
        Design& d = w.design;
        w.id = t.at(i, "kind"), w.becomes = t.at(i, "becomes"), w.skill = int16_t(t.number(i, "skill")), w.from = t.at(i, "new").empty() ? int16_t(-1) : int16_t(t.number(i, "new")), w.after = int16_t(t.number(i, "after")), w.reach = int16_t(t.number(i, "reach") * 1000 / kCell);
        d.name = t.at(i, "title"), d.what = -1, d.kind = t.at(i, "form") == "garrison" ? Type::Fortress : t.at(i, "form") == "cavalry" ? Type::Cavalry : Type::Infantry;
        d.men = t.number(i, "men"), d.horses = t.number(i, "horses"), d.trucks = t.number(i, "trucks"), d.guns = t.number(i, "guns"), d.antiTank = t.number(i, "at_guns"), d.tanks = t.number(i, "tanks"), d.battalions = t.number(i, "battalions"), d.speed = t.number(i, "speed");
        for (auto& r : states::split(t.at(i, "companies"), ';')) {
            const size_t a = r.find('='), b = r.find('@');
            if (a == r.npos || b == r.npos) return error = t.where(i) + "company = how many @ role", false;
            d.rows.push_back({r.substr(r.find_first_not_of(' '), a - r.find_first_not_of(' ')), r.substr(b + 1), int16_t(std::atoi(r.c_str() + a + 1))});
        }
        if (d.men <= 0 || d.speed <= 0 || d.rows.empty()) return error = t.where(i) + "men, speed or companies", false;
        s->kinds.push_back(std::move(w));
    }
    if (!open(t, "forces.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Schism* s = find(t, i);
        Schism::Force w;
        if (!s || !side(t, i, w.side)) return false;
        w.staff = t.at(i, "staff"), w.kind = t.at(i, "kind"), w.name = t.at(i, "name"), w.place = t.at(i, "place"), w.commander = t.at(i, "commander"), w.cell = place(t, i), w.men = t.number(i, "men"), w.volunteers = t.number(i, "volunteers");
        w.guns = int16_t(t.number(i, "guns")), w.tanks = int16_t(t.number(i, "tanks")), w.skill = int16_t(t.number(i, "skill")), w.holds = int16_t(t.number(i, "holds"));
        if (w.cell < 0 && !g.south()) continue;
        if (w.cell < 0 || std::none_of(s->kinds.begin(), s->kinds.end(), [&](auto& k) { return k.side == w.side && k.id == w.kind; }) || std::none_of(s->staffs.begin(), s->staffs.end(), [&](auto& k) { return k.side == w.side && k.id == w.staff; })) return error = t.where(i) + "no such place, kind or staff", false;
        s->forces.push_back(std::move(w));
    }
    if (!open(t, "ships.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) { Schism* s = find(t, i); uint8_t w; if (!s || !side(t, i, w)) return false; s->ships[t.at(i, "ship")] = {w, t.number(i, "days")}; }
    if (!open(t, "wings.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) { Schism* s = find(t, i); uint8_t w; if (!s || !side(t, i, w)) return false; s->wings[t.at(i, "wing")] = {w, t.number(i, "share")}; }
    if (!open(t, "names.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) { Schism* s = find(t, i); uint8_t w; if (!s || !side(t, i, w)) return false; s->names[w].push_back({t.at(i, "kind"), t.at(i, "name")}); }
    if (!open(t, "stream.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Schism* s = find(t, i);
        Schism::Stream w;
        if (!s || !side(t, i, w.side)) return false;
        w.act = t.at(i, "act"), w.giver = t.at(i, "giver"), w.after = t.number(i, "after"), w.months = t.number(i, "months"), w.guns = t.number(i, "guns"), w.aircraft = t.number(i, "aircraft"), w.gold = t.number(i, "gold"), w.unless = t.at(i, "unless");
        for (auto* a : {&w.act, &w.unless}) if (!a->empty() && c.cabinets && c.cabinets.data->row(*a) < 0) return error = t.where(i) + "nobody knows the act " + *a, false;
        s->stream.push_back(std::move(w));
    }
    if (!open(t, "signs.tsv")) return false;
    for (size_t i = 0; i < t.rows.size(); ++i) {
        Schism* s = find(t, i);
        Schism::Sign w;
        if (!s || !calendar::read(t.at(i, "from").c_str(), w.from)) return error = t.where(i) + "which split, from which day?", false;
        w.text = t.at(i, "text"), s->signs.push_back(std::move(w));
    }
    return true;
}
}  // namespace campaign
