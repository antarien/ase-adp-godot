/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_part_resource_manager.cpp
 * @brief       GodotHostResourceManager patch parts - every port keyed by the patch in one snapshot
 * @description read_patch_parts: the forecast, soil, stem, autumn, cap, level and canopy ports, read onto the patch
 *              views read_patch_ports laid and into the maps beside them, under the members' own names, with the
 *              soil line and the line of the part records held back. The body stood in
 *              GodotHostResourceManager::read_snapshot in godot_host_resource_manager.cpp; the split of that source
 *              by purpose (register D3291) lays it here, every line and comment unchanged, opened by the count and
 *              status the read carried and closed by the success it went on with.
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
 *   read_snapshot()              Patch-keyed ports (ase-pl-flora)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ patches_       │ <─────── │ forecast, soil, stem, autumn       │
 *   │ caps_, lods_   │ <─────── │ cap, lod, canopy                   │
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

#include <ase/adp/godot/cap/types.hpp>          // GODOT_KEY_CAP_RADIUS
#include <ase/adp/godot/forecast/types.hpp>     // GODOT_SHORT_NONE_D, the forecast keys
#include <ase/adp/godot/godot_host_record.hpp>  // record_value
#include <ase/adp/godot/host/types.hpp>         // GODOT_LOG_SOURCE
#include <ase/adp/godot/jump/types.hpp>         // GODOT_KEY_YOUNG_AT_H, GODOT_KEY_HALF_AT_H: the picture hours
#include <ase/adp/godot/lod/types.hpp>          // GODOT_KEY_LOD_*, GODOT_KEY_CNPY_*
#include <ase/adp/godot/patch/types.hpp>        // the patch keys
#include <ase/adp/godot/port/plant/types.hpp>   // the plant port keys

#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

HostStatus read_patch_parts(const std::unique_ptr<ase::kernel::KernelEmbeddedHost>& host_,
                            const VivariumStartConfig& config_, std::vector<KernelHostRecord>& records_,
                            std::unordered_map<uint32_t, VivariumPatchView>& patches_,
                            std::unordered_map<uint32_t, uint32_t>& places_,
                            std::unordered_map<uint32_t, VivariumPictureView>& pictures_,
                            std::unordered_map<uint32_t, double>& grow_shorts_, uint64_t& soil_seen_,
                            std::unordered_map<uint32_t, double>& caps_, uint64_t& cap_generation_,
                            std::unordered_map<uint32_t, VivariumLodView>& lods_,
                            std::unordered_map<uint32_t, VivariumCnpyView>& cnpys_, uint32_t& held_parts_) {
    uint32_t written = 0u;
    HostStatus status = ase::kernel::HostStatusOk;
    // THE STAGE FORECASTS HAVE A PORT OF THEIR OWN (FLORA_HOST_PORT_FORECAST): the patch record is full
    // (HUB_CONST_HOST_VALUES_MAX), so ase-pl-flora files grow_at_h and mtur_at_h as one record per patch
    // with a forecast, its object id the patch. A patch without such a record keeps both unmeasured.
    // Beside the two hours the record carries the growing days the stand lacks to CRESCENDO while its growth time
    // ends first (register D2676); the key stands only then, so a patch without it keeps no entry and reaches it.
    //
    // A PART RECORD OF A PATCH THE PATCH PORT DOES NOT HOLD YET IS HELD BACK, NEVER A BROKEN PORT (register B1371):
    // ase-pl-flora pages every patch-keyed port on its own and the host swaps a port's set in with that port's last
    // page, so in one frame the forecast, soil, stem, autumn, cap, level or canopy port can already name a patch the
    // last close of the patch port does not carry. The patch port's next close brings it; until then the part is
    // not drawn, as a patch without such a record. Each such record is counted, and the count is noted once per
    // change after the canopy port (held_parts_), with the port and object of the last one held.
    uint32_t held = 0u;
    uint32_t held_object = 0u;
    const std::string* held_port = nullptr;
    auto hold = [&held, &held_object, &held_port](const std::string& port, uint32_t object_id) {
        ++held;
        held_object = object_id;
        held_port = &port;
    };
    grow_shorts_.clear();
    status = snapshot_all(*host_, config_.forecast_port, records_, written);
    if (status != ase::kernel::HostStatusOk) {
        patches_.clear();
        places_.clear();
        return status;
    }
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = records_[i];
        const auto found = patches_.find(record.object_id);
        if (found == patches_.end()) {
            hold(config_.forecast_port, record.object_id);
            continue;
        }
        found->second.grow_at_h = record_value(record, GODOT_KEY_GROW_AT_H);
        found->second.mtur_at_h = record_value(record, GODOT_KEY_MTUR_AT_H);
        VivariumPictureView& picture = pictures_[record.object_id];
        picture.young_at_h = record_value(record, GODOT_KEY_YOUNG_AT_H);
        picture.half_at_h = record_value(record, GODOT_KEY_HALF_AT_H);
        const double grow_short_d = record_value(record, GODOT_KEY_GROW_SHORT_D);
        if (std::isfinite(grow_short_d) && grow_short_d > GODOT_SHORT_NONE_D) {
            grow_shorts_[record.object_id] = grow_short_d;
        }
    }

    // THE SOIL WATER HAS A PORT OF ITS OWN (FLORA_HOST_PORT_SOIL, usecase:101340 - show the bed condition): the
    // patch record is full (HUB_CONST_HOST_VALUES_MAX), so ase-pl-flora files soil_mm, soil_rel, capacity_mm and
    // root_m of ase-hydrology as one record per patch whose soil row stands, its object id the patch. A patch
    // without such a record keeps all four unmeasured; a record of a patch the patch port does not hold yet is
    // held back (B1371, above the forecast port).
    status = snapshot_all(*host_, config_.soil_port, records_, written);
    if (status != ase::kernel::HostStatusOk) {
        patches_.clear();
        places_.clear();
        return status;
    }
    uint32_t soil_on_patch = 0u;
    uint32_t soil_last_object = 0u;
    double soil_last_mm = std::nan("");
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = records_[i];
        const auto found = patches_.find(record.object_id);
        if (found == patches_.end()) {
            hold(config_.soil_port, record.object_id);
            continue;
        }
        found->second.soil_mm = record_value(record, GODOT_KEY_SOIL_MM);
        found->second.soil_rel = record_value(record, GODOT_KEY_SOIL_REL);
        found->second.capacity_mm = record_value(record, GODOT_KEY_CAPACITY_MM);
        found->second.root_m = record_value(record, GODOT_KEY_ROOT_M);
        ++soil_on_patch;
        soil_last_object = record.object_id;
        soil_last_mm = found->second.soil_mm;
    }
    // THE SOIL PORT NAMES WHAT IT CARRIED, ONE LINE PER CHANGE (register B3845, AC-AVT-ADP-GODOT-0015): a bed whose
    // soil view stays unmeasured is either a port without its record or a record that never reached the view; the
    // count of records read beside the count laid on a patch, with the last one laid, tells the two apart. The
    // patch at place 0 is the bed the start world sows (the birch of AC-AVT-ADP-GODOT-0015): the line names it and
    // its soil, so a run tells whether its record never came or came after the wait of the pour.
    const auto place0 = places_.find(0u);
    const auto patch0 = place0 != places_.end() ? patches_.find(place0->second) : patches_.end();
    const uint64_t soil_seen = (static_cast<uint64_t>(written) << 32u) | soil_on_patch;
    if (soil_seen != soil_seen_) {
        std::string line = "soil port ";
        line += config_.soil_port;
        line += ": ";
        line += std::to_string(written);
        line += " records read, ";
        line += std::to_string(soil_on_patch);
        line += " laid on a patch of ";
        line += std::to_string(patches_.size());
        if (soil_on_patch > 0u) {
            line += ", last patch ";
            line += std::to_string(soil_last_object);
            line += " soil_mm ";
            line += std::to_string(soil_last_mm);
        }
        if (patch0 != patches_.end()) {
            line += ", place 0 patch ";
            line += std::to_string(patch0->second.object_id);
            line += std::isfinite(patch0->second.soil_mm) ? " soil_mm " + std::to_string(patch0->second.soil_mm)
                                                          : std::string(" without soil record");
        } else {
            line += ", no patch at place 0";
        }
        (void)host_->note(GODOT_LOG_SOURCE, line.c_str());
        soil_seen_ = soil_seen;
    }

    // THE STEM FOOT IS A BODY OF ASE-PHYSICS (FLORA_HOST_PORT_STEM, usecase:100708 land the dispersed seeds,
    // N0487): ase-pl-flora files one record per patch whose stem body stands, its object id the patch, base_y
    // the height of the foot over the level of the patch - a dug hole lowers it, a heap raises it. A patch
    // without such a record stands at its level (base_y 0, set by the view's default); a record of a patch the
    // patch port does not hold yet is held back (B1371), a record that carries no height is a broken port.
    status = snapshot_all(*host_, config_.stem_port, records_, written);
    if (status != ase::kernel::HostStatusOk) {
        patches_.clear();
        places_.clear();
        return status;
    }
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = records_[i];
        const auto found = patches_.find(record.object_id);
        if (found == patches_.end()) {
            hold(config_.stem_port, record.object_id);
            continue;
        }
        const double base_y = record_value(record, GODOT_KEY_BASE_Y);
        if (!std::isfinite(base_y)) {
            patches_.clear();
            places_.clear();
            return refuse_record(*host_, config_.stem_port, record.object_id, "stem without base_y");
        }
        found->second.base_y = base_y;
    }

    // THE AUTUMN COLOUR IS THE INDIVIDUAL'S OWN (FLORA_HOST_PORT_AUTUMN, usecase:101646 colour the leaves in autumn,
    // CAUSA_ASE_PLANT step 6): ase-pl-flora files one record per patch whose colour ase-phytomer measured, its
    // object id the patch, autumn the share of the way from the start of autumn to the own leaf fall the warmth of
    // its cell moved. A patch without such a record keeps it unmeasured; a record of a patch the patch port does not
    // hold yet is held back (B1371), a record that carries no finite share is a broken port.
    status = snapshot_all(*host_, config_.autumn_port, records_, written);
    if (status != ase::kernel::HostStatusOk) {
        patches_.clear();
        places_.clear();
        return status;
    }
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = records_[i];
        const auto found = patches_.find(record.object_id);
        if (found == patches_.end()) {
            hold(config_.autumn_port, record.object_id);
            continue;
        }
        const double autumn = record_value(record, GODOT_KEY_AUTUMN);
        if (!std::isfinite(autumn)) {
            patches_.clear();
            places_.clear();
            return refuse_record(*host_, config_.autumn_port, record.object_id, "autumn without a share");
        }
        found->second.autumn = autumn;
    }

    // THE CAP IS THE INDIVIDUAL'S OWN (FLORA_HOST_PORT_CAP, usecase:101362 scale the organ templates): ase-pl-flora
    // files one record per patch whose fruit body has a cap, its object id the patch, cap_radius the radius
    // ase-phytomer passed on for its individual (PHY_CAP_RADIUS). A patch without such a record has no fruit body to
    // draw; a record of a patch the patch port does not hold yet is held back (B1371), a record that carries no
    // finite radius is a broken port.
    // THE CAPS ARE READ INTO A MAP OF THEIR OWN AND COUNT A GENERATION ONLY WHEN THEY CHANGED (B1754, perf on VM100
    // v00.125.11.06261: fill_plant_caps held 10.25 percent of the main thread's samples, 36.2 percent of them in
    // operator new, laying every cap patch anew in every frame with the port unchanged), as the pits do (read_pits):
    // the view fills the fruit bodies on a new generation, a moved stem base or new templates, never once per frame
    std::unordered_map<uint32_t, double> caps;
    status = snapshot_all(*host_, config_.cap_port, records_, written);
    if (status != ase::kernel::HostStatusOk) {
        patches_.clear();
        places_.clear();
        caps_.clear();
        cap_generation_ += 1u;
        return status;
    }
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = records_[i];
        if (patches_.find(record.object_id) == patches_.end()) {
            hold(config_.cap_port, record.object_id);
            continue;
        }
        const double cap_radius = record_value(record, GODOT_KEY_CAP_RADIUS);
        if (!std::isfinite(cap_radius)) {
            patches_.clear();
            places_.clear();
            caps_.clear();
            cap_generation_ += 1u;
            return refuse_record(*host_, config_.cap_port, record.object_id, "cap without a radius");
        }
        caps[record.object_id] = cap_radius;
    }
    // exact equality, not a tolerance: both maps are read from the same port values, the last read and this one
    if (caps != caps_) {
        caps_ = std::move(caps);
        cap_generation_ += 1u;
    }

    // THE LEVEL IS GRADED BY ase-render-data (FLORA_HOST_PORT_LOD, usecase:101657 grade plants by picture height,
    // PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN T.10): ase-pl-flora files one record per patch whose plant body is graded,
    // its object id the patch, the level, the share handed over to the next coarser level and the codes of the view
    // card, the billboard and the canopy. A patch without such a record is not graded and draws its body; a record
    // of a patch the patch port does not hold yet is held back (B1371), a record that carries a value that is not
    // finite is a broken port. The level is
    // kept beside the patch (lods_), never in its view: the patch view header reaches over a hundred units.
    lods_.clear();
    status = snapshot_all(*host_, config_.lod_port, records_, written);
    if (status != ase::kernel::HostStatusOk) {
        patches_.clear();
        places_.clear();
        caps_.clear();
        cap_generation_ += 1u;
        return status;
    }
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = records_[i];
        if (patches_.find(record.object_id) == patches_.end()) {
            hold(config_.lod_port, record.object_id);
            continue;
        }
        const double level = record_value(record, GODOT_KEY_LOD_LEVEL);
        const double fade = record_value(record, GODOT_KEY_LOD_FADE);
        const double view = record_value(record, GODOT_KEY_LOD_VIEW);
        const double tile = record_value(record, GODOT_KEY_LOD_TILE);
        const double cnpy = record_value(record, GODOT_KEY_LOD_CNPY);
        if (!std::isfinite(level) || !std::isfinite(fade) || !std::isfinite(view) || !std::isfinite(tile) ||
            !std::isfinite(cnpy)) {
            patches_.clear();
            places_.clear();
            caps_.clear();
            cap_generation_ += 1u;
            lods_.clear();
            return refuse_record(*host_, config_.lod_port, record.object_id, "level without its five values");
        }
        VivariumLodView lod;
        lod.level = level;
        lod.fade = fade;
        lod.view = view;
        lod.tile = tile;
        lod.cnpy = cnpy;
        lods_[record.object_id] = lod;
    }

    // THE CANOPY OF THE WHOLE COMES FROM THE RASTERS (FLORA_HOST_PORT_CNPY, LOD 5, usecase:100387 view the plant,
    // PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN T.10): ase-pl-flora files one record per patch whose raster cell reports a
    // canopy, its object id the patch, the leaf area (GIS_CANOPY_LAI), the crown height (GIS_CANOPY_HEIGHT) and the
    // extinction coefficient (PLT_CONST_CNPY_LIGHT_EXT). A patch without such a record draws no canopy dome; a record
    // of a patch the patch port does not hold yet is held back (B1371), a record that carries a value that is not
    // finite is a broken port. Kept beside
    // the patch (cnpys_) like the level, for the same reach of the patch view header.
    cnpys_.clear();
    status = snapshot_all(*host_, config_.cnpy_port, records_, written);
    if (status != ase::kernel::HostStatusOk) {
        patches_.clear();
        places_.clear();
        caps_.clear();
        cap_generation_ += 1u;
        lods_.clear();
        return status;
    }
    for (uint32_t i = 0u; i < written; ++i) {
        const KernelHostRecord& record = records_[i];
        if (patches_.find(record.object_id) == patches_.end()) {
            hold(config_.cnpy_port, record.object_id);
            continue;
        }
        const double lai = record_value(record, GODOT_KEY_CNPY_LAI);
        const double height = record_value(record, GODOT_KEY_CNPY_HEIGHT);
        const double ext = record_value(record, GODOT_KEY_CNPY_EXT);
        if (!std::isfinite(lai) || !std::isfinite(height) || !std::isfinite(ext)) {
            patches_.clear();
            places_.clear();
            caps_.clear();
            cap_generation_ += 1u;
            lods_.clear();
            cnpys_.clear();
            return refuse_record(*host_, config_.cnpy_port, record.object_id, "canopy without its three values");
        }
        VivariumCnpyView cnpy;
        cnpy.lai = lai;
        cnpy.height = height;
        cnpy.ext = ext;
        cnpys_[record.object_id] = cnpy;
    }

    // The held part records, one line per change of their count: a skew that lasts shows as a standing count
    if (held != held_parts_) {
        std::string line = "parts held back ";
        line += std::to_string(held);
        line += " (was ";
        line += std::to_string(held_parts_);
        line += "): their patch is not in the last close of port ";
        line += config_.patch_port;
        if (held_port != nullptr) {
            line += ", last at port ";
            line += *held_port;
            line += " object ";
            line += std::to_string(held_object);
        }
        (void)host_->note(GODOT_LOG_SOURCE, line.c_str());
        held_parts_ = held;
    }
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
