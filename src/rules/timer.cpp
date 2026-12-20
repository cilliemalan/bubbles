#include "timer.h"

#include <algorithm>

namespace rules {

void Timer::update(float dt) {
    if (expired()) return;
    remaining_ = std::max(0.0f, remaining_ - dt * drainRate());
    elapsed_ += dt;
}

void Timer::addTimeBonus() {
    if (expired()) return;
    remaining_ = std::min(tuning_.timerCap, remaining_ + tuning_.timeBonus);
}

float Timer::drainRate() const {
    const float ramp = std::clamp(elapsed_ / tuning_.drainRampSeconds, 0.0f, 1.0f);
    return 1.0f + (tuning_.maxDrainRate - 1.0f) * ramp;
}

}  // namespace rules
