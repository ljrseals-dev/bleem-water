# bleem-water

Water rendering in the spirit of bleem!: leave the game simple, do the clever work in the renderer.

The engine draws a 320x180 map of class colors. A C99 CPU enhancer rebuilds it at 1280x720.
No GPU, no dependencies, integer math and lookup tables in the pixel loop.

## Run

    make run          # 48 frames in out/
    make video        # needs ffmpeg

## Layers

Second argument is a bitmask: `./bleem-water 48 127`

| Bit | Layer |
|----:|-------|
| 1 | Base color (always on) |
| 2 | Depth absorption and pebble bed |
| 4 | Fresnel sky and float reflection |
| 8 | Refraction of the bed (needs 2 or 16) |
| 16 | Voronoi caustics |
| 32 | Specular glints |
| 64 | Foam and splash |

For A/B tests: `3` is base + depth, `127` is everything.

## StreamRender-H3 bridge

`out/semantic_*.ppm` uses a flat class palette, so it can serve as a starting point for a
diffusion renderer's semantic video. This repo does not include or call any model, and a
water scene would likely need its own training data.

## Limits

These are screen-space approximations, not fluid simulation. bleem! used hand-written x86;
this is portable C, so SIMD and threads are the obvious next speedups.
