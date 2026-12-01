/**
 * ASE ADAPTER TESTS - THE BAND OF A BODY VALUE FROM THE COMFORT AND DANGER RECORDS, WITHOUT GODOT
 *
 * @file        test_godot_hud_survival_band.cpp
 * @design      DSGN_067
 * @brief       Pins which ends of a body value's band come from survival.comfort.v1 and survival.danger.v1 and when
 *              the mockup's band of SHA stays, as PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 11 orders it
 * @description Host test of band_merge (godot_hud_survival_band_pure.cpp): every end a record carries replaces the
 *              mockup's end, an end the record lacks (NaN) keeps the mockup's, and ends that together leave the order
 *              bad_low <= good_low <= good_high <= bad_high keep the mockup's band whole. The answer is true only
 *              when all four ends came from the records and the order holds, which is when the bridge may close its
 *              gap GAP_BAND for the value. Pure computation, no Godot type.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_survival_band_pure.hpp>

#include <cmath>

using ase::adp::godot::band_merge;
using ase::adp::godot::BandEnds;

namespace {

BandEnds ends(double bad_low, double good_low, double good_high, double bad_high) {
    BandEnds band;
    band.bad_low = bad_low;
    band.good_low = good_low;
    band.good_high = good_high;
    band.bad_high = bad_high;
    return band;
}

}  // namespace

TEST_CASE("EXT_2 row 11: all four ends of the records replace the mockup's band and close the gap") {
    const BandEnds mockup = ends(5.0, 25.0, 75.0, 92.0);
    BandEnds out;
    CHECK(band_merge(mockup, ends(10.0, 30.0, 70.0, 90.0), out));
    CHECK(out.bad_low == 10.0);
    CHECK(out.good_low == 30.0);
    CHECK(out.good_high == 70.0);
    CHECK(out.bad_high == 90.0);
}

TEST_CASE("EXT_2 row 11: an end the record lacks keeps the mockup's end and keeps the gap open") {
    const BandEnds mockup = ends(5.0, 25.0, 75.0, 92.0);
    const double none = std::nan("");
    BandEnds out;
    CHECK_FALSE(band_merge(mockup, ends(none, 30.0, 70.0, none), out));
    CHECK(out.bad_low == 5.0);
    CHECK(out.good_low == 30.0);
    CHECK(out.good_high == 70.0);
    CHECK(out.bad_high == 92.0);
}

TEST_CASE("EXT_2 row 11: ends that leave the order keep the mockup's band whole") {
    const BandEnds mockup = ends(5.0, 25.0, 75.0, 92.0);
    const double none = std::nan("");
    BandEnds out;
    // the record's comfort zone reaches past the mockup's bad end it lacks: the zone would lie over a bad range
    CHECK_FALSE(band_merge(mockup, ends(none, 30.0, 95.0, none), out));
    CHECK(out.bad_low == 5.0);
    CHECK(out.good_low == 25.0);
    CHECK(out.good_high == 75.0);
    CHECK(out.bad_high == 92.0);
    // a whole record out of order is refused as well
    CHECK_FALSE(band_merge(mockup, ends(40.0, 30.0, 70.0, 90.0), out));
    CHECK(out.good_low == 25.0);
}

TEST_CASE("EXT_2 row 11: a value without a comfort zone keeps good_low equal to good_high") {
    const BandEnds mockup = ends(0.25, 1.0, 1.0, 1.0);
    BandEnds out;
    CHECK(band_merge(mockup, ends(0.3, 1.0, 1.0, 1.0), out));
    CHECK(out.bad_low == 0.3);
    CHECK(out.good_low == out.good_high);
}
