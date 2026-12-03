add_library(engine-assets INTERFACE)
target_include_directories(engine-assets INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(engine-assets INTERFACE engine-core engine_options)
add_library(Engine::Assets ALIAS engine-assets)
