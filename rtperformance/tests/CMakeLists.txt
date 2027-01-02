set(CMAKE_FOLDER "tests")

# Exercise the Windows profiler in both CI configurations. Only the test
# executable opts into profiling in Release. The game keeps its usual flags.
add_executable(rtperformance_tests
  rtperformance_tests.cpp
  ../rtperformance.cpp
)
target_compile_definitions(rtperformance_tests PRIVATE $<$<CONFIG:Release>:USE_RTP>)
target_include_directories(rtperformance_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/..)
target_link_libraries(rtperformance_tests PRIVATE GTest::gtest_main cfile ddio logger)

gtest_discover_tests(rtperformance_tests)
