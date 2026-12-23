add_executable(engine_smoke engine_smoke.cpp)
target_link_libraries(engine_smoke PRIVATE engine-renderer engine_options)
engine_set_strict_warnings(engine_smoke)
engine_enable_sanitizers(engine_smoke)

# Deterministic integration scene exercises ECS, transforms, physics, render graph,
# editor profiling, and Null RHI submission in one executable.
add_executable(engine_scene_integration scene_integration.cpp)
target_link_libraries(engine_scene_integration PRIVATE
    engine-editor engine-physics engine-renderer engine_options
)
engine_set_strict_warnings(engine_scene_integration)
engine_enable_sanitizers(engine_scene_integration)

# Headless reduced-order snow simulation sample; no graphics backend required.
add_executable(engine_snow_scene snow_scene.cpp)
target_link_libraries(engine_snow_scene PRIVATE engine-physics engine_options)
engine_set_strict_warnings(engine_snow_scene)
engine_enable_sanitizers(engine_snow_scene)

if(ENGINE_BUILD_TESTS)
    add_test(NAME engine_scene_integration COMMAND engine_scene_integration)
    add_test(NAME engine_snow_scene COMMAND engine_snow_scene)
endif()

# Native C++ MARBLEBOUND campaign; terminal play and CPU-rendered PPM output.
add_executable(marblebound samples/marblebound.cpp)
target_link_libraries(marblebound PRIVATE marblebound_game engine_options)
engine_set_strict_warnings(marblebound)
engine_enable_sanitizers(marblebound)
