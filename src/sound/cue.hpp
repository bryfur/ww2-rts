// Sounds of the staff room, for the interface to call. Quiet, optional, and safe at any time from the main thread:
// without a sound device, before the start or after the end nothing happens.
#pragma once

namespace sound {
enum class Cue { Paper, Pencil, Stamp, Telephone, Typewriter, Telegram, Slide, Count };      // a sheet turned; a mark on the map; an order signed; a report comes in; words just typed; the wire prints; a sheet pushed aside
void play(Cue c, float gain = 1);                               // too soon after the last of its kind, it is left out

// Battle: fire and what it breaks. Troops: engines, horses, boots, trains. Voices: men, made by program; 0 until somebody has
// judged them by ear, and only made at the start if they are not 0 then.
enum class Bus { Battle, Ambience, Interface, Troops, Voices, Count };
void volume(Bus b, float v);                                    // 0..1, loudness as the ear judges it; 0 is off
float volume(Bus b);
void master(float v);
float master();
}  // namespace sound
