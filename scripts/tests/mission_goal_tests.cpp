// SPDX-License-Identifier: GPL-3.0-or-later

#include <gtest/gtest.h>

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <ostream>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

#include "cfile.h"
#include "crossplat.h"
#include "level_case.h"
#include "localization.h"
#include "module.h"
#include "osiris_common.h"
#include "pstypes.h"

extern "C" {
char STDCALL InitializeDLL(tOSIRISModuleInit *);
void STDCALL ShutdownDLL();
int STDCALL GetTriggerScriptID(int, int);
void STDCALLPTR CreateInstance(int);
void STDCALL DestroyInstance(int, void *);
int16_t STDCALL CallInstanceEvent(int, void *, int, tOSIRISEventInfo *);
}

namespace {
// Supply just the level data normally read from a .d3l file. Script lookup,
// language selection and startup use the implementation from this checkout.
struct {
  int cur_level = 1;
  struct {
    std::filesystem::path filename = std::string(level_case.script) + ".d3l";
  } levels[1];
} Current_mission;

struct Goals {
  int m_num_goals = level_case.goal_count;
  std::vector<std::string> names;
  void GoalGetName(int i, char *out, int size) const { std::snprintf(out, size, "%s", names.at(i).c_str()); }
  int GoalFindId(const char *goal_name) {
#include "find_goal.inc"
  }
} Level_goals;

void LoadLevelText(const std::filesystem::path &level_filename) {
#include "load_text.inc"
}

int FindGoal(const char *name) {
#include "script_lookup.inc"
}

// Read the single-line goal fields independently of LocDB. English supplies
// defaults for absent translations, including the two commented-out names.
using Messages = std::unordered_map<std::string, std::string>;
void ReadGoalFields(const std::string &locale, Messages &fields) {
  const std::string path = std::string(level_case.script) + "_" + locale + ".msg";
  std::ifstream file(path, std::ios::binary);
  ASSERT_TRUE(file.is_open()) << path;
  std::string line;
  while (std::getline(file, line)) {
    const auto start = line.find_first_not_of(" \t");
    if (start == std::string::npos || line.compare(start, 2, "//") == 0)
      continue;
    const auto split = line.find('=');
    if (split == std::string::npos || line.find("_goal") >= split)
      continue;
    line.erase(line.find_last_not_of(" \t\r") + 1);
    fields[line.substr(start, split - start)] = line.substr(split + 1);
  }
}

bool initialized = false;
std::vector<std::pair<int, int>> changes;
std::vector<int> waypoints;

void GoalValue(char op, char field, void *value, int index, int) {
  ASSERT_EQ(op, VF_SET_FLAGS);
  ASSERT_EQ(field, LGSV_I_STATUS);
  ASSERT_NE(value, nullptr);
  changes.emplace_back(index, *static_cast<int *>(value));
}

void SafeCall(int kind, msafe_struct *args) {
  if (kind == MSAFE_MISC_WAYPOINT)
    waypoints.push_back(args->index);
}

void GetValue(int kind, msafe_struct *args) {
  ASSERT_EQ(kind, MSAFE_OBJECT_TYPE);
  args->type = OBJ_ROBOT; // The StormTrooper leader is still present.
}

void IgnoreLog(int, const char *, ...) {}
int IgnoreTimer(tOSIRISTIMER *) { return 0; }
int IgnoreName(const char *) { return -1; }
int Trigger(const char *name) { return std::strcmp(name, "GoalZeroCompleted") == 0 ? 1 : 0; }
int Coordinate(int trigger) { return trigger; }

void InitLevelScript() {
  // OSIRIS imports used by InitializeDLL and the two event checks below.
  tOSIRISModuleInit api{};
  api.game_checksum = CHECKSUM;
  api.script_identifier = level_case.script;
  api.fp[0] = reinterpret_cast<int32_t *>(IgnoreLog);
  api.fp[1] = reinterpret_cast<int32_t *>(SafeCall);
  api.fp[2] = reinterpret_cast<int32_t *>(GetValue);
  api.fp[54] = reinterpret_cast<int32_t *>(IgnoreTimer);
  for (int slot : {96, 97, 99, 102, 103, 111, 112})
    api.fp[slot] = reinterpret_cast<int32_t *>(IgnoreName);
  api.fp[98] = reinterpret_cast<int32_t *>(Trigger);
  api.fp[100] = api.fp[101] = reinterpret_cast<int32_t *>(Coordinate);
  api.fp[113] = reinterpret_cast<int32_t *>(FindGoal);
  api.fp[115] = reinterpret_cast<int32_t *>(GoalValue);
  api.fp[121] = reinterpret_cast<int32_t *>(Localization_GetLanguage);
  api.fp[123] = reinterpret_cast<int32_t *>(GetMessageBank);
  std::fill_n(level_case.bindings, level_case.binding_count, -2);
  initialized = InitializeDLL(&api) == 1;
  ASSERT_TRUE(initialized);
}

void StartScripts() {
#include "start_scripts.inc"
}

void CheckFirstTrigger() {
  const int id = GetTriggerScriptID(1, 1);
  ASSERT_GE(id, 0);
  void *trigger = CreateInstance(id);
  ASSERT_NE(trigger, nullptr);
  tOSIRISEventInfo event{};
  CallInstanceEvent(id, trigger, EVT_INTERVAL, &event);
  EXPECT_TRUE(changes.empty());
  EXPECT_TRUE(waypoints.empty());
  CallInstanceEvent(id, trigger, EVT_COLLIDE, &event);
  DestroyInstance(id, trigger);
  EXPECT_EQ(changes, (decltype(changes){{0, LGF_COMPLETED}}));
  EXPECT_EQ(waypoints, (std::vector<int>{3}));
}

void CheckEngineCore() {
  constexpr int level_script = 0;
  void *instance = CreateInstance(level_script);
  ASSERT_NE(instance, nullptr);
  tOSIRISEventInfo event{};
  event.evt_timer.id = 2; // Engine misfire
  CallInstanceEvent(level_script, instance, EVT_TIMER, &event);
  EXPECT_EQ(changes, (decltype(changes){{2, LGF_ENABLED}}));
  event.evt_timer.id = 3; // Engine shutdown
  CallInstanceEvent(level_script, instance, EVT_TIMER, &event);
  DestroyInstance(level_script, instance);
  EXPECT_EQ(changes, (decltype(changes){{2, LGF_ENABLED}, {2, LGF_COMPLETED}}));

  // Also exercise a level still using the historical script spelling.
  ShutdownDLL();
  initialized = false;
  Level_goals.names.at(2) = "ShutdownEngineCore";
  ASSERT_NO_FATAL_FAILURE(InitLevelScript());
  EXPECT_EQ(level_case.bindings[0], 2) << "legacy Engine Core name";
}

struct Language {
  int id;
  const char *locale;
};

void PrintTo(const Language &language, std::ostream *out) { *out << language.locale; }

class MissionGoals : public testing::TestWithParam<Language> {
protected:
  void SetUp() override {
    Level_goals.names.clear();
    for (int i = 0; i < level_case.goal_count; ++i)
      Level_goals.names.emplace_back(level_case.goals[i].name);
    changes.clear();
    waypoints.clear();
    ASSERT_TRUE(cf_SetSearchPath(std::filesystem::current_path()));
    Localization_SetLanguage(GetParam().id);
    locdb = std::make_unique<D3::LocDB>();
    locdb->SetLanguage(GetParam().locale);
  }

  void TearDown() override {
    if (initialized)
      ShutdownDLL();
    initialized = false;
    locdb.reset();
    cf_ClearAllSearchPaths();
  }
};

TEST_P(MissionGoals, BindsOriginalGoalsAndLoadsLocalizedFields) {
  SCOPED_TRACE(level_case.script);
  const auto language = GetParam();
  Messages fields;
  ASSERT_NO_FATAL_FAILURE(ReadGoalFields("en_US", fields));
  ASSERT_EQ(fields.size(), Level_goals.names.size() * 4);
  if (language.id != LANGUAGE_ENGLISH) {
    ASSERT_NO_FATAL_FAILURE(ReadGoalFields(language.locale, fields));
  }

  ASSERT_NO_FATAL_FAILURE(StartScripts());
  ASSERT_TRUE(initialized);
  EXPECT_EQ(Localization_GetLanguage(), language.id);
  EXPECT_EQ(locdb->GetLanguage(), language.locale);
  EXPECT_EQ(FindGoal("not a mission goal"), -1);

  std::vector<int> expected(level_case.binding_count, -1);
  for (int i = 0; i < level_case.goal_count; ++i) {
    const auto &goal = level_case.goals[i];
    SCOPED_TRACE(goal.name);
    EXPECT_EQ(FindGoal(goal.name), i);
    if (goal.script_slot >= 0) {
      ASSERT_LT(static_cast<std::size_t>(goal.script_slot), expected.size());
      ASSERT_EQ(expected[goal.script_slot], -1);
      expected[goal.script_slot] = i;
    }
    for (const char *suffix : {"_goalname", "_goalitem", "_goaldesc", "_goalcomp"}) {
      const auto key = std::string(goal.name) + suffix;
      ASSERT_NE(fields.find(key), fields.end()) << key;
      EXPECT_EQ(*locdb->GetMsg(level_case.script, key, true), fields.at(key)) << key;
    }
  }

  // Check final slots, since a script may retry a legacy name on failure.
  for (std::size_t slot = 0; slot < expected.size(); ++slot) {
    ASSERT_GE(expected[slot], 0);
    EXPECT_EQ(level_case.bindings[slot], expected[slot]) << "Goal_indexes[" << slot << "]";
  }

  if (std::strcmp(level_case.script, "level1") == 0)
    CheckFirstTrigger();
  if (std::strcmp(level_case.script, "level13") == 0) {
    ASSERT_EQ(level_case.goal_count, 5);
    ASSERT_GT(level_case.binding_count, 0u);
    CheckEngineCore();
  }
}

INSTANTIATE_TEST_SUITE_P(Retribution, MissionGoals,
                         testing::Values(Language{LANGUAGE_ENGLISH, "en_US"}, Language{LANGUAGE_GERMAN, "de_DE"},
                                         Language{LANGUAGE_SPANISH, "es_ES"}, Language{LANGUAGE_ITALIAN, "it_IT"},
                                         Language{LANGUAGE_FRENCH, "fr_FR"}),
                         [](const auto &info) { return info.param.locale; });
} // namespace
