#include "session.h"

namespace rules {

Session::Session(Mode mode, std::uint64_t seed, const Tuning& tuning)
    : mode_(mode), tuning_(tuning), pace_(tuning), timer_(tuning), spawner_(tuning, seed) {}

float Session::paceLevel() const {
    return mode_ == Mode::FreePlay ? tuning_.freePlayPaceLevel : pace_.level();
}

std::vector<BubbleSpec> Session::update(float dt) {
    if (over()) return {};
    if (mode_ == Mode::Timed) {
        pace_.update(dt);
        timer_.update(dt);
        if (over()) return {};
    }
    return spawner_.update(dt, paceLevel());
}

int Session::pop(const BubbleSpec& bubble) {
    if (mode_ == Mode::FreePlay || over()) return 0;
    pace_.recordPop();
    timer_.addTimeBonus();
    const int points = pointsFor(bubble, tuning_);
    score_ += points;
    return points;
}

}  // namespace rules
