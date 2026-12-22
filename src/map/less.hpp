// The map's tables in fewer bytes, for a browser that has to fetch them: turned round so that zstd finds more in them, and back again to
// the very same bytes. src/web/main_less.cpp writes them, readWhole() and the Source of src/web/source.cpp read them.
#pragma once
#include <cstdint>
#include <string>
#include <vector>

namespace map::less {
using Bytes = std::vector<uint8_t>;
// A sorted index: rows of `words` 32-bit words that begin with a key and a place of 64 bits each; where the words of `sizes` (bits) say how
// long the thing is, the next one's place follows. at, whole: where the index lies in its file, and how long that is.
Bytes packIndex(const uint8_t* rows, size_t bytes, uint32_t words, uint32_t sizes, uint64_t at, uint64_t whole);
Bytes packVectors(const Bytes& file);                   // europe.vec
// False if it is not one of ours or damaged. For an index, at and whole must be right too.
bool restore(const Bytes& packed, Bytes& out, uint64_t at = 0, uint64_t whole = 0);
}  // namespace map::less
