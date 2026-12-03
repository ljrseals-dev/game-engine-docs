# Advanced Retro Sprite System

## Purpose

The engine-sprites module is a standalone C++20 sprite module for layered 2D arcade games. It uses historical indexed-palette techniques as a first-class asset format while allowing modern RGBA assets and compositing. It is an engine module, not a separate runtime or authoring service.

## Implemented contracts

- **Indexed 4-bpp textures:** two 4-bit indices per byte, low nibble first, 16-color palette lookup, palette index zero transparent.
- **RGBA8 textures:** straight-alpha pixels, stored internally as byte channels.
- **Palette cycling:** configurable inclusive palette range, with index zero protected from cycling and deterministic elapsed-time advancement.
- **Sprite atlas metadata:** named source rectangles, duplicate-name rejection, stable lookup.
- **Animation clips:** frame rectangles, per-frame duration, looping/non-looping playback, and one event id returned for the last frame boundary crossed by an update.
- **Sprite transforms:** floating-point position, independent X/Y scale, horizontal/vertical flip, tint, opacity, and layer/order sorting.
- **Compositing:** opaque, straight alpha, premultiplied alpha, additive, multiply, screen, and alpha-key modes.
- **CPU reference compositor:** deterministic nearest-neighbour sampling, clipping before pixel iteration, and stable ordering.
- **Telemetry:** submitted/visible sprites, material draw-call batches, tested/written pixels, transparent skips, clipped pixels, and indexed-palette lookups.

## Historical behavior and modern extension

The indexed format reproduces the important Neo Geo-era convention of 4-bit pixel indices with palette entry zero reserved for transparency. The original hardware used 16×16 character tiles, sprite strips, palette banks, per-character flips, and hardware shrink coefficients. This module deliberately keeps source rectangles and palette indices independent of a fixed tile size, so 16×16 art can be packed into atlases without forcing all modern sprites to use that size.

The renderer supports both shrink and enlargement through nearest-neighbour scale factors. It does not claim cycle-accurate Neo Geo hardware emulation, native C-ROM/S-ROM decoding, SCB register emulation, or original hardware scanline limits.

## Transparency and blending rules

- Indexed4 palette index zero is transparent regardless of the palette's stored color zero.
- RGBA8 uses the pixel alpha channel.
- Alpha expects straight-alpha RGB.
- PremultipliedAlpha expects premultiplied RGB values in the source texture.
- ColorKey treats zero-alpha pixels as transparent and surviving pixels as opaque.
- Opacity is constrained to (0, 1]; non-finite transforms and non-positive scales are rejected at submission.

## Build and test

The module is built as engine-sprites and exported as Engine::Sprites. The test executable engine_test_sprites is registered with CTest and renders a deterministic pixel scene into the CPU surface. The scene verifies palette cycling, transparent index handling, alpha compositing, layer order, flips, scaling, clipping, animation events, blend paths, and telemetry. CI runs it in Debug, Debug + ASan/UBSan, and Release configurations.

The CPU compositor proves actual pixel output and sprite logic. It is not a GPU renderer. The current RHI has only the Null backend, so Vulkan/D3D12/Metal/WebGPU submission, native window presentation, GPU texture upload, shaders, and GPU timing remain future backend work.

## Telemetry interpretation

draw_calls counts contiguous batches with the same texture, palette, blend mode, and layer after stable layer/order sorting. It is a CPU-side batch estimate, not a count of hardware or GPU commands. Pixel counters describe the CPU reference compositor and are intended for regression tests and scene diagnostics, not performance claims.
