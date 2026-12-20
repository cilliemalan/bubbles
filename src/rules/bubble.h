#pragma once

#include "tuning.h"

namespace rules {

enum class BubbleSize { Big, Small };

// Everything decided about a bubble at the moment it appears.
struct BubbleSpec {
    BubbleSize size = BubbleSize::Big;
    bool rainbow = false;
    float diameter = 0.0f;         // fraction of the largest screen dimension
    float across = 0.5f;           // where it appears: 0 = left edge, 1 = right edge
    float fallSpeed = 0.0f;        // fraction of the largest screen dimension per second
    float speedMultiplier = 1.0f;  // fixed when the bubble appears
};

// Points before the speed multiplier.
int basePoints(const BubbleSpec& bubble, const Tuning& tuning);

// Points a pop of this bubble adds to the score.
int pointsFor(const BubbleSpec& bubble, const Tuning& tuning);

}  // namespace rules
