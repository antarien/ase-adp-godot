#pragma once

/**
 * ASE GODOT ADAPTER - VIVARIUM ENTRY LAYOUT
 *
 * @file        godot_vivarium_entry_layout.hpp
 * @brief       The places, measures and colour names of the entry menu, read from the layout file of SHA
 * @description PLAN_ASE_VIVARIUM_PREP_LOADER AP 13, sections 13.B and 13.C. The entry menu stands before the loading
 *              screen in one of three pictures. Every figure of it lives in avt_entry_menu.json of SHA, which the
 *              cascade carries to res://config/; this unit reads it and hands places and measures to the building
 *              blocks (UiHexButton, UiLink, UiBadge, UiVersionLines), which know nothing of the menu. A colour is the
 *              name of a token of colors.json, never a value.
 *
 *              The file arrives as an EntryTable, every leaf of it under its path, so the layout is the same whether
 *              Godot's reader or that of a test program opened the file. Without a Godot type: the criteria
 *              AC-AVT-ADP-GODOT-0035, 0037 and 0038 judge it without a window.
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

#include <ase/adp/godot/godot_hud_ui_badge.hpp>
#include <ase/adp/godot/godot_hud_ui_box.hpp>
#include <ase/adp/godot/godot_hud_ui_hex_look.hpp>
#include <ase/adp/godot/godot_hud_ui_version_lines.hpp>
#include <ase/adp/godot/godot_vivarium_start_switches.hpp>

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** The layout file, every leaf under its path: "variants.b_wolf.pixel8.online.0". A truth value is the number 0 or 1. */
struct EntryTable {
    std::map<std::string, double>      numbers;
    std::map<std::string, std::string> words;
};

/** The title of the menu, its upper left corner at `at`. */
struct EntryTitle {
    UiPoint     at;
    float       size = 0.0f;
    float       spacing = 0.0f;     // free pixels between two letters
    uint32_t    weight = 0u;        // weight of the face
    std::string ink;                // colour name of the letters
    std::string rule;               // colour name of the line under it
    float       rule_share = 0.0f;  // from its upper edge down to the line, a share of its size
    float       rule_width = 0.0f;
};

/** One button of the menu. */
struct EntryButton {
    std::string name;   // online, offline, initial, resume or begin
    std::string state;  // active, inactive or primary
    UiHexPlace  place;
};

/** The colour names of a state. */
struct EntryState {
    std::string face;
    std::string edge;
    std::string glyph;
    std::string label;
    bool        halo = false;
};

/** One line between buttons. */
struct EntryLink {
    std::vector<std::string> names;  // the buttons it joins; one per point where it runs straight through them
    std::vector<UiPoint>     points;
    float                    width = 0.0f;
    std::string              tone;        // colour name
    uint32_t                 alpha = 0u;  // 0 to 255
};

/** One small hexagon of the picture's decoration. */
struct EntrySpore {
    UiHexPlace  place;
    std::string tone;  // colour name of its line
    std::string face;  // colour name of its ground
};

/** A shade over the picture, from the column `left` to the column `right`. */
struct EntryShade {
    float       left = 0.0f;
    float       right = 0.0f;
    std::string tone;              // colour name
    uint32_t    alpha_left = 0u;   // 0 to 255
    uint32_t    alpha_right = 0u;  // 0 to 255
};

/** A band under an arc, the arc its upper edge. */
struct EntryArc {
    std::vector<UiPoint> points;
    float                band = 0.0f;  // height of the band
    std::string          tone;         // colour name of the band
    uint32_t             alpha = 0u;
    std::string          rim;          // colour name of the arc's line
    float                rim_width = 0.0f;
    uint32_t             rim_alpha = 0u;
};

/** Where the fire of a picture burns, in pixels of that picture. */
struct EntryFlame {
    UiBox   region;         // the part of the picture its light reaches
    UiPoint foot;           // where the flame stands on the wood
    float   height = 0.0f;  // of the flame
    float   half = 0.0f;    // its width to either side
    float   reach = 0.0f;   // how far its light falls
};

/** The picture of the loading screen, in its own pixels. */
struct EntryLoading {
    std::string picture;  // file name of the picture with its fire
    float       width = 0.0f;
    float       height = 0.0f;
    EntryFlame  flame;
};

/** The whole menu in one picture on one surface, in pixels of that surface. */
struct EntryLayout {
    std::string                       variant;
    std::string                       surface;
    float                             width = 0.0f;
    float                             height = 0.0f;
    std::string                       picture;           // file name of the picture
    std::string                       picture_fire_off;  // file name of the same picture without its fire
    bool                              fire = false;      // the picture carries a fire the shader draws
    EntryFlame                        flame;             // where it burns, while fire
    EntryTitle                        title;
    UiHexLook                         button;
    UiBadgeLook                       badge;
    UiVersionLook                     versions;
    std::string                       version_ink;  // colour name of the version lines
    std::vector<EntryButton>          buttons;
    std::map<std::string, EntryState> states;
    std::vector<EntryLink>            links;
    std::vector<EntrySpore>           spores;
    std::vector<EntryShade>           shades;
    std::vector<EntryArc>             arcs;
};

/** Where a layout stands on a surface: `scale` times its size, its upper left corner at left, top. */
struct EntryFit {
    float scale = 1.0f;
    float left = 0.0f;
    float top = 0.0f;
};

/** The pictures of the menu, in the order of their names. */
[[nodiscard]] std::vector<std::string> entry_variants(const EntryTable& table);

/** The surface of the file for a screen of `width` by `height`: the one of the nearest proportions, the larger of two. */
[[nodiscard]] std::string entry_surface(const EntryTable& table, float width, float height);

/** Reads the menu in the picture `variant` on `surface`; false with the missing leaf in `failed`. */
bool entry_layout_read(const EntryTable& table, const std::string& variant, const std::string& surface,
                       EntryLayout& layout, std::string& failed);

/** Reads the picture of the loading screen; false with the missing leaf in `failed`. */
bool entry_loading_read(const EntryTable& table, EntryLoading& loading, std::string& failed);

/** Where `layout` stands on a screen of `width` by `height`: centred, never larger than it is and never cut. */
[[nodiscard]] EntryFit entry_fit(const EntryLayout& layout, float width, float height);

/**
 * The points of `link` while `switches` hide a button: a line through the buttons leaves the hidden ones out, every other
 * line of a hidden button has none.
 */
[[nodiscard]] std::vector<UiPoint> entry_link_shown(const EntryLink& link, const VivariumStartSwitches& switches);

/** The line of the screen at which `lines` version lines begin, where `fit` lays `layout` on it. */
[[nodiscard]] inline float entry_versions_top(const EntryLayout& layout, const EntryFit& fit, uint32_t lines) {
    const UiBox surface{0.0f, 0.0f, layout.width, layout.height};
    return fit.top + fit.scale * ui_version_row(layout.versions, surface, lines, 0u).top;
}

/**
 * The rectangles of every part a reader looks at: the buttons, the title of `title_letters` letters, each version line
 * of `version_letters` letters with its badge of `badge_letters` letters, and the links. `advance` is the width of one
 * letter as a share of the size of its face.
 */
[[nodiscard]] std::vector<UiBox> entry_boxes(const EntryLayout& layout, float advance, uint32_t title_letters,
                                             uint32_t version_lines, uint32_t version_letters,
                                             uint32_t badge_letters);

}  // namespace ase::adp::godot
