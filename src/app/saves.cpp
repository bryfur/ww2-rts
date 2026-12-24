// Whole games on disk, and beginning one anew. Every layer writes what it owns as a part of one file; see savefile.hpp.
#include "campaign/campaign.hpp"
#include "campaign/savefile.hpp"
#include "game.hpp"
#include <SDL3/SDL.h>
#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>

namespace app {
namespace fs = std::filesystem;

// $WW2_SAVES, else where this system keeps such files. Empty in a scripted game that names no place: tests leave no saves behind.
std::string Game::folder() const {
    if (const char* at = std::getenv("WW2_SAVES")) return at;
    if (trace) return "";
    char* p = SDL_GetPrefPath("", "ww2");
    std::string s = p ? std::string(p) + "saves" : "";
    SDL_free(p);
    return s;
}

std::vector<Game::Saved> Game::saved() const {
    std::vector<Saved> out;
    std::error_code e;
    if (folder().empty()) return out;
    for (auto& f : fs::directory_iterator(folder(), e)) {
        savefile::Header h;
        std::string error;
        if (f.path().extension() == ".war" && savefile::peek(f.path().string(), h, error)) out.push_back({f.path().generic_string(), h.line, h.minutes, h.written});
    }
    std::sort(out.begin(), out.end(), [](const Saved& a, const Saved& b) { return a.written != b.written ? a.written > b.written : a.path > b.path; });
    return out;
}

bool Game::save(const std::string& name, const std::string& line, std::string& error) {
    const std::string dir = folder();
    if (dir.empty()) return error = "nowhere to save", false;
    std::error_code e;
    fs::create_directories(dir, e);
    savefile::File f;
    f.head.minutes = int64_t(minutes()), f.head.line = line;
    f.head.written = std::chrono::duration_cast<std::chrono::seconds>(std::chrono::system_clock::now().time_since_epoch()).count();
    for (Layer* l : layers) l->save(*this, f);
    if (!savefile::write(dir + "/" + name + ".war", f, error)) return false;
    report("saved " + name);
    return true;
}

bool Game::open(const Opening& o, std::string& error) {
    for (size_t i = layers.size(); i-- > 0;) if (!layers[i]->read(*this, o, error)) {
        for (Layer* l : layers) l->drop(*this);
        return false;
    }
    ++wars, leave(), wipe();
    for (size_t i = layers.size(); i-- > 0;) layers[i]->take(*this, o);
    paused = true;
    return true;
}
// Of the player's own settings and of what the graphics card holds nothing is touched.
void Game::wipe() {
    stopped_ = -1, stopAt = 0, squadron = -1, focus = -1, takeOver = -1, handOver = false, pointed = hovered = -1, loading = false, sheet = false, place.clear(), look = {};
    fights.clear(), commands.clear(), papers.clear(), answers.clear(), formations.clear(), selected.clear();
    counters.clear(), seaCounters.clear(), marks.clear(), others.clear(), drawn.clear(), heard.clear();
    stands.clear(), table_ = false, transports.clear(), vessels.clear(), things.clear(), embers.clear(), blown.clear(), tracks.clear();
}
bool Game::load(const std::string& path, std::string& error) {
    savefile::File f;
    if (!savefile::read(path, f, error)) return false;
    if (!f.find("theatre")) return error = "the file holds no saved war", false;
    if (!open({"", "", &f}, error)) return false;
    report("loaded, " + std::to_string(int(minutes()) - begins));
    return true;
}
bool Game::newWar(std::string* error) {
    std::string why;
    if (!open({start, country, nullptr}, why)) {
        report("no new war: " + why);
        if (error) *error = why;
        return false;
    }
    report("new war");
    return true;
}
}  // namespace app
