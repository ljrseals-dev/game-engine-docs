add_executable(engine_tests
    test_math.cpp
    test_allocator.cpp
    test_ecs.cpp
)

target_link_libraries(engine_tests PRIVATE engine-core engine-ecs engine_options)
engine_set_strict_warnings(engine_tests)
engine_enable_sanitizers(engine_tests)

add_test(NAME engine_tests COMMAND engine_tests)
