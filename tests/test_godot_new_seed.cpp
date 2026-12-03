/**
 * ASE ADAPTER TESTS - THE SEED OF EVERY SOWING WITHOUT GODOT
 *
 * @file        test_godot_new_seed.cpp
 * @design      DSGN_066
 * @brief       Pins the seed the first sowing and every Reiniciar sow
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.1 point 2 and V7, the part of the care flow of the Plant
 *              Keeper that carries no Godot type: the first sowing takes the seed of the start configuration,
 *              every Reiniciar a new one, and the same series of sowings grows the same birches again
 *              (godot_new_seed.hpp).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100388 - sow a new seed
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-10-26
 * @modified    2026-12-03
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_new_seed.hpp>
#include <ase/adp/godot/host/types.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

constexpr uint32_t kStartSeed = 1u;  // the seed of the start configuration's birch (vivarium_start.json)

}  // namespace

TEST_CASE("sow a new seed: the first sowing takes the configured seed, every Reiniciar a new one, the same series again the same") {
    CHECK(sown_seed(kStartSeed, GODOT_SOWING_FIRST) == kStartSeed);

    const uint32_t second = sown_seed(kStartSeed, GODOT_SOWING_FIRST + 1u);
    const uint32_t third = sown_seed(kStartSeed, GODOT_SOWING_FIRST + 2u);
    CHECK(second != kStartSeed);
    CHECK(third != kStartSeed);
    CHECK(third != second);

    // the same sowing of the same start seed grows the same birch again
    CHECK(sown_seed(kStartSeed, GODOT_SOWING_FIRST + 1u) == second);
}

TEST_CASE("B1823: every configured patch keeps its sow line, the measure stand writes one line naming its rule") {
    std::vector<VivariumPatchSpec> start(5u);
    start[0].place = 0u;
    start[0].seed = 42u;
    start[1].place = 1u;
    start[1].seed = 43u;
    for (uint32_t stem = 0u; stem < 3u; ++stem) {
        start[2u + stem].place = 2u + stem;
        start[2u + stem].seed = 1000u + stem;
    }
    const uint32_t sowing = GODOT_SOWING_FIRST + 1u;
    std::vector<VivariumPatchSpec> sown = start;
    for (VivariumPatchSpec& patch : sown) {
        patch.seed = sown_seed(patch.seed, sowing);
    }

    // entry: two configured lines, the acceptance reads them per place, then ONE line for the three stems
    const std::vector<std::string> lines = sow_lines(sown, start, 3u, sowing);
    REQUIRE(lines.size() == 3u);
    CHECK(lines[0] == "sow place=0 seed=" + std::to_string(sown_seed(42u, sowing)) + " sowing=" + std::to_string(sowing));
    CHECK(lines[1] == "sow place=1 seed=" + std::to_string(sown_seed(43u, sowing)) + " sowing=" + std::to_string(sowing));
    CHECK(lines[2] == "sow stand stems=3 place=2..4 start_seed=1000..1002 sowing=" + std::to_string(sowing) +
                          ": stem i on place 2+i, sown from start seed 1000+i; the last seed=" +
                          std::to_string(sown[4].seed));

    // repetition: the same boot gives the same lines again, a stand of no stem none of its own
    CHECK(sow_lines(sown, start, 3u, sowing) == lines);
    CHECK(sow_lines(sown, start, 0u, sowing).size() == 5u);
    CHECK(sow_stand_line(0u, 2u, 1000u, sowing).empty());

    // end: the rule of the line computes every stem again, the last one included
    for (uint32_t stem = 0u; stem < 3u; ++stem) {
        CHECK(sown[2u + stem].place == 2u + stem);
        CHECK(sown[2u + stem].seed == sown_seed(1000u + stem, sowing));
    }
}

}  // namespace ase::adp::godot
