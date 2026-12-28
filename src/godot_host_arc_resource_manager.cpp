/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_arc_resource_manager.cpp
 * @brief       GodotHostResourceManager arc read - the event code, arc and almanac ports
 * @description GodotHostResourceManager::read_arc reads the codes of flora.event_code.v1 once, the arc of
 *              flora.arc.v1 every snapshot and the occurrences of flora.almanac.v1 whenever the arc names another
 *              set; merge_arc_codes and read_occurrence turn the records into their views. They stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291) lays them
 *              here, signatures and bodies unchanged.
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
 *   read_snapshot()              Arc ports (ase-pl-flora)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ event_codes_   │ <─────── │ event code records                 │
 *   │ arc_, almanac_ │ <─────── │ arc record, almanac occurrences    │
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

#include "godot_host_arc_resource_manager.hpp"
#include "godot_host_read_resource_manager.hpp"

#include <ase/adp/godot/arc/types.hpp>                         // GODOT_KEY_ARC_*, GODOT_KEY_OCC_*, GODOT_EVENT_CODE_KEYS
#include <ase/adp/godot/godot_host_arc_view.hpp>               // VivariumArcView, VivariumOccurrenceView, VivariumEventCodeView
#include <ase/adp/godot/godot_host_record.hpp>                 // record_value, whole
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/port/clock/types.hpp>                  // GODOT_KEY_SEQ
#include <ase/adp/godot/port/record/types.hpp>                 // GODOT_KEY_BODY

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <iterator>
#include <utility>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

bool merge_arc_codes(const std::vector<KernelHostRecord>& records, uint32_t written, VivariumEventCodeView& out) {
    out = VivariumEventCodeView{};
    std::size_t found = 0u;
    for (uint32_t index = 0u; index < written; ++index) {
        for (const ArcCodeSlot& slot : kArcCodeSlots) {
            const double value = record_value(records[index], slot.key);
            if (std::isfinite(value)) {
                out.*(slot.member) = value;
                found += 1u;
            }
        }
    }
    out.known = found == GODOT_EVENT_CODE_KEYS;
    return out.known;
}

bool read_occurrence(const KernelHostRecord& record, double& seq, VivariumOccurrenceView& out) {
    out.kind = record_value(record, GODOT_KEY_OCC_KIND);
    out.ring = record_value(record, GODOT_KEY_OCC_RING);
    out.body = record_value(record, GODOT_KEY_BODY);
    out.share = record_value(record, GODOT_KEY_OCC_SHARE);
    out.span = record_value(record, GODOT_KEY_OCC_SPAN);
    seq = record_value(record, GODOT_KEY_SEQ);
    return std::isfinite(out.kind) && std::isfinite(out.ring) && std::isfinite(out.body) && std::isfinite(out.share) &&
           std::isfinite(out.span) && std::isfinite(seq);
}

HostStatus GodotHostResourceManager::read_arc() {
    // THE SKY ARC IS READ EVERY SNAPSHOT (N0448, PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT, "Die Brücke"). flora.arc.v1 files
    // one record every frame: the shares of now against the anchor of each ring, the number of the set, the next
    // event. flora.almanac.v1 files one record per occurrence and is read again ONLY when that number differs from the
    // set held, and adopted only when every record carries the arc's number, so anchor and occurrences never come from
    // two states. flora.event_code.v1 files the codes of the kinds and rings on two records, merged by key; the
    // adapter compares against them and holds no number of its own. A port not offered or without a record leaves
    // its view unknown, and the HUD's bridge draws the mockup's arc of SHA; a record with a value missing, or two
    // arc records, are refused.
    arc_ = VivariumArcView{};
    uint32_t written = 0u;
    if (!event_codes_.known && !config_.event_code_port.empty() && port_offered(config_.event_code_port.c_str())) {
        const HostStatus status = snapshot_all(*host_, config_.event_code_port, organ_records_, written);
        if (status != ase::kernel::HostStatusOk) {
            return status;
        }
        if (written > 0u && !merge_arc_codes(organ_records_, written, event_codes_)) {
            return refuse_record(*host_, config_.event_code_port, organ_records_[0].object_id,
                                 "event codes incomplete: every code stands on the two records once");
        }
    }
    if (config_.arc_port.empty() || !port_offered(config_.arc_port.c_str())) {
        return ase::kernel::HostStatusOk;
    }
    HostStatus status = snapshot_all(*host_, config_.arc_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk || written == 0u) {
        return status;
    }
    if (written > 1u) {
        return refuse_record(*host_, config_.arc_port, organ_records_[1].object_id, "more than one arc");
    }
    const KernelHostRecord& record = organ_records_[0];
    arc_.day_now = record_value(record, GODOT_KEY_ARC_DAY_NOW);
    arc_.lun_now = record_value(record, GODOT_KEY_ARC_LUN_NOW);
    arc_.year_now = record_value(record, GODOT_KEY_ARC_YEAR_NOW);
    arc_.seq = record_value(record, GODOT_KEY_SEQ);
    arc_.next_kind = record_value(record, GODOT_KEY_ARC_NEXT_KIND);
    arc_.next_body = record_value(record, GODOT_KEY_ARC_NEXT_BODY);
    arc_.next_in_h = record_value(record, GODOT_KEY_ARC_NEXT_IN_H);
    arc_.next_in_d = record_value(record, GODOT_KEY_ARC_NEXT_IN_D);
    const double parts[] = {arc_.day_now,   arc_.lun_now,   arc_.year_now, arc_.seq,
                            arc_.next_kind, arc_.next_body, arc_.next_in_h, arc_.next_in_d};
    std::size_t finite = 0u;
    for (const double part : parts) {
        finite += std::isfinite(part) ? 1u : 0u;
    }
    if (finite != std::size(parts) || !whole(arc_.seq)) {
        arc_ = VivariumArcView{};
        return refuse_record(*host_, config_.arc_port, record.object_id,
                             "arc incomplete: the three shares of now, the whole number of the set and the next "
                             "event come together");
    }
    arc_.known = true;
    if ((almanac_.known && almanac_.seq == arc_.seq) || config_.almanac_port.empty() ||
        !port_offered(config_.almanac_port.c_str())) {
        return ase::kernel::HostStatusOk;
    }
    status = snapshot_all(*host_, config_.almanac_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk || written == 0u) {
        return status;
    }
    std::vector<VivariumOccurrenceView> set(written);
    for (uint32_t index = 0u; index < written; ++index) {
        double seq = 0.0;
        if (!read_occurrence(organ_records_[index], seq, set[index])) {
            return refuse_record(*host_, config_.almanac_port, organ_records_[index].object_id,
                                 "occurrence incomplete: kind, ring, body, share, span and the number of the set");
        }
        if (seq != arc_.seq) {
            return ase::kernel::HostStatusOk;  // a set of another number than the arc's: the held one stands until it is filed
        }
    }
    almanac_.occurrences = std::move(set);
    almanac_.seq = arc_.seq;
    almanac_.known = true;
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
