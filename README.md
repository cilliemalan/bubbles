# Bubbles

A fun bubble popping game. 🫧

Pop as many bubbles as you can!

- **Free play** — no timer, no score, no game over. For young children.
- **Timed mode** — pop bubbles to add time and score points. The faster you pop, the faster the bubbles come and the more each one is worth.

The speaker button at the top right of the start screen turns the sounds off and on. The game remembers the choice.

Built with C++20, [raylib](https://www.raylib.com/) and [Box2D](https://box2d.org/). Runs on Linux, Windows, Android and the web.

## Building

You need CMake 3.24 or newer, Ninja and a C++20 compiler. raylib, Box2D and doctest are downloaded by CMake on the first configure.

### Linux

On Debian or Ubuntu, raylib needs the X11 and Wayland development packages (`libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev libxi-dev libgl1-mesa-dev libwayland-dev libxkbcommon-dev`).

```sh
cmake --preset linux
cmake --build --preset linux
ctest --preset linux        # unit tests for the game rules
build/linux/bubbles
```

### Windows (cross-compiled from Linux)

You need a MinGW-w64 toolchain: either [llvm-mingw](https://github.com/mstorsjo/llvm-mingw/releases) unpacked to `~/.local/opt/llvm-mingw` (or wherever `LLVM_MINGW_ROOT` points), or your distribution's `mingw-w64` package.

```sh
cmake --preset windows
cmake --build --preset windows
ctest --preset windows      # needs Wine
```

This produces `build/windows/bubbles.exe`, which needs no extra DLLs. Ship it together with the `assets` folder next to it.

### Android

You need the Android SDK with NDK 28.2.13676358 and the API 35 platform, and a JDK 17 or newer. Point `ANDROID_HOME` at the SDK (or put `sdk.dir=...` in `android/local.properties`) and `JAVA_HOME` at the JDK; the one bundled with Android Studio works.

```sh
cd android
./gradlew assembleDebug     # build android/app/build/outputs/apk/debug/app-debug.apk
./gradlew installDebug      # build and install on a connected device or emulator
```

`./gradlew assembleRelease` builds the optimised APK. It is signed if `~/.android/bubbles-release.properties` (or the file `BUBBLES_KEYSTORE_PROPERTIES` points at) names a keystore; see `android/app/build.gradle.kts`.

The APK holds the game for `arm64-v8a` (phones and tablets) and `x86_64` (the emulator). Gradle only packages it: the game is built by the same `CMakeLists.txt` as the other platforms, as a shared library that a `NativeActivity` loads. The app is landscape only, because raylib does not follow a change of screen size on Android.

### Web

You need the [Emscripten SDK](https://emscripten.org/docs/getting_started/downloads.html), activated in the current shell so that `EMSDK` is set:

```sh
source ~/emsdk/emsdk_env.sh
cmake --preset web
cmake --build --preset web
python3 -m http.server --directory build/web 8000
```

Then open <http://localhost:8000/>.

## Development options

The desktop build accepts a few options for checking the game without playing it:

| Option | Effect |
| --- | --- |
| `--mode free\|timed` | Skip the start screen |
| `--autoplay RATE` | Pop this many bubbles per second automatically |
| `--screenshot FILE` | Save a screenshot, then quit |
| `--after SECONDS` | When to take the screenshot (default 3) |

## Layout

| Path | Contents |
| --- | --- |
| `src/rules/` | The game rules: pace, timer, scoring, spawning. No raylib or Box2D, so they are unit tested. All tuning numbers are in `src/rules/tuning.h`. |
| `src/` | Physics (`field`), drawing (`renderer`), input, audio, storage and the screens (`app`) |
| `assets/` | Shaders and textures; see [assets/README.md](assets/README.md) |
| `tools/` | `make_assets`, which generates the textures |
| `tests/` | Unit tests for the rules |
| `web/` | The HTML page the web build is wrapped in |
| `android/` | The Gradle project that packages the Android app |
| `GLOSSARY.md` | The words this project uses, and what they mean |
| `docs/adr/` | Decisions worth remembering |

## License

This project is licensed under the [MIT License](LICENSE). The placeholder background is CC0; see [assets/README.md](assets/README.md).
