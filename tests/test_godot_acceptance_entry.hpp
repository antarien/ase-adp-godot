#pragma once

/**
 * ASE ADAPTER TESTS - THE SCENARIOS OF THE ENTRY MENU
 *
 * @file        test_godot_acceptance_entry.hpp
 * @brief       entry_layout_table, entry_pick_series, entry_surface_files, entry_inside: the entry menu, no window
 * @description AC-AVT-ADP-GODOT-0035 to 0038, AP 13 of PLAN_ASE_VIVARIUM_PREP_LOADER, over the code the menu is drawn
 *              from (godot_vivarium_entry_layout.hpp, _entry_pick.hpp) and the layout file of SHA.
 *
 *                entry_layout_table   one sample per button and title of the three pictures on both surfaces; wrong
 *                                     counts one beside its place of the plan's table.
 *                entry_pick_series    one sample per draw; repeat counts a picture shown twice in a row, share the
 *                                     percent a picture's part lies outside its band.
 *                entry_surface_files  one sample per picture and screen; wrong counts a picture file, a surface or a
 *                                     fire beside the asked one.
 *                entry_inside         one sample per part of the menu; wrong counts one that leaves the screen.
 *
 *              Every bound comes from the criterion; a parameter it does not name stops the scenario with an empty
 *              trace. test_godot_acceptance.cpp names the scenarios in scenario_named.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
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

#include "test_godot_acceptance_ui.hpp"

#include <ase/adp/godot/godot_vivarium_entry_layout.hpp>
#include <ase/adp/godot/godot_vivarium_entry_pick.hpp>
#include <ase/adp/godot/godot_vivarium_start_mode.hpp>
#include <ase/adp/godot/godot_vivarium_start_switches.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

/** One place of the plan's table (section 13.C): on 2400 x 1080, and its height on 3840 x 2160 as percent. */
struct EntryAskedPlace {
    const char* variant;
    const char* name;  // a button, or title
    float       x;
    float       y;
    float       size;    // the radius of a button, the size of the title's letters
    float       high;    // percent of the height on the second surface
};

inline const EntryAskedPlace ENTRY_ASKED[] = {
    {"a_player", "online", 1350.0f, 380.0f, 92.0f, 32.0f},   {"a_player", "offline", 1560.0f, 270.0f, 92.0f, 23.0f},
    {"a_player", "initial", 1330.0f, 770.0f, 92.0f, 65.0f},  {"a_player", "resume", 1900.0f, 790.0f, 92.0f, 67.0f},
    {"a_player", "begin", 1640.0f, 570.0f, 140.0f, 48.0f},   {"a_player", "title", 1560.0f, 80.0f, 70.0f, 7.0f},
    {"b_wolf", "online", 280.0f, 360.0f, 96.0f, 38.0f},      {"b_wolf", "offline", 460.0f, 464.0f, 96.0f, 46.0f},
    {"b_wolf", "initial", 200.0f, 610.0f, 96.0f, 57.0f},     {"b_wolf", "resume", 380.0f, 714.0f, 96.0f, 64.0f},
    {"b_wolf", "begin", 760.0f, 650.0f, 128.0f, 60.0f},      {"b_wolf", "title", 110.0f, 90.0f, 72.0f, 18.0f},
    {"c_campfire", "online", 960.0f, 790.0f, 86.0f, 74.0f},  {"c_campfire", "offline", 1240.0f, 748.0f, 86.0f, 70.0f},
    {"c_campfire", "initial", 1520.0f, 730.0f, 86.0f, 69.0f}, {"c_campfire", "resume", 1800.0f, 745.0f, 86.0f, 70.0f},
    {"c_campfire", "begin", 2080.0f, 786.0f, 112.0f, 73.0f}, {"c_campfire", "title", 1560.0f, 80.0f, 70.0f, 14.0f},
};

/**
 * entry_layout_table: every place of ENTRY_ASKED on both surfaces, the second `wide` times the first. shift (the
 * counter probe) moves the asked places.
 */
inline tile_acc::Trace entry_layout_table(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"wide", "shift"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const EntryTable table = entry_table();
    const float shift = tile_acc::param_of(params, "shift");
    const bool three = entry_variants(table).size() == sizeof(ENTRY_VARIANT_NAMES) / sizeof(ENTRY_VARIANT_NAMES[0]);
    for (const char* surface : ENTRY_SURFACE_NAMES) {
        const bool wide = std::string(surface) != ENTRY_SURFACE_NAMES[0];
        const float scale = entry_scale(surface, tile_acc::param_of(params, "wide"));
        for (const EntryAskedPlace& asked : ENTRY_ASKED) {
            EntryLayout layout;
            const bool read = entry_layout(table, asked.variant, surface, layout);
            UiPoint at = layout.title.at;
            float size = layout.title.size;
            for (const EntryButton& button : layout.buttons) {
                at = button.name == asked.name ? button.place.centre : at;
                size = button.name == asked.name ? button.place.radius : size;
            }
            const float x = asked.x * scale + shift;
            const float y = wide ? layout.height * asked.high * 0.01f : asked.y;
            const bool right = read && three && entry_same(at.x, x) && entry_same(at.y, y) &&
                               entry_same(size, asked.size * scale);
            if (!right && shift == 0.0f) {
                std::printf("entry_layout_table: %s %s on %s at %.1f %.1f size %.1f\n", asked.variant, asked.name,
                            surface, static_cast<double>(at.x), static_cast<double>(at.y), static_cast<double>(size));
            }
            tile_acc::record(trace, "wrong", right ? 0.0f : 1.0f);
        }
    }
    return trace;
}

/**
 * entry_pick_series: `draws` draws of the series of `seed`, the client started anew behind every `restart` of them.
 * plain 1 (the counter probe) draws without the rule against a repeat.
 */
inline tile_acc::Trace entry_pick_series(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"draws", "seed", "pictures", "restart", "share_from", "share_to", "plain"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const auto draws = static_cast<uint32_t>(tile_acc::param_of(params, "draws"));
    const auto seed = static_cast<uint32_t>(tile_acc::param_of(params, "seed"));
    const auto pictures = static_cast<uint32_t>(tile_acc::param_of(params, "pictures"));
    const auto restart = static_cast<uint32_t>(tile_acc::param_of(params, "restart"));
    const bool plain = tile_acc::param_of(params, "plain") > 0.5f;
    if (pictures == 0u || restart == 0u || draws == 0u) {
        return trace;
    }
    std::vector<uint32_t> shown(pictures, 0u);
    std::string line;
    uint32_t last = pictures;
    uint32_t wrong = 0u;
    VivariumEntryPick pick;
    for (uint32_t draw = 0u; draw < draws; ++draw) {
        if (draw % restart == 0u) {
            pick = VivariumEntryPick{};
            pick.begin(plain ? seed + draw : seed, pictures, plain ? std::string() : line);
        }
        const uint32_t drawn = pick.next();
        line = pick.stored();
        wrong += drawn >= pictures || drawn == last ? 1u : 0u;
        shown[drawn % pictures] += 1u;
        last = drawn;
    }
    for (uint32_t picture = 0u; picture < pictures; ++picture) {
        const float share = 100.0f * static_cast<float>(shown[picture]) / static_cast<float>(draws);
        const bool held = share >= tile_acc::param_of(params, "share_from") &&
                          share <= tile_acc::param_of(params, "share_to");
        std::printf("entry_pick_series: picture %u in %.2f %%\n", picture, static_cast<double>(share));
        wrong += held ? 0u : 1u;
    }
    tile_acc::record(trace, "wrong", static_cast<float>(wrong));
    return trace;
}

/** Whether SHA holds the picture `name` of the menu as a picture of the kind its name says. */
inline bool entry_picture_holds(const std::string& name) {
    const std::string bytes = ase::fileio::read_text(ase::fileio::path_join(
        ASE_ADP_GODOT_ACCEPTANCE_DIR,
        "../../../clients/sha-client-web/sha-web-resources/generated/avt/loader/" + name));
    return bytes.compare(0u, 4u, "RIFF") == 0 && bytes.compare(8u, 4u, "WEBP") == 0;
}

/**
 * entry_surface_files: the phone, the 4K window and a tablet, whose proportions stand nearer to the 4K window. swap 1
 * (the counter probe) asks for the surface of the other screen.
 */
inline tile_acc::Trace entry_surface_files(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"phone_w", "phone_h", "wide_w", "wide_h", "tablet_w", "tablet_h", "swap"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const EntryTable table = entry_table();
    const bool swap = tile_acc::param_of(params, "swap") > 0.5f;
    for (const std::string screen : {"phone", "wide", "tablet"}) {
        const float width = tile_acc::param_of(params, screen + "_w");
        const float height = tile_acc::param_of(params, screen + "_h");
        const std::string surface = entry_surface(table, width, height);
        const std::string asked = ENTRY_SURFACE_NAMES[(screen == "phone") != swap ? 0u : 1u];
        for (const std::string& variant : entry_variants(table)) {
            EntryLayout layout;
            bool right = surface == asked && entry_layout(table, variant, surface, layout);
            const std::string size = asked == ENTRY_SURFACE_NAMES[0] ? "pixel8_2400x1080" : "4k_3840x2160";
            right = right && layout.picture == "vivarium_entry_" + variant + "_" + size + ".webp";
            right = right && layout.picture_fire_off == "vivarium_entry_" + variant + "_" + size + "_fire_off.webp";
            right = right && entry_picture_holds(layout.picture) && entry_picture_holds(layout.picture_fire_off);
            right = right && layout.fire == (variant != "b_wolf");
            // the flame stands in the light it throws, and that light in the picture
            const EntryFlame& flame = layout.flame;
            const UiBox& lit = flame.region;
            right = right && (!layout.fire || (flame.height > 0.0f && flame.half > 0.0f && flame.reach > 0.0f &&
                                               lit.left >= 0.0f && lit.top >= 0.0f &&
                                               lit.left + lit.width <= layout.width &&
                                               lit.top + lit.height <= layout.height && flame.foot.x >= lit.left &&
                                               flame.foot.x <= lit.left + lit.width && flame.foot.y >= lit.top &&
                                               flame.foot.y <= lit.top + lit.height));
            // the picture stands whole on the screen and is never drawn larger than it is
            const EntryFit fit = entry_fit(layout, width, height);
            right = right && fit.scale > 0.0f && fit.scale <= 1.0f && fit.left >= -ENTRY_PIXEL && fit.top >= -ENTRY_PIXEL;
            tile_acc::record(trace, "wrong", right ? 0.0f : 1.0f);
        }
    }
    return trace;
}

/** Whether `switches` stand with `online` and `resume` lit, show the second row only offline and start `mode`. */
inline bool entry_stands(VivariumStartSwitches switches, bool online, bool resume, uint8_t mode) {
    bool right = switches.lit("online") == online && switches.lit("offline") == !online;
    right = right && switches.lit("resume") == resume && switches.lit("initial") == !resume;
    for (const char* name : ENTRY_BUTTON_NAMES) {
        const bool second = std::string(name) == "initial" || std::string(name) == "resume";
        right = right && switches.shows(name) == (!second || !online);
    }
    return right && switches.chosen() == mode && switches.tap("begin") == mode;
}

/** The lines of every picture that touch a hidden button of `switches`. */
inline uint32_t entry_links_hidden(const EntryTable& table, const VivariumStartSwitches& switches) {
    uint32_t wrong = 0u;
    for (const char* surface : ENTRY_SURFACE_NAMES) {
        for (const char* variant : ENTRY_VARIANT_NAMES) {
            EntryLayout layout;
            wrong += entry_layout(table, variant, surface, layout) ? 0u : 1u;
            uint32_t drawn = 0u;
            for (const EntryLink& link : layout.links) {
                const std::vector<UiPoint> points = entry_link_shown(link, switches);
                drawn += points.size() > 1u ? 1u : 0u;
                for (const EntryButton& button : layout.buttons) {
                    for (const UiPoint& at : points) {
                        const bool here = entry_same(at.x, button.place.centre.x) && entry_same(at.y, button.place.centre.y);
                        wrong += here && !switches.shows(button.name) ? 1u : 0u;
                    }
                }
            }
            wrong += drawn == 0u ? 1u : 0u;  // the shown buttons stay joined
        }
    }
    return wrong;
}

/**
 * entry_switches: the menu opens on offline and the last state, and every way through the switches starts the mode
 * they show. turned 1 (the counter probe) opens it on the left one of both rows.
 */
inline tile_acc::Trace entry_switches(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"turned"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const EntryTable table = entry_table();
    VivariumStartSwitches switches;
    if (tile_acc::param_of(params, "turned") > 0.5f) {
        (void)switches.tap("initial");
        (void)switches.tap("online");
    }
    const auto note = [&trace](const char* step, bool right) {
        if (!right) {
            std::printf("entry_switches: %s\n", step);
        }
        tile_acc::record(trace, "wrong", right ? 0.0f : 1.0f);
    };
    note("opening", entry_stands(switches, false, true, GODOT_START_MODE_OFFLINE_RESUME));
    bool drawn = true;
    for (const char* surface : ENTRY_SURFACE_NAMES) {
        for (const char* variant : ENTRY_VARIANT_NAMES) {
            EntryLayout layout;
            drawn = drawn && entry_layout(table, variant, surface, layout) && layout.buttons.size() == 5u;
            for (const EntryButton& button : layout.buttons) {
                drawn = drawn && (button.name == "begin" ? button.state == "primary"
                                                         : (button.state == "active") == switches.lit(button.name));
            }
        }
    }
    note("the layout rests on the opening", drawn);
    note("offline lines", entry_links_hidden(table, switches) == 0u);

    note("initial taps", switches.tap("initial") == GODOT_START_MODE_NONE);
    note("a new world", entry_stands(switches, false, false, GODOT_START_MODE_OFFLINE_INITIAL));
    note("resume taps", switches.tap("resume") == GODOT_START_MODE_NONE);
    note("the last state", entry_stands(switches, false, true, GODOT_START_MODE_OFFLINE_RESUME));
    note("online taps", switches.tap("online") == GODOT_START_MODE_NONE);
    note("online", entry_stands(switches, true, true, GODOT_START_MODE_ONLINE));
    note("online lines", entry_links_hidden(table, switches) == 0u);
    note("a hidden button taps", switches.tap("initial") == GODOT_START_MODE_NONE);
    note("a hidden button switches nothing", entry_stands(switches, true, true, GODOT_START_MODE_ONLINE));
    note("offline taps", switches.tap("offline") == GODOT_START_MODE_NONE);
    note("the row stands as it stood", entry_stands(switches, false, true, GODOT_START_MODE_OFFLINE_RESUME));
    return trace;
}

/**
 * entry_inside: every part of the menu in every picture on both surfaces. grow (the counter probe) makes each part
 * that many times its size about its middle.
 */
inline tile_acc::Trace entry_inside(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"title_letters", "lines", "line_letters", "badge_letters", "grow"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const EntryTable table = entry_table();
    const auto advance = table.numbers.find("letter_advance");
    const float grow = tile_acc::param_of(params, "grow");
    for (const char* surface : ENTRY_SURFACE_NAMES) {
        for (const char* variant : ENTRY_VARIANT_NAMES) {
            EntryLayout layout;
            if (!entry_layout(table, variant, surface, layout) || advance == table.numbers.end()) {
                tile_acc::record(trace, "wrong", 1.0f);
                continue;
            }
            const std::vector<UiBox> boxes = entry_boxes(
                layout, static_cast<float>(advance->second),
                static_cast<uint32_t>(tile_acc::param_of(params, "title_letters")),
                static_cast<uint32_t>(tile_acc::param_of(params, "lines")),
                static_cast<uint32_t>(tile_acc::param_of(params, "line_letters")),
                static_cast<uint32_t>(tile_acc::param_of(params, "badge_letters")));
            for (const UiBox& box : boxes) {
                const float wider = box.width * (grow - 1.0f) * 0.5f;
                const float higher = box.height * (grow - 1.0f) * 0.5f;
                const bool in = box.left - wider >= 0.0f && box.top - higher >= 0.0f &&
                                box.left + box.width + wider <= layout.width &&
                                box.top + box.height + higher <= layout.height;
                if (!in && grow == 1.0f) {
                    std::printf("entry_inside: %s on %s at %.1f %.1f, %.1f by %.1f\n", variant, surface,
                                static_cast<double>(box.left), static_cast<double>(box.top),
                                static_cast<double>(box.width), static_cast<double>(box.height));
                }
                tile_acc::record(trace, "wrong", in ? 0.0f : 1.0f);
            }
        }
    }
    return trace;
}

}  // namespace ase::adp::godot::test
