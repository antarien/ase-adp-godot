/**
 * ASE ADAPTER TESTS - EVERY DEVELOPER TEXT HANGS ON THE DEBUG SWITCH, WITHOUT GODOT
 *
 * @file        test_godot_hud_debug_gate.cpp
 * @design      DSGN_067
 * @brief       Pins that the frame rate stands with and without the debug switch (operator 2026-11-30), that the case
 *              line of the arrival trail and every other developer text of the HUD stand only while the debug switch
 *              is on, that the switch itself is missing only in the release build and
 *              that the mini fan of the SURA date names its numbers, as PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 1c,
 *              3a, 6, 122 and 272 (R4) order them
 * @description Host test ase-adp-godot-debuggate-test. The one switch is VivariumHud::debug_on_; the composition hands
 *              it to every frame that draws a developer text (band, hand, window, rack, trail, sheet, signs), the
 *              focus column takes it from VivariumHud::debug_on() and the figure's zoom rail as its name_shown. Each
 *              drawer guards its developer line on that flag, the frame rate (row 1c) excepted, which every player
 *              sees since the operator order of 2026-11-30: the case line of the trail
 *              (row 122), the case of a sign, the case line of the hand, the calendar case, the asset after the
 *              bag's opening, the asset line of the select label and the tool rack, the port source of the spine and
 *              the zone name of the zoom rail (R4, row 272). The test reads the drawers' sources in the tree, so a
 *              guard that falls away fails here and never only in the window. Pure text, no Godot type.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-29
 * @modified    2026-11-30
 * @version     00.00.03.00003 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace {

// a file of the tree, from the adapter's folder
std::string tree_text(const char* relative) {
    const std::string adapter = ase::fileio::parent_of(ase::fileio::parent_of(__FILE__));
    return ase::fileio::read_text(ase::fileio::path_join(adapter, relative));
}

// true when `source` holds `needle`
bool holds(const std::string& source, const char* needle) {
    return source.find(needle) != std::string::npos;
}

}  // namespace

TEST_CASE("EXT_2 row 1c (operator 2026-11-30): the frame rate stands with and without the debug view") {
    const std::string rate = tree_text("src/godot_vivarium_frame_rate.cpp");
    REQUIRE_MESSAGE(!rate.empty(), "src/godot_vivarium_frame_rate.cpp");
    // the placed layout alone gives the scale; the debug switch takes no part in it
    CHECK(holds(rate, "if (placement_.scale > 0.0f && hud_state_.hud_.theme().zone(\"band\", head)) {"));
    CHECK(!holds(rate, "debug_on() && placement_.scale"));
    CHECK(holds(rate, "hud_state_.frame_rate_.frame(*node_, elapsed_s, origin, scale)"));
}

TEST_CASE("EXT_2 row 6: the debug switch is missing only in the release build, every other build keeps it") {
    const std::string band = tree_text("src/godot_hud_sky_band.cpp");
    REQUIRE_MESSAGE(!band.empty(), "src/godot_hud_sky_band.cpp");
    const std::string types = tree_text("include/ase/adp/godot/hud/window/types.hpp");
    REQUIRE(!types.empty());
    // the release preset alone names the custom feature; the bug is drawn and hit wherever it is absent
    CHECK(holds(types, "GODOT_FEATURE_RELEASE = \"ase_release\";"));
    CHECK(holds(band, "debug_kept_ = !::godot::OS::get_singleton()->has_feature(GODOT_FEATURE_RELEASE);"));
    CHECK(holds(band, "if (drawn && debug_kept_) {"));
    CHECK(holds(band, "if (!debug_kept_) {"));

    // every preset of the client: a debug preset never carries the feature (the test group sees the bug), a release
    // preset always does
    const std::string presets = tree_text("../../clients/avt-client-android/godot/export_presets.cfg");
    REQUIRE_MESSAGE(!presets.empty(), "clients/avt-client-android/godot/export_presets.cfg");
    std::size_t at = presets.find("\nname=\"");
    uint32_t seen = 0u;
    while (at != std::string::npos) {
        const std::size_t end = presets.find('"', at + 7);
        const std::string name = presets.substr(at + 7, end - at - 7);
        const std::size_t features = presets.find("\ncustom_features=\"", end);
        REQUIRE_MESSAGE(features != std::string::npos, name);
        const std::size_t close = presets.find('"', features + 18);
        const std::string value = presets.substr(features + 18, close - features - 18);
        const bool release = name.find("Release") != std::string::npos;
        CHECK_MESSAGE((value.find("ase_release") != std::string::npos) == release, name);
        ++seen;
        at = presets.find("\nname=\"", close);
    }
    CHECK(seen > 0u);
}

TEST_CASE("EXT_2 row 3a: the mini fan names VEC, LUN, TUM and HOR in the smallest face and fades after a while") {
    const std::string readout = tree_text("src/godot_hud_arc_readout.cpp");
    REQUIRE_MESSAGE(!readout.empty(), "src/godot_hud_arc_readout.cpp");
    const std::string theme = tree_text("../../clients/sha-client-web/sha-web-styles/src/theme.css");
    REQUIRE(!theme.empty());
    // the four acronyms of the removed calendar line 7, in all three languages of SHA
    CHECK(holds(readout, "{\"arc.fan.vec\", \"arc.fan.lun\", \"arc.fan.tum\", \"arc.fan.hor\"}"));
    for (const char* language : {"de", "en", "pt-br"}) {
        const std::string path = std::string("../../clients/sha-client-web/sha-web-translations/hud/") + language +
                                 ".yaml";
        const std::string words = tree_text(path.c_str());
        REQUIRE_MESSAGE(!words.empty(), language);
        for (const char* word : {"arc.fan.vec: \"VEC\"", "arc.fan.lun: \"LUN\"", "arc.fan.tum: \"TUM\"",
                                 "arc.fan.hor: \"HOR\""}) {
            CHECK_MESSAGE(holds(words, word), language);
        }
    }
    // the words in the size of the next line (3b, the smallest face)
    CHECK(holds(readout, "word.size = next_size_;"));
    // 29.11.: HOR, TUM, LUN and VEC one equal distance apart, VEC under the last 0 of 0.0.0, no arm across the next
    // line (F1327)
    CHECK(holds(readout, "return steps * drop + (steps - 1.0) * lead;"));
    CHECK(holds(readout, "clear = x_ + next_.width(canvas, frame, next_size_) + fan_word_gap_;"));
    CHECK(holds(readout, "canvas.draw_line(bend, knee, line, static_cast<float>(fan_line_), true);"));
    const std::string arc_types = tree_text("include/ase/adp/godot/arc/types.hpp");
    REQUIRE(!arc_types.empty());
    CHECK(holds(arc_types, "constexpr uint32_t GODOT_ARC_FAN_VEC = 2u;"));
    // it lights on a changed number or a finger over the date, holds, then fades; the measures stand in SHA
    CHECK(holds(readout, "if (!changed_ && !over) {"));
    CHECK(holds(readout, "return 1.0 - (age - fan_hold_) / fan_fade_;"));
    for (const char* token : {"--ase-hud-arc-fan-gap:", "--ase-hud-arc-fan-drop:", "--ase-hud-arc-fan-column:",
                              "--ase-hud-arc-fan-word-gap:", "--ase-hud-arc-fan-line:", "--ase-hud-arc-fan-hold:",
                              "--ase-hud-arc-fan-fade:"}) {
        CHECK_MESSAGE(holds(theme, token), token);
    }
}

TEST_CASE("EXT_2 rows 12c and debug handle (29.11., F1328, F1329): values on the flag, a small handle in the corner") {
    const std::string spine = tree_text("src/godot_hud_ui_spine.cpp");
    REQUIRE_MESSAGE(!spine.empty(), "src/godot_hud_ui_spine.cpp");
    // the value and the source stand start-anchored on the flag, never end-anchored at the column's far end
    CHECK(holds(spine, "const double value_x = text_x + line.label.width(canvas, frame, label_size_) + value_gap_;"));
    CHECK(holds(spine, "value.anchor = GODOT_TEXT_ANCHOR_START;"));
    CHECK(holds(spine, "source.at = ::godot::Vector2(static_cast<float>(text_x), static_cast<float>(y + debug_dy_));"));
    const std::string layer = tree_text("src/godot_hud_debug_layer.cpp");
    REQUIRE_MESSAGE(!layer.empty(), "src/godot_hud_debug_layer.cpp");
    CHECK(holds(layer, "handle.size = handle_size_;"));
    const std::string theme = tree_text("../../clients/sha-client-web/sha-web-styles/src/theme.css");
    REQUIRE(!theme.empty());
    for (const char* token : {"--ase-hud-focus-row-value-gap:", "--ase-hud-debug-handle-size:",
                              "--ase-hud-debug-handle-x: 3;", "--ase-hud-debug-handle-w: 30;"}) {
        CHECK_MESSAGE(holds(theme, token), token);
    }
}

TEST_CASE("EXT_2 row 122: the case line of the arrival trail stands only while debug is on") {
    const std::string trail = tree_text("src/godot_hud_trail_view.cpp");
    REQUIRE_MESSAGE(!trail.empty(), "src/godot_hud_trail_view.cpp");
    CHECK(holds(trail, "if (now.debug_on && now.level >= level_case_) {\n        put(row.cased"));
}

TEST_CASE("EXT_2 row 15 (U.0, F1313): show everything puts a verb into the hand before the reticle draws its op") {
    const std::string act = tree_text("src/godot_hud_compose_act.cpp");
    REQUIRE_MESSAGE(!act.empty(), "src/godot_hud_compose_act.cpp");
    // the tab TUDO turns MODE_ALL on; with no tool in hand the reticle asked hud_verb__op and the frame failed
    const std::size_t tudo = act.find("} else if (hit.debug.tab == GODOT_HUD_DEBUG_TAB_TUDO) {");
    const std::size_t take = act.find("for (const VivariumHudThing& carried : now.things) {", tudo);
    REQUIRE(tudo != std::string::npos);
    REQUIRE(take != std::string::npos);
    CHECK(act.find("if (!equip_verb(carried.id, failed)) {", take) != std::string::npos);
    CHECK(act.find("for (const RackTool& racked : *now.rack.tools) {", take) != std::string::npos);
    CHECK(act.find("verb_ = racked.verbs.front();", take) != std::string::npos);
    // the verb comes from a ground tool of hud.items; the tools of hud.tools name none
    const std::string start = tree_text("../../clients/avt-client-android/config/vivarium_start.json");
    REQUIRE_MESSAGE(!start.empty(), "clients/avt-client-android/config/vivarium_start.json");
    CHECK(holds(start, "\"verbs\": [\"furar\"]"));
}

TEST_CASE("EXT_2 row 272 (R4): the switch reaches every frame, every developer line hangs on it") {
    const std::string compose = tree_text("src/godot_hud_compose.cpp");
    REQUIRE_MESSAGE(!compose.empty(), "src/godot_hud_compose.cpp");
    // the composition hands its one switch to every frame that draws a developer text
    for (const char* frame : {"now.band.debug_on = debug_on_;", "now.hand.debug_on = debug_on_;",
                              "now.window.debug_on = debug_on_;", "now.rack.debug_on = debug_on_;",
                              "now.trail.debug_on = debug_on_;", "now.sheet.debug_on = debug_on_;",
                              "now.signs.debug_on = debug_on_;"}) {
        CHECK_MESSAGE(holds(compose, frame), frame);
    }
    const std::string hud = tree_text("src/godot_vivarium_hud.cpp");
    REQUIRE(!hud.empty());
    CHECK(holds(hud, "view.debug = hud_state_.hud_.debug_on();"));  // the focus column and its spine
    const std::string controls = tree_text("src/godot_vivarium_figure_controls.cpp");
    REQUIRE(!controls.empty());
    CHECK(holds(controls, "held, hud_state_.hud_.debug_on(),"));  // the zoom rail's name_shown

    // each drawer guards its developer line on that flag
    const char* const guards[][2] = {
        {"src/godot_hud_sign_reading.cpp", "if (now.debug_on && now.level >= level_numbers_) {"},
        {"src/godot_hud_hand_slot.cpp", "if (now.debug_on && now.level >= level_detail_ && !lines.case_words"},
        {"src/godot_hud_calendar_sheet.cpp", "if (now.debug_on) {\n        UiTextPlace line = text;"},
        {"src/godot_hud_bag_window.cpp", "if (now.debug_on) {\n            mouth.insert(mouth.end(), mouth_asset_"},
        {"src/godot_hud_select_label.cpp", "const bool with_asset = now.debug_on && now.level >= level_asset_;"},
        {"src/godot_hud_select_label.cpp", "if (with_asset) {\n        std::string asset;"},
        {"src/godot_hud_tool_rack.cpp", "if (now.debug_on && now.level >= level_asset_) {"},
        {"src/godot_hud_ui_spine.cpp", "if (debug && !row.source.empty()) {"},
        {"src/godot_hud_focus_cluster.cpp", "now.still, now.debug, now.rail);"},
        {"src/godot_hud_figure_zoom.cpp", "if (!name_shown) {\n        return true;\n    }"},
    };
    for (const auto& line : guards) {
        const std::string source = tree_text(line[0]);
        REQUIRE_MESSAGE(!source.empty(), line[0]);
        CHECK_MESSAGE(holds(source, line[1]), line[0]);
    }
}
