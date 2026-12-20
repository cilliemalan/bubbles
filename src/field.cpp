#include "field.h"

#include <algorithm>
#include <cmath>

namespace {

const float kFixedStep = 1.0f / 120.0f;
const int kMaxStepsPerFrame = 8;
const float kSteering = 3.0f;       // how firmly a bubble holds its fall speed (1/s)
const float kSwaySpeed = 0.25f;     // sideways drift, field units per second
const float kHitSlack = 1.1f;       // taps count slightly outside the bubble, for small fingers

}  // namespace

Field::Field() {
    b2WorldDef def = b2DefaultWorldDef();
    def.gravity = {0.0f, 0.0f};  // bubbles are steered to their fall speed instead
    world_ = b2CreateWorld(&def);
}

Field::~Field() { b2DestroyWorld(world_); }

void Field::resize(float width, float height) {
    if (width == width_ && height == height_) return;
    width_ = width;
    height_ = height;
    buildWalls();
    // Bring bubbles back inside if the play area got narrower.
    for (Bubble& bubble : bubbles_) {
        const float lo = bubble.radius;
        const float hi = std::max(lo, width_ - bubble.radius);
        if (bubble.x < lo || bubble.x > hi) {
            bubble.x = std::clamp(bubble.x, lo, hi);
            b2Body_SetTransform(bubble.body, {bubble.x, bubble.y}, b2Rot_identity);
        }
    }
}

void Field::buildWalls() {
    if (b2Body_IsValid(walls_)) b2DestroyBody(walls_);
    b2BodyDef bodyDef = b2DefaultBodyDef();
    walls_ = b2CreateBody(world_, &bodyDef);
    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.material.friction = 0.0f;
    // Only the sides: bubbles enter over the top and escape through the bottom.
    const float top = -kUnitsPerScreen;
    const float bottom = height_ + kUnitsPerScreen;
    const b2Segment left = {{0.0f, top}, {0.0f, bottom}};
    const b2Segment right = {{width_, top}, {width_, bottom}};
    b2CreateSegmentShape(walls_, &shapeDef, &left);
    b2CreateSegmentShape(walls_, &shapeDef, &right);
}

void Field::spawn(const rules::BubbleSpec& spec, float seed) {
    Bubble bubble;
    bubble.spec = spec;
    bubble.seed = seed;
    bubble.radius = 0.5f * spec.diameter * kUnitsPerScreen;
    const float lo = bubble.radius;
    const float hi = std::max(lo, width_ - bubble.radius);
    bubble.x = lo + (hi - lo) * spec.across;
    bubble.y = -bubble.radius;  // just above the top edge

    b2BodyDef bodyDef = b2DefaultBodyDef();
    bodyDef.type = b2_dynamicBody;
    bodyDef.position = {bubble.x, bubble.y};
    bodyDef.linearVelocity = {0.0f, spec.fallSpeed * kUnitsPerScreen};
    bubble.body = b2CreateBody(world_, &bodyDef);

    b2ShapeDef shapeDef = b2DefaultShapeDef();
    shapeDef.density = 1.0f;
    shapeDef.material.friction = 0.0f;
    shapeDef.material.restitution = 0.5f;
    const b2Circle circle = {{0.0f, 0.0f}, bubble.radius};
    b2CreateCircleShape(bubble.body, &shapeDef, &circle);

    bubbles_.push_back(bubble);
}

void Field::step(float dt) {
    accumulator_ += dt;
    int steps = 0;
    while (accumulator_ >= kFixedStep && steps < kMaxStepsPerFrame) {
        fixedStep(kFixedStep);
        accumulator_ -= kFixedStep;
        ++steps;
    }
    if (steps == kMaxStepsPerFrame) accumulator_ = 0.0f;  // do not try to catch up after a stall

    for (Bubble& bubble : bubbles_) {
        const b2Vec2 p = b2Body_GetPosition(bubble.body);
        bubble.x = p.x;
        bubble.y = p.y;
        bubble.age += dt;
    }

    // Escapes: bubbles that left through the bottom.
    std::erase_if(bubbles_, [&](const Bubble& bubble) {
        if (bubble.y - bubble.radius <= height_) return false;
        b2DestroyBody(bubble.body);
        return true;
    });
}

void Field::fixedStep(float dt) {
    for (const Bubble& bubble : bubbles_) {
        // Steer towards the bubble's own fall speed with a slow sideways sway,
        // so collisions nudge bubbles without changing how fast they come down.
        const float phase = bubble.age * (0.6f + 0.5f * bubble.seed) + bubble.seed * 6.2832f;
        const b2Vec2 target = {kSwaySpeed * std::sin(phase),
                               bubble.spec.fallSpeed * kUnitsPerScreen};
        const b2Vec2 velocity = b2Body_GetLinearVelocity(bubble.body);
        const float mass = b2Body_GetMass(bubble.body);
        const b2Vec2 force = {mass * kSteering * (target.x - velocity.x),
                              mass * kSteering * (target.y - velocity.y)};
        b2Body_ApplyForceToCenter(bubble.body, force, true);
    }
    b2World_Step(world_, dt, 4);
}

std::optional<Bubble> Field::popAt(float x, float y) {
    for (auto it = bubbles_.rbegin(); it != bubbles_.rend(); ++it) {
        const float dx = x - it->x;
        const float dy = y - it->y;
        const float reach = it->radius * kHitSlack;
        if (dx * dx + dy * dy <= reach * reach) {
            const Bubble popped = *it;
            b2DestroyBody(it->body);
            bubbles_.erase(std::next(it).base());
            return popped;
        }
    }
    return std::nullopt;
}

void Field::clear() {
    for (const Bubble& bubble : bubbles_) b2DestroyBody(bubble.body);
    bubbles_.clear();
    accumulator_ = 0.0f;
}
