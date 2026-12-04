#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI STROKE
 *
 * @file        godot_hud_ui_stroke.hpp
 * @brief       A polyline stroked as the browser strokes a path with stroke-linejoin round: one mesh in screen pixels
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.3, survival rows U01 to U08 (L() of
 *              VIVARIUM_PHASE_08_SURVIVAL_HUD_V1 with stroke-linecap round and stroke-linejoin round, GL.health with
 *              stroke-linejoin round, GL.air and GL.smoke with stroke-linecap round).
 *
 *              Godot's polyline averages the normals at every knee: a sharp knee pinches and its outer corner is
 *              cut flat, where the browser's round join lays a disc of the width around the knee. ui_stroke lays the
 *              whole stroke as ONE mesh of triangles in screen pixels (canvas_item_add_triangle_array):
 *                core      along each segment half the core width to each side (pen_core of the width)
 *                knee      round around the outer side, divided as the pen divides an arc
 *                          (GODOT_PEN_SEGMENT_PX); the inner sides meet in one point, the fan of the outer side
 *                          laid from it
 *                end       an open stroke ends in a half disc around its end point (stroke-linecap round); a
 *                          stroke of no length is the disc of its width
 *                feather   a band of pen_feather along the whole outline, full colour at the core and
 *                          transparent at its end: the coverage of the pen's polyline (COVERAGE)
 *              No piece covers another, so a translucent ink (OVERLAY_INK at 0.9, OVERLAY_INK_FAINT at 0.3) stays
 *              one layer deep. A knee whose inner sides cannot meet within half of each segment (a hairpin, a stub)
 *              lays both segments to the knee and the outer fan from the knee itself: there the two bodies overlap,
 *              as they do in the browser's shape.
 *
 *              The mesh goes onto the pen's canvas item under the inverse of screen(); the frame the caller set is
 *              set again after it, so the next shape of the caller lies where it did. The pieces are laid by
 *              stroke_lay (stroke/godot_stroke_mesh.hpp), which carries no Godot type, so a host test holds the mesh
 *              against the bound its arrays are sized to (T0357); its measures stand in stroke/types.hpp.
 *
 *              MANY RUNS ARE ONE MESH (ui_strokes, B2005). Every triangle array is one polygon command, and the canvas
 *              renderer creates a vertex and an index buffer on the GPU for each one in every frame. The ground
 *              lattice handed each of its runs to Godot's polyline, one command per run, 62.1 percent of the samples
 *              under UiPen::draw_polyline on the VM100 walk (data/probes/runs/b1754_poly_callers_06351_1204.txt).
 *              ui_strokes lays every run of a batch with stroke_lay into one mesh, each run with its own ink and
 *              width, and hands it as one triangle array; ui_stroke is the batch of one run. An open run marked butt
 *              ends as the browser's butt end, as the pen's own polyline ends after trim_run (P0768): each end moves
 *              in along its segment by half the feather (butt_ends), and stroke_lay lays it without a round piece,
 *              the core to the moved point and the feather a whole feather on, so the feather lies centred on the
 *              point given. A run with an ink per point (colors) colours every corner with the ink of the point it
 *              was laid around, so the ink runs from point to point as Godot's polyline with a colour per point
 *              draws it (B2017); a run whose colors do not match its points lays nothing, as the pen refuses it.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    B0678
 * @created     2026-11-21
 * @modified    2026-12-04
 * @version     00.00.21.00024 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>

#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <vector>

namespace ase::adp::godot {

/** One run of a batch for ui_strokes: its points in the units of the batch's frame, its ink and its width. */
struct UiStrokeRun {
    ::godot::PackedVector2Array points;  // the polyline, units of the frame
    ::godot::Color color;                // its ink, where it carries no ink per point
    ::godot::PackedColorArray colors;    // an ink per point, as many as points; empty: every point in color (B2017)
    double width = 0.0;                  // its width in the units of the frame; a run under the core's floor lays nothing
    bool closed = false;                 // runs back onto its first point
    bool butt = false;                   // an open run ends as the browser's stroke-linecap butt, no round piece, its feather centred on each end point (P0768)
};

/**
 * Every run of `runs` in the units of `frame` stroked as ui_stroke strokes one, all in ONE mesh and one triangle
 * array on the pen's canvas item. A run without points or without a core lays nothing; a batch that lays nothing hands
 * nothing to the canvas.
 */
void ui_strokes(UiPen& canvas, const ::godot::Transform2D& frame, const std::vector<UiStrokeRun>& runs);

/** The mesh of one batch in screen pixels, as ui_strokes_lay laid it: kept by a caller whose runs stand (P0788). */
struct UiStrokeBatch {
    ::godot::PackedInt32Array indices;   // three per triangle, into corners
    ::godot::PackedVector2Array corners;  // every corner in screen pixels
    ::godot::PackedColorArray colors;     // every corner's tinted ink with its feather's share in alpha
};

/**
 * The batch `runs` under `frame` laid into `batch` as ui_strokes lays it, tinted with the pen's tint of this call,
 * nothing drawn. A batch that lays nothing leaves `batch` empty.
 */
void ui_strokes_lay(UiPen& canvas, const ::godot::Transform2D& frame, const std::vector<UiStrokeRun>& runs,
                    UiStrokeBatch& batch);

/**
 * `batch` handed to the pen's canvas item as one triangle array under the inverse of screen(), then `frame` set again;
 * an empty batch hands nothing. The screen it was laid under is the caller's to keep: a kept batch stands where it
 * was laid (P0788).
 */
void ui_strokes_hand(UiPen& canvas, const ::godot::Transform2D& frame, const UiStrokeBatch& batch);

/**
 * The polyline `points` in the units of `frame` stroked at `width` in `color` with stroke-linejoin round and, when it
 * is open, stroke-linecap round; a closed one runs back onto its first point. A width below 0 is the canvas's
 * hairline, drawn as the pen draws it.
 */
void ui_stroke(UiPen& canvas, const ::godot::Transform2D& frame, const ::godot::PackedVector2Array& points,
               bool closed, const ::godot::Color& color, double width);

}  // namespace ase::adp::godot
