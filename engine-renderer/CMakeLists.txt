add_library(engine-renderer INTERFACE)
target_include_directories(engine-renderer INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(engine-renderer INTERFACE engine-rhi engine-ecs engine_options)
add_library(Engine::Renderer ALIAS engine-renderer)
