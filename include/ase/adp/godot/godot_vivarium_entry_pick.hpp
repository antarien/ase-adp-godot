#pragma once

/**
 * ASE GODOT ADAPTER - VIVARIUM ENTRY PICK
 *
 * @file        godot_vivarium_entry_pick.hpp
 * @brief       VivariumEntryPick: which picture the entry menu shows, never the one it showed last
 * @description PLAN_ASE_VIVARIUM_PREP_LOADER AP 13, section 13.D. The first picture is any of them; every later one is
 *              drawn evenly from the others. The draws come from ase-math by a seed of the configuration and the
 *              count of the draws, never from a clock: the same seed shows the same series. The client keeps the line
 *              stored() between two starts, so the series goes on behind a restart. Without a Godot type
 *              (AC-AVT-ADP-GODOT-0036 judges it without a window).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_016
 * @category    ecs/module
 * @usecase     usecase:101019 - start the client window
 * @actor       Vivarium Steward (VIVARIUSTE)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>
#include <string>

namespace ase::adp::godot {

/** The choice among the pictures of the entry menu. */
class VivariumEntryPick {
public:
    /**
     * Starts the series of `seed` over `count` pictures behind the line `stored` of the start before; an empty line
     * or one that names no picture of `count` starts the series anew.
     */
    void begin(uint32_t seed, uint32_t count, const std::string& stored);

    /** The next picture, 0 to count - 1, never the one before it; 0 while there is no more than one. */
    uint32_t next();

    /** The line that carries the series over a restart: "<draws> <last>". */
    [[nodiscard]] std::string stored() const;

private:
    uint32_t seed_ = 0u;
    uint32_t count_ = 0u;
    uint32_t draws_ = 0u;  // draws of the series so far, over every start
    uint32_t last_ = 0u;   // the picture drawn last, read only behind the first draw
};

}  // namespace ase::adp::godot
