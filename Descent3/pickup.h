/*
 * Descent 3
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

#pragma once

#include <algorithm>
#include <cstdint>

#include "player_external.h"

// A saved value can exceed the current limit. A pickup may only increase it.
inline int AddPickupAmmo(uint16_t &ammo, int amount, int capacity) {
  const int limit = std::min<int>(capacity, UINT16_MAX);
  if (ammo >= limit || amount <= 0)
    return 0;

  const int added = std::min(amount, limit - ammo);
  ammo = static_cast<uint16_t>(ammo + added);
  return added;
}

inline bool AddPickupEnergy(float &energy, float amount) {
  if (energy >= MAX_ENERGY || amount <= 0.0f)
    return false;

  energy = std::min<float>(MAX_ENERGY, energy + amount);
  return true;
}
