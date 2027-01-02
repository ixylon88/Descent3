// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include <cstddef>

struct Goal {
  const char *name;
  int script_slot = -1; // Some level goals are never requested by the script.
};

struct LevelCase {
  const char *script;
  const Goal *goals;
  int goal_count;
  int *bindings;
  std::size_t binding_count;
};

extern const LevelCase level_case;
