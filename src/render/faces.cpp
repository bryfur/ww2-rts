// The interface's two typefaces, built into the program: a typewriter's (Special Elite, Apache License 2.0) and a drawing
// office's (Barlow Semi Condensed, SIL Open Font License). Made by tools/map/font.py from the files in data/ui.
#include "text.hpp"
namespace {
const unsigned char kTypewriter[] = {
#embed "../../data/ui/type.fnt"
};
const unsigned char kSign[] = {
#embed "../../data/ui/sign.fnt"
};
}
std::span<const unsigned char> Text::builtIn(int face) { return face == Typewriter ? std::span<const unsigned char>(kTypewriter) : std::span<const unsigned char>(kSign); }
