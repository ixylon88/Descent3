// SPDX-License-Identifier: GPL-3.0-or-later
// Descent3-Revival

#pragma once

#include <cstddef>

struct LevelCase {
  const char *script;
  int goal_count;
  std::size_t binding_count;
  const char *const *names;
  int *actual;
  const int *expected;
};

extern const LevelCase level_case;
