set(HEADERS
  demo_benchmark.h
  rtperformance.h)
set(CPPS
  demo_benchmark.cpp
  rtperformance.cpp)

add_library(rtperformance STATIC ${HEADERS} ${CPPS})
target_link_libraries(rtperformance PRIVATE
  ddio
  logger
)
target_include_directories(rtperformance PUBLIC
  $<BUILD_INTERFACE:
    ${PROJECT_SOURCE_DIR}/rtperformance
  >
)

if(BUILD_TESTING)
  add_subdirectory(tests)
endif()
