/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES: THE SET AS ITS CHANGES
 *
 * @file        godot_vivarium_hud_place_set.cpp
 * @brief       A place set written as the lines that came and went since the set before
 * @description PLAN_ASE_VIVARIUM_PHASE_13_LOG, register B1448: place_change_notes of
 *              godot_vivarium_hud_place_set.hpp. The place lines of the set before stand first in the noted text,
 *              one per row; each line now is matched once against one of them, so a line that stands twice is held
 *              twice or came once more. The end line names the size of the whole set, so a reader that knows the set
 *              before rebuilds the set now without a line lost.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_hud_place_set.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace ase::adp::godot {

bool place_change_notes(const std::string& before, const std::vector<std::string>& lines, const std::string& after,
                        std::vector<std::string>& notes) {
    // The rest of the text before begins at the first row without the place prefix (the rate, the drawn lines, the
    // unplaced brook).
    const std::string prefix = "debug place part=";
    std::vector<std::string> old_lines;
    size_t cut = 0;
    while (cut < before.size() && before.compare(cut, prefix.size(), prefix) == 0) {
        const size_t stop = before.find('\n', cut);
        const size_t end = stop == std::string::npos ? before.size() : stop;
        old_lines.push_back(before.substr(cut, end - cut));
        cut = stop == std::string::npos ? before.size() : stop + 1;
    }
    std::vector<bool> kept(old_lines.size(), false);
    std::vector<bool> came(lines.size(), true);
    size_t held = 0;
    for (size_t now = 0; now < lines.size(); ++now) {
        for (size_t old = 0; old < old_lines.size(); ++old) {
            if (!kept[old] && old_lines[old] == lines[now]) {
                kept[old] = true;
                came[now] = false;
                held += 1;
                break;
            }
        }
    }
    if (held != lines.size() || held != old_lines.size()) {
        size_t gone = 0;
        for (size_t old = 0; old < old_lines.size(); ++old) {
            if (!kept[old]) {
                notes.push_back("debug place gone part=" + old_lines[old].substr(prefix.size()));
                gone += 1;
            }
        }
        for (size_t now = 0; now < lines.size(); ++now) {
            if (came[now]) {
                notes.push_back(lines[now]);
            }
        }
        notes.push_back("debug place end count=" + std::to_string(lines.size()) + " came=" +
                        std::to_string(lines.size() - held) + " gone=" + std::to_string(gone) +
                        " held=" + std::to_string(held));
    }
    return before.compare(cut, std::string::npos, after) != 0;
}

}  // namespace ase::adp::godot
