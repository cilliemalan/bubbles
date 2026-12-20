# Assets

These are placeholders until the game has its own art.

| File | What it is | Source |
| --- | --- | --- |
| `textures/env_sky.jpg` | Background cube map, 1024 px faces | Generated from the panorama below |
| `textures/env_soft.jpg` | Soft cube map for reflections, 128 px faces | Generated from the panorama below |
| `textures/bubble_normal.png` | Sphere normal map every bubble is drawn with | Generated |
| `shaders/` | GLSL, written without a `#version` line (the game adds it) | Written for this project |

The cube maps stack their six faces vertically in the order +X, -X, +Y, -Y, +Z, -Z.

## Panorama

"Sunflowers" by Sergej Majboroda, from [Poly Haven](https://polyhaven.com/a/sunflowers), licensed CC0. The 8K tonemapped JPG was used.

## Regenerating

Build the Linux preset, then from the repository root:

```sh
build/linux/make_assets normalmap assets/textures/bubble_normal.png 512
build/linux/make_assets cubemap sunflowers.jpg assets/textures/env_sky.jpg 1024 assets/textures/env_soft.jpg 128
```
