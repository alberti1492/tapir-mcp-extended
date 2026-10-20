#pragma once
#include <cmath>
#include <cctype>

namespace AuthoringVerification {
// Archicad normalizes coordinates/angles on write. Use an absolute tolerance,
// not a scale-dependent one that could hide centimetres at survey coordinates.
inline bool SameReal (double actual, double expected) {
    return std::isfinite (actual) && std::isfinite (expected) && std::abs (actual - expected) <= 1e-8;
}
inline bool SameParameterName (const char* actual, const char* requested) {
    while (*actual && *requested) {
        if (std::tolower (static_cast<unsigned char> (*actual++)) != std::tolower (static_cast<unsigned char> (*requested++))) return false;
    }
    return *actual == *requested;
}
}
