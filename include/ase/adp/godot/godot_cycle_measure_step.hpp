#pragma once

/**
 * ASE GODOT ADAPTER - THE LINE OF A MEASURED STEP
 *
 * @file        godot_cycle_measure_step.hpp
 * @brief       cycle_measure_line with the memory of the process left out: the line of a run that measures every step
 * @description The line of a cycle names the memory of the process, read from /proc/self/smaps_rollup. The kernel walks
 *              every page of the process for that file and holds its address space meanwhile, so a read between two
 *              ticks lengthens the tick it stands beside. A run that writes a line per step asks for it without the
 *              memory; a run that writes one per game day keeps it (godot_cycle_measure.hpp).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_016
 * @category    process/validation/check
 * @usecase     usecase:101256 - run the vivarium self-test
 * @actor       Vivarium Steward (VIVARIUSTE)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <string>

namespace ase::kernel {
class KernelEmbeddedHost;
}  // namespace ase::kernel

namespace ase::adp::godot {

struct CycleMeasure;

/** The line of cycle_measure_line, with the memory of the process only where `memory` asks for it. */
bool cycle_measure_line(CycleMeasure& measure, ase::kernel::KernelEmbeddedHost& host, std::string& line, bool memory);

/**
 * The line of cycle_measure_line with the memory the caller read itself: `pss_read` stands as pss_kib where the
 * memory stands, and the host's thread walks no page of the process between two ticks (PLAN_ASE_VIVARIUM_PREP_LOADER
 * row 4.2). An empty `pss_read` leaves the memory out.
 */
bool cycle_measure_line_read(CycleMeasure& measure, ase::kernel::KernelEmbeddedHost& host, std::string& line,
                             const std::string& pss_read);

}  // namespace ase::adp::godot
