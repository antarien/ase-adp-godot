/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_camp_resource_manager.cpp
 * @brief       GodotHostResourceManager camp reads - the part bodies and the keepers of the camp fire
 * @description GodotHostResourceManager::read_camp_bodies reads one record per camp part body ase-pl-ingle lays in
 *              Production; GodotHostResourceManager::read_camp_refuels reads one record per keeper who lays wood on
 *              the fire. lay_camp, file_hull and file_part file the camp place, the corners of a make's hull and
 *              each part as a rigid body, and camp_offered says whether all three camp ports stand. The members and
 *              the id check camp_id stood in godot_host_resource_manager.cpp; the split of that source by purpose
 *              (register D3291, P2115) lays them here, signatures and bodies unchanged.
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
 *   read_snapshot()              Camp ports (ase-pl-ingle)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ camp_bodies_   │ <─────── │ ingle body records                 │
 *   │ camp_refuels_  │ <─────── │ ingle refuel records               │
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

#include "godot_host_camp_resource_manager.hpp"
#include "godot_host_check_resource_manager.hpp"  // put_value: one value of a request
#include "godot_host_read_resource_manager.hpp"

#include <ase/adp/godot/godot_host_camp_view.hpp>              // VivariumCampBodyView, VivariumCampRefuelView
#include <ase/adp/godot/godot_host_record.hpp>                 // record_value
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_host_start_ops.hpp>               // VivariumStartOps: the operation names behind config_.ops
#include <ase/adp/godot/port/record/types.hpp>                 // GODOT_KEY_X, GODOT_KEY_Y, GODOT_KEY_Z

#include <cmath>
#include <cstdint>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostInput;
using ase::kernel::KernelHostRecord;

namespace {

/**
 * True when `value` is a whole number from 0 to kCampIdMax, the form of an entity or name id on a camp port. The
 * range comes first: only then does the round trip through uint32_t decide, and it holds every id exactly, where
 * ase::math::floor works in float and loses the ids above 2^24.
 */
bool camp_id(double value) {
    return value >= 0.0 && value <= kCampIdMax && static_cast<double>(static_cast<uint32_t>(value)) == value;
}

}  // namespace

HostStatus GodotHostResourceManager::read_camp_bodies() {
    // THE CAMP BODIES ARE READ EVERY SNAPSHOT (T.3): ase-physics drops, tips and rests every part in its kinetic
    // steps, and ase-pl-ingle lays one record per part body in Production (IngleHostBodyExptSystem). A host
    // without the plugin offers no body port: no part drawn, nothing broken. A body whose place, turn, patch or
    // make is missing or not a whole id is refused: the plugin lays all of them for every body it files.
    camp_bodies_.clear();
    if (!camp_body_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.camp_body_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    camp_bodies_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumCampBodyView view;
        view.object_id = record.object_id;
        const double patch = record_value(record, kCampKeyPatch);
        const double make = record_value(record, kCampKeyMake);
        view.x = record_value(record, GODOT_KEY_X);
        view.y = record_value(record, GODOT_KEY_Y);
        view.z = record_value(record, GODOT_KEY_Z);
        view.tx = record_value(record, kCampKeyTurnX);
        view.ty = record_value(record, kCampKeyTurnY);
        view.tz = record_value(record, kCampKeyTurnZ);
        // the ground under the body: NaN while ase-physics has not measured the planes under its corners, so the
        // place stays valid without it and only the stand line names it as not measured
        view.low = record_value(record, kCampKeyLow);
        const bool finite = std::isfinite(view.x) && std::isfinite(view.y) && std::isfinite(view.z) &&
                            std::isfinite(view.tx) && std::isfinite(view.ty) && std::isfinite(view.tz);
        if (!camp_id(patch) || !camp_id(make) || !finite) {
            camp_bodies_.clear();
            return refuse_record(*host_, config_.camp_body_port, record.object_id,
                                 "camp body incomplete or out of range");
        }
        view.patch = static_cast<uint32_t>(patch);
        view.make = static_cast<uint32_t>(make);
        camp_bodies_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_camp_refuels() {
    // THE KEEPERS ARE READ EVERY SNAPSHOT (T.7): ase-bdi sets a keeper's action to laying wood, and ase-pl-ingle
    // lays one record per such keeper in Production (IngleHostFuelExptSystem): the body he tends and, while
    // ase-fire names one, its fire cell. A record without a whole body id is refused; a missing cell stays apart.
    camp_refuels_.clear();
    if (!camp_refuel_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.camp_refuel_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    camp_refuels_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = organ_records_[i];
        VivariumCampRefuelView view;
        view.keeper = record.object_id;
        const double body = record_value(record, kCampKeyBody);
        const double cell = record_value(record, kCampKeyCell);
        if (!camp_id(body)) {
            camp_refuels_.clear();
            return refuse_record(*host_, config_.camp_refuel_port, record.object_id, "refuel without a body");
        }
        view.body = static_cast<uint32_t>(body);
        if (!std::isnan(cell)) {
            if (!camp_id(cell)) {
                camp_refuels_.clear();
                return refuse_record(*host_, config_.camp_refuel_port, record.object_id, "refuel cell out of range");
            }
            view.celled = true;
            view.cell = static_cast<uint32_t>(cell);
        }
        camp_refuels_.push_back(view);
    }
    return ase::kernel::HostStatusOk;
}

/**
 * Lays the camp place `place` (the index of the entry camp) at `east`, `north` world metres on ingle.camp.v1
 * (T.0, T.3); IngleHostCampSystem lays one camp entity per request. HostStatusNotFound without the camp ports.
 */
HostStatus GodotHostResourceManager::lay_camp(uint32_t place, double east, double north) {
    // The camp place (T.0): measured on the height cells of ase-terrain and laid in the start file; the plugin lays
    // one camp entity per request, and whether the place is inside the world is its own check.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!camp_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = place;
    (void)put_value(input, kCampKeyEast, east);
    (void)put_value(input, kCampKeyNorth, north);
    return submit_request(config_.camp_place_port.c_str(), config_.ops->op_lay.c_str(), &input);
}

/**
 * Files one corner `corner` of the convex hull of the make `make` on ingle.hull.v1 (T.1): metres east, up and
 * north of its centre of mass, as the node extras of its export carry them. Once per corner of every make.
 */
HostStatus GodotHostResourceManager::file_hull(uint32_t corner, uint32_t make, double hx, double hy, double hz) {
    // One corner of the convex hull of a make (T.1): the export carries it in the node extras of the recipe
    // variant, the plugin lays it as a corner row and ase-physics builds the collision form from all of them.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!camp_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = corner;
    (void)put_value(input, kCampKeyMake, static_cast<double>(make));
    (void)put_value(input, kCampKeyHullX, hx);
    (void)put_value(input, kCampKeyHullY, hy);
    (void)put_value(input, kCampKeyHullZ, hz);
    return submit_request(config_.camp_hull_port.c_str(), config_.ops->op_lay.c_str(), &input);
}

/**
 * Lays one part of the camp as a rigid body on ingle.part.v1 (T.3): in the frame of the patch `patch`,
 * `east`, `north` of its stem foot, its centre of mass at `drop` above it, in the turn `turn_x`, `turn_y`,
 * `turn_z` (rotation vector, radians) the pyramid of the camp lays it in, with fall speed, mass, make and the
 * roughness `rough` of its export; `fuel` gives it a fire cell of ase-fire. The plugin files it to
 * ase-physics, which lets it settle on the ground and on the parts laid before it.
 */
HostStatus GodotHostResourceManager::file_part(uint32_t patch, double east, double north, double drop, double fall,
                                               double mass, uint32_t make, double rough, double turn_x,
                                               double turn_y, double turn_z, bool fuel) {
    // One part of the camp as a rigid body (T.3): the plugin files HUB_PHYS_REG_BODY_ADD_CAMP and ase-physics lays
    // it in its turn a few millimetres above its ground, where it settles; fuel travels only on a part that burns,
    // its presence is the mark. Eleven values, inside the twelve a record holds.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!camp_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = patch;
    (void)put_value(input, kCampKeyEast, east);
    (void)put_value(input, kCampKeyNorth, north);
    (void)put_value(input, kCampKeyDrop, drop);
    (void)put_value(input, kCampKeyFall, fall);
    (void)put_value(input, kCampKeyMass, mass);
    (void)put_value(input, kCampKeyMake, static_cast<double>(make));
    (void)put_value(input, kCampKeyRough, rough);
    (void)put_value(input, kCampKeyTurnX, turn_x);
    (void)put_value(input, kCampKeyTurnY, turn_y);
    (void)put_value(input, kCampKeyTurnZ, turn_z);
    if (fuel) {
        (void)put_value(input, kCampKeyFuel, kCampFuelMark);
    }
    return submit_request(config_.camp_part_port.c_str(), config_.ops->op_lay.c_str(), &input);
}

/** true when the running host offers the camp place, hull and part ports of the start configuration. */
bool GodotHostResourceManager::camp_offered() const {
    return has_host() &&!config_.camp_place_port.empty() && !config_.camp_hull_port.empty() &&
           !config_.camp_part_port.empty() && port_offered(config_.camp_place_port.c_str()) &&
           port_offered(config_.camp_hull_port.c_str()) && port_offered(config_.camp_part_port.c_str());
}

}  // namespace ase::adp::godot
