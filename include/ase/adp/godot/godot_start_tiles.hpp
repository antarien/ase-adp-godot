#pragma once

/**
 * ASE GODOT ADAPTER - THE UNIT TILES OF THE START SCREEN
 *
 * @file        godot_start_tiles.hpp
 * @brief       What the start screen shows of every loaded unit: its tile, its place on the screen, its badge colour
 * @description The start screen lists every unit of the bundle and the adapter itself, one tile each: the short name
 *              and the milliseconds of its load, under them its version MM.mm.pp.BBBBB and the badge of its status,
 *              both as <unit>/VERSION holds them (PLAN_ASE_VIVARIUM_PREP_LOADER V1).
 *
 *              A TILE HAS ONE SIZE ON EVERY SCREEN, in pixels of the screen: more resolution shows more columns,
 *              never larger tiles (V3). 2400 pixels carry 10 columns, 3840 carry 17. start_load_layout places every
 *              zone of the screen, and the drawing takes each place from it.
 *
 *              EVERY UNIT IS SEEN LOADING: a unit whose load took no time at all stands as active for
 *              GODOT_TILE_FLOOR_MS before it stands as done, and the screen holds until every tile is done (V5).
 *              Units load beside one another, so any number of tiles is active at once.
 *
 *              THE TILES STAND AND LIGHT IN THE ORDER OF THE LOAD: the units come in the order the kernel loads them
 *              (bundle_load_order), a tile lights only behind the tiles of the units its unit needs, and it is done
 *              only behind them.
 *
 *              THE REAL ORDER IN A TIME A PERSON CAN READ (operator 2026-12-21): the units begin to load on several cores
 *              within milliseconds, and nobody sees an order in milliseconds. The screen stretches it and changes
 *              nothing else. The first tile fades in for GODOT_TILE_BEAT_MS alone; from then on the tiles follow one
 *              another in the order in which their units really began to load, GODOT_TILE_STAGGER_MS apart, while the
 *              tiles before them still fade: up to GODOT_TILE_TOGETHER tiles fade side by side, as their units load. A
 *              tile whose unit needs others follows once theirs have stood for GODOT_TILE_BEAT_MS. Units that began in
 *              the same frame follow in the load order of the kernel.
 *
 *              A UNIT THAT DOES NOT LOAD NEVER LIGHTS, AND THAT IS AN ERROR: a tile whose unit is not ready
 *              GODOT_TILE_OVERDUE_MS after the first frame of the screen is overdue (start_tiles_overdue), and the view
 *              reports its unit by name.
 *
 *              ONE CLOCK FOR TILES AND BAR: both run on the clock of the screen, which a frame carries on by no more
 *              than GODOT_TILE_SHOW_STEP_MS (start_show_step). A slow machine shows the load slower, never the bar
 *              behind the tiles.
 *
 *              THE BAR IS THE SUM OF WHAT THE TILES SHOW (start_tiles_shown), so 37 percent of the bar are 37 percent
 *              of the tiles: neither runs ahead of the other.
 *
 *              THE SHORT NAMES ARE DATA of the start configuration (vivarium_start.json, section unit_tiles). THE BADGE
 *              COLOURS ARE THOSE OF SHA, colors.ts section 9 (STATUS_SEED to STATUS_STABLE), read from colors.json by
 *              the token of the status (start_status_token); no colour stands here or in the configuration.
 *
 *              No Godot type: the acceptance program drives every rule of this header without a window.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_unit_view.hpp>
#include <ase/adp/godot/godot_hud_ui_version_lines.hpp>

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ase::adp::godot {

// THE TILE, in pixels of the screen: 208 x 76, the same on every device (PLAN_ASE_VIVARIUM_PREP_LOADER V3)
constexpr float GODOT_TILE_WIDTH = 208.0f;   // width of one unit tile
constexpr float GODOT_TILE_HEIGHT = 76.0f;   // height of one unit tile
constexpr float GODOT_TILE_GAP = 12.0f;      // free pixels between two tiles, across and down
constexpr float GODOT_TILE_MARGIN = 24.0f;   // free pixels between the zones and the edges of the screen

constexpr float GODOT_TILE_SHRINK = 0.95f;   // factor of one shrink step in a window too small for every tile
constexpr float GODOT_TILE_SCALE_MIN = 0.3f;  // smallest factor of a tile: below it no letter can be read

constexpr uint64_t GODOT_TILE_FLOOR_MS = 10u;  // wall-clock ms a tile stands as active at least (PLAN_ASE_VIVARIUM_PREP_LOADER V5)

constexpr uint64_t GODOT_TILE_GREY_MS = 2500u;   // wall-clock ms every tile stands grey before the first one shows its load (AP 12.6)
constexpr uint64_t GODOT_TILE_BEAT_MS = 1000u;   // ms a tile fades in and stands as loading at least, and ms the tile before a new one has stood (operator 2026-12-21)
constexpr uint64_t GODOT_TILE_FADE_MS = GODOT_TILE_BEAT_MS;  // ms a tile fades in
constexpr uint64_t GODOT_TILE_TOGETHER = 4u;     // tiles that fade in side by side at most, each offset against the one before (operator 2026-12-21: three or four)
constexpr uint64_t GODOT_TILE_STAGGER_MS = GODOT_TILE_BEAT_MS / GODOT_TILE_TOGETHER;  // ms between two tiles that light, the order made readable
constexpr uint64_t GODOT_TILE_SHOW_STEP_MS = GODOT_TILE_STAGGER_MS;  // ms the clock of the screen goes on in one frame at most, so no frame lights two tiles and the bar, which rises by GODOT_BAR_FRAME_MAX a frame, keeps up with them
constexpr uint64_t GODOT_TILE_OVERDUE_MS = 30000u;  // wall-clock ms after which a unit that is not ready is an error, the hold bound of the loading screen (AC-AVT-ADP-GODOT-0023)
constexpr float GODOT_TILE_GREY_ALPHA = 0.28f;  // how opaque a grey tile stands over the picture

constexpr uint8_t GODOT_TILE_WAITING = 0u;  // the unit waits or places its first state (phases pending and init)
constexpr uint8_t GODOT_TILE_ACTIVE = 1u;   // the unit loads or warms up
constexpr uint8_t GODOT_TILE_DONE = 2u;     // the first load of the unit is over and was seen

// THE ZONES OF THE SCREEN, in pixels of the screen from the top of the safe area down, each as high as its content
constexpr float GODOT_LOAD_TITLE_WIDTH = 640.0f;     // room of the title, upper left
constexpr float GODOT_LOAD_TITLE_HEIGHT = 60.0f;     // height of the title line
constexpr float GODOT_LOAD_SPINNER_SIDE = 80.0f;     // edge of the square the spinner turns in, upper middle
constexpr float GODOT_LOAD_LINE_HEIGHT = 40.0f;      // height of the loading line and of the percent line
constexpr float GODOT_LOAD_BAR_HEIGHT = 14.0f;       // height of the one bar
constexpr float GODOT_LOAD_BAR_SHARE = 0.6f;         // width of the bar as share of the safe width
constexpr float GODOT_LOAD_STEP_WIDTH = 232.0f;      // room of one client step with its time
constexpr float GODOT_LOAD_STEP_HEIGHT = 28.0f;      // height of one row of client steps
constexpr float GODOT_LOAD_VERSION_WIDTH = 640.0f;   // room of a version line with its badge, lower right
constexpr float GODOT_LOAD_VERSION_HEIGHT = 34.0f;   // height of one version line
constexpr float GODOT_LOAD_GAP = 8.0f;               // free pixels between two zones
constexpr uint32_t GODOT_LOAD_VERSION_LINES = 3u;    // the version lines: product, client, adapter

constexpr const char* GODOT_TILE_IDENTITY = "unit.";  // start of a key of build.identity that names a unit: unit.<name> = <version> <status>
constexpr const char* GODOT_TILE_ADAPTER = "ase-adp-godot";  // the unit of the last tile, which the port does not name

/** One unit on the start screen. */
struct GodotStartTile {
    std::string unit;                         // the unit's name, ase-hub
    std::string label;                        // its short name on the screen, HUB
    std::string version;                      // its version, MM.mm.pp.BBBBB
    std::string status;                       // its status, refine
    uint32_t    phase = 0u;                   // how far its first load is, one of the five numbers of phases
    VivariumUnitPhases phases;                // the five phase numbers its record carries
    double      ms = 0.0;                     // milliseconds its load took so far
    uint8_t     shown = GODOT_TILE_WAITING;   // what the tile shows
    uint64_t    active_since_ms = 0u;         // wall-clock ms at which it began to show the load
    uint64_t    loads_since_ms = 0u;          // ms at which its unit was first seen loading, 0 before: the real order
    std::vector<uint32_t> needs;              // the tiles of the units it needs, each before it in the row of tiles
};

// The status chain of a VERSION file, the first state first; start_status_token names the colour of each
constexpr const char* GODOT_STATUS_CHAIN[] = {"seed", "poc", "init", "core", "feat", "refine", "alpha", "beta", "stable"};

/** The words of the tiles as the start configuration holds them (section unit_tiles) and the badge colours of SHA. */
struct GodotTileWords {
    std::map<std::string, std::string> labels;   // short name by unit
    std::map<std::string, uint32_t>    colours;  // badge colour by status, 0xRRGGBBAA (colors.json)
};

/** Where the tiles stand on a screen, in its pixels; the first tile is the upper left one, the row fills first. */
struct GodotTileGrid {
    uint32_t columns = 0u;  // tiles of a full row
    uint32_t rows = 0u;     // rows of the grid
    float    left = 0.0f;   // left edge of the first column: the grid stands in the middle of the screen
    float    scale = 1.0f;  // 1 wherever the tiles fit; below 1 only in a window too small for all of them, never above
};

/** A rectangle of the screen in its pixels. */
struct GodotLoadRect {
    float left = 0.0f;
    float top = 0.0f;
    float width = 0.0f;
    float height = 0.0f;
};

/** Every zone of the start screen while the world loads. */
struct GodotLoadLayout {
    GodotLoadRect title;     // the product, upper left
    GodotLoadRect spinner;   // the square the spinner turns in, upper middle
    GodotLoadRect loading;   // the loading line
    GodotLoadRect bar;       // the one bar
    GodotLoadRect percent;   // the percent line
    GodotLoadRect steps;     // the client steps with their times
    uint32_t      step_columns = 0u;  // client steps of a full row
    GodotLoadRect tiles;     // the field of the tiles
    GodotTileGrid grid;      // the tiles in that field
    GodotLoadRect versions;  // the version lines, lower right
};

/**
 * The grid of `tiles` tiles in a field of the screen `width_px` by `height_px` pixels; at least one column. The tiles
 * keep their size and the field decides the columns; only where the rows do not fit the height do all of them shrink
 * by GODOT_TILE_SHRINK steps, so no unit falls off the screen.
 */
[[nodiscard]] GodotTileGrid start_tile_grid(float width_px, float height_px, uint32_t tiles);

/**
 * The zones of the start screen in the safe area `safe` of the screen, with `tiles` tiles and `steps` client steps. The
 * version lines stand from `versions_top` down (entry_versions_top), and the tiles end above them.
 */
[[nodiscard]] GodotLoadLayout start_load_layout(const GodotLoadRect& safe, uint32_t tiles, uint32_t steps,
                                                float versions_top);

/** The place of the tile `index` on the screen. */
[[nodiscard]] GodotLoadRect start_tile_place(const GodotLoadLayout& layout, uint32_t index);

/**
 * `place` with its four sides on whole pixels. A grid that shrank to fit the window lays its tiles between the pixels
 * and draws their frame thinner than one: a line that covers no pixel centre is not drawn at all, and single sides of
 * the frames were missing.
 */
[[nodiscard]] GodotLoadRect start_tile_snapped(const GodotLoadRect& place);

/** The width of the frame of a tile in a grid of the scale `scale`, `edge` pixels at full size: whole, never under one. */
[[nodiscard]] float start_tile_edge(float edge, float scale);

/** The short name of a unit on its tile, as the start configuration holds it; the unit's own name without one. */
[[nodiscard]] std::string start_tile_label(const GodotTileWords& words, const std::string& unit);

/** A colour text, #rrggbb, as 0xRRGGBBAA; 0 for every other text. */
[[nodiscard]] uint32_t start_tile_colour(const std::string& text);

/** The colour token of SHA a status of VERSION is drawn in: AVT_LOADER_MATURITY_REFINE, its STATUS_REFINE, for refine. */
[[nodiscard]] std::string start_status_token(const std::string& status);

/** The badge colour of a status of VERSION, 0xRRGGBBAA; 0 for a word the status chain does not carry. */
[[nodiscard]] uint32_t status_colour(const GodotTileWords& words, const std::string& status);

/**
 * The tile of a line of build.identity, `key` unit.<name> and `value` "<version> <status>"; false for every other
 * key and for a value without both words.
 */
[[nodiscard]] bool start_tile_of(const std::string& key, const std::string& value, GodotStartTile& tile);

/**
 * One tile per unit of `units` in their order, each with the version and status `identity` (build.identity) holds and
 * the short name of `words`; a unit the identity does not name stands without version and status.
 */
void start_tiles_lay(std::vector<GodotStartTile>& tiles, const std::vector<std::string>& units,
                     const std::map<std::string, std::string>& identity, const GodotTileWords& words);

/** Files what the port says of the unit of a tile, its phase one of the numbers `phases`; a phase never falls back. */
void start_tile_load(GodotStartTile& tile, const VivariumUnitPhases& phases, uint32_t phase, double ms);

/** The tiles that have lit: active or done. */
[[nodiscard]] uint32_t start_tiles_lit(const std::vector<GodotStartTile>& tiles);

/**
 * Carries every tile to what it shows in this frame, called once per drawn frame. A waiting tile may light once its unit
 * loads (phase preload on), every tile it needs has stood for `beat_ms`, any lit tile has (none need to before the first)
 * and the last one lit beat_ms / GODOT_TILE_TOGETHER ago; of those that may, the one whose unit began to load first
 * lights, the first of the row among equals. An active tile turns done once its unit is ready, every tile it needs is
 * done and it stood `beat_ms` and GODOT_TILE_FLOOR_MS. A tile never passes over active, so each unit is drawn loading in
 * one frame at least, and it never falls back. With beat_ms 0 every tile lights in the frame its unit allows it.
 */
void start_tiles_step(std::vector<GodotStartTile>& tiles, uint64_t beat_ms, uint64_t now_ms);

/** How far a frame that took `past_ms` carries the clock of the screen on: GODOT_TILE_SHOW_STEP_MS at most. */
[[nodiscard]] uint64_t start_show_step(uint64_t past_ms);

/**
 * The units not ready `stood_ms` after the first frame of the loading screen, by name and apart by a comma; empty before
 * GODOT_TILE_OVERDUE_MS and once every unit is ready.
 */
[[nodiscard]] std::string start_tiles_overdue(const std::vector<GodotStartTile>& tiles, uint64_t stood_ms);

/**
 * start_tiles_step at `show_ms` of the screen's clock, behind the grey opening: until the screen stood
 * GODOT_TILE_GREY_MS of the wall clock (`stood_ms`) every tile stays grey, whatever its unit does; from then on each
 * shows what its unit does. The opening runs on the wall clock, so a slow machine stands grey no longer than a fast one.
 * The order in which the units begin to load is noted from the first frame on, behind the grey as well.
 */
void start_tiles_open(std::vector<GodotStartTile>& tiles, uint64_t beat_ms, uint64_t stood_ms, uint64_t show_ms);

/**
 * How opaque a tile stands over the picture, 0 to 1: GODOT_TILE_GREY_ALPHA while its unit waits, rising to 1 over
 * GODOT_TILE_FADE_MS from the moment it shows the load.
 */
[[nodiscard]] float start_tile_fade(const GodotStartTile& tile, uint64_t now_ms);

/**
 * Where the picture of the start screen, `picture_w` by `picture_h` pixels, stands behind a surface of `width` by
 * `height`: centred, in its own proportions, over every pixel of the surface. Empty for a picture without pixels.
 */
[[nodiscard]] GodotLoadRect start_backdrop_place(float width, float height, float picture_w, float picture_h);

/** True once every tile shows its unit as done. */
[[nodiscard]] bool start_tiles_done(const std::vector<GodotStartTile>& tiles);

/** The tiles that show their unit as done. */
[[nodiscard]] uint32_t start_tiles_ready(const std::vector<GodotStartTile>& tiles);

/** The sum of the shares of every unit's load, 0 to 1 each (unit_load_share). */
[[nodiscard]] double start_tiles_load(const std::vector<GodotStartTile>& tiles);

/**
 * The share of the load the tiles show at `now_ms`, 0 to 1: each tile counts as far as it has faded in and never more
 * than its unit has loaded, over the number of tiles. 0 without a tile. This is the goal of the bar while a world loads.
 */
[[nodiscard]] double start_tiles_shown(const std::vector<GodotStartTile>& tiles, uint64_t now_ms);

/** The first tile that shows a load, nullptr while none does: the unit the percent line names. */
[[nodiscard]] const GodotStartTile* start_tiles_active(const std::vector<GodotStartTile>& tiles);

/**
 * The version line of a part of the product: "<name> <version>" in letters and its status as a badge, never in brackets
 * (V2); empty when one of the three words is missing, a line is never completed by hand.
 */
[[nodiscard]] UiVersionLine start_version_line(const GodotTileWords& words, const std::string& name,
                                               const std::string& version, const std::string& status);

/** The name of the load phase of a tile in the percent line, PENDING to READY. */
[[nodiscard]] const char* start_phase_name(const GodotStartTile& tile);

}  // namespace ase::adp::godot
