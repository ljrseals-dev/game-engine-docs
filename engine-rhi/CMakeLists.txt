add_library(engine-rhi INTERFACE)
target_include_directories(engine-rhi INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
    $<INSTALL_INTERFACE:include>
)
target_link_libraries(engine-rhi INTERFACE engine-core engine_options)
add_library(Engine::Rhi ALIAS engine-rhi)
