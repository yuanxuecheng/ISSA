add_executable(ssa_tests
    test_main.cpp
    test_core_dsp.cpp
    test_router.cpp
    test_loudness.cpp
    test_ssa.cpp
    test_meter.cpp
    test_layout.cpp
)

target_link_libraries(ssa_tests PRIVATE ssa_dsp)

add_test(NAME ssa_tests COMMAND ssa_tests)
