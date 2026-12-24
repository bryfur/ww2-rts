#include "cast.hpp"
#include "kin.hpp"
#include "packed.hpp"
#include "looks.hpp"
#include <algorithm>
#include <cstring>
#include <fstream>
#include <map>
#include <sstream>
#include <string>

namespace units {
namespace {
using sim::Branch;
bool has(const std::string& s, const char* part) { return s.find(part) != std::string::npos; }

struct Maker {
    Cast& c;
    uint32_t seed;
    float r(float k) { seed = scramble(seed + 0x9e3779b9u); return (chance(seed) * 2 - 1) * k; }
    int add(Item i) { c.items.push_back(i); return int(c.items.size()) - 1; }
};

}  // namespace

Model vehicleModel(const std::string& name, Nation nation, bool& own) {
    static const struct { const char* part; Model model; } known[] = {     // the first that fits
        {"Panzer IV", Pz4}, {"Panzer III", Pz3}, {"Panzer II", Pz2}, {"Panzer I", Pz1}, {"command", PzCommand}, {"35(t)", Pz35}, {"38(t)", Pz38}, {"half-track", HalfTrack},
        {"TK-3", Tk3}, {"TK", Tks}, {"7TP twin", VickersTwin}, {"7TP", Tp7}, {"Vickers 6-ton twin", VickersTwin}, {"Vickers", Vickers47}, {"wz. 34", Wz34},
        {"T-26", T26}, {"BT-", Bt7}, {"T-28", T28}, {"T-37", T37}, {"T-38", T37}, {"BA-", Ba10}, {"artillery wagon", TrainGuns}, {"assault wagon", TrainAssault}, {"train", TrainGuns}};
    own = true;
    for (auto& k : known) if (has(name, k.part)) return k.model;
    if (name == "armoured car" && nation == German) return Car222;
    own = false;                                                // something of the same side and sort
    if (has(name, "car")) return nation == German ? Car222 : nation == Polish ? Wz34 : Ba10;
    return nation == German ? Pz2 : nation == Polish ? Tp7 : T26;
}

bool weaponModel(const std::string& name, Nation nation, Heavy& out, bool& own) {
    static const struct { const char* part; int nation; Heavy heavy; } known[] = {      // nation -1: any
        {"heavy machine", German, {GermanHmg, 4, 0, true}}, {"heavy machine", Polish, {PolishHmg, 4, 0, true}}, {"heavy machine", Soviet, {SovietHmg, 4, 0, true}},
        {"50 mm mortar", -1, {Mortar50, 2, 0, true}}, {"81 mm mortar", -1, {Mortar, 4, 0, false}},
        {"20 mm anti-aircraft", -1, {Flak20, 5, 1.9f, false}}, {"40 mm anti-aircraft", -1, {Flak40, 7, 3.3f, false}}, {"76 mm anti-aircraft", -1, {Flak76, 7, 3.0f, false}},
        {"37 mm Bofors", -1, {Bofors37, 5, 2.1f, true}}, {"37 mm Pak", -1, {Pak36, 5, 2.1f, true}}, {"45 mm", -1, {At45, 5, 2.1f, true}},
        {"75 mm infantry gun", -1, {InfGun75, 5, 1.6f, true}}, {"150 mm infantry gun", -1, {InfGun150, 7, 2.6f, false}}, {"75 mm mountain", -1, {Mountain75, 7, 1.9f, false}},
        {"75 mm field", German, {German75, 7, 2.5f, false}}, {"75 mm field", -1, {Field75, 7, 2.7f, false}},
        {"76 mm regimental", -1, {Regimental76, 5, 2.0f, true}}, {"76 mm field", -1, {Field76, 7, 3.1f, false}},
        {"105 mm howitzer", -1, {Howitzer105, 7, 3.3f, false}}, {"105 mm gun", -1, {Gun105, 7, 3.8f, false}}, {"100 mm howitzer", -1, {Howitzer100, 7, 2.7f, false}},
        {"122 mm howitzer", -1, {Howitzer122, 7, 2.4f, false}}, {"150 mm howitzer", -1, {Howitzer150, 7, 3.8f, false}}, {"152 mm howitzer", -1, {Howitzer152, 7, 2.9f, false}}, {"155 mm howitzer", -1, {Howitzer155, 7, 3.0f, false}}};
    own = true;
    for (auto& k : known) if (has(name, k.part) && (k.nation < 0 || k.nation == nation)) { out = k.heavy; return true; }
    if (has(name, "rifle") || has(name, "light machine") || has(name, "sub-machine") || has(name, "carbine")) return false;
    own = false;
    if (has(name, "mortar")) { out = {Mortar, 4, 0, false}; return true; }
    if (has(name, "machine gun")) { out = {nation == German ? GermanHmg : nation == Polish ? PolishHmg : SovietHmg, 4, 0, true}; return true; }
    if (has(name, "anti-tank gun") || has(name, "37 mm") || has(name, "47 mm")) { out = {nation == German ? Pak36 : nation == Polish ? Bofors37 : At45, 5, 2.1f, true}; return true; }
    if (has(name, "howitzer") || has(name, "gun") || has(name, "mm")) { out = nation == German ? Heavy{Howitzer105, 7, 3.3f, false} : nation == Polish ? Heavy{Field75, 7, 2.7f, false} : Heavy{Field76, 7, 3.1f, false}; return true; }
    return false;                                               // whatever it is, a man carries it
}

Nation likeness(const std::string& country) {
    for (const char* n : {"Germany", "Slovakia", "Hungary", "Finland", "Austria"}) if (country == n) return German;
    return country == "Soviet Union" ? Soviet : Polish;
}

const char* specialDress(const std::string& name, const std::string& whose) {
    const std::string& country = kin::of(whose);
    static const struct { const char *country, *part, *word; } known[] = {
        {"Italy", "Blackshirt", "blackshirt "}, {"Italy", "Bersaglieri", "bersaglieri "}, {"Italy", "Alpine", "alpine "}, {"France", "Alpine", "alpine "}, {"France", "ortress", "fortress "}, {"France", "Fortified", "fortress "},
        {"France", "African", "african "}, {"France", "Moroccan", "african "}, {"France", "Algerian", "african "}, {"France", "Tunisian", "african "}, {"France", "Senegalese", "african "}, {"France", "pahi", "african "},
        {"Spain", "Moroccan", "moroccan "}, {"Spain", "Regulares", "moroccan "}, {"Spain", "Requet", "requete "}, {"Spain", "Navarr", "requete "}, {"Spain", "Civil Guard", "civil guard "}, {"Spain", "Assault Guard", "assault guard "}};
    for (auto& k : known) if (country == k.country && has(name, k.part)) return k.word;
    return "";
}

Kit kitOf(int type, sim::Side side) {
    const sim::CompanyType& t = sim::types[type];
    Kit k;
    k.name = t.name, k.branch = t.branch, k.men = t.men, k.march = t.march;
    for (int g = 0; g < sim::kGroups; ++g) if (t.group[g].weapon >= 0) k.weapons.push_back({sim::weapons[t.group[g].weapon].name, t.group[g].count, g});
    for (int g = 0; g < sim::kKinds; ++g) if (t.vehicles[g].vehicle >= 0) if (const sim::Vehicle& v = sim::vehicles[t.vehicles[g].vehicle]; true) k.vehicles.push_back({v.like ? v.like : v.name, t.vehicles[g].count, g});
    bool soviet = has(k.name, "Soviet");                        // the battle has only two sides; the third army is known by its things
    for (auto& v : k.vehicles) soviet |= v.name.rfind("T-", 0) == 0 || v.name.rfind("BT-", 0) == 0 || v.name.rfind("BA-", 0) == 0;
    k.nation = soviet ? Soviet : side == sim::Side::Germany ? German : Polish;
    return k;
}

Kit kitOf(const std::string& name, Branch branch, Nation nation, int men, const std::string& weapons, const std::string& vehicles) {
    Kit k;
    k.name = name, k.branch = branch, k.nation = nation, k.men = men;
    k.march = branch == Branch::MotorRifle || branch == Branch::AntiAir ? 350 : branch == Branch::Artillery ? 180 : 75;
    auto parts = [](const std::string& s, std::vector<Kit::Part>& out) {
        for (size_t at = 0; at < s.size();) {
            const size_t end = std::min(s.find(',', at), s.size()), c = s.rfind(':', end - 1);
            if (c != std::string::npos && c > at) out.push_back({s.substr(at, c - at), std::atoi(s.c_str() + c + 1), int(out.size())});
            at = end + 1;
        }
    };
    parts(weapons, k.weapons), parts(vehicles, k.vehicles);
    // What only carries is not what it fights in.
    auto carries = [](const std::string& n) { return has(n, "horse wagon") || has(n, "lorry") || has(n, "staff car") || has(n, "ambulance") || has(n, "field kitchen") || n == "motorcycle" || n == "motorcycles" || n == "horse wagons"; };
    for (auto& v : k.vehicles) if (carries(v.name)) k.train.push_back(v);
    std::erase_if(k.vehicles, [&](const Kit::Part& v) { return carries(v.name); });
    for (size_t i = 0; i < k.vehicles.size(); ++i) k.vehicles[i].group = int(i);
    int lorries = 0;
    for (auto& v : k.train) if (has(v.name, "lorry") || has(v.name, "car") || has(v.name, "ambulance")) lorries += v.count;
    if (!k.train.empty() && k.vehicles.empty()) k.march = lorries * 14 > men / 2 ? 350 : 75;      // enough of them to sit in
    return k;
}
bool Cast::serves(const Item& it, int g, const char* weapon) const {
    if (arms.empty()) return it.group == g;
    auto sort = [](const std::string& n) {                      // what it is used like
        return has(n, "anti-air") ? 6 : has(n, "mortar") ? 1 : has(n, "machine") ? 2 : has(n, "anti-tank") || has(n, "37 mm") || has(n, "45 mm") || has(n, "47 mm") ? 3 : has(n, "howitzer") || has(n, "gun") || has(n, "mm") ? 4 : 5;
    };
    return it.group >= 0 && size_t(it.group) < arms.size() && sort(arms[size_t(it.group)]) == sort(weapon);
}

// Those on the roads who do not fight. Sober and as it was: families with what they could carry and drive, of every age, mixed by
// chance and nobody singled out; prisoners in fours, tired, with a few men beside them. How they are mixed is ours.
static void onFoot(Cast& c, Maker& k, const std::string& service, const std::string& country, int day, bool cold, int men, Model body, const std::vector<Kit::Part>& train) {
    auto act = [](const char* n) { return actOf(n); };
    auto one = [&](const char* who, float x, float y, const char* walks, const char* waits, const char* hides) {
        Item n{Item::Rifleman, body, body};
        n.look = who ? lookOf((cold ? "winter " : "") + std::string(who), country, day) : uint16_t(0), n.walks = act(walks), n.waits = act(waits), n.hides = act(hides);
        for (Spot& p : n.at) p = {x, y};
        n.index = int16_t(c.items.size() / 8);
        return k.add(n);
    };
    auto luck = [&] { return k.r(0.5f) + 0.5f; };
    c.travel = Travel::Foot, c.room = 25;
    if (c.escort) {                                             // three on either side, at the edge of the road; the prisoners' middle is 22 m ahead
        c.column = 20;
        for (int i = 0; i < men; ++i) one(nullptr, 22 + (float(i / 2) - float((men - 1) / 2) / 2) * 15 + k.r(2), (i % 2 ? 1.0f : -1.0f) * 2.9f, "SentryWalk", "Sentry", "Hug");
        return;
    }
    if (service != "refugees") {
        const bool hurt = service == "wounded";
        const int files = hurt ? 2 : 4;
        const float step = hurt ? 2.6f : 1.55f;
        c.column = float((men + files - 1) / files) * step;
        for (int i = 0; i < men; ++i) {
            const float x = c.column / 2 - float(i / files) * step + k.r(hurt ? 0.6f : 0.25f), y = (float(i % files) - float(files - 1) / 2) * (hurt ? 1.3f : 0.95f) + k.r(0.12f);
            one(nullptr, x, y, hurt && luck() < 0.6f ? "Limp" : "MarchTired", luck() < 0.5f ? "SitDown" : "StandEasy", "Hug");
        }
        return;
    }
    c.column = 100;
    int carts = 0;
    for (auto& v : train) carts += v.count;
    const float gap = c.column / float(std::max(1, carts));
    // With a cart goes a family: somebody drives, the old and the small sit on what they took along, the others walk behind.
    for (int i = 0; i < carts && men > 0; ++i) {
        const float x = c.column / 2 - (float(i) + 0.35f) * gap + k.r(1);
        Item v{Item::Transport, Wagon, Wagon};
        v.look = lookOf("cart of a family", country, day), v.index = int16_t(i);
        for (Spot& p : v.at) p = {x, 0.1f};
        const int cart = k.add(v);
        for (int q = 0; q < 2; ++q) {
            Item e{Item::Team, HorseDraught, HorseDraught};
            e.host = int16_t(cart), e.hosted = 7, e.index = int16_t(q);
            for (Spot& p : e.at) p = {3.0f, q ? -0.55f : 0.55f};
            k.add(e);
        }
        auto on = [&](const char* who, int place, const char* sits) {
            const int n = one(who, 1.15f, 0, sits, sits, sits);
            Item& it = c.items[size_t(n)];
            it.host = int16_t(cart), it.hosted = 7, it.seat = Drive, it.place = int8_t(place), it.role = Item::Holder, it.index = -1, --men;
        };
        on(luck() < 0.7f ? "fleeing man" : "fleeing old man", 0, "Drive");
        if (men > 0 && luck() < 0.8f) on(luck() < 0.6f ? "fleeing old woman" : "fleeing woman", 1, "SitSeat");
        if (men > 0 && luck() < 0.55f) on(luck() < 0.5f ? "fleeing boy" : "fleeing girl", 2, "SitSeat");
        if (men > 0 && luck() < 0.35f) on("fleeing woman", 3, "SitWait.1");
        if (men > 0 && luck() < 0.2f) on(luck() < 0.5f ? "fleeing old man" : "fleeing girl", 4, "SitSeat");
    }
    for (int i = 0; men > 0; ++i) {
        const float x = c.column / 2 - (float(i % std::max(1, carts)) + 0.35f) * gap - 4.2f - 1.7f * float(i / std::max(1, carts)) + k.r(0.8f), y = k.r(0.9f), what = luck();
        const bool woman = luck() < 0.55f;
        const char* who = woman ? "fleeing woman" : "fleeing man";
        if (what < 0.24f && men > 1) {                          // the child has its right hand in somebody's left
            const int by = one(who, x, y, "Walk", "LookSky", "Shield"), child = one(luck() < 0.5f ? "fleeing boy" : "fleeing girl", -0.05f, 0.46f, "ChildLed", "StandEasy", "Huddle");
            c.items[size_t(child)].host = int16_t(by), c.items[size_t(child)].hosted = 7, men -= 2;
        } else if (what < 0.50f) one(who, x, y, "CarryBundle", "SitDown", "Huddle"), --men;
        else if (what < 0.62f && woman) one(who, x, y, "CarryChild", "CarryChild", "Shield"), --men;
        else if (what < 0.72f) one(who, x, y, "PushCart", "PushCart", "PushCart"), --men;
        else if (what < 0.79f && !woman) one(who, x, y, "PullCart", "PullCart", "PullCart"), --men;
        else if (what < 0.86f) {                                // his bicycle beside him, laden
            const int n = one(who, x, y, "PushBike", "StandEasy", "Huddle");
            Item b{Item::Transport, Bicycle, Bicycle};
            b.host = int16_t(n), b.hosted = 7;
            for (Spot& p : b.at) p = {0.10f, -0.42f};
            k.add(b), --men;
        } else one(luck() < 0.5f ? "fleeing old man" : "fleeing old woman", x, y, "OldWalk", "OldStand", "Huddle"), --men;
    }
}

// Those who work behind the front, each at something. Small groups in a ring of some ten metres; what stands about is Game::things.
static void atWork(Cast& c, Maker& k, const std::string& service, const std::string& country, int day, int men, Model body, Model armed) {
    constexpr float kPi = 3.14159265f;
    const uint16_t hand = service == "airfield" ? lookOf("groundman", country, day) : service == "railhead" ? lookOf("railwayman", country, day) : uint16_t(0), nurse = lookOf("nurse", country, day);
    c.travel = Travel::Foot, c.room = 18, c.column = 20;
    auto put = [&](Model m, uint16_t look, float x, float y, float faces, const char* does) {
        if (men <= 0) return;
        Item n{Item::Rifleman, m, m};
        n.look = look, n.waits = actOf(does), n.walks = actOf("Walk"), n.hides = actOf("Hug"), n.faces = faces, n.index = int16_t(c.items.size() / 8);
        for (Spot& p : n.at) p = {x, y};
        k.add(n), --men;
    };
    int spot = 0;
    auto next = [&](float& x, float& y) {                       // round the middle, two or three metres and more from the last
        const float a = float(spot) * 2.39996f + k.r(0.2f), r = 2.2f + 2.6f * std::sqrt(float(spot));
        ++spot, x = std::cos(a) * r, y = std::sin(a) * r;
    };
    auto pair = [&](Model m, uint16_t look) {                   // two who talk
        float x, y;
        next(x, y);
        const float a = k.r(kPi), cx = std::cos(a) * 0.55f, cy = std::sin(a) * 0.55f;
        put(m, look, x + cx, y + cy, a + kPi, "Talk"), put(m, look, x - cx, y - cy, a, k.r(1) < 0 ? "Talk" : "StandEasy");
    };
    auto one = [&](Model m, uint16_t look, const char* does) { float x, y; next(x, y), put(m, look, x, y, k.r(kPi), does); };
    if (service == "hospital") {                                // the lightly wounded wait before the tents, some are seen to
        const uint16_t hurt = lookOf("wounded man", country, day);
        for (int i = 0; i < 3; ++i) {
            const float x = float(i) * 2.6f - 2.6f, y = -3;
            put(body, hurt, x, y, kPi / 2, "Wounded");
            // Bandage belongs to Wounded: 0.75 m to his left, facing him.
            put(body, i == 1 || !nurse ? lookOf("medic", country, day) : nurse, x - 0.80f, y - 0.25f, 0, "Bandage");
        }
        pair(body, nurse), pair(body, hurt);
        for (int i = 0; men > 0; ++i) one(body, i % 5 == 4 ? nurse : hurt, i % 5 == 4 ? "StandEasy" : i % 3 ? "SitDown" : "Queue");
        return;
    }
    if (service == "staff") {
        const uint16_t staff = lookOf("staff officer", country, day), officer = staff ? staff : lookOf("officer", country, day), wire = lookOf("signaller", country, day);
        for (int i = 0; i < 4; ++i) put(armed, 0, i / 2 ? 13.0f : -13.0f, i % 2 ? 9.0f : -9.0f, i / 2 ? 0 : kPi, "Sentry");
        pair(body, officer), one(body, officer, "Observe"), pair(body, officer);
        for (int i = 0; men > 0; ++i) if (i % 3 == 0) pair(body, 0); else one(body, i % 3 == 1 ? officer : wire, i % 3 == 1 ? "MapRead" : i % 6 == 2 ? "Phone" : "StandEasy");
        return;
    }
    if (service == "office") {                                  // a staff in a house: two at the door, and by day a few who come and go. The origin is a step before the door
        const uint16_t staff = lookOf("staff officer", country, day), officer = staff ? staff : lookOf("officer", country, day), driver = lookOf("driver in uniform", country, day);
        put(armed, 0, 0, 1.7f, 0, "Sentry"), put(armed, 0, 0, -1.7f, 0, "Sentry");
        if (men > 0) put(body, driver, 2.2f, -6.8f, kPi / 2, "StandEasy");           // the rider beside his motorcycle
        if (men > 0) put(body, driver, 3.0f, 7.0f, -kPi / 2, "StandEasy");           // and the general's driver
        if (men > 1) put(body, officer, 5.0f, -1.6f, kPi / 2, "Talk"), put(body, officer, 5.0f, -0.5f, -kPi / 2, "StandEasy");
        if (men > 0) put(body, officer, 2.6f, 2.8f, 0, "MapRead");
        if (men > 1) put(body, officer, 9.5f, 3.0f, kPi / 2, "Talk"), put(body, lookOf("signaller", country, day), 9.5f, 4.1f, -kPi / 2, "StandEasy");
        return;
    }
    if (service == "gate") {                                    // two at the posts, one who walks up and down in thought, the sergeant of the guard with whoever wants in
        put(armed, 0, 5.5f, 4.2f, 0, "Sentry"), put(armed, 0, 5.5f, -4.2f, 0, "Sentry");
        put(body, lookOf("leader", country, day), 1.5f, -6.5f, kPi / 2, "Talk"), put(body, 0, 1.5f, -5.4f, -kPi / 2, "StandEasy"), put(armed, 0, -3, 5, kPi, "Sentry");
        return;
    }
    if (service == "drill") {                                   // three ranks of ten, an arm's length apart, and the corporal before them
        c.room = 10;
        for (int i = 0; i < 30; ++i) put(armed, 0, -1.6f * float(i / 10), (float(i % 10) - 4.5f) * 0.85f, 0, "");
        put(armed, lookOf("leader", country, day), 4.2f, 0, kPi, "Talk");
        return;
    }
    if (service == "stables") {                                 // each with his horse at the rail before the stable
        for (int i = 0; men > 1; ++i) {
            const float x = 2 + float(i / 7) * 6, y = (float(i % 7) - 3) * 3.4f;       // the rail runs across at 0
            Item h{Item::Transport, Horse, Horse};
            for (Spot& p : h.at) p = {x, y};
            h.faces = kPi, k.add(h), put(body, 0, x + 0.2f, y - 0.85f, kPi / 2, "Groom");
        }
        return;
    }
    if (service == "garage") {
        for (int i = 0; men > 2; ++i) put(body, 0, float(i % 2) * 2.2f - 1, (float(i / 2) - 1.5f) * 7.0f, 0, i % 2 ? "Mend" : "LoadLow");
        pair(body, 0);
        return;
    }
    if (service == "range") {                                   // twelve lie on the line, two stand behind them
        for (int i = 0; i < 12; ++i) put(armed, 0, 0, (float(i) - 5.5f) * 2.0f, kPi, "LieDown");
        put(body, lookOf("leader", country, day), 3, -3, kPi, "Observe"), put(body, lookOf("officer", country, day), 4, 3, kPi, "StandEasy");
        return;
    }
    if (service == "dump") for (int i = 0; i < 2; ++i) put(armed, 0, i ? 14.0f : -14.0f, 0, i ? 0 : kPi, "Sentry");
    for (int i = 0; men > 0; ++i) switch (i % 6) {
        case 0: pair(body, hand); break;
        case 1: case 3: one(body, hand, "LoadLow"); break;
        case 2: one(body, hand, service == "airfield" ? "CleanRifle" : "LoadUp"); break;
        case 4: one(body, hand, "StandEasy"); break;
        default: one(body, hand, service == "airfield" ? "LoadUp" : "SitDown");
    }
}

// What the enum's few soldiers wear in other armies, other years, other trades: data/units/looks.tsv, "Dress". Without a line there,
// or a model in the file, they stay as they are.
static void dressUp(Cast& c, const Kit& t, const std::string& country) {
    const bool own = country == "Germany" || country == "Poland" || country == "Soviet Union", engineers = has(t.name, "ngineer") || has(t.name, "ioneer"), signals = has(t.name, "ignal");
    std::map<std::string, uint16_t> known;
    auto wears = [&](const std::string& what) {
        auto [it, fresh] = known.try_emplace(what);
        if (fresh) it->second = lookOf(t.special + what, country, t.day);
        return it->second;
    };
    for (Item& it : c.items) {
        if (it.role == Item::Mount && horse(it.model) && !own) it.look = wears("riding horse");
        if (it.look || !man(it.model)) continue;
        const int kind = int(it.model) % 3;                     // GermanRifle, GermanLmg, GermanBare and so on
        static_assert(GermanRifle % 3 == 0 && PolishBare % 3 == 2 && SovietRiderLmg % 3 == 1);
        const bool rider = (it.model >= UhlanRifle && it.model <= UhlanBare) || it.model >= SovietRiderRifle;
        if (own && (rider || it.model != it.marching)) continue;
        uint16_t l = 0;
        if (t.service == "wounded") l = wears("wounded man");
        else if (it.seat == Drive && it.role == Item::Holder) l = wears("driver in uniform");
        else if (engineers) l = wears(kind == 2 ? "bare engineer" : "armed engineer");
        else if (signals && kind == 2) l = wears("signaller");
        else if (t.service == "medical" && kind == 2) l = wears("medic");
        if (!l && t.winter && kind == 0) l = wears("winter rifleman");
        if (!l) l = wears(std::string(rider ? "riding " : "") + (it.model != it.marching ? "rifleman" : kind == 0 ? "rifleman" : kind == 1 ? "light gunner" : "unarmed soldier"));
        it.look = l;
    }
}

static Cast put(const Kit& t, uint32_t seed);
Cast make(const Kit& t, uint32_t seed) {
    Cast c = put(t, seed);
    c.country = !t.country.empty() ? t.country : t.nation == German ? "Germany" : t.nation == Polish ? "Poland" : "Soviet Union";
    dressUp(c, t, c.country);
    const bool own = c.country == "Germany" || c.country == "Poland" || c.country == "Soviet Union";
    c.plain = lookOf("unarmed soldier", c.country, t.day), c.crew = lookOf("tank crew", c.country, t.day);
    if (!c.crew && !own) c.crew = c.plain;                      // better one of his own in the wrong coat than a stranger
    return c;
}
// Where carts cannot go everything is on mules, each led by a man: mountain troops of every country but Germany, whose mountain guns have teams here.
// Italy's other companies on foot have some for their ammunition. How many there are is ours, about a third of the horses in
// data/oob/company_types.tsv; that a mountain gun makes seven loads is generally known.
struct Mules { int stores = 0; bool guns = false, alone = false; };          // alone: no carts besides, but the kitchen of those who are not in the mountains
static Mules mulesOf(const Kit& t, const std::string& country) {
    if (t.march >= 230 || !t.train.empty() || !t.vehicles.empty() || country == "Germany") return {};
    const bool high = has(t.name, "mountain") || has(t.name, "Alpine") || t.special == "alpine ";
    if (high) {
        for (auto& w : t.weapons) if (has(w.name, "mountain gun")) return {8, true, true};
        for (auto& w : t.weapons) if (!has(w.name, "mortar") && !has(w.name, "rifle") && !has(w.name, "machine")) return {};       // mountain howitzers and the like go behind teams
        return {t.branch == Branch::Rifle || t.branch == Branch::MachineGun ? 20 : 10, false, true};
    }
    if (country != "Italy" || t.men < 45 || has(t.name, "bicycle")) return {};
    return {t.branch == Branch::Rifle ? 4 : t.branch == Branch::MachineGun ? 10 : 0, false, false};
}
// How armoured trains are made up: data/units/trains.tsv. The first line whose name is in the train's, whose nation is his and all of whose wagons
// there are models of; empty if there is none, and then it is the one built here.
struct Coach { Model like; uint16_t look; bool turned; float length; };
// "Śmiały" and "Smialy" are one train: the opening battle writes names without marks.
static std::string unmarked(std::string s) {
    static const char* const pairs[][2] = {{"ą", "a"}, {"ć", "c"}, {"ę", "e"}, {"ł", "l"}, {"ń", "n"}, {"ó", "o"}, {"ś", "s"}, {"ź", "z"}, {"ż", "z"}, {"Ć", "C"}, {"Ł", "L"}, {"Ó", "O"}, {"Ś", "S"}, {"Ź", "Z"}, {"Ż", "Z"}};
    for (auto& p : pairs) for (size_t at; (at = s.find(p[0])) != std::string::npos;) s.replace(at, 2, p[1]);
    return s;
}
static std::vector<Coach> coachesOf(const std::string& train, const std::string& country) {
    struct Line { std::string name, nation, wagons; };
    static const std::vector<Line> lines = [] {
        std::vector<Line> all;
        std::ifstream in("data/units/trains.tsv");
        bool head = true;
        for (std::string l; std::getline(in, l);) {
            if (l.empty() || l[0] == '#') continue;
            if (head) { head = false; continue; }
            std::istringstream cells(l);
            Line one;
            if (std::getline(cells, one.name, '\t') && std::getline(cells, one.nation, '\t') && std::getline(cells, one.wagons, '\t')) all.push_back(one);
        }
        return all;
    }();
    for (auto& l : lines) {
        if (l.nation != country || unmarked(train).find(unmarked(l.name)) == std::string::npos) continue;
        std::vector<Coach> out;
        std::istringstream wagons(l.wagons);
        bool all = true;
        for (std::string n; wagons >> n;) {
            const bool turned = n[0] == '-';
            if (turned) n.erase(0, 1);
            Coach c{has(n, "Guns") ? TrainGuns : has(n, "Engine") ? TrainEngine : has(n, "Assault") || has(n, "Men") ? TrainAssault : TrainFlat, 0, turned, 0};
            all &= wagonNamed && wagonNamed(n, c.look, c.length), c.length += 0.1f, out.push_back(c);
        }
        if (all && !out.empty()) return out;
    }
    return {};
}
static Cast put(const Kit& t, uint32_t seed) {
    Cast c;
    c.men = t.men;
    c.service = !t.train.empty() && t.vehicles.empty() && std::all_of(t.weapons.begin(), t.weapons.end(), [](auto& w) { return has(w.name, "rifle"); });
    c.unarmed = t.service == "wounded" || t.service == "prisoners" || t.service == "refugees", c.escort = t.service == "guards", c.works = t.service == "airfield" || t.service == "hospital" || t.service == "dump" || t.service == "gate" || t.service == "office" || t.service == "drill" || t.service == "stables" || t.service == "garage" || t.service == "range" || t.service == "railhead" || (t.service == "staff" && t.vehicles.empty() && t.train.empty());
    for (const char* in : {"gate", "office", "drill", "stables", "garage", "range"}) c.housed |= t.service == in;
    c.nameless = c.escort || c.works || (c.unarmed && t.service != "wounded");
    Maker k{c, seed};
    c.nation = t.nation;
    const std::string country = !t.country.empty() ? t.country : t.nation == German ? "Germany" : t.nation == Polish ? "Poland" : "Soviet Union";
    auto look = [&](const std::string& name) { return lookOf(name, country, t.day); };
    const bool german = t.nation == German, armour = !t.vehicles.empty();
    const bool rides = !armour && (t.branch == Branch::Cavalry || has(t.name, "cavalry") || has(t.name, "uhlan") || has(t.name, "sabre") || has(t.name, "horse artillery") || has(t.name, "mounted"));
    const Model rifle = german ? GermanRifle : t.nation == Polish ? (rides ? UhlanRifle : PolishRifle) : rides ? SovietRiderRifle : SovietRifle, bare = Model(rifle + 2), carries = c.unarmed ? bare : rifle, lmgun = c.unarmed ? bare : Model(rifle + 1);
    const std::string army = t.nation == German ? "Germany" : t.nation == Polish ? "Poland" : "Soviet Union";       // whose cloth they wear
    const bool others = country != army && lookOf("rifleman", country, t.day);       // an army with a dress of its own, but not one of the three
    const std::string& cloth = others ? country : army;
    const uint16_t rests = c.unarmed ? uint16_t(0) : lookOf("man at rest", cloth, t.day);
    if (c.works) {
        atWork(c, k, t.service, country, t.day, t.men, bare, rifle);
        return c;
    }
    if (c.unarmed || c.escort) {
        onFoot(c, k, t.service, country, t.day, t.winter, t.men, c.escort ? rifle : bare, t.train);
        return c;
    }
    if (t.branch == Branch::Train) {
        c.travel = Travel::Rail, c.room = 40;
        // Guns at both ends, the engine in the middle, flat wagons in front and behind. The engine and flats count for nothing.
        std::vector<Coach> wagons = coachesOf(t.special, country);
        if (wagons.empty()) wagons = {{TrainFlat, 0, false, 8.8f}, {TrainGuns, 0, false, 10.8f}, {TrainAssault, 0, false, 9.6f}, {TrainEngine, 0, false, 10.4f}, {TrainAssault, 0, false, 9.6f}, {TrainGuns, 0, false, 10.8f}, {TrainFlat, 0, false, 8.8f}};
        // What the battle can lose must be there: a wagon that trains.tsv does not have goes behind the engine, turned, of the same model.
        for (size_t kind = 0; kind < 2 && kind < t.vehicles.size(); ++kind) {
            const Model like = kind ? TrainAssault : TrainGuns;
            const auto first = std::find_if(wagons.begin(), wagons.end(), [&](const Coach& w) { return w.like == like; });
            if (first == wagons.end()) continue;
            Coach more = *first;
            more.turned = true;
            for (auto n = std::count_if(wagons.begin(), wagons.end(), [&](const Coach& w) { return w.like == like; }); n < t.vehicles[kind].count; ++n) {
                const auto engine = std::find_if(wagons.begin(), wagons.end(), [](const Coach& w) { return w.like == TrainEngine; });
                wagons.insert(engine == wagons.end() ? wagons.end() : engine + 1, more);
            }
        }
        float s = 0;
        for (auto& w : wagons) s += w.length / 2;
        int wagon[2] = {};                                      // artillery wagons, assault wagons
        for (auto& w : wagons) {
            // As many of each kind count as the battle knows; one more is there to be looked at.
            const int kind = w.like == TrainAssault && t.vehicles.size() > 1;
            const bool counts = (w.like == TrainGuns || w.like == TrainAssault) && (t.vehicles.empty() || wagon[kind] < t.vehicles[size_t(kind)].count);
            s -= w.length / 2;
            Item it{counts ? Item::Fighting : Item::Transport, w.like, w.like};
            it.look = w.look, it.turned = w.turned;
            it.group = int8_t(counts ? kind : -1), it.index = int16_t(counts ? wagon[kind]++ : 0);
            for (Spot& p : it.at) p = {s, 0};
            k.add(it), s -= w.length / 2;
        }
        return c;
    }
    if (armour) {
        c.travel = Travel::Own;
        struct One { Model m; int kind, index; uint16_t look; };
        std::vector<One> v, rear;
        std::vector<int> left;
        int total = 0;
        for (auto& p : t.vehicles) left.push_back(p.count), total += p.count;
        for (bool more = true; more;) {
            more = false;
            for (size_t i = 0; i < t.vehicles.size(); ++i) if (left[i] > 0) {
                bool own;
                const Model m = vehicleModel(t.vehicles[i].name, t.nation, own);
                ((m == Pz4 || m == PzCommand) ? rear : v).push_back({m, t.vehicles[i].group, t.vehicles[i].count - left[i]--, look(t.vehicles[i].name)}), more = true;
            }
        }
        v.insert(v.end(), rear.begin(), rear.end());
        const int row = total > 14 ? 8 : total > 9 ? 7 : 5;
        for (int i = 0; i < total; ++i) {
            const int r = i / row, q = i % row, n = std::min(row, total - r * row);
            const float u = (float(q) - float(n - 1) / 2 + (r % 2 ? 0.3f : 0)) * 33;
            Item it{Item::Fighting, v[size_t(i)].m, v[size_t(i)].m};
            it.group = int8_t(v[size_t(i)].kind), it.index = int16_t(v[size_t(i)].index), it.look = v[size_t(i)].look;
            it.at[Line] = {40 - float(r) * 48 - std::fabs(u) * 0.16f + k.r(7), u + k.r(6)};
            it.at[Rest] = {14 - float(r) * 15 + k.r(1.2f), (float(q) - float(n - 1) / 2) * 11 + k.r(0.8f)};
            it.at[Column] = {float(total) * 8.5f - float(i) * 17, k.r(0.6f)};
            k.add(it);
        }
        c.column = float(total) * 17;
        return c;
    }

    c.travel = has(t.name, "motorcycle") ? Travel::Cycle : has(t.name, "bicycle") ? Travel::Bicycle : t.branch == Branch::Cavalry || (t.march >= 130 && t.march < 230) ? Travel::Horse : t.march >= 230 ? Travel::Truck : Travel::Foot;
    Mules mules = rides ? Mules{} : mulesOf(t, country);
    if (mules.stores) c.travel = Travel::Foot;                  // nobody rides beside a mule
    const bool horses = c.travel == Travel::Horse, trucks = c.travel == Travel::Truck, cycles = c.travel == Travel::Cycle, bikes = c.travel == Travel::Bicycle, guns = t.branch == Branch::Artillery || t.branch == Branch::AntiTank || t.branch == Branch::AntiAir;
    int men = t.men;

    // Transport first, since others keep to it.
    std::vector<int> carriers;
    int towing = 0;                                             // the first trucks pull the guns
    for (auto& w : t.weapons) { Heavy h; bool own; if (weaponModel(w.name, t.nation, h, own) && h.reach > 0) towing += w.count; }
    if (trucks || cycles) {
        int given = 0;
        std::vector<const std::string*> called;                 // each by its name in the lists
        for (auto& v : t.train) if (!has(v.name, "motorcycle") && !has(v.name, "kitchen") && !has(v.name, "wagon")) given += v.count, called.insert(called.end(), size_t(std::max(0, v.count)), &v.name);
        // Three men ride on each motorcycle here, so only one with a sidecar will do.
        const uint16_t cycle = look("motorcycle"), sidecar = lookName(cycle).find(' ') == std::string::npos ? cycle : uint16_t(0);
        const int n = trucks && given ? given : trucks ? std::max(2, (men + 12) / 14) : (men + 2) / 3, row = trucks ? 7 : 15;
        for (int i = 0; i < n; ++i) {
            const Model lorry = german ? (guns && i < towing ? HalfTrack : GermanTruck) : t.nation == Polish ? PolishTruck : SovietTruck;
            Item it{Item::Transport, trucks ? lorry : Motorcycle, trucks ? lorry : Motorcycle};
            it.index = int16_t(i), it.look = !trucks ? sidecar : look(guns && i < towing ? "gun tractor" : size_t(i) < called.size() ? *called[size_t(i)] : "lorry");
            const float gap = trucks ? 14.0f : 4.5f;
            it.at[Line] = {(guns ? -170.0f : -215.0f) - float(i / row) * gap * 1.1f + k.r(2), (float(i % row) - float(row - 1) / 2) * gap + k.r(1.5f)};
            it.at[Rest] = {-32 - float(i / row) * gap * (trucks ? 0.8f : 1), (float(i % row) - float(row - 1) / 2) * (trucks ? 7.0f : 3.4f) + k.r(0.4f)};
            const float gapc = guns ? 26.0f : 19.0f;
            it.at[Column] = trucks ? Spot{float(n) * gapc / 2 - float(i) * gapc, k.r(0.5f)} : Spot{float(n) * 2.6f - float(i / 2) * 10.4f + (i % 2 ? -4 : 0), i % 2 ? 1.7f : -1.1f};
            c.column = trucks ? float(n) * gapc : float(n) * 5.2f;
            carriers.push_back(k.add(it));
        }
    }

    // Heavy weapons and their crews.
    int heavies = 0, placed = 0;
    Heavy h{};
    bool own;
    for (auto& w : t.weapons) if (weaponModel(w.name, t.nation, h, own)) heavies += w.count;
    const float spanGuns = guns && heavies <= 4 && t.branch == Branch::Artillery ? 105.0f : heavies <= 2 ? 90.0f : 225.0f;
    float tail = 0;                                             // how far down the column the guns reach
    std::vector<int> riders;                                    // items that find a horse of their own
    for (auto& w : t.weapons) {
        if (!weaponModel(w.name, t.nation, h, own)) continue;
        const Model m = h.model, tow = gun(m) ? Model(m + 1) : m;
        const int crew = h.crew, g = w.group;
        const float reach = h.reach;
        for (int i = 0; i < w.count && men > 0; ++i, ++placed) {
            const float u = heavies > 1 ? (float(placed) / float(heavies - 1) - 0.5f) * spanGuns : 0;
            Item it{Item::Weapon, m, tow};
            it.group = int8_t(g), it.index = int16_t(i), it.direct = h.direct, it.look = look(w.name);
            it.at[Line] = {(m == Mortar ? -85.0f : t.branch == Branch::Artillery ? 8.0f : placed % 2 ? -22.0f : 6.0f) + k.r(5), u + k.r(4)};
            if (m == Mortar) it.at[Line].y *= 0.4f;
            it.at[Rest] = guns ? it.at[Line] : Spot{16 + k.r(1), (float(placed) - float(heavies - 1) / 2) * 4.5f};
            if (reach == 0) it.inside = true;                   // on a truck, a pack horse or a shoulder
            int limber = -1;
            if (reach > 0 && trucks) it.host = int16_t(carriers[size_t(i) % carriers.size()]), it.hosted = 1 << Column, it.at[Column] = {-2.95f - reach, 0};
            if (mules.guns && reach > 0) it.packed = true;
            if (reach > 0 && !trucks && !it.packed) {               // six horses to a gun, whoever else walks
                Item l{Item::Transport, Limber, Limber};
                l.look = look("limber");
                l.at[Line] = {-145 + k.r(4), u * 0.7f + k.r(3)}, l.at[Rest] = {-34, u * 0.5f};
                l.at[Column] = {-tail - 8, 0}, tail += 20;
                limber = k.add(l);
                for (int h = 0; h < 6; ++h) {
                    Item e{Item::Team, HorseDraught, HorseDraught};
                    e.host = int16_t(limber), e.hosted = 7, e.index = int16_t(h), e.look = h > 1 ? lookOf(h % 2 ? "horse in front" : "near horse in front", "", t.day) : h ? uint16_t(0) : lookOf("near horse at the pole", "", t.day);
                    for (Spot& p : e.at) p = {2.3f + float(h / 2) * 2.7f, h % 2 ? -0.55f : 0.55f};
                    k.add(e);
                }
                it.host = int16_t(limber), it.hosted = 1 << Column, it.at[Column] = {-0.7f - reach, 0};
            }
            const int piece = k.add(it);
            static const Spot big[7] = {{-0.75f, 0.55f}, {-0.95f, -0.6f}, {-1.9f, -0.35f}, {-2.6f, 0.9f}, {-3.4f, -1.1f}, {-4.4f, 0.4f}, {-3.0f, 2.8f}};
            static const Spot small[5] = {{-0.75f, 0.25f}, {-0.7f, -0.42f}, {-1.55f, -0.5f}, {-1.9f, 0.8f}, {-2.8f, -1.4f}};
            static const Spot low[4] = {{-0.72f, 0.05f}, {-0.35f, 0.62f}, {-1.4f, -0.45f}, {-2.4f, 0.9f}};
            for (int q = 0; q < crew && men > 0; ++q, --men) {
                Item n{Item::Crew, bare, bare};
                n.host = int16_t(piece), n.hosted = 1 << Line | 1 << Rest, n.index = int16_t(q), n.group = int8_t(g);
                n.at[Line] = n.at[Rest] = crew == 7 ? big[q] : crew == 5 ? small[q] : low[q];
                if (limber >= 0 && q < 3) n.at[Column] = {-1000, float(q)}, n.seat = Ride;       // drives the team; see below
                else if (limber >= 0 && q < 6) n.at[Column] = {-1000, float(q)}, n.seat = Drive, n.place = int8_t(q - 3), n.walks = actOf("SitSeat");     // on the limber
                k.add(n);
            }
        }
    }

    // The rest of the men: squads of riflemen, a few leaders, and those who stay with the horses and trucks.
    int arms = 0, light = 0, pierce = 0;
    for (auto& w : t.weapons) { if (has(w.name, "rifles") && !arms) arms = w.count; if (has(w.name, "light machine")) light = w.count; if (has(w.name, "anti-tank rifle")) pierce = w.count; }
    int kitchens = 1, carts = trucks || cycles || bikes || men < 45 ? 0 : t.men > 120 ? 3 : 2;         // the last ones are kitchens
    if (!t.train.empty() && !trucks) {
        kitchens = carts = 0;
        for (auto& v : t.train) if (has(v.name, "kitchen")) kitchens += v.count, carts += v.count; else if (has(v.name, "wagon")) carts += v.count;
        carts = std::min(carts, std::max(0, men - 8)), kitchens = std::min(kitchens, carts);
    }
    if (mules.stores && t.train.empty()) carts = mules.alone ? 0 : std::min(carts, 1);
    int behind = horses ? men / 4 : trucks || cycles ? men / 12 : 0;
    std::vector<int> wagons;
    for (int i = 0; i < carts; ++i, --men) {                    // two horses and a driver each
        const Model m = i >= carts - kitchens ? Kitchen : Wagon;
        Item v{Item::Transport, m, m};
        v.look = look(m == Kitchen ? "field kitchen" : "horse wagon");
        const int wide = std::min(carts, 8);
        v.at[Line] = {-250 - float(i / wide) * 14 + k.r(5), (float(i % wide) - float(wide - 1) / 2) * 16 + k.r(3)}, v.at[Rest] = {-46 - float(i / wide) * 9 + k.r(1), (float(i % wide) - float(wide - 1) / 2) * 9};
        v.index = int16_t(i);
        const int wagon = k.add(v);
        wagons.push_back(wagon);
        for (int q = 0; q < 2; ++q) {
            Item e{Item::Team, HorseDraught, HorseDraught};
            e.host = int16_t(wagon), e.hosted = 7, e.index = int16_t(q);
            for (Spot& p : e.at) p = {3.0f, q ? -0.55f : 0.55f};
            k.add(e);
        }
        Item d{Item::Holder, bare, bare};
        d.host = int16_t(wagon), d.hosted = 7, d.seat = Drive, d.at[Line] = d.at[Rest] = {1.2f, 1.7f}, d.at[Column] = {1.15f, 0}, d.index = int16_t(-1);
        k.add(d);
    }
    // Mules, each with the man who leads it; he keeps it by the halter wherever they are.
    struct Load { const char* look; int gun; };                 // gun: it lies on this one when it is taken apart
    std::vector<Load> loads;
    std::vector<int> led;                                       // the men who lead them, in the order of the column
    static const uint16_t leads = actOf("LeadHorse");
    static const char* const stores[] = {"mule with ammunition", "mule with sacks", "mule with ammunition", "mule with hay"};
    for (size_t i = 0; mules.guns && i < c.items.size(); ++i) if (c.items[i].packed)
        for (const char* what : {"mule with a gun barrel", "mule with gun wheels", "mule with ammunition", "mule with ammunition", "mule with ammunition", "mule with ammunition", "mule with ammunition"}) loads.push_back({what, loads.size() % 7 ? -1 : int(i)});
    for (int i = 0; i < mules.stores; ++i) loads.push_back({stores[i % 4], -1});
    if (int(loads.size()) > men / 2) loads.resize(size_t(men / 2));
    for (size_t i = 0; i < loads.size(); ++i, --men) {
        const int wide = 12, row = int(i) / wide, there = int(i) % wide;
        Item d{Item::Holder, bare, bare};
        d.walks = leads, d.hides = actOf("Hug"), d.index = int16_t(i), d.rests = rests;
        d.at[Line] = {-236 - float(row) * 7 + k.r(1.5f), (float(there) - float(wide - 1) / 2) * 4.5f + k.r(0.8f)}, d.at[Rest] = {-42 - float(row) * 4.5f + k.r(0.4f), (float(there) - float(wide - 1) / 2) * 2.6f + k.r(0.2f)};
        d.at[Column] = {0, 0.2f};
        led.push_back(k.add(d));
        Item e{Item::Team, HorseDraught, HorseDraught};
        e.host = int16_t(led.back()), e.hosted = 7, e.index = int16_t(i), e.look = look(loads[i].look), e.rests = look("mule");
        for (Spot& p : e.at) p = {-1.0f, -0.4f};                // as the movement LeadHorse has it
        k.add(e);
    }
    int leaders = std::min(men, 4), line = std::max(0, men - behind - leaders);
    const int squads = std::max(1, std::min(9, line / 6)), per = (line + squads - 1) / squads;
    // No squad keeps the line of the one beside it: some metres ahead or behind, and in it pairs in an open wedge, one man covering the other. The distances are ours, after what
    // manuals of the time ask for: some thirty metres for a squad, nobody near enough to another to fall with him.
    std::vector<Spot> hearts(static_cast<size_t>(squads));
    for (size_t s = 0; s < hearts.size(); ++s) hearts[s] = {(s % 3 == 1 ? 15.0f : -8.0f) + k.r(15), k.r(6)};
    Spot pair{};
    for (int i = 0; i < leaders; ++i, --men) {
        Item n{Item::Leader, i ? carries : bare, carries};
        n.index = int16_t(i), n.look = c.unarmed || rides ? uint16_t(0) : i ? lookOf(t.special + "leader", cloth, t.day) : lookOf(t.special + (t.service == "staff" ? "staff officer" : "officer"), cloth, t.day), n.rests = n.look;
        n.at[Line] = {-28 - float(i / 2) * 26 + k.r(4), (i % 2 ? 1.0f : -1.0f) * (12 + k.r(6))}, n.at[Rest] = {22 + k.r(2), k.r(6)};
        k.add(n);
    }
    for (int i = 0; i < line; ++i, --men) {
        const int s = i / per, p = i % per, platoon = squads >= 6 ? s / 3 : 0, inP = squads >= 6 ? s % 3 : s;
        const bool reserve = squads >= 6 && platoon == 2;
        const int squadsHere = squads >= 6 ? 3 : squads;
        float pu = squads >= 6 ? (reserve ? 0.0f : platoon ? 62.0f : -62.0f) : 0, pv = reserve ? -80.0f : 0;
        if (guns || t.branch == Branch::MachineGun) pv -= 48;               // they carry ammunition for the crews in front
        const float apart = std::max(31.0f, float(per) * 2.4f) / float((per + 1) / 2), off = (float(p / 2) - float((per + 1) / 2 - 1) / 2) * apart;       // of his pair from the middle of the squad
        if (p % 2 == 0) pair = {hearts[size_t(s)].x - std::fabs(off) * 0.50f + k.r(6.5f), pu + (float(inP) - float(squadsHere - 1) / 2) * 41 + hearts[size_t(s)].y + off + k.r(1.3f)};
        const bool gunner = s * light / squads != (s + 1) * light / squads && p == per / 2;
        Item n{Item::Rifleman, gunner ? lmgun : carries, gunner ? lmgun : carries};
        n.index = int16_t(s), n.rests = rests, n.trench = !c.unarmed, n.front = pv, n.leads = p == std::max(0, per / 2 - 1) && !gunner && per > 4;
        if (n.leads && !rides && !c.unarmed) n.look = lookOf(t.special + "leader", cloth, t.day);
        n.pierces = !gunner && !c.unarmed && per > 3 && p == per - 1 && s < pierce;        // one man in as many squads as there are such rifles
        if (n.pierces && !rides) n.look = lookOf("man with an anti-tank rifle", country, t.day);
        n.at[Line] = {pv + pair.x + (n.leads ? 6.0f : gunner ? 3.0f : p % 2 ? -2.2f + k.r(1.6f) : 0.0f), pair.y + (p % 2 ? (k.r(1) > 0 ? 1.9f : -1.9f) + k.r(0.5f) : 0.0f)};
        const float a = float(p) / float(per) * 6.283f, rr = 2.6f + float(p % 3) * 0.9f;                  // sitting around in squads
        n.at[Rest] = {8 - float(s / 3) * 15 + std::cos(a) * rr + k.r(0.4f), (float(s % 3) - 1) * 17 + std::sin(a) * rr + k.r(0.4f)};
        k.add(n);
    }
    for (int i = 0; i < behind; ++i, --men) {
        Item n{Item::Holder, bare, carries};
        n.index = int16_t(i), n.rests = rests;
        n.at[Line] = {(horses ? -188.0f : guns ? -164.0f : -208.0f) + k.r(5), (float(i) - float(behind - 1) / 2) * (horses ? 4.4f : 6.0f) + k.r(1)};
        n.at[Rest] = {-26 + k.r(3), (float(i) - float(behind - 1) / 2) * 1.8f};
        k.add(n);
    }

    // Places on the march.
    std::map<size_t, int8_t> aboard;                            // how many each lorry has already
    const size_t n = c.items.size();
    int j = 0;
    for (size_t i = 0; i < n; ++i) {
        Item& it = c.items[i];
        if (it.role != Item::Rifleman && it.role != Item::Leader && it.role != Item::Crew && it.role != Item::Holder) continue;
        if ((it.seat == Drive && it.at[Column].x != -1000) || it.walks == leads) continue;
        if (it.at[Column].x == -1000) {                         // rides the left horses of the gun's team
            const Item& gun = c.items[size_t(it.host)];
            it.at[Column] = it.place >= 0 ? Spot{0.1f, 0.4f * float(1 - it.place)} : Spot{2.3f + it.at[Column].y * 2.7f, 0.55f};
            it.inside = false;
            // The limber is the host on the march, the gun when deployed: keep the gun and measure from it.
            it.at[Column].x -= gun.at[Column].x, it.hosted = 7;
            continue;
        }
        if (trucks) {
            it.host = it.host >= 0 ? it.host : int16_t(carriers[size_t(j) % carriers.size()]), it.hosted |= 1 << Column, it.at[Column] = {-1, 0}, it.inside = true, ++j;
            size_t on = size_t(it.host);                        // a gun's crew goes on what draws it
            if (c.items[on].role == Item::Weapon && c.items[on].host >= 0) on = size_t(c.items[on].host);
            if (c.items[on].role == Item::Transport) it.ride = aboard[on]++;
            continue;
        }
        if (cycles) {
            if (it.role == Item::Crew) { it.at[Column] = {k.r(60), 0}, it.inside = true; continue; }
            static const Spot seat[3] = {{0.0f, 0}, {-0.62f, 0}, {-0.18f, -0.72f}};
            it.host = int16_t(carriers[size_t(j / 3) % carriers.size()]), it.hosted = 1 << Column, it.at[Column] = seat[j % 3], it.ride = int8_t(j % 3), ++j;      // these places are for models that name none
            continue;
        }
        const int files = horses ? 3 : bikes ? 2 : 4;
        const float step = horses ? 3.4f : bikes ? 3.0f : 1.5f;
        it.at[Column] = {-float(j / files) * step - tail + k.r(horses ? 0.42f : 0.15f), (float(j % files) - float(files - 1) / 2) * (horses ? 1.35f : bikes ? 1.4f : 0.95f) + k.r(horses ? 0.2f : 0.1f)};       // riders keep no dressing on a march
        it.seat = horses ? uint8_t(Ride) : bikes ? uint8_t(Pedal) : it.seat;
        ++j;
        if (horses || bikes) riders.push_back(int(i));
    }
    if (!trucks && !cycles) {                                   // centre the column on the company
        const int files = horses ? 3 : bikes ? 2 : 4;
        c.column = tail + float(j / files) * (horses ? 3.4f : bikes ? 3.0f : 1.5f) + 3;
        for (int w : wagons) c.items[size_t(w)].at[Column] = {-c.column - 7, 0}, c.column += 11;
        for (size_t i = 0; i < led.size(); ++i, c.column += 3.5f) {
            c.items[size_t(led[i])].at[Column].x = -c.column - 1;
            if (loads[i].gun >= 0) c.items[size_t(loads[i].gun)].at[Column] = {-c.column - 2, 0};        // there they put it together, or take it apart
        }
        for (Item& it : c.items) if (!(it.hosted & 1 << Column)) it.at[Column].x += c.column / 2;
        for (size_t i = 0; i < riders.size(); ++i) {
            Item m{horses ? Item::Mount : Item::Transport, horses ? Horse : Bicycle, horses ? Horse : Bicycle};
            m.index = int16_t(riders[i]), m.at[Column] = c.items[size_t(riders[i])].at[Column];
            const int row = 34, bunch = int(i) % 3, there = int(i) / 3;                  // each platoon's horses by themselves
            m.at[Line] = {-196 - float(bunch % 2) * 34 - float(there / 12) * 5.5f + k.r(1.6f), (float(bunch) - 1) * 52 + (float(there % 12) - 5.5f) * 2.7f + k.r(0.9f)};
            m.at[Rest] = {-34 - float(int(i) / row) * 6 + k.r(0.6f), (float(int(i) % row) - float(row - 1) / 2) * 1.7f + k.r(0.2f)};
            k.add(m);
        }
    }
    return c;
}

Mouths mouthsOf(int type, const Item& it) {
    if (it.role != Item::Fighting || it.group < 0) return {false, false, 0};
    const sim::Vehicle& v = sim::vehicles[sim::types[type].vehicles[it.group].vehicle];
    const bool gun = sim::weapons[v.weapon].shots > 0;
    return {v.gun >= 0 || gun, !gun, v.gun >= 0};
}

const Cast& castOf(int type, sim::Side side) {
    static std::map<std::pair<int, int>, Cast> all;
    auto [it, fresh] = all.try_emplace({type, int(side)});
    if (fresh) it->second = make(kitOf(type, side), hashOf(uint32_t(type), uint32_t(side), 99));
    return it->second;
}
}  // namespace units
