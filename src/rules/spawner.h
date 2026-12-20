#pragma once

#include <vector>

#include "bubble.h"
#include "rng.h"
#include "tuning.h"

namespace rules {

// Decides when bubbles appear and what each one is, from the pace level.
class Spawner {
public:
    Spawner(const Tuning& tuning, std::uint64_t seed) : tuning_(tuning), rng_(seed) {}

    // Advances time and returns the bubbles that appear during it.
    std::vector<BubbleSpec> update(float dt, float paceLevel);

    float spawnRate(float paceLevel) const;
    float fallSpeed(float paceLevel) const;
    float speedMultiplier(float paceLevel) const;

private:
    BubbleSpec make(float paceLevel);

    Tuning tuning_;
    Rng rng_;
    float due_ = 1.0f;  // a bubble appears each time this reaches 1
    float lastAcross_ = 0.5f;
};

}  // namespace rules
