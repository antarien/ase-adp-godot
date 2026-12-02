#pragma once

/**
 * ASE GODOT ADAPTER - HUD SIGN MARKER: THE BROOK LINE TOLD BY ITS CAUSE
 *
 * @file        godot_hud_sign_brook_tell.hpp
 * @brief       The brook line's account told once per change of what put the sign there, with the frames between
 * @description PLAN_ASE_VIVARIUM_PHASE_13_LOG. SignMarker::follow_brook (godot_hud_sign_marker.cpp) writes the brook
 *              line's account with the eye's place, the hidden water points and every point the camera places, and
 *              VivariumView told it whenever that text changed: every frame the camera moved, 2622 lines in the
 *              window walk of 2026-12-02 09:55. What the line is for, a sign beside the water naming which of the
 *              stations, the bed or the columns put it there, changes only with its cause key: the stations with
 *              water seen, the bed's stations, the eye, the line the sign lies on (water or bed) and the columns.
 *              brook_tell tells the whole account when that key comes or changes, with the frames the key before
 *              held, the accounts it went through and its last account whole; brook_tell_end tells the same when
 *              the brook goes. The run lives in BrookTold on the view's BrookSight, the owner of the brook's sight.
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

#include <cstdint>
#include <string>

namespace ase::adp::godot {

/** The brook line's run as last told: its cause key, its last account whole, the frames it held, the accounts. */
struct BrookTold {
    std::string key;           // the cause key last told; empty while no brook line was told
    std::string last;          // the last account under that key, whole
    uint32_t frames = 0;       // frames the key held, the told one included
    uint32_t cases = 0;        // distinct accounts in a row under the key, the told one included
};

/** One frame of the brook line: `key` its cause key, `flank` its whole account. True with `line` set when the key
 *  came or changed: the account whole, behind it the run of the key before (frames, accounts, last account). A frame
 *  under the same key is counted in `told` and tells nothing. */
bool brook_tell(BrookTold& told, const std::string& key, const std::string& flank, std::string& line);

/** The brook went: true with `line` set when a key was told, naming its run whole; `told` starts over. */
bool brook_tell_end(BrookTold& told, std::string& line);

}  // namespace ase::adp::godot
