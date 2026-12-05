/**
 * ASE GODOT ADAPTER - FIGURE WAY IMPLEMENTATION
 *
 * @file        godot_figure_way.cpp
 * @brief       Reads the way of a figure from its node, advances it by the place of the port and writes it back
 * @description See godot_figure_way.hpp. The six numbers of FigureStepWay stand in one PackedFloat64Array
 *              under one meta name, in the order of the struct; a node without it, or with an array of another
 *              length, starts its way at the place of the port.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-11-25
 * @modified    2026-12-05
 * @version     00.00.27.00035 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_figure_way.hpp>
#include <ase/adp/godot/godot_figure_step.hpp>
#include <ase/adp/godot/godot_figure_ride.hpp>

#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/packed_float64_array.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <cmath>
#include <cstdint>

namespace ase::adp::godot {

namespace {

/** THE WAY ON THE NODE. Only this unit reads and writes it, so the name stands here and not in types.hpp. */
constexpr const char* kFigureMetaWay = "step_way";  // meta of a body: the six numbers of its FigureStepWay
constexpr int64_t kFigureWayNumbers = 6;            // to x y z, offset x y z: the fields of FigureStepWay in order

}  // namespace

::godot::Vector3 figure_way_place(::godot::Node3D* body, const ::godot::Vector3& place, double vel_x, double vel_z,
                                  double dt, bool fresh) {
    if (body == nullptr) {
        return place;
    }
    // A PLACE THAT IS NOT FINITE LAYS NO WAY: the body keeps the transform it was given last, and a body that never had
    // a way stays without one, so its first measured place is taken fresh. Kept as a way, the default place of an empty
    // FigureStepWay would draw the figure at the origin.
    if (!std::isfinite(place.x) || !std::isfinite(place.y) || !std::isfinite(place.z)) {
        return body->get_position();
    }
    FigureStepWay way;
    ::godot::PackedFloat64Array kept;
    if (body->has_meta(kFigureMetaWay)) {
        kept = body->get_meta(kFigureMetaWay);
    }
    const bool known = !fresh && kept.size() == kFigureWayNumbers;
    if (known) {
        way = FigureStepWay{kept[0], kept[1], kept[2], kept[3], kept[4], kept[5]};
    }
    figure_step_take(way, static_cast<double>(place.x), static_cast<double>(place.y), static_cast<double>(place.z),
                     vel_x, vel_z, dt, !known);
    kept.resize(kFigureWayNumbers);
    kept.set(0, way.to_x);
    kept.set(1, way.to_y);
    kept.set(2, way.to_z);
    kept.set(3, way.off_x);
    kept.set(4, way.off_y);
    kept.set(5, way.off_z);
    body->set_meta(kFigureMetaWay, kept);

    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    figure_step_drawn(way, x, y, z);
    return ::godot::Vector3(static_cast<float>(x), static_cast<float>(y), static_cast<float>(z));
}

bool figure_way_of(const ::godot::Node3D* body, double& to_x, double& to_z, double& off_x, double& off_z) {
    if (body == nullptr || !body->has_meta(kFigureMetaWay)) {
        return false;
    }
    const ::godot::PackedFloat64Array kept = body->get_meta(kFigureMetaWay);
    if (kept.size() != kFigureWayNumbers) {
        return false;
    }
    to_x = kept[0];
    to_z = kept[2];
    off_x = kept[3];
    off_z = kept[5];
    return true;
}

void figure_way_ride(const ::godot::Node3D* body, double& x, double& y, double& z) {
    if (body == nullptr || !body->has_meta(kFigureMetaWay)) {
        return;
    }
    const ::godot::PackedFloat64Array kept = body->get_meta(kFigureMetaWay);
    if (kept.size() != kFigureWayNumbers) {
        return;
    }
    const FigureStepWay way{kept[0], kept[1], kept[2], kept[3], kept[4], kept[5]};
    figure_step_ride(way, x, y, z);
}

}  // namespace ase::adp::godot
