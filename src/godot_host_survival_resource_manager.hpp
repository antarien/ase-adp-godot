#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_survival_resource_manager.hpp
 * @brief       GodotHostResourceManager survival - the keys of the survival ports of ase-pl-survival
 * @description The keys of the body, rest, food, smoke, stock, comfort and danger records the adapter reads from
 *              and writes to ase-pl-survival. They stood in the anonymous namespace of godot_host_resource_manager.cpp;
 *              the split of that source by purpose (register D3301) declares them here, private to the parts under
 *              src, read by the survival reads in godot_host_survival_resource_manager.cpp and by the stock request
 *              of the origin, every name, value and comment unchanged.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-26
 * @modified    2026-12-26
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   read_survival_*()            Survival ports (ase-pl-survival)
 *   ┌──────────────────────┐    ┌────────────────────────────────────┐
 *   │ survival_bodies_     │ <─ │ one body record per figure         │
 *   │ survival_rests_      │ <─ │ one rest record per figure         │
 *   │ survival_foods_      │ <─ │ one food record per carrier        │
 *   │ survival_comforts_   │ <─ │ the good bounds per figure         │
 *   │ survival_dangers_    │ <─ │ the bad bounds per figure          │
 *   │ survival_smokes_     │ <─ │ the soot and smell per figure      │
 *   └──────────────────────┘    └────────────────────────────────────┘
 *
 * ECS RESOURCE MANAGER HEADER COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Header contains ONLY declarations (implementations in .cpp!)
 * [ ] Thread-safe method signatures (const where possible)
 * [ ] store_*(), get_*(), remove_*(), has_*() method pattern
 * [ ] clear_all() for shutdown cleanup
 * [ ] Private mutex for thread safety
 * [ ] Private maps for resource storage
 * [ ] NO inline implementations (prevents mass rebuilds!)
 */

namespace ase::adp::godot {

/**
 * THE KEYS OF THE SURVIVAL PORTS (U01 to U07, T.8, T0449): the adapter reads one record per figure from each port and
 * writes the stock request. Only this unit reads them, so they stand here and not in types.hpp.
 */
inline constexpr const char* kSurvivalKeyEffectiveTemp = "effective_temp";  // survival body: MTB_EFFECTIVE_TEMP, degrees (N0530)
inline constexpr const char* kSurvivalKeyTempStress = "temp_stress";        // survival body: MTB_TEMP_STRESS, 0 to 1
inline constexpr const char* kSurvivalKeyHunger = "hunger";                 // survival body: MTB_HUNGER, 0 to 100
inline constexpr const char* kSurvivalKeyThirst = "thirst";                 // survival body: MTB_THIRST, 0 to 100
inline constexpr const char* kSurvivalKeyEnergy = "energy";                 // survival body: MTB_ENERGY, 0 to 100
inline constexpr const char* kSurvivalKeyFatigue = "fatigue";               // survival body: MTB_FATIGUE, 0 to 1
inline constexpr const char* kSurvivalKeyHealth = "health";                 // survival body: MTB_HEALTH, 0 to 100
inline constexpr const char* kSurvivalKeyPoisoned = "poisoned";             // survival body: TAG_MTB_POISONED, 1 or 0 (U02)
inline constexpr const char* kSurvivalKeyBleeding = "bleeding";             // survival body: TAG_MTB_BLEEDING, 1 or 0
inline constexpr const char* kSurvivalKeyEmaciated = "emaciated";           // survival body: TAG_MTB_EMACIATED, 1 or 0
inline constexpr const char* kSurvivalKeyWellRested = "well_rested";        // survival body: TAG_MTB_WELL_RESTED, 1 or 0
inline constexpr const char* kSurvivalKeyBreath = "breath";                  // survival body: GIS_LOCAL_BREATH, 0 normal or better to 1 none (N0532)
inline constexpr const char* kSurvivalKeyIsResting = "is_resting";          // survival rest: MTB_IS_RESTING, 1 while resting (U05)
inline constexpr const char* kSurvivalKeySleeping = "sleeping";              // survival rest: MTB_IS_SLEEPING, 1 while the resting figure sleeps (N0555)
inline constexpr const char* kSurvivalKeyRestQuality = "rest_quality";       // survival rest: MTB_REST_QUALITY, 0 to 1 (FIRECAMP T.11, N0578)
inline constexpr const char* kSurvivalKeyRestTarget = "rest_target";         // survival rest: MTB_CONST_REST_QUALITY_TARGET, good rest (N0578)
inline constexpr const char* kSurvivalKeySpoil = "spoil";                   // survival food: ENT_FOOD_ROT_CARRIED, 0 fresh to 1 rotten (U07)
inline constexpr const char* kSurvivalKeySoot = "soot";                      // survival smoke: GIS_LOCAL_SOOT, kg of soot in the air of the figure's cell (U06, D2500)
inline constexpr const char* kSurvivalKeySmell = "smell";                    // survival smoke: PER_SMELL_SMOKE, share of smoke the figure's nose caught (B3)
inline constexpr const char* kSurvivalKeyKind = "kind";                      // survival stock: the hash of the item_art.json key of the food (T.8)
inline constexpr const char* kSurvivalKeyKg = "kg";                          // survival stock: the fresh mass of the piece, kg (T.8)
inline constexpr const char* kSurvivalKeyPiece = "piece";                    // survival stock: the identity the host gives the piece, HUB_EQP_FOOD_REQ_PIECE (N0669)
// survival.comfort.v1 and survival.danger.v1 of ase-pl-survival (T0449, EXT_2 row 11): SURVIVAL_HOST_KEY_* in its types.hpp
inline constexpr const char* kSurvivalKeyTempGoodLow = "temp_good_low";        // survival comfort: MTB_RANGE_TEMP_GOOD_LOW
inline constexpr const char* kSurvivalKeyTempGoodHigh = "temp_good_high";      // survival comfort: MTB_RANGE_TEMP_GOOD_HIGH
inline constexpr const char* kSurvivalKeyHungerGoodLow = "hunger_good_low";    // survival comfort: MTB_RANGE_HUNGER_GOOD_LOW
inline constexpr const char* kSurvivalKeyHungerGoodHigh = "hunger_good_high";  // survival comfort: MTB_RANGE_HUNGER_GOOD_HIGH
inline constexpr const char* kSurvivalKeyThirstGoodLow = "thirst_good_low";    // survival comfort: MTB_RANGE_THIRST_GOOD_LOW
inline constexpr const char* kSurvivalKeyThirstGoodHigh = "thirst_good_high";  // survival comfort: MTB_RANGE_THIRST_GOOD_HIGH
inline constexpr const char* kSurvivalKeyEnergyGoodLow = "energy_good_low";    // survival comfort: MTB_RANGE_ENERGY_GOOD_LOW
inline constexpr const char* kSurvivalKeyEnergyGoodHigh = "energy_good_high";  // survival comfort: MTB_RANGE_ENERGY_GOOD_HIGH
inline constexpr const char* kSurvivalKeyFatigueGoodLow = "fatigue_good_low";  // survival comfort: MTB_RANGE_FATIGUE_GOOD_LOW
inline constexpr const char* kSurvivalKeyFatigueGoodHigh = "fatigue_good_high";  // survival comfort: MTB_RANGE_FATIGUE_GOOD_HIGH
inline constexpr const char* kSurvivalKeyHealthGoodLow = "health_good_low";    // survival comfort: MTB_RANGE_HEALTH_GOOD_LOW
inline constexpr const char* kSurvivalKeyHealthGoodHigh = "health_good_high";  // survival comfort: MTB_RANGE_HEALTH_GOOD_HIGH
inline constexpr const char* kSurvivalKeyTempBadLow = "temp_bad_low";          // survival danger: MTB_RANGE_TEMP_BAD_LOW
inline constexpr const char* kSurvivalKeyTempBadHigh = "temp_bad_high";        // survival danger: MTB_RANGE_TEMP_BAD_HIGH
inline constexpr const char* kSurvivalKeyHungerBadLow = "hunger_bad_low";      // survival danger: MTB_RANGE_HUNGER_BAD_LOW
inline constexpr const char* kSurvivalKeyHungerBadHigh = "hunger_bad_high";    // survival danger: MTB_RANGE_HUNGER_BAD_HIGH
inline constexpr const char* kSurvivalKeyThirstBadLow = "thirst_bad_low";      // survival danger: MTB_RANGE_THIRST_BAD_LOW
inline constexpr const char* kSurvivalKeyThirstBadHigh = "thirst_bad_high";    // survival danger: MTB_RANGE_THIRST_BAD_HIGH
inline constexpr const char* kSurvivalKeyEnergyBadLow = "energy_bad_low";      // survival danger: MTB_RANGE_ENERGY_BAD_LOW
inline constexpr const char* kSurvivalKeyEnergyBadHigh = "energy_bad_high";    // survival danger: MTB_RANGE_ENERGY_BAD_HIGH
inline constexpr const char* kSurvivalKeyFatigueBadLow = "fatigue_bad_low";    // survival danger: MTB_RANGE_FATIGUE_BAD_LOW
inline constexpr const char* kSurvivalKeyFatigueBadHigh = "fatigue_bad_high";  // survival danger: MTB_RANGE_FATIGUE_BAD_HIGH
inline constexpr const char* kSurvivalKeyHealthBadLow = "health_bad_low";      // survival danger: MTB_RANGE_HEALTH_BAD_LOW
inline constexpr const char* kSurvivalKeyHealthBadHigh = "health_bad_high";    // survival danger: MTB_RANGE_HEALTH_BAD_HIGH
inline constexpr const char* kFireKeyFlame = "flame";          // fire cell: mark HUB_FIRE_CELL_FLAM, 1 or 0 (IGL_HOST_KEY_FLAME)
inline constexpr const char* kFireKeyEmber = "ember";          // fire cell: mark HUB_FIRE_CELL_EMBR, 1 or 0 (IGL_HOST_KEY_EMBER)
inline constexpr const char* kFireKeyAsh = "ash";              // fire cell: mark HUB_FIRE_CELL_ASH, 1 or 0 (IGL_HOST_KEY_ASH)
inline constexpr const char* kFireKeyFuel = "fuel";            // fire cell: HUB_FIRE_CELL_FUEL, fuel left (IGL_HOST_KEY_FUEL_LEFT)
inline constexpr const char* kFireKeyFuelLaid = "fuel_laid";   // fire cell: HUB_FIRE_CELL_FUEL_LAID (IGL_HOST_KEY_FUEL_LAID)
inline constexpr const char* kFireKeyHeat = "heat";            // fire cell: HUB_FIRE_CELL_HEAT (IGL_HOST_KEY_HEAT)
inline constexpr const char* kFireKeyBody = "body";            // fire cell: HUB_FIRE_CELL_BODY, the fuel body (IGL_HOST_KEY_BODY)
inline constexpr const char* kFireKeyOxygen = "oxygen";        // fire cell: ATM_OXYGEN_FACTOR, 1 is normal (IGL_HOST_KEY_OXYGEN)
inline constexpr const char* kFireKeyToxicity = "toxicity";    // fire cell: ATM_TOXICITY, 0 to 1 (IGL_HOST_KEY_TOXICITY)
inline constexpr const char* kFireKeyCharcoal = "charcoal";    // fire cell: mark HUB_FIRE_CELL_CHAR, 1 or 0 (IGL_HOST_KEY_CHARCOAL)
inline constexpr const char* kFireKeyBreath = "breath_state";  // fire cell: ATM_GAS_BTH_STATE, 0 to 4 (IGL_HOST_KEY_BREATH)
inline constexpr const char* kFireKeyBreathNormal = "breath_normal";  // fire cell: ATM_CONST_BREATHABILITY_NORMAL, the grade of normal air
inline constexpr const char* kLeftKeyAshKg = "ash_kg";         // left record: HUB_ENT_ASH_REQ_ASH, kg of ash since the cell was laid (IGL_HOST_KEY_ASH_KG)
inline constexpr const char* kLeftKeyBurnLeft = "burn_left";   // left record: HUB_FIRE_CELL_BURN_LEFT, seconds the fuel lasts (IGL_HOST_KEY_BURN_LEFT)
inline constexpr const char* kLeftKeyDrying = "drying";        // left record: mark HUB_FIRE_CELL_DRYG, 1 while unburnt wood steams (IGL_HOST_KEY_DRYING)
inline constexpr const char* kLeftKeySmoking = "smoking";      // left record: mark HUB_FIRE_CELL_SMOK, 1 while unburnt wood smokes (IGL_HOST_KEY_SMOKING)

}  // namespace ase::adp::godot
