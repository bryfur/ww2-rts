#pragma once
#include "mokra.hpp"

namespace scenario {
// The transit depot on the Westerplatte and those before it, 04:45 on 1 September 1939: westerplatte.cpp. Without the battleship's guns, which are not on the ground:
// in the war the ships fire for themselves. battleship() adds them for whoever fights it alone.
bool westerplatte(map::World& world, sim::Battle& battle, Scene& scene, const Options& o);
void battleship(map::World& world, sim::Battle& battle, Scene& scene);
// Four works of concrete in the valley of the Soła and the 7th Division, 16:30 on 2 September: wgorka.cpp.
bool wgorka(map::World& world, sim::Battle& battle, Scene& scene, const Options& o);
struct Depot { int germans = 0, poles = 0, prisoners = 0, posts = 0, men = 0; };       // lost, dead and wounded together; posts and men still fighting
Depot depot(const sim::Battle& b);
}  // namespace scenario
