/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_template_resource_manager.cpp
 * @brief       GodotHostResourceManager templates - reads the corners, tangents and triangles of the organ templates
 * @description read_templates reads the three template ports with every snapshot until each carries a set, joins
 *              every tangent to its corner by template code and index, refuses a broken record and keeps the set
 *              for as long as the host runs. Its helpers template_corner_view_of, template_corner_key,
 *              template_tangent_onto and template_triangle_view_of serve only this read. They stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291, P2115) lays
 *              them here, signatures and bodies unchanged.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:101011 - tessellate the organ templates
 * @actor       Organ Template Tessellator (TMPLTESS)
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
 *   snapshot                     Embedded host (ase-kernel)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ read_templates │ <─────── │ template corner, tangent and       │
 *   │ (organ shapes) │          │ triangle ports of ase-pl-flora     │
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

#include "godot_host_read_resource_manager.hpp"  // snapshot_all, refuse_record

#include <ase/adp/godot/godot_host_record.hpp>                  // record_value, whole
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager
#include <ase/adp/godot/godot_host_template_view.hpp>           // VivariumTemplateCornerView, _TriangleView
#include <ase/adp/godot/port/ground/types.hpp>                  // GODOT_KEY_NX.., GODOT_KEY_U, GODOT_KEY_V
#include <ase/adp/godot/port/record/types.hpp>                  // GODOT_KEY_X, GODOT_KEY_Y, GODOT_KEY_Z
#include <ase/adp/godot/template/types.hpp>                     // GODOT_KEY_TEMPLATE.., GODOT_TMPL_COUNT
#include <ase/kernel/kernel_embedded_host.hpp>                  // HostStatus, KernelHostRecord

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

namespace {

/**
 * One template corner record as a view (usecase:101011 tessellate the organ templates). false for a record that
 * misses a key, names no known template code or no whole index, or carries a place, normal or texture
 * coordinate that is no finite number: the corner port writes all ten keys of every corner (ase-pl-flora,
 * FloraHostTmplVtxExptSystem), so a gap is a broken port - never a corner drawn at the origin.
 */
bool template_corner_view_of(const KernelHostRecord& record, VivariumTemplateCornerView& out) {
    out = VivariumTemplateCornerView{};
    out.object_id = record.object_id;
    const double code = record_value(record, GODOT_KEY_TEMPLATE);
    const double index = record_value(record, GODOT_KEY_INDEX);
    out.x = record_value(record, GODOT_KEY_X);
    out.y = record_value(record, GODOT_KEY_Y);
    out.z = record_value(record, GODOT_KEY_Z);
    out.nx = record_value(record, GODOT_KEY_NX);
    out.ny = record_value(record, GODOT_KEY_NY);
    out.nz = record_value(record, GODOT_KEY_NZ);
    out.u = record_value(record, GODOT_KEY_U);
    out.v = record_value(record, GODOT_KEY_V);
    if (!whole(code) || code >= static_cast<double>(GODOT_TMPL_COUNT) || !whole(index) ||
        index > static_cast<double>(UINT32_MAX) || !std::isfinite(out.x) || !std::isfinite(out.y) ||
        !std::isfinite(out.z) || !std::isfinite(out.nx) || !std::isfinite(out.ny) || !std::isfinite(out.nz) ||
        !std::isfinite(out.u) || !std::isfinite(out.v)) {
        return false;
    }
    out.code = static_cast<uint32_t>(code);
    out.index = static_cast<uint32_t>(index);
    return true;
}

/**
 * The corner a template tangent record belongs to, as one number: its template code in the high half and its
 * index in the low half, the same pair template_corner_view_of reads off the corner record.
 */
uint64_t template_corner_key(uint32_t code, uint32_t index) {
    return (static_cast<uint64_t>(code) << 32u) | static_cast<uint64_t>(index);
}

/**
 * One template tangent record (PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN T.6) put on its corner of `corners`, found
 * through `place_of` (template_corner_key to the position in `corners`). false for a record that misses a key,
 * names no known template code or no whole index, names a corner the corner port did not carry, names a corner
 * a second time, or carries a tangent that is no finite number or a bitangent sign of 0: the tangent port
 * writes all six keys of every corner (ase-pl-flora, FloraHostTmplTngExptSystem), so a gap is a broken port -
 * never a tangent along the origin.
 */
bool template_tangent_onto(const KernelHostRecord& record, const std::unordered_map<uint64_t, std::size_t>& place_of,
                           std::vector<VivariumTemplateCornerView>& corners, std::vector<bool>& carried) {
    const double code = record_value(record, GODOT_KEY_TEMPLATE);
    const double index = record_value(record, GODOT_KEY_INDEX);
    const double tx = record_value(record, GODOT_KEY_TX);
    const double ty = record_value(record, GODOT_KEY_TY);
    const double tz = record_value(record, GODOT_KEY_TZ);
    const double tw = record_value(record, GODOT_KEY_TW);
    if (!whole(code) || code >= static_cast<double>(GODOT_TMPL_COUNT) || !whole(index) ||
        index > static_cast<double>(UINT32_MAX) || !std::isfinite(tx) || !std::isfinite(ty) || !std::isfinite(tz) ||
        !std::isfinite(tw) || tw == 0.0) {
        return false;
    }
    const auto found = place_of.find(template_corner_key(static_cast<uint32_t>(code), static_cast<uint32_t>(index)));
    if (found == place_of.end() || carried[found->second]) {
        return false;
    }
    VivariumTemplateCornerView& corner = corners[found->second];
    corner.tx = tx;
    corner.ty = ty;
    corner.tz = tz;
    corner.tw = tw;
    carried[found->second] = true;
    return true;
}

/**
 * One template triangle record as a view. false for a record that misses a key, names no known template
 * code or a corner index that is no whole number: the triangle port writes the code and all three corners of
 * every triangle (ase-pl-flora, FloraHostTmplTriExptSystem).
 */
bool template_triangle_view_of(const KernelHostRecord& record, VivariumTemplateTriangleView& out) {
    out = VivariumTemplateTriangleView{};
    out.object_id = record.object_id;
    const double code = record_value(record, GODOT_KEY_TEMPLATE);
    const double corners[3] = {record_value(record, GODOT_KEY_CORNER_A), record_value(record, GODOT_KEY_CORNER_B),
                               record_value(record, GODOT_KEY_CORNER_C)};
    if (!whole(code) || code >= static_cast<double>(GODOT_TMPL_COUNT)) {
        return false;
    }
    for (const double corner : corners) {
        if (!whole(corner) || corner > static_cast<double>(UINT32_MAX)) {
            return false;
        }
    }
    out.code = static_cast<uint32_t>(code);
    out.a = static_cast<uint32_t>(corners[0]);
    out.b = static_cast<uint32_t>(corners[1]);
    out.c = static_cast<uint32_t>(corners[2]);
    return true;
}

}  // namespace

HostStatus GodotHostResourceManager::read_templates() {
    // THE TEMPLATES ARE BUILT ONCE (usecase:101011 tessellate the organ templates). ase-render-data builds the fine
    // and the coarse cylinder and the unit leaf in the Initialization of its host and keeps their rows; the
    // plugin lays them on its three template ports in every Production run. So the ports are read with every
    // snapshot until each carries a set, and not again while this host runs. Until the plugin's first
    // Production run both sets are empty: the templates are not known yet, and nothing is broken.
    if (!template_corners_.empty() && !template_triangles_.empty()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    HostStatus status = snapshot_all(*host_, config_.template_corner_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    std::vector<VivariumTemplateCornerView> corners;
    corners.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumTemplateCornerView view;
        if (!template_corner_view_of(organ_records_[i], view)) {
            return refuse_record(*host_, config_.template_corner_port, organ_records_[i].object_id,
                                 "template corner incomplete or out of range");
        }
        corners.push_back(view);
    }
    // THE TANGENT OF EVERY CORNER (PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN T.6) comes on a port of its own, since the
    // corner record is full; each record names its corner by code and index and is joined to it here. The
    // plugin lays it in the same Production run as the corners, so a set whose tangents are all missing is not
    // known yet and is read again with the next snapshot; a set with some corners missing theirs is broken.
    status = snapshot_all(*host_, config_.template_tangent_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    if (written == 0u) {
        return ase::kernel::HostStatusOk;
    }
    std::unordered_map<uint64_t, std::size_t> place_of;
    place_of.reserve(corners.size());
    for (std::size_t c = 0u; c < corners.size(); ++c) {
        place_of.emplace(template_corner_key(corners[c].code, corners[c].index), c);
    }
    std::vector<bool> carried(corners.size(), false);
    for (uint32_t i = 0u; i < written; ++i) {
        if (!template_tangent_onto(organ_records_[i], place_of, corners, carried)) {
            return refuse_record(*host_, config_.template_tangent_port, organ_records_[i].object_id,
                                 "template tangent incomplete, out of range or without its corner");
        }
    }
    for (std::size_t c = 0u; c < corners.size(); ++c) {
        if (!carried[c]) {
            return refuse_record(*host_, config_.template_tangent_port, corners[c].object_id,
                                 "template corner without its tangent");
        }
    }
    status = snapshot_all(*host_, config_.template_triangle_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    std::vector<VivariumTemplateTriangleView> triangles;
    triangles.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumTemplateTriangleView view;
        if (!template_triangle_view_of(organ_records_[i], view)) {
            return refuse_record(*host_, config_.template_triangle_port, organ_records_[i].object_id,
                                 "template triangle incomplete or out of range");
        }
        triangles.push_back(view);
    }
    if (corners.empty() || triangles.empty()) {
        return ase::kernel::HostStatusOk;
    }
    template_corners_ = std::move(corners);
    template_triangles_ = std::move(triangles);
    template_generation_ += 1u;
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
