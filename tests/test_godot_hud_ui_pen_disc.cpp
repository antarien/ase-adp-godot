/**
 * ASE ADAPTER TESTS - THE KEPT DISCS AND RINGS OF THE HUD PEN, WITHOUT GODOT
 *
 * @file        test_godot_hud_ui_pen_disc.cpp
 * @design      DSGN_067
 * @brief       Holds the triangles of a kept disc and ring to the ones Godot 4.5.2 lays for an antialiased circle
 * @description B1754, host test ase-adp-godot-pendisc-test. The pen hands a kept mesh per circle size instead of
 *              Godot's polygon commands, which create a GPU buffer each in every frame; the mesh must cover what
 *              Godot's circle covered. Cases: a disc is a fan of 64 sides at full coverage to its radius and a feather
 *              of GODOT_PEN_FEATHER_PX outside it, transparent at its edge; under a diameter of 1 the feather shrinks
 *              by the radius; a ring is a core of full coverage between its two edges with a feather outside each,
 *              shrunk by the width under a width of 1; a line as wide as the diameter fills the disc of the radius
 *              plus half the width; every index names a corner; sizes closer than one step share a key, a disc and a
 *              ring of one radius never do, and two widths one step apart never do.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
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

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_ui_pen_disc_pure.hpp>
#include <ase/adp/godot/pen/types.hpp>

#include <cmath>
#include <cstdint>

namespace ase::adp::godot {

namespace {

constexpr float kNear = 1.0e-4f;

/** The distance of a corner from the origin. */
float distance_of(const PenDiscCorner& corner) {
    return std::sqrt(corner.x * corner.x + corner.y * corner.y);
}

/** Every corner from `first` on for one round of sides stands at `radius` with coverage `alpha`. */
void hold_round(const PenDiscMesh& mesh, int32_t first, float radius, float alpha) {
    for (int32_t side = 0; side < GODOT_PEN_DISC_SEGMENTS; ++side) {
        const PenDiscCorner& corner = mesh.corners[static_cast<size_t>(first + side)];
        CHECK(distance_of(corner) == doctest::Approx(radius).epsilon(kNear));
        CHECK(corner.alpha == doctest::Approx(alpha));
    }
}

/** Every index names a corner of the mesh, three to a triangle. */
void hold_indices(const PenDiscMesh& mesh) {
    CHECK(mesh.indices.size() % 3u == 0u);
    for (const int32_t index : mesh.indices) {
        CHECK(index >= 0);
        CHECK(static_cast<size_t>(index) < mesh.corners.size());
    }
}

}  // namespace

TEST_CASE("usecase:101440: a kept disc is Godot's fan to its radius and its feather beyond it") {
    PenDiscMesh mesh;
    pen_disc_lay(5.0f, mesh);
    REQUIRE(mesh.corners.size() == static_cast<size_t>(2 * GODOT_PEN_DISC_SEGMENTS + 1));
    CHECK(mesh.indices.size() == static_cast<size_t>(GODOT_PEN_DISC_SEGMENTS * 3 + GODOT_PEN_DISC_SEGMENTS * 6));
    hold_round(mesh, 0, 5.0f, 1.0f);
    const PenDiscCorner& centre = mesh.corners[static_cast<size_t>(GODOT_PEN_DISC_SEGMENTS)];
    CHECK(distance_of(centre) == doctest::Approx(0.0f));
    CHECK(centre.alpha == doctest::Approx(1.0f));
    hold_round(mesh, GODOT_PEN_DISC_SEGMENTS + 1, 5.0f + GODOT_PEN_FEATHER_PX, 0.0f);
    hold_indices(mesh);
}

TEST_CASE("usecase:101440: under a diameter of 1 the disc's feather shrinks by its radius, as Godot's") {
    CHECK(pen_disc_feather(0.3f) == doctest::Approx(GODOT_PEN_FEATHER_PX * 0.3f));
    CHECK(pen_disc_feather(0.5f) == doctest::Approx(GODOT_PEN_FEATHER_PX));
    CHECK(pen_disc_feather(4.0f) == doctest::Approx(GODOT_PEN_FEATHER_PX));
    PenDiscMesh mesh;
    pen_disc_lay(0.3f, mesh);
    hold_round(mesh, GODOT_PEN_DISC_SEGMENTS + 1, 0.3f + GODOT_PEN_FEATHER_PX * 0.3f, 0.0f);
}

TEST_CASE("usecase:101440: a kept ring is a core between its edges with a feather outside each") {
    PenDiscMesh mesh;
    pen_ring_lay(6.0f, 1.5f, mesh);
    REQUIRE(mesh.corners.size() == static_cast<size_t>(4 * GODOT_PEN_DISC_SEGMENTS));
    CHECK(mesh.indices.size() == static_cast<size_t>(3 * GODOT_PEN_DISC_SEGMENTS * 6));
    hold_round(mesh, 0, 6.0f - 0.75f - GODOT_PEN_FEATHER_PX, 0.0f);
    hold_round(mesh, GODOT_PEN_DISC_SEGMENTS, 6.0f - 0.75f, 1.0f);
    hold_round(mesh, 2 * GODOT_PEN_DISC_SEGMENTS, 6.0f + 0.75f, 1.0f);
    hold_round(mesh, 3 * GODOT_PEN_DISC_SEGMENTS, 6.0f + 0.75f + GODOT_PEN_FEATHER_PX, 0.0f);
    hold_indices(mesh);
}

TEST_CASE("usecase:101440: under a width of 1 the ring's feather shrinks by its width, as a polyline's") {
    CHECK(pen_ring_feather(0.5f) == doctest::Approx(GODOT_PEN_FEATHER_PX * 0.5f));
    CHECK(pen_ring_feather(1.0f) == doctest::Approx(GODOT_PEN_FEATHER_PX));
    PenDiscMesh mesh;
    pen_ring_lay(4.0f, 0.5f, mesh);
    hold_round(mesh, 3 * GODOT_PEN_DISC_SEGMENTS, 4.0f + 0.25f + GODOT_PEN_FEATHER_PX * 0.5f, 0.0f);
}

TEST_CASE("usecase:101440: a line as wide as the diameter fills the disc of the radius plus half the width") {
    PenDiscMesh ring;
    pen_ring_lay(1.0f, 2.0f, ring);
    PenDiscMesh disc;
    pen_disc_lay(2.0f, disc);
    REQUIRE(ring.corners.size() == disc.corners.size());
    hold_round(ring, 0, 2.0f, 1.0f);
    hold_round(ring, GODOT_PEN_DISC_SEGMENTS + 1, 2.0f + GODOT_PEN_FEATHER_PX, 0.0f);
}

TEST_CASE("usecase:101440: the key of a kept mesh tells every drawn size apart and only those") {
    const float step = 1.0f / GODOT_PEN_DISC_STEPS_PX;
    CHECK(pen_disc_key(5.0f, -1.0f) == pen_disc_key(5.0f + step * 0.25f, -1.0f));
    CHECK(pen_disc_key(5.0f, -1.0f) != pen_disc_key(5.0f + step, -1.0f));
    CHECK(pen_disc_key(5.0f, -1.0f) != pen_disc_key(5.0f, 1.0f));
    // two widths one step apart, the odd and the even step, each name a mesh of their own
    CHECK(pen_disc_key(5.0f, 2.0f) != pen_disc_key(5.0f, 2.0f + step));
    CHECK(pen_disc_key(5.0f, 0.0f) != pen_disc_key(5.0f, -1.0f));
}

}  // namespace ase::adp::godot
