// The emblem of every country, all in one hand: its colours on a round field in a ring, and where it has one a device from our own
// lettering (tools/ui/letters.py, from U+E000). The colours are those of the states' flags at the time, muted as print on paper is.
// Nobody's party sign: Germany has an eagle of our own drawing on white, Italy its green, white and red with the shield of Savoy.
#include "calendar.hpp"
#include "kin.hpp"
#include "paint.hpp"

namespace ui {
int Paint::today = calendar::dayOf(1939, 9, 1);

namespace {
enum Cut { Plain, Upright, Lying, Halves, North, Union, Broad, Short, Wedge, Cross, Narrow, Shield };       // as in shaders/text.frag, kind 10
constexpr uint32_t kWhite = rgb(0xece5d3), kBlack = rgb(0x2b2825), kGold = rgb(0xd9a531), kScarlet = rgb(0xb52f2a), kNavy = rgb(0x27416f), kSky = rgb(0x4f7fb0), kGreen = rgb(0x3f6f47), kRim = rgb(0x2b2520);
struct Emblem { const char* name; Cut cut; uint32_t a, b, c; const char* device; uint32_t ink; float size, dy; };
constexpr const char *kEagle = "\ue000", *kStar = "\ue001", *kCrescent = "\ue002", *kHarp = "\ue003", *kCrown = "\ue004", *kLeaves = "\ue005", *kSeven = "\ue006", *kSunStar = "\ue007";
const Emblem kAll[] = {
    {"Germany", Plain, rgb(0xe9e0c8), 0, 0, kEagle, kBlack, 1.42f, 0},
    {"France", Upright, kNavy, kWhite, kScarlet},
    {"United Kingdom", Union, kNavy, kWhite, kScarlet},
    {"Soviet Union", Plain, rgb(0xa92620), 0, 0, kStar, kGold, 1.18f, 0},
    {"Italy", Upright, kGreen, kWhite, kScarlet},
    {"Spain", Broad, kScarlet, kGold, 0},
    {"Spain, the Republic", Lying, kScarlet, kGold, rgb(0x5b3a5f)},
    {"Poland", Halves, kWhite, kScarlet, 0},
    {"Belgium", Upright, kBlack, kGold, kScarlet},
    {"Netherlands", Lying, kScarlet, kWhite, kNavy},
    {"Luxembourg", Lying, kScarlet, kWhite, kSky},
    {"Denmark", North, kScarlet, kWhite, kWhite},
    {"Norway", North, kScarlet, kWhite, kNavy},
    {"Sweden", North, kSky, kGold, kGold},
    {"Finland", North, kWhite, kNavy, kNavy},
    {"Iceland", North, kNavy, kWhite, kScarlet},
    {"Estonia", Lying, kSky, kBlack, kWhite},
    {"Latvia", Narrow, rgb(0x7a2430), kWhite, 0},
    {"Lithuania", Lying, kGold, kGreen, kScarlet},
    {"Czechoslovakia", Wedge, kWhite, kScarlet, kNavy},
    {"Slovakia", Lying, kWhite, kNavy, kScarlet},
    {"Austria", Lying, kScarlet, kWhite, kScarlet},
    {"Hungary", Lying, kScarlet, kWhite, kGreen},
    {"Romania", Upright, kNavy, kGold, kScarlet},
    {"Yugoslavia", Lying, kNavy, kWhite, kScarlet},
    {"Bulgaria", Lying, kWhite, kGreen, kScarlet},
    {"Greece", Cross, kSky, kWhite, 0},
    {"Albania", Plain, kScarlet, 0, 0, kEagle, kBlack, 1.42f, 0},
    {"Turkey", Plain, kScarlet, 0, 0, kCrescent, kWhite, 1.25f, 0},
    {"Switzerland", Short, kScarlet, kWhite, 0},
    {"Portugal", Upright, kGreen, kScarlet, kScarlet, nullptr, 0, 0, 0},
    {"Ireland", Upright, kGreen, kWhite, rgb(0xc9822f), nullptr, 0, 0, 0},
    {"Danzig", Plain, kScarlet, 0, 0, kCrown, kGold, 1.05f, 0},
    {"Iran", Lying, kGreen, kWhite, kScarlet},
    {"United States", Plain, kNavy, 0, 0, kStar, kWhite, 1.18f, 0},
    {"Japan", Plain, kWhite, 0, 0},                             // and the disc, below
    {"China", Plain, kScarlet, 0, 0},                           // the flag of the Republic since 1928: red, and the white sun in its blue corner, below
    {"Communist China", Plain, rgb(0xa92620), 0, 0, kStar, kGold, 1.0f, 0},
    {"Brazil", Plain, kGreen, 0, 0},                            // gold and blue, below
    {"Argentina", Lying, kSky, kWhite, kSky},                   // and the sun of May
    {"Mexico", Upright, kGreen, kWhite, kScarlet, kEagle, rgb(0x6b5134), 0.72f, 0},
    {"Peru", Upright, kScarlet, kWhite, kScarlet},
    {"Colombia", Lying, kGold, kNavy, kScarlet},
    {"Bolivia", Lying, kScarlet, kGold, kGreen},
    {"Canada", Plain, kScarlet, 0, 0, kLeaves, kGreen, 1.18f, 0.02f},       // the Red Ensign, and on silver the three green leaves of the arms of 1921
    {"Australia", Plain, kNavy, 0, 0},                          // the star of the Commonwealth and the Southern Cross, below
    {"New Zealand", Plain, kNavy, 0, 0},                        // its four stars, red on white
    {"British India", Plain, rgb(0x35588a), 0, 0, kSunStar, kGold, 1.30f, 0},          // the Star of India on the Viceroy's blue
    {"South Africa", Lying, rgb(0xc9822f), kWhite, kNavy},
};
const Emblem* find(const std::string& name) { for (auto& e : kAll) if (name == e.name) return &e; return nullptr; }
}  // namespace

bool Paint::known(const std::string& name) { return find(kin::of(name)); }
void Paint::emblem(float x, float y, float r, const std::string& country, float a) {
    int day = today;
    const std::string& like = kin::of(country, day);
    const Emblem* e = find(like == "Spain" && day < calendar::dayOf(1939, 4, 1) ? "Spain, the Republic" : like);
    if (!e) {                                                   // a country nobody has drawn one for: its first letter
        t.badge(x, y, r, Plain, alpha(rgb(0x8c8470), a), kWhite, kWhite, kRim);
        if (!country.empty()) head(x, y + r * 0.42f, country.substr(0, 1), r * 1.2f / s, alpha(kWhite, a), Centre);
        return;
    }
    t.badge(x, y, r, e->cut, alpha(e->a, a), e->b, e->c, kRim);
    if (country == "Japan") t.disc(x, y, r * 0.50f, alpha(kScarlet, a), 0);
    if (country == "China") t.disc(x - r * 0.26f, y - r * 0.24f, r * 0.58f, alpha(kNavy, a), 0), t.disc(x - r * 0.26f, y - r * 0.24f, r * 0.27f, alpha(kWhite, a), 0);
    if (country == "Brazil") t.disc(x, y, r * 0.66f, alpha(kGold, a), 0), t.disc(x, y, r * 0.38f, alpha(kNavy, a), 0);
    if (country == "Argentina") t.disc(x, y, r * 0.24f, alpha(kGold, a), 0);
    if (country == "Canada") t.disc(x, y, r * 0.72f, alpha(kWhite, a), 0);
    auto star = [&](float dx, float dy, float size, const char* what, uint32_t ink) { size *= r, t.add(x + dx * r - size / 2, y + dy * r + size * 0.35f, what, {size, alpha(ink, a), 0, 0, Text::Title}); };
    static constexpr float kCross[4][2] = {{0.34f, 0.56f}, {0.10f, -0.06f}, {0.34f, -0.58f}, {0.62f, -0.18f}};
    if (country == "Australia") { star(-0.36f, 0.06f, 0.86f, kSeven, kWhite), star(0.47f, 0.18f, 0.20f, kStar, kWhite); for (auto& c : kCross) star(c[0], c[1], 0.36f, kSeven, kWhite); }
    if (country == "New Zealand") for (auto& c : kCross) star(c[0] * 1.15f - 0.38f, c[1], 0.62f, kStar, kWhite), star(c[0] * 1.15f - 0.38f, c[1], 0.38f, kStar, kScarlet);
    if (e->device) {
        const float size = r * e->size;
        t.add(x - size / 2, y + size * 0.35f + e->dy * r, e->device, {size, alpha(e->ink, a), 0, 0, Text::Title});
    }
}
}  // namespace ui
