/**
 * ASE GODOT ADAPTER - FIGURE WAY IMPLEMENTATION
 *
 * @file        godot_figure_way.cpp
 * @brief       Draws a figure between the two fixed states around the draw time and keeps its way on its node
 * @description See godot_figure_way.hpp. The six numbers of FigureStepWay stand in one PackedFloat64Array
 *              under one meta name, in the order of the struct; every frame lays them anew from the ring of the
 *              figure, so a node without them, or with an array of another length, holds no way only until its
 *              first frame.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-11-25
 * @modified    2026-12-07
 * @version     00.00.27.00036 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_figure_way.hpp>
#include <ase/adp/godot/godot_figure_step.hpp>
#include <ase/adp/godot/godot_figure_ride.hpp>
#include <ase/adp/godot/godot_figure_ahead.hpp>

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

/** Keeps `way` on the node of `body` and returns the place it draws the body at. */
::godot::Vector3 lay_way(::godot::Node3D* body, const FigureStepWay& way) {
    ::godot::PackedFloat64Array kept;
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

/**
 * The ring a body is drawn from: `ring`, or for a host that files no kinetic time the one state of the newest place
 * of its port at `at_s`. A place that is not finite enters no ring (figure_ring_push), so the result stays empty.
 */
FigureStepRing ring_of(const FigureStepRing& ring, double at_s, const ::godot::Vector3& place) {
    FigureStepRing drawn_ring = ring;
    if (drawn_ring.kept == 0u) {
        figure_ring_push(drawn_ring, at_s, static_cast<double>(place.x), static_cast<double>(place.y),
                         static_cast<double>(place.z));
    }
    return drawn_ring;
}

}  // namespace

::godot::Vector3 figure_way_place(::godot::Node3D* body, const FigureStepRing& ring, double draw_s,
                                  const ::godot::Vector3& place) {
    if (body == nullptr) {
        return place;
    }
    // A HOST THAT FILES NO KINETIC TIME HANDS NO RING: the body is drawn at the newest place of its port, a ring of
    // that one state. A PLACE THAT IS NOT FINITE LAYS NO WAY: figure_ring_push takes no such state, the body keeps
    // the transform it was given last; kept as a way, the default place of an empty FigureStepWay would draw the
    // figure at the origin.
    const FigureStepRing drawn_ring = ring_of(ring, draw_s, place);
    if (drawn_ring.kept == 0u) {
        return body->get_position();
    }
    FigureStepWay way;
    (void)figure_step_take(way, drawn_ring, draw_s);  // a frame that holds is drawn at the newest state
    return lay_way(body, way);
}

::godot::Vector3 figure_way_lead(::godot::Node3D* body, const FigureStepRing& ring, double draw_s, double vel_x,
                                 double vel_z, const ::godot::Vector3& place) {
    if (body == nullptr) {
        return place;
    }
    // THE LED FIGURE AT THE WALL CLOCK (PLAN_ASE_TICK T.5 point 4): the same ring as figure_way_place, its newest
    // state carried on by the velocity of the port to the wall clock the draw time stands two fixed steps behind;
    // a host without a kinetic time hands its one state at the wall clock, so no offset is laid on it.
    const double wall_s = figure_wall_time(draw_s);
    const FigureStepRing drawn_ring = ring_of(ring, wall_s, place);
    FigureStepWay way;
    if (!figure_step_ahead(way, drawn_ring, wall_s, vel_x, vel_z)) {
        return body->get_position();
    }
    return lay_way(body, way);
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
