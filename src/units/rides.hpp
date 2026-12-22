// What src/physics needs to know of a model, and what it says about it, for whoever draws one.
#pragma once
#include "physics/ride.hpp"
#include "render/models.hpp"

namespace units {
// Of a model from Blender; measured once and kept. `folded`: a gun with its trail closed, hanging on a hook.
const physics::Chassis& chassisOf(const render::Pack& p, int model, bool folded = false);
// Of one built in C++, by what it is: enum Model.
physics::Chassis chassisOf(int model);
uint32_t leanOf(float nx, float ny);                            // for Instance::up and the figures' own
inline uint32_t ridesOf(const physics::Ride& r) { return render::Models::rides(r.steer, r.body.up, r.body.roll, r.body.rise); }
}  // namespace units
