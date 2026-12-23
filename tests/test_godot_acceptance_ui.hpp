#pragma once

/**
 * ASE ADAPTER TESTS - THE SCENARIOS OF THE BUILDING BLOCKS OF THE INTERFACE
 *
 * @file        test_godot_acceptance_ui.hpp
 * @brief       ui_badge, ui_version_lines, ui_hex_button, ui_link: where and how the blocks stand, without a window
 * @description AC-AVT-ADP-GODOT-0031 to 0034, AP 13 of PLAN_ASE_VIVARIUM_PREP_LOADER, over the code the screens draw
 *              from (godot_hud_ui_badge.hpp, _version_lines.hpp, _hex_look.hpp, _link.hpp) and the layout file of SHA.
 *
 *                ui_badge          one sample per state of the maturity chain; wrong counts a ground, a word or a
 *                                  measure beside the asked one.
 *                ui_version_lines  one sample per line, picture and surface; wrong counts a badge or a text beside its
 *                                  asked place.
 *                ui_hex_button     one sample per picture and button; wrong counts a state or a colour beside the
 *                                  asked one and a tap answered outside the hexagon or refused inside it.
 *                ui_link           one sample per line of the three pictures; wrong counts a place beside the asked
 *                                  curve.
 *
 *              Every number comes from the criterion; a parameter it does not name stops the scenario with an empty
 *              trace. test_godot_acceptance.cpp names the scenarios in scenario_named.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_acceptance_tiles.hpp"

#include <ase/adp/godot/godot_hud_ui_badge.hpp>
#include <ase/adp/godot/godot_hud_ui_hex_look.hpp>
#include <ase/adp/godot/godot_hud_ui_link.hpp>
#include <ase/adp/godot/godot_hud_ui_version_lines.hpp>
#include <ase/adp/godot/godot_vivarium_entry_layout.hpp>

#include <ase/json/json.hpp>

#include <cctype>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

inline constexpr float ENTRY_PIXEL = 0.01f;  // pixels two places may differ by: the arithmetic of a float

inline const char* const ENTRY_VARIANT_NAMES[] = {"a_player", "b_wolf", "c_campfire"};
inline const char* const ENTRY_SURFACE_NAMES[] = {"pixel8", "4k"};
inline const char* const ENTRY_BUTTON_NAMES[] = {"online", "offline", "initial", "resume", "begin"};

/** Files every leaf of `node` in `table` under its path. */
inline void entry_leaves(const ase::json::Json& node, const std::string& path, EntryTable& table) {
    if (node.is_object()) {
        for (auto item = node.begin(); item != node.end(); ++item) {
            entry_leaves(*item, path.empty() ? item.key() : path + "." + item.key(), table);
        }
    } else if (node.is_array()) {
        for (std::size_t i = 0u; i < node.size(); ++i) {
            entry_leaves(node[i], path + "." + std::to_string(i), table);
        }
    } else if (node.is_boolean()) {
        table.numbers[path] = node.get<bool>() ? 1.0 : 0.0;
    } else if (node.is_number()) {
        table.numbers[path] = node.get<double>();
    } else if (node.is_string()) {
        table.words[path] = node.get<std::string>();
    }
}

/** A file of the styles of SHA as text. */
inline std::string entry_style(const std::string& name) {
    return ase::fileio::read_text(ase::fileio::path_join(
        ASE_ADP_GODOT_ACCEPTANCE_DIR, "../../../clients/sha-client-web/sha-web-styles/src/" + name));
}

/** The layout file of SHA. */
inline EntryTable entry_table() {
    EntryTable table;
    const ase::json::Json file = ase::json::Json::parse(entry_style("avt_entry_menu.json"), nullptr, false);
    if (!file.is_discarded()) {
        entry_leaves(file, "", table);
    }
    return table;
}

inline float entry_versions_line(float width, float height) {
    const EntryTable table = entry_table();
    float line = height;
    for (const std::string& variant : entry_variants(table)) {
        EntryLayout layout;
        std::string failed;
        if (!entry_layout_read(table, variant, entry_surface(table, width, height), layout, failed)) {
            return 0.0f;  // a layout file that lacks it leaves the tiles no room
        }
        line = std::fmin(line, entry_versions_top(layout, entry_fit(layout, width, height), GODOT_LOAD_VERSION_LINES));
    }
    return line;
}

/** The menu in the picture `variant` on `surface`; false, with the missing leaf in the output, without it. */
inline bool entry_layout(const EntryTable& table, const std::string& variant, const std::string& surface,
                         EntryLayout& layout) {
    std::string failed;
    if (entry_layout_read(table, variant, surface, layout, failed)) {
        return true;
    }
    std::printf("entry layout %s %s: no %s\n", variant.c_str(), surface.c_str(), failed.c_str());
    return false;
}

inline bool entry_same(float a, float b) {
    return std::fabs(a - b) <= ENTRY_PIXEL;
}

/** The scale of `surface` against the first one, by which every asked measure grows: `wide` on the second. */
inline float entry_scale(const std::string& surface, float wide) {
    return surface == ENTRY_SURFACE_NAMES[0] ? 1.0f : wide;
}

/**
 * ui_badge: the badge of every state of the maturity chain, its colour the token of colors.ts. whole 1 (the counter
 * probe) asks for a ground of the whole colour.
 */
inline tile_acc::Trace ui_badge(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"refine_ground", "divisor", "weight", "size", "height", "pad", "radius", "edge", "wide",
                              "word", "whole"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const std::string colours = entry_style("colors.ts");
    const EntryTable table = entry_table();
    const bool whole = tile_acc::param_of(params, "whole") > 0.5f;
    const auto divisor = static_cast<uint32_t>(tile_acc::param_of(params, "divisor"));
    const auto refine = static_cast<uint32_t>(tile_acc::param_of(params, "refine_ground"));
    const float word = tile_acc::param_of(params, "word");
    for (const char* surface : ENTRY_SURFACE_NAMES) {
        EntryLayout layout;
        const bool read = entry_layout(table, ENTRY_VARIANT_NAMES[0], surface, layout);
        const float scale = entry_scale(surface, tile_acc::param_of(params, "wide"));
        const UiBadgeLook& look = layout.badge;
        const bool measured = look.weight == static_cast<uint32_t>(tile_acc::param_of(params, "weight")) &&
                              entry_same(look.size, tile_acc::param_of(params, "size") * scale) &&
                              entry_same(look.height, tile_acc::param_of(params, "height") * scale) &&
                              entry_same(look.pad, tile_acc::param_of(params, "pad") * scale) &&
                              entry_same(look.radius, tile_acc::param_of(params, "radius") * scale) &&
                              entry_same(look.edge, tile_acc::param_of(params, "edge") * scale);
        const UiBox box = ui_badge_place(look, word, layout.width, layout.height * 0.5f);
        const bool placed = entry_same(box.width, word + 2.0f * tile_acc::param_of(params, "pad") * scale) &&
                            entry_same(box.height, tile_acc::param_of(params, "height") * scale) &&
                            entry_same(box.left + box.width, layout.width) &&
                            entry_same(box.top + box.height * 0.5f, layout.height * 0.5f);
        for (const char* status : GODOT_STATUS_CHAIN) {
            const std::string token = start_status_token(status);
            const uint32_t colour = start_tile_colour(tile_colour_word(colours, token));
            const uint32_t ground = whole ? colour : ui_badge_ground(colour);
            uint32_t asked = colour & 0xFFu;
            for (uint32_t channel = 8u; channel < 32u; channel += 8u) {
                asked |= (((colour >> channel) & 0xFFu) / divisor) << channel;
            }
            std::string capitals = status;
            for (char& letter : capitals) {
                letter = static_cast<char>(std::toupper(static_cast<unsigned char>(letter)));
            }
            bool right = read && measured && placed && colour != 0u && ground == asked;
            right = right && ui_badge_word(status) == capitals;
            right = right && (std::string(status) != "refine" || ground >> 8u == refine);
            if (!right) {
                std::printf("ui_badge: %s on %s ground %06x, asked %06x\n", status, surface, ground >> 8u, asked >> 8u);
            }
            tile_acc::record(trace, "wrong", right ? 0.0f : 1.0f);
        }
    }
    return trace;
}

/**
 * ui_version_lines: three lines in every picture on both surfaces, each with a badge badge_w wide. left 1 (the counter
 * probe) reads the place of the text as its badge's.
 */
inline tile_acc::Trace ui_version_lines(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"lines", "badge_w", "weight", "size", "gap", "line", "right", "bottom", "bottom_c", "wide",
                              "left"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const EntryTable table = entry_table();
    const auto lines = static_cast<uint32_t>(tile_acc::param_of(params, "lines"));
    const float badge_w = tile_acc::param_of(params, "badge_w");
    const bool left = tile_acc::param_of(params, "left") > 0.5f;
    for (const char* surface : ENTRY_SURFACE_NAMES) {
        const float scale = entry_scale(surface, tile_acc::param_of(params, "wide"));
        for (const char* variant : ENTRY_VARIANT_NAMES) {
            EntryLayout layout;
            const bool read = entry_layout(table, variant, surface, layout);
            const bool third = std::string(variant) == ENTRY_VARIANT_NAMES[2];
            const float bottom = tile_acc::param_of(params, third ? "bottom_c" : "bottom") * scale;
            const float line = tile_acc::param_of(params, "line") * scale;
            const float right_edge = layout.width - tile_acc::param_of(params, "right") * scale;
            const bool face = layout.versions.weight == static_cast<uint32_t>(tile_acc::param_of(params, "weight")) &&
                              entry_same(layout.versions.size, tile_acc::param_of(params, "size") * scale);
            for (uint32_t i = 0u; i < lines; ++i) {
                const UiBox row = ui_version_row(layout.versions, UiBox{0.0f, 0.0f, layout.width, layout.height}, lines, i);
                const UiBox badge = ui_badge_place(layout.badge, badge_w - 2.0f * layout.badge.pad, row.left + row.width,
                                                   row.top + row.height * 0.5f);
                const float text = left ? badge.left : ui_version_text_right(layout.versions, row, badge.width);
                const float asked_top = layout.height - bottom - line * static_cast<float>(lines - i);
                const bool right = read && face && entry_same(badge.left + badge.width, right_edge) &&
                                   entry_same(row.top, asked_top) && entry_same(row.height, line) &&
                                   entry_same(text, right_edge - badge_w - tile_acc::param_of(params, "gap") * scale);
                tile_acc::record(trace, "wrong", right ? 0.0f : 1.0f);
            }
        }
    }
    return trace;
}

/** The colour `token` of colors.ts as 0xRRGGBBAA. */
inline uint32_t entry_colour(const std::string& colours, const std::string& token) {
    return start_tile_colour(tile_colour_word(colours, token));
}

/**
 * ui_hex_button: the five buttons of every picture, tapped on a ring of `taps` places just inside and just outside the
 * hexagon, `off` of its radius beside its edge. round 1 (the counter probe) judges a tap by the circle of the radius.
 */
inline tile_acc::Trace ui_hex_button(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"taps", "off", "round"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const EntryTable table = entry_table();
    const std::string colours = entry_style("colors.ts");
    const auto taps = static_cast<uint32_t>(tile_acc::param_of(params, "taps"));
    const float off = tile_acc::param_of(params, "off");
    const bool round = tile_acc::param_of(params, "round") > 0.5f;
    const std::map<std::string, std::string> asked = {{"online", "inactive"},
                                                      {"offline", "active"},
                                                      {"initial", "inactive"},
                                                      {"resume", "active"},
                                                      {"begin", "primary"}};
    for (const char* variant : ENTRY_VARIANT_NAMES) {
        EntryLayout layout;
        if (!entry_layout(table, variant, ENTRY_SURFACE_NAMES[0], layout)) {
            tile_acc::record(trace, "wrong", 1.0f);
            continue;
        }
        for (const EntryButton& button : layout.buttons) {
            const EntryState& state = layout.states[button.state];
            bool wrong = asked.at(button.name) != button.state;
            for (const std::string& token : {state.face, state.edge, state.glyph, state.label}) {
                wrong = wrong || entry_colour(colours, token) == 0u;
            }
            // an unlit state never looks like a lit one
            wrong = wrong || (button.state == "inactive") == state.halo;
            wrong = wrong || (button.state != "active" && state.face == layout.states["active"].face);
            const float apothem = button.place.radius * std::sqrt(3.0f) * 0.5f;
            for (uint32_t tap = 0u; tap < taps; ++tap) {
                const float angle = 2.0f * static_cast<float>(M_PI) * static_cast<float>(tap) / static_cast<float>(taps);
                // from the centre to the edge in this direction: the apothem over the cosine to the edge's middle
                const float sixth = static_cast<float>(M_PI) / 3.0f;
                const float beside = std::fmod(angle, sixth) - sixth * 0.5f;
                const float edge = apothem / std::cos(beside);
                for (const float side : {-off, off}) {
                    const float reach = edge + side * button.place.radius;
                    const UiPoint at{button.place.centre.x + std::cos(angle) * reach,
                                     button.place.centre.y + std::sin(angle) * reach};
                    const bool held = round ? reach <= button.place.radius
                                            : ui_hex_holds(button.place.centre, button.place.radius, at);
                    wrong = wrong || held != (side < 0.0f);
                }
            }
            tile_acc::record(trace, "wrong", wrong ? 1.0f : 0.0f);
        }
    }
    return trace;
}

/** One asked line of a picture: its ends, its bend, its width and its alpha. */
struct UiAskedLink {
    const char* variant;
    const char* from;
    const char* to;
    float       bend_x;
    float       bend_y;
    float       width;
    uint32_t    alpha;
    const char* tone;
};

/** The place of the button `name` in `layout`. */
inline UiPoint entry_button_at(const EntryLayout& layout, const std::string& name) {
    for (const EntryButton& button : layout.buttons) {
        if (button.name == name) {
            return button.place.centre;
        }
    }
    return UiPoint{};
}

/**
 * ui_link: every line of the pictures A and B against its curve at `places` places, and the arc of C against its
 * asked sine. straight 1 (the counter probe) asks for straight lines and a flat arc.
 */
inline tile_acc::Trace ui_link(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"bound_px", "a_bend_x", "a_bend_y", "a_pair_bend_y", "arc_base", "arc_rise", "arc_from",
                              "arc_span", "arc_band", "energy_alpha", "energy_width", "straight"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const EntryTable table = entry_table();
    const float bound = tile_acc::param_of(params, "bound_px");
    const float flat = tile_acc::param_of(params, "straight") > 0.5f ? 0.0f : 1.0f;
    const float bend_x = tile_acc::param_of(params, "a_bend_x");
    const float bend_y = tile_acc::param_of(params, "a_bend_y");
    const float pair = tile_acc::param_of(params, "a_pair_bend_y");
    const char* amber = "AVT_LOADER_TILE_BORDER_PRELOAD";
    const char* accent = "AVT_LOADER_BRAND_ACCENT";
    const char* green = "AVT_LOADER_TILE_DOT_READY";
    const UiAskedLink asked[] = {
        {"a_player", "begin", "online", bend_x, bend_y, 3.0f, 170u, amber},
        {"a_player", "begin", "initial", bend_x, bend_y, 3.0f, 170u, amber},
        {"a_player", "begin", "offline", bend_x, bend_y, 3.0f, 150u, accent},
        {"a_player", "begin", "resume", bend_x, bend_y, 3.0f, 150u, accent},
        {"a_player", "online", "offline", 0.0f, -pair, 2.0f, 110u, green},
        {"a_player", "initial", "resume", 0.0f, pair, 2.0f, 110u, green},
        {"b_wolf", "online", "offline", NAN, NAN, 4.0f, 110u, green},
        {"b_wolf", "initial", "resume", NAN, NAN, 4.0f, 110u, green},
        {"b_wolf", "offline", "initial", NAN, NAN, 4.0f, 150u, accent},
        {"b_wolf", "offline", "begin", NAN, NAN, 4.0f, 150u, accent},
        {"b_wolf", "resume", "begin", NAN, NAN, 4.0f, 170u, amber},
    };
    std::map<std::string, EntryLayout> layouts;
    for (const char* variant : ENTRY_VARIANT_NAMES) {
        if (!entry_layout(table, variant, ENTRY_SURFACE_NAMES[0], layouts[variant])) {
            tile_acc::record(trace, "wrong", 1.0f);
            return trace;
        }
    }
    std::map<std::string, uint32_t> row;  // the next line of each picture
    for (const UiAskedLink& ask : asked) {
        const EntryLayout& layout = layouts[ask.variant];
        const uint32_t at = row[ask.variant]++;
        bool wrong = at >= layout.links.size();
        if (!wrong) {
            const EntryLink& link = layout.links[at];
            const UiPoint from = entry_button_at(layout, ask.from);
            const UiPoint to = entry_button_at(layout, ask.to);
            wrong = !entry_same(link.width, ask.width) || link.alpha != ask.alpha || link.tone != ask.tone ||
                    link.points.size() < 2u;
            const std::size_t pieces = link.points.size() - 1u;
            for (std::size_t i = 0u; i <= pieces && !wrong; ++i) {
                const float along = static_cast<float>(i) / static_cast<float>(pieces);
                const bool end = i == 0u || i == pieces;
                if (std::isnan(ask.bend_x) && !end) {
                    continue;  // the net of B asks for its ends, not for a bend
                }
                const float bulge = std::isnan(ask.bend_x) ? 0.0f : 2.0f * along * (1.0f - along) * flat;
                const float x = from.x + (to.x - from.x) * along + (bulge > 0.0f ? bulge * ask.bend_x : 0.0f);
                const float y = from.y + (to.y - from.y) * along + (bulge > 0.0f ? bulge * ask.bend_y : 0.0f);
                wrong = std::fabs(link.points[i].x - x) > bound || std::fabs(link.points[i].y - y) > bound;
            }
        }
        if (wrong) {
            std::printf("ui_link: %s %s to %s\n", ask.variant, ask.from, ask.to);
        }
        tile_acc::record(trace, "wrong", wrong ? 1.0f : 0.0f);
    }
    const EntryLayout& third = layouts["c_campfire"];
    bool wrong = third.arcs.size() != 1u || third.links.size() != 1u || third.links[0].points.size() != 5u;
    if (!wrong) {
        wrong = !entry_same(third.arcs[0].band, tile_acc::param_of(params, "arc_band")) || third.links[0].tone != amber ||
                !entry_same(third.links[0].width, tile_acc::param_of(params, "energy_width")) ||
                third.links[0].alpha != static_cast<uint32_t>(tile_acc::param_of(params, "energy_alpha"));
        for (const UiPoint& at : third.arcs[0].points) {
            const float turn = (at.x - tile_acc::param_of(params, "arc_from")) / tile_acc::param_of(params, "arc_span");
            const float y = tile_acc::param_of(params, "arc_base") -
                            flat * tile_acc::param_of(params, "arc_rise") * std::sin(static_cast<float>(M_PI) * turn);
            wrong = wrong || turn < -0.001f || turn > 1.001f || std::fabs(at.y - y) > bound;
        }
        for (std::size_t i = 0u; i < third.links[0].points.size(); ++i) {
            const UiPoint at = entry_button_at(third, ENTRY_BUTTON_NAMES[i]);
            wrong = wrong || !entry_same(third.links[0].points[i].x, at.x) || !entry_same(third.links[0].points[i].y, at.y);
        }
    }
    tile_acc::record(trace, "wrong", wrong ? 1.0f : 0.0f);
    return trace;
}

}  // namespace ase::adp::godot::test
