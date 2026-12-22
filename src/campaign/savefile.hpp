// One file for a whole game: a header a list can be made from without reading the rest, then parts, each with its length
// and hash. Who makes a part knows what is in it (Campaign::save, Economy::save, Battle::save); the file does not.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace savefile {

constexpr uint32_t kVersion = 1;                                // of the container; every part has a version of its own

struct Part { std::string name; std::vector<uint8_t> bytes; };  // "theatre", "economy", "battle:Mokra", "battle:sector 3", ...
struct Header {
    uint32_t version = kVersion;
    std::string commit;                                         // of the program that wrote it
    int64_t minutes = 0;                                        // of the war, since midnight, 1 September 1939
    int64_t written = 0;                                        // seconds since 1970, from the caller: nothing here reads a clock
    std::string line;                                           // for the list: "17 September 1939, before Warsaw"
    std::vector<std::pair<std::string, uint64_t>> parts;        // names and sizes; filled in by write()
};
struct File {
    Header head;
    std::vector<Part> parts;
    const Part* find(const std::string& name) const;            // null when there is none
};

// Under a new name first, then renamed over the old one: a full disk or a crash never costs the last good save.
bool write(const std::string& path, const File& f, std::string& error);
// All or nothing: a file that is cut short, damaged or from a newer program leaves `f` alone. `error` says which.
bool read(const std::string& path, File& f, std::string& error);
bool peek(const std::string& path, Header& h, std::string& error);                      // only the header, checked by its own hash

std::vector<uint8_t> pack(const File& f);
bool unpack(const std::vector<uint8_t>& bytes, File& f, std::string& error);
uint64_t hash(const uint8_t* p, size_t n);

}  // namespace savefile
