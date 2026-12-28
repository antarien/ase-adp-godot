/**
 * ASE ADAPTER TESTS - THE GROUNDWATER LINE TOLD BY ITS FIGURES
 *
 * @file        test_godot_groundwater_line.cpp
 * @design      DSGN_016
 * @brief       Pins that the groundwater line is told when a figure it names changes, never per moved stock
 * @description Host test ase-adp-godot-gwline-test. same_groundwater_line and groundwater_line
 *              (godot_host_water_resource_manager.cpp), the part of the groundwater read without a Godot type
 *              (PLAN_ASE_VIVARIUM_PHASE_13_LOG, register F1526): the read told the line on every read in which the
 *              stock or the bank of one chunk moved, and 84 of 85 lines of the window run of 2026-12-02 11:55 stood
 *              word for word alike. At entry the line is told whole against the empty held view, a read in which only
 *              stock and bank moved tells nothing, a changed table tells the new line with the changed reads so far,
 *              and the stop names the held line. The chunks are values of the test, never a value of the engine.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @register    F1526
 * @created     2026-12-02
 * @modified    2026-12-27
 * @version     00.00.00.00001 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_groundwater_line.hpp>

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

/** One chunk as the groundwater port lays it: its row, table, stock and bank; no spring unless one is given. */
VivariumGroundwaterView gw_chunk(uint32_t row, double table_m, double stock_m3, double bank_m3_s) {
    VivariumGroundwaterView chunk;
    chunk.object_id = row;
    chunk.chunk_x = static_cast<double>(row);
    chunk.table_m = table_m;
    chunk.depth_m = 0.0;
    chunk.stock_m3 = stock_m3;
    chunk.bank_m3_s = bank_m3_s;
    chunk.sprn_m3_s = 0.0;
    return chunk;
}

}  // namespace

TEST_CASE("F1526: the groundwater line is told at entry and when a figure changes, never when only stock and bank move") {
    /* RED when: a read in which only the stock or the bank moved tells a line, the first read is not told, a changed
     * table goes untold, or the line drops the changed reads or the stock and bank of its read. */
    const std::vector<VivariumGroundwaterView> none;
    std::vector<VivariumGroundwaterView> held{gw_chunk(1u, 7.5, 100.0, 0.25), gw_chunk(2u, 46.0, 200.0, 0.5)};

    // Entry: against the empty held view the first read is a new line, told whole.
    CHECK_FALSE(same_groundwater_line(held, none));
    CHECK(groundwater_line(held, 1u) ==
          "groundwater chunks 2 springs 0 spring_m3_s=0.000000 tables 2 table_m=7.500000..46.000000 "
          "stock_m3=300.000000 bank_m3_s=0.750000 changed_reads=1");

    // Repeat: the water balance moves stock and bank in every read, the figures of the line stand.
    std::vector<VivariumGroundwaterView> read{gw_chunk(1u, 7.5, 101.0, 0.26), gw_chunk(2u, 46.0, 199.0, 0.49)};
    CHECK(same_groundwater_line(read, held));

    // Change: a table rises, the line is told again with the changed reads so far and the stock of this read.
    held = read;
    read = {gw_chunk(1u, 6.5, 101.0, 0.26), gw_chunk(2u, 46.0, 199.0, 0.49)};
    CHECK_FALSE(same_groundwater_line(read, held));
    CHECK(groundwater_line(read, 7u) ==
          "groundwater chunks 2 springs 0 spring_m3_s=0.000000 tables 2 table_m=6.500000..46.000000 "
          "stock_m3=300.000000 bank_m3_s=0.750000 changed_reads=7");

    // A spring that starts to run, and a chunk that comes, are figures of the line as well.
    std::vector<VivariumGroundwaterView> spring = read;
    spring[0].sprn_m3_s = 0.125;
    CHECK_FALSE(same_groundwater_line(spring, read));
    std::vector<VivariumGroundwaterView> grown = read;
    grown.push_back(gw_chunk(3u, 12.0, 50.0, 0.0));
    CHECK_FALSE(same_groundwater_line(grown, read));
}

TEST_CASE("F1526: an unanswered table counts in no figure and two unanswered reads are the same line") {
    /* RED when: a NaN table changes the line in every read, or enters the range. */
    std::vector<VivariumGroundwaterView> held{gw_chunk(1u, std::nan(""), std::nan(""), 0.0), gw_chunk(2u, 9.0, 10.0, 0.0)};
    std::vector<VivariumGroundwaterView> read = held;
    CHECK(same_groundwater_line(read, held));
    CHECK(groundwater_line(read, 3u) ==
          "groundwater chunks 2 springs 0 spring_m3_s=0.000000 tables 1 table_m=9.000000..9.000000 "
          "stock_m3=10.000000 bank_m3_s=0.000000 changed_reads=3");
}

}  // namespace ase::adp::godot
