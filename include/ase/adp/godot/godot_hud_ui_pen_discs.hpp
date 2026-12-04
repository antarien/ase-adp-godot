#pragma once

/**
 * ASE GODOT ADAPTER - HUD PEN DISCS
 *
 * @file        godot_hud_ui_pen_discs.hpp
 * @brief       UiPenDiscs: one kept mesh per disc and ring size the pen draws, moved by a mesh command each frame
 * @description B1754: perf of the VM100 walk on v00.127.01.06351 put 464 of the 7865 main thread samples under
 *              UiPen::draw_circle, nine tenths of them inside Godot. Godot 4.5.2 lays an antialiased circle as two
 *              polygon commands and a ring as an antialiased polyline, and RendererCanvasRenderRD::request_polygon
 *              creates a vertex and an index buffer on the GPU for each polygon command, in every frame the canvas is
 *              drawn anew (renderer_canvas_render_rd.cpp lines 301 and 319). A mesh command
 *              (canvas_item_add_mesh) creates none: it names a mesh that stands, its transform and its modulate.
 *              UiPenDiscs keeps one mesh per size, laid by godot_hud_ui_pen_disc_pure.cpp around the origin in screen
 *              pixels, the same triangles and coverage as Godot's; the pen moves it to the circle's middle and tints it
 *              with the circle's colour.
 *
 *              A mesh no draw asked for in GODOT_PEN_DISC_IDLE_FRAMES frames is freed by sweep, once a frame, so a
 *              size that came and went (a growing pulse) does not stay; the store holds what the HUD draws now.
 *              The HUD state holds the store between frames (VivariumHudState::hud_discs_), since a pen lives for one
 *              draw only.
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

#include <godot_cpp/variant/rid.hpp>

#include <cstdint>
#include <unordered_map>

namespace ase::adp::godot {

/** The kept meshes of the discs and rings the HUD's pens draw, one per size, freed after they stood idle. */
class UiPenDiscs {
public:
    UiPenDiscs() = default;
    UiPenDiscs(const UiPenDiscs&) = delete;
    UiPenDiscs& operator=(const UiPenDiscs&) = delete;

    /** The mesh of the filled antialiased disc of `radius` screen pixels around the origin, laid on its first ask. */
    ::godot::RID disc(float radius);

    /** The mesh of the antialiased ring of `radius` drawn with a line of `width` screen pixels, laid on its first ask. */
    ::godot::RID ring(float radius, float width);

    /** One frame on: every mesh no draw asked for in GODOT_PEN_DISC_IDLE_FRAMES frames is freed. */
    void sweep();

    /**
     * Every mesh freed while the rendering server still stands: VivariumView::exit_tree calls it beside end_camp.
     * Freed in ~VivariumView instead, a mesh would go on a server Godot had already torn down, the signal 11 of
     * F1582; so the store frees nothing on its own destruction.
     */
    void clear();

    /** The meshes standing now, for the frame line's count. */
    uint64_t kept() const { return static_cast<uint64_t>(kept_.size()); }

private:
    struct Kept {
        ::godot::RID mesh;   // the mesh on the rendering server
        uint64_t asked = 0;  // the frame of the last draw that asked for it
    };

    /** The mesh under `key`, laid from `radius` and `width` (below 0: a filled disc) when it stands not yet. */
    ::godot::RID keep(uint64_t key, float radius, float width);

    std::unordered_map<uint64_t, Kept> kept_;
    uint64_t frame_ = 0;
};

}  // namespace ase::adp::godot
