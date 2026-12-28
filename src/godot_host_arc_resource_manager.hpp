#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_arc_resource_manager.hpp
 * @brief       GodotHostResourceManager arc - the code slots and record readers of the sky arc ports
 * @description The slot table of flora.event_code.v1 and the readers that merge the code records into their view
 *              and read one occurrence of flora.almanac.v1. They stood in the anonymous namespace of
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291) declares them
 *              here, private to the parts under src, and defines the readers in
 *              godot_host_arc_resource_manager.cpp, every name, value, signature and comment unchanged.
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
 *   read_arc()                   Arc ports (ase-pl-flora)
 *   ┌─────────────────┐         ┌────────────────────────────────────┐
 *   │ merge_arc_codes │ <────── │ event code records                 │
 *   │ read_occurrence │ <────── │ almanac occurrence records         │
 *   └─────────────────┘         └────────────────────────────────────┘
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

#include <ase/adp/godot/arc/types.hpp>             // GODOT_EVENT_CODE_KEYS, GODOT_KEY_CODE_*
#include <ase/adp/godot/godot_host_arc_view.hpp>   // VivariumEventCodeView, VivariumOccurrenceView
#include <ase/kernel/kernel_embedded_host.hpp>     // KernelHostRecord

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** One code of flora.event_code.v1: its key and where it stands in the view. */
struct ArcCodeSlot {
    const char* key;
    double VivariumEventCodeView::*member;
};

inline constexpr ArcCodeSlot kArcCodeSlots[GODOT_EVENT_CODE_KEYS] = {
    {GODOT_KEY_CODE_NONE, &VivariumEventCodeView::none},
    {GODOT_KEY_CODE_KIND_COUNT, &VivariumEventCodeView::kind_count},
    {GODOT_KEY_CODE_HUNT, &VivariumEventCodeView::hunt},
    {GODOT_KEY_CODE_SEASON, &VivariumEventCodeView::season},
    {GODOT_KEY_CODE_VECTUM, &VivariumEventCodeView::vectum},
    {GODOT_KEY_CODE_STAGE, &VivariumEventCodeView::stage},
    {GODOT_KEY_CODE_PERIOD, &VivariumEventCodeView::period},
    {GODOT_KEY_CODE_DAWN, &VivariumEventCodeView::dawn},
    {GODOT_KEY_CODE_DUSK, &VivariumEventCodeView::dusk},
    {GODOT_KEY_CODE_MOONRISE, &VivariumEventCodeView::moonrise},
    {GODOT_KEY_CODE_FULLMOON, &VivariumEventCodeView::fullmoon},
    {GODOT_KEY_CODE_ECLIPSE, &VivariumEventCodeView::eclipse},
    {GODOT_KEY_CODE_CONJ, &VivariumEventCodeView::conj},
    {GODOT_KEY_CODE_CONJ_GREAT, &VivariumEventCodeView::conj_great},
    {GODOT_KEY_CODE_ANTARES, &VivariumEventCodeView::antares},
    {GODOT_KEY_CODE_ARCTURUS, &VivariumEventCodeView::arcturus},
    {GODOT_KEY_CODE_TUMBRAE, &VivariumEventCodeView::tumbrae},
    {GODOT_KEY_CODE_LUNBREX, &VivariumEventCodeView::lunbrex},
    {GODOT_KEY_CODE_RING_DAY, &VivariumEventCodeView::ring_day},
    {GODOT_KEY_CODE_RING_LUN, &VivariumEventCodeView::ring_lun},
    {GODOT_KEY_CODE_RING_YEAR, &VivariumEventCodeView::ring_year}};

/** The codes of the records merged by key; false when a key stands on no record or on one twice. */
bool merge_arc_codes(const std::vector<ase::kernel::KernelHostRecord>& records, uint32_t written,
                     VivariumEventCodeView& out);

/** One occurrence of flora.almanac.v1; false when a value is missing. */
bool read_occurrence(const ase::kernel::KernelHostRecord& record, double& seq, VivariumOccurrenceView& out);

}  // namespace ase::adp::godot
