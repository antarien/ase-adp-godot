/**
 * ASE GODOT ADAPTER - THE UNIT TILES OF THE START SCREEN
 *
 * @file        godot_start_tiles.cpp
 * @brief       The zones of the start screen, the grid, the shown state and the badge colour of the unit tiles
 * @description Described in godot_start_tiles.hpp. VivariumView::follow_initialisation steps the tiles once per
 *              frame, VivariumView::draw_load_screen draws them.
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

#include <ase/adp/godot/godot_start_tiles.hpp>
#include <ase/adp/godot/godot_host_unit_view.hpp>
#include <ase/math/math.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

constexpr std::size_t COLOUR_LETTERS = 7u;     // letters of a colour text, #rrggbb
constexpr int COLOUR_BASE = 16;                // its figures are hexadecimal
constexpr uint32_t COLOUR_OPAQUE = 0xFFu;      // the alpha byte of a colour that covers
constexpr uint32_t COLOUR_ALPHA_BITS = 8u;     // bits of the alpha byte

constexpr const char* STATUS_TOKEN = "AVT_LOADER_MATURITY_";  // start of the colour token of a status (colors.ts section 26)

/** Notes on each tile the moment its unit is first seen loading, the real order the tiles light in. */
void note_loads(std::vector<GodotStartTile>& tiles, uint64_t now_ms) {
    for (GodotStartTile& tile : tiles) {
        if (tile.loads_since_ms == 0u && unit_phases_named(tile.phases) && tile.phase >= tile.phases.preload) {
            tile.loads_since_ms = ase::math::max(now_ms, uint64_t{1u});
        }
    }
}

/** True once `tile` has lit and stood for `beat_ms`. */
bool tile_stood(const GodotStartTile& tile, uint64_t beat_ms, uint64_t now_ms) {
    return tile.shown != GODOT_TILE_WAITING && now_ms >= tile.active_since_ms + beat_ms;
}

/** The tile that lights next at `now_ms`, nullptr while none may (start_tiles_step). */
GodotStartTile* next_tile(std::vector<GodotStartTile>& tiles, uint64_t beat_ms, uint64_t now_ms) {
    const uint64_t stagger_ms = beat_ms / GODOT_TILE_TOGETHER;
    bool any_lit = false;
    bool any_stood = false;
    bool staggered = true;
    for (const GodotStartTile& tile : tiles) {
        const bool lit = tile.shown != GODOT_TILE_WAITING;
        any_lit = any_lit || lit;
        any_stood = any_stood || tile_stood(tile, beat_ms, now_ms);
        staggered = staggered && (!lit || now_ms >= tile.active_since_ms + stagger_ms);
    }
    if (!staggered || (any_lit && !any_stood)) {
        return nullptr;
    }
    GodotStartTile* next = nullptr;
    for (GodotStartTile& tile : tiles) {
        bool may = tile.shown == GODOT_TILE_WAITING && tile.loads_since_ms != 0u;
        for (const uint32_t need : tile.needs) {
            may = may && tile_stood(tiles[need], beat_ms, now_ms);
        }
        if (may && (next == nullptr || tile.loads_since_ms < next->loads_since_ms)) {
            next = &tile;
        }
    }
    return next;
}

/** How far a tile has faded in, 0 to 1; 0 while it waits. */
float tile_along(const GodotStartTile& tile, uint64_t now_ms) {
    if (tile.shown == GODOT_TILE_WAITING || now_ms <= tile.active_since_ms) {
        return 0.0f;
    }
    const auto stood_ms = static_cast<float>(now_ms - tile.active_since_ms);
    return ase::math::min(stood_ms / static_cast<float>(GODOT_TILE_FADE_MS), 1.0f);
}

}  // anonymous namespace

GodotTileGrid start_tile_grid(float width_px, float height_px, uint32_t tiles) {
    GodotTileGrid grid;
    if (tiles == 0u) {
        return grid;
    }
    const float step = GODOT_TILE_WIDTH + GODOT_TILE_GAP;
    const float row_step = GODOT_TILE_HEIGHT + GODOT_TILE_GAP;
    for (;;) {
        // the last column needs no gap behind it
        const float room = width_px / grid.scale - 2.0f * GODOT_TILE_MARGIN + GODOT_TILE_GAP;
        const uint32_t fitting = room >= step ? static_cast<uint32_t>(room / step) : 1u;
        grid.columns = ase::math::min(fitting, tiles);
        grid.rows = (tiles + grid.columns - 1u) / grid.columns;
        const float deep = (static_cast<float>(grid.rows) * row_step - GODOT_TILE_GAP) * grid.scale;
        if (deep <= height_px || grid.scale * GODOT_TILE_SHRINK < GODOT_TILE_SCALE_MIN) {
            break;
        }
        grid.scale *= GODOT_TILE_SHRINK;
    }
    const float used = (static_cast<float>(grid.columns) * step - GODOT_TILE_GAP) * grid.scale;
    grid.left = (width_px - used) * 0.5f;
    return grid;
}

GodotLoadLayout start_load_layout(const GodotLoadRect& safe, uint32_t tiles, uint32_t steps, float versions_top) {
    GodotLoadLayout layout;
    const float inner_left = safe.left + GODOT_TILE_MARGIN;
    const float inner_width = ase::math::max(safe.width - 2.0f * GODOT_TILE_MARGIN, 1.0f);
    const float middle = safe.left + safe.width * 0.5f;
    float top = safe.top + GODOT_TILE_MARGIN;

    // the title keeps clear of the spinner, whose square stands in the middle of the same line
    const float title_room = middle - GODOT_LOAD_SPINNER_SIDE * 0.5f - GODOT_LOAD_GAP - inner_left;
    layout.title = {inner_left, top, ase::math::min(GODOT_LOAD_TITLE_WIDTH, title_room), GODOT_LOAD_TITLE_HEIGHT};
    layout.spinner = {middle - GODOT_LOAD_SPINNER_SIDE * 0.5f, top, GODOT_LOAD_SPINNER_SIDE, GODOT_LOAD_SPINNER_SIDE};
    top += GODOT_LOAD_SPINNER_SIDE + GODOT_LOAD_GAP;
    layout.loading = {inner_left, top, inner_width, GODOT_LOAD_LINE_HEIGHT};
    top += GODOT_LOAD_LINE_HEIGHT + GODOT_LOAD_GAP;
    const float bar_width = safe.width * GODOT_LOAD_BAR_SHARE;
    layout.bar = {middle - bar_width * 0.5f, top, bar_width, GODOT_LOAD_BAR_HEIGHT};
    top += GODOT_LOAD_BAR_HEIGHT + GODOT_LOAD_GAP;
    layout.percent = {inner_left, top, inner_width, GODOT_LOAD_LINE_HEIGHT};
    top += GODOT_LOAD_LINE_HEIGHT + GODOT_LOAD_GAP;

    const auto step_room = static_cast<uint32_t>(inner_width / GODOT_LOAD_STEP_WIDTH);
    layout.step_columns = ase::math::max(ase::math::min(step_room, steps), 1u);
    const uint32_t step_rows = (steps + layout.step_columns - 1u) / layout.step_columns;
    const float step_width = ase::math::min(static_cast<float>(layout.step_columns) * GODOT_LOAD_STEP_WIDTH, inner_width);
    layout.steps = {middle - step_width * 0.5f, top, step_width, static_cast<float>(step_rows) * GODOT_LOAD_STEP_HEIGHT};
    top += layout.steps.height + GODOT_LOAD_GAP;

    const float versions_height = ase::math::max(safe.top + safe.height - versions_top, 0.0f);
    const float versions_width = ase::math::min(GODOT_LOAD_VERSION_WIDTH, inner_width);
    layout.versions = {inner_left + inner_width - versions_width, versions_top, versions_width, versions_height};

    layout.tiles = {safe.left, top, safe.width, ase::math::max(versions_top - GODOT_LOAD_GAP - top, 0.0f)};
    layout.grid = start_tile_grid(layout.tiles.width, layout.tiles.height, tiles);
    return layout;
}

GodotLoadRect start_tile_place(const GodotLoadLayout& layout, uint32_t index) {
    const uint32_t columns = ase::math::max(layout.grid.columns, 1u);
    const float scale = layout.grid.scale;
    const uint32_t column = index % columns;
    const uint32_t row = index / columns;
    GodotLoadRect place;
    place.left = layout.tiles.left + layout.grid.left +
                 static_cast<float>(column) * (GODOT_TILE_WIDTH + GODOT_TILE_GAP) * scale;
    place.top = layout.tiles.top + static_cast<float>(row) * (GODOT_TILE_HEIGHT + GODOT_TILE_GAP) * scale;
    place.width = GODOT_TILE_WIDTH * scale;
    place.height = GODOT_TILE_HEIGHT * scale;
    return place;
}

GodotLoadRect start_tile_snapped(const GodotLoadRect& place) {
    GodotLoadRect snapped;
    snapped.left = ase::math::round(place.left);
    snapped.top = ase::math::round(place.top);
    snapped.width = ase::math::round(place.left + place.width) - snapped.left;
    snapped.height = ase::math::round(place.top + place.height) - snapped.top;
    return snapped;
}

float start_tile_edge(float edge, float scale) {
    return ase::math::max(ase::math::round(edge * scale), 1.0f);
}

std::string start_tile_label(const GodotTileWords& words, const std::string& unit) {
    const auto found = words.labels.find(unit);
    return found != words.labels.end() ? found->second : unit;
}

uint32_t start_tile_colour(const std::string& text) {
    if (text.size() != COLOUR_LETTERS || text.front() != '#') {
        return 0u;
    }
    char* end = nullptr;
    const unsigned long rgb = std::strtoul(text.c_str() + 1, &end, COLOUR_BASE);
    if (end == nullptr || *end != '\0') {
        return 0u;
    }
    return (static_cast<uint32_t>(rgb) << COLOUR_ALPHA_BITS) | COLOUR_OPAQUE;
}

std::string start_status_token(const std::string& status) {
    std::string token(STATUS_TOKEN);
    for (const char letter : status) {
        token += letter >= 'a' && letter <= 'z' ? static_cast<char>(letter - 'a' + 'A') : letter;
    }
    return token;
}

uint32_t status_colour(const GodotTileWords& words, const std::string& status) {
    const auto found = words.colours.find(status);
    return found != words.colours.end() ? found->second : 0u;
}

bool start_tile_of(const std::string& key, const std::string& value, GodotStartTile& tile) {
    const std::string start(GODOT_TILE_IDENTITY);
    if (key.size() <= start.size() || key.compare(0u, start.size(), start) != 0) {
        return false;
    }
    const std::size_t space = value.find(' ');
    if (space == std::string::npos || space == 0u || space + 1u >= value.size()) {
        return false;
    }
    tile.unit = key.substr(start.size());
    tile.version = value.substr(0u, space);
    tile.status = value.substr(space + 1u);
    return true;
}

void start_tiles_lay(std::vector<GodotStartTile>& tiles, const std::vector<std::string>& units,
                     const std::map<std::string, std::string>& identity, const GodotTileWords& words) {
    tiles.clear();
    tiles.reserve(units.size());
    for (const std::string& unit : units) {
        GodotStartTile tile;
        const auto line = identity.find(GODOT_TILE_IDENTITY + unit);
        if (line != identity.end()) {
            (void)start_tile_of(line->first, line->second, tile);
        }
        tile.unit = unit;
        tile.label = start_tile_label(words, unit);
        tiles.push_back(tile);
    }
}

void start_tile_load(GodotStartTile& tile, const VivariumUnitPhases& phases, uint32_t phase, double ms) {
    tile.phases = phases;
    tile.phase = ase::math::max(tile.phase, ase::math::min(phase, phases.ready));
    tile.ms = ms;
}

uint32_t start_tiles_lit(const std::vector<GodotStartTile>& tiles) {
    uint32_t lit = 0u;
    for (const GodotStartTile& tile : tiles) {
        lit += tile.shown != GODOT_TILE_WAITING ? 1u : 0u;
    }
    return lit;
}

void start_tiles_step(std::vector<GodotStartTile>& tiles, uint64_t beat_ms, uint64_t now_ms) {
    note_loads(tiles, now_ms);
    // done before active: a tile that turns active in this frame is drawn so before a later frame ends it
    for (GodotStartTile& tile : tiles) {
        bool needs_done = true;
        for (const uint32_t need : tile.needs) {
            needs_done = needs_done && tiles[need].shown == GODOT_TILE_DONE;
        }
        if (tile.shown == GODOT_TILE_ACTIVE && tile.phase >= tile.phases.ready && needs_done &&
            now_ms - tile.active_since_ms >= ase::math::max(beat_ms, GODOT_TILE_FLOOR_MS)) {
            tile.shown = GODOT_TILE_DONE;
        }
    }
    // one tile per turn of this loop: with a beat the stagger ends it behind the first, without one every tile lights
    // whose unit allows it
    for (GodotStartTile* next = next_tile(tiles, beat_ms, now_ms); next != nullptr;
         next = next_tile(tiles, beat_ms, now_ms)) {
        next->shown = GODOT_TILE_ACTIVE;
        next->active_since_ms = now_ms;
    }
}

uint64_t start_show_step(uint64_t past_ms) {
    return ase::math::min(past_ms, GODOT_TILE_SHOW_STEP_MS);
}

std::string start_tiles_overdue(const std::vector<GodotStartTile>& tiles, uint64_t stood_ms) {
    std::string units;
    if (stood_ms < GODOT_TILE_OVERDUE_MS) {
        return units;
    }
    for (const GodotStartTile& tile : tiles) {
        if (!unit_phases_named(tile.phases) || tile.phase < tile.phases.ready) {
            units += (units.empty() ? "" : ",") + tile.unit;
        }
    }
    return units;
}

void start_tiles_open(std::vector<GodotStartTile>& tiles, uint64_t beat_ms, uint64_t stood_ms, uint64_t show_ms) {
    note_loads(tiles, stood_ms);
    if (stood_ms < GODOT_TILE_GREY_MS) {
        return;  // the grey opening: every tile waits, whatever its unit has reached
    }
    start_tiles_step(tiles, beat_ms, show_ms);
}

float start_tile_fade(const GodotStartTile& tile, uint64_t now_ms) {
    return GODOT_TILE_GREY_ALPHA + (1.0f - GODOT_TILE_GREY_ALPHA) * tile_along(tile, now_ms);
}

GodotLoadRect start_backdrop_place(float width, float height, float picture_w, float picture_h) {
    GodotLoadRect place;
    if (picture_w <= 0.0f || picture_h <= 0.0f) {
        return place;
    }
    const float scale = ase::math::max(width / picture_w, height / picture_h);
    place.width = picture_w * scale;
    place.height = picture_h * scale;
    place.left = (width - place.width) * 0.5f;
    place.top = (height - place.height) * 0.5f;
    return place;
}

bool start_tiles_done(const std::vector<GodotStartTile>& tiles) {
    return start_tiles_ready(tiles) == tiles.size();
}

uint32_t start_tiles_ready(const std::vector<GodotStartTile>& tiles) {
    uint32_t ready = 0u;
    for (const GodotStartTile& tile : tiles) {
        ready += tile.shown == GODOT_TILE_DONE ? 1u : 0u;
    }
    return ready;
}

double start_tiles_load(const std::vector<GodotStartTile>& tiles) {
    double load = 0.0;
    for (const GodotStartTile& tile : tiles) {
        load += unit_load_share(tile.phases, tile.phase);
    }
    return load;
}

double start_tiles_shown(const std::vector<GodotStartTile>& tiles, uint64_t now_ms) {
    if (tiles.empty()) {
        return 0.0;
    }
    double shown = 0.0;
    for (const GodotStartTile& tile : tiles) {
        shown += ase::math::min(static_cast<double>(tile_along(tile, now_ms)), unit_load_share(tile.phases, tile.phase));
    }
    return shown / static_cast<double>(tiles.size());
}

const GodotStartTile* start_tiles_active(const std::vector<GodotStartTile>& tiles) {
    for (const GodotStartTile& tile : tiles) {
        if (tile.shown == GODOT_TILE_ACTIVE) {
            return &tile;
        }
    }
    return nullptr;
}

UiVersionLine start_version_line(const GodotTileWords& words, const std::string& name, const std::string& version,
                                 const std::string& status) {
    UiVersionLine line;
    if (name.empty() || version.empty() || status.empty()) {
        return line;
    }
    line.text = name + " " + version;
    line.status = status;
    line.colour = status_colour(words, status);
    return line;
}

const char* start_phase_name(const GodotStartTile& tile) {
    const char* name = "PENDING";
    if (unit_phases_named(tile.phases)) {
        name = tile.phase >= tile.phases.init ? "INIT" : name;
        name = tile.phase >= tile.phases.preload ? "PRELOAD" : name;
        name = tile.phase >= tile.phases.warmup ? "WARMUP" : name;
        name = tile.phase >= tile.phases.ready ? "READY" : name;
    }
    return name;
}

}  // namespace ase::adp::godot
