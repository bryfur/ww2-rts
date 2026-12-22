// How shells and bullets fly: thrown at their real speed, held back by the air, pulled down. One table for whoever draws a
// shot and whoever plays its sound, so that it lands when it is heard to. It changes nothing in a battle.
#pragma once
#include "sound/fire.hpp"

namespace physics {

// What the usual weapon of a kind throws. How it was chosen: flight.cpp.
struct Gun {
    float speed;                                                // metres a second at the muzzle, with the full charge
    float kilos, calibre;                                       // of the shell or bullet; metres
    float drag;                                                 // against a plain shell of that calibre and weight
    float least;                                                // the share of `speed` that the smallest charge gives; 1: there is only one
    bool steep;                                                 // thrown high: a mortar
};
const Gun& gunOf(sound::Arm a);

struct Flight {
    float seconds;                                              // from muzzle to ground
    float top;                                                  // metres above the straight line between them
    float rise, fall;                                           // slopes at both ends, up and down, as metres in a metre
    float end;                                                  // metres a second when it strikes
};
Flight flightOf(sound::Arm a, float metres);
float farthest(sound::Arm a);                                   // on level ground

// Where it is after the share u (0..1) of its time: how much of the way it has gone, and metres above the straight line from
// muzzle to target. The line itself may slope: hills are low against the length of a shot.
struct Point { float along, up; };
Point pointOf(sound::Arm a, float metres, float u);

// After it has struck at a shallow angle, or on armour it could not pierce: a tracer goes on, slower and at random. Metres
// from where it struck, `ahead` along its old way, `side` to the left of it. False when it is over.
struct Bounce { float ahead, side, up; };
bool bounceOf(uint32_t hash, float since, Bounce& out);
// A turret that its own ammunition lifts off its ring: metres from there, `up` over the ground, how it has turned and how it leans.
struct Toss { float x, y, up, yaw, leanX, leanY; };
Toss tossOf(uint32_t hash, float since, float ring);            // ring: how high it sat
bool glances(sound::Arm a, float metres, uint32_t hash);        // off the ground
}  // namespace physics
