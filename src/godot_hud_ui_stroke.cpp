/**
 * ASE GODOT ADAPTER - HUD UI STROKE
 *
 * @file        godot_hud_ui_stroke.cpp
 * @brief       A polyline stroked as the browser strokes a path with stroke-linejoin round: one mesh in screen pixels
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.3, see godot_hud_ui_stroke.hpp. The pieces of the mesh are
 *              laid by stroke_lay (stroke/godot_stroke_mesh.cpp) without a Godot type; this unit places the run in
 *              screen pixels, sizes the arrays once by stroke_bound and hands the mesh to the canvas (P0692, T0357).
 *              ui_strokes lays every run of a batch into the same mesh, one triangle array per batch (B2005).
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

#include <ase/adp/godot/godot_hud_ui_stroke.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_cover.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/adp/godot/stroke/godot_stroke_mesh.hpp>
#include <ase/adp/godot/stroke/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

namespace {

// THE BROWSER'S BUTT END (stroke-linecap butt, P0768), as trim_run lays it for the pen's polyline. stroke_lay's butt
// end (butt_end) lays the core to the end point and the feather a whole feather past it, as Godot ends a polyline;
// half of that feather is coverage the browser's butt end lacks. Each end moves in along its segment by
// GODOT_STROKE_BUTT_FEATHER_SHARE of the feather first, so the feather lies centred on the point given; an end whose
// segment is no longer than that (than both shares on a run of two points, whose ends share the one segment) stays.
// Both ends are read before either moves.
void butt_ends(UiStrokePoint* run, int64_t count, float feather) {
    const float cut = feather * GODOT_STROKE_BUTT_FEATHER_SHARE;
    const float room = count == 2 ? cut + cut : cut;
    const auto pull = [cut, room](UiStrokePoint& end, const UiStrokePoint& toward) {
        const float dx = toward.x - end.x;
        const float dy = toward.y - end.y;
        const float length = ase::math::sqrt(dx * dx + dy * dy);
        if (!(length > room)) {
            return;
        }
        const float share = cut / length;
        end.x += dx * share;
        end.y += dy * share;
    };
    const UiStrokePoint head = run[0];
    const UiStrokePoint tail = run[count - 1];
    pull(run[0], count == 2 ? tail : run[1]);
    pull(run[count - 1], count == 2 ? head : run[count - 2]);
}

}  // namespace

void ui_stroke(UiPen& canvas, const ::godot::Transform2D& frame, const ::godot::PackedVector2Array& points,
               bool closed, const ::godot::Color& color, double width) {
    if (points.is_empty()) {
        return;
    }
    if (width < 0.0) {
        canvas.draw_set_transform_matrix(frame);
        ::godot::PackedVector2Array run = points;
        if (closed) {
            run.push_back(points[0]);
        }
        canvas.draw_polyline(run, color, static_cast<float>(width));
        return;
    }
    // The batch of one run: ui_strokes lays it into the mesh and hands it as one triangle array (B2005).
    ui_strokes(canvas, frame, std::vector<UiStrokeRun>{UiStrokeRun{points, color, ::godot::PackedColorArray(), width, closed}});
}

void ui_strokes(UiPen& canvas, const ::godot::Transform2D& frame, const std::vector<UiStrokeRun>& runs) {
    UiStrokeBatch batch;
    ui_strokes_lay(canvas, frame, runs, batch);
    if (batch.corners.is_empty()) {
        return;
    }
    ui_strokes_hand(canvas, frame, batch);
}

void ui_strokes_lay(UiPen& canvas, const ::godot::Transform2D& frame, const std::vector<UiStrokeRun>& runs,
                    UiStrokeBatch& batch) {
    batch.indices.clear();
    batch.corners.clear();
    batch.colors.clear();
    const ::godot::Transform2D screen = canvas.screen();
    const ::godot::Transform2D device = screen * frame;
    const float scale = ase::math::sqrt(ase::math::abs(device.columns[0].cross(device.columns[1])));

    // Every run in screen pixels through one read pointer, one after another in `placed`; stroke_run leaves out a
    // point on the one before it and, on a closed run, the end that lies on its first point. Per run that lays a
    // core: where its points begin, how many stand, its half core and its feather's reach.
    std::vector<UiStrokePoint> placed;
    std::vector<int32_t> kept;          // per placed point the given point of its run it is (stroke_run)
    std::vector<::godot::Color> inks;   // per placed point its tinted ink
    std::vector<size_t> taken;
    std::vector<size_t> starts;
    std::vector<int64_t> counts;
    std::vector<float> halves;
    std::vector<float> reaches;
    UiStrokeSize bound;
    for (size_t at = 0; at < runs.size(); ++at) {
        const UiStrokeRun& given_run = runs[at];
        const int64_t given = given_run.points.size();
        if (given == 0 || given_run.width < 0.0 || (!given_run.colors.is_empty() && given_run.colors.size() != given)) {
            continue;
        }
        const float core = pen_core(static_cast<float>(given_run.width) * scale);
        if (!(core > 0.0f)) {
            continue;
        }
        const float half = core * GODOT_HALF;
        const float reach = half + pen_feather(core);
        const size_t start = placed.size();
        placed.resize(start + static_cast<size_t>(given));
        const ::godot::Vector2* source = given_run.points.ptr();
        for (int64_t index = 0; index < given; ++index) {
            const ::godot::Vector2 point = device.xform(source[index]);
            placed[start + static_cast<size_t>(index)] = UiStrokePoint{point.x, point.y};
        }
        kept.resize(start + static_cast<size_t>(given));
        const int64_t count = stroke_run(placed.data() + start, given, given_run.closed, kept.data() + start);
        placed.resize(start + static_cast<size_t>(count));
        kept.resize(start + static_cast<size_t>(count));
        // Every kept point's ink, tinted once: the ink of the given point it is where the run carries one per point,
        // else the run's.
        const bool per_point = !given_run.colors.is_empty();
        const ::godot::Color* inked = given_run.colors.ptr();
        inks.resize(start + static_cast<size_t>(count));
        for (int64_t index = 0; index < count; ++index) {
            const size_t at_point = start + static_cast<size_t>(index);
            inks[at_point] = canvas.tinted(per_point ? inked[kept[at_point]] : given_run.color);
        }
        if (given_run.butt && !given_run.closed && count > 1) {
            butt_ends(placed.data() + start, count, reach - half);
        }
        const UiStrokeSize size = stroke_bound(count, given_run.closed, given_run.butt, reach);
        bound.corners += size.corners;
        bound.indices += size.indices;
        taken.push_back(at);
        starts.push_back(start);
        counts.push_back(count);
        halves.push_back(half);
        reaches.push_back(reach);
    }
    if (taken.empty()) {
        return;
    }

    // The arrays sized once for the most the batch can lay, written through their pointers and cut to what was laid;
    // stroke_lay lays each run from the counts the run before it left, its indices pointing at its own corners.
    std::vector<UiStrokePoint> corners(static_cast<size_t>(bound.corners));
    std::vector<float> opacity(static_cast<size_t>(bound.corners));
    std::vector<int32_t> sources(static_cast<size_t>(bound.corners));
    std::vector<int32_t> ends(taken.size());
    ::godot::PackedInt32Array& index_array = batch.indices;
    index_array.resize(bound.indices);
    UiStrokeMesh mesh;
    mesh.corners = corners.data();
    mesh.opacity = opacity.data();
    mesh.sources = sources.data();
    mesh.indices = index_array.ptrw();
    for (size_t index = 0; index < taken.size(); ++index) {
        stroke_lay(placed.data() + starts[index], counts[index], runs[taken[index]].closed, runs[taken[index]].butt,
                   halves[index], reaches[index], mesh);
        ends[index] = mesh.laid;
    }
    index_array.resize(mesh.filled);

    // Every corner in the ink of the point it was laid around, its alpha the ink's times the share stroke_lay gave it:
    // full at the core, clear at the feather's end.
    ::godot::PackedVector2Array& mesh_array = batch.corners;
    ::godot::PackedColorArray& color_array = batch.colors;
    mesh_array.resize(mesh.laid);
    color_array.resize(mesh.laid);
    ::godot::Vector2* placing = mesh_array.ptrw();
    ::godot::Color* tinting = color_array.ptrw();
    int32_t first = 0;
    for (size_t run = 0; run < taken.size(); ++run) {
        for (int32_t index = first; index < ends[run]; ++index) {
            const ::godot::Color& shade = inks[starts[run] + static_cast<size_t>(sources[static_cast<size_t>(index)])];
            const UiStrokePoint& corner = corners[static_cast<size_t>(index)];
            placing[index] = ::godot::Vector2(corner.x, corner.y);
            tinting[index] = shade;
            tinting[index].a = shade.a * opacity[static_cast<size_t>(index)];
        }
        first = ends[run];
    }
}

void ui_strokes_hand(UiPen& canvas, const ::godot::Transform2D& frame, const UiStrokeBatch& batch) {
    if (batch.corners.is_empty()) {
        return;
    }
    // The mesh lies in screen pixels: the canvas under the inverse of screen(), then the caller's frame again.
    canvas.draw_set_transform_matrix(canvas.screen().affine_inverse());
    canvas.cover(batch.corners);  // the mesh's reach joins the debug view's tally of this layer (EXT_2 U.0, T02)
    const ::godot::RID item = canvas.get_canvas_item();
    ::godot::RenderingServer::get_singleton()->canvas_item_add_triangle_array(item, batch.indices, batch.corners,
                                                                              batch.colors);
    canvas.draw_set_transform_matrix(frame);
}

}  // namespace ase::adp::godot
