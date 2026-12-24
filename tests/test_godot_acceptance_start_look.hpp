#pragma once

/**
 * ASE ADAPTER TESTS - THE SCENARIOS OF THE LOOK OF THE START SCREEN
 *
 * @file        test_godot_acceptance_start_look.hpp
 * @brief       start_grey_open, start_backdrop: the grey opening of the tiles and the picture behind them
 * @description AC-AVT-ADP-GODOT-0029 and 0030, AP 12.5 and 12.6 of PLAN_ASE_VIVARIUM_PREP_LOADER, over the code the
 *              view draws from (godot_start_tiles.hpp).
 *
 *                start_grey_open  units that load from the first frame on; wrong is 1 in a frame in which a tile shows
 *                                 a load inside the grey opening, none does behind it, or a tile fades in by a leap,
 *                                 falls back or stands less than grey.
 *                start_unit_overdue  (V11) units of which one never loads; wrong is 1 in a frame in which the report
 *                                 of the units that did not load names another set than that one.
 *                start_tiles_staggered  (V5, V6, V10) units that begin to load at drawn moments beside one another; wrong
 *                                 is 1 in a frame in which a tile lights too close behind the one before, before any
 *                                 has stood beat_ms, ahead of a tile it needs, ahead of its unit or before one whose
 *                                 unit began earlier, in which more than `together` tiles fade side by side, a tile is
 *                                 held back without a reason or ends before beat_ms, or the bar shows more than the
 *                                 tiles that have lit.
 *                start_backdrop   the picture behind three real surfaces; wrong counts an uncovered edge, a picture
 *                                 out of its proportions, a zone in the free corner of the fire, a colour the palette
 *                                 does not hold and a picture the configuration names and nobody delivers.
 *                start_tiles_whole_pixels  the tiles as drawn in a window of a drawn size; wrong counts the tiles with a
 *                                 side between two pixels or moved by more than half of one, and a frame that is no
 *                                 whole number of pixels or under one.
 *
 *              Every number comes from the criterion; a parameter it does not name stops the scenario with an empty
 *              trace. test_godot_acceptance.cpp names the scenarios in scenario_named.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-12-11
 * @modified    2026-12-24
 * @version     00.00.01.00002 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_acceptance_tiles.hpp"

#include <ase/adp/godot/godot_start_tiles.hpp>

#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>

#include <ase/tests/acceptance_criterion.hpp>
#include <ase/tests/acceptance_measure.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

/**
 * start_grey_open: `tiles` units, the first half loading from the first frame, the others ready in it, for frames of
 * frame_ms up to until_ms. open 1 (the counter probe) steps the tiles without the grey opening.
 */
inline tile_acc::Trace tile_grey_open(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"tiles", "frame_ms", "grey_from_ms", "grey_to_ms", "until_ms", "grey_most", "fade_ms", "open"})) {
        return trace;
    }
    const float frame_ms = tile_acc::param_of(params, "frame_ms");
    const VivariumUnitPhases phases = tile_phases();
    if (frame_ms <= 0.0f || !unit_phases_named(phases)) {
        return trace;
    }
    constexpr uint64_t began_ms = 5000u;  // the clock the screen begins at: it runs since the program began
    const auto grey_from = static_cast<uint64_t>(tile_acc::param_of(params, "grey_from_ms"));
    const auto grey_to = static_cast<uint64_t>(tile_acc::param_of(params, "grey_to_ms"));
    const float grey_most = tile_acc::param_of(params, "grey_most");
    const bool open = tile_acc::param_of(params, "open") > 0.5f;
    // a tile grows in strength by no more than its share of the fade, the resolution of the clock on top
    const float leap = (frame_ms + 1.0f) / tile_acc::param_of(params, "fade_ms");
    const auto frames = static_cast<uint32_t>(tile_acc::param_of(params, "until_ms") / frame_ms);
    trace.dt = frame_ms * 0.001f;
    std::vector<GodotStartTile> tiles(static_cast<std::size_t>(tile_acc::param_of(params, "tiles")));
    std::vector<float> before(tiles.size(), 0.0f);
    for (uint32_t frame = 1u; frame <= frames; ++frame) {
        const auto passed_ms = static_cast<uint64_t>(frame_ms * static_cast<float>(frame));
        for (std::size_t i = 0u; i < tiles.size(); ++i) {
            start_tile_load(tiles[i], phases, i * 2u < tiles.size() ? phases.preload : phases.ready, 0.0);
        }
        if (open) {
            start_tiles_step(tiles, 0u, began_ms + passed_ms);
        } else {
            // the grey opening and the fade alone, every tile at once; the beat is judged in start_bar_monotone
            start_tiles_open(tiles, 0u, passed_ms, began_ms + passed_ms);
        }
        bool wrong = false;
        for (std::size_t i = 0u; i < tiles.size(); ++i) {
            const float fade = start_tile_fade(tiles[i], began_ms + passed_ms);
            const bool waits = tiles[i].shown == GODOT_TILE_WAITING;
            wrong = wrong || (passed_ms < grey_from && !waits) || (passed_ms > grey_to && waits);
            wrong = wrong || (waits && (fade <= 0.0f || fade > grey_most));
            wrong = wrong || (frame > 1u && (fade < before[i] || fade - before[i] > leap));
            wrong = wrong || (frame == frames && fade < 1.0f);
            before[i] = fade;
        }
        tile_acc::record(trace, "wrong", wrong ? 1.0f : 0.0f);
    }
    return trace;
}

/** The numbers start_tiles_staggered judges a frame by, each a parameter of the criterion. */
struct TileStagger {
    uint64_t beat_ms = 0u;     // ms a tile fades in and stands as loading at least
    uint64_t stagger_ms = 0u;  // ms between two tiles that light
    uint32_t together = 0u;    // tiles that fade side by side at most
};

/**
 * True where the tiles break the order in the frame at `now_ms`: seen_at names the frame in which each unit was first
 * seen loading (0 before; units of one frame have no order), lit_before and lit_ms the tiles lit in the frame before
 * and when the last of them did.
 */
inline bool tile_order_broken(const std::vector<GodotStartTile>& tiles, const std::vector<uint32_t>& seen_at,
                              const TileStagger& rule, uint32_t lit_before, uint64_t lit_ms, uint64_t now_ms) {
    const auto stood = [&rule, now_ms](const GodotStartTile& tile) {
        return tile.shown != GODOT_TILE_WAITING && now_ms - tile.active_since_ms >= rule.beat_ms;
    };
    uint32_t fading = 0u;
    bool any_stood = false;
    bool wrong = false;         // a tile ahead of its unit or of one it needs, or ended before beat_ms
    uint32_t lit_seen = 0u;     // the frame in which the unit of the tile that lit now was first seen loading
    uint32_t waits_seen = 0u;   // the earliest such frame of a tile that might have lit and still waits, 0 for none
    for (std::size_t i = 0u; i < tiles.size(); ++i) {
        const GodotStartTile& tile = tiles[i];
        const bool lit = tile.shown != GODOT_TILE_WAITING;
        const bool lit_now = lit && tile.active_since_ms == now_ms;
        bool needs_stood = true;
        for (const uint32_t need : tile.needs) {
            needs_stood = needs_stood && stood(tiles[need]);
        }
        fading += lit && !stood(tile) ? 1u : 0u;
        any_stood = any_stood || stood(tile);
        wrong = wrong || (lit && seen_at[i] == 0u) || (lit_now && !needs_stood) ||
                (tile.shown == GODOT_TILE_DONE && !stood(tile));
        lit_seen = lit_now ? seen_at[i] : lit_seen;
        if (!lit && seen_at[i] != 0u && needs_stood && (waits_seen == 0u || seen_at[i] < waits_seen)) {
            waits_seen = seen_at[i];
        }
    }
    const uint32_t lights = start_tiles_lit(tiles) - lit_before;
    const bool due = lit_before == 0u || (any_stood && now_ms - lit_ms >= rule.stagger_ms);
    const bool hasty = lights > 1u || (lights == 1u && !due) || fading > rule.together;
    const bool hidden = lights == 0u && due && waits_seen != 0u;
    const bool disorder = lights != 0u && waits_seen != 0u && waits_seen < lit_seen;
    return wrong || hasty || hidden || disorder;
}

/**
 * start_tiles_staggered: `runs` loads of load_s seconds, in each every one of `tiles` units begins to load and is ready
 * at drawn moments, every one behind the first three needing one before it; frames of frame_ms until every tile is
 * done, the last frame wrong where one is not. The bar runs along and never shows more than the tiles that have lit.
 * at_once 1 (the counter probe) lights every tile in the frame its unit allows it, without beat and stagger.
 */
inline tile_acc::Trace tile_staggered(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"runs", "tiles", "load_s", "frame_ms", "beat_ms", "stagger_ms", "together", "seed", "at_once"})) {
        return trace;
    }
    const auto units = static_cast<uint32_t>(tile_acc::param_of(params, "tiles"));
    const auto runs = static_cast<uint32_t>(tile_acc::param_of(params, "runs"));
    const double frame_ms = static_cast<double>(tile_acc::param_of(params, "frame_ms"));
    const double load_ms = static_cast<double>(tile_acc::param_of(params, "load_s")) * 1000.0;
    const TileStagger rule{static_cast<uint64_t>(tile_acc::param_of(params, "beat_ms")),
                           static_cast<uint64_t>(tile_acc::param_of(params, "stagger_ms")),
                           static_cast<uint32_t>(tile_acc::param_of(params, "together"))};
    const uint64_t beat_ms = tile_acc::param_of(params, "at_once") > 0.5f ? 0u : GODOT_TILE_BEAT_MS;
    const VivariumUnitPhases phases = tile_phases();
    if (frame_ms <= 0.0 || !unit_phases_named(phases)) {
        return trace;
    }
    trace.dt = static_cast<float>(frame_ms) * 0.001f;
    auto state = static_cast<uint32_t>(tile_acc::param_of(params, "seed"));
    // every tile alone, one behind the other, is the longest a run may take
    const auto frames = static_cast<uint32_t>(
        (load_ms + static_cast<double>(units + 1u) * (static_cast<double>(rule.beat_ms) + frame_ms)) / frame_ms);
    for (uint32_t run = 0u; run < runs; ++run) {
        std::vector<GodotStartTile> tiles(units);
        std::vector<double> begins_at(units);     // ms each unit begins to load
        std::vector<double> ready_at(units);      // ms each unit is ready
        std::vector<uint32_t> seen_at(units, 0u);
        for (uint32_t i = 0u; i < units; ++i) {
            begins_at[i] = tile_drawn(state) * load_ms * 0.5;
            ready_at[i] = begins_at[i] + tile_drawn(state) * load_ms * 0.5;
            if (i >= 3u) {
                tiles[i].needs.push_back(i / 3u);
            }
        }
        GodotStartBar bar;
        uint32_t lit_before = 0u;
        uint64_t lit_ms = 0u;
        for (uint32_t frame = 1u; frame <= frames && !start_tiles_done(tiles); ++frame) {
            const auto now_ms = static_cast<uint64_t>(frame_ms * static_cast<double>(frame));
            const double now = static_cast<double>(now_ms);
            for (uint32_t i = 0u; i < units; ++i) {
                const uint32_t phase = ready_at[i] <= now    ? phases.ready
                                       : begins_at[i] <= now ? phases.preload
                                                             : phases.pending;
                start_tile_load(tiles[i], phases, phase, 0.0);
                seen_at[i] = seen_at[i] == 0u && begins_at[i] <= now ? frame : seen_at[i];
            }
            start_tiles_step(tiles, beat_ms, now_ms);
            start_bar_step(bar, start_tiles_shown(tiles, now_ms), false, now_ms);
            const uint32_t lit = start_tiles_lit(tiles);
            const bool over = bar.shown * static_cast<double>(units) > static_cast<double>(lit) + 1e-9;
            const bool stuck = frame == frames && !start_tiles_done(tiles);
            const bool broken = tile_order_broken(tiles, seen_at, rule, lit_before, lit_ms, now_ms);
            tile_acc::record(trace, "wrong", over || stuck || broken ? 1.0f : 0.0f);
            lit_ms = lit > lit_before ? now_ms : lit_ms;
            lit_before = lit;
        }
    }
    return trace;
}

/**
 * start_unit_overdue: `tiles` units, all ready from the first frame on but the one at `withheld`, which never loads
 * (-1 for none), for frames of frame_ms up to until_ms. wrong is 1 in a frame in which the report of the overdue units
 * is not exactly the withheld one from hold_ms on and empty before. mute 1 (the counter probe) drops the report.
 */
inline tile_acc::Trace tile_overdue(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"tiles", "withheld", "frame_ms", "hold_ms", "until_ms", "mute"})) {
        return trace;
    }
    const float frame_ms = tile_acc::param_of(params, "frame_ms");
    const auto hold_ms = static_cast<uint64_t>(tile_acc::param_of(params, "hold_ms"));
    const int withheld = static_cast<int>(tile_acc::param_of(params, "withheld"));
    const bool mute = tile_acc::param_of(params, "mute") > 0.5f;
    const VivariumUnitPhases phases = tile_phases();
    if (frame_ms <= 0.0f || !unit_phases_named(phases)) {
        return trace;
    }
    trace.dt = frame_ms * 0.001f;
    std::vector<GodotStartTile> tiles(static_cast<std::size_t>(tile_acc::param_of(params, "tiles")));
    for (std::size_t i = 0u; i < tiles.size(); ++i) {
        tiles[i].unit = "unit" + std::to_string(i);
        start_tile_load(tiles[i], phases, static_cast<int>(i) == withheld ? phases.pending : phases.ready, 0.0);
    }
    const std::string named = withheld >= 0 ? "unit" + std::to_string(withheld) : std::string();
    const auto frames = static_cast<uint32_t>(tile_acc::param_of(params, "until_ms") / frame_ms);
    for (uint32_t frame = 1u; frame <= frames; ++frame) {
        const auto stood_ms = static_cast<uint64_t>(frame_ms * static_cast<float>(frame));
        const std::string report = mute ? std::string() : start_tiles_overdue(tiles, stood_ms);
        tile_acc::record(trace, "wrong", report == (stood_ms >= hold_ms ? named : std::string()) ? 0.0f : 1.0f);
    }
    return trace;
}

/** The colour tokens the view binds (view_colours) that the palette `palette` does not hold as #rrggbb. */
inline uint32_t tile_tokens_missing(const std::string& bound, const std::string& palette) {
    uint32_t missing = 0u;
    uint32_t named = 0u;
    const std::string key = "{\"";
    for (std::size_t at = bound.find(key); at != std::string::npos; at = bound.find(key, at + key.size())) {
        const std::size_t close = bound.find('"', at + key.size());
        const std::string token = close == std::string::npos ? "" : bound.substr(at + key.size(), close - at - key.size());
        ++named;
        if (start_tile_colour(tile_colour_word(palette, token)) == 0u) {
            std::printf("start_backdrop: the palette holds no colour %s\n", token.c_str());
            ++missing;
        }
    }
    return named == 0u ? 1u : missing;
}

/**
 * start_backdrop: the picture of picture_w by picture_h pixels behind the Pixel 8, a 4K window and a 4:3 tablet, one
 * sample each, and the zones of the Pixel 8 against the free corner of the fire, fire_w by fire_h pixels at the lower
 * left. stretch 1 (the counter probe) pulls the picture onto the edges of the surface.
 */
inline tile_acc::Trace tile_backdrop(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"picture_w", "picture_h", "phone_w", "phone_h", "wide_w", "wide_h", "tablet_w", "tablet_h",
                              "tiles", "steps", "fire_w", "fire_h", "stretch"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const std::string root(ASE_ADP_GODOT_ACCEPTANCE_DIR);
    const std::string bound = ase::fileio::read_text(ase::fileio::path_join(root, "../src/godot_view_colours.cpp"));
    const std::string palette = ase::fileio::read_text(
        ase::fileio::path_join(root, "../../../clients/sha-client-web/sha-web-styles/src/colors.ts"));
    const std::string config = ase::fileio::read_text(
        ase::fileio::path_join(root, "../../../clients/avt-client-android/config/vivarium_start.json"));
    const std::string named = tile_config_word(config, "start_screen", "backdrop");
    const std::string picture = ase::fileio::read_text(ase::fileio::path_join(
        root, "../../../clients/sha-client-web/sha-web-resources/generated/avt/loader/" + named.substr(named.rfind('/') + 1u)));
    uint32_t delivered = tile_tokens_missing(bound, palette);
    delivered += picture.compare(0u, 4u, "RIFF") == 0 && picture.compare(8u, 4u, "WEBP") == 0 ? 0u : 1u;
    const float picture_w = tile_acc::param_of(params, "picture_w");
    const float picture_h = tile_acc::param_of(params, "picture_h");
    const bool stretch = tile_acc::param_of(params, "stretch") > 0.5f;
    for (const std::string surface : {"phone", "wide", "tablet"}) {
        const float width = tile_acc::param_of(params, surface + "_w");
        const float height = tile_acc::param_of(params, surface + "_h");
        GodotLoadRect place = start_backdrop_place(width, height, picture_w, picture_h);
        place = stretch ? GodotLoadRect{0.0f, 0.0f, width, height} : place;
        uint32_t wrong = delivered;
        // half a pixel: the arithmetic of a float, never an edge the eye sees
        const bool covers = place.left <= 0.5f && place.top <= 0.5f && place.left + place.width >= width - 0.5f &&
                            place.top + place.height >= height - 0.5f;
        const bool fills = std::fabs(place.width - width) < 0.5f || std::fabs(place.height - height) < 0.5f;
        const bool even = std::fabs(place.width * picture_h - place.height * picture_w) < picture_w;
        wrong += covers ? 0u : 1u;
        wrong += fills && even ? 0u : 1u;
        if (surface == "phone") {
            const auto tiles = static_cast<uint32_t>(tile_acc::param_of(params, "tiles"));
            const GodotLoadLayout layout = start_load_layout(
                GodotLoadRect{0.0f, 0.0f, width, height}, tiles, static_cast<uint32_t>(tile_acc::param_of(params, "steps")),
                entry_versions_line(width, height));
            const float fire_h = tile_acc::param_of(params, "fire_h");
            const GodotLoadRect fire{0.0f, height - fire_h, tile_acc::param_of(params, "fire_w"), fire_h};
            std::vector<GodotLoadRect> placed = {layout.title, layout.spinner, layout.loading, layout.bar,
                                                 layout.percent, layout.steps, layout.versions};
            for (uint32_t i = 0u; i < tiles; ++i) {
                placed.push_back(start_tile_place(layout, i));
            }
            for (const GodotLoadRect& rect : placed) {
                wrong += tile_overlap(rect, fire) ? 1u : 0u;
            }
        }
        tile_acc::record(trace, "wrong", static_cast<float>(wrong));
    }
    return trace;
}

/** True where a side of `place` lies between two pixels, further than tol_px from the next whole one. */
inline bool tile_between_pixels(const GodotLoadRect& place, float tol_px) {
    bool between = false;
    for (const float side : {place.left, place.top, place.left + place.width, place.top + place.height}) {
        between = between || std::fabs(side - std::round(side)) > tol_px;
    }
    return between;
}

/**
 * start_tiles_whole_pixels: the screen of `tiles` units in a window of `share` of screen_w by screen_h, each tile drawn
 * where start_tile_snapped puts it and framed as wide as start_tile_edge says. snap 0 (the counter probe) draws the
 * tiles where the grid lays them, in the window in which the grid shrinks to fit.
 */
inline tile_acc::Trace tile_whole_pixels(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"tiles", "steps", "screen_w", "screen_h", "share", "edge_px", "tol_px", "shift_px", "snap"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const float share = tile_acc::param_of(params, "share");
    const float tol_px = tile_acc::param_of(params, "tol_px");
    const float shift_px = tile_acc::param_of(params, "shift_px") + tol_px;
    const bool snap = tile_acc::param_of(params, "snap") > 0.5f;
    const auto tiles = static_cast<uint32_t>(tile_acc::param_of(params, "tiles"));
    const GodotLoadRect safe{0.0f, 0.0f, tile_acc::param_of(params, "screen_w") * share,
                             tile_acc::param_of(params, "screen_h") * share};
    const GodotLoadLayout layout = start_load_layout(safe, tiles, static_cast<uint32_t>(tile_acc::param_of(params, "steps")),
                                                     entry_versions_line(safe.width, safe.height));
    const float edge = start_tile_edge(tile_acc::param_of(params, "edge_px"), layout.grid.scale);
    uint32_t wrong = edge < 1.0f || std::fabs(edge - std::round(edge)) > tol_px ? 1u : 0u;
    for (uint32_t i = 0u; i < tiles; ++i) {
        const GodotLoadRect laid = start_tile_place(layout, i);
        const GodotLoadRect drawn = snap ? start_tile_snapped(laid) : laid;
        const bool moved = std::fabs(drawn.left - laid.left) > shift_px || std::fabs(drawn.top - laid.top) > shift_px;
        wrong += moved || tile_between_pixels(drawn, tol_px) ? 1u : 0u;
    }
    tile_acc::record(trace, "wrong", static_cast<float>(wrong));
    return trace;
}

}  // namespace ase::adp::godot::test
