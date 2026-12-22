#include "going.hpp"
#include <algorithm>

namespace physics {
namespace {
struct Machine { std::string_view name; int power, press; };    // horse power to ten tonnes; kilopascals under the tracks, 0: on wheels
// From memory of the usual data sheets, rounded; to be confirmed.
constexpr Machine machines[] = {
    {"Panzer I", 111, 40}, {"Panzer II", 157, 71}, {"Panzer III", 156, 90}, {"Panzer III (5 cm)", 140, 93}, {"Panzer IV", 162, 70}, {"command tank", 169, 42}, {"Panzer 35(t)", 114, 51},
    {"Panzer 38(t)", 133, 56}, {"armoured car", 156, 0}, {"TKS tankette", 174, 42}, {"wz. 34 car", 90, 0}, {"wz. 34 gun car", 90, 0}, {"Vickers 6-ton twin turret", 127, 48}, {"Vickers 6-ton 47 mm", 124, 50},
    {"T-26", 92, 64}, {"flame tank", 90, 66}, {"BT-7", 326, 78}, {"T-28", 180, 71}, {"T-37", 125, 50}, {"BA-10", 98, 0}, {"KV-1", 130, 77}, {"T-34", 178, 63}, {"Panhard 178", 128, 0},
    {"AMR 35", 126, 60}, {"Somua S35", 97, 80}, {"Hotchkiss H39", 100, 88}, {"Renault R35", 77, 90}, {"Char B1 bis", 97, 85}, {"light tank Mk VI", 169, 50}, {"cruiser tank", 236, 90},
    {"Matilda I", 64, 70}, {"Matilda II", 65, 110}, {"Bren carrier", 224, 45}, {"L3 tankette", 134, 50}, {"M11/39", 95, 85}, {"M13/40", 89, 90}, {"Toldi", 182, 58}, {"Csaba", 150, 0}, {"R-1 tankette", 143, 50}, {"Renault FT", 54, 59}};

// What holds a vehicle back, in thousandths of its weight: the rolling itself, the slope, mud and snow that it sinks into; and what
// its tracks or wheels can hold on to. Its speed is what its engine has left for that. Shares are ours, after what is said of such ground.
int pull(int power, int press, bool tracks, int speed, const Under& u) {
    const int mud = u.road || u.frost > 80 ? 0 : u.mud * (80 - u.frost) / 80, snow = std::min(u.snow, 600);
    const int roll = u.road ? tracks ? 40 : 20 : tracks ? 80 : 90;
    const int deep = mud * (tracks ? std::max(press * 24 / 10 - 30, 40) : 300) / 1000 + snow * (tracks ? 20 : 50) / 100;
    const int grip = (tracks ? 700 : 420) - mud * (tracks ? 330 : 250) / 1000 - std::min(snow, 200) * (tracks ? 1 : 1);
    const int has = std::max(power * 176 / (10 * std::max(speed, 1)), roll);        // at that speed, of an engine that gives two thirds of its power to the ground
    const int needs = roll + deep + std::max(u.slope, 0);
    int v = needs <= has ? 1000 : 1000 * has / needs;
    if (u.slope < -120) v = std::min(v, 1000 - (-u.slope - 120) * 2);               // held back downhill
    // Close to the end of its grip it slips, digs in and is pulled out again.
    const int spare = grip - deep - std::abs(u.slope);
    if (spare < 150) v = v * std::max(spare, 0) / 150;
    if (u.frost > 10 && u.snow < 30 && !tracks) v = v * 92 / 100;                   // hard ruts and ice
    return std::clamp(v, 25, 1000);
}
}  // namespace

int machineOf(std::string_view name) {
    for (int i = 0; i < int(sizeof machines / sizeof *machines); ++i) if (machines[i].name == name) return i;
    return -1;
}
int going(int m, bool tracks, int cross, int road, const Under& u) {
    if (m >= 0 && m < int(sizeof machines / sizeof *machines)) return pull(machines[m].power, machines[m].press, machines[m].press > 0, u.road ? road : cross, u);
    return pull(130, 70, tracks, u.road ? road : cross, u);
}

int going(Goer who, const Under& u) {
    if (who == Goer::Lorry) return pull(130, 0, false, u.road ? 45 : 20, u);
    if (who == Goer::Halftrack) return pull(130, 85, true, u.road ? 40 : 20, u);
    const int i = int(who), mud = u.frost > 80 ? 0 : u.mud * (80 - u.frost) / 80 * (u.road ? 1 : 4) / 4, up = std::abs(u.slope) * (u.slope < 0 ? 6 : 10) / 10;
    // As in map::Weather::going: what is left of the pace in full mud, and in half a metre of snow. Then the slope: men lose a fifth on one in ten.
    static constexpr int muddy[] = {550, 480, 380}, deep[] = {330, 380, 300}, steep[] = {25, 25, 45};
    int v = 1000 - (1000 - muddy[i]) * mud / 1000;
    v = v * (1000 - (1000 - deep[i]) * std::clamp(u.snow - 30, 0, 470) / 470) / 1000;
    v = v * 1000 / (1000 + up * steep[i] / 10);
    if (i && u.frost > 10 && u.snow < 30) v = v * 92 / 100;
    return std::clamp(v, 25, 1000);
}
}  // namespace physics
