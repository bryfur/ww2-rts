// A Mac gives a thread 512 KB of stack unless it is asked for more, and std::thread has no way to ask; Linux gives 8 MB, and we have written for that. So every
// thread of the program that says nothing of its own gets as much here. Only what is touched takes memory. (Windows: the linker is told, CMakeLists.txt.) Part of every program there, not of a library.
#include <dlfcn.h>
#include <pthread.h>

extern "C" int pthread_create(pthread_t* t, const pthread_attr_t* a, void* (*f)(void*), void* x) {        // ours is found before the system's
    static const auto real = reinterpret_cast<decltype(&pthread_create)>(dlsym(RTLD_NEXT, "pthread_create"));
    if (a) return real(t, a, f, x);
    pthread_attr_t more;
    pthread_attr_init(&more), pthread_attr_setstacksize(&more, 8 << 20);
    const int r = real(t, &more, f, x);
    pthread_attr_destroy(&more);
    return r;
}
