#include <cstdlib>
#include <cstring>
#include <optional>
#include <string>

#include <raylib.h>

#include "app.h"

#if defined(__EMSCRIPTEN__)
#include <emscripten.h>
#endif

namespace {

// Development options (desktop only):
//   --mode free|timed       skip the start screen
//   --autoplay RATE         pop this many bubbles per second without a player
//   --screenshot FILE       save a screenshot, then quit
//   --after SECONDS         when to take the screenshot (default 3)
struct Options {
    std::optional<rules::Mode> mode;
    float autoplay = 0.0f;
    std::string screenshot;
    double after = 3.0;
};

Options parse(int argc, char** argv) {
    Options options;
    for (int i = 1; i + 1 < argc; i += 2) {
        const std::string name = argv[i];
        const std::string value = argv[i + 1];
        if (name == "--mode") {
            options.mode = value == "timed" ? rules::Mode::Timed : rules::Mode::FreePlay;
        } else if (name == "--autoplay") {
            options.autoplay = static_cast<float>(std::atof(value.c_str()));
        } else if (name == "--screenshot") {
            options.screenshot = value;
        } else if (name == "--after") {
            options.after = std::atof(value.c_str());
        }
    }
    return options;
}

}  // namespace

int main(int argc, char** argv) {
    const Options options = parse(argc, argv);

#if defined(__ANDROID__)
    // No multisampling: the Android emulator shows a black screen with it,
    // and phone screens are dense enough to do without.
    SetConfigFlags(FLAG_VSYNC_HINT);
    InitWindow(0, 0, "Bubbles");  // the whole display
#else
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_VSYNC_HINT | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "Bubbles");
    SetWindowMinSize(320, 320);
#endif

    {
        App app;
        if (options.mode) app.start(*options.mode);
        app.setAutoplay(options.autoplay);

#if defined(__EMSCRIPTEN__)
        // The browser owns the loop; this call does not return.
        emscripten_set_main_loop_arg([](void* arg) { static_cast<App*>(arg)->frame(); }, &app, 0, 1);
#else
        bool saved = false;
        while (!WindowShouldClose() && !saved) {
            app.frame();
#if defined(__ANDROID__)
            // Back returns to the start screen, and leaves the game from there.
            if (IsKeyPressed(KEY_BACK) && !app.back()) break;
#endif
            if (!options.screenshot.empty() && GetTime() >= options.after) {
                Image image = LoadImageFromScreen();
                ExportImage(image, options.screenshot.c_str());
                UnloadImage(image);
                saved = true;
            }
        }
#endif
    }

    CloseWindow();
    return 0;
}
