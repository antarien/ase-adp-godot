#pragma once

/**
 * ASE GODOT ADAPTER - START THE CLIENT WINDOW
 *
 * @file        godot_client_window.hpp
 * @brief       The reading of the client window once it opened, and the line that reports it
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS, case "start the client window": the window of the app opens.
 *              The window manager owns the window (project.godot sets its size, 2400 x 1080 on the first desktop
 *              start, its stretch and the sensor landscape orientation of a handheld, both landscape sides,
 *              PLAN_ASE_VIVARIUM_LANDSCAPE decision 7 and step 2); the adapter reads what it got: the display server, the
 *              window size and the surface the view draws on, the screen it stands on, its scale and whether
 *              the display offers an input method. From that reading this file decides whether the window
 *              is open - a size above zero on a display that is not the headless one - and builds the one
 *              line the view writes to its log, so that every start names the window it drew into.
 *
 *              NO GODOT TYPE: the view fills ClientWindowReading from the DisplayServer and its viewport
 *              (godot_vivarium_window.cpp); the decision and the line are tested without a Godot process.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_016
 * @category    render/pipeline/stage
 * @usecase     usecase:101019 - start the client window
 * @actor       Vivarium Steward (VIVARIUSTE)
 * @created     2026-11-05
 * @modified    2026-12-09
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>
#include <string>

namespace ase::adp::godot {

/**
 * What the display server reports about the client window after it opened.
 */
struct ClientWindowReading {
    std::string display;          // name of the display server (GODOT_DISPLAY_HEADLESS without a window)
    int32_t width = 0;            // window width, window pixels
    int32_t height = 0;           // window height, window pixels
    float surface_width = 0.0f;   // width of the surface the view draws on, logical units
    float surface_height = 0.0f;  // height of that surface, logical units
    int32_t screen = 0;           // index of the screen the window stands on
    int32_t screens = 0;          // number of screens of the display
    float scale = 0.0f;           // scale of that screen
    bool input_method = false;    // the display offers an input method (FEATURE_IME)
};

/**
 * The window is open: it has a size above zero and stands on a display that is not the headless one.
 */
[[nodiscard]] bool client_window_open(const ClientWindowReading& reading);

/**
 * The window stands upright: its height reaches at least its width. The handheld orientation of project.godot is
 * sensor landscape, so a handheld window reports no here; the line keeps the reading for a desktop window a user
 * turned upright.
 */
[[nodiscard]] bool client_window_portrait(const ClientWindowReading& reading);

/**
 * The log line of the window: "window open display=... size=WxH surface=WxH screen=s/n scale=x ime=on|off
 * portrait=yes|no landscape=yes|no", or "window closed display=... size=WxH" when client_window_open refuses it.
 */
[[nodiscard]] std::string client_window_line(const ClientWindowReading& reading);

}  // namespace ase::adp::godot
