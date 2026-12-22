// The models made in Blender (render/models.hpp) in place of those built in C++ (models.cpp), wherever the file has them.
#include "figures.hpp"
#include "looks.hpp"
#include "packed.hpp"
#include "render/models.hpp"
#include <cstring>
#include <sstream>

namespace units {
namespace {
// As in enum Model and enum Clip, in the same order. A gun on the road is the same model, folded up.
const char* const kNames[kModels] = {
    "GermanRifle", "GermanLmg", "GermanBare", "PolishRifle", "PolishLmg", "PolishBare", "UhlanRifle", "UhlanLmg", "UhlanBare", "SovietRifle", "SovietLmg", "SovietBare",
    "SovietRiderRifle", "SovietRiderLmg", "SovietRiderBare", "Horse", "Pz1", "Pz1Turret", "Pz2", "Pz2Turret", "Pz3", "Pz3Turret", "Pz4", "Pz4Turret", "Pz35",
    "Pz35Turret", "Pz38", "Pz38Turret", "PzCommand", "Car222", "Car222Turret", "Tks", "Tk3", "Wz34", "Wz34Turret", "Tp7", "Tp7Turret", "VickersTwin",
    "VickersTwinTurret", "Vickers47", "Vickers47Turret", "T26", "T26Turret", "Bt7", "Bt7Turret", "T28", "T28Turret", "T28Small", "T37", "T37Turret", "Ba10",
    "Ba10Turret", "GermanTruck", "HalfTrack", "PolishTruck", "SovietTruck", "Motorcycle", "Bicycle", "PolishCart", "Limber", "Wagon", "Kitchen", "Pak36", "Pak36Tow",
    "Bofors37", "Bofors37Tow", "At45", "At45Tow", "Field75", "Field75Tow", "German75", "German75Tow", "InfGun75", "InfGun75Tow", "InfGun150", "InfGun150Tow",
    "Mountain75", "Mountain75Tow", "Howitzer105", "Howitzer105Tow", "Gun105", "Gun105Tow", "Howitzer150", "Howitzer150Tow", "Howitzer100", "Howitzer100Tow",
    "Howitzer155", "Howitzer155Tow", "Regimental76", "Regimental76Tow", "Field76", "Field76Tow", "Howitzer122", "Howitzer122Tow", "Howitzer152", "Howitzer152Tow",
    "Flak20", "Flak20Tow", "Flak40", "Flak40Tow", "Flak76", "Flak76Tow", "GermanHmg", "PolishHmg", "SovietHmg", "Mortar", "Mortar50", "TrainGuns", "TrainTurret",
    "TrainAssault", "TrainEngine", "TrainFlat", "Foxhole", "GunPit", "Crater", "Crates", "ArmsStack", "Ju87", "Bomb", "HorseDraught"};
const char* const kClipNames[kClips] = {
    "Still", "Stand", "March", "Advance", "Run", "Kneel", "Prone", "Hug", "SitDown", "Ride", "Drive", "Pedal", "Serve", "Load", "Observe", "FallBack_", "FallFront",
    "FallSide", "HandsUp", "Captive", "HorseStand", "HorseWalk", "HorseTrot", "HorseGallop", "HorseFall"};
static_assert(sizeof kNames / sizeof *kNames == kModels && sizeof kClipNames / sizeof *kClipNames == kClips);

struct Known { int id[16] = {}, many = 0, wreck = -1; bool folded = false; };       // Pz4, Pz4.1, Pz4.2 ...: one of them by chance
struct Table {
    const render::Pack* pack = nullptr;
    Known model[kModels];
    std::vector<int> clips[kClips];                     // by skeleton: up to four of a kind, -1 for none
    std::vector<int> prop;                              // by movement: the model of what the hands hold, -1 for nothing
    std::vector<int> fires[3];                          // kneeling, prone, with the machine gun: as `clips`
    std::vector<std::vector<int>> acts;                 // by number and skeleton * 4: up to four movements
    std::vector<Known> looks;                           // what the orders of battle name and enum Model does not
    std::vector<int> loads;                             // Load_*: what may lie on the bed of a lorry, at its place `load`
    Known tanker[3];                                    // who looks out of a tank, by nation
    Known mount[3];                                     // a rider's horse, by nation
} table;

const Known& known(Model m) { return table.model[m]; }
std::vector<std::string>& actNames() { static std::vector<std::string> names{""}; return names; }
// The movements called so, by skeleton, four places each: Eat and Eat.1 ... Eat.4; a name with a number is only itself.
std::vector<int> movements(const render::Pack& p, const std::string& n) {
    std::vector<int> out;
    for (size_t s = 0; s < p.skeletons.size(); ++s) {
        int some[4] = {-1, -1, -1, -1}, k = 0;
        for (const char* tail : {"", ".1", ".2", ".3", ".4"}) if (const int c = p.clip(int(s), n + tail); c >= 0 && k < 4) some[k++] = c;
        out.insert(out.end(), some, some + 4);
    }
    return out;
}
const std::vector<int>& act(uint16_t a) {
    static const std::vector<int> none;
    if (!a || a >= actNames().size() || !table.pack || table.pack->models.empty()) return none;
    if (table.acts.size() < actNames().size()) table.acts.resize(actNames().size());
    auto& m = table.acts[a];
    if (m.empty()) m = movements(*table.pack, actNames()[a]);
    return m;
}
void find(const render::Pack& p, const std::string& name, Known& k) {
    for (int i = 0; i < 16 && k.many < 16; ++i) if (const int id = p.find(i ? name + "." + std::to_string(i) : name); id >= 0) k.id[k.many++] = id;
    if (k.wreck < 0) k.wreck = p.find(name + "_wreck");
}

render::Pack::Pose standing(float aim, bool folded) { return {aim, 0, 0, folded ? 1.0f : 0.0f}; }
bool muzzle(Model hull, float aim, int turret, Vec3& out, bool& turns) {
    const Known& k = known(hull);
    if (!k.many) return false;
    const int id = k.id[0];                                     // variants have their muzzles in the same place
    float at[3];
    if (!table.pack->place(id, turret ? "muzzle_2" : "muzzle", standing(aim, k.folded), at, nullptr) && !table.pack->place(id, "muzzle", standing(aim, k.folded), at, nullptr) &&
        !table.pack->place(id, "muzzle_mg", standing(aim, k.folded), at, nullptr)) return false;
    const auto& m = table.pack->models[size_t(id)];
    turns = false;
    for (uint32_t i = 0; i < m.parts; ++i) turns |= table.pack->parts[m.part + i].moves == render::Pack::Turret;
    out = {at[0], at[1], at[2]};
    return true;
}
}  // namespace

void Figures::usePack(app::View& v) {
    pack_ = &v.models;
    const render::Pack& p = v.models.pack();
    table = {};
    table.pack = &p;
    if (p.models.empty()) return;
    int found = 0;
    for (int m = 0; m < kModels; ++m) {
        const std::string n = kNames[m];
        Known& k = table.model[m];
        find(p, n, k);
        if (!k.many && towed(Model(m))) find(p, n.substr(0, n.size() - 3), k), k.folded = true;
        if (!k.many && m == HorseDraught) find(p, "Horse", k);
        found += k.many > 0;
    }
    for (int c = 0; c < kClips; ++c) table.clips[c] = movements(p, kClipNames[c]);
    table.fires[0] = movements(p, "FireKneel"), table.fires[1] = movements(p, "FireProne"), table.fires[2] = movements(p, "FireLmg");
    find(p, "GermanTanker", table.tanker[German]), find(p, "PolishTanker", table.tanker[Polish]), find(p, "SovietTanker", table.tanker[Soviet]);
    find(p, "Horse", table.mount[German]), find(p, "HorsePolish", table.mount[Polish]), find(p, "HorseSoviet", table.mount[Soviet]);
    table.looks.resize(size_t(looks()));
    for (int l = 1; l < looks(); ++l) {                         // one name of the orders of battle may stand for several marks
        std::istringstream some(lookName(uint16_t(l)));
        for (std::string n; some >> n;) find(p, n, table.looks[size_t(l)]);
    }
    // What the hands hold besides the weapon; these pieces hang on the same skeleton, so they take the same pose.
    static const struct { const char *clip, *prop; } kHeld[] = {{"Dig", "Prop_Spade"}, {"Load", "Prop_Shell"}, {"Serve.1", "Prop_Shell"}, {"Observe", "Prop_Glasses"}, {"Throw", "Prop_Grenade"}, {"Eat.2", "Prop_Bottle"},
        {"Eat", "Prop_Tin"}, {"PullGun", "Prop_Rope"}, {"CarryHeavy", "Prop_Tube"}, {"StretcherCarry.0", "Prop_Stretcher"}};
    table.prop.assign(p.clips.size(), -1);
    for (size_t c = 0; c < p.clips.size(); ++c) for (auto& h : kHeld) {
        const std::string n = p.text(p.clips[c].name), of = h.clip;
        if (n == of || (of.find('.') == std::string::npos && n.rfind(of + ".", 0) == 0)) { table.prop[c] = p.find(h.prop); break; }
    }
    for (size_t m = 0; m < p.models.size(); ++m) if (!std::strncmp(p.text(p.models[m].name), "Load_", 5)) table.loads.push_back(int(m));
    packedMuzzle = muzzle;
    printf("%d of %d things on the field have models of our own\n", found, int(kModels));
}

bool Figures::packed(Model m, float dist, const Figure& f, const Pose& p) {
    const Known& own = known(m);
    const Known& k = p.look && p.look < table.looks.size() && table.looks[p.look].many ? table.looks[p.look] : m == Horse && table.mount[p.nation].many ? table.mount[p.nation] : own;
    if (!k.many) return false;
    const render::Pack& pack = pack_->pack();
    const uint32_t hash = hashOf(p.who ? p.who : f.tint);
    // Burnt out: a wreck of its own once the fire has done its work, if there is one.
    const bool ruined = p.burnt && k.wreck >= 0 && (f.tint >> 24) > 150;
    const int id = ruined ? k.wreck : k.id[(hash >> 16) % uint32_t(k.many)];
    const auto& what = pack.models[size_t(id)];
    render::Models::Instance i{};
    i.at = {f.x, f.y, f.z}, i.yaw = f.yaw, i.up = f.up, i.scale = f.scale, i.model = uint32_t(id), i.roll = f.travel;
    const bool body = man(m) || horse(m);
    i.tint = 0x00808080, i.paint = horse(m) && k.many > 1 ? 0x00808080 : f.tint;                      // the shade that sets one apart from the next colours cloth, coat and paint
    if (p.burnt && !ruined) i.burnt = uint8_t(std::min(255u, (f.tint >> 24) * 146 / 100)), i.paint = 0x00808080;
    if (what.skeleton != 0xffff) {
        const int* some = &table.clips[p.clip][what.skeleton * 4u];
        int n = 0;
        while (n < 4 && some[n] >= 0) ++n;
        if (!n) some = &table.clips[horse(m) ? HorseStand : Stand][what.skeleton * 4u], n = 1;
        const bool falls = p.clip == FallBack_ || p.clip == FallFront || p.clip == FallSide || p.clip == HorseFall;
        if (const auto& own = act(p.act); own.size() > what.skeleton * 4u && own[what.skeleton * 4u] >= 0)
            for (some = &own[what.skeleton * 4u], n = 0; n < 4 && some[n] >= 0;) ++n;
        int clip = some[hash % uint32_t(n)];
        float phase = falls ? p.phase * 1.45f : p.phase;        // they used to lie still after two thirds
        // Whoever has a target fires now and then, each at his own time.
        if (!p.act && (p.shots ? p.shot >= 0 : p.aims) && man(m) && m != bareAs(m) && (p.clip == Kneel || p.clip == Prone)) {
            const int* fire = &table.fires[p.clip == Kneel ? 0 : lmg(m) ? 2 : 1][what.skeleton * 4u];
            const float t = fire[0] < 0 ? 0 : float(std::fmod(clock_ / std::max(0.5f, pack.clips[size_t(fire[0])].seconds) + chance(hash) * 64, 4096.0));
            if (fire[0] >= 0 && p.shots) {                      // the shot falls at the beginning of the movement
                const int one = fire[fire[1] >= 0 ? hash >> 8 & 1 : 0];
                if (const float at = p.shot / std::max(0.5f, pack.clips[size_t(one)].seconds); at < 1) clip = one, phase = at;
            } else if (fire[0] >= 0 && chance(hashOf(hash, uint32_t(t))) < 0.6f) clip = fire[fire[1] >= 0 ? hash >> 8 & 1 : 0], phase = t - std::floor(t);
        }
        i.pose = pack_->step(clip, phase);
        if (clip >= 0 && table.prop[size_t(clip)] >= 0 && dist < 400 * f.scale) {
            render::Models::Instance held = i;
            held.model = uint32_t(table.prop[size_t(clip)]), held.tint = held.paint = 0x00808080;
            pack_->add(held, dist);
        }
    }
    const float heading = f.yaw, aim = p.aims ? std::remainder(p.aim - heading, 6.2831853f) : 0;
    i.aim = int16_t(aim / 3.14159265f * 32767), i.recoil = uint8_t(std::clamp(p.recoil, 0.0f, 1.0f) * 255), i.stow = own.folded || towed(m) ? 255 : 0;
    if (!body) i.use = uint8_t(2 + hash % 10u) | (p.outside >= 0 ? 0xf0 : 0);
    pack_->add(i, dist);
    if (!body && !table.loads.empty() && !p.burnt && dist < 900 * f.scale && hash % 5u) {
        float at[3];
        if (pack.place(id, "load", {}, at, nullptr)) {      // leaned with the lorry, to first order
            const float c = std::cos(f.yaw), s = std::sin(f.yaw), side = at[0] * c - at[1] * s, along = at[0] * s + at[1] * c, nx = float(int16_t(f.up & 0xffff)) / 32767, ny = float(int16_t(f.up >> 16)) / 32767;
            render::Models::Instance l = i;
            l.at = {f.x + (side + nx * at[2]) * f.scale, f.y + (along + ny * at[2]) * f.scale, f.z + (at[2] - nx * side - ny * along) * f.scale};
            l.model = uint32_t(table.loads[(hash >> 9) % table.loads.size()]), l.roll = 0, l.aim = 0, l.stow = 0, l.use = 0, l.tint = l.paint = 0x00808080;
            pack_->add(l, dist);
        }
    }
    if (body || p.outside < 0) return true;

    // The commander looks out of his hatch.
    float at[3];
    const render::Pack::Pose pose = standing(aim, towed(m));
    if (!pack.place(id, "hatch_commander", pose, at, nullptr)) return true;
    const float c = std::cos(f.yaw), s = std::sin(f.yaw), up = at[2] - 1.22f, side = at[0] * c - at[1] * s, along = at[0] * s + at[1] * c;
    const float nx = float(int16_t(f.up & 0xffff)) / 32767, ny = float(int16_t(f.up >> 16)) / 32767;
    Figure u = f;
    u.x += (side + nx * up) * f.scale, u.y += (along + ny * up) * f.scale, u.z += (up - nx * side - ny * along) * f.scale;
    u.yaw = f.yaw + aim, u.up = 0, u.travel = 0;
    if (const Known& t = table.tanker[p.nation]; t.many) {
        render::Models::Instance o{};
        o.at = {u.x, u.y, u.z}, o.yaw = u.yaw, o.scale = u.scale, o.model = uint32_t(t.id[hash % uint32_t(t.many)]);
        const int* look = &table.clips[p.outside ? Stand : Observe][pack.models[o.model].skeleton * 4u];
        o.pose = pack_->step(look[0], chance(hash) + float(std::fmod(clock_ * 0.1, 1.0)));
        pack_->add(o, dist);
        return true;
    }
    u.tint = 0x59787373u;                                   // black, out of the plain man
    Pose q;
    q.clip = Observe, q.phase = 0.2f;
    show(bareOf(p.nation), dist, u, q);
    return true;
}

uint16_t actOf(const std::string& name) {
    auto& n = actNames();
    for (size_t k = 1; k < n.size(); ++k) if (n[k] == name) return uint16_t(k);
    n.push_back(name);
    return uint16_t(n.size() - 1);
}
Gait gaitOf(uint16_t a, bool horse) {
    const auto& m = act(a);
    for (size_t s = 0; s * 4 < m.size(); ++s) if (m[s * 4] >= 0 && (std::string(table.pack->text(table.pack->skeletons[s].name)) == "Horse") == horse) {
        const auto& c = table.pack->clips[size_t(m[s * 4])];
        return {c.metres, c.seconds, true};
    }
    return {};
}
std::vector<Post> postsOf(Model m, uint16_t look) {
    std::vector<Post> out;
    const Known& k = look && look < table.looks.size() && table.looks[look].many ? table.looks[look] : known(m);
    if (!k.many) return out;
    const render::Pack& p = *table.pack;
    const auto& of = p.models[size_t(k.id[0])];
    for (const char* stem : {"crew_", "seat_"}) {
        const size_t from = out.size();
        for (uint32_t i = 0; i < of.places; ++i) {
            const auto& q = p.places[of.place + i];
            const std::string n = p.text(q.name), does = p.text(p.tasks[of.place + i]);
            if (n.rfind(stem, 0) == 0) out.push_back({n, q.at[0], q.at[1], q.at[2], std::atan2(q.ahead[1], q.ahead[0]), does.empty() ? uint16_t(0) : actOf(does), stem[0] == 's'});
        }
        std::sort(out.begin() + long(from), out.end(), [](auto& a, auto& b) { return a.name.size() != b.name.size() ? a.name.size() < b.name.size() : a.name < b.name; });
    }
    return out;
}
float depthOf(Model m) {
    const Known& k = known(m);
    return k.many ? table.pack->depths[size_t(k.id[0])] : 0;
}
}  // namespace units
