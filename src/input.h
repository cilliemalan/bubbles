#pragma once

#include <set>
#include <vector>

#include <raylib.h>

// Pointer input for one frame, the same for mouse and touch.
struct Input {
    std::vector<Vector2> taps;  // presses that started this frame
    std::vector<Vector2> held;  // every finger (or the mouse button) currently down
};

class InputReader {
public:
    Input poll();

private:
    std::set<int> touchIds_;
    double lastTouchTime_ = -10.0;
};
