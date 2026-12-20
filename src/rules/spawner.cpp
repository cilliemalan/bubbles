#include "spawner.h"

#include <algorithm>
#include <cmath>

namespace rules {

namespace {
float lerp(float a, float b, float t) { return a + (b - a) * std::clamp(t, 0.0f, 1.0f); }
}  // namespace

float Spawner::spawnRate(float paceLevel) const {
    return lerp(tuning_.slowSpawnRate, tuning_.fastSpawnRate, paceLevel);
}

float Spawner::fallSpeed(float paceLevel) const {
    return lerp(tuning_.slowFallSpeed, tuning_.fastFallSpeed, paceLevel);
}

float Spawner::speedMultiplier(float paceLevel) const {
    return lerp(1.0f, tuning_.maxSpeedMultiplier, paceLevel);
}

std::vector<BubbleSpec> Spawner::update(float dt, float paceLevel) {
    std::vector<BubbleSpec> appeared;
    due_ += dt * spawnRate(paceLevel);
    while (due_ >= 1.0f) {
        due_ -= 1.0f;
        appeared.push_back(make(paceLevel));
    }
    return appeared;
}

BubbleSpec Spawner::make(float paceLevel) {
    BubbleSpec bubble;
    bubble.size = rng_.chance(tuning_.smallChance) ? BubbleSize::Small : BubbleSize::Big;
    bubble.rainbow = rng_.chance(tuning_.rainbowChance);

    const float diameter =
        bubble.size == BubbleSize::Small ? tuning_.smallDiameter : tuning_.bigDiameter;
    bubble.diameter = diameter * (1.0f + rng_.range(-tuning_.sizeJitter, tuning_.sizeJitter));

    // Keep consecutive bubbles apart so they do not appear on top of each other.
    float across = rng_.unit();
    for (int attempt = 0; attempt < 4 && std::fabs(across - lastAcross_) < 0.2f; ++attempt) {
        across = rng_.unit();
    }
    bubble.across = across;
    lastAcross_ = across;

    // A little variety in speed; the multiplier stays tied to the pace level.
    bubble.fallSpeed = fallSpeed(paceLevel) * rng_.range(0.9f, 1.1f);
    bubble.speedMultiplier = speedMultiplier(paceLevel);
    return bubble;
}

}  // namespace rules
