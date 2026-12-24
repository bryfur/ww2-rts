#include "self.hpp"
#if defined(__APPLE__)
#include <mach-o/dyld.h>
#include <string>
#elif defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <string>
#endif

std::filesystem::path map::self() {
    std::error_code e;
#if defined(__APPLE__)
    uint32_t n = 0;
    _NSGetExecutablePath(nullptr, &n);                  // says how much room it needs
    std::string s(n, '\0');
    if (_NSGetExecutablePath(s.data(), &n)) return {};
    return std::filesystem::canonical(s.c_str(), e);
#elif defined(_WIN32)
    std::wstring s(32768, L'\0');                       // the longest there is
    s.resize(GetModuleFileNameW(nullptr, s.data(), DWORD(s.size())));
    return s;
#else
    return std::filesystem::read_symlink("/proc/self/exe", e);
#endif
}
