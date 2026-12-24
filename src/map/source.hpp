// A file too large to be read whole, read by pieces: mapped into memory where a system can do that, fetched as wanted where it cannot.
#pragma once
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace map {

class Source {
public:
    virtual ~Source() = default;
    uint64_t size() const { return size_; }
    virtual bool far() const { return false; }  // every read is a journey: ask for what is needed now first, and for the rest later
    // `n` bytes from `at`; any thread. They lie in the file itself or, when it is not in memory, in `room`, and stay good as long as
    // both do. Waits if they have to be fetched. Null if they lie outside the file or cannot be had.
    virtual const uint8_t* read(uint64_t at, size_t n, std::vector<uint8_t>& room) const = 0;
    uint64_t size_ = 0;                         // set by openSource()
};
inline thread_local bool later = false;     // set by a thread that reads what nobody waits for: on a line to a server it lets everybody else go first
inline thread_local bool soon = false;      // with `later`: nobody waits, but the picture lacks it: before all else that nobody waits for, and not held up for long by the rest
std::unique_ptr<Source> openSource(const std::string& path);       // null if there is no such file
std::vector<uint8_t> readWhole(const std::string& path);           // a small file, or what `path`.less holds instead (map/less.hpp); empty if there is neither
std::vector<uint8_t> readFar(const std::string& path);             // the same for a file that a browser has not loaded with the page: it fetches it now, whole. Any thread; waits
std::vector<uint8_t> readAside(const std::string& path);           // a file of a megabyte at most that a browser has not loaded with the page (data/pictures); waits for it, any thread; empty if it cannot be had

}  // namespace map
