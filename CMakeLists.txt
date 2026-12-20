cmake_minimum_required(VERSION 3.24)
project(bubbles VERSION 1.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(EMSCRIPTEN OR ANDROID)
    set(BUBBLES_NATIVE OFF)
else()
    set(BUBBLES_NATIVE ON)
endif()
option(BUBBLES_BUILD_TESTS "Build the unit tests" ${BUBBLES_NATIVE})
option(BUBBLES_BUILD_TOOLS "Build the asset generation tool" ${BUBBLES_NATIVE})

if(MINGW)
    # Link the C++ runtime statically so the .exe needs no toolchain DLLs.
    add_link_options(-static)
endif()

include(cmake/Dependencies.cmake)

# Game rules: no raylib, no Box2D, so they can be tested without a window.
add_library(rules STATIC
    src/rules/bubble.cpp
    src/rules/pace.cpp
    src/rules/session.cpp
    src/rules/spawner.cpp
    src/rules/timer.cpp)
target_include_directories(rules PUBLIC src)

set(BUBBLES_SOURCES
    src/app.cpp
    src/audio.cpp
    src/field.cpp
    src/input.cpp
    src/main.cpp
    src/renderer.cpp
    src/storage.cpp)
if(ANDROID)
    # Android loads the game as a shared library from a NativeActivity.
    # raylib's glue supplies the entry point and calls our main().
    add_library(bubbles SHARED ${BUBBLES_SOURCES})
    target_include_directories(bubbles PRIVATE
        ${ANDROID_NDK}/sources/android/native_app_glue)
    target_link_options(bubbles PRIVATE -u ANativeActivity_onCreate)
    # raylib only asks for GLESv2; the ES 3 calls it makes live in GLESv3.
    target_link_libraries(bubbles PRIVATE GLESv3)
else()
    add_executable(bubbles ${BUBBLES_SOURCES})
endif()
target_link_libraries(bubbles PRIVATE rules raylib box2d::box2d)
if(NOT MSVC)
    target_compile_options(rules PRIVATE -Wall -Wextra)
    target_compile_options(bubbles PRIVATE -Wall -Wextra)
endif()

if(EMSCRIPTEN)
    set_target_properties(bubbles PROPERTIES OUTPUT_NAME index SUFFIX ".html")
    target_link_options(bubbles PRIVATE
        --shell-file ${CMAKE_SOURCE_DIR}/web/shell.html
        --preload-file ${CMAKE_SOURCE_DIR}/assets@/assets
        -sALLOW_MEMORY_GROWTH=1
        -sFULL_ES3=1)
    set_property(TARGET bubbles APPEND PROPERTY LINK_DEPENDS
        ${CMAKE_SOURCE_DIR}/web/shell.html)
elseif(ANDROID)
    # Gradle packs the assets into the APK (see android/app/build.gradle.kts).
else()
    # The game looks for its assets next to the executable.
    # Copied on every build so edits to shaders and textures are picked up.
    add_custom_target(assets ALL
        COMMAND ${CMAKE_COMMAND} -E copy_directory_if_different
            ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:bubbles>/assets)
    add_dependencies(bubbles assets)
    if(WIN32)
        # No console window on Windows.
        set_target_properties(bubbles PROPERTIES WIN32_EXECUTABLE ON)
        if(MSVC)
            target_link_options(bubbles PRIVATE /ENTRY:mainCRTStartup)
        endif()
    endif()
endif()

if(BUBBLES_BUILD_TOOLS)
    add_executable(make_assets tools/make_assets.cpp)
    target_link_libraries(make_assets PRIVATE raylib)
endif()

if(BUBBLES_BUILD_TESTS)
    enable_testing()
    add_executable(rules_test tests/rules_test.cpp)
    target_link_libraries(rules_test PRIVATE rules doctest::doctest)
    add_test(NAME rules COMMAND rules_test)
endif()
