// SPDX-License-Identifier: GPL-3.0-or-later

#pragma once

#include "level_case.h"

// Fixed level order and expected script slots from the Retribution regression
// baseline. Use the original level identifiers for levels 11 and 14. Message
// file order and translated labels do not determine the expected indices.
namespace goals {
constexpr Goal level1[] = {
    {"Find the Main Data Retention Complex", 5},
    {"Get the Restricted Access Passkey", 1},
    {"Access the Mainframe", 2},
    {"Find Data on Sweitzer's Location", 3},
    {"Deactivate the Containment Forcefield", 0},
    {"Escape the Facility", 4},
};

constexpr Goal level2[] = {
    {"Eliminate Perimeter Defenses", 1},
    {"Gain entry to the Supply Hangar", 0},
    {"Get Security Pass R-1", 6},
    {"Infiltrate the Main Prison Tower", 8},
    {"Get Security Pass G-1", 9},
    {"Enter the Minimum Security Level", 7},
    {"Get Security Pass X-1", 5},
    {"Get Security Pass Y-1", 10},
    {"Enter the Medium Security Level", 4},
    {"Enter the Maximum Security Level", 11},
    {"Locate Dr. Sweitzer's Cell", 12},
    {"Get Sweitzer transferred to Minimum Security", 14},
    {"Find Sweitzer's Minimum Security Cell", 13},
    {"Deactivate the Main Tower Hangar Forcefield", 2},
    {"Rescue Dr. Sweitzer", 15},
    {"Exit the Prison", 16},
    {"Destroy all Prison Records Databanks", 17},
    {"Find the Rescue Shuttle", 3},
};

constexpr Goal level3[] = {
    {"Get Security Key", 1},
    {"Find Sweitzer's Lab", 7},
    {"Acquire the Data Cartridge", 6},
    {"Activate Datlink", 2},
    {"Destroy Lightning Control Tower", 10},
    {"Retrieve the Data Cartridge", 9},
    {"Disable Access Forcefield", 0},
    {"Place the Cartridge between Upload Nodes", 5},
    {"Activate Data Upload", 3},
    {"Reacquire the Data Cartridge", 4},
    {"Return to Surface", 8},
};

constexpr Goal level4[] = {
    {"Get to the Train Station"},
    {"Find the entrance to the Sewers"},
    {"Find PTMC Tower"},
    {"Upload the data to Suzuki", 0},
    {"Give the Data to Suzuki and Return Safely", 2},
    {"Defeat the PTMC Mercenaries", 1},
};

constexpr Goal level5[] = {
    {"Keep Reactor 1 Alive", 4},
    {"Keep Reactor 2 Alive", 3},
    {"Keep Reactor 3 Alive", 2},
    {"Keep Reactor 4 Alive", 1},
    {"Keep Reactor 5 Alive", 0},
    {"Defend Red Acropolis and Escape", 5},
    {"Keep 3 of the 5 reactors alive", 7},
    {"Escape from Red Acropolis", 6},
};

constexpr Goal level6[] = {
    {"Find the crashed CED ship", 5},
    {"Find the Collectors' Icon", 2},
    {"Find the Builders' Icon", 0},
    {"Use the icons", 3},
    {"Find the Priest's Icon", 1},
    {"Use the Priest's Icon", 4},
    {"Enter the Nomad Caverns", 6},
};

constexpr Goal level7[] = {
    {"Disable surface defenses"},
    {"Enable descending accelerator", 0},
    {"Get security key"},
    {"Disable containment forcefields", 1},
    {"Get both virus samples", 4},
    {"Steal the Virus Samples", 3},
    {"Return to the Surface"},
    {"Activate the Ascending Elevator", 2},
};

constexpr Goal level8[] = {
    {"Activate the Cooling System", 0},
    {"Destroy the Outer Heat Sink", 1},
    {"Destroy the Middle Heat Sink", 4},
    {"Destroy the Inner Heat Sink", 3},
    {"Make your way through the Refinery Core", 2},
    {"Find a way out of the facility", 5},
    {"Locate an Authorization Passkey"},
    {"Rescue medical frigate Nightingale", 6},
};

constexpr Goal level9[] = {
    {"Escort the Covert Cargo Ship", 0},
    {"Collect Seismic Disruptors", 6},
    {"Disrupt Storage Seismic Stabilizer", 2},
    {"Disrupt Factory Seismic Stabilizer", 4},
    {"Disrupt Assembly Seismic Stabilizer", 3},
    {"Disrupt Control Seismic Stabilizer", 1},
    {"Disrupt All Four Seismic Stabilizers", 5},
};

constexpr Goal level10[] = {
    {"Infiltrate the Lunar Command Center", 5},
    {"Obtain a Data Vault Key", 3},
    {"Enter through the Data Vault", 4},
    {"Upload Virus Information", 12},
    {"Acquire a Data Interface", 6},
    {"Initialize Data Interface", 7},
    {"Connect to Data Uplink", 10},
    {"Activate Uplink Docking Control", 9},
    {"Enable Uplink Control Power", 0},
    {"Disable Nano Plasma Defenses", 8},
    {"Activate Uplink Plasma Supply", 2},
    {"Enable Memory Plasma Generation", 1},
    {"Acquire Memory Plasma Charge", 11},
};

constexpr Goal level11[] = {
    {"Get past the blocked entrance", 5},
    {"Disable primary forcefield controls", 4},
    {"Shoot switches to avoid forcefield", 1},
    {"Acquire the hub security key"},
    {"Release the prisoner", 7},
    {"Escort the prisoner out"},
    {"Rescue the Prisoner", 6},
    {"Disable secondary forcefield controls", 3},
    {"Destroy secondary forcefield generator", 0},
    {"Destroy primary forcefield generators", 2},
};

constexpr Goal level12[] = {
    {"Escape from the firetrap", 0},
    {"Disable the security forcefield", 1},
    {"Defeat Level 1 Arena", 6},
    {"Defeat Level 2 Arena", 5},
    {"Defeat Level 3 Arena", 4},
    {"Defeat Level 4 Arena", 3},
    {"Eliminate Championship Competitors", 8},
    {"Defeat the Proving Grounds Champion", 7},
    {"Escape from the Proving Grounds", 2},
    {"Acquire Level 1 Key"},
    {"Acquire Level 2 Key"},
    {"Acquire Level 3 Key"},
    {"Acquire Level 4 Key"},
};

constexpr Goal level13[] = {
    {"Destroy StormTrooper Leader", 2},
    {"Disable Aft Matcen", 1},
    {"Shut down Engine Core", 0},
    {"Eliminate Remaining StormTroopers", 3},
    {"Reduce Infected Robot Threat", 4},
};

constexpr Goal level14[] = {
    {"Broadcast the Anti-Virus Program", 13},
    {"Start Transmitter Control System", 2},
    {"Upload Anti-Virus Program", 3},
    {"Enable Defense Network Output", 4},
    {"Deactivate Beam Emitter Shield", 5},
    {"Ignite Beam Emitter", 8},
    {"Ensure Success of Transmission", 12},
    {"Find Three Bypass Connectors", 0},
    {"Align Mirror Nodes", 6},
    {"Free Escape Shuttle", 7},
    {"Supply Power to Beam Igniter", 9},
    {"Find Equipment Room Key", 1},
    {"Find Spare Emitter Lens", 10},
    {"Replace Emitter Lens", 11},
};

constexpr Goal level15[] = {
    {"Locate Dravis' secret stronghold", 4},
    {"Locate the Inner Stronghold Passkey", 0},
    {"Find the reactor's replacement fuse", 3},
    {"Repair the Reactor", 1},
    {"Locate the Back-up Reactor", 2},
};

constexpr Goal levels1[] = {
    {"Explore the hidden facility", 3},
    {"Find Area 3", 1},
    {"Find Area 2", 2},
    {"Find Area 1", 0},
};

constexpr Goal levels2[] = {
    {"Destroy the Research Center", 7},
    {"Destroy Blue Key Forcefield Generators", 1},
    {"Destroy Red Key Forcefield Generators", 0},
    {"Acquire the Blue Key", 3},
    {"Acquire the Red Key", 2},
    {"Destroy Reactor Forcefield Generators", 4},
    {"Destroy the Reactor", 5},
    {"Escape the Research Center", 6},
};

} // namespace goals
