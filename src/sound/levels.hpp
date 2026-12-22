// Small sums that the director's files share.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sound {
inline float gain(float db) { return std::pow(10.0f, db / 20); }
inline float smooth(float a, float b, float x) { float t = std::clamp((x - a) / (b - a), 0.0f, 1.0f); return t * t * (3 - 2 * t); }
inline uint32_t mixed(uint64_t v) { v ^= v >> 30, v *= 0xbf58476d1ce4e5b9ull, v ^= v >> 27, v *= 0x94d049bb133111ebull; return uint32_t(v ^ v >> 31); }
// Names of loops: a kind of thing above, which one of them below.
enum : uint64_t { kAmbientId = 1ull << 60, kRumbleId = 2ull << 60, kWingId = 3ull << 60, kFireId = 4ull << 60, kPlaneId = 5ull << 60, kTroopId = 6ull << 60, kTrainId = 7ull << 60, kSongId = 8ull << 60, kShipId = 9ull << 60, kMachineId = 10ull << 60 };
}  // namespace sound
