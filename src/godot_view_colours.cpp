/**
 * ASE GODOT ADAPTER - THE COLOURS OF THE VIEW
 *
 * @file        godot_view_colours.cpp
 * @brief       Reads every colour of the view from the palette of SHA, colors.json
 * @description See godot_view_colours.hpp. One row per colour: the token of colors.ts and the place it fills. The
 *              badge colours of the status chain come along (section 9, STATUS_SEED to STATUS_STABLE).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_view_colours_bind.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>
#include <ase/adp/godot/godot_start_tiles.hpp>

#include <godot_cpp/variant/color.hpp>

#include <cstdint>
#include <map>
#include <string>

namespace ase::adp::godot {

namespace {

/** The colour `token` of colors.json as 0xRRGGBBAA into `out`; false and the token in `failed` without it. */
bool bind_colour(const UiTheme& theme, const std::string& token, uint32_t& out, std::string& failed) {
    ::godot::Color colour;
    if (!theme.color(token, colour)) {
        failed = "colors.json " + token;
        return false;
    }
    out = static_cast<uint32_t>(colour.to_rgba32());
    return true;
}

}  // anonymous namespace

bool bind_view_colours(const UiTheme& theme, VivariumColours& colours, std::map<std::string, uint32_t>& badges,
                       std::string& failed) {
    VivariumColours read;
    struct {
        const char* token;
        uint32_t*   out;
    } const rows[] = {
        {"AVT_LOADER_BACKDROP_GROUND", &read.background},
        {"AVT_LOADER_TILE_SURFACE_BASE", &read.header},
        {"AVT_LOADER_TEXT_TITLE", &read.text},
        {"AVT_LOADER_TEXT_SUBTITLE", &read.text_dim},
        {"AVT_LOADER_TEXT_META", &read.text_meta},
        {"AVT_LOADER_TEXT_PENDING", &read.text_pending},
        {"AVT_LOADER_TILE_SURFACE_READY", &read.button},
        {"AVT_LOADER_TILE_SURFACE_PENDING", &read.button_off},
        {"AVT_LOADER_TILE_BORDER_PRELOAD", &read.selection},
        {"AVT_LOADER_ERROR_ACCENT", &read.error},
        {"AVT_LOADER_TILE_SURFACE_PENDING", &read.tile_surface[GODOT_TILE_WAITING]},
        {"AVT_LOADER_TILE_SURFACE_PRELOAD", &read.tile_surface[GODOT_TILE_ACTIVE]},
        {"AVT_LOADER_TILE_SURFACE_READY", &read.tile_surface[GODOT_TILE_DONE]},
        {"AVT_LOADER_TILE_BORDER_PENDING", &read.tile_border[GODOT_TILE_WAITING]},
        {"AVT_LOADER_TILE_BORDER_PRELOAD", &read.tile_border[GODOT_TILE_ACTIVE]},
        {"AVT_LOADER_TILE_BORDER_READY", &read.tile_border[GODOT_TILE_DONE]},
        {"AVT_LOADER_TILE_DOT_PENDING", &read.tile_dot[GODOT_TILE_WAITING]},
        {"AVT_LOADER_TILE_DOT_PRELOAD", &read.tile_dot[GODOT_TILE_ACTIVE]},
        {"AVT_LOADER_TILE_DOT_READY", &read.tile_dot[GODOT_TILE_DONE]},
        {"AVT_LOADER_PROGRESS_TRACK", &read.progress_track},
        {"AVT_LOADER_PROGRESS_FILL_START", &read.progress_start},
        {"AVT_LOADER_PROGRESS_FILL_END", &read.progress_end},
        {"AVT_LOADER_SPINNER_LEAD", &read.spinner_lead},
        {"AVT_LOADER_SPINNER_TRAIL", &read.spinner_trail},
        {"AVT_STAND_SOIL", &read.soil},
        {"AVT_STAND_SEED", &read.seed},
        {"AVT_STAND_SPROUT", &read.sprout},
        {"AVT_STAND_GROW", &read.grow},
        {"AVT_STAND_MATURE", &read.mature},
        {"AVT_STAND_WILTED", &read.wilted},
        {"AVT_STAND_DEAD", &read.dead},
        {"AVT_STAND_UNKNOWN", &read.unknown},
        {"DOMAIN_WATER", &read.water},
        {"AVT_LOADER_PROGRESS_TRACK", &read.water_track},
        {"AVT_GROUND_BANK", &read.ground_bank},
        {"AVT_GROUND_BED", &read.ground_bed},
        {"AVT_GROUND_SAND", &read.ground_sand},
        {"AVT_GROUND_GRID", &read.ground_grid},
        // the rock classes in the order of HUB_LITH_CHK_CLASS, slot 0 the rock of the mix
        {"AVT_GROUND_ROCK", &read.rock[0]},
        {"AVT_ROCK_GRAVEL", &read.rock[1]},
        {"AVT_ROCK_SAND", &read.rock[2]},
        {"AVT_ROCK_SILTY_SAND", &read.rock[3]},
        {"AVT_ROCK_SILT", &read.rock[4]},
        {"AVT_ROCK_TILL", &read.rock[5]},
        {"AVT_ROCK_CLAY", &read.rock[6]},
        {"AVT_ROCK_SHALE", &read.rock[7]},
        {"AVT_ROCK_CRYSTAL", &read.rock[8]},
        {"AVT_ROCK_SANDSTONE", &read.rock[9]},
        {"AVT_ROCK_LIMESTONE", &read.rock[10]},
        {"AVT_ROCK_KARST", &read.rock[11]},
        {"AVT_ROCK_FRACTURED", &read.rock[12]},
        {"AVT_ROCK_BASALT", &read.rock[13]},
        {"AVT_ASSET_BARK", &read.bark},
        {"AVT_ASSET_BARK_BASE", &read.bark_base},
        {"AVT_ASSET_WOOD", &read.wood},
        {"AVT_ASSET_MEADOW", &read.meadow},
        {"AVT_ASSET_FOREST", &read.forest},
        {"AVT_ASSET_LEAF", &read.leaf},
        {"AVT_ASSET_MALE", &read.male},
        {"AVT_ASSET_FEMALE", &read.female},
        {"AVT_ASSET_FRUIT", &read.fruit},
        {"AVT_ASSET_CAP", &read.cap},
        {"AVT_ASSET_MISSING", &read.missing},
    };
    for (const auto& row : rows) {
        if (!bind_colour(theme, row.token, *row.out, failed)) {
            return false;
        }
    }
    badges.clear();
    for (const char* status : GODOT_STATUS_CHAIN) {
        if (!bind_colour(theme, start_status_token(status), badges[status], failed)) {
            return false;
        }
    }
    colours = read;
    return true;
}

}  // namespace ase::adp::godot
