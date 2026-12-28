/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_patch_resource_manager.cpp
 * @brief       GodotHostResourceManager patch reads - the condition, stage and patch ports of one snapshot
 * @description read_patch_ports: the condition and stage codes of ase-plant and the patch records, read into the
 *              patch views, places and picture points its arguments name, under their own names. The body stood at
 *              the head of GodotHostResourceManager::read_snapshot in godot_host_resource_manager.cpp; the split of
 *              that source by purpose (register D3291) lays it here, every line and comment unchanged, closed by
 *              the success the read went on with.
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
 *   read_snapshot()              Patch ports (ase-pl-flora)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ patches_       │ <─────── │ cond, stage, patch                 │
 *   │ places_        │ <─────── │ the place of every patch record    │
 *   └────────────────┘          └────────────────────────────────────┘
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

#include "godot_host_patch_resource_manager.hpp"
#include "godot_host_read_resource_manager.hpp"

#include <ase/adp/godot/godot_host_record.hpp>  // record_value, whole
#include <ase/adp/godot/jump/types.hpp>         // GODOT_KEY_SHOOT_M: the shoot height of the picture points
#include <ase/adp/godot/patch/types.hpp>        // GODOT_CODE_UNKNOWN, GODOT_STAGE_COUNT, the patch keys
#include <ase/adp/godot/port/plant/types.hpp>   // GODOT_KEY_STGE_*, the plant port keys
#include <ase/adp/godot/port/record/types.hpp>  // GODOT_KEY_X, _Y, _Z: the stem base of a record

#include <cmath>
#include <cstdint>
#include <memory>
#include <unordered_map>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

HostStatus read_patch_ports(const std::unique_ptr<ase::kernel::KernelEmbeddedHost>& host_,
                            const VivariumStartConfig& config_, std::vector<KernelHostRecord>& records_,
                            std::unordered_map<uint32_t, VivariumPatchView>& patches_,
                            std::unordered_map<uint32_t, uint32_t>& places_,
                            std::unordered_map<uint32_t, VivariumPictureView>& pictures_) {
    uint32_t written = 0u;
    // THE CONDITION CODES ARE ASE-PLANT'S (FLORA_HOST_PORT_COND, usecase:101340 - show the bed condition, D2454):
    // ase-pl-flora files PLT_CONST_COND_HEALTHY, PLT_CONST_COND_WLTG and PLT_CONST_COND_DEAD as one record, and
    // the view compares the condition of each patch against them, never against a number of its own. While no
    // record came (the codes not yet on the star) every condition stays unknown; two records are a broken port.
    HostStatus status = snapshot_all(*host_, config_.cond_port, records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    if (written > 1u) {
        return refuse_record(*host_, config_.cond_port, records_[1].object_id, "more than one condition record");
    }
    const double nan = std::nan("");
    const double cond_healthy = written == 1u ? record_value(records_[0], GODOT_KEY_COND_HEALTHY) : nan;
    const double cond_wilted = written == 1u ? record_value(records_[0], GODOT_KEY_COND_WILTED) : nan;
    const double cond_dead = written == 1u ? record_value(records_[0], GODOT_KEY_COND_DEAD) : nan;
    const bool codes = whole(cond_healthy) && whole(cond_wilted) && whole(cond_dead);

    // THE STAGE CODES ARE ASE-PLANT'S (FLORA_HOST_PORT_STAGE, usecase:101635 - show the plant stage, D2455):
    // ase-pl-flora files PLT_CONST_STAGE_SEED, _SPRT, _GROW and _MTUR as one record, and the view turns the stage
    // of each patch into its position among them (stage_key), never against a number of its own. While no record
    // came every stage stays unknown; two records are a broken port.
    status = snapshot_all(*host_, config_.stage_port, records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    if (written > 1u) {
        return refuse_record(*host_, config_.stage_port, records_[1].object_id, "more than one stage record");
    }
    double stage_codes[GODOT_STAGE_COUNT] = {};
    bool stage_codes_known = written == 1u;
    for (uint8_t position = 0u; position < GODOT_STAGE_COUNT; ++position) {
        stage_codes[position] = written == 1u ? record_value(records_[0], stage_key(position)) : nan;
        stage_codes_known = stage_codes_known && whole(stage_codes[position]);
    }

    status = snapshot_all(*host_, config_.patch_port, records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    patches_.clear();
    places_.clear();
    pictures_.clear();
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = records_[i];
        VivariumPatchView view;
        view.object_id = record.object_id;
        const double place = record_value(record, GODOT_KEY_PLACE);
        const double stage = record_value(record, GODOT_KEY_STAGE);
        const double condition = record_value(record, GODOT_KEY_CONDITION);
        view.coverage = record_value(record, GODOT_KEY_COVERAGE);
        // the soil water stands on the soil port, read below (usecase:101340 - show the bed condition); until
        // its record for this patch is read it is not measured
        view.soil_mm = std::nan("");
        view.soil_rel = std::nan("");
        view.capacity_mm = std::nan("");
        view.root_m = std::nan("");
        // the stage forecasts stand on the forecast port, read below; until its record for this patch
        // is read they are not measured
        view.grow_at_h = std::nan("");
        view.mtur_at_h = std::nan("");
        // the autumn colour of the individual stands on the autumn port, read below (usecase:101646 colour the
        // leaves in autumn); until its record for this patch is read it is not measured
        view.autumn = std::nan("");
        // the stem base: x and z from the lay request, y once ase-terrain levelled the disc (03.11)
        view.x = record_value(record, GODOT_KEY_X);
        view.y = record_value(record, GODOT_KEY_Y);
        view.z = record_value(record, GODOT_KEY_Z);
        // THE PORT CONTRACT IS THE PLACE. ase-pl-flora writes a key only while the input row behind
        // it stands (FloraHostPtchExptSystem: a key stands only while its row stands, never a zero
        // the modules did not publish), so before the first runs of the modules a record carries
        // its place and nothing else. A missing value is NOT MEASURED YET: a code stays unknown, a
        // number stays NaN, which share() draws as nothing. A record without a whole place is a
        // broken port, not a value to draw.
        if (!whole(place)) {
            patches_.clear();
            places_.clear();
            return refuse_record(*host_, config_.patch_port, record.object_id, "place is no whole number");
        }
        view.place = static_cast<uint32_t>(place);
        view.stage = GODOT_CODE_UNKNOWN;
        for (uint8_t position = 0u; stage_codes_known && whole(stage) && position < GODOT_STAGE_COUNT; ++position) {
            if (stage == stage_codes[position]) {
                view.stage = position;
            }
        }
        view.seed = stage_named(view.stage, GODOT_KEY_STGE_SEED);
        view.sprout = stage_named(view.stage, GODOT_KEY_STGE_SPRT);
        view.grow = stage_named(view.stage, GODOT_KEY_STGE_GROW);
        view.mature = stage_named(view.stage, GODOT_KEY_STGE_MTUR);
        view.condition = condition;
        view.wilted = codes && whole(condition) && condition == cond_wilted;
        view.dead = codes && whole(condition) && condition == cond_dead;
        view.cond_known = view.wilted || view.dead || (codes && whole(condition) && condition == cond_healthy);
        view.soil = code_of(record_value(record, GODOT_KEY_SOIL), GODOT_SOIL_COUNT);
        patches_[view.object_id] = view;
        places_[view.place] = view.object_id;
        // THE PICTURE POINTS OF THE PATCH (register F1958): the shoot height ase-phytomer measured stands on this
        // record, the game hours it answered for the two picture heights on the forecast record read below; until
        // that record is read they are not measured
        VivariumPictureView& picture = pictures_[view.object_id];
        picture.shoot_m = record_value(record, GODOT_KEY_SHOOT_M);
        picture.young_at_h = std::nan("");
        picture.half_at_h = std::nan("");
    }
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
