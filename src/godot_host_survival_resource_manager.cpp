/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_survival_resource_manager.cpp
 * @brief       GodotHostResourceManager survival reads - body, rest, food, comfort, danger, smoke and the fire cells
 * @description GodotHostResourceManager::read_survival_bodies, read_survival_rests, read_survival_foods,
 *              read_survival_comforts, read_survival_dangers and read_survival_smokes read one record per figure from
 *              the survival ports of ase-pl-survival in every snapshot; read_survival_fires reads one record per fire
 *              cell from ase-pl-ingle, and read_survival_left joins the ash, burn time, steam and smoke of each cell
 *              onto it; stock_figure files one piece of the start stock on the survival stock port. The nine
 *              members stood in godot_host_resource_manager.cpp; the split of that source by purpose (register
 *              D3301, D3349, P2115) lays them here, signatures and bodies unchanged.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-26
 * @modified    2026-12-27
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   read_snapshot()              Survival ports (ase-pl-survival)
 *   ┌──────────────────────┐    ┌────────────────────────────────────┐
 *   │ survival_bodies_     │ <─ │ body records                       │
 *   │ survival_rests_      │ <─ │ rest records                       │
 *   │ survival_foods_      │ <─ │ food records                       │
 *   │ survival_comforts_   │ <─ │ comfort records                    │
 *   │ survival_dangers_    │ <─ │ danger records                     │
 *   │ survival_smokes_     │ <─ │ smoke records                      │
 *   └──────────────────────┘    └────────────────────────────────────┘
 *
 * ECS RESOURCE MANAGER IMPLEMENTATION COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Thread-safe via std::mutex
 * [ ] Proper cleanup in clear_all() - closes/stops BEFORE clearing
 * [ ] No ECS anti-patterns (this is intentionally OOP bridge code)
 * [ ] Implementations in .cpp to avoid mass rebuilds
 * [ ] Header contains ONLY declarations
 * [ ] Layer dependencies checked (only depend on lower layers)
 * [ ] NO file-level static/constexpr (constants → types.hpp)
 * [ ] Filename matches convention
 * [ ] 1 File = 1 ResourceManager
 * [ ] Folder structure matches convention (src/{category}/)
 * [ ] Layer dependencies respected (no upward dependencies)
 * [ ] NO std::shared_ptr in Components - stored HERE via Flyweight Pattern
 * [ ] External resources (shared_ptr, handles) accessed via registry.ctx()
 * [ ] ResourceManager registered in on_start() via registry.ctx().emplace<>()
 * [ ] clear_all() closes resources in REVERSE dependency order
 * [ ] clear_all() called from IniSystem::on_stop() or ShutdownSystem
 */

#include "godot_host_check_resource_manager.hpp"  // put_value: one value of the stock request
#include "godot_host_read_resource_manager.hpp"
#include "godot_host_survival_resource_manager.hpp"

#include <ase/adp/godot/godot_host_start_ops.hpp>               // VivariumStartOps: op_stock behind config_.ops

#include <ase/adp/godot/godot_host_record.hpp>                 // record_value
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // VivariumSurvival*View, the survival members

#include <cmath>
#include <cstdint>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostInput;
using ase::kernel::KernelHostRecord;

HostStatus GodotHostResourceManager::read_survival_bodies() {
    // THE BODIES ARE READ EVERY SNAPSHOT (U01, U03, N0530): ase-metabolism writes the MTB_* values of a figure
    // in every metabolism tick, and the port lays them per figure. A host without the port offers none: the
    // bridge then draws the SHA defaults and logs its gap. A key the record does not carry stays NaN and its
    // row is not shown; a key that stands but is not finite is refused.
    survival_bodies_.clear();
    if (!survival_body_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.survival_body_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    survival_bodies_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumSurvivalBodyView view;
        view.object_id = record.object_id;
        view.effective_temp = record_value(record, kSurvivalKeyEffectiveTemp);
        view.temp_stress = record_value(record, kSurvivalKeyTempStress);
        view.hunger = record_value(record, kSurvivalKeyHunger);
        view.thirst = record_value(record, kSurvivalKeyThirst);
        view.energy = record_value(record, kSurvivalKeyEnergy);
        view.fatigue = record_value(record, kSurvivalKeyFatigue);
        view.health = record_value(record, kSurvivalKeyHealth);
        view.poisoned = record_value(record, kSurvivalKeyPoisoned);
        view.bleeding = record_value(record, kSurvivalKeyBleeding);
        view.emaciated = record_value(record, kSurvivalKeyEmaciated);
        view.well_rested = record_value(record, kSurvivalKeyWellRested);
        view.breath = record_value(record, kSurvivalKeyBreath);
        for (const double value : {view.effective_temp, view.temp_stress, view.hunger, view.thirst, view.energy,
                                   view.fatigue, view.health, view.poisoned, view.bleeding, view.emaciated,
                                   view.well_rested, view.breath}) {
            if (std::isinf(value)) {
                survival_bodies_.clear();
                return refuse_record(*host_, config_.survival_body_port, record.object_id,
                                     "survival body value not finite");
            }
        }
        survival_bodies_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_survival_rests() {
    // THE RESTS ARE READ EVERY SNAPSHOT (U05, N0555): ase-metabolism writes MTB_IS_RESTING and MTB_IS_SLEEPING of a
    // figure in every Regulation pass from the action ase-bdi chose, with MTB_REST_QUALITY and the target of good
    // rest beside them for the side of the sleep (T.11, N0578), and the rest port lays them per figure, apart
    // from the body port, whose record is full at the width of the host. A host without the port offers none: the
    // bridge then keeps the mockup's pose and logs its gap. A key the record does not carry stays NaN; a key that
    // stands but is not finite is refused.
    survival_rests_.clear();
    if (!survival_rest_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.survival_rest_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    survival_rests_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumSurvivalRestView view;
        view.object_id = record.object_id;
        view.is_resting = record_value(record, kSurvivalKeyIsResting);
        view.sleeping = record_value(record, kSurvivalKeySleeping);
        view.rest_quality = record_value(record, kSurvivalKeyRestQuality);
        view.rest_target = record_value(record, kSurvivalKeyRestTarget);
        for (const double value : {view.is_resting, view.sleeping, view.rest_quality, view.rest_target}) {
            if (std::isinf(value)) {
                survival_rests_.clear();
                return refuse_record(*host_, config_.survival_rest_port, record.object_id,
                                     "survival rest value not finite");
            }
        }
        survival_rests_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_survival_foods() {
    // THE SPOIL IS READ EVERY SNAPSHOT (T.8, U07, N0530): ase-entropy rots every piece of food in a bag by the
    // temperature it lies at in each Coordination pass and lays the share of the bearer as ENT_FOOD_ROT_CARRIED, and
    // ase-pl-survival lays one record per figure that carries food in Production (SurvivalHostFoodExptSystem). A host
    // without the port offers none: the bridge then draws the mockup's ring and logs its gap. A key the record does
    // not carry stays NaN; a key that stands but is not finite is refused.
    survival_foods_.clear();
    if (!survival_food_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.survival_food_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    survival_foods_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumSurvivalFoodView view;
        view.object_id = record.object_id;
        view.spoil = record_value(record, kSurvivalKeySpoil);
        if (std::isinf(view.spoil)) {
            survival_foods_.clear();
            return refuse_record(*host_, config_.survival_food_port, record.object_id, "survival food value not finite");
        }
        survival_foods_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_survival_comforts() {
    // THE COMFORT ZONE IS READ EVERY SNAPSHOT (EXT_2 row 11, T0449, N0643): ase-metabolism derives the good bounds of
    // every body value per figure, widened by the conditioning skill SKL_CONDITIONING_LEVEL (MetabolismDervRngSystem,
    // MetabolismRngPubSystem as MTB_RANGE_*_GOOD_LOW and _GOOD_HIGH), and ase-pl-survival lays one record per figure
    // (SurvivalHostCmftExptSystem), each bound on the scale of its value on survival.body.v1. A bound not measured is
    // left out of the record and stays NaN here; a bound that stands but is not finite is refused. A host without the
    // port offers none, and the rail draws the bridge's bands.
    survival_comforts_.clear();
    if (!survival_comfort_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.survival_comfort_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    survival_comforts_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumSurvivalComfortView view;
        view.object_id = record.object_id;
        view.temp_good_low = record_value(record, kSurvivalKeyTempGoodLow);
        view.temp_good_high = record_value(record, kSurvivalKeyTempGoodHigh);
        view.hunger_good_low = record_value(record, kSurvivalKeyHungerGoodLow);
        view.hunger_good_high = record_value(record, kSurvivalKeyHungerGoodHigh);
        view.thirst_good_low = record_value(record, kSurvivalKeyThirstGoodLow);
        view.thirst_good_high = record_value(record, kSurvivalKeyThirstGoodHigh);
        view.energy_good_low = record_value(record, kSurvivalKeyEnergyGoodLow);
        view.energy_good_high = record_value(record, kSurvivalKeyEnergyGoodHigh);
        view.fatigue_good_low = record_value(record, kSurvivalKeyFatigueGoodLow);
        view.fatigue_good_high = record_value(record, kSurvivalKeyFatigueGoodHigh);
        view.health_good_low = record_value(record, kSurvivalKeyHealthGoodLow);
        view.health_good_high = record_value(record, kSurvivalKeyHealthGoodHigh);
        for (const double value : {view.temp_good_low, view.temp_good_high, view.hunger_good_low, view.hunger_good_high,
                                   view.thirst_good_low, view.thirst_good_high, view.energy_good_low,
                                   view.energy_good_high, view.fatigue_good_low, view.fatigue_good_high,
                                   view.health_good_low, view.health_good_high}) {
            if (std::isinf(value)) {
                survival_comforts_.clear();
                return refuse_record(*host_, config_.survival_comfort_port, record.object_id,
                                     "survival comfort bound not finite");
            }
        }
        survival_comforts_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_survival_dangers() {
    // THE BAD ENDS ARE READ EVERY SNAPSHOT (EXT_2 row 11, T0449, N0644): ase-metabolism derives the bad bounds of every
    // body value per figure (MTB_RANGE_*_BAD_LOW and _BAD_HIGH), and ase-pl-survival lays one record per figure
    // (SurvivalHostDngrExptSystem) on the scale of survival.body.v1. A bound not measured stays NaN; a bound that
    // stands but is not finite is refused. A host without the port offers none, and the rail draws the bridge's bands.
    survival_dangers_.clear();
    if (!survival_danger_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.survival_danger_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    survival_dangers_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumSurvivalDangerView view;
        view.object_id = record.object_id;
        view.temp_bad_low = record_value(record, kSurvivalKeyTempBadLow);
        view.temp_bad_high = record_value(record, kSurvivalKeyTempBadHigh);
        view.hunger_bad_low = record_value(record, kSurvivalKeyHungerBadLow);
        view.hunger_bad_high = record_value(record, kSurvivalKeyHungerBadHigh);
        view.thirst_bad_low = record_value(record, kSurvivalKeyThirstBadLow);
        view.thirst_bad_high = record_value(record, kSurvivalKeyThirstBadHigh);
        view.energy_bad_low = record_value(record, kSurvivalKeyEnergyBadLow);
        view.energy_bad_high = record_value(record, kSurvivalKeyEnergyBadHigh);
        view.fatigue_bad_low = record_value(record, kSurvivalKeyFatigueBadLow);
        view.fatigue_bad_high = record_value(record, kSurvivalKeyFatigueBadHigh);
        view.health_bad_low = record_value(record, kSurvivalKeyHealthBadLow);
        view.health_bad_high = record_value(record, kSurvivalKeyHealthBadHigh);
        for (const double value : {view.temp_bad_low, view.temp_bad_high, view.hunger_bad_low, view.hunger_bad_high,
                                   view.thirst_bad_low, view.thirst_bad_high, view.energy_bad_low, view.energy_bad_high,
                                   view.fatigue_bad_low, view.fatigue_bad_high, view.health_bad_low,
                                   view.health_bad_high}) {
            if (std::isinf(value)) {
                survival_dangers_.clear();
                return refuse_record(*host_, config_.survival_danger_port, record.object_id,
                                     "survival danger bound not finite");
            }
        }
        survival_dangers_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_survival_smokes() {
    // THE SOOT IS READ EVERY SNAPSHOT (T.8, U06, D2500): ase-fire lays the soot of every fire cell on the raster cell
    // of its fuel body in each Dissemination pass (FireSmokCellCalcSystem, HUB_GIS_SMOK_CELL_REQ), ase-gis sums it per
    // cell under each figure as GIS_LOCAL_SOOT in Regulation (GisLyrNthrSmokCellSystem), and ase-pl-survival lays one
    // record per figure in Production (SurvivalHostSmokExptSystem). A host without the port offers none: the bridge
    // then leaves the plume on the owner's grade of the air and logs its gap. A key the record does not carry stays
    // NaN; a key that stands but is not finite is refused.
    survival_smokes_.clear();
    if (!survival_smoke_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.survival_smoke_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    survival_smokes_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumSurvivalSmokeView view;
        view.object_id = record.object_id;
        view.soot = record_value(record, kSurvivalKeySoot);
        view.smell = record_value(record, kSurvivalKeySmell);
        if (std::isinf(view.soot) || std::isinf(view.smell)) {
            survival_smokes_.clear();
            return refuse_record(*host_, config_.survival_smoke_port, record.object_id, "survival smoke value not finite");
        }
        survival_smokes_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_survival_fires() {
    // THE FIRE CELLS ARE READ EVERY SNAPSHOT (U04, B0657): ase-fire turns its HUB_FIRE_CELL rows in every fire tick,
    // ase-atmosphere its air, and ase-pl-ingle lays one record per cell in Production (IngleHostFireExptSystem). A
    // host without the port offers no cell: the bridge then draws the SHA defaults and logs its gap. A key the
    // record does not carry stays NaN; a key that stands but is not finite is refused.
    survival_fires_.clear();
    if (!survival_fire_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.survival_fire_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    survival_fires_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumSurvivalFireView view;
        view.object_id = record.object_id;
        view.flame = record_value(record, kFireKeyFlame);
        view.ember = record_value(record, kFireKeyEmber);
        view.ash = record_value(record, kFireKeyAsh);
        view.fuel = record_value(record, kFireKeyFuel);
        view.fuel_laid = record_value(record, kFireKeyFuelLaid);
        view.heat = record_value(record, kFireKeyHeat);
        view.body = record_value(record, kFireKeyBody);
        view.oxygen = record_value(record, kFireKeyOxygen);
        view.toxicity = record_value(record, kFireKeyToxicity);
        view.charcoal = record_value(record, kFireKeyCharcoal);
        view.breath_state = record_value(record, kFireKeyBreath);
        view.breath_normal = record_value(record, kFireKeyBreathNormal);
        // The ash and the burn time travel on ingle.left.v1 (read_survival_left, right after this pass); until a
        // left record names this cell, neither is measured.
        view.ash_kg = std::nan("");
        view.burn_left = std::nan("");
        view.drying = std::nan("");
        view.smoking = std::nan("");
        for (const double value : {view.flame, view.charcoal, view.ember, view.ash, view.fuel, view.fuel_laid,
                                   view.heat, view.body, view.oxygen, view.toxicity, view.breath_state,
                                   view.breath_normal}) {
            if (std::isinf(value)) {
                survival_fires_.clear();
                return refuse_record(*host_, config_.survival_fire_port, record.object_id,
                                     "fire cell value not finite");
            }
        }
        survival_fires_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_survival_left() {
    // THE ASH AND THE BURN TIME ARE READ EVERY SNAPSHOT, RIGHT AFTER THE FIRE CELLS (T.8, E0257): the fire record
    // holds the twelve values a host record takes, so ase-pl-ingle lays the kg of ash (HUB_ENT_ASH_REQ_ASH) and the
    // seconds the fuel lasts (HUB_FIRE_CELL_BURN_LEFT) on a port of its own, object id = the same fire cell
    // (IngleHostLeftExptSystem). Each left record is joined onto the fire cell of its object id; a key it does not
    // carry stays NaN, a key that stands but is not finite is refused, and a left record without a fire cell of
    // the same pass belongs to no cell the card shows and is left.
    if (!survival_left_offered() || survival_fires_.empty()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.survival_left_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        const double ash_kg = record_value(record, kLeftKeyAshKg);
        const double burn_left = record_value(record, kLeftKeyBurnLeft);
        const double drying = record_value(record, kLeftKeyDrying);
        const double smoking = record_value(record, kLeftKeySmoking);
        if (std::isinf(ash_kg) || std::isinf(burn_left) || std::isinf(drying) || std::isinf(smoking)) {
            return refuse_record(*host_, config_.survival_left_port, record.object_id,
                                 "fire cell ash, burn time, steam or smoke not finite");
        }
        for (VivariumSurvivalFireView& view : survival_fires_) {
            if (view.object_id == record.object_id) {
                view.ash_kg = ash_kg;
                view.burn_left = burn_left;
                view.drying = drying;
                view.smoking = smoking;
            }
        }
    }
    return ase::kernel::HostStatusOk;
}

/**
 * Lays one piece of the start stock into the bag of a figure (T.8): the item travels as the hash of its
 * item_art.json key, the mass in kg, and `piece` as the identity the host gives that piece (never 0, one per piece
 * of figure.stock); ase-pl-survival files it as HUB_EQP_FOOD_REQ with HUB_EQP_FOOD_REQ_PIECE, and ase-equipment
 * names it back as HUB_EQP_ITEM_HOST, so the host pairs two pieces of one kind (N0669).
 */
HostStatus GodotHostResourceManager::stock_figure(uint32_t figure, uint32_t item, double kg, uint32_t piece) {
    // One piece of the start stock (T.8, usecase:5378): the item travels as the hash of its item_art.json key, the
    // mass in kg, and the piece as the identity the host gives it (N0669); ase-pl-survival keeps it as
    // HUB_EQP_FOOD_REQ_PIECE, refuses 0 and every value outside the u32, and ase-equipment names it back as
    // HUB_EQP_ITEM_HOST. Whether the figure stands and the piece is whole is ase-pl-survival's and ase-equipment's to
    // check.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (config_.survival_stock_port.empty() || !port_offered(config_.survival_stock_port.c_str())) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    (void)put_value(input, kSurvivalKeyKind, static_cast<double>(item));
    (void)put_value(input, kSurvivalKeyKg, kg);
    (void)put_value(input, kSurvivalKeyPiece, static_cast<double>(piece));
    return submit_request(config_.survival_stock_port.c_str(), config_.ops->op_stock.c_str(), &input);
}

}  // namespace ase::adp::godot
