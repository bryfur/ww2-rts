#include "source.hpp"
#include "less.hpp"
#include <fstream>
#include <iterator>

namespace map {
std::vector<uint8_t> readWhole(const std::string& path) {
    auto get = [](const std::string& p) { std::ifstream f(p, std::ios::binary); return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), {}); };
    std::vector<uint8_t> b = get(path), out;
    if (b.empty() && !less::restore(get(path + ".less"), out)) out.clear();
    return b.empty() ? out : b;
}
}  // namespace map

#ifndef __EMSCRIPTEN__                                  // in a browser: src/web/source.cpp
#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <filesystem>
#include <windows.h>

namespace map {
namespace {
struct Mapped : Source {
    const uint8_t* data = nullptr;
    ~Mapped() override { if (data) UnmapViewOfFile(data); }
    bool open(const std::string& path) {
        const HANDLE f = CreateFileW(std::filesystem::path(path).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, FILE_FLAG_RANDOM_ACCESS, nullptr);
        if (f == INVALID_HANDLE_VALUE) return false;
        LARGE_INTEGER n{};
        const HANDLE m = GetFileSizeEx(f, &n) && n.QuadPart > 0 ? CreateFileMappingW(f, nullptr, PAGE_READONLY, 0, 0, nullptr) : nullptr;
        if (m) data = static_cast<const uint8_t*>(MapViewOfFile(m, FILE_MAP_READ, 0, 0, 0)), CloseHandle(m);        // the view keeps both open
        CloseHandle(f);
        size_ = data ? uint64_t(n.QuadPart) : 0;
        return data;
    }
    const uint8_t* read(uint64_t at, size_t n, std::vector<uint8_t>&) const override { return at <= size_ && n <= size_ - at ? data + at : nullptr; }
};
}  // namespace
#else
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace map {
namespace {
struct Mapped : Source {
    const uint8_t* data = nullptr;
    ~Mapped() override { if (data) munmap(const_cast<uint8_t*>(data), size_); }
    bool open(const std::string& path) {
        const int fd = ::open(path.c_str(), O_RDONLY);
        struct stat st{};
        if (fd < 0) return false;
        void* m = fstat(fd, &st) || st.st_size <= 0 ? MAP_FAILED : mmap(nullptr, size_t(st.st_size), PROT_READ, MAP_PRIVATE, fd, 0);
        close(fd);
        if (m == MAP_FAILED) return false;
        data = static_cast<const uint8_t*>(m), size_ = uint64_t(st.st_size);
        madvise(m, size_, MADV_RANDOM);
        return true;
    }
    const uint8_t* read(uint64_t at, size_t n, std::vector<uint8_t>&) const override { return at <= size_ && n <= size_ - at ? data + at : nullptr; }
};
}  // namespace
#endif

std::unique_ptr<Source> openSource(const std::string& path) {
    auto m = std::make_unique<Mapped>();
    if (!m->open(path)) return nullptr;
    return m;
}
std::vector<uint8_t> readFar(const std::string& path) { return readWhole(path); }
std::vector<uint8_t> readAside(const std::string& path) { std::ifstream f(path, std::ios::binary); return std::vector<uint8_t>((std::istreambuf_iterator<char>(f)), {}); }
}  // namespace map
#endif
