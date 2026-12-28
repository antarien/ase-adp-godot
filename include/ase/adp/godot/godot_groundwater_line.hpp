#pragma once

/**
 * ASE GODOT ADAPTER - THE GROUNDWATER LINE
 *
 * @file        godot_groundwater_line.hpp
 * @brief       The measuring line of the groundwater port, told when what it names changes, never per moved stock
 * @description The groundwater port hands the app every chunk ase-gis answered (H.2, H.3; ase-pl-hydrogeology on
 *              hydrogeology.groundwater.v1). The read lays the records out as views and counts every read in which
 *              a value of one chunk moved (groundwater_generation_). The line names the chunks, the springs and
 *              their water, the tables and their range; it was told on every changed read, and the stock and the
 *              bank of a chunk move with every water balance of ase-hydro, so 84 of 85 lines of the window run of
 *              2026-12-02 11:55 stood word for word alike (register F1526). It is told now when one of the figures
 *              it names changes, with the count of changed reads so far and the stock and bank sums of the read, so
 *              the reads between two lines are their difference and nothing the old line carried is lost.
 *
 *              NO GODOT TYPE: views in, a text out, so the host tests check it without a Godot process.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_016
 * @category    error/logging/output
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

#include <ase/adp/godot/godot_host_groundwater_view.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** Whether two reads give the same line: the same chunks, springs, spring water, tables and table range. */
bool same_groundwater_line(const std::vector<VivariumGroundwaterView>& read,
                           const std::vector<VivariumGroundwaterView>& held);

/**
 * The line of a read: what it names, then the stock and bank sums of the read and the changed reads so far. Two
 * tell it: read_groundwater whenever the read changed, and stop_host_thread (godot_host_handover_resource_manager.cpp)
 * once more when the host stops, so the changed reads since the last line are not lost at the stop.
 */
std::string groundwater_line(const std::vector<VivariumGroundwaterView>& groundwater, uint64_t changed_reads);

}  // namespace ase::adp::godot
