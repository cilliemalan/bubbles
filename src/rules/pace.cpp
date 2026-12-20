#include "pace.h"

#include <algorithm>
#include <cmath>

namespace rules {

void Pace::recordPop() { popTimes_.push_back(now_); }

void Pace::update(float dt) {
    now_ += dt;
    while (!popTimes_.empty() && popTimes_.front() < now_ - tuning_.paceWindow) {
        popTimes_.pop_front();
    }
    const float target = std::clamp(popsPerSecond() / tuning_.paceFull, 0.0f, 1.0f);
    const float blend = 1.0f - std::exp(-dt / tuning_.paceSmoothing);
    level_ += (target - level_) * blend;
}

float Pace::popsPerSecond() const {
    return static_cast<float>(popTimes_.size()) / tuning_.paceWindow;
}

}  // namespace rules
