add_library(engine-physics INTERFACE)
target_include_directories(engine-physics INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(engine-physics INTERFACE engine-core engine-ecs engine_options)
add_library(Engine::Physics ALIAS engine-physics)
