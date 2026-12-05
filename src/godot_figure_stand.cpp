/**
 * ASE GODOT ADAPTER - FIGURE STAND IMPLEMENTATION
 *
 * @file        godot_figure_stand.cpp
 * @brief       Keeps the stand phase of the led figure's drawn node as meta and writes the line of each flank
 * @description See godot_figure_stand.hpp. The six numbers of the phase stand in one PackedFloat64Array under one
 *              meta name: x and z of the frame before, moving, frames, seconds and drawn metres of the phase.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-12-05
 * @modified    2026-12-05
 * @version     00.00.00.00000 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_figure_stand.hpp>
#include <ase/adp/godot/godot_figure_way.hpp>

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/packed_float64_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <cstdint>

namespace ase::adp::godot {

namespace {

/** THE PHASE ON THE NODE. Only this unit reads and writes it, so the name stands here and not in types.hpp. */
constexpr const char* kFigureMetaStand = "figure_stand";  // meta of the led figure's node (T0304): x, z of the frame before, moving, frames, seconds, metres
constexpr int64_t kFigureStandNumbers = 6;               // numbers kFigureMetaStand holds
constexpr int32_t kFigureStandPlaceDecimals = 7;         // decimals of a place in the line: a float step near x 17 is 0.0000019 m
constexpr int32_t kFigureStandOffsetDecimals = 9;        // decimals of the mesh offset, which decays below a float step

/** The port place and the mesh offset of the frame (T0648), or "port none" for a drawn node without a way. */
::godot::String port_part(const ::godot::Node3D* drawn) {
    double port_x = 0.0;
    double port_z = 0.0;
    double off_x = 0.0;
    double off_z = 0.0;
    if (!figure_way_of(drawn, port_x, port_z, off_x, off_z)) {
        return ::godot::String(" port none");
    }
    return ::godot::String(" port x ") + ::godot::String::num(port_x, kFigureStandPlaceDecimals) + " z " +
           ::godot::String::num(port_z, kFigureStandPlaceDecimals) + " off x " +
           ::godot::String::num(off_x, kFigureStandOffsetDecimals) + " z " +
           ::godot::String::num(off_z, kFigureStandOffsetDecimals);
}

}  // namespace

::godot::String figure_stand_take(::godot::Node3D* drawn, uint64_t object_id, double elapsed_s) {
    if (drawn == nullptr) {
        return ::godot::String();
    }
    const ::godot::Vector3 now = drawn->get_global_position();
    ::godot::PackedFloat64Array kept;
    if (drawn->has_meta(kFigureMetaStand)) {
        kept = drawn->get_meta(kFigureMetaStand);
    }
    const bool known = kept.size() == kFigureStandNumbers;
    if (!known) {
        kept.resize(kFigureStandNumbers);
        kept.fill(0.0);
    }
    const bool moving = known && (static_cast<double>(now.x) != kept[0] || static_cast<double>(now.z) != kept[1]);
    const double step = known ? static_cast<double>(::godot::Vector2(now.x, now.z).distance_to(
                                    ::godot::Vector2(static_cast<float>(kept[0]), static_cast<float>(kept[1]))))
                              : 0.0;
    ::godot::String line;
    if (known && moving != (kept[2] != 0.0)) {
        line = ::godot::String("figure stand figure=") + ::godot::String::num_uint64(object_id) +
               ::godot::String(moving ? " moves" : " stands") + " after frames " + ::godot::String::num(kept[3], 0) +
               " s " + ::godot::String::num(kept[4], 3) + " path " + ::godot::String::num(kept[5], 6) + " step " +
               ::godot::String::num(step, kFigureStandPlaceDecimals) + " drawn x " +
               ::godot::String::num(now.x, kFigureStandPlaceDecimals) + " z " +
               ::godot::String::num(now.z, kFigureStandPlaceDecimals) + port_part(drawn);
        kept.fill(0.0);
    }
    kept.set(0, static_cast<double>(now.x));
    kept.set(1, static_cast<double>(now.z));
    kept.set(2, moving ? 1.0 : 0.0);
    kept.set(3, kept[3] + 1.0);
    kept.set(4, kept[4] + elapsed_s);
    kept.set(5, kept[5] + step);
    drawn->set_meta(kFigureMetaStand, kept);
    return line;
}

}  // namespace ase::adp::godot
