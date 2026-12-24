// The interface's typefaces, built into the program: a typewriter's (Special Elite, Apache License 2.0) and a drawing
// office's (Barlow Semi Condensed, SIL Open Font License), made by tools/map/font.py from the files in data/ui, and our own
// for titles, made by tools/ui/letters.py.
#include "text.hpp"
namespace {
const unsigned char kTypewriter[] = {
#embed "../../data/ui/type.fnt"
};
const unsigned char kSign[] = {
#embed "../../data/ui/sign.fnt"
};
const unsigned char kTitle[] = {
#embed "../../data/ui/title.fnt"
};
}
std::span<const unsigned char> Text::builtIn(int face) {
    if (face == Typewriter) return kTypewriter;
    return face == Sign ? std::span<const unsigned char>(kSign) : std::span<const unsigned char>(kTitle);
}
