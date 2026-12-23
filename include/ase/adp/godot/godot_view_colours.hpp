#pragma once

/**
 * ASE GODOT ADAPTER - THE COLOURS OF THE VIEW
 *
 * @file        godot_view_colours.hpp
 * @brief       Every colour the view draws with, each read from the one palette of SHA
 * @description THE ONE PALETTE IS colors.ts OF SHA (sha-web-styles). It comes down to the product as colors.json, and
 *              bind_view_colours fills this struct from it by token: the start screen and the surfaces of the view from
 *              section 26 (AVT_LOADER_*), the stand, the ground, the rock and the stand-in of a missing file from
 *              section 27 (AVT_STAND_*, AVT_GROUND_*, AVT_ROCK_*, AVT_ASSET_*), the soil water from section 25. No
 *              colour stands in this unit; a token colors.json does not carry refuses the configuration.
 *
 *              Every value is 0xRRGGBBAA. Until the palette is bound each is 0, which draws nothing.
 *
 *              No Godot type: the scene, the asset binding and the host tests hold it alike.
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

#include <cstdint>

namespace ase::adp::godot {

constexpr uint32_t GODOT_TILE_STATES = 3u;        // what a tile of the start screen shows: waiting, active, done
constexpr uint32_t GODOT_ROCK_COLOUR_SLOTS = 14u;  // the rock of the ground mix and the thirteen rock classes

/** The colours of the view, 0xRRGGBBAA each. */
struct VivariumColours {
    // the surfaces and words of the view
    uint32_t background = 0u;    // behind everything
    uint32_t header = 0u;        // the band behind the title and the build line
    uint32_t text = 0u;          // regular text
    uint32_t text_dim = 0u;      // secondary text
    uint32_t text_meta = 0u;     // times and versions
    uint32_t text_pending = 0u;  // the words of what has not begun
    uint32_t button = 0u;        // the face of an enabled button
    uint32_t button_off = 0u;    // the face of a disabled button
    uint32_t selection = 0u;     // the frame around the selected patch
    uint32_t error = 0u;         // the error panel

    // the start screen; the tile states stand in the order waiting, active, done (GODOT_TILE_*)
    uint32_t tile_surface[GODOT_TILE_STATES] = {};
    uint32_t tile_border[GODOT_TILE_STATES] = {};
    uint32_t tile_dot[GODOT_TILE_STATES] = {};
    uint32_t progress_track = 0u;  // the trough of the bar
    uint32_t progress_start = 0u;  // the left end of the filled bar
    uint32_t progress_end = 0u;    // the right end of the filled bar
    uint32_t spinner_lead = 0u;    // the head of the spinner
    uint32_t spinner_trail = 0u;   // the tail of the spinner

    // the stand of a patch
    uint32_t soil = 0u;         // bare soil
    uint32_t seed = 0u;         // seed dots, a winged nutlet
    uint32_t sprout = 0u;       // a seedling
    uint32_t grow = 0u;         // a growing stand
    uint32_t mature = 0u;       // a mature stand
    uint32_t wilted = 0u;       // a wilted stand
    uint32_t dead = 0u;         // a dead stand
    uint32_t unknown = 0u;      // a code the view does not know
    uint32_t water = 0u;        // the filled part of the soil water bar
    uint32_t water_track = 0u;  // its empty part

    // the ground shader
    uint32_t ground_bank = 0u;                      // an open bank
    uint32_t ground_bed = 0u;                       // the bed of a brook
    uint32_t ground_sand = 0u;                      // sand of the ground mix
    uint32_t ground_grid = 0u;                      // grid and contour lines
    uint32_t rock[GODOT_ROCK_COLOUR_SLOTS] = {};  // slot 0 the rock of the mix, 1 to 13 a rock class

    // what a role is drawn in while its file is missing
    uint32_t bark = 0u;
    uint32_t bark_base = 0u;
    uint32_t wood = 0u;
    uint32_t meadow = 0u;
    uint32_t forest = 0u;
    uint32_t leaf = 0u;
    uint32_t male = 0u;
    uint32_t female = 0u;
    uint32_t fruit = 0u;
    uint32_t cap = 0u;
    uint32_t missing = 0u;  // a name without a colour of its own
};

}  // namespace ase::adp::godot
