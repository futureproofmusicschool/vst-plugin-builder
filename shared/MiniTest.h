// MiniTest.h
//
// A tiny test helper for the starter plugins' unit tests, so they need no
// extra download. Write checks with CHECK(condition, "what should be true").
// Each test program returns 0 if every check passed and 1 if any failed,
// which is what ctest looks at.

#pragma once

#include <cstdio>

namespace MiniTest
{
    inline int& failures() { static int count = 0; return count; }
    inline int& checks()   { static int count = 0; return count; }

    inline int finish()
    {
        std::printf ("%d checks, %d failed\n", checks(), failures());
        return failures() == 0 ? 0 : 1;
    }
}

#define CHECK(condition, message)                                              \
    do {                                                                       \
        ++MiniTest::checks();                                                  \
        if (! (condition)) {                                                   \
            ++MiniTest::failures();                                            \
            std::printf ("FAILED: %s (%s:%d)\n", message, __FILE__, __LINE__); \
        }                                                                      \
    } while (false)
