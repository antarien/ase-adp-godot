#pragma once

/**
 * ASE GODOT ADAPTER - HOST SURVIVAL VIEW
 *
 * @file        godot_host_survival_view_class.hpp
 * @brief       The body, rest, food, comfort zone, bad ends and smoke of each figure as the survival ports showed them
 * @description The copies GodotHostResourceManager keeps of the records of the survival ports (PLAN_ASE_VIVARIUM_PHASE_06_HUD
 *              U01 to U07, PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP T.8): one view per figure and port, each value as the
 *              module that measures it filed it. The view computes none of the values. One purpose of the class header
 *              godot_host_resource_manager_class.hpp, split off it under the same ending (register P2153,
 *              WRFL_ASE_TIER_WIPE, the header ratchet): every unit that names the class reads these views through it,
 *              as before.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-27
 * @modified    2026-12-27
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>

namespace ase::adp::godot {

/**
 * The body of one figure as the last snapshot of the survival body port showed it - a copy (PLAN_ASE_VIVARIUM_PHASE_06_HUD
 * U01, U03 and U05, N0530). ase-metabolism writes the MTB_* values per figure, its felt temperature from the ase-gis
 * layer GIS_LOCAL_TEMP; the port lays them per figure. A key the record does not carry stands as NaN, and the rail
 * does not show that row. The view computes none of the values.
 */
struct VivariumSurvivalBodyView {
    uint32_t object_id = 0;        // the figure the body belongs to
    double   effective_temp = 0.0; // MTB_EFFECTIVE_TEMP: the felt temperature in degrees
    double   temp_stress = 0.0;    // MTB_TEMP_STRESS: 0 to 1
    double   hunger = 0.0;         // MTB_HUNGER: 0 to 100
    double   thirst = 0.0;         // MTB_THIRST: 0 to 100
    double   energy = 0.0;         // MTB_ENERGY: 0 to 100
    double   fatigue = 0.0;        // MTB_FATIGUE: 0 to 1
    double   health = 0.0;         // MTB_HEALTH: 0 to 100
    double   poisoned = 0.0;       // TAG_MTB_POISONED: 1 or 0 by its rule in hub_thresholds.json (U02)
    double   bleeding = 0.0;       // TAG_MTB_BLEEDING: 1 or 0
    double   emaciated = 0.0;      // TAG_MTB_EMACIATED: 1 or 0
    double   well_rested = 0.0;    // TAG_MTB_WELL_RESTED: 1 or 0
    double   breath = 0.0;         // GIS_LOCAL_BREATH: the air at the figure, 0 normal or better to 1 none (N0532)
};

/**
 * The rest of one figure as the last snapshot of the survival rest port showed it - a copy (PLAN_ASE_VIVARIUM_PHASE_06_HUD
 * U05, N0555). ase-metabolism derives both values from the action ase-bdi chose (BDI_CONST_ACTION_WAIT and
 * BDI_CONST_ACTION_SLEEP); a port of its own, because the body record is full at the width of the host. A key the
 * record does not carry stands as NaN, and the rest card keeps the mockup's pose for it.
 */
struct VivariumSurvivalRestView {
    uint32_t object_id = 0;        // the figure the rest belongs to
    double   is_resting = 0.0;     // MTB_IS_RESTING (MetabolismRstSystem, 2 Hz): 1 while the figure rests, else 0 (U05, T0307)
    double   sleeping = 0.0;       // MTB_IS_SLEEPING (MetabolismRstSystem): 1 while the resting figure sleeps, else 0 (U05, N0555)
    double   rest_quality = 0.0;   // MTB_REST_QUALITY (MetabolismHubDrvPubSystem): 0 to 1, the side of the sleep (FIRECAMP T.11, N0578)
    double   rest_target = 0.0;    // MTB_CONST_REST_QUALITY_TARGET on GLOBAL: the rest quality of good rest (T.11, N0578)
};

/**
 * The spoil of the food one figure carries as the last snapshot of the survival food port showed it - a copy
 * (PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP T.8, the ring ESTRAGO U07, N0530). ase-entropy rots every piece of the bag by
 * its temperature and lays the mass-weighted share of the figure as ENT_FOOD_ROT_CARRIED; a figure without food has
 * no record. A key the record does not carry stands as NaN, and the ring then keeps the mockup's share.
 */
struct VivariumSurvivalFoodView {
    uint32_t object_id = 0;  // the figure whose bag the food lies in
    double   spoil = 0.0;    // ENT_FOOD_ROT_CARRIED (EntropyFoodDcySystem): 0 fresh to 1 rotten, weighted by mass
};

/**
 * The comfort zone of every body value of one figure as the last snapshot of the survival comfort port showed it - a
 * copy (PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 11, T0449, N0643). ase-metabolism derives MTB_RANGE_*_GOOD_LOW and
 * _GOOD_HIGH per figure and widens them by the conditioning skill (MetabolismDervRngSystem), SurvivalHostCmftExptSystem
 * files them; each bound stands on the scale of its value on the body port. A bound the record does not carry stands
 * as NaN, and the rail then keeps the bridge's band for that end.
 */
struct VivariumSurvivalComfortView {
    uint32_t object_id = 0;           // the figure the zone belongs to
    double   temp_good_low = 0.0;     // MTB_RANGE_TEMP_GOOD_LOW, degrees C
    double   temp_good_high = 0.0;    // MTB_RANGE_TEMP_GOOD_HIGH, degrees C
    double   hunger_good_low = 0.0;   // MTB_RANGE_HUNGER_GOOD_LOW, 0 to 100
    double   hunger_good_high = 0.0;  // MTB_RANGE_HUNGER_GOOD_HIGH, 0 to 100
    double   thirst_good_low = 0.0;   // MTB_RANGE_THIRST_GOOD_LOW, 0 to 100
    double   thirst_good_high = 0.0;  // MTB_RANGE_THIRST_GOOD_HIGH, 0 to 100
    double   energy_good_low = 0.0;   // MTB_RANGE_ENERGY_GOOD_LOW, energy points
    double   energy_good_high = 0.0;  // MTB_RANGE_ENERGY_GOOD_HIGH, energy points
    double   fatigue_good_low = 0.0;  // MTB_RANGE_FATIGUE_GOOD_LOW, share
    double   fatigue_good_high = 0.0; // MTB_RANGE_FATIGUE_GOOD_HIGH, share
    double   health_good_low = 0.0;   // MTB_RANGE_HEALTH_GOOD_LOW, share
    double   health_good_high = 0.0;  // MTB_RANGE_HEALTH_GOOD_HIGH, share
};

/**
 * The bad ends of every body value of one figure as the last snapshot of the survival danger port showed it - a copy
 * (PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 11, T0449, N0644). ase-metabolism derives MTB_RANGE_*_BAD_LOW and _BAD_HIGH
 * per figure, SurvivalHostDngrExptSystem files them on the scale of the body port. A bound the record does not carry
 * stands as NaN, and the rail then keeps the bridge's band for that end.
 */
struct VivariumSurvivalDangerView {
    uint32_t object_id = 0;           // the figure the bad ends belong to
    double   temp_bad_low = 0.0;      // MTB_RANGE_TEMP_BAD_LOW: at or below, the body freezes
    double   temp_bad_high = 0.0;     // MTB_RANGE_TEMP_BAD_HIGH: at or above, the body overheats
    double   hunger_bad_low = 0.0;    // MTB_RANGE_HUNGER_BAD_LOW: at or below, overfed
    double   hunger_bad_high = 0.0;   // MTB_RANGE_HUNGER_BAD_HIGH: at or above, starving
    double   thirst_bad_low = 0.0;    // MTB_RANGE_THIRST_BAD_LOW: at or below, overfull
    double   thirst_bad_high = 0.0;   // MTB_RANGE_THIRST_BAD_HIGH: at or above, drying out
    double   energy_bad_low = 0.0;    // MTB_RANGE_ENERGY_BAD_LOW: at or below, exhausted
    double   energy_bad_high = 0.0;   // MTB_RANGE_ENERGY_BAD_HIGH: at or above, hyperactive
    double   fatigue_bad_low = 0.0;   // MTB_RANGE_FATIGUE_BAD_LOW: at or below, restless
    double   fatigue_bad_high = 0.0;  // MTB_RANGE_FATIGUE_BAD_HIGH: at or above, overtired
    double   health_bad_low = 0.0;    // MTB_RANGE_HEALTH_BAD_LOW: at or below, the health alert
    double   health_bad_high = 0.0;   // MTB_RANGE_HEALTH_BAD_HIGH: the top of the share
};

/**
 * The soot in the air of the cell one figure stands in, as the last snapshot of the survival smoke port showed it - a
 * copy (PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP T.8, the smoke plume of the air mark U06, D2500). ase-fire lays the soot of
 * every fire cell on the raster cell of its fuel body (FireSmokCellCalcSystem), ase-gis sums it per cell under each
 * figure as GIS_LOCAL_SOOT (GisLyrNthrSmokCellSystem); a key the record does not carry stands as NaN.
 */
struct VivariumSurvivalSmokeView {
    uint32_t object_id = 0;  // the figure whose cell the soot hangs in
    double   soot = 0.0;     // GIS_LOCAL_SOOT: kg of soot the fires gave to the air of the figure's cell, 0 where none smoked
    double   smell = 0.0;    // PER_SMELL_SMOKE: share of smoke the figure's nose caught in the sphere around it (wind-carried, B3)
};

}  // namespace ase::adp::godot
