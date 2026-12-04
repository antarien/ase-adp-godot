#pragma once

/**
 * ASE GODOT ADAPTER - HUD PEN RIMS
 *
 * @file        godot_hud_ui_pen_rims.hpp
 * @brief       UiPenRims: the drawn-in pieces of every opaque outline the pen fills, kept between HUD draws
 * @description B1754: perf of the VM100 walk on v00.127.01.06351 put 488 of the 7865 main thread samples under
 *              UiPen::fill_rimmed, 41.6 percent of them in Geometry2D::offset_polygon
 *              (data/probes/runs/b1754_poly_split_06351_1204.txt). fill_rimmed draws an opaque polygon in by half its
 *              rim and feather and lays a rim along the result; the same outline gives the same pieces in every draw,
 *              and most outlines of the HUD stand still from one draw to the next. UiPenRims keeps the pieces of each
 *              outline and the closed run of each piece, the rim's polyline, under a key over its corners and its
 *              inset, and lays them by offset_polygon only on the first ask. A hit compares the corners themselves,
 *              so two outlines that share a key never share a rim.
 *
 *              A rim last asked GODOT_PEN_RIM_IDLE_FRAMES HUD draws ago or earlier goes at sweep, once a draw before the
 *              pens fill: an outline that moves gives new corners in every draw, and after the fill of a draw at most
 *              GODOT_PEN_RIM_IDLE_FRAMES of its rims stand, the one of the draw before and its own. The HUD state holds the
 *              store between draws (VivariumHudState::hud_rims_), since a pen lives for one draw only; exit_tree
 *              empties it beside the kept discs, so no Godot array of it outlives the view's Godot side.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-04
 * @modified    2026-12-04
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <godot_cpp/variant/packed_vector2_array.hpp>

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace ase::adp::godot {

/** The drawn-in outline of one opaque polygon as fill_rimmed lays it. */
struct UiPenRim {
    bool whole = false;                                // offset_polygon laid no piece: the polygon is thinner than its rim and draws as given
    std::vector<::godot::PackedVector2Array> pieces;   // the drawn-in pieces of three corners or more, each filled
    std::vector<::godot::PackedVector2Array> runs;     // each piece closed by its first corner: the rim's polyline
};

/** The rims of the opaque polygons the HUD's pens fill, one per outline and inset, gone after they stood idle. */
class UiPenRims {
public:
    UiPenRims() = default;
    UiPenRims(const UiPenRims&) = delete;
    UiPenRims& operator=(const UiPenRims&) = delete;

    /**
     * The rim of the outline `drawn` (screen pixels) drawn in by `inset`, laid by offset_polygon when these corners
     * and this inset stand not yet. The reference holds until the next call of rim, sweep or clear.
     */
    const UiPenRim& rim(const ::godot::PackedVector2Array& drawn, float inset);

    /** One HUD draw on: every rim last asked GODOT_PEN_RIM_IDLE_FRAMES draws ago or earlier goes. */
    void sweep();

    /** Every rim gone: VivariumView::exit_tree calls it beside the kept discs' clear (F1582). */
    void clear();

    /** The rims standing now. */
    uint64_t kept() const { return static_cast<uint64_t>(kept_.size()); }

private:
    struct Kept {
        ::godot::PackedVector2Array drawn;  // the outline the rim was laid from, compared on every hit
        float inset = 0.0f;                 // the inset it was drawn in by
        UiPenRim rim;                       // its pieces and runs
        uint64_t asked = 0;                 // the HUD draw of the last fill that asked for it
    };

    std::unordered_map<uint64_t, Kept> kept_;
    uint64_t frame_ = 0;
};

}  // namespace ase::adp::godot
