// Is the folder of the map all there? tools/ports/pack writes a list into it, files.tsv: name, bytes, SHA-256. A folder without the list is taken as it is.
#pragma once
#include <functional>
#include <string>

namespace map {
// What is wrong with the folder, in words for the player; empty: nothing. Looks at names and sizes only, which takes no time.
std::string lacks(const std::string& folder);
// The same with every byte read: a minute or two. Tells of each file as it is done.
bool intact(const std::string& folder, const std::function<void(const std::string& file, const char* how)>& tell);
}
