# Reduced-Order Environment and Video Solvers

## Scope

This document extends the CPU snow subsystem with testable reduced-order kernels for volcanic, swamp, crystal-cavern, and tundra scenes. Public API: `engine/physics/environment_solvers.hpp`; implementation: `engine-physics/src/environment_solvers.cpp`. These are deterministic CPU reference solvers and renderer-facing scalar helpers, not full CFD, radiative transfer, anisotropic Maxwell optics, geomechanics, or a GPU renderer.

## Conservation contracts

Each environment owns an explicit ledger. All terms use the same physical quantity and units; transfers must move quantities between ledger compartments rather than duplicate them.

| Environment | Conservation invariant | Notes |
|---|---|---|
| Snow | (V_{input}=V_{nodes}+V_{drips}+V_{trails}+V_{evaporated}) | Liquid-water-equivalent volume; see [Snow Physics](SNOW_PHYSICS.md). |
| Volcanic | (E_{input}=E_{stored}+E_{radiated}+E_{conducted}) | Thermal energy in joules. The radial kernel is a local intensity/flux profile, not by itself a globally normalized energy source. |
| Swamp | (V_{gas,input}=V_{attached}+V_{rising}+V_{escaped}) | Gas volume at a consistent reference pressure and temperature. Dissolution must be an additional explicit ledger compartment if enabled. |
| Crystal | (m_{mineral,input}=m_{deposited}+m_{remaining/dissolved}) | Mineral mass in kilograms; deposition changes compartment, not total mass. |
| Tundra | (m_{water,input}=m_{liquid}+m_{ice}+m_{runoff}+m_{evaporated}) | Water mass in kilograms; freezing is a liquid-to-ice transfer. |

The corresponding `*_conserved` functions reject non-finite, negative, or unbalanced state. The engine integration must call the relevant check after every state update, not only at scene shutdown.

## Solver models and limitations

### Volcanic

- Radial heat profile: (q(r)=Q_0/[1+(r/R)^2]). Here (Q_0) is the centerline flux in W/m² and (R) is a characteristic radius in metres. This profile is not integrable to a finite total power over an infinite plane; a production source must define a finite support and normalize its area integral if (Q_0) represents total watts.
- Heat-shimmer offset proxy: (|
abla n|,L,S), where the refractive-index gradient is 1/m, path length is m, and pixel scale is px/rad. This is a small-angle screen-space approximation.

### Swamp

- Tate detachment mass: (m=2pi rgamma/g), a quasi-static capillary approximation. Contact-line geometry and dynamic wetting can change the coefficient.
- Stokes rise speed: (v=2(ho_l-ho_g)gr^2/(9mu)). Use only for low Reynolds number, approximately spherical bubbles; switch to a drag-correlation model outside that regime.

### Crystal

- Normal-incidence Fresnel reflectance: (R=[(n_1-n_2)/(n_1+n_2)]^2).
- The birefringent deviation helper is a reduced scalar Snell approximation. It returns zero for an isotropic material. It is not a full uniaxial-crystal ray solver: crystal optic-axis orientation, polarization, walk-off and wavelength dependence must be added for physically complete hero shots.

### Tundra

- Clausius–Clapeyron pressure proxy: (P=ho_i L_fDelta T/T_m). It is a thermodynamic pressure scale, not a standalone prediction of soil heave displacement. Actual frost heave requires permeability, soil stress, unfrozen-water curves and a moving ice lens.
- Refreeze fraction is a clamped linear transition over a configured temperature band; it is a stable reduced-order phase blend, not a nucleation model.

## Video-facing schema

| Name | Symbol | Type / range | Units | Drives |
|---|---|---|---|---|
| Frame rate | (f) | enum: 24, 30, 60 | frames/s | render cadence |
| Fixed physics step | (Delta t) | positive float | s | deterministic solver |
| Shutter angle | (	heta) | 0–360 | degrees | motion blur exposure |
| Exposure time | (t_e=	heta/(360f)) | derived | s | blur length |
| Hero radius | (r_h) | 3–8, default 5 | m | full-sim budget |
| LOD scale | (k) | 0.5–2 | unitless | blend radius |
| Camera position | (c) | vec3 finite | m | distance and frustum tests |
| Sun direction/intensity | (s,I_s) | runtime uniforms | direction, W/m² | dynamic lighting only |
| Haze | (eta) | 0–1 | unitless | atmospheric scattering |
| Wetness | (w) | 0–1 | unitless | roughness/specular response |
| Trail lifetime | (	au) | 0.5–30 | s | trail decay |
| Event rate | (lambda) | nonnegative | events/s | deterministic seeded event sampling |
| Particle budget | (N_p) | nonnegative integer | particles | per-view VFX budget |
| CA amount | (c_{CA}) | 0–3 | px | optional cinematic chromatic aberration |

Motion blur length is (L_b=|v|\theta/(360f)). For a fixed frame rate and shutter angle, it is proportional to speed. The LOD blend is (b=clamp((r_hk-d)/(r_hk),0,1)). It is continuous at the blend boundary. Full simulation must be restricted to a spatial disc or explicitly bounded local-source zones, with area no greater than (pi r_h^2) per hero region; do not allocate or iterate a full-resolution world map.

## Per-frame integration contract

Use a fixed-step accumulator independent of render cadence. The following pseudocode is the required renderer boundary:

```cpp
accumulator += real_frame_seconds;
while (accumulator >= fixed_dt) {
    const double t = simulation_time;
    const CameraSnapshot cam = camera_snapshot();
    for (Patch& p : spatial_index.query_disc(cam.position, hero_radius * lod_scale)) {
        const bool hero = in_frustum(p.bounds, cam) &&
                          distance(p.position, cam.position) <= hero_radius;
        const double blend = lod_blend(distance(p.position, cam.position),
                                        hero_radius, lod_scale);
        const Vec3 wind_active = static_cam ? Vec3{} : weather.wind;
        if (hero) simulate_environment(p, fixed_dt, wind_active);
        else update_cheap_lod_state(p, blend, fixed_dt);
        assert_environment_conservation(p.ledger);
        assert_all_finite(p.state);
    }
    accumulator -= fixed_dt;
    simulation_time += fixed_dt;
}
for (const RenderParticle& p : visible_particles) {
    const double wet = sample_wetness(p.position) *
                       trail_fade(simulation_time, trail_lifetime);
    const double blur = length(p.velocity) * shutter_angle / (360.0 * fps);
    upload_instance(p, wet, blur);
}
bind_runtime_sun_uniforms(); // never write sun terms into texture assets
```

Poisson drip/bubble/ember events must use a seeded deterministic generator for replayable tests. If events transfer conserved material, debit the source compartment exactly once at event creation. Visual particles are not a second physical ledger.

## Debug modes

- **STATIC_CAM:** lock camera and set wind to zero; sweep temperature or source strength.
- **CONSERVATION:** assert the active environment ledger after every fixed step.
- **NO_BAKE:** reject texture metadata containing direct-sun or view-dependent lighting. Metadata is a contract, not proof that arbitrary image pixels are clean.
- **NAN_TRAP:** check every scalar/vector state before and after solver updates.

## Tests and build

The C++ test executable `engine_test_environment_solvers` checks each environment's conservation ledger, volcanic radial falloff, Tate/Stokes scaling, crystal isotropic and Fresnel limits, tundra zero/linear pressure behavior, LOD continuity, shutter blur, no-bake metadata and 10,000 finite static-camera updates.

```sh
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --parallel
ctest --test-dir build --output-on-failure -R 'snow|environment_solvers'
```

These commands are instructions, not claims that they have been run for this commit. CI evidence must be associated with the exact head SHA.

## Engine wiring

- **Unity:** compile as a native C++ plugin or wrap the API; drive it from a fixed-step simulation callback. Upload only instance buffers, wetness and event records to rendering.
- **Unreal:** add the source to an engine module/subsystem. Keep conservation ledgers authoritative in C++; Niagara handles presentation-only particles.
- **WebGL:** compile the solver library to WASM; run a fixed-step accumulator in JavaScript and pass packed state to WebGL buffers. Evaluate Fresnel and heat-shimmer distortion in shaders.
- **This repository:** current Null RHI is headless. The sample/test path validates simulation data but does not render pixels, execute GPU shaders, or produce video files.

## Verification boundary

The environment solvers are intentionally reduced-order and expose their assumptions. They are not a claim of production-calibrated geophysical accuracy. Validate parameter ranges against target materials and camera scale before using the values for final cinematic or gameplay decisions.
