// The drawings of weapons and ships of his own: every number of one moves a line of it. blueprint.cpp draws them; src/ui/arsenal.cpp and yards.cpp show them, and so does the page of a programme.
#pragma once
#include <array>
#include <string>

namespace ui {
struct Outline {
    enum Kind { Tank, Plane, Ship } kind = Tank;
    // Tank: metres and millimetres. Plane, Ship: as named beside them.
    enum T { Length, Height, Width, Ring, Barrel, Calibre, Front, Side, Slope, Turret, Gear, Tonnes };
    enum P { Span, Body, Wing, Engines, Power, Guns, Bombs, Tanks, Armour, Jet };
    enum S { Long, Beam, Tons, What, Turrets, PerTurret, Bore, Belt, Flak, Funnels, Deck, Tubes };          // What: arsenal::ShipKind, or one of these two
    enum { Craft = 7, Steamer = 8 };                            // what is built in rows: arsenal::Data::small, in its order
    std::array<float, 12> v{};
    std::string text() const;                                   // "own:0:5.4:2.4:..."
    static Outline read(const std::string& s);
    void follow(const Outline& to, float share);                // a part of the way there: so that one sees what a choice changes
};
}  // namespace ui
