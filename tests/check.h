#pragma once
#include <cstdio>
#include <cstdlib>
inline void check(bool result, const char* label) {
    std::printf("%s %s\n", result ? "PASS" : "FAIL", label);
    if (!result) std::exit(1);
}
