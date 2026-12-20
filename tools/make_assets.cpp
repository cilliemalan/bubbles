// Generates the game's texture assets. Desktop only; not part of the game.
//
//   make_assets normalmap <out.png> <size>
//   make_assets cubemap <panorama.jpg> <out_sky.jpg> <sky_face> <out_soft.jpg> <soft_face>
//
// "normalmap" writes the sphere normal map every bubble is drawn with.
// "cubemap" turns an equirectangular panorama into two cube maps (faces
// stacked vertically in the order +X -X +Y -Y +Z -Z): a sharp one for the
// background and a small soft one for reflections.

#include <raylib.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

namespace {

// The bubble disc fills this fraction of the normal map; the rest is a
// transparent margin so the edge can be antialiased. Keep in step with
// kDiscFraction in src/renderer.cpp.
const float kDiscFraction = 0.96f;

struct Vec3 {
    float x, y, z;
};

int makeNormalMap(const char* outPath, int size) {
    Image image = GenImageColor(size, size, BLANK);
    const float discRadiusPx = 0.5f * size * kDiscFraction;
    for (int y = 0; y < size; ++y) {
        for (int x = 0; x < size; ++x) {
            // Position on the disc: -1..1, y up.
            const float u = ((x + 0.5f) - 0.5f * size) / discRadiusPx;
            const float v = (0.5f * size - (y + 0.5f)) / discRadiusPx;
            const float r = std::sqrt(u * u + v * v);

            Vec3 n;
            if (r < 1.0f) {
                n = {u, v, std::sqrt(1.0f - r * r)};
            } else {
                // Outside the disc: repeat the edge normal so filtering does not bleed.
                n = {u / r, v / r, 0.0f};
            }
            const float coverage = std::clamp((1.0f - r) * discRadiusPx + 0.5f, 0.0f, 1.0f);

            const Color color = {
                static_cast<unsigned char>(std::lround((n.x * 0.5f + 0.5f) * 255.0f)),
                static_cast<unsigned char>(std::lround((n.y * 0.5f + 0.5f) * 255.0f)),
                static_cast<unsigned char>(std::lround((n.z * 0.5f + 0.5f) * 255.0f)),
                static_cast<unsigned char>(std::lround(coverage * 255.0f)),
            };
            ImageDrawPixel(&image, x, y, color);
        }
    }
    const bool ok = ExportImage(image, outPath);
    UnloadImage(image);
    return ok ? 0 : 1;
}

// Direction for a point on a cube face, following the OpenGL cube map
// convention. s and t run -1..1 across the face image (t downwards).
Vec3 faceDirection(int face, float s, float t) {
    switch (face) {
        case 0: return {1.0f, -t, -s};   // +X
        case 1: return {-1.0f, -t, s};   // -X
        case 2: return {s, 1.0f, t};     // +Y
        case 3: return {s, -1.0f, -t};   // -Y
        case 4: return {s, -t, 1.0f};    // +Z
        default: return {-s, -t, -1.0f}; // -Z
    }
}

struct Panorama {
    int width, height;
    Color* pixels;

    Vec3 at(int x, int y) const {
        x = ((x % width) + width) % width;
        y = std::clamp(y, 0, height - 1);
        const Color c = pixels[y * width + x];
        return {static_cast<float>(c.r), static_cast<float>(c.g), static_cast<float>(c.b)};
    }

    Vec3 sample(Vec3 d) const {
        const float len = std::sqrt(d.x * d.x + d.y * d.y + d.z * d.z);
        const float u = std::atan2(d.z, d.x) / (2.0f * PI) + 0.5f;
        const float v = std::acos(std::clamp(d.y / len, -1.0f, 1.0f)) / PI;
        const float fx = u * width - 0.5f;
        const float fy = v * height - 0.5f;
        const int x0 = static_cast<int>(std::floor(fx));
        const int y0 = static_cast<int>(std::floor(fy));
        const float tx = fx - x0;
        const float ty = fy - y0;
        const Vec3 a = at(x0, y0), b = at(x0 + 1, y0), c = at(x0, y0 + 1), e = at(x0 + 1, y0 + 1);
        auto mix = [&](float p, float q, float r, float s) {
            return (p * (1 - tx) + q * tx) * (1 - ty) + (r * (1 - tx) + s * tx) * ty;
        };
        return {mix(a.x, b.x, c.x, e.x), mix(a.y, b.y, c.y, e.y), mix(a.z, b.z, c.z, e.z)};
    }
};

// Renders the six faces as floats, with each pixel averaged over
// samples x samples points.
std::vector<Vec3> renderFaces(const Panorama& panorama, int faceSize, int samples) {
    std::vector<Vec3> out(static_cast<size_t>(faceSize) * faceSize * 6);
    for (int face = 0; face < 6; ++face) {
        for (int y = 0; y < faceSize; ++y) {
            for (int x = 0; x < faceSize; ++x) {
                Vec3 sum = {0, 0, 0};
                for (int sy = 0; sy < samples; ++sy) {
                    for (int sx = 0; sx < samples; ++sx) {
                        const float s = 2.0f * (x + (sx + 0.5f) / samples) / faceSize - 1.0f;
                        const float t = 2.0f * (y + (sy + 0.5f) / samples) / faceSize - 1.0f;
                        const Vec3 c = panorama.sample(faceDirection(face, s, t));
                        sum.x += c.x;
                        sum.y += c.y;
                        sum.z += c.z;
                    }
                }
                const float scale = 1.0f / (samples * samples);
                out[(static_cast<size_t>(face) * faceSize + y) * faceSize + x] = {
                    sum.x * scale, sum.y * scale, sum.z * scale};
            }
        }
    }
    return out;
}

bool exportFaces(const std::vector<Vec3>& faces, int faceSize, const char* outPath) {
    std::vector<unsigned char> bytes(faces.size() * 3);
    for (size_t i = 0; i < faces.size(); ++i) {
        bytes[i * 3 + 0] = static_cast<unsigned char>(std::clamp(std::lround(faces[i].x), 0l, 255l));
        bytes[i * 3 + 1] = static_cast<unsigned char>(std::clamp(std::lround(faces[i].y), 0l, 255l));
        bytes[i * 3 + 2] = static_cast<unsigned char>(std::clamp(std::lround(faces[i].z), 0l, 255l));
    }
    Image image = {bytes.data(), faceSize, faceSize * 6, 1, PIXELFORMAT_UNCOMPRESSED_R8G8B8};
    return ExportImage(image, outPath);
}

int makeCubemaps(const char* inPath, const char* skyPath, int skyFace, const char* softPath,
                 int softFace) {
    Image source = LoadImage(inPath);
    if (source.data == nullptr) {
        std::fprintf(stderr, "could not load %s\n", inPath);
        return 1;
    }
    Color* pixels = LoadImageColors(source);
    const Panorama panorama = {source.width, source.height, pixels};

    const bool skyOk = exportFaces(renderFaces(panorama, skyFace, 2), skyFace, skyPath);
    // Heavy supersampling makes the small map a proper average of the panorama.
    const int softSamples = std::max(2, 2 * skyFace / softFace);
    const bool softOk =
        exportFaces(renderFaces(panorama, softFace, softSamples), softFace, softPath);

    UnloadImageColors(pixels);
    UnloadImage(source);
    return skyOk && softOk ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc == 4 && std::strcmp(argv[1], "normalmap") == 0) {
        return makeNormalMap(argv[2], std::atoi(argv[3]));
    }
    if (argc == 7 && std::strcmp(argv[1], "cubemap") == 0) {
        return makeCubemaps(argv[2], argv[3], std::atoi(argv[4]), argv[5], std::atoi(argv[6]));
    }
    std::fprintf(stderr,
                 "usage:\n"
                 "  make_assets normalmap <out.png> <size>\n"
                 "  make_assets cubemap <panorama.jpg> <out_sky.jpg> <sky_face> <out_soft.jpg> "
                 "<soft_face>\n");
    return 2;
}
