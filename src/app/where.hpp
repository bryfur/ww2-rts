// Started by a click, a program has no folder to run in, no variables, and nobody who reads what it prints. So the game's own files (data/) lie in the program's
// folder, on a Mac inside WW2.app; the map is a folder "map" beside the program or beside the saves, or one that the player has shown us once. On Linux nobody asks this.
#pragma once
#if defined(__APPLE__) || defined(_WIN32)
#define CLICKED
#include <string>

namespace app {
void settle(std::string& data, bool named);             // goes to the game's files, and finds the map unless somebody has named its folder
bool askForMap(std::string& data);                      // true if the map is there and whole; else asks for it, until it is or he gives up
}
#endif
