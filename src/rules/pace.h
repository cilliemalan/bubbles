#pragma once

#include <deque>

#include "tuning.h"

namespace rules {

// Pace: how fast the player is popping, measured over the last few seconds.
class Pace {
public:
    explicit Pace(const Tuning& tuning) : tuning_(tuning) {}

    void recordPop();
    void update(float dt);

    // Pops per second over the measuring window.
    float popsPerSecond() const;

    // Smoothed pace as a level from 0 (idle) to 1 (top pace).
    float level() const { return level_; }

private:
    Tuning tuning_;
    std::deque<double> popTimes_;
    double now_ = 0.0;
    float level_ = 0.0f;
};

}  // namespace rules
