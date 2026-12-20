#pragma once

#include <string>

#include <raylib.h>

// Full path of a file in the assets folder.
std::string assetPath(const std::string& relative);

// Draws the cube map background and the bubbles that reflect and refract it.
class Renderer {
public:
    Renderer();
    ~Renderer();
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Call once per frame, before drawing. The view turns slowly with time.
    void beginFrame(float time);

    void drawBackground();

    // Bubbles must be drawn between beginBubbles() and endBubbles().
    void beginBubbles();
    void drawBubble(Vector2 centre, float radius, bool rainbow, float seed, float opacity = 1.0f);
    void endBubbles();

private:
    Shader sky_;
    Shader bubble_;
    Texture2D normalMap_;
    TextureCubemap envSky_;
    TextureCubemap envSoft_;
    int bubbleTimeLoc_ = -1;
};
