add_library(engine-editor INTERFACE)
target_include_directories(engine-editor INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(engine-editor INTERFACE engine-renderer engine-ecs engine_options)
add_library(Engine::Editor ALIAS engine-editor)
