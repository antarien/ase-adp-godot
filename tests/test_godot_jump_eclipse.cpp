/**
 * ASE GODOT ADAPTER TESTS - THE LANDING OF AN ECLIPSE JUMP
 *
 * @file        test_godot_jump_eclipse.cpp
 * @design      DSGN_066
 * @brief       Pins how an eclipse jump lands: standing on its eclipse, searching on to ase-ephemeris' next prediction
 *              up to debug.eclipse_hops, or ending as no_eclipse
 * @description Host test ase-adp-godot-jumpeclipse-test. eclipse_jump_step (godot_vivarium_jump_eclipse_pure.cpp) is
 *              the decision VivariumView::follow_debug takes on the landing of an eclipse jump (D2256): a kind without
 *              an eclipse inside ase-ephemeris' horizon carries the end of the horizon, so the landing searches on by
 *              the prediction made at the new time. The sky views are laid by hand as the sky port carries them.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101120 - clock the growth cycle
 * @actor       Growth Clock Controller (GROWCLOCON)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_vivarium_jump_eclipse_pure.hpp>

namespace ase::adp::godot {

namespace {

// Solar range of the debug buttons: partial to total (ase-ephemeris ECLIPSE_SOLAR_PARTIAL..ECLIPSE_SOLAR_TOTAL).
constexpr uint8_t solar_low = 1u;
constexpr uint8_t solar_high = GODOT_ECLIPSE_SOLAR_MAX;
// Lunar range above the solar codes.
constexpr uint8_t lunar_low = GODOT_ECLIPSE_SOLAR_MAX + 1u;
constexpr uint8_t lunar_high = GODOT_ECLIPSE_SOLAR_MAX + 2u;

VivariumSkyView sky_with(uint32_t eclipses, double kind, uint32_t nexts, double next_solar, double next_lunar) {
    VivariumSkyView sky;
    sky.known = true;
    sky.eclipses = eclipses;
    sky.eclipse[0].kind = kind;
    sky.eclipse_nexts = nexts;
    sky.eclipse_next[0].next_solar = next_solar;
    sky.eclipse_next[0].next_lunar = next_lunar;
    return sky;
}

}  // namespace

TEST_CASE("an eclipse standing in the range is reached and searches no further") {
    const VivariumSkyView sky = sky_with(1u, static_cast<double>(solar_high), 1u, 500.0, 900.0);
    const EclipseJumpStep step = eclipse_jump_step(sky, solar_low, solar_high, 0u, 3u);
    CHECK(step.standing);
    CHECK_FALSE(step.search_on);
    CHECK(step.predicted_h == doctest::Approx(500.0));
}

TEST_CASE("without its eclipse the jump searches on to the solar prediction, then ends as no_eclipse") {
    const VivariumSkyView sky = sky_with(0u, 0.0, 1u, 500.0, 900.0);
    const EclipseJumpStep first = eclipse_jump_step(sky, solar_low, solar_high, 0u, 1u);
    CHECK_FALSE(first.standing);
    CHECK(first.search_on);
    CHECK(first.predicted_h == doctest::Approx(500.0));

    // The hops are spent: the same landing ends, noted as missed reason=no_eclipse.
    const EclipseJumpStep spent = eclipse_jump_step(sky, solar_low, solar_high, 1u, 1u);
    CHECK_FALSE(spent.standing);
    CHECK_FALSE(spent.search_on);
}

TEST_CASE("an eclipse of another kind does not count as standing") {
    const VivariumSkyView sky = sky_with(1u, static_cast<double>(lunar_low), 1u, 500.0, 900.0);
    const EclipseJumpStep step = eclipse_jump_step(sky, solar_low, solar_high, 0u, 3u);
    CHECK_FALSE(step.standing);
    CHECK(step.search_on);
}

TEST_CASE("a lunar range takes the lunar prediction") {
    const VivariumSkyView sky = sky_with(0u, 0.0, 1u, 500.0, 900.0);
    const EclipseJumpStep step = eclipse_jump_step(sky, lunar_low, lunar_high, 0u, 3u);
    CHECK(step.search_on);
    CHECK(step.predicted_h == doctest::Approx(900.0));
}

TEST_CASE("without a prediction ahead the jump ends where it landed") {
    const EclipseJumpStep none = eclipse_jump_step(sky_with(0u, 0.0, 0u, 500.0, 900.0), solar_low, solar_high, 0u, 3u);
    CHECK(none.predicted_h == doctest::Approx(GODOT_HOUR_NONE));
    CHECK_FALSE(none.search_on);

    const EclipseJumpStep zero = eclipse_jump_step(sky_with(0u, 0.0, 1u, 0.0, 900.0), solar_low, solar_high, 0u, 3u);
    CHECK_FALSE(zero.search_on);

    VivariumSkyView unknown = sky_with(1u, static_cast<double>(solar_high), 1u, 500.0, 900.0);
    unknown.known = false;
    const EclipseJumpStep blind = eclipse_jump_step(unknown, solar_low, solar_high, 0u, 3u);
    CHECK_FALSE(blind.standing);
    CHECK_FALSE(blind.search_on);
}

}  // namespace ase::adp::godot
