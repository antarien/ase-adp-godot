#pragma once

/**
 * ASE GODOT ADAPTER - HUD PEN DISC, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_ui_pen_disc_pure.hpp
 * @brief       The triangles of an antialiased disc and ring as Godot lays them, callable by the host test
 * @description B1754: Godot 4.5.2 lays every antialiased circle as two polygon commands (canvas_item_add_circle,
 *              renderer_canvas_cull.cpp) and a ring as an antialiased polyline, and the canvas renderer creates a
 *              vertex and an index buffer on the GPU for every polygon command of every frame
 *              (RendererCanvasRenderRD::request_polygon). The pen keeps one mesh per disc and ring size instead
 *              (UiPenDiscs) and moves it with the transform of a mesh command, which creates no buffer. This file lays
 *              the triangles of that mesh around the origin in screen pixels, the same as Godot lays them:
 *                disc   a fan of GODOT_PEN_DISC_SEGMENTS triangles of full coverage out to the radius, and a strip of
 *                       the same count from the radius out to the radius plus the feather, its outer edge transparent
 *                ring   a strip of full coverage from the inner to the outer edge, and a feather strip outside each
 *                       edge, as an antialiased closed polyline of that width lays it
 *              The feather shrinks with a disc under a diameter of 1 and a ring under a width of 1, as Godot scales it.
 *              Coverage is the alpha of each vertex; the mesh command's modulate brings the colour. The units that
 *              draw hold Godot types; this file holds none, so ase-adp-godot-pendisc-test runs without a Godot process.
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

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** One corner of a kept disc or ring: its place around the origin in screen pixels and its coverage from 0 to 1. */
struct PenDiscCorner {
    float x = 0.0f;
    float y = 0.0f;
    float alpha = 0.0f;
};

/** The triangles of one kept disc or ring: its corners and three indices into them per triangle. */
struct PenDiscMesh {
    std::vector<PenDiscCorner> corners;
    std::vector<int32_t> indices;
};

/** The feather Godot lays outside an antialiased circle of `radius`: GODOT_PEN_FEATHER_PX, times the radius under a diameter of 1. */
float pen_disc_feather(float radius);

/** The feather Godot lays outside each edge of an antialiased polyline of `width`: GODOT_PEN_FEATHER_PX, times the width under 1. */
float pen_ring_feather(float width);

/** The filled disc of `radius` screen pixels around the origin with its feather (canvas_item_add_circle, antialiased). */
void pen_disc_lay(float radius, PenDiscMesh& out);

/**
 * The ring of the circle of `radius` drawn with a line of `width` screen pixels around the origin (draw_circle not
 * filled: an antialiased closed polyline). A width of at least the diameter covers the whole disc, as Godot then draws
 * the filled circle of the radius plus half the width.
 */
void pen_ring_lay(float radius, float width, PenDiscMesh& out);

/** The key of a kept disc (width below 0) or ring: the radius and the width each in steps of 1 / GODOT_PEN_DISC_STEPS_PX. */
uint64_t pen_disc_key(float radius, float width);

}  // namespace ase::adp::godot
