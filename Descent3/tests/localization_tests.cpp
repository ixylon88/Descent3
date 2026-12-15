/*
 * Descent 3
 * Copyright (C) 2026 Descent Developers
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

#include <filesystem>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "args.h"
#include "cfile.h"
#include "localization.h"

static int StartupLanguage(int saved, std::vector<std::string> options) {
  char program[] = "Descent3";
  std::vector<char *> argv{program};
  for (auto &option : options)
    argv.push_back(option.data());
  argv.push_back(nullptr);
  GatherArgs(argv.data());
  return Localization_GetStartupLanguage(saved);
}

TEST(Localization, LanguageSwitchOverridesSavedLanguage) {
  EXPECT_EQ(StartupLanguage(LANGUAGE_FRENCH, {"--english"}), LANGUAGE_ENGLISH);
  EXPECT_EQ(StartupLanguage(LANGUAGE_ENGLISH, {"-windowed", "--german"}), LANGUAGE_GERMAN);
  EXPECT_EQ(StartupLanguage(LANGUAGE_ENGLISH, {"-SPANISH"}), LANGUAGE_SPANISH);
  EXPECT_EQ(StartupLanguage(LANGUAGE_ENGLISH, {"+Italian"}), LANGUAGE_ITALIAN);
  EXPECT_EQ(StartupLanguage(LANGUAGE_ENGLISH, {"--french"}), LANGUAGE_FRENCH);
}

TEST(Localization, AcceptsLanguageCodes) {
  EXPECT_EQ(StartupLanguage(LANGUAGE_GERMAN, {"-lang", "en"}), LANGUAGE_ENGLISH);
  EXPECT_EQ(StartupLanguage(LANGUAGE_ENGLISH, {"--LANG", "DE"}), LANGUAGE_GERMAN);
  EXPECT_EQ(StartupLanguage(LANGUAGE_ENGLISH, {"-lang", "es"}), LANGUAGE_SPANISH);
  EXPECT_EQ(StartupLanguage(LANGUAGE_ENGLISH, {"-lang", "it"}), LANGUAGE_ITALIAN);
  EXPECT_EQ(StartupLanguage(LANGUAGE_ENGLISH, {"-lang", "fr"}), LANGUAGE_FRENCH);
}

TEST(Localization, PreservesSavedLanguageUnlessExplicitlyOverridden) {
  EXPECT_EQ(StartupLanguage(LANGUAGE_FRENCH, {}), LANGUAGE_FRENCH);
  EXPECT_EQ(StartupLanguage(LANGUAGE_FRENCH, {"-pilot", "German"}), LANGUAGE_FRENCH);
  EXPECT_EQ(StartupLanguage(LANGUAGE_FRENCH, {"-lang"}), LANGUAGE_FRENCH);
  EXPECT_EQ(StartupLanguage(LANGUAGE_FRENCH, {"-lang", "xx"}), LANGUAGE_FRENCH);
  EXPECT_EQ(StartupLanguage(LANGUAGE_FRENCH, {"-lang", "-windowed"}), LANGUAGE_FRENCH);
  EXPECT_EQ(StartupLanguage(-1, {}), LANGUAGE_ENGLISH);
  EXPECT_EQ(StartupLanguage(99, {}), LANGUAGE_ENGLISH);
}

TEST(Localization, FirstValidLanguageOptionWins) {
  EXPECT_EQ(StartupLanguage(LANGUAGE_ENGLISH, {"--german", "-lang", "it"}), LANGUAGE_GERMAN);
  EXPECT_EQ(StartupLanguage(LANGUAGE_ENGLISH, {"-lang", "it", "--german"}), LANGUAGE_ITALIAN);
  EXPECT_EQ(StartupLanguage(LANGUAGE_ENGLISH, {"-lang", "--german"}), LANGUAGE_GERMAN);
}

// Exercise the same tables as the game without requiring the retail campaign.
class StockStrings : public testing::Test {
protected:
  int hog = 0;
  char **strings = nullptr;
  int count = 0;

  void SetUp() override {
    cf_AddBaseDirectory(std::filesystem::current_path());
    hog = cf_OpenLibrary(PRIMARY_HOG);
    ASSERT_GT(hog, 0);
    Localization_SetLanguage(LANGUAGE_GERMAN);
  }

  void TearDown() override {
    DestroyStringTable(strings, count);
    if (hog)
      cf_CloseLibrary(hog);
    cf_ClearBaseDirectories();
    Localization_SetLanguage(LANGUAGE_ENGLISH);
  }
};

TEST_F(StockStrings, GuideBotUsesTranslatedCommands) {
  ASSERT_TRUE(CreateStringTableWithFallback("AIGame.str", &strings, &count, true));
  ASSERT_EQ(count, 146);
  EXPECT_STREQ(strings[2], "Ausdocken");
  EXPECT_STREQ(strings[75], "Finde %s");
}

TEST_F(StockStrings, EnglishKeepsOriginalGuideBotCommand) {
  Localization_SetLanguage(LANGUAGE_ENGLISH);
  ASSERT_TRUE(CreateStringTableWithFallback("AIGame.str", &strings, &count, true));
  ASSERT_EQ(count, 146);
  EXPECT_STREQ(strings[2], "Release Guidebot");
}

TEST_F(StockStrings, OrdinaryLookupStillFallsBackToEnglish) {
  ASSERT_TRUE(CreateStringTable("AIGame.str", &strings, &count));
  ASSERT_EQ(count, 146);
  EXPECT_STREQ(strings[2], "Release Guidebot");
  EXPECT_EQ(Localization_GetLanguage(), LANGUAGE_GERMAN);
}

TEST_F(StockStrings, LevelFourUsesSupplementaryGoalsOnlyWhenRequested) {
  EXPECT_FALSE(CreateStringTable("Level4.str", &strings, &count));
  ASSERT_TRUE(CreateStringTableWithFallback("Level4.str", &strings, &count, true));
  ASSERT_EQ(count, 6 * 3);
  EXPECT_STREQ(strings[1], "U-Bahnstation");
}

TEST_F(StockStrings, FirstSecretLevelUsesSupplementaryGoals) {
  ASSERT_TRUE(CreateStringTableWithFallback("LevelS1.str", &strings, &count, true));
  ASSERT_EQ(count, 4 * 3);
  EXPECT_STREQ(strings[1], "Nullpunkt");
}

TEST_F(StockStrings, ScriptLookupKeepsEmbeddedEnglishNames) {
  Localization_SetLanguage(LANGUAGE_ENGLISH);
  EXPECT_FALSE(CreateStringTableWithFallback("Level4.str", &strings, &count, true));
  EXPECT_EQ(strings, nullptr);
  EXPECT_EQ(count, 0);
}

TEST_F(StockStrings, IncompleteSupplementDoesNotReplaceEnglish) {
  // The shipped generici.str has six entries for the seven in generic.str.
  ASSERT_TRUE(CreateStringTableWithFallback("generic.str", &strings, &count, true));
  ASSERT_EQ(count, 7);
  EXPECT_STREQ(strings[0], "Door Locked!");
  EXPECT_EQ(Localization_GetLanguage(), LANGUAGE_GERMAN);
}
