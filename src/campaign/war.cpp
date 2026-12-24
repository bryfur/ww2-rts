#include "war.hpp"

namespace battlefield {
using namespace campaign;
namespace {
void put(savefile::File& f, const char* name, uint32_t v) { f.parts.push_back({name, {uint8_t(v), uint8_t(v >> 8), uint8_t(v >> 16), uint8_t(v >> 24)}}); }
bool number(const savefile::File& f, const char* name, int& v) {
    const auto* p = f.find(name);
    if (!p || p->bytes.size() != 4) return false;
    v = int(uint32_t(p->bytes[0]) | uint32_t(p->bytes[1]) << 8 | uint32_t(p->bytes[2]) << 16 | uint32_t(p->bytes[3]) << 24);
    return true;
}
std::string text(const savefile::File& f, const char* name) { const auto* p = f.find(name); return p ? std::string(p->bytes.begin(), p->bytes.end()) : ""; }
}  // namespace

std::unique_ptr<War> begin(map::World& world, const Files& files, const Ground& base, const Asked& a, const War* like, std::string& error) {
    auto w = std::make_unique<War>();
    w->start = a.start, w->country = a.country;
    if (like && like->same(a.start, a.country) && like->ground->size() == base.size()) {       // not from a war on the other ground: Theatre::read
        w->ground = like->ground, w->layout = like->layout, w->first = like->first;
        w->campaign = std::make_unique<Campaign>(*like->campaign);      // for what is not in the bytes: the files behind its economy, its fleets, its governments
        if (!w->campaign->load(*w->first)) return error = "the war cannot be begun again", nullptr;
    } else {
        w->campaign = std::make_unique<Campaign>();
        if (!readStart(files, world, std::make_shared<Ground>(base), *w->campaign, error, w->notes, a.start, a.country)) return nullptr;
        w->ground = w->campaign->ground;
        if (a.seed) w->campaign->seed = a.seed;
        auto layout = std::make_shared<Layout>();
        std::string why;
        if (readLayout(files.oob, *w->campaign, *layout, why)) w->layout = std::move(layout);
        else w->notes.push_back("no company battles out of the war: " + why);
    }
    w->campaign->companies = a.companies;
    if (!w->first) w->first = std::make_shared<const std::vector<uint8_t>>(w->campaign->save());
    if (w->layout) w->fights = std::make_unique<Fights>(world, *w->layout);
    w->seconds = (w->campaign->start * 60 + 45) * 60;       // Game::eve
    w->eve = !w->campaign->timeline.empty() && w->campaign->nations[w->campaign->player].name == "Germany";      // a start in peace has no battle on the table, nor has another country's war
    return w;
}

bool ready(Campaign& c, const Files& files, const Far& far, std::vector<std::string>& notes) {
    if (c.atlas) return true;
    if (!far.ground || !far.globe || !c.farLand) return false;
    c.farSky = far.sky;
    lay(c, *far.ground, *far.globe, c.start / 24, files.own + "/../world", notes);
    return true;
}

std::unique_ptr<War> open(map::World& world, const Files& files, const Ground& base, const savefile::File& f, const War* like, std::string& error, const std::function<const Far*()>& far) {
    const auto* bytes = f.find("theatre");
    int seconds = 0;
    if (!bytes) return error = "the file holds no saved war", nullptr;
    if (!number(f, "clock", seconds)) return error = "it has no clock", nullptr;
    auto w = begin(world, files, base, {text(f, "start"), text(f, "country"), 0, false}, like, error);
    if (!w) return nullptr;
    Campaign& c = *w->campaign;
    const int32_t start = c.start;
    const uint8_t player = c.player;
    // Fought on Asia's squares too: they are needed before it can be read.
    if (f.find("asia")) if (const Far* q = c.atlas || !far ? nullptr : far(); !c.atlas && !(q && ready(c, files, *q, w->notes)))
        return error = "in this war East Asia is fought on a map of its own, and here that map is missing (asia.map in the game's data folder)", nullptr;
    if (!c.load(bytes->bytes)) return error = c.unfit.empty() ? "it is from another version" : c.unfit, nullptr;
    if (c.start != start || (c.player != player && std::none_of(c.splits.begin(), c.splits.end(), [&](auto& s) { return s.half[0] == player && s.half[1] == c.player; }))) return error = "its war is not the one it says it is", nullptr;       // the bytes of one start on the ground of another
    // The war is brought up to an hour ahead of the clock, and never lies behind it.
    if (seconds / 3600 > c.hour + 1 || seconds / 3600 < c.hour - 2) return error = "its clock and its war are apart", nullptr;
    if (w->fights ? !w->fights->load(f) : std::any_of(f.parts.begin(), f.parts.end(), [](auto& p) { return p.name.rfind("fight:", 0) == 0; })) return error = "its battles cannot be read", nullptr;
    w->seconds = seconds, w->eve = f.find("eve") != nullptr, w->table = 0;
    if (int id = 0; number(f, "table", id) && w->fights && w->fights->find(id)) w->table = id;
    return w;
}

void save(const War& w, savefile::File& f) {
    f.parts.push_back({"theatre", w.campaign->save()});
    if (w.fights) w.fights->save(f);
    if (w.campaign->awake()) put(f, "asia", 1);              // open() has to know it beforehand
    if (!w.start.empty()) f.parts.push_back({"start", {w.start.begin(), w.start.end()}});
    if (!w.country.empty()) f.parts.push_back({"country", {w.country.begin(), w.country.end()}});
    put(f, "clock", uint32_t(w.seconds));
    if (w.table > 0) put(f, "table", uint32_t(w.table));
    if (w.eve) f.parts.push_back({"eve", {1}});
}
}  // namespace battlefield
