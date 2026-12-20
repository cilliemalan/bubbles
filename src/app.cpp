#include "app.h"

#include <algorithm>
#include <cmath>
#include <ctime>

#include "storage.h"

namespace {

const float kHomeHoldSeconds = 1.0f;     // free play: hold this long to leave
const float kGameOverTapDelay = 0.8f;    // ignore taps just after the game ends
const float kMaxFrameTime = 0.1f;

Vector2 add(Vector2 a, Vector2 b) { return {a.x + b.x, a.y + b.y}; }
Vector2 polar(Vector2 centre, float radius, float degrees) {
    return {centre.x + radius * std::cos(degrees * DEG2RAD),
            centre.y + radius * std::sin(degrees * DEG2RAD)};
}

// A filled triangle whichever way round its corners are given.
void triangle(Vector2 a, Vector2 b, Vector2 c, Color color) {
    DrawTriangle(a, b, c, color);
    DrawTriangle(a, c, b, color);
}

void textCentred(const char* text, float centreX, float top, float size, Color color) {
    const int fontSize = std::max(10, static_cast<int>(size));
    const int width = MeasureText(text, fontSize);
    // A soft shadow keeps text readable over a bright sky.
    const int shadow = std::max(1, fontSize / 16);
    DrawText(text, static_cast<int>(centreX) - width / 2 + shadow, static_cast<int>(top) + shadow,
             fontSize, Fade(BLACK, 0.45f * color.a / 255.0f));
    DrawText(text, static_cast<int>(centreX) - width / 2, static_cast<int>(top), fontSize, color);
}

void clockIcon(Vector2 centre, float radius, Color color) {
    const float line = radius * 0.13f;
    DrawRing(centre, radius - line, radius, 0.0f, 360.0f, 48, color);
    DrawLineEx(centre, polar(centre, radius * 0.62f, -90.0f), line, color);
    DrawLineEx(centre, polar(centre, radius * 0.45f, 0.0f), line, color);
    DrawCircleV(centre, line * 0.8f, color);
}

void homeIcon(Vector2 centre, float radius, Color color) {
    const float half = radius * 0.62f;
    triangle({centre.x, centre.y - half}, {centre.x - half, centre.y - half * 0.05f},
             {centre.x + half, centre.y - half * 0.05f}, color);
    DrawRectangleRec({centre.x - half * 0.68f, centre.y - half * 0.05f, half * 1.36f, half * 0.95f},
                     color);
}

void replayIcon(Vector2 centre, float radius, Color color) {
    const float line = radius * 0.16f;
    const float arc = radius * 0.58f;
    DrawRing(centre, arc - line * 0.5f, arc + line * 0.5f, -60.0f, 220.0f, 40, color);
    // Arrowhead at the open end of the arc, pointing clockwise.
    const Vector2 tip = polar(centre, arc, -60.0f);
    const float head = radius * 0.3f;
    triangle(polar(tip, head, -150.0f + 180.0f), polar(tip, head, -60.0f + 180.0f),
             polar(tip, head * 1.1f, 30.0f + 270.0f), color);
}

// A loudspeaker, with sound waves coming out of it or a cross when muted.
void speakerIcon(Vector2 centre, float radius, bool muted, Color color) {
    const float s = radius * 0.5f;
    const float line = radius * 0.12f;
    const Vector2 cone = {centre.x - s * 0.35f, centre.y};  // where the cone meets the box
    DrawRectangleRec({cone.x - s * 0.6f, cone.y - s * 0.38f, s * 0.62f, s * 0.76f}, color);
    triangle(cone, {cone.x + s * 0.6f, cone.y - s * 0.95f}, {cone.x + s * 0.6f, cone.y + s * 0.95f},
             color);
    triangle({cone.x, cone.y - s * 0.38f}, {cone.x, cone.y + s * 0.38f},
             {cone.x + s * 0.6f, cone.y - s * 0.95f}, color);
    triangle({cone.x, cone.y + s * 0.38f}, {cone.x + s * 0.6f, cone.y + s * 0.95f},
             {cone.x + s * 0.6f, cone.y - s * 0.95f}, color);
    if (muted) {
        const Vector2 cross = {centre.x + s * 0.85f, centre.y};
        const float arm = s * 0.38f;
        DrawLineEx({cross.x - arm, cross.y - arm}, {cross.x + arm, cross.y + arm}, line, color);
        DrawLineEx({cross.x - arm, cross.y + arm}, {cross.x + arm, cross.y - arm}, line, color);
    } else {
        for (float wave : {0.75f, 1.25f}) {
            DrawRing(cone, s * wave - line * 0.5f, s * wave + line * 0.5f, -38.0f, 38.0f, 24, color);
        }
    }
}

}  // namespace

bool App::Button::contains(Vector2 point) const {
    const float dx = point.x - centre.x;
    const float dy = point.y - centre.y;
    return dx * dx + dy * dy <= radius * radius;
}

App::App()
    : session_(rules::Mode::FreePlay, 1),
      seedState_(static_cast<std::uint64_t>(std::time(nullptr))) {
    bestScore_ = loadBestScore();
    audio_.setMuted(loadMuted());
    goToStart();
}

std::uint64_t App::nextSeed() {
    seedState_ = seedState_ * 6364136223846793005ull + 1442695040888963407ull;
    return seedState_ >> 11;
}

void App::goToStart() {
    // The start screen is free play with two buttons on top.
    screen_ = Screen::Start;
    session_ = rules::Session(rules::Mode::FreePlay, nextSeed());
    floaters_.clear();
    homeHold_ = 0.0f;
}

bool App::back() {
    if (screen_ == Screen::Start) return false;
    goToStart();
    return true;
}

void App::start(rules::Mode mode) {
    screen_ = Screen::Playing;
    session_ = rules::Session(mode, nextSeed());
    field_.clear();
    floaters_.clear();
    homeHold_ = 0.0f;
    newBest_ = false;
}

// --- Layout -----------------------------------------------------------------

float App::unit() const {
    return static_cast<float>(std::max(GetScreenWidth(), GetScreenHeight()));
}

float App::pixelsPerFieldUnit() const { return unit() / Field::kUnitsPerScreen; }

App::Button App::homeButton() const {
    const float radius = std::max(22.0f, unit() * 0.03f);
    return {{radius * 1.4f, radius * 1.4f}, radius};
}

App::Button App::muteButton() const {
    // Top right, mirroring the home button.
    const Button home = homeButton();
    return {{static_cast<float>(GetScreenWidth()) - home.centre.x, home.centre.y}, home.radius};
}

App::Button App::freePlayButton() const {
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    const float radius = std::min(unit() * 0.11f, std::min(w, h) * 0.21f);
    const float gap = radius * 1.35f;
    return w >= h ? Button{{w * 0.5f - gap, h * 0.5f}, radius}
                  : Button{{w * 0.5f, h * 0.5f - gap}, radius};
}

App::Button App::timedButton() const {
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    const Button other = freePlayButton();
    const float gap = other.radius * 1.35f;
    return w >= h ? Button{{w * 0.5f + gap, h * 0.5f}, other.radius}
                  : Button{{w * 0.5f, h * 0.5f + gap}, other.radius};
}

App::Button App::replayButton() const {
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    const float radius = std::min(unit() * 0.065f, std::min(w, h) * 0.13f);
    return {{w * 0.5f - radius * 1.4f, h * 0.5f + unit() * 0.17f}, radius};
}

App::Button App::gameOverHomeButton() const {
    const Button replay = replayButton();
    return {{replay.centre.x + replay.radius * 2.8f, replay.centre.y}, replay.radius};
}

// --- Update -----------------------------------------------------------------

void App::frame() {
    const float dt = std::min(GetFrameTime(), kMaxFrameTime);
    time_ += dt;
    update(dt, inputReader_.poll());
    draw();
}

void App::update(float dt, const Input& input) {
    const float scale = pixelsPerFieldUnit();
    field_.resize(GetScreenWidth() / scale, GetScreenHeight() / scale);

    for (const rules::BubbleSpec& spec : session_.update(dt)) {
        field_.spawn(spec, static_cast<float>(nextSeed() % 1000) / 1000.0f);
    }
    field_.step(dt);
    updateEffects(dt);

    switch (screen_) {
        case Screen::Start:
            for (Vector2 tap : input.taps) {
                if (freePlayButton().contains(tap)) {
                    start(rules::Mode::FreePlay);
                    return;
                }
                if (timedButton().contains(tap)) {
                    start(rules::Mode::Timed);
                    return;
                }
                if (muteButton().contains(tap)) {
                    audio_.setMuted(!audio_.muted());
                    saveMuted(audio_.muted());
                    if (!audio_.muted()) audio_.pop(1.0f);  // lets the player hear it is back on
                    continue;
                }
                popAt(tap);  // the bubbles behind the buttons pop too
            }
            break;

        case Screen::Playing: {
            const Button home = homeButton();
            if (session_.mode() == rules::Mode::FreePlay) {
                // Leaving free play takes a long press, so a toddler does not
                // leave by accident.
                const bool holding = std::any_of(input.held.begin(), input.held.end(),
                                                 [&](Vector2 p) { return home.contains(p); });
                homeHold_ = holding ? homeHold_ + dt : 0.0f;
                if (homeHold_ >= kHomeHoldSeconds) {
                    goToStart();
                    return;
                }
            }
            for (Vector2 tap : input.taps) {
                if (home.contains(tap)) {
                    if (session_.mode() == rules::Mode::Timed) {
                        goToStart();
                        return;
                    }
                    continue;  // free play: the press is counted by the hold above
                }
                popAt(tap);
            }
            if (autoplayRate_ > 0.0f) {
                autoplayDue_ += dt * autoplayRate_;
                while (autoplayDue_ >= 1.0f) {
                    autoplayDue_ -= 1.0f;
                    // Pop the lowest bubble that is on screen.
                    const Bubble* lowest = nullptr;
                    for (const Bubble& bubble : field_.bubbles()) {
                        if (bubble.y > 0.0f && (!lowest || bubble.y > lowest->y)) lowest = &bubble;
                    }
                    if (lowest) popAt({lowest->x * scale, lowest->y * scale});
                }
            }
            if (session_.over()) {
                screen_ = Screen::GameOver;
                gameOverAge_ = 0.0f;
                newBest_ = session_.score() > bestScore_;
                if (newBest_) {
                    bestScore_ = session_.score();
                    saveBestScore(bestScore_);
                }
            }
            break;
        }

        case Screen::GameOver:
            gameOverAge_ += dt;
            if (gameOverAge_ < kGameOverTapDelay) break;
            for (Vector2 tap : input.taps) {
                if (replayButton().contains(tap)) {
                    start(rules::Mode::Timed);
                    return;
                }
                if (gameOverHomeButton().contains(tap)) {
                    goToStart();
                    return;
                }
            }
            break;
    }
}

void App::popAt(Vector2 point) {
    const float scale = pixelsPerFieldUnit();
    const auto popped = field_.popAt(point.x / scale, point.y / scale);
    if (!popped) return;  // a tap on empty space costs nothing

    const Vector2 centre = {popped->x * scale, popped->y * scale};
    const float radius = popped->radius * scale;

    const int points = session_.pop(popped->spec);
    if (points > 0) {
        floaters_.push_back({centre, points, 0.0f, popped->spec.rainbow});
        scorePulse_ = 1.0f;
    }

    // Smaller bubbles sound higher.
    const float pitch = popped->spec.size == rules::BubbleSize::Small ? 1.35f : 1.0f;
    audio_.pop(pitch * (0.94f + 0.12f * popped->seed));
    if (popped->spec.rainbow) audio_.chime();

    rings_.push_back({centre, radius, 0.0f});
    const int count = popped->spec.rainbow ? 22 : 12;
    for (int i = 0; i < count; ++i) {
        const float angle = 360.0f * (i + static_cast<float>(nextSeed() % 100) / 100.0f) / count;
        const float speed = radius * (2.2f + static_cast<float>(nextSeed() % 100) / 50.0f);
        const Vector2 direction = polar({0.0f, 0.0f}, 1.0f, angle);
        droplets_.push_back({add(centre, {direction.x * radius * 0.85f, direction.y * radius * 0.85f}),
                             {direction.x * speed, direction.y * speed},
                             radius * (0.035f + static_cast<float>(nextSeed() % 100) / 2500.0f),
                             0.0f,
                             0.35f + static_cast<float>(nextSeed() % 100) / 500.0f});
    }
}

void App::updateEffects(float dt) {
    scorePulse_ = std::max(0.0f, scorePulse_ - dt * 5.0f);

    for (Droplet& droplet : droplets_) {
        droplet.age += dt;
        droplet.velocity.x *= std::exp(-dt * 4.0f);
        droplet.velocity.y = droplet.velocity.y * std::exp(-dt * 4.0f) + unit() * 0.5f * dt;
        droplet.position = add(droplet.position, {droplet.velocity.x * dt, droplet.velocity.y * dt});
    }
    std::erase_if(droplets_, [](const Droplet& d) { return d.age >= d.life; });

    for (Ring& ring : rings_) ring.age += dt;
    std::erase_if(rings_, [](const Ring& r) { return r.age >= 0.25f; });

    for (Floater& floater : floaters_) {
        floater.age += dt;
        floater.position.y -= unit() * 0.06f * dt;
    }
    std::erase_if(floaters_, [](const Floater& f) { return f.age >= 0.9f; });
}

// --- Drawing ----------------------------------------------------------------

void App::draw() {
    BeginDrawing();
    ClearBackground(BLACK);

    renderer_.beginFrame(time_);
    renderer_.drawBackground();

    const float scale = pixelsPerFieldUnit();
    renderer_.beginBubbles();
    for (const Bubble& bubble : field_.bubbles()) {
        renderer_.drawBubble({bubble.x * scale, bubble.y * scale}, bubble.radius * scale,
                             bubble.spec.rainbow, bubble.seed);
    }
    renderer_.endBubbles();

    drawEffects();

    switch (screen_) {
        case Screen::Start: drawStartScreen(); break;
        case Screen::Playing: drawHud(); break;
        case Screen::GameOver: drawGameOver(); break;
    }

    EndDrawing();
}

void App::drawEffects() {
    for (const Ring& ring : rings_) {
        const float t = ring.age / 0.25f;
        const float radius = ring.radius * (1.0f + 0.35f * t);
        const float width = ring.radius * 0.06f * (1.0f - t);
        DrawRing(ring.centre, radius - width, radius, 0.0f, 360.0f, 48, Fade(WHITE, 0.7f * (1.0f - t)));
    }
    for (const Droplet& droplet : droplets_) {
        const float t = droplet.age / droplet.life;
        DrawCircleV(droplet.position, droplet.size * (1.0f - 0.5f * t), Fade(WHITE, 0.85f * (1.0f - t)));
    }
    for (const Floater& floater : floaters_) {
        const float t = floater.age / 0.9f;
        const float size = unit() * (floater.rainbow ? 0.05f : 0.035f) * (1.0f + 0.3f * std::min(1.0f, t * 6.0f));
        const Color color = floater.rainbow ? ColorFromHSV(std::fmod(time_ * 400.0f, 360.0f), 0.6f, 1.0f) : WHITE;
        textCentred(TextFormat("+%d", floater.points), floater.position.x, floater.position.y - size * 0.5f,
                    size, Fade(color, 1.0f - t * t));
    }
}

void App::drawHud() {
    // Home button, top left.
    const Button home = homeButton();
    DrawCircleV(home.centre, home.radius, Fade(BLACK, 0.28f));
    homeIcon(home.centre, home.radius, Fade(WHITE, 0.9f));
    if (homeHold_ > 0.0f) {
        const float progress = std::min(1.0f, homeHold_ / kHomeHoldSeconds);
        DrawRing(home.centre, home.radius * 1.08f, home.radius * 1.28f, -90.0f,
                 -90.0f + 360.0f * progress, 48, WHITE);
    }

    if (session_.mode() != rules::Mode::Timed) return;

    const float w = static_cast<float>(GetScreenWidth());
    const float u = unit();

    // Timer bar: full and green when there is plenty of time, short and red when not.
    const float barWidth = std::min(w * 0.5f, u * 0.4f);
    const float barHeight = std::max(10.0f, u * 0.014f);
    const Rectangle track = {w * 0.5f - barWidth * 0.5f, home.centre.y - home.radius * 0.7f,
                             barWidth, barHeight};
    const float fraction = std::clamp(session_.timer().fraction(), 0.0f, 1.0f);
    DrawRectangleRounded(track, 1.0f, 12, Fade(BLACK, 0.35f));
    if (fraction > 0.0f) {
        const Rectangle fill = {track.x, track.y, std::max(barHeight, barWidth * fraction), barHeight};
        DrawRectangleRounded(fill, 1.0f, 12, ColorFromHSV(120.0f * fraction, 0.75f, 0.95f));
    }

    const float scoreSize = u * 0.05f * (1.0f + 0.25f * scorePulse_);
    textCentred(TextFormat("%d", session_.score()), w * 0.5f, track.y + barHeight * 1.8f, scoreSize, WHITE);
}

void App::drawStartScreen() {
    const Button freePlay = freePlayButton();
    const Button timed = timedButton();
    const float pulse = 1.0f + 0.03f * std::sin(time_ * 2.5f);

    renderer_.beginBubbles();
    renderer_.drawBubble(freePlay.centre, freePlay.radius * pulse, false, 0.2f);
    renderer_.drawBubble(timed.centre, timed.radius * pulse, false, 0.7f);
    renderer_.endBubbles();

    // A white ring marks these two as buttons, not bubbles to pop.
    for (const Button& button : {freePlay, timed}) {
        const float radius = button.radius * pulse;
        DrawRing(button.centre, radius * 1.04f, radius * 1.10f, 0.0f, 360.0f, 72, Fade(WHITE, 0.85f));
    }
    clockIcon(timed.centre, timed.radius * 0.5f, Fade(WHITE, 0.92f));

    // Mute button, top right.
    const Button mute = muteButton();
    DrawCircleV(mute.centre, mute.radius, Fade(BLACK, 0.28f));
    speakerIcon(mute.centre, mute.radius, audio_.muted(), Fade(WHITE, 0.9f));
}

void App::drawGameOver() {
    const float w = static_cast<float>(GetScreenWidth()), h = static_cast<float>(GetScreenHeight());
    const float u = unit();
    const float fade = std::min(1.0f, gameOverAge_ / 0.4f);

    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.5f * fade));

    const Color white = Fade(WHITE, fade);
    const float top = h * 0.5f - u * 0.17f;
    textCentred("Score", w * 0.5f, top, u * 0.03f, white);
    textCentred(TextFormat("%d", session_.score()), w * 0.5f, top + u * 0.04f, u * 0.11f, white);
    if (newBest_) {
        textCentred("New best!", w * 0.5f, top + u * 0.17f, u * 0.035f, Fade(GOLD, fade));
    } else {
        textCentred(TextFormat("Best %d", bestScore_), w * 0.5f, top + u * 0.17f, u * 0.03f, white);
    }

    const Button replay = replayButton();
    const Button home = gameOverHomeButton();
    renderer_.beginBubbles();
    renderer_.drawBubble(replay.centre, replay.radius, false, 0.4f, fade);
    renderer_.drawBubble(home.centre, home.radius, false, 0.9f, fade);
    renderer_.endBubbles();
    for (const Button& button : {replay, home}) {
        DrawRing(button.centre, button.radius * 1.04f, button.radius * 1.10f, 0.0f, 360.0f, 64,
                 Fade(WHITE, 0.85f * fade));
    }
    replayIcon(replay.centre, replay.radius, white);
    homeIcon(home.centre, home.radius * 0.8f, white);
}
