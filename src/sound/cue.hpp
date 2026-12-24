// Sounds of the staff room, for the interface to call. Quiet, optional, and safe at any time from the main thread:
// without a sound device, before the start or after the end nothing happens.
#pragma once
#include <cstdint>

namespace sound {
enum class Cue { Paper, Pencil, Stamp, Telephone, Typewriter, Telegram, Slide, Count };      // a sheet turned; a mark on the map; an order signed; a report comes in; words just typed; the wire prints; a sheet pushed aside
void play(Cue c, float gain = 1);                               // too soon after the last of its kind, it is left out

// Great events, for whoever shows them. The music goes out over two seconds, there is a silence, then the piece that belongs to it: nobody
// gets a fanfare, a capital taken sounds as one that was lost. Once, when the picture comes up; the same again within a minute does nothing.
enum class Event : uint8_t { War, CapitalLost, CapitalTaken, Armistice, Won, Lost, Silence, Count };      // Silence: only that, for three quarters of a minute: an army is gone
void event(Event e);
void eventOver();                                               // the picture is put away: the piece goes on more softly and ends by itself

// The score; music.hpp. On or off is remembered apart from its volume.
void music(bool on);
bool music();

// Battle: fire and what it breaks. Troops: engines, horses, boots, trains. Voices: men, made by program; 0 until somebody has
// judged them by ear, and only made at the start if they are not 0 then.
enum class Bus { Battle, Ambience, Interface, Troops, Voices, Music, Count };       // kept in the settings by number: a new one comes last
void volume(Bus b, float v);                                    // 0..1, loudness as the ear judges it; 0 is off
float volume(Bus b);
void master(float v);
float master();
}  // namespace sound
