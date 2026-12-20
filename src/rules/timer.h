#pragma once

#include "tuning.h"

namespace rules {

// Timer: the time remaining in a timed-mode game.
class Timer {
public:
    explicit Timer(const Tuning& tuning) : tuning_(tuning), remaining_(tuning.timerStart) {}

    void update(float dt);
    void addTimeBonus();

    // How fast the timer runs down relative to real time.
    float drainRate() const;

    float remaining() const { return remaining_; }
    float fraction() const { return remaining_ / tuning_.timerCap; }
    float elapsed() const { return elapsed_; }
    bool expired() const { return remaining_ <= 0.0f; }

private:
    Tuning tuning_;
    float remaining_;
    float elapsed_ = 0.0f;
};

}  // namespace rules
