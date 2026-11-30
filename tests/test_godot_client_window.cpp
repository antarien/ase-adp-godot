/**
 * ASE ADAPTER TESTS - THE CLIENT WINDOW WITHOUT GODOT
 *
 * @file        test_godot_client_window.cpp
 * @design      DSGN_016
 * @brief       Pins when the client window counts as open and the line every start writes about it
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS, case "start the client window", the part that carries no Godot
 *              type (godot_client_window.hpp): a window with a size on a real display is open, the headless
 *              display and a window without a size are not, and the line names display, size, surface,
 *              screen, scale, input method and orientation.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101019 - start the client window
 * @actor       Vivarium Steward (VIVARIUSTE)
 * @created     2026-11-05
 * @modified    2026-11-30
 * @version     00.00.22.00022 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_client_window.hpp>
#include <ase/adp/godot/hud/window/types.hpp>
#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace ase::adp::godot {

namespace {

constexpr int32_t kWindowWidth = 450;     // window override of project.godot
constexpr int32_t kWindowHeight = 800;
constexpr float kSurfaceWidth = 720.0f;   // viewport of project.godot, stretched by canvas_items
constexpr float kSurfaceHeight = 1280.0f;

ClientWindowReading opened_window() {
    ClientWindowReading reading;
    reading.display = "X11";
    reading.width = kWindowWidth;
    reading.height = kWindowHeight;
    reading.surface_width = kSurfaceWidth;
    reading.surface_height = kSurfaceHeight;
    reading.screen = 0;
    reading.screens = 1;
    reading.scale = 1.0f;
    reading.input_method = true;
    return reading;
}

}  // namespace

TEST_CASE("start the client window: a window with a size on a real display is open and upright") {
    const ClientWindowReading reading = opened_window();
    CHECK(client_window_open(reading));
    CHECK(client_window_portrait(reading));
    CHECK(client_window_line(reading) ==
          "window open display=X11 size=450x800 surface=720.00x1280.00 screen=0/1 scale=1.00 ime=on portrait=yes");
}

TEST_CASE("start the client window: the headless display and a window without a size are not open") {
    ClientWindowReading headless = opened_window();
    headless.display = GODOT_DISPLAY_HEADLESS;
    CHECK_FALSE(client_window_open(headless));
    CHECK(client_window_line(headless) == "window closed display=headless size=450x800");

    ClientWindowReading empty = opened_window();
    empty.width = 0;
    CHECK_FALSE(client_window_open(empty));
    CHECK(client_window_line(empty) == "window closed display=X11 size=0x800");
}

TEST_CASE("start the client window: a window wider than high is open but not upright") {
    ClientWindowReading wide = opened_window();
    wide.width = kWindowHeight;
    wide.height = kWindowWidth;
    wide.input_method = false;
    CHECK(client_window_open(wide));
    CHECK_FALSE(client_window_portrait(wide));
    const std::string line = client_window_line(wide);
    CHECK(line.find(" ime=off") != std::string::npos);
    CHECK(line.find(" portrait=no") != std::string::npos);
}

namespace {

// a file of the tree, from the adapter's folder
std::string tree_text(const char* relative) {
    const std::string adapter = ase::fileio::parent_of(ase::fileio::parent_of(__FILE__));
    return ase::fileio::read_text(ase::fileio::path_join(adapter, relative));
}

// how often `needle` stands in `text`
std::size_t count_of(const std::string& text, const std::string& needle) {
    std::size_t count = 0;
    for (std::size_t at = text.find(needle); at != std::string::npos; at = text.find(needle, at + needle.size())) {
        ++count;
    }
    return count;
}

}  // namespace

TEST_CASE("EXT_2 rows 1a and 1b: the handset window keeps the Android status bar, the HUD draws no clock and no "
          "battery") {
    // every Android preset exports with the status bar shown: it carries the device's clock and its real charge
    const std::string presets = tree_text("../../clients/avt-client-android/godot/export_presets.cfg");
    const std::size_t presets_android = count_of(presets, "platform=\"Android\"");
    CHECK(presets_android > 0u);  // positive control: the file was read and names its presets
    CHECK(count_of(presets, "\nscreen/immersive_mode=false\n") == presets_android);
    CHECK(count_of(presets, "\nscreen/immersive_mode=true") == 0u);

    // the window of the view turns the handset window windowed before it reads its size (show_system_bars)
    const std::string window = tree_text("src/godot_vivarium_window.cpp");
    const std::size_t defined = window.find("void show_system_bars(");
    const std::size_t called = window.find("show_system_bars(display);");
    const std::size_t sized = window.find("window_get_size(");
    REQUIRE(defined != std::string::npos);
    REQUIRE(called != std::string::npos);
    REQUIRE(sized != std::string::npos);
    CHECK(called < sized);
    CHECK(window.find("WINDOW_MODE_WINDOWED", defined) != std::string::npos);

    // SHA carries no measure, colour or word of a HUD clock or battery any more, beside its other band tokens
    const std::string theme = tree_text("../../clients/sha-client-web/sha-web-styles/src/theme.css");
    CHECK(theme.find("--ase-hud-band-weather-rise:") != std::string::npos);  // positive control
    CHECK(theme.find("--ase-hud-band-clock-") == std::string::npos);
    CHECK(theme.find("--ase-hud-band-battery-") == std::string::npos);
    const std::string colors = tree_text("../../clients/sha-client-web/sha-web-styles/src/colors.ts");
    CHECK(colors.find("OVERLAY_INK_SOFT") != std::string::npos);  // positive control
    CHECK(colors.find("OVERLAY_INK_LEVEL") == std::string::npos);
    CHECK(colors.find("OVERLAY_INK_FRAME") == std::string::npos);
    for (const char* language : {"de", "en", "pt-br"}) {
        const std::string words =
            tree_text((std::string("../../clients/sha-client-web/sha-web-translations/hud/") + language + ".yaml").c_str());
        CHECK(words.find("band_temp:") != std::string::npos);  // positive control
        CHECK(words.find("band_clock:") == std::string::npos);
    }
}

}  // namespace ase::adp::godot
