// Prepended to every fragment shader.
in vec2 fragTexCoord;
in vec4 fragColor;
out vec4 finalColor;

uniform vec2 resolution;   // framebuffer size in pixels
uniform vec3 camRight;
uniform vec3 camUp;
uniform vec3 camForward;
uniform float tanHalfFov;  // of the vertical field of view

// World-space direction of the view ray through a framebuffer pixel.
vec3 viewRay(vec2 fragCoord) {
    vec2 ndc = fragCoord / resolution * 2.0 - 1.0;
    ndc.x *= resolution.x / resolution.y;
    return normalize(camForward + tanHalfFov * (ndc.x * camRight + ndc.y * camUp));
}
