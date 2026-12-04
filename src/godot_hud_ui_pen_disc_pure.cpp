/**
 * ASE GODOT ADAPTER - HUD PEN DISC, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_ui_pen_disc_pure.cpp
 * @brief       The triangles of an antialiased disc and ring as Godot lays them, see godot_hud_ui_pen_disc_pure.hpp
 * @description B1754: the meshes UiPenDiscs keeps in place of a polygon command per circle and frame. Godot 4.5.2
 *              renderer_canvas_cull.cpp canvas_item_add_circle and canvas_item_add_polyline are the reference.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-04
 * @modified    2026-12-04
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_pen_disc_pure.hpp>
#include <ase/adp/godot/pen/types.hpp>

#include <ase/math/math.hpp>
#include <ase/math/scalar.hpp>

namespace ase::adp::godot {

namespace {

/** GODOT_PEN_DISC_SEGMENTS corners on the circle of `radius` around the origin, each of coverage `alpha`. */
void lay_round(float radius, float alpha, PenDiscMesh& out) {
    const float step = ase::math::TWO_PI / static_cast<float>(GODOT_PEN_DISC_SEGMENTS);
    for (int32_t side = 0; side < GODOT_PEN_DISC_SEGMENTS; ++side) {
        const float angle = static_cast<float>(side) * step;
        PenDiscCorner corner;
        corner.x = ase::math::cos(angle) * radius;
        corner.y = ase::math::sin(angle) * radius;
        corner.alpha = alpha;
        out.corners.push_back(corner);
    }
}

/** The strip between the round of corners from `inner` and the round from `outer`: two triangles per side. */
void lay_strip(int32_t inner, int32_t outer, PenDiscMesh& out) {
    for (int32_t side = 0; side < GODOT_PEN_DISC_SEGMENTS; ++side) {
        const int32_t next = (side + 1) % GODOT_PEN_DISC_SEGMENTS;
        out.indices.push_back(inner + side);
        out.indices.push_back(outer + side);
        out.indices.push_back(inner + next);
        out.indices.push_back(outer + side);
        out.indices.push_back(outer + next);
        out.indices.push_back(inner + next);
    }
}

/** A size in whole steps of 1 / GODOT_PEN_DISC_STEPS_PX, never below 0. */
uint64_t steps_of(float size) {
    return static_cast<uint64_t>(ase::math::round(ase::math::max(size, 0.0f) * GODOT_PEN_DISC_STEPS_PX));
}

}  // namespace

float pen_disc_feather(float radius) {
    const float diameter = radius * 2.0f;
    return diameter >= 0.0f && diameter < 1.0f ? GODOT_PEN_FEATHER_PX * radius : GODOT_PEN_FEATHER_PX;
}

float pen_ring_feather(float width) {
    return width < 1.0f ? GODOT_PEN_FEATHER_PX * width : GODOT_PEN_FEATHER_PX;
}

void pen_disc_lay(float radius, PenDiscMesh& out) {
    out.corners.clear();
    out.indices.clear();
    // the fan: the rim at full coverage and the centre after it, one triangle per side to the centre
    lay_round(radius, 1.0f, out);
    const int32_t centre = GODOT_PEN_DISC_SEGMENTS;
    PenDiscCorner middle;
    middle.alpha = 1.0f;
    out.corners.push_back(middle);
    for (int32_t side = 0; side < GODOT_PEN_DISC_SEGMENTS; ++side) {
        out.indices.push_back(centre);
        out.indices.push_back(side);
        out.indices.push_back((side + 1) % GODOT_PEN_DISC_SEGMENTS);
    }
    // the feather: from the rim at full coverage out to the radius plus the feather, transparent there
    const int32_t outer = static_cast<int32_t>(out.corners.size());
    lay_round(radius + pen_disc_feather(radius), 0.0f, out);
    lay_strip(0, outer, out);
}

void pen_ring_lay(float radius, float width, PenDiscMesh& out) {
    if (width >= 2.0f * radius) {
        pen_disc_lay(radius + 0.5f * width, out);  // draw_circle: a line as wide as the diameter fills the disc
        return;
    }
    out.corners.clear();
    out.indices.clear();
    const float border = pen_ring_feather(width);
    const float inner = radius - 0.5f * width;
    const float outer = radius + 0.5f * width;
    // four rounds from the inside out: the inner feather's edge, the core's two edges, the outer feather's edge
    lay_round(ase::math::max(inner - border, 0.0f), 0.0f, out);
    lay_round(inner, 1.0f, out);
    lay_round(outer, 1.0f, out);
    lay_round(outer + border, 0.0f, out);
    lay_strip(0, GODOT_PEN_DISC_SEGMENTS, out);
    lay_strip(GODOT_PEN_DISC_SEGMENTS, 2 * GODOT_PEN_DISC_SEGMENTS, out);
    lay_strip(2 * GODOT_PEN_DISC_SEGMENTS, 3 * GODOT_PEN_DISC_SEGMENTS, out);
}

uint64_t pen_disc_key(float radius, float width) {
    // the width's half of the key: all ones for a filled disc, the width's steps for a ring, which stay below it
    constexpr uint64_t filled = UINT32_MAX;
    const uint64_t lower = width < 0.0f ? filled : ase::math::min(steps_of(width), filled - 1u);
    return (ase::math::min(steps_of(radius), filled) << 32u) | lower;
}

}  // namespace ase::adp::godot
