#pragma once
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if __has_include(<execinfo.h>)
#include <csignal>
#include <execinfo.h>
#include <sys/time.h>
#include <unistd.h>
#endif

namespace {
// A look at the stack a hundred times a second of computing. For the programs that say where the time goes: addresses for addr2line -Cfe out/PROGRAM.
constexpr int kLooks = 20000, kDeep = 24;
void* stacks[kLooks][kDeep];
int deep[kLooks], looks = 0;
#if __has_include(<execinfo.h>)
void look(int) { if (looks < kLooks) deep[looks] = backtrace(stacks[looks], kDeep), ++looks; }
void watch(bool on, int micros = 10000) {
    void* warm[4];
    backtrace(warm, 4);                                         // loads what it needs before a signal does
    struct sigaction a = {};
    a.sa_handler = look, a.sa_flags = SA_RESTART;
    sigaction(SIGPROF, &a, nullptr);
    itimerval t = {};
    t.it_interval.tv_usec = t.it_value.tv_usec = on ? micros : 0;
    setitimer(ITIMER_PROF, &t, nullptr);
    if (on) { looks = 0; return; }
    for (int i = 0; i < looks; ++i) { printf("stack"); fflush(stdout); char** s = backtrace_symbols(stacks[i], deep[i]); for (int k = 2; s && k < deep[i]; ++k) if (const char* o = std::strchr(s[k], '+')) printf(" %.*s", int(std::strcspn(o, ")")), o); printf("\n"); free(s); }
}
#else
void watch(bool, int = 0) {}
#endif
}  // namespace
