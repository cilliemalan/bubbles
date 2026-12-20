#include "storage.h"

#if defined(__EMSCRIPTEN__)

#include <emscripten.h>

int loadBestScore() {
    return EM_ASM_INT({
        try {
            return parseInt(window.localStorage.getItem('bubbles.bestScore') || '0', 10) || 0;
        } catch (e) {
            return 0;  // storage can be blocked, for example in private windows
        }
    });
}

void saveBestScore(int score) {
    EM_ASM({
        try {
            window.localStorage.setItem('bubbles.bestScore', String($0));
        } catch (e) {
        }
    }, score);
}

#else

#include <cstdlib>
#include <filesystem>
#include <fstream>

#if defined(__ANDROID__)
#include <android_native_app_glue.h>

extern "C" struct android_app* GetAndroidApp(void);  // from raylib
#endif

namespace {

std::filesystem::path bestScorePath() {
#if defined(__ANDROID__)
    // The app's private files directory.
    const char* base = GetAndroidApp()->activity->internalDataPath;
    std::filesystem::path dir = base ? base : ".";
#elif defined(_WIN32)
    const char* base = std::getenv("APPDATA");
    std::filesystem::path dir = base ? base : ".";
#else
    std::filesystem::path dir;
    if (const char* data = std::getenv("XDG_DATA_HOME"); data && *data) {
        dir = data;
    } else if (const char* home = std::getenv("HOME"); home && *home) {
        dir = std::filesystem::path(home) / ".local" / "share";
    } else {
        dir = ".";
    }
#endif
    return dir / "bubbles" / "best_score.txt";
}

}  // namespace

int loadBestScore() {
    std::ifstream file(bestScorePath());
    int score = 0;
    file >> score;
    return file ? score : 0;
}

void saveBestScore(int score) {
    std::error_code error;
    std::filesystem::create_directories(bestScorePath().parent_path(), error);
    std::ofstream file(bestScorePath(), std::ios::trunc);
    file << score << '\n';
}

#endif
