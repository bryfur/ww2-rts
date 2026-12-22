// The models made in Blender (render/models.hpp) in place of those built in C++ (models.cpp), wherever the file has them.
#include "figures.hpp"
#include "looks.hpp"
#include "packed.hpp"
#include "rides.hpp"
#include "physics/flight.hpp"
#include "render/models.hpp"
#include <cstring>
#include <map>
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

struct Known { int id[16] = {}, wreck[16] = {}, many = 0; bool folded = false; };   // Pz4, Pz4.1, Pz4.2 ...: one of them by chance; and what each leaves when it has burnt out, -1 for none
struct Table {
    const render::Pack* pack = nullptr;
    Known model[kModels];
    std::vector<int> clips[kClips];                     // by skeleton: up to four of a kind, -1 for none
    std::vector<int> prop;                              // by movement: the model of what the hands hold, -1 for nothing
    std::vector<int> fires[3];                          // kneeling, prone, with the machine gun: as `clips`
    std::vector<std::vector<int>> acts;                 // by number and skeleton * 4: up to four movements
    std::vector<Known> looks;                           // what the orders of battle name and enum Model does not
    int digits[4][10], plate = -1, pram = -1, mounted[3] = {-1, -1, -1};                      // Digit_<style>_<figure>, Plate_1: numbers on tanks
    std::vector<int> families;                          // Household_*: what a family took along on its cart
    std::vector<int> loads;                             // Load_*: what may lie on the bed of a lorry, at its place `load`
    Known tanker[3];                                    // who looks out of a tank, by nation
    Known mount[3];                                     // a rider's horse, by nation
} table;

const Known& known(Model m) { return table.model[m]; }
// The movements called so, by skeleton, four places each: Eat and Eat.1 ... Eat.4; a name with a number is only itself, and Serve.0 is Serve alone.
std::vector<int> movements(const render::Pack& p, const std::string& n) {
    std::vector<int> out;
    for (size_t s = 0; s < p.skeletons.size(); ++s) {
        int some[4] = {-1, -1, -1, -1}, k = 0;
        if (n.size() > 2 && n.compare(n.size() - 2, 2, ".0") == 0) some[k++] = p.clip(int(s), n.substr(0, n.size() - 2));
        else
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
    const int any = p.find(name + "_wreck");
    for (int i = 0; i < 16 && k.many < 16; ++i) {
        const std::string tail = i ? "." + std::to_string(i) : "";
        const int id = p.find(name + tail), own = p.find(name + "_wreck" + tail);
        if (id >= 0) k.wreck[k.many] = own >= 0 ? own : any, k.id[k.many++] = id;
    }
}

bool isFamilys(const render::Pack& p, int id) { return !table.families.empty() && !std::strncmp(p.text(p.models[size_t(id)].name), "PeasantCart", 11); }
int familys(uint32_t who) { return table.families[(hashOf(who) >> 9) % table.families.size()]; }
render::Pack::Pose standing(float aim, bool folded) { return {aim, 0, 0, folded ? 1.0f : 0.0f}; }
// Which model somebody has: by the name in the orders of battle, else by what stands in for it; and of several marks always the same.
const Known& kindOf(Model m, uint16_t look) { return look && look < table.looks.size() && table.looks[look].many ? table.looks[look] : known(m); }
uint32_t whichOf(const Known& k, uint32_t who) { return (hashOf(who) >> 16) % uint32_t(k.many); }
int markOf(const Known& k, uint32_t who) { return k.id[whichOf(k, who)]; }
bool muzzle(Model hull, uint16_t look, uint32_t who, float aim, int weapon, Vec3& out, bool& turns, float lift) {
    const Known& k = kindOf(hull, look);
    if (!k.many) return false;
    const int id = markOf(k, who);
    float at[3], ahead[3], still[3], other[3];
    auto place = [&](const char* name, float a, float* p, float* way) { render::Pack::Pose q = standing(a, false); q.pitch = lift; return table.pack->place(id, name, q, p, way); };
    const char* name = nullptr;
    if (hull == TrainGuns) name = weapon && place("muzzle_2", 0, at, still) ? "muzzle_2" : "muzzle";
    else if (!weapon) { for (const char* n : {"muzzle_mg", "muzzle_hull", "muzzle"}) if (!name && place(n, 0, at, still)) name = n; }
    else {
        name = "muzzle";
        // Where the turret has machine guns only, "muzzle" is these, and the gun sits in the hull.
        if (place("muzzle", 0, at, still) && place("muzzle_mg", 0, other, still) && place("muzzle_2", 0, ahead, still) && std::hypot(at[0] - other[0], at[1] - other[1], at[2] - other[2]) < 0.02f) name = "muzzle_2";
    }
    if (!name || (!place(name, aim, at, ahead) && !place(name = "muzzle_mg", aim, at, ahead))) return false;
    // Does it follow the aim, or must the whole vehicle turn?
    place(name, 0, other, still), place(name, 0.5f, other, ahead);
    turns = std::hypot(ahead[0] - still[0], ahead[1] - still[1]) > 0.1f;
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
    std::vector<bool> there;
    there.resize(size_t(looks()));
    for (size_t l = 0; l < there.size(); ++l) there[l] = table.looks[l].many > 0;
    looksMade(std::move(there));
    wagonNamed = [](const std::string& name, uint16_t& look, float& length) { return look = named(name, "", kWarDay), length = lengthOf(look), length > 4; };
    // What the hands hold besides the weapon; these pieces hang on the same skeleton, so they take the same pose.
    static const struct { const char *clip, *prop; } kHeld[] = {{"Dig", "Prop_Spade"}, {"Load", "Prop_Shell"}, {"Serve.1", "Prop_Shell"}, {"Observe", "Prop_Glasses"}, {"Throw", "Prop_Grenade"}, {"Eat.2", "Prop_Bottle"},
        {"Eat", "Prop_Tin"}, {"PullGun", "Prop_Rope"}, {"CarryHeavy", "Prop_Tube"}, {"StretcherCarry.0", "Prop_Stretcher"}, {"MapTable", "Prop_Map"}, {"MapRead", "Prop_Map"}, {"Phone", "Prop_Phone"}, {"LayMine", "Prop_Mine"}, {"CutWire", "Prop_Cutter"},
        {"CarryBeam.0", "Prop_Beam"}, {"Hammer", "Prop_Hammer"}, {"Paddle", "Prop_Paddle"}, {"CarryBundle", "Prop_Bundle"}, {"CarryChild", "Prop_Child"}, {"SitWait.1", "Prop_Child"}, {"PullCart", "Prop_Handcart"},
        {"PushCart", "Prop_Handcart"}, {"OldWalk", "Prop_Stick"}, {"OldStand", "Prop_Stick"}, {"Drove", "Prop_Stick"}, {"HmgSetMount", "Prop_Tripod"}, {"HmgSetGun", "Prop_Gun"}};
    table.prop.assign(p.clips.size(), -1);
    for (size_t c = 0; c < p.clips.size(); ++c) for (auto& h : kHeld) {
        const std::string n = p.text(p.clips[c].name), of = h.clip;
        if (n == of || (of.find('.') == std::string::npos && n.rfind(of + ".", 0) == 0)) { table.prop[c] = p.find(h.prop); break; }
    }
    for (size_t m = 0; m < p.models.size(); ++m) if (!std::strncmp(p.text(p.models[m].name), "Load_", 5)) table.loads.push_back(int(m)); else if (!std::strncmp(p.text(p.models[m].name), "Household_", 10)) table.families.push_back(int(m));
    for (int s = 0; s < 4; ++s) for (int d = 0; d < 10; ++d) table.digits[s][d] = p.find("Digit_" + std::to_string(s) + "_" + std::to_string(d));
    table.plate = p.find("Plate_1"), table.pram = p.find("Prop_Pram");
    table.mounted[0] = p.find("Prop_Tripod"), table.mounted[1] = p.find("Prop_Gun"), table.mounted[2] = p.find("Prop_Shell");
    packedMuzzle = muzzle;
    static std::map<uint32_t, std::vector<Post>> posts;
    posts.clear();
    crewPosts = [](Model m, uint16_t look) -> const std::vector<Post>& {
        auto [it, fresh] = posts.try_emplace(uint32_t(m) << 16 | look);
        if (fresh) {
            it->second = postsOf(m, look);
            std::stable_sort(it->second.begin(), it->second.end(), [](auto& a, auto& b) { return std::atoi(a.name.c_str() + 5) < std::atoi(b.name.c_str() + 5); });      // crew_, seat_: five letters both
        }
        return it->second;
    };
    printf("%d of %d things on the field have models of our own\n", found, int(kModels));
}

static uint32_t snorm(float v) { return uint32_t(uint16_t(int16_t(std::clamp(v, -1.0f, 1.0f) * 32767))); }
bool Figures::packed(Model m, float dist, const Figure& f, const Pose& p) {
    const Known& own = known(m);
    const Known& k = m == Horse && !p.look && table.mount[p.nation].many ? table.mount[p.nation] : kindOf(m, p.look);
    if (!k.many) return false;
    const render::Pack& pack = pack_->pack();
    const uint32_t who = p.who ? p.who : f.tint, hash = hashOf(who);
    // Burnt out: a wreck of its own once the fire has done its work, if there is one.
    const bool ruined = p.burnt && k.wreck[whichOf(k, who)] >= 0 && (f.tint >> 24) > 150;
    const int id = ruined ? k.wreck[whichOf(k, who)] : markOf(k, who);
    const auto& what = pack.models[size_t(id)];
    render::Models::Instance i{};
    i.at = {f.x, f.y, f.z}, i.yaw = f.yaw, i.up = f.up, i.scale = f.scale * pack.sizes[size_t(id)], i.model = uint32_t(id), i.roll = f.travel;
    const bool body = man(m) || horse(m);
    i.tint = 0x00808080, i.paint = horse(m) && k.many > 1 ? 0x00808080 : f.tint;                      // the shade that sets one apart from the next colours cloth, coat and paint
    if (p.burnt && !ruined) i.burnt = uint8_t(std::min(255u, (f.tint >> 24) * 146 / 100)), i.paint = 0x00808080;
    int hands = -1;                                             // the model of what they hold
    float fade = 0;                                             // how much of his last movement is left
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
        // Whoever fires does it at the moment of his shot, which is seen and heard. The file says at what share of its time a
        // movement fires; these are for files that do not. The machine gun's has two bursts, of which only the first is wanted.
        if (!p.act && p.shot < 5 && man(m) && m != bareAs(m) && (p.clip == Kneel || p.clip == Prone)) {
            static constexpr float kMoment[3][2] = {{0.30f, 0.18f}, {0.30f, 0.15f}, {0.05f, 0.05f}};
            const int kind = p.clip == Kneel ? 0 : lmg(m) ? 2 : 1;
            const int* fire = &table.fires[kind][what.skeleton * 4u];
            if (const int one = fire[1] >= 0 ? int(hash >> 8 & 1) : 0; fire[0] >= 0) {
                const float kick = pack.kicks[size_t(fire[one])];
                const float u = (kick >= 0 ? kick : kMoment[kind][one]) + p.shot / std::max(0.5f, pack.clips[size_t(fire[one])].seconds);
                if (u >= 0 && u < (kind == 2 ? 0.5f : 1.0f)) clip = fire[one], phase = u;
            }
        }
        // What is done on the spot has a time of its own, each man's another.
        if (p.act && !p.timed && clip >= 0) if (const auto& c = pack.clips[size_t(clip)]; c.metres <= 0 && c.loop) phase = float(std::fmod(clock_ / std::max(0.5f, c.seconds) + double(chance(hash)), 1.0));
        i.pose = pack_->step(clip, phase);
        if (Memory* o = p.memory) {                             // a quarter of a second from one movement to the next
            constexpr double kFade = 0.25;
            if (o->clip != clip) o->was = o->clip, o->wasPhase = o->phase, o->since = o->clip < 0 ? clock_ - 1 : clock_, o->clip = int16_t(clip);
            o->phase = phase;
            if (const double t = clock_ - o->since; o->was >= 0 && t >= 0 && t < kFade) i.pose2 = pack_->step(o->was, o->wasPhase), fade = float(1 - t / kFade);
        }
        if (clip >= 0 && dist < 400 * f.scale) hands = p.holds && table.mounted[p.holds - 1] >= 0 ? table.mounted[p.holds - 1] : table.prop[size_t(clip)];
        if (hands >= 0 && table.pram >= 0 && hash >> 5 & 1 && !std::strncmp(pack.text(pack.clips[size_t(clip)].name), "PushCart", 8)) hands = table.pram;
    }
    const float heading = f.yaw, aim = p.aims ? std::remainder(p.aim - heading, 6.2831853f) : 0;
    i.aim = int16_t(aim / 3.14159265f * 32767), i.pitch = int16_t(p.lift / 3.14159265f * 32767), i.recoil = uint8_t((body ? fade : std::clamp(p.recoil, 0.0f, 1.0f)) * 255), i.stow = own.folded || towed(m) ? 255 : uint8_t(std::clamp(p.stow, 0.0f, 1.0f) * 255);
    if (what.skeleton == 0xffff) i.pose = p.rides;
    if (!body) i.use = uint8_t(2 + hash % 10u) | (p.outside >= 0 ? 0xf0 : 0);
    if (const int ring = p.thrown && p.flung > 0 ? pack.part(id, "turret") : -1; ring >= 0) {
        // The turret by itself: the same model, and nothing of it but the turret.
        const auto& q = pack.parts[what.part + uint32_t(ring)];
        const physics::Toss o = physics::tossOf(hash, p.flung, q.pivot[2]);
        render::Models::Instance u = i;
        u.lost = ~pack.under(id, ring), i.lost = pack.under(id, ring);
        u.yaw += o.yaw, u.up = snorm(o.leanX) | snorm(o.leanY) << 16;
        // The ring is where it is thrown to; the model's own middle hangs from there.
        const float nz = std::sqrt(std::max(0.05f, 1 - o.leanX * o.leanX - o.leanY * o.leanY)), c = std::cos(u.yaw), s = std::sin(u.yaw);
        float lx = -nz * s, ly = nz * c, lz = o.leanX * s - o.leanY * c;      // to the left: up x ahead
        const float l = 1 / std::sqrt(lx * lx + ly * ly + lz * lz);
        lx *= l, ly *= l, lz *= l;
        const float ax = ly * nz - lz * o.leanY, ay = lz * o.leanX - lx * nz, az = lx * o.leanY - ly * o.leanX;
        const float cw = std::cos(f.yaw), sw = std::sin(f.yaw), x0 = q.pivot[0] * cw - q.pivot[1] * sw, y0 = q.pivot[0] * sw + q.pivot[1] * cw;
        u.at = {f.x + (x0 + o.x - ax * q.pivot[0] - lx * q.pivot[1] - o.leanX * q.pivot[2]) * f.scale, f.y + (y0 + o.y - ay * q.pivot[0] - ly * q.pivot[1] - o.leanY * q.pivot[2]) * f.scale, f.z + (o.up - az * q.pivot[0] - lz * q.pivot[1] - nz * q.pivot[2]) * f.scale};
        pack_->add(u, dist);
    }
    pack_->add(i, dist);
    if (p.number && !p.burnt && !ruined && table.digits[0][0] >= 0) {
        // Three figures wherever the model has a place for them: number_<letter>_<height in cm>_<style>, x out of the plate.
        const float lx = float(int16_t(f.up & 0xffff)) / 32767, ly = float(int16_t(f.up >> 16)) / 32767;
        for (uint32_t q = 0; q < what.places; ++q) {
            const char* name = pack.text(pack.places[what.place + q].name);
            int cm, style;
            char letter;
            if (std::sscanf(name, "number_%c_%d_%d", &letter, &cm, &style) != 3 || style < 0 || style > 3) continue;
            float at[3], out[3];
            const float turned = p.aims ? std::remainder(p.aim - f.yaw, 6.2831853f) : 0;
            if (!pack.place(id, name, standing(turned, false), at, out)) continue;
            const float c = std::cos(f.yaw), s = std::sin(f.yaw), high = float(cm) / 100, flat = std::max(1e-3f, std::hypot(out[0], out[1])), nx = out[0] / flat, ny = out[1] / flat;
            render::Models::Instance n{};
            n.yaw = f.yaw + std::atan2(ny, nx), n.scale = f.scale * high, n.tint = n.paint = 0x00808080;
            // The plate leans back by as much as its outward direction points up.
            const float back = -out[2], wx = (nx * c - ny * s) * back + lx, wy = (nx * s + ny * c) * back + ly;
            n.up = uint32_t(uint16_t(int16_t(std::clamp(wx, -1.0f, 1.0f) * 32767))) | uint32_t(uint16_t(int16_t(std::clamp(wy, -1.0f, 1.0f) * 32767))) << 16;
            const int figure[3] = {p.number / 100 % 10, p.number / 10 % 10, p.number % 10};
            for (int k = style == 1 && table.plate >= 0 ? -1 : 0; k < 3; ++k) {
                const float along = k < 0 ? 0 : (float(k) - 1) * 0.62f * high;      // from the left, as somebody reads who stands before it
                const float x = at[0] - ny * along, y = at[1] + nx * along, side = x * c - y * s, front = x * s + y * c;
                n.at = {f.x + (side + lx * at[2]) * f.scale, f.y + (front + ly * at[2]) * f.scale, f.z + (at[2] - lx * side - ly * front) * f.scale};
                n.model = uint32_t(k < 0 ? table.plate : table.digits[style][figure[k]]);
                pack_->add(n, dist);
            }
        }
    }
    if (hands >= 0) {
        render::Models::Instance held = i;
        held.model = uint32_t(hands), held.tint = held.paint = 0x00808080;
        pack_->add(held, dist);
    }
    const bool family = !body && isFamilys(pack, id);
    if (!body && (family || (!table.loads.empty() && hash % 5u)) && !p.burnt && dist < 900 * f.scale) {
        float at[3];
        if (pack.place(id, "load", {}, at, nullptr)) {      // leaned with the lorry, to first order
            const float c = std::cos(f.yaw), s = std::sin(f.yaw), side = at[0] * c - at[1] * s, along = at[0] * s + at[1] * c, nx = float(int16_t(f.up & 0xffff)) / 32767, ny = float(int16_t(f.up >> 16)) / 32767;
            render::Models::Instance l = i;
            l.at = {f.x + (side + nx * at[2]) * f.scale, f.y + (along + ny * at[2]) * f.scale, f.z + (at[2] - nx * side - ny * along) * f.scale};
            l.model = uint32_t(family ? familys(who) : table.loads[(hash >> 9) % table.loads.size()]), l.roll = 0, l.aim = 0, l.stow = 0, l.use = 0, l.tint = l.paint = 0x00808080;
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
    if (const Known& t = p.crew && p.crew < table.looks.size() && table.looks[p.crew].many ? table.looks[p.crew] : table.tanker[p.nation]; t.many) {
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

Gait gaitOf(uint16_t a, bool horse) {
    const auto& m = act(a);
    for (size_t s = 0; s * 4 < m.size(); ++s) if (m[s * 4] >= 0 && (std::string(table.pack->text(table.pack->skeletons[s].name)) == "Horse") == horse) {
        const auto& c = table.pack->clips[size_t(m[s * 4])];
        return {c.metres, c.seconds, true, table.pack->kicks.empty() ? -1.0f : table.pack->kicks[size_t(m[s * 4])]};
    }
    return {};
}
std::vector<Post> postsOf(Model m, uint16_t look) {
    std::vector<Post> out;
    const Known& k = kindOf(m, look);
    if (!k.many) return out;
    const render::Pack& p = *table.pack;
    const auto& of = p.models[size_t(k.id[0])];
    for (const char* stem : {"crew_", "seat_"}) {
        const size_t from = out.size();
        for (uint32_t i = 0; i < of.places; ++i) {
            const auto& q = p.places[of.place + i];
            const std::string n = p.text(q.name), does = p.text(p.tasks[of.place + i]);
            if (n.rfind(stem, 0) == 0) out.push_back({n, q.at[0], q.at[1], q.at[2], std::atan2(q.ahead[1], q.ahead[0]), does.empty() ? uint16_t(0) : actOf(does.find('.') == std::string::npos ? does + ".0" : does), stem[0] == 's', does.rfind("Load", 0) == 0});
        }
        std::sort(out.begin() + long(from), out.end(), [](auto& a, auto& b) { return a.name.size() != b.name.size() ? a.name.size() < b.name.size() : a.name < b.name; });
    }
    return out;
}
const std::vector<Post>& seatsOf(Model m, uint16_t look, uint32_t who) {
    static const std::vector<Post> none;
    static std::map<int, std::vector<Post>> seats;
    static const render::Pack* of = nullptr;
    const Known& k = kindOf(m, look);
    if (!k.many) return none;
    if (of != table.pack) seats.clear(), of = table.pack;
    const int id = markOf(k, who);
    const render::Pack& p = *table.pack;
    const int load = isFamilys(p, id) ? familys(who) : -1;
    auto [it, fresh] = seats.try_emplace(id * 4096 + load + 1);
    if (!fresh) return it->second;
    auto add = [&](int model, float x, float y, float z) {
        std::vector<Post> some;
        const auto& o = p.models[size_t(model)];
        for (uint32_t i = 0; i < o.places; ++i) {
            const auto& q = p.places[o.place + i];
            const std::string n = p.text(q.name), does = p.text(p.tasks[o.place + i]);
            if (n.rfind("seat_", 0) == 0) some.push_back({n, x + q.at[0], y + q.at[1], z + q.at[2], std::atan2(q.ahead[1], q.ahead[0]), does.empty() ? uint16_t(0) : actOf(does), true});
        }
        std::sort(some.begin(), some.end(), [](auto& a, auto& b) { return std::pair{a.name != "seat_driver", a.name} < std::pair{b.name != "seat_driver", b.name}; });      // who drives comes first
        return some;
    };
    it->second = add(id, 0, 0, 0);
    if (float at[3]; load >= 0 && p.place(id, "load", {}, at, nullptr)) {      // the driver's, and then those on the load: where he does not sit it is full
        if (it->second.size() > 1) it->second.resize(1);
        const auto more = add(load, at[0], at[1], at[2]);
        it->second.insert(it->second.end(), more.begin(), more.end());
    }
    return it->second;
}
bool livesOf(uint16_t look) { return look < table.looks.size() && table.looks[look].many && table.pack->models[size_t(table.looks[look].id[0])].skeleton != 0xffff; }
bool flownBy(uint16_t look) {
    if (look >= table.looks.size() || !table.looks[look].many) return false;
    const auto& m = table.pack->models[size_t(table.looks[look].id[0])];
    if (m.skeleton != 0xffff) return false;
    for (uint32_t k = 0; k < m.parts; ++k) if (!std::strncmp(table.pack->text(table.pack->parts[m.part + k].name), "screw", 5)) return true;
    return false;
}
int variantOf(Model m, uint16_t look, uint32_t who) { const Known& k = kindOf(m, look); return k.many ? int(whichOf(k, who)) : 0; }
float sizeOf(Model m, uint16_t look, uint32_t who) { const Known& k = kindOf(m, look); return k.many ? table.pack->sizes[size_t(markOf(k, who))] : 1.0f; }
bool coveredBy(uint16_t look, float& x0, float& x1, float& y0, float& y1) {
    if (!look || look >= table.looks.size() || !table.looks[look].many) return false;
    const auto& m = table.pack->models[size_t(table.looks[look].id[0])];
    x0 = m.foot[0], x1 = m.foot[3], y0 = m.foot[1], y1 = m.foot[4];
    if (m.kind == render::Pack::Aircraft) y0 = -0.9f, y1 = 0.9f;
    return x1 > x0 && y1 > y0;
}
uint16_t named(const std::string& name, const std::string& nation, int day) {
    static std::map<std::string, uint16_t> own;                 // models called by their own names stand behind those of looks.tsv in the table
    static const render::Pack* of = nullptr;
    if (!table.pack || table.looks.empty()) return 0;
    if (of != table.pack) own.clear(), table.looks.resize(size_t(looks())), of = table.pack;
    if (const auto it = own.find(name); it != own.end() && it->second) return it->second;
    else if (it == own.end()) {
        Known k;
        find(*table.pack, name, k);
        if (k.many && table.looks.size() < 65000) table.looks.push_back(k), own[name] = uint16_t(table.looks.size() - 1);
        else own[name] = 0;
        if (k.many) return own[name];
    }
    const uint16_t l = lookOf(name, nation, day);
    return l && table.looks[l].many ? l : uint16_t(0);
}
bool placeOn(uint16_t look, uint32_t who, const char* name, Vec3& out) {
    if (!look || look >= table.looks.size() || !table.looks[look].many) return false;
    float at[3], ahead[3];
    if (!table.pack->place(markOf(table.looks[look], who), name, standing(0, false), at, ahead)) return false;
    return out = {at[0], at[1], at[2]}, true;
}
float lengthOf(uint16_t look) {
    if (!look || look >= table.looks.size() || !table.looks[look].many) return 0;
    const auto& m = table.pack->models[size_t(table.looks[look].id[0])];
    return m.foot[3] - m.foot[0];
}
const physics::Chassis& chassisOf(Model m, uint16_t look, uint32_t who) {
    if (const Known& k = kindOf(m, look); k.many) return chassisOf(*table.pack, markOf(k, who), towed(m));
    static physics::Chassis plain[kModels];
    static bool known_[kModels] = {};
    if (!known_[m]) known_[m] = true, plain[m] = chassisOf(int(m));
    return plain[m];
}
float depthOf(Model m) {
    const Known& k = known(m);
    return k.many ? table.pack->depths[size_t(k.id[0])] : 0;
}
}  // namespace units
