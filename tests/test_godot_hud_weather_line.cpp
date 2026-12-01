/**
 * ASE ADAPTER TESTS - THE WEATHER LINE OF THE PLACE SET
 *
 * @file        test_godot_hud_weather_line.cpp
 * @design      DSGN_067
 * @brief       Pins that a step of the wind writes one weather line and leaves the kind the place set names
 * @description weather_kind and weather_line, the part of VivariumView::note_hud_places without a Godot type
 *              (PLAN_ASE_VIVARIUM_PHASE_13_LOG, register B1372): the sky band's weather key <kind>_<wind> stepped
 *              nearly every second and rewrote the whole place set (run 12:22 to 12:29 of 2026-12-01: 411 sets).
 *              The set names the kind; the key stands in one line at entry and at each change, with the key it
 *              replaces and the frames that one held, a frame with the same key is only counted, and the end of
 *              the group is a change to the key out. The keys are the ones the run wrote, numbers of the test,
 *              never a value of the adapter.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    B1372
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_vivarium_hud_weather_pure.hpp>

#include <cstdint>
#include <string>

namespace ase::adp::godot {

namespace {

constexpr uint32_t kQuietFrames = 5u;  // frames the first key holds before the wind steps

}  // namespace

TEST_CASE("B1372: the place set names the weather group by its kind, whatever the wind") {
    CHECK(weather_kind("fog_2.1") == "fog");
    CHECK(weather_kind("fog_2.7") == "fog");
    CHECK(weather_kind("rain_5.2") == "rain");
    CHECK(weather_kind("clear") == "clear");
}

TEST_CASE("B1372: the weather line at entry, the repeat counted, the change with its frames, the end as out") {
    WeatherSeen seen;

    // Entry: the first frame with the group writes the key whole, nothing stood before it.
    CHECK(weather_line(true, "fog_2.1", seen) == "debug weather key=fog_2.1 was=out held=0");

    // Repeat: the same key in the next frames writes nothing and is counted.
    for (uint32_t frame = 1u; frame < kQuietFrames; ++frame) {
        CHECK(weather_line(true, "fog_2.1", seen).empty());
    }
    CHECK(seen.frames == kQuietFrames);

    // Change: a step of the wind writes one line with the key it replaces and the frames that one held.
    CHECK(weather_line(true, "fog_2.5", seen) == "debug weather key=fog_2.5 was=fog_2.1 held=5");
    CHECK(seen.key == "fog_2.5");
    CHECK(seen.frames == 1u);

    // End: the group gone is a change to out, and a further frame without it only counts.
    CHECK(weather_line(true, "fog_2.5", seen).empty());
    CHECK(weather_line(false, "fog_2.5", seen) == "debug weather key=out was=fog_2.5 held=2");
    CHECK(weather_line(false, "", seen).empty());
    CHECK(seen.frames == 2u);
}

}  // namespace ase::adp::godot
