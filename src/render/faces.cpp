// The interface's typefaces, built into the program: a typewriter's (Special Elite, Apache License 2.0), a drawing office's (Barlow Semi
// Condensed, SIL Open Font License) and a newspaper's (Libre Caslon Condensed, SIL Open Font License), bold for headlines and lighter for text.
// Made by tools/map/font.py from the files in data/ui. Our own for titles is made by tools/ui/letters.py.
#include "text.hpp"
namespace {
const unsigned char kTypewriter[] = {
#embed "../../data/ui/type.fnt"
};
const unsigned char kSign[] = {
#embed "../../data/ui/sign.fnt"
};
const unsigned char kHeadline[] = {
#embed "../../data/ui/headline.fnt"
};
const unsigned char kPrint[] = {
#embed "../../data/ui/print.fnt"
};
const unsigned char kTitle[] = {
// 137 characters: say the number here whenever letters.py has written the file anew, for the compiler's cache does not look into what is embedded.
#embed "../../data/ui/title.fnt"
};
}
std::span<const unsigned char> Text::builtIn(int face) {
    if (face == Typewriter) return kTypewriter;
    if (face == Title) return kTitle;
    return face == Sign ? std::span<const unsigned char>(kSign) : face == Headline ? std::span<const unsigned char>(kHeadline) : std::span<const unsigned char>(kPrint);
}
