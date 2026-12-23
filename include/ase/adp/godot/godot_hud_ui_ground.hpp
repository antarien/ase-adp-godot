#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI GROUND
 *
 * @file        godot_hud_ui_ground.hpp
 * @brief       The ground as the raster store holds the skin, read at a world place: its height and its point on the HUD
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.3, building block Basis, for TerrainKit and GroundReticle
 *              (06.4). The overlay of the ground mode lies ON the drawn ground: the lines of the mesh, the arrows
 *              on the water of a brook, the ring of the brush and of the root zone. Each of them needs the height
 *              the ground stands at under a world place and the point of the logical surface that place is seen
 *              at.
 *
 *              THE SKIN OF THE RASTER STORE, ON THE SQUARE THE VIEW LAID (T.7b point 5). The skin travels as one
 *              height raster per chunk (ptg.terrain.raster.v1), and the adapter keeps its CPU copy in
 *              GodotGrndRstResourceManager, the same bytes the clip shader lifts the grid with. follow reads
 *              that copy at every lattice point of the square of the start configuration (VivariumGroundSpec:
 *              centre, half edge, step), column (x - (centre x - half edge)) / step and row likewise north, once
 *              per new revision of the store (get_revision). A lattice point the store holds no tile for, or
 *              whose cell is open, holds no height. height interpolates on the triangle the grid is drawn
 *              with: every cell splits at the diagonal from sw to ne into (sw, se, ne) and (sw, ne, nw), so a
 *              place east of that diagonal stands on the plane of the first and one north of it on the plane
 *              of the second - the height the drawn skin shows there. A height linear in both directions over the four
 *              corners leaves that surface by up to a quarter of the cell's twist, centimetres on a carved bank.
 *              It was not what hid the water of the brook: on the triangles the same 1716 of 1716 water points
 *              stay hidden (B0285, run 20261113-d2309-tri), because the water stands 0.43 m under the lip of a
 *              bed carved 0.6 m deep, and the eye 1.9 m high and 9.5 m off looks over that lip onto the far
 *              wall; the picture holds no water colour below the horizon. It computes no height the module
 *              does not carry and answers false off the square or with a corner missing. On the far edge of
 *              the square the last cell carries the place, so the edge itself has a height.
 *
 *              WHAT THE EYE SEES OVER THE GROUND. sees walks the line from the camera to a world point at half
 *              a lattice step, the finest the drawn mesh bends at, and answers false where the ground stands
 *              above it. The camera looks flat over the bank of a carved bed (B0285, run 20261113-1951-m05-rain):
 *              the lip hides the near water, and a mark laid on that hidden water lands on the brown bank under
 *              the strip the eye sees. Where the lip hides all of it, the strip the eye sees is the carved bed
 *              itself, and the mark follows that (build_bed_line). The walk passes over a tile of the square whose
 *              highest height stays under the line without asking a height in it (GroundTops, laid by follow with
 *              the index), and names the place the walk of every step names (P0733).
 *
 *              A PLACE BY ITS SHARE. across names the world place a share of the square's edge east and a
 *              share north of its south-west corner, at the height height gives there. The lines of the
 *              drawn mesh run through such places, as many as the mockup's heightfield has (TerrainKit).
 *
 *              A RING IS ALL OR NOTHING. ring lays steps + 1 points around a centre at a radius on the
 *              ground, the last on the first, each at its ground height and projected through UiAnchor. One
 *              point off the square or behind the camera and the ring answers false: the caller draws no
 *              ring, never one cut at an edge.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100389 - level the ground
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-10
 * @modified    2026-12-07
 * @version     00.00.23.00025 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_start_ground.hpp>
#include <ase/adp/godot/godot_hud_ui_anchor.hpp>
#include <ase/adp/godot/ground/godot_ground_tops.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>

#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** The ground of the scene, indexed on the lattice of its square. */
class UiGround {
public:
    /** Reads the heights of `skin` on the lattice of `square` when its revision is not the one read last. */
    void follow(const GodotGrndRstResourceManager& skin, const VivariumGroundSpec& square);

    /** Lattice points per side of the square; 0 before the first follow or for a square without step. */
    [[nodiscard]] int64_t side() const;

    /** The height at lattice point `column`, `row`; false off the lattice or where the store holds none. */
    bool at(int64_t column, int64_t row, double& out) const;

    /** The ground height under `x`, `z`, metres; false off the square or with a corner height missing. */
    bool height(double x, double z, double& out) const;

    /**
     * Whether `eye` sees `point` over the ground: false where the ground rises above the line between them at
     * one of the places half a lattice step apart along it. A place off the square tells nothing; the point's
     * own place is not asked, so water standing over its ground is seen where its banks let the eye through.
     * `over` takes the first place whose ground stands above the line, its y that ground; kept where it is seen.
     */
    [[nodiscard]] bool sees(const ::godot::Vector3& eye, const ::godot::Vector3& point, ::godot::Vector3& over) const;

    /** The world place `share_x` across and `share_z` along the square (0 to 1 each) at its ground height. */
    bool across(double share_x, double share_z, ::godot::Vector3& out) const;

    /** The point of the logical surface `x`, `z` is seen at, `lift` metres over the ground; false without one. */
    bool surface(const UiAnchor& anchor, double x, double z, double lift, ::godot::Vector2& out) const;

    /** steps + 1 points of the ring around `x`, `z` at `radius` metres on the ground; false when one has no point. */
    bool ring(const UiAnchor& anchor, double x, double z, double radius, int64_t steps,
              ::godot::PackedVector2Array& out) const;

private:
    /** The lattice coordinate of `world` along an axis starting at `origin`. */
    [[nodiscard]] int64_t lattice(double world, double origin) const;

    /** The ground height at `fx`, `fz` in lattice steps from the south-west corner; false as height answers. */
    bool lattice_height(double fx, double fz, double& out) const;

    std::vector<double> heights_;  // per lattice point (row * side + column) the height read, metres
    std::vector<uint8_t> held_;    // per lattice point 1 where the store gave a height, 0 where it held none
    uint64_t revision_ = 0;        // the revision of the store read last
    const void* store_ = nullptr;  // that store itself: the host thread's two buffers alternate, each counting its own revision (B2598)
    GroundTops tops_;              // the highest height of every tile, laid with the heights
    double origin_x_ = 0.0;        // the west edge of the square, world metres east
    double origin_z_ = 0.0;        // the south edge of the square, world metres north
    double step_ = 0.0;            // the distance of two lattice points, metres
    int64_t side_ = 0;             // lattice points per side
    bool followed_ = false;       // follow ran once
};

}  // namespace ase::adp::godot
