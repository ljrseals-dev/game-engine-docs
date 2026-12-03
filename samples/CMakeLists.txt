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

if(ENGINE_BUILD_TESTS)
    add_test(NAME engine_scene_integration COMMAND engine_scene_integration)
endif()
