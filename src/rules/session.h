#pragma once

#include <cstdint>
#include <vector>

#include "bubble.h"
#include "pace.h"
#include "spawner.h"
#include "timer.h"
#include "tuning.h"

namespace rules {

enum class Mode {
    FreePlay,  // no timer, no score, no game over
    Timed,     // timer and score; ends when the timer reaches zero
};

// One game from start to finish: the rules, with no drawing, input or physics.
class Session {
public:
    Session(Mode mode, std::uint64_t seed, const Tuning& tuning = {});

    // Advances the game and returns the bubbles that appear.
    std::vector<BubbleSpec> update(float dt);

    // The player popped this bubble. Returns the points added to the score.
    int pop(const BubbleSpec& bubble);

    Mode mode() const { return mode_; }
    bool over() const { return mode_ == Mode::Timed && timer_.expired(); }
    int score() const { return score_; }
    float paceLevel() const;
    const Timer& timer() const { return timer_; }

private:
    Mode mode_;
    Tuning tuning_;
    Pace pace_;
    Timer timer_;
    Spawner spawner_;
    int score_ = 0;
};

}  // namespace rules
