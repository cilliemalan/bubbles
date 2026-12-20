#define DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
#include <doctest/doctest.h>

#include "rules/bubble.h"
#include "rules/pace.h"
#include "rules/session.h"
#include "rules/spawner.h"
#include "rules/timer.h"

using namespace rules;

namespace {

const float kStep = 1.0f / 60.0f;

// Plays a timed game popping at a steady rate and returns how long it lasted,
// giving up after maxSeconds.
float playAtSteadyRate(float popsPerSecond, float maxSeconds) {
    Session session(Mode::Timed, 1);
    BubbleSpec bubble;
    bubble.speedMultiplier = 1.0f;
    float sincePop = 0.0f;
    float played = 0.0f;
    while (!session.over() && played < maxSeconds) {
        session.update(kStep);
        played += kStep;
        sincePop += kStep;
        if (sincePop >= 1.0f / popsPerSecond) {
            sincePop -= 1.0f / popsPerSecond;
            session.pop(bubble);
        }
    }
    return played;
}

}  // namespace

TEST_CASE("base points depend on size, and rainbow beats size") {
    Tuning tuning;
    BubbleSpec big{.size = BubbleSize::Big};
    BubbleSpec small{.size = BubbleSize::Small};
    BubbleSpec rainbowBig{.size = BubbleSize::Big, .rainbow = true};
    BubbleSpec rainbowSmall{.size = BubbleSize::Small, .rainbow = true};
    CHECK(basePoints(big, tuning) == 1);
    CHECK(basePoints(small, tuning) == 5);
    CHECK(basePoints(rainbowBig, tuning) == 20);
    CHECK(basePoints(rainbowSmall, tuning) == 20);
}

TEST_CASE("the speed multiplier scales points and rounds to a whole number") {
    Tuning tuning;
    BubbleSpec small{.size = BubbleSize::Small, .speedMultiplier = 2.5f};
    CHECK(pointsFor(small, tuning) == 13);  // 12.5 rounds up
    BubbleSpec big{.size = BubbleSize::Big, .speedMultiplier = 3.0f};
    CHECK(pointsFor(big, tuning) == 3);
}

TEST_CASE("pace level rises while popping and falls back when idle") {
    Tuning tuning;
    Pace pace(tuning);
    CHECK(pace.level() == doctest::Approx(0.0f));

    // Pop at top pace for ten seconds.
    const int stepsPerPop = static_cast<int>(60.0f / tuning.paceFull);
    for (int step = 0; step < 600; ++step) {
        if (step % stepsPerPop == 0) pace.recordPop();
        pace.update(kStep);
    }
    CHECK(pace.level() > 0.95f);

    for (int step = 0; step < 600; ++step) pace.update(kStep);
    CHECK(pace.level() < 0.05f);
}

TEST_CASE("pace level never exceeds 1") {
    Tuning tuning;
    Pace pace(tuning);
    for (int step = 0; step < 600; ++step) {
        pace.recordPop();
        pace.update(kStep);
    }
    CHECK(pace.level() <= 1.0f);
}

TEST_CASE("drain rate starts at real time and rises to its ceiling") {
    Tuning tuning;
    Timer timer(tuning);
    CHECK(timer.drainRate() == doctest::Approx(1.0f));
    // Keep the timer topped up so it survives the ramp.
    for (float t = 0.0f; t < tuning.drainRampSeconds + 10.0f; t += kStep) {
        timer.update(kStep);
        timer.addTimeBonus();
    }
    CHECK(timer.drainRate() == doctest::Approx(tuning.maxDrainRate));
}

TEST_CASE("the timer never holds more than its cap") {
    Tuning tuning;
    Timer timer(tuning);
    for (int i = 0; i < 100; ++i) timer.addTimeBonus();
    CHECK(timer.remaining() == doctest::Approx(tuning.timerCap));
}

TEST_CASE("an expired timer stays expired") {
    Tuning tuning;
    Timer timer(tuning);
    timer.update(1000.0f);
    CHECK(timer.expired());
    timer.addTimeBonus();
    CHECK(timer.expired());
}

TEST_CASE("without popping, a timed game ends in under the starting time") {
    Tuning tuning;
    const float played = playAtSteadyRate(0.0001f, 120.0f);
    CHECK(played < tuning.timerStart + 0.1f);
    CHECK(played > tuning.timerStart * 0.8f);
}

TEST_CASE("a very fast player can play indefinitely") {
    // Slightly above the 2 pops per second break-even at the drain ceiling.
    CHECK(playAtSteadyRate(2.1f, 1800.0f) >= 1800.0f);
}

TEST_CASE("a moderately fast player eventually runs out of time") {
    const float played = playAtSteadyRate(1.5f, 1800.0f);
    CHECK(played < 1800.0f);
    CHECK(played > 60.0f);  // but lasts well past the starting time
}

TEST_CASE("bubbles appear faster, fall faster and are worth more at higher pace") {
    Tuning tuning;
    Spawner spawner(tuning, 7);
    CHECK(spawner.spawnRate(1.0f) > spawner.spawnRate(0.0f));
    CHECK(spawner.fallSpeed(1.0f) > spawner.fallSpeed(0.0f));
    CHECK(spawner.speedMultiplier(0.0f) == doctest::Approx(1.0f));
    CHECK(spawner.speedMultiplier(1.0f) == doctest::Approx(tuning.maxSpeedMultiplier));
}

TEST_CASE("at top pace more bubbles appear than a break-even player needs") {
    Tuning tuning;
    Spawner spawner(tuning, 7);
    const float breakEvenPops = tuning.maxDrainRate / tuning.timeBonus;
    CHECK(spawner.spawnRate(1.0f) > breakEvenPops);
}

TEST_CASE("spawned bubbles follow the tuning") {
    Tuning tuning;
    Spawner spawner(tuning, 42);
    int total = 0, small = 0, rainbow = 0;
    for (int step = 0; step < 60 * 60 * 30; ++step) {
        for (const BubbleSpec& bubble : spawner.update(kStep, 0.5f)) {
            ++total;
            if (bubble.size == BubbleSize::Small) ++small;
            if (bubble.rainbow) ++rainbow;
            const float nominal =
                bubble.size == BubbleSize::Small ? tuning.smallDiameter : tuning.bigDiameter;
            CHECK(bubble.diameter >= nominal * (1.0f - tuning.sizeJitter) - 1e-5f);
            CHECK(bubble.diameter <= nominal * (1.0f + tuning.sizeJitter) + 1e-5f);
            CHECK(bubble.across >= 0.0f);
            CHECK(bubble.across < 1.0f);
        }
    }
    REQUIRE(total > 1000);
    CHECK(static_cast<float>(small) / total == doctest::Approx(tuning.smallChance).epsilon(0.1));
    CHECK(static_cast<float>(rainbow) / total == doctest::Approx(tuning.rainbowChance).epsilon(0.3));
}

TEST_CASE("free play has no score, no timer pressure and a fixed pace") {
    Tuning tuning;
    Session session(Mode::FreePlay, 3);
    BubbleSpec rainbow{.rainbow = true, .speedMultiplier = 3.0f};
    int appeared = 0;
    for (int step = 0; step < 60 * 600; ++step) {
        appeared += static_cast<int>(session.update(kStep).size());
        if (step % 10 == 0) CHECK(session.pop(rainbow) == 0);
    }
    CHECK_FALSE(session.over());
    CHECK(session.score() == 0);
    CHECK(session.paceLevel() == doctest::Approx(tuning.freePlayPaceLevel));
    CHECK(appeared > 0);
}

TEST_CASE("a timed game scores pops and stops when the timer runs out") {
    Session session(Mode::Timed, 3);
    BubbleSpec small{.size = BubbleSize::Small, .speedMultiplier = 2.0f};
    CHECK(session.pop(small) == 10);
    CHECK(session.score() == 10);

    while (!session.over()) session.update(kStep);
    CHECK(session.update(kStep).empty());
    CHECK(session.pop(small) == 0);
    CHECK(session.score() == 10);
}
