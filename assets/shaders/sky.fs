// Background: the cube map seen along each pixel's view ray.
uniform samplerCube envSky;

void main() {
    finalColor = vec4(texture(envSky, viewRay(gl_FragCoord.xy)).rgb, 1.0);
}
