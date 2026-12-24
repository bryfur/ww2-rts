// What the program has asked for and not given back, MB: what grows here with every day of a war ends it some day. For tests and --tell.
#pragma once
#if defined(__APPLE__)
#include <malloc/malloc.h>
#else
#include <malloc.h>
#endif

inline double memoryInUse() {
#if defined(__EMSCRIPTEN__)
    return double(unsigned(mallinfo().uordblks)) / 1048576;
#elif defined(__GLIBC__)
    const auto m = mallinfo2();
    return double(m.uordblks + m.hblkhd) / 1048576;
#elif defined(__APPLE__)
    malloc_statistics_t m;
    malloc_zone_statistics(nullptr, &m);                // of all zones together
    return double(m.size_in_use) / 1048576;
#else
    return 0;
#endif
}
