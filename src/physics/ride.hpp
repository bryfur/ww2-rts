// How a vehicle, a gun or a cart stands on the ground: on its own wheels or tracks, its body on springs that answer to bumps,
// braking and its own gun. All of it follows from where it is and what happened to it in the last two seconds, so that the
// same moment always looks the same, whoever comes to look at it.
#pragma once
#include <cmath>
#include <cstddef>
#include <functional>
#include <span>

namespace physics {

// What it stands on, in metres from its middle; x ahead, y to the left.
struct Chassis {
    float front = 1.6f, rear = -1.6f;                           // the foremost and rearmost points that bear on the ground
    float half = 0.9f;                                          // from the middle to the middle of a wheel or track
    float wide = 1.1f, ahead = 2.4f, behind = -2.4f;            // the whole of it: half its width, and how far it reaches
    float hitch = -2.4f;                                        // where a trailer hangs on; of a trailer itself, where it hangs from (ahead)
    float tall = 1.6f;                                          // the middle of its weight is at about a third of that
    bool tracks = false, steers = false;                        // steers: by its front wheels
    float beat = 1.1f, calm = 0.30f;                            // swings a second of its body, and how soon they die (1: at once)
    float tonnes = 5;
};

struct Lean { float up = 0, roll = 0, rise = 0; };              // radians nose up and left side up; metres
struct Stand {
    float z = 0;                                                // of its origin
    float nx = 0, ny = 0;                                       // the lean of what bears on the ground: its normal's east and north
    Lean lean;                                                  // the same, along its own axes
};
struct Pose { float x, y, yaw; };
using Height = std::function<float(float x, float y)>;          // of the ground as it is drawn

// Resting on what is highest under it, touching with as much as it can. `size`: how much larger than life it is drawn.
Stand standOf(const Chassis& c, const Pose& p, float size, const Height& ground);

// ---- On its springs ---------------------------------------------------------------------------------------------
// Pushes in the last seconds: `ago` seconds since it began, `lasts`, and how hard, metres a second in a second, ahead and to
// the left. A stop is a push backwards. The firing of its gun is a kick: it has no length.
struct Push { float ago, lasts, ahead, left; };
struct Kick { float ago, ahead, left; };                        // metres a second that it gives the whole vehicle
Lean swing(const Chassis& c, std::span<const Push> pushes, std::span<const Kick> kicks);
float kickOf(float calibre, float speed, float kilos, float tonnes);       // of its gun: metres a second

// The body follows the wheels late and swings past them: how it leans against what stands on the ground. was[k]: how that stood
// kAgo[k] seconds ago; was[0] is now.
constexpr float kAgo[] = {0, 0.10f, 0.22f, 0.38f, 0.60f};
constexpr size_t kLooks = sizeof kAgo / sizeof *kAgo;
Lean follow(const Chassis& c, std::span<const Lean> was);

// ---- On its way ---------------------------------------------------------------------------------------------------
// The angle of the front wheels, to the left, on a way that turns by `turn` radians in `metres`.
float steerOf(const Chassis& c, float turn, float metres);
// A trailer hangs on its hitch. `hook`: where that is; `own`: about where it would stand, from its way. Its wheels follow, its
// pole points at the hook.
Pose drawn(const Chassis& trailer, Pose own, float hookX, float hookY, float size);
inline Pose hookOf(const Chassis& c, const Pose& p, float size) { return {p.x + std::cos(p.yaw) * c.hitch * size, p.y + std::sin(p.yaw) * c.hitch * size, p.yaw}; }

// All of that together. `where`: its place and heading `ago` seconds ago on the screen, below 0 in time to come. `springs`: false
// from far away, where nobody would see them.
struct Ride { Stand stand; Lean body; float steer = 0; };       // body: against what stands on the ground
Ride rideOf(const Chassis& c, const std::function<Pose(float ago)>& where, float size, const Height& ground, std::span<const Push> pushes, std::span<const Kick> kicks, bool springs);

// Speeding up and slowing down. Of a way made in the time 0..1 at an even pace this gives the share made at u when it begins or
// ends at rest: `up` and `down` are the shares of the time it takes for that.
float eased(float u, float up, float down);
float easedPace(float u, float up, float down);                 // and how fast it is then, against the mean
}  // namespace physics
