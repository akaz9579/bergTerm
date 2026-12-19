// Owner: shared (all three)
// A tiny test helper instead of a framework. check() records a failure and keeps
// going, so one run reports every broken test. Unlike assert, it still works
// when NDEBUG is defined.
#pragma once

#include <functional>
#include <iostream>
#include <string>

namespace test {

inline int& failures() {
    static int count = 0;
    return count;
}

inline void check(bool condition, const std::string& what) {
    if (!condition) {
        std::cerr << "FAIL: " << what << "\n";
        ++failures();
    }
}

// True if calling f throws an exception of type E.
template <typename E>
bool throws(const std::function<void()>& f) {
    try {
        f();
    } catch (const E&) {
        return true;
    } catch (...) {
        return false;
    }
    return false;
}

}  // namespace test
