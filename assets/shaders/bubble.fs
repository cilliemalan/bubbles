// A bubble: a flat quad whose normal map makes it reflect and refract the
// cube map environment like a sphere.
//
// Per-bubble values arrive in the vertex colour:
//   r = rainbow amount, g = random seed, a = opacity.
uniform sampler2D texture0;   // sphere normal map; alpha is the disc coverage
uniform samplerCube envSky;   // sharp environment, seen through the bubble
uniform samplerCube envSoft;  // soft environment, for reflections
uniform float time;

const float TAU = 6.2831853;

vec3 film(float phase) {
    return 0.5 + 0.5 * cos(TAU * (phase + vec3(0.0, 0.33, 0.67)));
}

void main() {
    vec4 texel = texture(texture0, fragTexCoord);
    if (texel.a < 0.004) discard;

    float rainbow = fragColor.r;
    float seed = fragColor.g;

    // Normal in view space: x right, y up, z towards the viewer.
    vec3 n = normalize(texel.xyz * 2.0 - 1.0);
    vec3 planar = n.x * camRight + n.y * camUp;
    vec3 nearWall = planar - n.z * camForward;   // front of the bubble
    vec3 farWall = -planar - n.z * camForward;   // inside of the back of the bubble

    vec3 view = viewRay(gl_FragCoord.xy);
    float facing = clamp(n.z, 0.0, 1.0);
    float edge = 1.0 - facing;

    // Refraction: a thin film barely bends light, mostly near the edge.
    vec3 bent = refract(view, nearWall, 0.97);
    if (dot(bent, bent) < 0.5) bent = view;
    vec3 through = texture(envSky, bent).rgb;

    // Reflection: the near wall, plus the upside-down image from the far wall.
    vec3 mirror = 0.65 * texture(envSoft, reflect(view, nearWall)).rgb
                + 0.35 * texture(envSoft, reflect(view, farWall)).rgb;
    float fresnel = 0.10 + 0.80 * pow(edge, 2.5);
    vec3 color = mix(through, mirror * 1.15, fresnel);

    // Soap film colours, swirling slowly.
    float swirl = 0.18 * sin(3.0 * n.x + 0.7 * time + TAU * seed)
                + 0.18 * sin(4.0 * n.y - 0.5 * time + 2.0 * TAU * seed);
    vec3 plainFilm = film(1.3 * edge + swirl + seed);
    color += plainFilm * (0.05 + 0.30 * pow(edge, 1.5)) * (1.0 - rainbow);

    vec3 rainbowFilm = film(1.6 * edge + 2.0 * swirl + seed + 0.25 * time);
    color = mix(color, color * 0.45 + rainbowFilm * 0.85, 0.75 * rainbow);

    // Highlights and a bright rim so bubbles stand out from the background.
    float keyLight = pow(max(dot(n, normalize(vec3(-0.45, 0.55, 0.70))), 0.0), 90.0);
    float fillLight = pow(max(dot(n, normalize(vec3(0.50, -0.55, 0.67))), 0.0), 40.0);
    color += vec3(0.9 * keyLight + 0.22 * fillLight);
    color += vec3(0.28 * pow(edge, 6.0));

    finalColor = vec4(color, texel.a * fragColor.a);
}
