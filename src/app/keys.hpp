// The keys, and what each is for. The rest of the program knows the usual ones only; what the player has put elsewhere is
// turned into them as it comes in, in one place (main.cpp).
#pragma once
#include <SDL3/SDL.h>
#include <initializer_list>

namespace app {

class Keys {
public:
    enum Does { Forward, Backward, Left, Right, TurnLeft, TurnRight, LeanUp, LeanDown, Pause, Lock, Next, There, Back, Move, Attack, Hold, FallBack, Release, Centre, Europe, Plans, Papers, Colours, Music, kAll };
    struct Key { const char* name; const char* id; SDL_Keycode usual; };
    static const Key& of(int i) {
        static const Key all[kAll] = {
            {"Forward", "forward", SDLK_W}, {"Back", "backward", SDLK_S}, {"Left", "left", SDLK_A}, {"Right", "right", SDLK_D}, {"Turn left", "turnleft", SDLK_Q},
            {"Turn right (held); economy", "turnright", SDLK_E}, {"Lean back", "leanup", SDLK_R}, {"Lean forward", "leandown", SDLK_F},
            {"Stop the clock", "pause", SDLK_SPACE}, {"Lock its pace", "lock", SDLK_K}, {"On to the next event", "next", SDLK_N}, {"Go to the call", "there", SDLK_G}, {"Back again", "back", SDLK_Z},
            {"Move", "move", SDLK_M}, {"Attack", "attack", SDLK_T}, {"Hold", "hold", SDLK_H}, {"Fall back", "fallback", SDLK_B}, {"Release", "release", SDLK_L},
            {"To the units chosen", "centre", SDLK_C}, {"To the front; all of Europe", "europe", SDLK_HOME}, {"Plans of the others", "plans", SDLK_O}, {"Papers on and off", "papers", SDLK_TAB}, {"Country colours", "colours", SDLK_P}, {"Music on and off", "music", SDLK_V}};
        return all[i];
    }
    Keys() { usual(); }
    void usual() { for (int i = 0; i < kAll; ++i) now[i] = of(i).usual; }
    // The key the program knows for the one that was pressed. A usual key whose work has gone elsewhere does nothing.
    SDL_Keycode known(SDL_Keycode pressed) const {
        for (int i = 0; i < kAll; ++i) if (now[i] == pressed) return of(i).usual;
        for (int i = 0; i < kAll; ++i) if (of(i).usual == pressed) return SDLK_UNKNOWN;
        return pressed;
    }
    // Puts it there; whatever had that key gets the old one in exchange.
    void put(int does, SDL_Keycode k) {
        for (int i = 0; i < kAll; ++i) if (now[i] == k) now[i] = now[does];
        now[does] = k;
    }
    bool down(int does, const bool* state) const { const SDL_Scancode c = SDL_GetScancodeFromKey(now[does], nullptr); return c != SDL_SCANCODE_UNKNOWN && state[c]; }
    // Escape, Return, digits and the like have fixed work.
    static bool free(SDL_Keycode k) {
        for (SDL_Keycode f : {SDLK_ESCAPE, SDLK_RETURN, SDLK_BACKSPACE, SDLK_DELETE, SDLK_F1, SDLK_F11, SDLK_LSHIFT, SDLK_RSHIFT, SDLK_LCTRL, SDLK_RCTRL, SDLK_LALT, SDLK_RALT, SDLK_LGUI, SDLK_RGUI, SDLK_PLUS, SDLK_MINUS, SDLK_EQUALS, SDLK_UP, SDLK_DOWN, SDLK_LEFT, SDLK_RIGHT}) if (k == f) return false;
        return k != SDLK_UNKNOWN && !(k >= SDLK_0 && k <= SDLK_9);
    }
    SDL_Keycode now[kAll];
};

}  // namespace app
