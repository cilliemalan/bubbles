#include "renderer.h"

#include <algorithm>
#include <cmath>

#include <rlgl.h>

namespace {

// The bubble disc fills this fraction of the normal map. Keep in step with
// kDiscFraction in tools/make_assets.cpp.
const float kDiscFraction = 0.96f;

// raylib's batch renderer only binds 2D textures, so the cube maps are bound
// by hand to texture units it never touches.
const int kEnvSkyUnit = 5;
const int kEnvSoftUnit = 6;

const float kTurnSpeed = 0.03f;  // radians per second

#if defined(__EMSCRIPTEN__) || defined(__ANDROID__)
const char* kShaderHeader = "#version 300 es\nprecision highp float;\n";
#else
const char* kShaderHeader = "#version 330\n";
#endif

std::string readText(const std::string& relative) {
    char* text = LoadFileText(assetPath(relative).c_str());
    std::string result = text ? text : "";
    UnloadFileText(text);
    return result;
}

Shader loadShader(const std::string& fragmentFile) {
    const std::string vertex = kShaderHeader + readText("shaders/quad.vs");
    const std::string fragment =
        kShaderHeader + readText("shaders/common.glsl") + readText(fragmentFile);
    return LoadShaderFromMemory(vertex.c_str(), fragment.c_str());
}

TextureCubemap loadCubemap(const std::string& relative) {
    Image image = LoadImage(assetPath(relative).c_str());
    TextureCubemap cubemap = LoadTextureCubemap(image, CUBEMAP_LAYOUT_LINE_VERTICAL);
    UnloadImage(image);
    return cubemap;
}

void setInt(Shader shader, const char* name, int value) {
    SetShaderValue(shader, GetShaderLocation(shader, name), &value, SHADER_UNIFORM_INT);
}

void setFloat(Shader shader, const char* name, float value) {
    SetShaderValue(shader, GetShaderLocation(shader, name), &value, SHADER_UNIFORM_FLOAT);
}

void setVec2(Shader shader, const char* name, Vector2 value) {
    SetShaderValue(shader, GetShaderLocation(shader, name), &value, SHADER_UNIFORM_VEC2);
}

void setVec3(Shader shader, const char* name, Vector3 value) {
    SetShaderValue(shader, GetShaderLocation(shader, name), &value, SHADER_UNIFORM_VEC3);
}

}  // namespace

std::string assetPath(const std::string& relative) {
#if defined(__EMSCRIPTEN__)
    return "/assets/" + relative;
#elif defined(__ANDROID__)
    return relative;  // looked up inside the APK's assets
#else
    return std::string(GetApplicationDirectory()) + "assets/" + relative;
#endif
}

Renderer::Renderer() {
    sky_ = loadShader("shaders/sky.fs");
    bubble_ = loadShader("shaders/bubble.fs");
    bubbleTimeLoc_ = GetShaderLocation(bubble_, "time");

    Image normalImage = LoadImage(assetPath("textures/bubble_normal.png").c_str());
    normalMap_ = LoadTextureFromImage(normalImage);
    UnloadImage(normalImage);
    GenTextureMipmaps(&normalMap_);
    SetTextureFilter(normalMap_, TEXTURE_FILTER_TRILINEAR);

    envSky_ = loadCubemap("textures/env_sky.jpg");
    envSoft_ = loadCubemap("textures/env_soft.jpg");

    setInt(sky_, "envSky", kEnvSkyUnit);
    setInt(bubble_, "envSky", kEnvSkyUnit);
    setInt(bubble_, "envSoft", kEnvSoftUnit);
}

Renderer::~Renderer() {
    UnloadTexture(envSoft_);
    UnloadTexture(envSky_);
    UnloadTexture(normalMap_);
    UnloadShader(bubble_);
    UnloadShader(sky_);
}

void Renderer::beginFrame(float time) {
    rlActiveTextureSlot(kEnvSkyUnit);
    rlEnableTextureCubemap(envSky_.id);
    rlActiveTextureSlot(kEnvSoftUnit);
    rlEnableTextureCubemap(envSoft_.id);
    rlActiveTextureSlot(0);

    // A camera turning slowly on the spot, looking slightly above the horizon.
    const float yaw = time * kTurnSpeed;
    const float pitch = 0.14f + 0.05f * std::sin(time * 0.11f);
    const Vector3 forward = {std::cos(pitch) * std::cos(yaw), std::sin(pitch),
                             std::cos(pitch) * std::sin(yaw)};
    const Vector3 right = {-std::sin(yaw), 0.0f, std::cos(yaw)};
    const Vector3 up = {right.y * forward.z - right.z * forward.y,
                        right.z * forward.x - right.x * forward.z,
                        right.x * forward.y - right.y * forward.x};

    const Vector2 resolution = {static_cast<float>(GetRenderWidth()),
                                static_cast<float>(GetRenderHeight())};
    // 60 degrees across the smaller screen dimension, in any orientation.
    const float aspect = resolution.x / std::max(1.0f, resolution.y);
    const float tanHalfFov = std::tan(30.0f * DEG2RAD) / std::min(1.0f, aspect);

    for (Shader shader : {sky_, bubble_}) {
        setVec2(shader, "resolution", resolution);
        setVec3(shader, "camRight", right);
        setVec3(shader, "camUp", up);
        setVec3(shader, "camForward", forward);
        setFloat(shader, "tanHalfFov", tanHalfFov);
    }
    SetShaderValue(bubble_, bubbleTimeLoc_, &time, SHADER_UNIFORM_FLOAT);
}

void Renderer::drawBackground() {
    BeginShaderMode(sky_);
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), WHITE);
    EndShaderMode();
}

void Renderer::beginBubbles() { BeginShaderMode(bubble_); }

void Renderer::drawBubble(Vector2 centre, float radius, bool rainbow, float seed, float opacity) {
    const float half = radius / kDiscFraction;
    const Rectangle source = {0.0f, 0.0f, static_cast<float>(normalMap_.width),
                              static_cast<float>(normalMap_.height)};
    const Rectangle dest = {centre.x, centre.y, 2.0f * half, 2.0f * half};
    const Color params = {
        static_cast<unsigned char>(rainbow ? 255 : 0),
        static_cast<unsigned char>(std::clamp(seed, 0.0f, 1.0f) * 255.0f),
        0,
        static_cast<unsigned char>(std::clamp(opacity, 0.0f, 1.0f) * 255.0f),
    };
    DrawTexturePro(normalMap_, source, dest, {half, half}, 0.0f, params);
}

void Renderer::endBubbles() { EndShaderMode(); }
