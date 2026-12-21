// Sounds of the staff room, for the interface to call. Quiet, optional, and safe at any time from the main thread:
// without a sound device, before the start or after the end nothing happens.
#pragma once

namespace sound {
enum class Cue { Paper, Pencil, Stamp, Telephone };             // a sheet turned; a mark on the map; an order signed; a report comes in
void play(Cue c, float gain = 1);                               // too soon after the last of its kind, it is left out

enum class Bus { Battle, Ambience, Interface, Count };
void volume(Bus b, float v);                                    // 0..1, loudness as the ear judges it; 0 is off
float volume(Bus b);
void master(float v);
float master();
}  // namespace sound
