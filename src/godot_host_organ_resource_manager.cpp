/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_organ_resource_manager.cpp
 * @brief       GodotHostResourceManager organ reads - the organ, bark, lineage, sway, leaf and knot ports
 * @description GodotHostResourceManager::read_organs reads the organ ports of every class with the bark tiling,
 *              the lineage, the sway, the bend, the colour offset and the atlas cell of the leaves and the instances
 *              of every drawn class, once per run of the organ schedule and the frame after;
 *              GodotHostResourceManager::read_knots reads the tip knots, the foot knots and the cut faces of the
 *              bark tubes page by page into the knot store. Both members stood in godot_host_resource_manager.cpp;
 *              the split of that source by purpose (register D3291) lays them here, signatures and bodies
 *              unchanged.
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
 *   read_snapshot()              Organ ports (ase-pl-flora)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ organs_        │ <─────── │ organ, tile, lineage, sway, leaf   │
 *   │ knots_         │ <─────── │ knot, foot, scar                   │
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

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_organ_records.hpp>             // organ_view_of, knot_view_of and the other record readers
#include <ase/adp/godot/port/organ/class/types.hpp>          // GODOT_ORGAN_COUNT, GODOT_ORGAN_SEGMENT, GODOT_DRAWN_COUNT
#include <ase/adp/godot/port/organ/read/types.hpp>           // GODOT_ORGAN_SCHEDULE, GODOT_ORGAN_READS_PER_RUN
#include <ase/adp/godot/tube/godot_knot_resource_manager.hpp>  // GodotKnotResourceManager, the knot views
#include <ase/adp/godot/tube/types.hpp>                      // GODOT_KNOT_SCHEDULE

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;

HostStatus GodotHostResourceManager::read_organs() {
    // THE ORGANS CHANGE ONLY IN ONE SCHEDULE. ase-phytomer and ase-radix write their organ rows in
    // GODOT_ORGAN_SCHEDULE; the plugin's sync system reads them in the Reception and the plugin lays them
    // on the ports in the Production of the frame after. So a new run owes two reads - this frame and the
    // next - and a frame without one reuses the views instead of reading thousands of records again.
    uint64_t runs = 0u;
    const HostStatus counted = host_->schedule_runs(GODOT_ORGAN_SCHEDULE, &runs);
    if (counted != ase::kernel::HostStatusOk) {
        return counted;
    }
    if (runs != organ_runs_ || organ_generation_ == 0u) {
        organ_runs_ = runs;
        organ_reads_due_ = GODOT_ORGAN_READS_PER_RUN;
    }
    if (organ_reads_due_ == 0u) {
        return ase::kernel::HostStatusOk;
    }
    organ_reads_due_ -= 1u;
    for (uint32_t c = 0u; c < GODOT_ORGAN_COUNT; ++c) {
        uint32_t written = 0u;
        const HostStatus status = snapshot_all(*host_, config_.organ_ports[c], organ_records_, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        organs_[c].clear();
        organs_[c].reserve(written);
        for (uint32_t i = 0u; i < written; ++i) {
            VivariumOrganView view;
            if (!organ_view_of(organ_records_[i], view)) {
                organs_[c].clear();
                return refuse_record(*host_, config_.organ_ports[c], organ_records_[i].object_id,
                                     "organ values incomplete or out of range");
            }
            // the segment port carries the bark of every internode as its twelfth value
            if (c == GODOT_ORGAN_SEGMENT && !segment_bark_of(organ_records_[i], view)) {
                organs_[c].clear();
                return refuse_record(*host_, config_.organ_ports[c], organ_records_[i].object_id,
                                     "bark of the internode missing or out of range");
            }
            // the leaf port carries the card of every leaf as its twelfth value (TREEGEN T.6)
            if (c == GODOT_ORGAN_LEAF && !leaf_template_of(organ_records_[i], view)) {
                organs_[c].clear();
                return refuse_record(*host_, config_.organ_ports[c], organ_records_[i].object_id,
                                     "card of the leaf missing or no leaf template");
            }
            organs_[c].push_back(view);
        }
    }
    // The bark tiling of the internodes, from the same Production run: one record per internode with
    // lenticels, its object id the internode; an internode without one keeps GODOT_TILE_NONE.
    {
        uint32_t written = 0u;
        const HostStatus status = snapshot_all(*host_, config_.tile_port, organ_records_, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        std::vector<VivariumOrganView>& segments = organs_[GODOT_ORGAN_SEGMENT];
        std::unordered_map<uint32_t, std::size_t> segment_at;
        segment_at.reserve(segments.size());
        for (std::size_t s = 0u; s < segments.size(); ++s) {
            segment_at.emplace(segments[s].object_id, s);
        }
        for (uint32_t i = 0u; i < written; ++i) {
            const auto found = segment_at.find(organ_records_[i].object_id);
            if (found == segment_at.end()) {
                continue;  // the internode left the segment port in the same run; its tiling has nothing to scale
            }
            if (!segment_tile_of(organ_records_[i], segments[found->second])) {
                return refuse_record(*host_, config_.tile_port, organ_records_[i].object_id,
                                     "bark tiling missing or out of range");
            }
        }
    }
    // The lineage of every shown organ, from the same Production run (PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN T.9, the round
    // trip S0, S1, S0): one record per internode, leaf, catkin and fruit stand, its object id the organ; an organ
    // without one keeps GODOT_LINEAGE_NONE. The object id is the entity and changes with a new resolution, the lineage
    // does not, so the host test of the round trip compares the organs by it.
    {
        uint32_t written = 0u;
        const HostStatus status = snapshot_all(*host_, config_.lineage_port, organ_records_, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        std::unordered_map<uint32_t, VivariumOrganView*> organ_at;
        for (uint32_t c = 0u; c < GODOT_DRAWN_COUNT; ++c) {
            for (VivariumOrganView& organ : organs_[c]) {
                organ_at.emplace(organ.object_id, &organ);
            }
        }
        for (uint32_t i = 0u; i < written; ++i) {
            const auto found = organ_at.find(organ_records_[i].object_id);
            if (found == organ_at.end()) {
                continue;  // the organ left its port in the same run; its lineage names nothing shown
            }
            if (!organ_lineage_of(organ_records_[i], *found->second)) {
                return refuse_record(*host_, config_.lineage_port, organ_records_[i].object_id,
                                     "lineage missing or no whole number in range");
            }
        }
    }
    // The sway of every organ on a branch, from the same Production run: one record per organ, its object id the
    // organ; an organ without one keeps GODOT_SWAY_NONE and stands still.
    {
        uint32_t written = 0u;
        const HostStatus status = snapshot_all(*host_, config_.sway_port, organ_records_, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        std::unordered_map<uint32_t, VivariumOrganView*> organ_at;
        for (uint32_t c = 0u; c < GODOT_DRAWN_COUNT; ++c) {
            for (VivariumOrganView& organ : organs_[c]) {
                organ_at.emplace(organ.object_id, &organ);
            }
        }
        for (uint32_t i = 0u; i < written; ++i) {
            const auto found = organ_at.find(organ_records_[i].object_id);
            if (found == organ_at.end()) {
                continue;  // the organ left its port in the same run; its sway has nothing to swing
            }
            if (!organ_sway_of(organ_records_[i], *found->second)) {
                return refuse_record(*host_, config_.sway_port, organ_records_[i].object_id,
                                     "sway missing or out of range");
            }
        }
    }
    // The bend of every leaf card, from the same Production run (PLAN_ASE_VIVARIUM_TREEGEN T.6): one record per bent
    // leaf, its object id the leaf; a leaf without one keeps GODOT_BEND_NONE and is drawn flat.
    {
        uint32_t written = 0u;
        const HostStatus status = snapshot_all(*host_, config_.bend_port, organ_records_, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        std::vector<VivariumOrganView>& leaves = organs_[GODOT_ORGAN_LEAF];
        std::unordered_map<uint32_t, std::size_t> leaf_at;
        leaf_at.reserve(leaves.size());
        for (std::size_t l = 0u; l < leaves.size(); ++l) {
            leaf_at.emplace(leaves[l].object_id, l);
        }
        for (uint32_t i = 0u; i < written; ++i) {
            const auto found = leaf_at.find(organ_records_[i].object_id);
            if (found == leaf_at.end()) {
                continue;  // the leaf left the leaf port in the same run; its bend has no card to lift
            }
            if (!leaf_bend_of(organ_records_[i], leaves[found->second])) {
                return refuse_record(*host_, config_.bend_port, organ_records_[i].object_id,
                                     "leaf bend missing or not finite");
            }
        }
    }
    // The colour offset of every leaf card, from the same Production run (PLAN_ASE_VIVARIUM_TREEGEN T.6, Farbe,
    // Variante, Herbst): one record per leaf with an offset, its object id the leaf; a leaf without one keeps
    // GODOT_TINT_NONE and the colour of its species.
    {
        uint32_t written = 0u;
        const HostStatus status = snapshot_all(*host_, config_.tint_port, organ_records_, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        std::vector<VivariumOrganView>& leaves = organs_[GODOT_ORGAN_LEAF];
        std::unordered_map<uint32_t, std::size_t> leaf_at;
        leaf_at.reserve(leaves.size());
        for (std::size_t l = 0u; l < leaves.size(); ++l) {
            leaf_at.emplace(leaves[l].object_id, l);
        }
        for (uint32_t i = 0u; i < written; ++i) {
            const auto found = leaf_at.find(organ_records_[i].object_id);
            if (found == leaf_at.end()) {
                continue;  // the leaf left the leaf port in the same run; its offset has no card to colour
            }
            if (!leaf_tint_of(organ_records_[i], leaves[found->second])) {
                return refuse_record(*host_, config_.tint_port, organ_records_[i].object_id,
                                     "leaf colour offset missing or not finite");
            }
        }
    }
    // The atlas cell of every leaf card, from the same Production run (PLAN_ASE_VIVARIUM_TREEGEN T.6, Farbe,
    // Variante, Herbst): one record per leaf with a cell, its object id the leaf; a leaf without one keeps
    // GODOT_ATLS_CELL_NONE of GODOT_ATLS_CELLS_NONE and shows the whole texture of its species.
    {
        uint32_t written = 0u;
        const HostStatus status = snapshot_all(*host_, config_.atlas_port, organ_records_, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        std::vector<VivariumOrganView>& leaves = organs_[GODOT_ORGAN_LEAF];
        std::unordered_map<uint32_t, std::size_t> leaf_at;
        leaf_at.reserve(leaves.size());
        for (std::size_t l = 0u; l < leaves.size(); ++l) {
            leaf_at.emplace(leaves[l].object_id, l);
        }
        for (uint32_t i = 0u; i < written; ++i) {
            const auto found = leaf_at.find(organ_records_[i].object_id);
            if (found == leaf_at.end()) {
                continue;  // the leaf left the leaf port in the same run; its cell has no card to show
            }
            if (!leaf_atlas_of(organ_records_[i], leaves[found->second])) {
                return refuse_record(*host_, config_.atlas_port, organ_records_[i].object_id,
                                     "leaf atlas cell missing or not finite");
            }
        }
    }
    // The instances of every drawn class, from the same Production run as the organs they belong to.
    for (uint32_t c = 0u; c < GODOT_DRAWN_COUNT; ++c) {
        uint32_t written = 0u;
        const HostStatus status = snapshot_all(*host_, config_.instance_ports[c], organ_records_, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        instances_[c].clear();
        instances_[c].reserve(written);
        for (uint32_t i = 0u; i < written; ++i) {
            VivariumInstanceView view;
            if (!instance_view_of(organ_records_[i], view)) {
                instances_[c].clear();
                return refuse_record(*host_, config_.instance_ports[c], organ_records_[i].object_id,
                                     "instance values incomplete or out of range");
            }
            instances_[c].push_back(view);
        }
    }
    organ_generation_ += 1u;
    return ase::kernel::HostStatusOk;
}

HostStatus GodotHostResourceManager::read_knots() {
    // THE KNOTS COME PAGE BY PAGE (N0543, PLAN_ASE_VIVARIUM_TREEGEN T.6: knot rows instead of vertex rows). ase-render-data carries the knots of a body that ticked
    // in GODOT_ORGAN_SCHEDULE; ase-pl-flora files the tip knots, the foot knots and the cut faces at
    // GODOT_KNOT_ROWS_PER_PASS rows per GODOT_KNOT_SCHEDULE pass, all three ports in the same pass. Whether a read is
    // owed and when the owed reads end is the knot store's account (GodotKnotResourceManager::due, store_read); this
    // reader takes the three snapshots and refuses a set with a record it cannot read whole. The organ buffer is
    // reused: the three reads run one after the other in the same snapshot, after the organs.
    uint64_t runs = 0u;
    const HostStatus counted = host_->schedule_runs(GODOT_ORGAN_SCHEDULE, &runs);
    if (counted != ase::kernel::HostStatusOk) {
        return counted;
    }
    uint64_t passes = 0u;
    const HostStatus passed = host_->schedule_runs(GODOT_KNOT_SCHEDULE, &passes);
    if (passed != ase::kernel::HostStatusOk) {
        return passed;
    }
    if (!knots_->due(runs, passes)) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    HostStatus status = snapshot_all(*host_, config_.knot_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    std::vector<VivariumKnotView> knots;
    knots.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumKnotView view;
        if (!knot_view_of(organ_records_[i], view)) {
            knots_->drop_refused();
            return refuse_record(*host_, config_.knot_port, organ_records_[i].object_id,
                                 "tip knot incomplete or out of range");
        }
        knots.push_back(view);
    }
    status = snapshot_all(*host_, config_.foot_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    std::vector<VivariumFootView> feet;
    feet.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumFootView view;
        if (!foot_view_of(organ_records_[i], view)) {
            knots_->drop_refused();
            return refuse_record(*host_, config_.foot_port, organ_records_[i].object_id,
                                 "foot knot incomplete or out of range");
        }
        feet.push_back(view);
    }
    status = snapshot_all(*host_, config_.scar_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    std::vector<VivariumScarView> scars;
    scars.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumScarView view;
        if (!scar_view_of(organ_records_[i], view)) {
            knots_->drop_refused();
            return refuse_record(*host_, config_.scar_port, organ_records_[i].object_id,
                                 "cut face incomplete or out of range");
        }
        scars.push_back(view);
    }
    knots_->store_read(std::move(knots), std::move(feet), std::move(scars), passes, organs_[GODOT_ORGAN_SEGMENT]);
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
