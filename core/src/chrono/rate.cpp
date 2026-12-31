#include "rm/chrono/rate.hpp"

namespace rome::core {
    RateTracker::RateTracker(u32 target, f64 window)
        : target(target), count(0), elapsed(0.0), window(window), estimate(0.0) {}

    void RateTracker::tick(f64 delta) {
        elapsed += delta;
        count++;
        if (elapsed > window && elapsed > 0.0) {
            estimate = count / elapsed;
            count = 0;
            elapsed = 0;
        }
    }
}  // namespace rome::core
