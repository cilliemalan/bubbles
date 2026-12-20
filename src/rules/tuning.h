#pragma once

namespace rules {

// Every number that shapes how the game feels lives here.
// Lengths and speeds are fractions of the largest screen dimension.
struct Tuning {
    // Bubbles
    float bigDiameter = 0.15f;
    float smallDiameter = 0.09f;
    float sizeJitter = 0.10f;          // +/- fraction of the diameter
    float smallChance = 0.35f;         // chance a bubble is small
    float rainbowChance = 1.0f / 30.0f;

    // Base points
    int bigPoints = 1;
    int smallPoints = 5;
    int rainbowPoints = 20;

    // Pace
    float paceWindow = 5.0f;           // seconds of pops the pace is measured over
    float paceFull = 2.0f;             // pops per second that count as top pace
    float paceSmoothing = 1.0f;        // seconds for the pace level to follow the player
    float freePlayPaceLevel = 0.15f;   // fixed, gentle pace level in free play

    // What pace controls (slowest at pace level 0, fastest at pace level 1)
    float slowSpawnRate = 0.9f;        // bubbles per second
    float fastSpawnRate = 3.0f;
    float slowFallSpeed = 0.10f;       // per second
    float fastFallSpeed = 0.30f;
    float maxSpeedMultiplier = 3.0f;

    // Timer
    float timerStart = 30.0f;          // seconds
    float timerCap = 30.0f;            // the timer never holds more than this
    float timeBonus = 1.0f;            // seconds added per pop
    float maxDrainRate = 2.0f;         // ceiling of the drain rate
    float drainRampSeconds = 180.0f;   // time for the drain rate to reach its ceiling
};

}  // namespace rules
