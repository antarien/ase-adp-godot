/**
 * ASE ADAPTER TESTS - THE MESH OF A ROUND-JOINED STROKE AGAINST ITS BOUND WITHOUT GODOT
 *
 * @file        test_godot_stroke_mesh.cpp
 * @design      DSGN_067
 * @brief       Pins that stroke_lay never lays more corners or indices than stroke_bound sizes the arrays to
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.3, ui_stroke (godot_hud_ui_stroke.hpp, P0692, T0357):
 *              ui_stroke sizes its arrays once by stroke_bound and lets stroke_lay write through their pointers, so a
 *              bound too small writes past the end. For an open run, a closed ring, a run of one point, a hairpin, a
 *              thick zigzag and a closed run whose end lies on its first point, every case holds: the corners and
 *              indices laid stay within the bound, the indices come in threes and each names a laid corner, and every
 *              corner carries the core or the feather share of the ink's alpha. stroke_run leaves out repeated points
 *              and the closing point of a closed run.
 *
 *              THE BUTT END (B2005, P0768). An open run with butt ends lays no round piece: its core stops on the end
 *              point and its feather runs a whole feather past it, as Godot ends a polyline (ui_strokes moves the
 *              point in by half the feather before, as trim_run does). The test holds the corners of a straight butt
 *              run to exactly that reach, against the round run of the same points, whose end reaches the whole
 *              feather's end past the point; a butt run of one point lays nothing.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    T0357, B2005
 * @created     2026-11-23
 * @modified    2026-12-04
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/stroke/godot_stroke_mesh.hpp>
#include <ase/adp/godot/stroke/types.hpp>

#include <cstddef>
#include <cstdint>
#include <vector>

using ase::adp::godot::GODOT_STROKE_CORE_OPACITY;
using ase::adp::godot::GODOT_STROKE_FEATHER_OPACITY;
using ase::adp::godot::stroke_bound;
using ase::adp::godot::stroke_lay;
using ase::adp::godot::stroke_run;
using ase::adp::godot::UiStrokeMesh;
using ase::adp::godot::UiStrokePoint;
using ase::adp::godot::UiStrokeSize;

namespace {

constexpr float TEST_HALF_THIN = 0.75f;   // half the core of a thin HUD line, screen pixels
constexpr float TEST_REACH_THIN = 1.75f;  // its feather's end
constexpr float TEST_HALF_THICK = 18.0f;  // half the core of a thick stroke, screen pixels: many fan steps
constexpr float TEST_REACH_THICK = 19.0f; // its feather's end
constexpr float TEST_RUN_END = 40.0f;     // the end point of the straight runs along x, screen pixels
constexpr float TEST_EPS_PX = 1.0e-3f;    // screen-pixel tolerance of a corner's place

// The mesh of `points` stroked at `half` and `reach`, its open ends `butt` or round, laid into arrays sized by the
// bound, and the checks every mesh holds. Hands back what was laid.
UiStrokeSize stroke_checked(std::vector<UiStrokePoint> points, bool closed, bool butt, float half, float reach) {
    std::vector<int32_t> kept(points.size());
    const int64_t count = stroke_run(points.data(), static_cast<int64_t>(points.size()), closed, kept.data());
    const UiStrokeSize bound = stroke_bound(count, closed, butt, reach);
    std::vector<UiStrokePoint> corners(static_cast<size_t>(bound.corners));
    std::vector<float> opacity(static_cast<size_t>(bound.corners));
    std::vector<int32_t> indices(static_cast<size_t>(bound.indices));
    std::vector<int32_t> sources(static_cast<size_t>(bound.corners));
    UiStrokeMesh mesh;
    mesh.corners = corners.data();
    mesh.opacity = opacity.data();
    mesh.sources = sources.data();
    mesh.indices = indices.data();
    stroke_lay(points.data(), count, closed, butt, half, reach, mesh);

    CHECK(mesh.laid > 0);
    // Every corner names a point of the run, and every kept point a given one, in order (B2017).
    for (int32_t index = 0; index < mesh.laid; ++index) {
        CHECK(sources[static_cast<size_t>(index)] >= 0);
        CHECK(sources[static_cast<size_t>(index)] < count);
    }
    for (int64_t index = 1; index < count; ++index) {
        CHECK(kept[static_cast<size_t>(index)] > kept[static_cast<size_t>(index - 1)]);
    }
    CHECK(mesh.filled > 0);
    CHECK(static_cast<int64_t>(mesh.laid) <= bound.corners);
    CHECK(mesh.filled <= bound.indices);
    CHECK(mesh.filled % 3 == 0);
    for (int64_t index = 0; index < mesh.filled; ++index) {
        const int32_t corner = indices[static_cast<size_t>(index)];
        CHECK(corner >= 0);
        CHECK(corner < mesh.laid);
    }
    for (int32_t index = 0; index < mesh.laid; ++index) {
        const float share = opacity[static_cast<size_t>(index)];
        CHECK((share == GODOT_STROKE_CORE_OPACITY || share == GODOT_STROKE_FEATHER_OPACITY));
    }
    UiStrokeSize laid;
    laid.corners = mesh.laid;
    laid.indices = mesh.filled;
    return laid;
}

// The nearest and farthest x the corners of a straight run from 0 to TEST_RUN_END reach, every corner in `near` and
// `far` and the core corners in `core_near` and `core_far`, its ends `butt` or round.
void reach_along_x(bool butt, float half, float reach, float& near, float& far, float& core_near, float& core_far) {
    std::vector<UiStrokePoint> points{{0.0f, 0.0f}, {TEST_RUN_END, 0.0f}};
    std::vector<int32_t> kept(points.size());
    const int64_t count = stroke_run(points.data(), static_cast<int64_t>(points.size()), false, kept.data());
    const UiStrokeSize bound = stroke_bound(count, false, butt, reach);
    std::vector<UiStrokePoint> laid_corners(static_cast<size_t>(bound.corners));
    std::vector<float> laid_opacity(static_cast<size_t>(bound.corners));
    std::vector<int32_t> laid_sources(static_cast<size_t>(bound.corners));
    std::vector<int32_t> laid_indices(static_cast<size_t>(bound.indices));
    UiStrokeMesh mesh;
    mesh.corners = laid_corners.data();
    mesh.opacity = laid_opacity.data();
    mesh.sources = laid_sources.data();
    mesh.indices = laid_indices.data();
    stroke_lay(points.data(), count, false, butt, half, reach, mesh);
    REQUIRE(mesh.laid > 0);
    near = laid_corners[0].x;
    far = laid_corners[0].x;
    core_near = TEST_RUN_END;
    core_far = 0.0f;
    for (int32_t index = 0; index < mesh.laid; ++index) {
        const float x = laid_corners[static_cast<size_t>(index)].x;
        near = x < near ? x : near;
        far = x > far ? x : far;
        if (laid_opacity[static_cast<size_t>(index)] == GODOT_STROKE_CORE_OPACITY) {
            core_near = x < core_near ? x : core_near;
            core_far = x > core_far ? x : core_far;
        }
    }
}

// What stroke_lay lays for a run of the one point `at`, its end `butt` or round, in corners.
int32_t corners_of_point(const UiStrokePoint& at, bool butt) {
    std::vector<UiStrokePoint> points{at};
    const UiStrokeSize bound = stroke_bound(1, false, butt, TEST_REACH_THIN);
    std::vector<UiStrokePoint> laid_corners(static_cast<size_t>(bound.corners));
    std::vector<float> laid_opacity(static_cast<size_t>(bound.corners));
    std::vector<int32_t> laid_sources(static_cast<size_t>(bound.corners));
    std::vector<int32_t> laid_indices(static_cast<size_t>(bound.indices));
    UiStrokeMesh mesh;
    mesh.corners = laid_corners.data();
    mesh.opacity = laid_opacity.data();
    mesh.sources = laid_sources.data();
    mesh.indices = laid_indices.data();
    stroke_lay(points.data(), 1, false, butt, TEST_HALF_THIN, TEST_REACH_THIN, mesh);
    CHECK(mesh.filled % 3 == 0);
    return mesh.laid;
}

}  // namespace

TEST_CASE("stroke_run leaves out repeated points and the closing point of a closed run") {
    std::vector<UiStrokePoint> open{{0.0f, 0.0f}, {0.0f, 0.0f}, {10.0f, 0.0f}, {10.0f, 0.0f}, {10.0f, 10.0f}};
    std::vector<int32_t> open_kept(open.size());
    CHECK(stroke_run(open.data(), static_cast<int64_t>(open.size()), false, open_kept.data()) == 3);
    CHECK(open[2].y == 10.0f);
    // The kept points name the given ones they are: the first of each repeat (B2017).
    CHECK(open_kept[0] == 0);
    CHECK(open_kept[1] == 2);
    CHECK(open_kept[2] == 4);

    std::vector<UiStrokePoint> closed{{0.0f, 0.0f}, {10.0f, 0.0f}, {10.0f, 10.0f}, {0.0f, 0.0f}};
    std::vector<int32_t> closed_kept(closed.size());
    CHECK(stroke_run(closed.data(), static_cast<int64_t>(closed.size()), true, closed_kept.data()) == 3);

    std::vector<UiStrokePoint> point{{4.0f, 4.0f}, {4.0f, 4.0f}};
    std::vector<int32_t> point_kept(point.size());
    CHECK(stroke_run(point.data(), static_cast<int64_t>(point.size()), true, point_kept.data()) == 1);
}

TEST_CASE("each corner names the point it is laid around: the ends their end points, a knee its own point") {
    std::vector<UiStrokePoint> points{{0.0f, 0.0f}, {TEST_RUN_END, 0.0f}, {TEST_RUN_END, TEST_RUN_END}};
    std::vector<int32_t> kept(points.size());
    const int64_t count = stroke_run(points.data(), static_cast<int64_t>(points.size()), false, kept.data());
    REQUIRE(count == 3);
    const UiStrokeSize bound = stroke_bound(count, false, true, TEST_REACH_THIN);
    std::vector<UiStrokePoint> laid_corners(static_cast<size_t>(bound.corners));
    std::vector<float> laid_opacity(static_cast<size_t>(bound.corners));
    std::vector<int32_t> laid_sources(static_cast<size_t>(bound.corners));
    std::vector<int32_t> laid_indices(static_cast<size_t>(bound.indices));
    UiStrokeMesh mesh;
    mesh.corners = laid_corners.data();
    mesh.opacity = laid_opacity.data();
    mesh.sources = laid_sources.data();
    mesh.indices = laid_indices.data();
    stroke_lay(points.data(), count, false, true, TEST_HALF_THIN, TEST_REACH_THIN, mesh);
    REQUIRE(mesh.laid > 0);
    // Every corner lies within the feather's reach of the point it names, and each point names some corner.
    int32_t named[3] = {0, 0, 0};
    for (int32_t index = 0; index < mesh.laid; ++index) {
        const int32_t at = laid_sources[static_cast<size_t>(index)];
        REQUIRE(at >= 0);
        REQUIRE(at < 3);
        ++named[at];
        const float dx = laid_corners[static_cast<size_t>(index)].x - points[static_cast<size_t>(at)].x;
        const float dy = laid_corners[static_cast<size_t>(index)].y - points[static_cast<size_t>(at)].y;
        CHECK(dx * dx + dy * dy <= 2.0f * TEST_REACH_THIN * TEST_REACH_THIN + TEST_EPS_PX);
    }
    CHECK(named[0] > 0);
    CHECK(named[1] > 0);
    CHECK(named[2] > 0);
}

TEST_CASE("a run of one point lays the disc of its width within the bound") {
    stroke_checked({{5.0f, 5.0f}}, false, false, TEST_HALF_THIN, TEST_REACH_THIN);
    stroke_checked({{5.0f, 5.0f}}, true, false, TEST_HALF_THICK, TEST_REACH_THICK);
}

TEST_CASE("an open run lays its round ends and knees within the bound") {
    stroke_checked({{0.0f, 0.0f}, {40.0f, 0.0f}}, false, false, TEST_HALF_THIN, TEST_REACH_THIN);
    stroke_checked({{0.0f, 0.0f}, {40.0f, 0.0f}, {40.0f, 40.0f}}, false, false, TEST_HALF_THIN, TEST_REACH_THIN);
    stroke_checked({{0.0f, 0.0f}, {40.0f, 0.0f}, {40.0f, 40.0f}}, false, false, TEST_HALF_THICK, TEST_REACH_THICK);
}

TEST_CASE("a closed ring lays one knee per corner within the bound") {
    stroke_checked({{0.0f, 0.0f}, {40.0f, 0.0f}, {40.0f, 40.0f}, {0.0f, 40.0f}}, true, false, TEST_HALF_THIN,
                   TEST_REACH_THIN);
    stroke_checked({{0.0f, 0.0f}, {40.0f, 0.0f}, {40.0f, 40.0f}, {0.0f, 40.0f}, {0.0f, 0.0f}}, true, false,
                   TEST_HALF_THICK, TEST_REACH_THICK);
    // A closed run of two points is stroked open, with its two round ends.
    stroke_checked({{0.0f, 0.0f}, {40.0f, 0.0f}}, true, false, TEST_HALF_THIN, TEST_REACH_THIN);
}

TEST_CASE("a hairpin turns its fan close to pi and stays within the bound") {
    const UiStrokeSize straight = stroke_checked({{0.0f, 0.0f}, {100.0f, 0.0f}, {200.0f, 0.0f}}, false, false,
                                                 TEST_HALF_THICK, TEST_REACH_THICK);
    const UiStrokeSize hairpin = stroke_checked({{0.0f, 0.0f}, {100.0f, 0.0f}, {0.0f, 0.5f}}, false, false,
                                                TEST_HALF_THICK, TEST_REACH_THICK);
    // Positive control: the knee of the hairpin lays a fan of many steps where the straight knee lays one.
    CHECK(hairpin.corners > straight.corners);
    CHECK(hairpin.indices > straight.indices);
}

TEST_CASE("a thick zigzag of many short segments stays within the bound") {
    std::vector<UiStrokePoint> zigzag;
    for (int32_t step = 0; step < 50; ++step) {
        zigzag.push_back(UiStrokePoint{static_cast<float>(step) * 3.0f, (step % 2 == 0) ? 0.0f : 30.0f});
    }
    stroke_checked(zigzag, false, false, TEST_HALF_THICK, TEST_REACH_THICK);
    stroke_checked(zigzag, true, false, TEST_HALF_THICK, TEST_REACH_THICK);
    stroke_checked(zigzag, false, true, TEST_HALF_THICK, TEST_REACH_THICK);
}

TEST_CASE("an open run with butt ends lays them within the bound") {
    stroke_checked({{0.0f, 0.0f}, {40.0f, 0.0f}}, false, true, TEST_HALF_THIN, TEST_REACH_THIN);
    stroke_checked({{0.0f, 0.0f}, {40.0f, 0.0f}, {40.0f, 40.0f}}, false, true, TEST_HALF_THICK, TEST_REACH_THICK);
    // A closed ring has no ends: butt changes nothing on it.
    stroke_checked({{0.0f, 0.0f}, {40.0f, 0.0f}, {40.0f, 40.0f}, {0.0f, 40.0f}}, true, true, TEST_HALF_THIN,
                   TEST_REACH_THIN);
}

TEST_CASE("a butt end stops its core on the end point and its feather one feather past it") {
    float near = 0.0f;
    float far = 0.0f;
    float core_near = 0.0f;
    float core_far = 0.0f;
    reach_along_x(true, TEST_HALF_THIN, TEST_REACH_THIN, near, far, core_near, core_far);
    const float feather = TEST_REACH_THIN - TEST_HALF_THIN;
    CHECK(core_near == doctest::Approx(0.0f).epsilon(TEST_EPS_PX));
    CHECK(core_far == doctest::Approx(TEST_RUN_END).epsilon(TEST_EPS_PX));
    CHECK(near == doctest::Approx(-feather).epsilon(TEST_EPS_PX));
    CHECK(far == doctest::Approx(TEST_RUN_END + feather).epsilon(TEST_EPS_PX));

    // Positive control: the round end of the same run lays its core and its feather past the point along its fan,
    // farther than the butt end on both counts.
    float round_near = 0.0f;
    float round_far = 0.0f;
    float round_core_near = 0.0f;
    float round_core_far = 0.0f;
    reach_along_x(false, TEST_HALF_THIN, TEST_REACH_THIN, round_near, round_far, round_core_near, round_core_far);
    CHECK(round_near < near - TEST_EPS_PX);
    CHECK(round_far > far + TEST_EPS_PX);
    CHECK(round_core_far > core_far + TEST_EPS_PX);
}

TEST_CASE("a butt run of one point lays nothing, as the browser strokes a subpath of no length") {
    CHECK(corners_of_point(UiStrokePoint{5.0f, 5.0f}, true) == 0);
    // Positive control: the round run of the same point lays its disc.
    CHECK(corners_of_point(UiStrokePoint{5.0f, 5.0f}, false) > 0);
}
