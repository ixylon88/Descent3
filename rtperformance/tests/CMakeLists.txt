set(CMAKE_FOLDER "tests")

add_executable(demo_benchmark_tests demo_benchmark_tests.cpp)
target_link_libraries(demo_benchmark_tests PRIVATE GTest::gtest_main rtperformance)
gtest_discover_tests(demo_benchmark_tests)

if(NOT WIN32)
  return()
endif()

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
