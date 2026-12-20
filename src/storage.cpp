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

bool loadMuted() {
    return EM_ASM_INT({
        try {
            return window.localStorage.getItem('bubbles.muted') === '1' ? 1 : 0;
        } catch (e) {
            return 0;
        }
    }) != 0;
}

void saveMuted(bool muted) {
    EM_ASM({
        try {
            window.localStorage.setItem('bubbles.muted', $0 ? '1' : '0');
        } catch (e) {
        }
    }, muted ? 1 : 0);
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

// The directory this game keeps its files in.
std::filesystem::path dataDirectory() {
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
    return dir / "bubbles";
}

int loadNumber(const char* fileName) {
    std::ifstream file(dataDirectory() / fileName);
    int number = 0;
    file >> number;
    return file ? number : 0;
}

void saveNumber(const char* fileName, int number) {
    std::error_code error;
    std::filesystem::create_directories(dataDirectory(), error);
    std::ofstream file(dataDirectory() / fileName, std::ios::trunc);
    file << number << '\n';
}

}  // namespace

int loadBestScore() { return loadNumber("best_score.txt"); }
void saveBestScore(int score) { saveNumber("best_score.txt", score); }

bool loadMuted() { return loadNumber("muted.txt") != 0; }
void saveMuted(bool muted) { saveNumber("muted.txt", muted ? 1 : 0); }

#endif
