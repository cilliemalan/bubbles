#include "input.h"

Input InputReader::poll() {
    Input input;

    std::set<int> current;
    const int count = GetTouchPointCount();
    for (int i = 0; i < count; ++i) {
        const int id = GetTouchPointId(i);
        const Vector2 position = GetTouchPosition(i);
        current.insert(id);
        input.held.push_back(position);
        if (!touchIds_.contains(id)) input.taps.push_back(position);
    }
    if (count > 0 || !touchIds_.empty()) lastTouchTime_ = GetTime();
    touchIds_ = std::move(current);

    // Browsers follow a touch with a pretend mouse click. Ignore the mouse for
    // a moment after any touch so one tap never counts twice.
    const bool touchRecently = GetTime() - lastTouchTime_ < 0.7;
    if (!touchRecently) {
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) input.taps.push_back(GetMousePosition());
        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)) input.held.push_back(GetMousePosition());
    }
    return input;
}
