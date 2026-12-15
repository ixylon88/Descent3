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

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "args.h"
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
