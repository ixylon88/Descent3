set(CMAKE_FOLDER "tests")
set(engine "${PROJECT_SOURCE_DIR}/Descent3")

# These functions live in the game executable, alongside graphics and audio.
# Compile their actual bodies against a small level fixture. Never substitute
# a copy of the pre-localization startup order when testing a different branch.
function(engine_section name source first last)
  set(path "${engine}/${source}")
  set_property(DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${path}")
  file(READ "${path}" code)
  string(FIND "${code}" "${first}" start)
  if(start LESS 0)
    message(FATAL_ERROR "Missing start of ${name} in ${source}. Check the mission goal test fixture.")
  endif()
  string(LENGTH "${first}" skip)
  math(EXPR start "${start} + ${skip}")
  string(SUBSTRING "${code}" ${start} -1 code)
  string(FIND "${code}" "${last}" stop)
  if(stop LESS 1)
    message(FATAL_ERROR "Missing end of ${name} in ${source}. Check the mission goal test fixture.")
  endif()
  string(SUBSTRING "${code}" 0 ${stop} body)
  file(CONFIGURE OUTPUT "${name}.inc" CONTENT "${body}" @ONLY)
endfunction()

engine_section(start_scripts gamesequence.cpp "Cinematic_LevelInit();" "Gametime = 0.0f;")
engine_section(load_text gamesequence.cpp "void LoadLevelText(const std::filesystem::path &level_filename) {" "\n}")
engine_section(find_goal levelgoal.cpp "int levelgoals::GoalFindId(const char *goal_name) {" "\n}")
engine_section(script_lookup osiris_predefs.cpp "int osipf_FindLevelGoalName(const char *name) {" "}")

# Each script exports the same OSIRIS symbols. Share the fixture, but link
# each module separately so the test can inspect its final goal indices.
add_library(mission_goal_fixture OBJECT mission_goal_tests.cpp
  "${engine}/localization.cpp" "${engine}/LocDB.cpp" "${engine}/MessageBank.cpp")
target_include_directories(mission_goal_fixture PUBLIC .. . PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(mission_goal_fixture PUBLIC GTest::gtest_main dallas module cfile ddebug logger misc)

add_custom_target(mission_goal_tests)
foreach(script IN ITEMS level1 level2 level3 level4 level5 Level6 level7 level8 Level9
                        level10 level11 Level12 level13 level14 LEVEL15 LevelS1 levelS2)
  string(TOLOWER "${script}" level)
  set(target "mission_goals_${level}")
  configure_file(level_case.cpp.in "${target}.cpp" @ONLY)
  add_executable(${target} "${CMAKE_CURRENT_BINARY_DIR}/${target}.cpp")
  target_link_libraries(${target} PRIVATE mission_goal_fixture)
  add_dependencies(mission_goal_tests ${target})
  gtest_discover_tests(${target} TEST_PREFIX "${level}."
    WORKING_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/../data/fullhog")
endforeach()
