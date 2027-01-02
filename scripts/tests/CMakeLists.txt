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
engine_section(load_text Mission.cpp "void LoadLevelText(const std::filesystem::path &level_filename) {" "\n}")
engine_section(find_goal levelgoal.cpp "int levelgoals::GoalFindId(const char *goal_name) {" "\n}")
engine_section(script_lookup osiris_predefs.cpp "int osipf_FindLevelGoalName(const char *name) {" "}")

# The modules export the same entry points. Link each into a separate test
# executable, sharing the engine and GoogleTest fixture across all levels.
add_library(mission_goal_fixture OBJECT mission_goal_tests.cpp "${engine}/localization.cpp")
target_include_directories(mission_goal_fixture PUBLIC .. . PRIVATE "${CMAKE_CURRENT_BINARY_DIR}")
target_link_libraries(mission_goal_fixture PUBLIC GTest::gtest_main dallas module cfile ddebug misc)
if(EXISTS "${engine}/LocDB.cpp")
  target_sources(mission_goal_fixture PRIVATE "${engine}/LocDB.cpp" "${engine}/MessageBank.cpp")
  target_compile_definitions(mission_goal_fixture PRIVATE D3_TEST_HAS_LOCDB)
elseif(UNIX)
  target_sources(mission_goal_fixture PRIVATE ../linux_lib.cpp)
endif()

add_custom_target(mission_goal_tests)
function(retribution_level script strings goal_count)
  string(TOLOWER "${script}" level)
  string(JOIN ", " indexes ${ARGN})
  set(target "mission_goals_${level}")
  configure_file(../data/fullhog/${strings} "${level}.str" COPYONLY)
  configure_file(level_case.cpp.in "${target}.cpp" @ONLY)
  add_executable(${target} "${CMAKE_CURRENT_BINARY_DIR}/${target}.cpp")
  target_link_libraries(${target} PRIVATE mission_goal_fixture)
  add_dependencies(mission_goal_tests ${target})
  gtest_discover_tests(${target} TEST_PREFIX "${level}." WORKING_DIRECTORY "${CMAKE_CURRENT_BINARY_DIR}")
endfunction()

# Script, bundled text, total goals, then expected zero-based level indices
# in Goal_names order. Some level goals have no entry in the script's list.
retribution_level(level1 Level1i.str 6  4 1 2 3 5 0)
retribution_level(level2 Level2i.str 18  1 0 13 17 8 6 2 5 3 4 7 9 10 12 11 14 15 16)
retribution_level(level3 Level3i.str 11  6 0 3 8 9 7 2 1 10 5 4)
retribution_level(level4 LEVEL4i.STR 6  3 5 4)
retribution_level(level5 Level5i.str 8  4 3 2 1 0 5 7 6)
retribution_level(Level6 Level6i.str 7  2 4 1 3 5 0 6)
retribution_level(level7 Level7i.str 8  1 3 7 5 4)
