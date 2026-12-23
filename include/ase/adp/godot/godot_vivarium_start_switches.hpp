#pragma once

/**
 * ASE GODOT ADAPTER - VIVARIUM START SWITCHES
 *
 * @file        godot_vivarium_start_switches.hpp
 * @design      DSGN_066
 * @brief       VivariumStartSwitches - what the buttons of the entry menu switch, and the mode the start button starts
 * @description Two rows of two and the start button. The menu opens on the right one of both rows: offline, and the last
 *              state (operator 2026-12-11). The second row belongs to offline: while the first row stands on online, its
 *              two buttons are not shown and take no tap, and the row stands where it stood when offline is chosen again.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:101019 - start the client window
 * @actor       Vivarium Steward (VIVARIUSTE)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_start_mode.hpp>

#include <cstdint>
#include <string>

namespace ase::adp::godot {

// the buttons by the names the layout gives them
constexpr const char* GODOT_START_ONLINE = "online";
constexpr const char* GODOT_START_OFFLINE = "offline";
constexpr const char* GODOT_START_INITIAL = "initial";
constexpr const char* GODOT_START_RESUME = "resume";
constexpr const char* GODOT_START_BEGIN = "begin";

/** The two switches of the entry menu. */
class VivariumStartSwitches {
public:
    /** Whether the button `name` is shown and takes a tap. */
    [[nodiscard]] bool shows(const std::string& name) const {
        return offline_chosen_ || (name != GODOT_START_INITIAL && name != GODOT_START_RESUME);
    }

    /** Whether the button `name` is the chosen one of its row; false for the start button, which is in none. */
    [[nodiscard]] bool lit(const std::string& name) const {
        return (name == GODOT_START_ONLINE && !offline_chosen_) || (name == GODOT_START_OFFLINE && offline_chosen_) ||
               (name == GODOT_START_INITIAL && !resume_chosen_) || (name == GODOT_START_RESUME && resume_chosen_);
    }

    /** A tap on the button `name`: switches and answers NONE, or answers the mode the start button starts. */
    uint8_t tap(const std::string& name) {
        if (!shows(name)) {
            return GODOT_START_MODE_NONE;
        }
        if (name == GODOT_START_ONLINE || name == GODOT_START_OFFLINE) {
            offline_chosen_ = name == GODOT_START_OFFLINE;
        } else if (name == GODOT_START_INITIAL || name == GODOT_START_RESUME) {
            resume_chosen_ = name == GODOT_START_RESUME;
        } else if (name == GODOT_START_BEGIN) {
            return chosen();
        }
        return GODOT_START_MODE_NONE;
    }

    /** The mode the switches stand on now. */
    [[nodiscard]] uint8_t chosen() const {
        if (!offline_chosen_) {
            return GODOT_START_MODE_ONLINE;
        }
        return resume_chosen_ ? GODOT_START_MODE_OFFLINE_RESUME : GODOT_START_MODE_OFFLINE_INITIAL;
    }

private:
    bool offline_chosen_ = true;  // the first row stands on offline
    bool resume_chosen_ = true;   // the second row stands on the last state
};

}  // namespace ase::adp::godot
