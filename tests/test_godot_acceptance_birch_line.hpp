#pragma once

/**
 * ASE ADAPTER TESTS - THE LINES A BIRCH PICTURE POINT PRINTS
 *
 * @file        test_godot_acceptance_birch_line.hpp
 * @design      DSGN_066
 * @brief       birch_point_lines: what the jump and the bake of one birch picture point met, as two lines
 * @description AC-AVT-ADP-GODOT-0015. birch_stage_windows (test_godot_acceptance_birch.hpp) lands one jump on each
 *              picture point of the birch and bakes the landed phase; this header prints what the point met. The
 *              first line names the wall time: the seconds left of wall_s, the jump, the bake, the wait until the
 *              first stem stood (stem_s, register B3781) and the host ticks of the bake. The second line names the
 *              records: the verdict of ase-time, the forecasts of ase-plant and ase-phytomer, the date, the height,
 *              the leaves and the soil water of the patch. A miss so names by itself the link of the chain it lacked.
 *              It holds no number of its own: every value it prints is measured by the scenario or read from the host.
 *
 *              ONE TARGET, ONE SOURCE (cmake/adp_godot_acceptance.cmake): test_godot_acceptance.cpp includes the
 *              scenario header, and the scenario header includes this one.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101635 - show the plant stage
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-12-16
 * @modified    2026-12-16
 * @version     00.00.01.00002 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_host_organ_view_organ.hpp>
#include <ase/adp/godot/port/organ/class/types.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdio>

namespace ase::adp::godot::test {

/** The wall time one birch picture point spent, measured by birch_stage_windows around its jump and its bake. */
struct BirchPointTimes {
    double wall_left_s = 0.0;
    double jump_s = 0.0;
    double bake_s = 0.0;
    double stem_s = -1.0;
    uint64_t bake_ticks = 0u;
    double height_from_m = 0.0;
};

/**
 * Every point names what its jump met, the soil water of the patch with it (run of 2026-12-12 17:10: points 2 to 5
 * refused with grow_at_h nan while the hydro step filled the patch 0.82), so a miss says by itself whether the water
 * or the forecast was the link the host lacked. The wall seconds left and the stem segments the host holds for the
 * patch say whether the bake loop ended on wall_s or on a stem of height 0 (run of 2026-12-14 13:16: point 2 read
 * height_m 0.000 while ase-phytomer measured shoot_m 0.386 there, and ase-pl-flora held its organ exports at a room of
 * 253.89355 entities against an ask of 5526.6665). stem_s splits the bake into the wait for the first stem and the
 * growth after it (run of 2026-12-15 23:49: point 1 baked 3.54 s, the seed germinated two 1 Hz passes after the soil
 * step of its jump, register B3776); 0 is a stem that stood before the bake, -1 none at all.
 *
 * segments_all counts every internode the host holds, of every body (register B3845, run of 2026-12-16 16:12: the
 * change of the grown stand closed at 16:12:41.740 with 62 records held, the probe at 16:12:41.919 read segments=1,
 * and no line said whether the host had merged the change). Against the held count of ase-pl-flora it says whether
 * the change reached the host and the birch was missing from it, or the host still read the set before it.
 */
inline void birch_point_lines(GodotHostResourceManager& host, std::size_t point, uint32_t patch_id,
                              const VivariumPatchView* stand, bool at, bool inside, double height_m, uint32_t leaves,
                              const BirchPointTimes& times) {
    const VivariumClockView& clock = host.get_clock();
    const VivariumPictureView* pic = stand != nullptr ? host.get_picture(stand->object_id) : nullptr;
    uint32_t segments = 0u;
    uint32_t segments_all = 0u;
    for (const VivariumOrganView& organ : host.get_organs(GODOT_ORGAN_SEGMENT)) {
        segments += organ.body == patch_id ? 1u : 0u;
        ++segments_all;
    }
    std::printf("birch point=%zu wall_left_s=%.2f segments=%u segments_all=%u jump_s=%.2f bake_s=%.2f stem_s=%.2f "
                "bake_ticks=%llu height_from_m=%.3f\n",
                point + 1u, times.wall_left_s, segments, segments_all, times.jump_s, times.bake_s, times.stem_s,
                static_cast<unsigned long long>(times.bake_ticks), times.height_from_m);
    std::printf("birch point=%zu landed=%d in_window=%d seek_seq=%.0f seek_order=%.0f refused_code=%.0f "
                "grow_at_h=%.3f mtur_at_h=%.3f seasons=%zu season=%.0f year=%.0f height_m=%.3f leaves=%u "
                "young_at_h=%.3f half_at_h=%.3f shoot_m=%.3f soil_rel=%.4f soil_mm=%.2f\n",
                point + 1u, at ? 1 : 0, inside ? 1 : 0, clock.seek_seq, clock.seek_order, clock.seek_order_refused,
                stand != nullptr ? stand->grow_at_h : -1.0, stand != nullptr ? stand->mtur_at_h : -1.0,
                clock.season_start_lun.size(), clock.season, clock.year, stand != nullptr ? height_m : 0.0,
                stand != nullptr ? leaves : 0u, pic != nullptr ? pic->young_at_h : -1.0,
                pic != nullptr ? pic->half_at_h : -1.0, pic != nullptr ? pic->shoot_m : -1.0,
                stand != nullptr ? stand->soil_rel : -1.0, stand != nullptr ? stand->soil_mm : -1.0);
}

}  // namespace ase::adp::godot::test
