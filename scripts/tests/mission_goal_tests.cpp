// SPDX-License-Identifier: GPL-3.0-or-later
// Descent3-Revival

#include <gtest/gtest.h>

#include <array>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "crossplat.h"
#include "localization.h"
#include "module.h"
#include "osiris_common.h"
#include "pstypes.h"

// Link the actual Retribution level 1 module into this test executable.
extern "C" {
char STDCALL InitializeDLL(tOSIRISModuleInit *);
void STDCALL ShutdownDLL();
int STDCALL GetTriggerScriptID(int, int);
void STDCALLPTR CreateInstance(int);
void STDCALL DestroyInstance(int, void *);
int16_t STDCALL CallInstanceEvent(int, void *, int, tOSIRISEventInfo *);
}

namespace {
// Stand in for loaded level storage. The engine supplies the lookup, text
// loader and startup sequence, including any language changes during startup.
struct {
  int cur_level = 1;
  struct {
    std::filesystem::path filename = std::filesystem::current_path() / "level1.d3l";
  } levels[1];
} Current_mission;

struct Goals {
  static constexpr int m_num_goals = 6;
  std::array<std::string, m_num_goals> names;
  int GetNumGoals() const { return m_num_goals; }
  void GoalSetName(int i, const char *s) { names.at(i) = s; }
  void GoalSetItemName(int, const char *) {}
  void GoalSetDesc(int, const char *) {}
  void GoalGetName(int i, char *out, int size) const { std::snprintf(out, size, "%s", names.at(i).c_str()); }
  int GoalFindId(const char *goal_name) {
#include "find_goal.inc"
  }
} Level_goals;

void LoadLevelText(const std::filesystem::path &level_filename) {
#define ASSERT(condition) ASSERT_TRUE(condition)
#include "load_text.inc"
#undef ASSERT
}

int FindGoal(const char *name) {
#include "script_lookup.inc"
}

std::vector<int> bindings, completions, waypoints;
bool initialized = false;
int script_language = -1;

int BindGoal(const char *name) {
  const int index = FindGoal(name);
  bindings.push_back(index);
  return index;
}

void GoalValue(char op, char field, void *value, int index, int) {
  ASSERT_EQ(op, VF_SET_FLAGS);
  ASSERT_EQ(field, LGSV_I_STATUS);
  ASSERT_NE(value, nullptr);
  ASSERT_EQ(*static_cast<int *>(value), LGF_COMPLETED);
  completions.push_back(index);
}

void SafeCall(int kind, msafe_struct *args) {
  ASSERT_EQ(kind, MSAFE_MISC_WAYPOINT);
  waypoints.push_back(args->index);
}

void IgnoreLog(int, const char *, ...) {}
void *NoFile(const char *, const char *) { return nullptr; }
int IgnoreName(const char *) { return -1; }
int Trigger(const char *name) { return std::strcmp(name, "GoalZeroCompleted") == 0 ? 1 : 0; }
int Coordinate(int trigger) { return trigger; }

void InitLevelScript() {
  script_language = Localization_GetLanguage();
  // OSIRIS import slots from scripts/osiris_import.cpp. Only the goal
  // lookup and the two actions of Script 016 need a live game response.
  tOSIRISModuleInit api{};
  api.game_checksum = CHECKSUM;
  api.script_identifier = "level1";
  api.fp[0] = reinterpret_cast<int32_t *>(IgnoreLog);
  api.fp[1] = reinterpret_cast<int32_t *>(SafeCall);
  api.fp[75] = reinterpret_cast<int32_t *>(NoFile);
  for (int slot : {96, 97, 99, 102, 103, 111, 112})
    api.fp[slot] = reinterpret_cast<int32_t *>(IgnoreName);
  api.fp[98] = reinterpret_cast<int32_t *>(Trigger);
  api.fp[100] = api.fp[101] = reinterpret_cast<int32_t *>(Coordinate);
  api.fp[113] = reinterpret_cast<int32_t *>(BindGoal);
  api.fp[115] = reinterpret_cast<int32_t *>(GoalValue);
  api.fp[121] = reinterpret_cast<int32_t *>(Localization_GetLanguage);
#ifdef D3_TEST_HAS_LOCDB
  api.fp[123] = reinterpret_cast<int32_t *>(LoadMessages);
  api.fp[124] = reinterpret_cast<int32_t *>(FreeMessages);
  api.fp[125] = reinterpret_cast<int32_t *>(GetMessageBank);
#endif
  initialized = InitializeDLL(&api) == 1;
  ASSERT_TRUE(initialized);
}

void StartScripts() {
#include "start_scripts.inc"
}

struct Language {
  int id;
  const char *name;
  const char *locale;
  const char *first_goal_prefix;
};

void PrintTo(const Language &language, std::ostream *out) { *out << language.name; }

class MissionGoals : public testing::TestWithParam<Language> {
protected:
  void SetUp() override {
    bindings.clear();
    completions.clear();
    waypoints.clear();
    script_language = -1;
    Level_goals = {};
    Localization_SetLanguage(GetParam().id);
#ifdef D3_TEST_HAS_LOCDB
    locdb = std::make_unique<D3::LocDB>();
    locdb->SetLanguage(GetParam().locale);
#endif
  }

  void TearDown() override {
    if (initialized)
      ShutdownDLL();
    initialized = false;
#ifdef D3_TEST_HAS_LOCDB
    locdb.reset();
#endif
  }
};

TEST_P(MissionGoals, Script016CompletesGoalZeroAndSetsWaypointThree) {
  // LoadMissionLevel already loads translated text before StartLevel.
  const auto &language = GetParam();
  ASSERT_NO_FATAL_FAILURE(LoadLevelText(Current_mission.levels[0].filename));
  const auto displayed = Level_goals.names;
  ASSERT_EQ(displayed[0].find(language.first_goal_prefix), 0u) << displayed[0];
  ASSERT_NO_FATAL_FAILURE(StartScripts());
  ASSERT_TRUE(initialized);
  EXPECT_EQ(script_language, language.id);
  EXPECT_EQ(Localization_GetLanguage(), language.id);
#ifdef D3_TEST_HAS_LOCDB
  EXPECT_EQ(locdb->GetLanguage(), language.locale);
#endif
  EXPECT_EQ(Level_goals.names, displayed);
  EXPECT_EQ(FindGoal("not a mission goal"), -1);

  // The script's sixth name is the first goal in the level, not goal 5.
  EXPECT_EQ(bindings, (std::vector<int>{4, 1, 2, 3, 5, 0}));
  const int id = GetTriggerScriptID(1, 1);
  ASSERT_GE(id, 0);
  void *trigger = CreateInstance(id);
  ASSERT_NE(trigger, nullptr);
  tOSIRISEventInfo event{};
  CallInstanceEvent(id, trigger, EVT_INTERVAL, &event);
  EXPECT_TRUE(completions.empty());
  EXPECT_TRUE(waypoints.empty());
  CallInstanceEvent(id, trigger, EVT_COLLIDE, &event);
  DestroyInstance(id, trigger);
  EXPECT_EQ(completions, (std::vector<int>{0}));
  EXPECT_EQ(waypoints, (std::vector<int>{3}));
}

INSTANTIATE_TEST_SUITE_P(Retribution, MissionGoals,
                         testing::Values(Language{LANGUAGE_ENGLISH, "English", "en_US", "Find the Main"},
                                         Language{LANGUAGE_GERMAN, "German", "de_DE", "Den Haupt-"},
                                         Language{LANGUAGE_SPANISH, "Spanish", "es_ES", "Busca el"},
                                         Language{LANGUAGE_ITALIAN, "Italian", "it_IT", "Trova il"},
                                         Language{LANGUAGE_FRENCH, "French", "fr_FR", "Trouver le"}),
                         [](const auto &info) { return info.param.name; });
} // namespace
