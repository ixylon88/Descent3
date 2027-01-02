// SPDX-License-Identifier: GPL-3.0-or-later
// Descent3-Revival

#include <gtest/gtest.h>

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <memory>
#include <ostream>
#include <string>
#include <vector>

#include "crossplat.h"
#include "level_case.h"
#include "localization.h"
#include "module.h"
#include "osiris_common.h"
#include "pstypes.h"

// Each test executable links one real Retribution script.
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
    std::filesystem::path filename = std::filesystem::current_path() / (std::string(level_case.script) + ".d3l");
  } levels[1];
} Current_mission;

struct GoalText {
  std::string name, item, description;
};

struct Goals {
  int m_num_goals = level_case.goal_count;
  std::vector<GoalText> text = std::vector<GoalText>(m_num_goals);
  int GetNumGoals() const { return m_num_goals; }
  void GoalSetName(int i, const char *s) { text.at(i).name = s; }
  void GoalSetItemName(int i, const char *s) { text.at(i).item = s; }
  void GoalSetDesc(int i, const char *s) { text.at(i).description = s; }
  void GoalGetName(int i, char *out, int size) const { std::snprintf(out, size, "%s", text.at(i).name.c_str()); }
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

// These bundled tables have one tagged line per field, in name/item/description
// order. Read the selected rows independently of the engine, keeping the
// original bytes and spaces. This also catches an unintended English fallback.
std::vector<std::string> ReadFields(const char *tag) {
  auto path = Current_mission.levels[0].filename;
  std::ifstream file(path.replace_extension(".str"), std::ios::binary);
  EXPECT_TRUE(file.is_open()) << path;
  std::vector<std::string> fields;
  std::string line;
  while (std::getline(file, line)) {
    if (!line.empty() && line.back() == '\r')
      line.pop_back();
    if (line.compare(0, 3, tag) == 0)
      fields.push_back(line.substr(3));
  }
  return fields;
}

void CheckDisplay(const std::vector<std::string> &fields) {
  for (int i = 0; i < Level_goals.GetNumGoals(); ++i) {
    SCOPED_TRACE(i);
    const auto &goal = Level_goals.text.at(i);
    EXPECT_EQ(goal.name, fields[3 * i]);
    EXPECT_EQ(goal.item, fields[3 * i + 1]);
    EXPECT_EQ(goal.description, fields[3 * i + 2]);
  }
}

std::vector<int> completions, waypoints;
bool initialized = false;
int script_language = -1;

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
  // Probe every goal at the same point as a script, including goals the
  // level module does not request. Leave the engine language untouched here.
  const auto english = ReadFields("!=!");
  ASSERT_EQ(english.size(), Level_goals.text.size() * 3);
  for (int i = 0; i < Level_goals.GetNumGoals(); ++i) {
    const auto &name = english[3 * i];
    ASSERT_FALSE(name.empty());
    EXPECT_EQ(FindGoal(name.c_str()), i) << name;
  }

  // OSIRIS import slots from scripts/osiris_import.cpp. Only the goal
  // lookup and the two actions of Script 016 need a live game response.
  tOSIRISModuleInit api{};
  api.game_checksum = CHECKSUM;
  api.script_identifier = level_case.script;
  api.fp[0] = reinterpret_cast<int32_t *>(IgnoreLog);
  api.fp[1] = reinterpret_cast<int32_t *>(SafeCall);
  api.fp[75] = reinterpret_cast<int32_t *>(NoFile);
  for (int slot : {96, 97, 99, 102, 103, 111, 112})
    api.fp[slot] = reinterpret_cast<int32_t *>(IgnoreName);
  api.fp[98] = reinterpret_cast<int32_t *>(Trigger);
  api.fp[100] = api.fp[101] = reinterpret_cast<int32_t *>(Coordinate);
  api.fp[113] = reinterpret_cast<int32_t *>(FindGoal);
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

// Level 1, Script 016. The sixth binding should complete the first goal.
void CheckLevelOneTrigger() {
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

struct Language {
  int id;
  const char *name;
  const char *locale;
  const char *tag;
};

void PrintTo(const Language &language, std::ostream *out) { *out << language.name; }

class MissionGoals : public testing::TestWithParam<Language> {
protected:
  void SetUp() override {
    std::fill_n(level_case.actual, level_case.binding_count, -2);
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

TEST_P(MissionGoals, ResolvesGoalIndicesAndPreservesTranslatedText) {
  // LoadMissionLevel already loads translated text before StartLevel.
  const auto &language = GetParam();
  SCOPED_TRACE(level_case.script);
  const auto displayed = ReadFields(language.tag);
  ASSERT_EQ(displayed.size(), Level_goals.text.size() * 3);
  ASSERT_NO_FATAL_FAILURE(LoadLevelText(Current_mission.levels[0].filename));
  CheckDisplay(displayed);
  ASSERT_NO_FATAL_FAILURE(StartScripts());
  ASSERT_TRUE(initialized);
  EXPECT_EQ(script_language, language.id);
  EXPECT_EQ(Localization_GetLanguage(), language.id);
#ifdef D3_TEST_HAS_LOCDB
  EXPECT_EQ(locdb->GetLanguage(), language.locale);
#endif
  CheckDisplay(displayed);
  EXPECT_EQ(FindGoal("not a mission goal"), -1);

  // Check final slots, since a script can retry a legacy name on failure.
  for (std::size_t i = 0; i < level_case.binding_count; ++i) {
    EXPECT_EQ(level_case.actual[i], level_case.expected[i]) << "Goal_names[" << i << "] " << level_case.names[i];
  }

  if (std::strcmp(level_case.script, "level1") == 0)
    CheckLevelOneTrigger();
}

INSTANTIATE_TEST_SUITE_P(Retribution, MissionGoals,
                         testing::Values(Language{LANGUAGE_ENGLISH, "English", "en_US", "!=!"},
                                         Language{LANGUAGE_GERMAN, "German", "de_DE", "!G!"},
                                         Language{LANGUAGE_SPANISH, "Spanish", "es_ES", "!S!"},
                                         Language{LANGUAGE_ITALIAN, "Italian", "it_IT", "!I!"},
                                         Language{LANGUAGE_FRENCH, "French", "fr_FR", "!F!"}),
                         [](const auto &info) { return info.param.name; });
} // namespace
