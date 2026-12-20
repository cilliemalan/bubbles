# raylib over SDL3

The game must run on web, Android, Windows and Linux with custom shaders. We chose raylib over SDL3 because SDL3's GPU API had no web backend when we started, so using SDL on the web would have meant writing raw OpenGL ES anyway, and because raylib supplies windowing, input, audio, textures and shader loading in one library, which suits a small game.

## Consequences

- Rendering is OpenGL only (GL 3.3 on desktop, GLSL ES 3.00 through WebGL 2 on web and OpenGL ES 3 on Android). There is no Vulkan, Direct3D or Metal path.
- Shaders are written once without a `#version` line; the game adds the right one per platform at load time.
- raylib's batch renderer only binds 2D textures, so the cube maps are bound by hand to spare texture units (see `src/renderer.cpp`).
