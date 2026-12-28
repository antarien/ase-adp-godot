/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_sky_resource_manager.cpp
 * @brief       GodotHostResourceManager sky read - the sky port every snapshot, the stars port when it changed
 * @description GodotHostResourceManager::read_sky reads the four records of ase-pl-sky with every moon, comet,
 *              planet, companion, half, belt and shower each snapshot; read_stars reads the visible star set only
 *              when the turn record names a set computed at other marks. With them stand the record lookup of the
 *              sky port and the star set view they read. The members and helpers stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291, P2115) lays
 *              them here, signature and body unchanged.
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
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   read_snapshot()              Sky ports (ase-pl-sky)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ sky_           │ <─────── │ sun, ambient, moon, comet records  │
 *   │ sky_.star      │ <─────── │ star records, turn record          │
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

#include "godot_host_read_resource_manager.hpp"
#include "godot_host_sky_resource_manager.hpp"

#include <ase/adp/godot/godot_host_record.hpp>                 // record_value
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_host_sky_view.hpp>               // VivariumSkyView, VivariumStarView
#include <ase/adp/godot/port/record/types.hpp>                 // GODOT_KEY_X, GODOT_KEY_Y, GODOT_KEY_Z
#include <ase/adp/godot/types.hpp>                             // GODOT_SKY_RECORD_*, GODOT_SKY_*_MAX, GODOT_KEY_POINT
#include <ase/math/math.hpp>                                   // sqrt

#include <cmath>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

/** The record of one object id among the first `written` records of a snapshot; nullptr when absent. */
const KernelHostRecord* sky_record(const std::vector<KernelHostRecord>& records, uint32_t written, uint32_t id) {
    for (uint32_t i = 0u; i < written && i < records.size(); ++i) {
        if (records[i].object_id == id) {
            return &records[i];
        }
    }
    return nullptr;
}

/**
 * The visible star set out of the records of the stars port (usecase:5606 - observe the sky): every record
 * must be a whole star record, at most GODOT_SKY_STARS_MAX of them; its place is normalised to a unit
 * direction on the celestial sphere. Moved here from sky_view_of, where the stars rode on the scene port
 * and were read with every snapshot. On any broken record out is left empty and the answer is false.
 */
bool stars_view_of(const std::vector<KernelHostRecord>& records, uint32_t written, std::vector<VivariumStarView>& out) {
    out.clear();
    for (uint32_t i = 0u; i < written && i < records.size(); ++i) {
        const KernelHostRecord& star = records[i];
        if (star.object_id != GODOT_SKY_RECORD_STAR || out.size() >= GODOT_SKY_STARS_MAX) {
            out.clear();
            return false;
        }
        const double star_values[] = {record_value(star, GODOT_KEY_X), record_value(star, GODOT_KEY_Y),
                                      record_value(star, GODOT_KEY_Z), record_value(star, GODOT_KEY_R),
                                      record_value(star, GODOT_KEY_G), record_value(star, GODOT_KEY_B),
                                      record_value(star, GODOT_KEY_POINT)};
        for (const double value : star_values) {
            if (!std::isfinite(value)) {
                out.clear();
                return false;
            }
        }
        const float square = static_cast<float>(star_values[0] * star_values[0] + star_values[1] * star_values[1] +
                                                star_values[2] * star_values[2]);
        const double length = static_cast<double>(ase::math::sqrt(square));
        if (!(length > 0.0)) {
            out.clear();
            return false;
        }
        VivariumStarView slot;
        slot.x = star_values[0] / length;
        slot.y = star_values[1] / length;
        slot.z = star_values[2] / length;
        slot.r = star_values[3];
        slot.g = star_values[4];
        slot.b = star_values[5];
        slot.point = star_values[6];
        out.push_back(slot);
    }
    return true;
}

HostStatus GodotHostResourceManager::read_sky() {
    // THE SKY IS READ EVERY SNAPSHOT. ase-pl-sky lays its four records and one per visible moon, comet,
    // planet, companion star, moon half, belt and shower in every Production run (SkyHostScneExptSystem), a
    // handful of numbers - no schedule count saves anything here. Until the plugin's light pipeline has run
    // once the port publishes an empty set: the sky is not known yet, and nothing is broken. A set below the
    // four records of one sky, or above them plus every kind at its own maximum, is.
    //
    // THE UPPER BOUND IS THE SUM OF EVERY KIND THE VIEW READS. sky_view_of takes moons, comets, planets,
    // companions, halves, belts and showers, each refused above its own maximum; a bound of the four records
    // plus the moons alone threw away a whole sky the moment two moons and one comet stood above the
    // horizon, and the scene lost its light without any kind being over its own limit.
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.sky_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    if (written == 0u) {
        sky_ = VivariumSkyView{};
        return ase::kernel::HostStatusOk;
    }
    // THE STARS STAND ON THEIR OWN PORT. The turn record (GODOT_SKY_RECORD_TURN) is the one star record
    // left on this port; the eclipse and the prediction records count in as every other kind.
    const uint32_t sky_records_max = GODOT_SKY_RECORD_COUNT + GODOT_SKY_MOONS_MAX + GODOT_SKY_COMETS_MAX +
                                     GODOT_SKY_PLANETS_MAX + GODOT_SKY_COMPANIONS_MAX +
                                     GODOT_SKY_FRAGMENTS_MAX + GODOT_SKY_BELTS_MAX + GODOT_SKY_SHOWERS_MAX +
                                     GODOT_SKY_ECLIPSES_MAX + GODOT_SKY_ECLIPSE_NEXTS_MAX + GODOT_SKY_TURNS_MAX +
                                     GODOT_SKY_WINDS_MAX;
    if (written < GODOT_SKY_RECORD_COUNT || written > sky_records_max) {
        sky_ = VivariumSkyView{};
        // THE REFUSAL NAMES EVERY KIND IT COUNTED (B2557): the VM100 run of 2026-12-07 10:03:10 refused 20 records
        // against 18 and the host shut down after it; no exporter of ase-pl-sky logs its count, so the line
        // carries the object id of each record in the order the port gave them, and the kind over its maximum
        // stands in it.
        std::string count = "record count " + std::to_string(written) + " outside " +
                            std::to_string(GODOT_SKY_RECORD_COUNT) + " to " + std::to_string(sky_records_max) +
                            ", object ids";
        for (uint32_t index = 0u; index < written && index < organ_records_.size(); ++index) {
            count += " " + std::to_string(organ_records_[index].object_id);
        }
        return refuse_record(*host_, config_.sky_port, organ_records_[0].object_id, count.c_str());
    }
    VivariumSkyView sky;
    if (!sky_view_of(organ_records_, written, sky)) {
        sky_ = VivariumSkyView{};
        // THE REFUSAL NAMES THE RECORDS IT READ (B2557): the adapter run of 2026-12-07 23:15:52 refused a set inside
        // the count bound after the scene exporter files only in a closed pass; the object ids in port order show
        // whether a record stands twice, misses or a kind is over its maximum.
        std::string view = "a sky record incomplete, out of range or above its kind's maximum, " +
                           std::to_string(written) + " records, object ids";
        for (uint32_t index = 0u; index < written && index < organ_records_.size(); ++index) {
            view += " " + std::to_string(organ_records_[index].object_id);
        }
        return refuse_record(*host_, config_.sky_port, organ_records_[0].object_id, view.c_str());
    }
    // the held star set and the marks it was read at ride over to the new view; read_stars replaces them
    // only when the turn record names a set computed at other marks
    sky.star = std::move(sky_.star);
    sky.star_sidereal = sky_.star_sidereal;
    sky.star_zenith = sky_.star_zenith;
    sky.star_moon = sky_.star_moon;
    sky.star_generation = sky_.star_generation;
    // a set without the wind record keeps the last drift: ase-pl-sky files it only once wind arrived, and the
    // haze and the clouds hold their course until the next one (D2293)
    if (!sky.wind_known && sky_.wind_known) {
        sky.wind_known = true;
        sky.drift_x = sky_.drift_x;
        sky.drift_z = sky_.drift_z;
        sky.wind = sky_.wind;
    }
    sky_ = std::move(sky);
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_stars() {
    // THE STAR SET IS READ WHEN IT CHANGED, NEVER EVERY SNAPSHOT. ase-pl-sky computes its visible set anew
    // after a sidereal step or a change of the brightness (SkyCelStarVisSystem) and files it on the stars
    // port then (SkyHostStarExptSystem); the kernel keeps the last set between those closes. The marks the
    // set was computed at ride on the turn record of the scene port, so a frame whose marks equal those of
    // the held set reads nothing - thousands of records would otherwise be copied out of the kernel each
    // frame for a set that has not moved. The motion of the sky is the turn, applied by the view.
    if (!sky_.turn_known) {
        return ase::kernel::HostStatusOk;
    }
    const bool same_marks = sky_.star_sidereal == sky_.set_sidereal && sky_.star_zenith == sky_.set_zenith &&
                            sky_.star_moon == sky_.set_moon;
    if (same_marks && sky_.star_generation != 0u) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    const HostStatus status = snapshot_all(*host_, config_.stars_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    if (written > GODOT_SKY_STARS_MAX) {
        sky_.star.clear();
        const std::string count = "record count " + std::to_string(written) + " above " +
                                  std::to_string(GODOT_SKY_STARS_MAX);
        return refuse_record(*host_, config_.stars_port, organ_records_[0].object_id, count.c_str());
    }
    std::vector<VivariumStarView> stars;
    if (!stars_view_of(organ_records_, written, stars)) {
        sky_.star.clear();
        return refuse_record(*host_, config_.stars_port, organ_records_[0].object_id,
                             "a star record incomplete, not finite or of another kind");
    }
    sky_.star = std::move(stars);
    sky_.star_sidereal = sky_.set_sidereal;
    sky_.star_zenith = sky_.set_zenith;
    sky_.star_moon = sky_.set_moon;
    star_generation_ += 1u;
    sky_.star_generation = star_generation_;
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
