#include "where.hpp"
#ifdef CLICKED
#include "map/whole.hpp"
#include <SDL3/SDL.h>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <vector>

namespace app {
namespace fs = std::filesystem;
namespace {
std::string ours() {                                    // where the saves are too
    char* p = SDL_GetPrefPath("", "ww2");
    std::string s = p ? p : "";
    SDL_free(p);
    return s;
}
bool pressed(const std::string& text, const char* yes, const char* no) {
    const SDL_MessageBoxButtonData b[] = {{SDL_MESSAGEBOX_BUTTON_ESCAPEKEY_DEFAULT, 0, no}, {SDL_MESSAGEBOX_BUTTON_RETURNKEY_DEFAULT, 1, yes}};
    SDL_MessageBoxData d{};
    d.flags = SDL_MESSAGEBOX_INFORMATION, d.title = "WW2", d.message = text.c_str(), d.numbuttons = 2, d.buttons = b;
    int which = 0;
    return SDL_ShowMessageBox(&d, &which) && which == 1;
}
std::string chosen() {                                  // by the system's own window for folders; empty: none
    struct Answer { std::string folder; std::atomic<bool> come{false}; } a;
    SDL_ShowOpenFolderDialog([](void* to, const char* const* files, int) { auto& r = *static_cast<Answer*>(to); if (files && files[0]) r.folder = files[0]; r.come = true; }, &a, nullptr, nullptr, false);
    while (!a.come) SDL_PumpEvents(), SDL_Delay(10);
    return fs::path(a.folder).generic_string();
}
}  // namespace

void settle(std::string& data, bool named) {
    std::error_code e;
    const std::string own = SDL_GetBasePath() ? SDL_GetBasePath() : "", kept = ours();
    std::vector<std::string> places{own + "map"};
#ifdef __APPLE__
    places[0] = own + "../../../map";                   // own: WW2.app/Contents/Resources/
#endif
    std::string shown;
    if (std::ifstream in(kept + "map.txt"); std::getline(in, shown) && !shown.empty()) places.insert(places.begin(), shown);
    places.push_back(kept + "map"), places.push_back(data);
    if (!own.empty() && !fs::exists("data/starts.tsv", e)) fs::current_path(own, e);
    if (named) return;
    data = kept + "map";
    for (auto& p : places) if (fs::exists(p + "/europe.map", e)) { data = p; return; }
}

bool askForMap(std::string& data) {
    if (map::lacks(data).empty()) return true;
    std::error_code e;
    if (!SDL_Init(SDL_INIT_VIDEO)) return false;
    for (std::string at = data; ; at = chosen()) {
        if (at.empty()) return false;
        if (const std::string inner = at + "/map"; !fs::exists(at + "/europe.map", e) && fs::exists(inner + "/europe.map", e)) at = inner;     // the folder around it
        const std::string why = map::lacks(at);
        if (why.empty()) { data = at, std::ofstream(ours() + "map.txt") << at << "\n"; return true; }
        const std::string text = fs::exists(at + "/europe.map", e) ? "The map in\n" + at + "\nis not whole.\n\n" + why : "The map is not here yet.\n\nIt is a folder named \"map\" that comes apart from the game.\nPut it beside the program, or choose the folder where it is.";
        if (!pressed(text, "Choose...", "Quit")) return false;
    }
}
}  // namespace app
#endif
