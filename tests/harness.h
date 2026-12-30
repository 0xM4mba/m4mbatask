#ifndef TESTS_HARNESS_H
#define TESTS_HARNESS_H

#include <cmath>
#include <cstdio>

// Shared counters defined in test_main.cpp.
extern int g_checks;
extern int g_fails;

#define CHECK(cond)                                                        \
    do {                                                                   \
        ++g_checks;                                                        \
        if (!(cond)) {                                                     \
            ++g_fails;                                                     \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);    \
        }                                                                  \
    } while (0)

inline bool near_eq(double a, double b) { return std::fabs(a - b) < 1e-9; }

#endif
