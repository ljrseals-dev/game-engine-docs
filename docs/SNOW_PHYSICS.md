# Reduced-Order Snow Physics

## Scope and integration boundary

The snow solver is implemented in `engine-physics` as a deterministic C++20 subsystem. It is a CPU simulation module and can be used by the headless engine today. It does not imply a GPU renderer, snow material shader, native window, Niagara integration, or visible real-time graphics.

Public API: `engine/physics/snow.hpp`; implementation: `engine-physics/src/snow.cpp`.

## Physical model

The solver uses the repository's right-handed Y-up world convention. For sub-zero snow, sensible warming follows the closed-form lumped-capacitance solution. When air is at or below 0 °C, snow approaches the air temperature without melting. When air is above 0 °C, the solver computes the time to reach the melting point and applies latent heat only during the remaining substep. It models:

- Sensible heating of sub-zero snow using (c_{ice}=2100\;J/(kg\cdot K)).
- Latent melting using (L_f=334000\;J/kg).
- Convective heat transfer (Q=hA\max(0,T_a-T_s)\Delta t).
- Conversion of melted ice mass to water-equivalent volume at (1000\;kg/m^3).
- A reduced droplet graph with node storage, trail transfer, detached-drip accounting, and explicit evaporation accounting.
- Semi-implicit droplet velocity integration with a linear wind-drag approximation and gravity.
- Distance/frustum LOD, capped by a hero disc of radius (r_h).
- Normal-incidence Fresnel reflectance and shutter-based motion-blur length.

The supplied constants also expose water surface tension, ice/water/air refractive indices, and snow albedo for renderer-side extensions. The current solver does not yet implement multilayer thin-film optics, snowpack stratification, a physical vapor-diffusion evaporation model, or full aerodynamic droplet drag.

## Conservation contract

The authoritative liquid-water ledger obeys:

```
input_m3 == nodes_m3 + drips_m3 + trails_m3 + evaporated_m3
```

Melting transfers mass out of the snow reservoir and adds the corresponding water-equivalent volume to the ledger. Evaporation is an accounted sink, not silently discarded mass. A droplet's visual/kinematic volume is a presentation state and must not be added to the ledger a second time.

The full simulation area is limited to:

```
min(patch_area, pi * hero_radius_m * hero_radius_m)
```

For the default 5 m hero radius, the upper bound is 78.5398 m² regardless of world/map size. The LOD blend is continuous and clamped to [0,1]. Full simulation is additionally gated by the camera frustum and the snow patch position (`FrameInput::snow_patch_position_m`), not by a moving droplet's position. This keeps a nearby snow patch simulating while its emitted droplets travel away.

## Determinism and debug behavior

- Use a fixed simulation timestep independent of render cadence.
- Set `FrameParameters::static_camera` to disable wind for static-camera fault isolation.
- `conservation_debug` validates the liquid ledger after each frame.
- `nan_trap` rejects non-finite state.
- `validate_no_bake` rejects texture metadata containing sun, direct-solar, or view-dependent lighting. The renderer must call it when accepting generated textures; metadata validation alone cannot inspect arbitrary image pixels.

No sunlight term is present in the thermal melt equation or stored texture data. Runtime lighting remains the renderer's responsibility.

## Build and test

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure -R snow
./build/samples/engine_snow_scene
```

The focused test executable covers water conservation, LOD continuity, melt-time scaling with depth under constant above-freezing air temperature, the equal-IOR Fresnel limit, 10,000 static-camera frames with a temperature sweep and NaN checks, no-bake metadata rejection, hero-area bounds, and invalid input rejection.

## Engine wiring

- **Unity:** call `advance_frame` from a fixed-step native plugin or C# wrapper; upload droplet positions and wetness as instance data. Keep GPU particles as presentation only.
- **Unreal:** compile the public header/source into an engine module; own state in a subsystem or actor component; use Niagara only for presentation while the C++ ledger remains authoritative.
- **WebGL:** compile the solver to WASM; use a fixed-step JS accumulator and upload instance data. Fresnel can be evaluated in GLSL.
- **Current Engine Workspace:** the module and headless sample run without a graphics backend. The Null RHI does not display pixels.

## Verification status

Implementation and tests are added on the feature branch. Build and CTest results must be recorded from CI or a local build before describing the integration as verified.
