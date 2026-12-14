# Aetherion Landscapes — Happy Little Worlds

**Project:** Aetherion landscape-generation integration  
**Engine repository:** `ljrseals-dev/game-engine-docs`  
**Working branch:** `blackoutStreets-Hammer`  
**Studio / reference workflow:** Aetherion Studio  
**Vegetation source:** `ljrseals-dev/TreeGen`  
**Author:** Lewis James Seals Jr.  
**Organization:** LEWIS Seals Publishing L3C

## 1. Purpose and boundary

Define a reproducible landscape-scene pipeline for picturesque wilderness environments: mountain lakes, wooded valleys, waterfalls, streams, meadows, rocky ridges, cabins, trails, and seasonal scenes. The visual direction takes broad inspiration from the calm, layered composition and wet-on-wet landscape-painting tradition popularized by Bob Ross. It must not copy a particular painting or imply affiliation or endorsement.

This document specifies an integration target. It does **not** claim that the current engine can render a visible landscape. The repository currently has a deterministic Null RHI backend, headless renderer submission, validated engine-native mesh serialization, and no FBX/glTF interchange importer, native GPU backend, graphical editor, or visible presentation surface. Aetherion Studio's image-generation workflow is a separate authoring/reference tool; it is not a required runtime dependency.

## 2. System shape

Use one versioned, deterministic `LandscapeSpec` as the shared source of truth for:

1. Aetherion Studio prompt/reference generation.
2. Procedural terrain, water, sky, lighting, and atmosphere planning.
3. TreeGen vegetation selection and placement.
4. Engine scene assembly and future rendering.
5. Reproducibility manifests and validation reports.

The engine runtime must be able to consume a saved specification and locally available assets without network access. Image-generation services, model runtimes, and Unreal Editor scripting must remain optional authoring/import paths, not runtime requirements.

### LandscapeSpec fields

The first schema revision should include:

| Group | Required fields |
|---|---|
| Identity | schema version, stable scene ID, human-readable title |
| Reproducibility | 64-bit seed, generator/version identifiers |
| Environment | biome, season, weather preset, time-of-day |
| Terrain | world bounds, height-field source or procedural profile, resolution, erosion/detail parameters |
| Water | water bodies, flow direction, levels, waterfall/stream segments, reflection intent |
| Composition | camera transform, focal target, foreground/midground/background regions, horizon, negative-space zones |
| Vegetation | TreeGen catalog reference, species IDs, density bands, slope/elevation limits, spacing, scale ranges |
| Structures | optional cabin, bridge, trail, rocks, and authored prop references |
| Atmosphere | fog/haze parameters, cloud coverage, sun direction and intensity |
| Output | preview/reference settings, asset manifest path, validation status |

All numeric inputs must be finite and range-checked. Coordinate values use the engine's locked right-handed, Y-up convention. Matrices remain column-major and projection depth remains [0, 1]. Serialization must be versioned and deterministic; a seed alone is insufficient if generator versions or asset manifests are omitted.

## 3. Composition and environment planning

The composition planner should arrange a readable scene rather than scatter objects uniformly.

- **Foreground:** framing trees, grasses, rocks, shoreline details, or a trail entrance.
- **Midground:** lake, river bend, meadow, waterfall, cabin, or bridge as the primary visual anchor.
- **Background:** layered foothills and mountain silhouettes with progressively reduced contrast and detail.
- **Sky:** cloud bands and open sky balanced against the mountain profile.
- **Depth:** atmospheric perspective must be driven by explicit distance-aware parameters, not baked into reusable albedo textures.
- **Lighting:** sun direction, intensity, sky contribution, and time-of-day are scene/runtime data.
- **Water:** surface level, flow direction, shoreline, and reflection intent are explicit scene properties.

The planner should expose composition constraints (safe camera region, focal target, foreground framing bounds, and negative space) so a scene remains coherent across seeds. Randomness is seeded and bounded by those constraints.

## 4. TreeGen vegetation integration

TreeGen is an external, separately maintained asset source. Its documented Unreal Engine 5 package contains 36 generated tree species, each packaged as FBX static meshes with two LODs, a trunk collision shape, and 512×512 PBR textures. Its package also includes an Unreal Editor Python import/material script and a generator documented to support a larger species catalog.

Preserve the source package and its provenance. Do not rewrite, rename, or silently modify TreeGen assets as part of this engine integration.

### Asset contract

- Preserve both supplied LOD meshes and their intended profile ordering.
- Preserve trunk collision data where the target importer can represent it.
- Preserve base-color, normal, and packed AO/roughness/metallic texture channel semantics.
- Preserve masked/two-sided foliage behavior and alpha cutoff metadata.
- Record source repository, source revision/archive digest, species identifier, source file paths, texture paths, LOD mapping, collision mapping, and license in the asset manifest.
- Validate file signatures, lengths, finite vertex attributes, indices, texture dimensions, and material references before accepting imported assets.
- Fail closed on malformed or incomplete asset sets; do not partially replace a previously valid catalog.

The TreeGen Unreal importer is an Unreal Editor workflow. It is not an importer for this C++ engine. A future engine-native FBX/glTF importer must be implemented and tested independently; until then, TreeGen assets may be referenced by the design and authoring pipeline but cannot be claimed as directly loadable engine assets.

### Placement rules

Vegetation placement must be deterministic and biome-aware:

- Filter species by biome and season metadata.
- Reject placements outside allowed elevation and slope ranges.
- Enforce minimum spacing and avoid obvious overlap with water, paths, structures, and camera focal regions.
- Use density bands and clustered distributions with clearings; avoid uniform grids and unrestricted random scatter.
- Select LOD from camera distance and screen-space contribution once a renderer supports it.
- Keep collision representation separate from visual foliage cards.
- Store the seed and final transforms in the scene manifest so a placement can be reproduced exactly.

## 5. Terrain, water, and atmosphere

The first implementation should use bounded procedural height fields and explicit scene primitives. Keep the authoring parameters separate from generated buffers so the scene can be regenerated.

Terrain profiles should support ridgelines, basins, valleys, plateaus, and shoreline transitions. Any erosion or hydrology approximation must document its model and limitations; do not label a stylized height-field operation as physically accurate erosion.

Waterfalls and streams should be represented as explicit connected segments with source, destination, width, level, and flow direction. Water conservation claims belong only to a solver with an actual documented ledger; visual water movement alone is not a physical simulation.

Atmospheric haze and lighting remain runtime scene parameters. Do not bake direct sunlight or view-dependent lighting into reusable TreeGen albedo textures. Preserve source textures and authoring masters.

## 6. Aetherion Studio relationship

Aetherion Studio may use the LandscapeSpec to produce a painterly image prompt, concept reference, or deterministic procedural preview. The same specification should be usable by the engine scene builder so the reference and 3D scene share biome, season, composition, camera intent, and major landmarks.

Generated images must be labeled as generated references, not as engine renders. Procedural previews, image-model outputs, imported assets, and final engine renders must have distinct provenance entries. Never fabricate a model inference result or claim an image came from the engine when it did not.

## 7. Engine implementation phases

| Gate | Deliverable | Acceptance evidence |
|---|---|---|
| A — Schema | Versioned LandscapeSpec data model, validation, deterministic serialization | Unit tests for valid, invalid, boundary, and round-trip cases |
| B — Planning | Seeded composition, terrain profile, water graph, and vegetation placement plans | Golden deterministic fixtures; finite/range and placement constraint tests |
| C — Asset catalog | TreeGen manifest reader and asset-set validator | Fixture tests for missing files, malformed metadata, texture/channel mapping, and provenance |
| D — Interchange | Engine-native FBX/glTF import path or a documented offline conversion tool | Hostile-input tests, LOD/material/collision preservation, reproducible import report |
| E — Scene assembly | ECS entities/components for terrain, water, trees, structures, camera, and environment | Headless scene integration test; deterministic entity/transform output |
| F — Rendering | Native graphics backend, shaders, materials, foliage, water, sky, and presentation | Visible end-to-end frame on a declared supported platform; GPU validation |
| G — Studio bridge | Optional export/import of LandscapeSpec and reference-image manifest | Offline round-trip tests; no runtime network dependency |

Do not skip gates. The current engine can target schema, planning, manifest validation, and headless scene data first. It cannot satisfy Gate F with the existing Null backend.

## 8. Testing and verification

Required tests should cover:

- Schema version rejection, unknown-field policy, malformed input, non-finite values, and serialization round trips.
- Same seed + same generator version + same asset manifest produces byte-identical canonical plans.
- Different seeds produce valid plans without violating hard placement constraints.
- Trees never spawn outside terrain bounds or configured slope/elevation ranges.
- Water and path exclusions, minimum spacing, and camera focal-region exclusions.
- Missing/duplicate species IDs, absent LODs, malformed collision metadata, and mismatched texture channels.
- Asset provenance completeness and stable manifest hashing.
- Scene assembly preserves right-handed Y-up transforms and the engine's matrix/depth conventions.

Verification commands for the repository remain the documented CMake configure/build/CTest workflows. They must be run against the actual branch head before reporting success. Unreal Editor import and visible GPU rendering require their respective environments and must be marked **NOT RUN** when unavailable.

## 9. Non-goals and safeguards

- No runtime LLM, image-generation service, telemetry, analytics SDK, or network requirement.
- No automatic download of TreeGen assets.
- No modification of the upstream TreeGen repository.
- No claim that the Null RHI renders pixels.
- No claim that engine-native FBX/glTF import, PBR, GPU foliage, water shaders, or a graphical scene editor already exists.
- No unbounded full-world high-resolution simulation; use bounded regions, deterministic LOD planning, and explicit budgets.
- No silent asset/license changes or removal of source provenance.

## 10. Upstream references

- Aetherion Studio: https://github.com/ljrseals-dev/aetherion-studio
- TreeGen: https://github.com/ljrseals-dev/TreeGen
- Engine workspace: https://github.com/ljrseals-dev/game-engine-docs

The TreeGen package's README is the authority for its current asset layout, material channel conventions, importer behavior, and generator usage. Recheck its revision and license before each asset ingestion; this document does not freeze an upstream revision.
