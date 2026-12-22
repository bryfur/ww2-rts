// What the program has asked for and not given back, MB: what grows here with every day of a war ends it some day. For tests and --tell.
#pragma once
#include <malloc.h>

inline double memoryInUse() {
#ifdef __EMSCRIPTEN__
    return double(unsigned(mallinfo().uordblks)) / 1048576;
#elif defined(__GLIBC__)
    const auto m = mallinfo2();
    return double(m.uordblks + m.hblkhd) / 1048576;
#else
    return 0;
#endif
}
