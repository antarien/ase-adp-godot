/**
 * ASE GODOT ADAPTER - HUD SIGN MARKER: THE BROOK LINE TOLD BY ITS CAUSE
 *
 * @file        godot_hud_sign_brook_tell.cpp
 * @brief       The brook line's account told once per change of what put the sign there, with the frames between
 * @description PLAN_ASE_VIVARIUM_PHASE_13_LOG, see godot_hud_sign_brook_tell.hpp. No Godot type: the run is plain
 *              text and counts, so the pure test reaches it without a scene.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-12-02
 * @modified    2026-12-02
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_sign_brook_tell.hpp>

namespace ase::adp::godot {

namespace {

/** The run of `told` as the tail of a line: frames, accounts and the last account whole. */
std::string brook_run(const BrookTold& told) {
    return "held " + std::to_string(told.frames) + " frame(s), " + std::to_string(told.cases) +
           " account(s), last: " + told.last;
}

}  // namespace

bool brook_tell(BrookTold& told, const std::string& key, const std::string& flank, std::string& line) {
    if (!told.key.empty() && key == told.key) {
        told.frames += 1u;
        if (flank != told.last) {
            told.cases += 1u;
            told.last = flank;
        }
        return false;
    }
    line = told.key.empty() ? flank : flank + " | before: " + told.key + ", " + brook_run(told);
    told.key = key;
    told.last = flank;
    told.frames = 1u;
    told.cases = 1u;
    return true;
}

bool brook_tell_end(BrookTold& told, std::string& line) {
    if (told.key.empty()) {
        return false;
    }
    line = "hud brook line ended: " + told.key + ", " + brook_run(told);
    told = BrookTold{};
    return true;
}

}  // namespace ase::adp::godot
