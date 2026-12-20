#pragma once

#include <cstdint>
#include <vector>

#include <raylib.h>

#include "audio.h"
#include "field.h"
#include "input.h"
#include "renderer.h"
#include "rules/session.h"

// The whole game: the screens, and what happens each frame.
class App {
public:
    App();

    // Skips the start screen. Used by the command line options.
    void start(rules::Mode mode);

    // Makes the game pop bubbles by itself at this rate. Used by the command
    // line options to check the game without a player.
    void setAutoplay(float popsPerSecond) { autoplayRate_ = popsPerSecond; }

    void frame();

    // Returns to the start screen. False if the game is already there.
    bool back();

private:
    enum class Screen { Start, Playing, GameOver };

    struct Button {
        Vector2 centre;
        float radius;
        bool contains(Vector2 point) const;
    };

    struct Droplet {
        Vector2 position, velocity;
        float size, age, life;
    };
    struct Ring {
        Vector2 centre;
        float radius, age;
    };
    struct Floater {  // the "+N" that rises from a pop
        Vector2 position;
        int points;
        float age;
        bool rainbow;
    };

    void goToStart();
    void update(float dt, const Input& input);
    void popAt(Vector2 point);
    void updateEffects(float dt);

    void draw();
    void drawEffects();
    void drawHud();
    void drawStartScreen();
    void drawGameOver();

    // Layout, recomputed from the window size each frame.
    float unit() const;            // the largest screen dimension, in pixels
    float pixelsPerFieldUnit() const;
    Button homeButton() const;
    Button muteButton() const;
    Button freePlayButton() const;
    Button timedButton() const;
    Button replayButton() const;
    Button gameOverHomeButton() const;

    std::uint64_t nextSeed();

    Renderer renderer_;
    Field field_;
    Audio audio_;
    InputReader inputReader_;
    rules::Session session_;
    Screen screen_ = Screen::Start;

    std::vector<Droplet> droplets_;
    std::vector<Ring> rings_;
    std::vector<Floater> floaters_;

    std::uint64_t seedState_;
    float time_ = 0.0f;
    float homeHold_ = 0.0f;       // seconds the home button has been held in free play
    float gameOverAge_ = 0.0f;    // seconds since the game ended
    float scorePulse_ = 0.0f;     // makes the score jump briefly after a pop
    int bestScore_ = 0;
    bool newBest_ = false;
    float autoplayRate_ = 0.0f;
    float autoplayDue_ = 0.0f;
};
