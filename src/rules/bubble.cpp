#include "bubble.h"

#include <cmath>

namespace rules {

int basePoints(const BubbleSpec& bubble, const Tuning& tuning) {
    if (bubble.rainbow) return tuning.rainbowPoints;
    return bubble.size == BubbleSize::Small ? tuning.smallPoints : tuning.bigPoints;
}

int pointsFor(const BubbleSpec& bubble, const Tuning& tuning) {
    return static_cast<int>(std::lround(basePoints(bubble, tuning) * bubble.speedMultiplier));
}

}  // namespace rules
