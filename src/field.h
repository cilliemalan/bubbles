#pragma once

#include <optional>
#include <vector>

#include <box2d/box2d.h>

#include "rules/bubble.h"

// A bubble on screen.
struct Bubble {
    rules::BubbleSpec spec;
    b2BodyId body;
    float radius = 0.0f;  // field units
    float x = 0.0f;       // centre, field units, origin top-left, y down
    float y = 0.0f;
    float seed = 0.0f;    // 0..1, makes each bubble look and move a little differently
    float age = 0.0f;     // seconds since it appeared
};

// The play area and the physics of the bubbles in it.
//
// Field units: the largest screen dimension is kUnitsPerScreen units long,
// which keeps bubbles at the sizes Box2D is tuned for.
class Field {
public:
    static constexpr float kUnitsPerScreen = 10.0f;

    Field();
    ~Field();
    Field(const Field&) = delete;
    Field& operator=(const Field&) = delete;

    // Sets the size of the play area in field units. Safe to call every frame.
    void resize(float width, float height);

    void spawn(const rules::BubbleSpec& spec, float seed);
    void step(float dt);

    // Removes and returns the topmost bubble under the point, if any.
    std::optional<Bubble> popAt(float x, float y);

    void clear();

    // In drawing order: later bubbles are on top.
    const std::vector<Bubble>& bubbles() const { return bubbles_; }

private:
    void fixedStep(float dt);
    void buildWalls();

    b2WorldId world_;
    b2BodyId walls_ = b2_nullBodyId;
    std::vector<Bubble> bubbles_;
    float width_ = 0.0f;
    float height_ = 0.0f;
    float accumulator_ = 0.0f;
};
