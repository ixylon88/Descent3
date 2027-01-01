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

#include <gtest/gtest.h>

#include "pickup.h"

TEST(Pickup, FullOrExcessEnergyIsUnchanged) {
  for (const float initial : {float(MAX_ENERGY), MAX_ENERGY + 0.25f, 450.0f, 65535.0f}) {
    float energy = initial;
    EXPECT_FALSE(AddPickupEnergy(energy, 12.0f));
    EXPECT_FLOAT_EQ(energy, initial);
  }
}

TEST(Pickup, EnergyFillsOnlyToTheLimit) {
  float energy = MAX_ENERGY - 12.5f;
  EXPECT_TRUE(AddPickupEnergy(energy, 12.0f));
  EXPECT_FLOAT_EQ(energy, MAX_ENERGY - 0.5f);
  EXPECT_TRUE(AddPickupEnergy(energy, 12.0f));
  EXPECT_FLOAT_EQ(energy, MAX_ENERGY);
}

TEST(Pickup, FullOrExcessAmmoReportsNoGain) {
  for (const int initial : {20, 21, 1000, 65535}) {
    uint16_t ammo = static_cast<uint16_t>(initial);
    EXPECT_EQ(AddPickupAmmo(ammo, 4, 20), 0);
    EXPECT_EQ(ammo, initial);
    // Granting a weapon can pass zero after its ammo was handled separately.
    EXPECT_EQ(AddPickupAmmo(ammo, 0, 20), 0);
    EXPECT_EQ(ammo, initial);
  }
}

TEST(Pickup, FourPackReportsOnlyRoundsThatFit) {
  uint16_t ammo = 0;
  EXPECT_EQ(AddPickupAmmo(ammo, 4, 5), 4);
  EXPECT_EQ(ammo, 4);
  EXPECT_EQ(AddPickupAmmo(ammo, 4, 5), 1);
  EXPECT_EQ(ammo, 5);
}

TEST(Pickup, LargeShipCapacityCannotWrapAmmo) {
  uint16_t ammo = UINT16_MAX - 1;
  EXPECT_EQ(AddPickupAmmo(ammo, 4, 70000), 1);
  EXPECT_EQ(ammo, UINT16_MAX);
  EXPECT_EQ(AddPickupAmmo(ammo, 1, 70000), 0);
  EXPECT_EQ(ammo, UINT16_MAX);
}
