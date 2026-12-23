#pragma once

/**
 * ASE ADAPTER TESTS - THE SCENARIOS OF THE LOADING SCREEN
 *
 * @file        test_godot_acceptance_tiles.hpp
 * @brief       start_unit_floor, start_tiles_reflow, start_tiles_identity, start_bar_monotone: the loading screen
 * @description AC-AVT-ADP-GODOT-0025 to 0028, the loading screen of PLAN_ASE_VIVARIUM_PREP_LOADER judged without a
 *              window, over the code the view draws from (godot_start_tiles.hpp, godot_start_bar.hpp).
 *
 *                start_unit_floor      (V5) units whose load takes no time step through the frames of the window;
 *                                      wrong is 1 once a tile stands as done that was not drawn as active for
 *                                      floor_ms, or shows another load time than the port gave.
 *                start_tiles_reflow    (V3) the screen laid on three real surfaces, width by height; wrong counts
 *                                      the zones and tiles off the safe area, over one another or off their size,
 *                                      and the surfaces with other columns or rows than asked.
 *                start_tiles_identity  (V1, V2) the tiles of every unit of the bundle and the version lines with
 *                                      the words of vivarium_start.json and the VERSION files; wrong counts the
 *                                      tiles and lines with a word or colour of another.
 *                start_bar_monotone    (V6) the bar over runs in which the units report beside one another in a drawn
 *                                      order; wrong is 1 in a frame in which it falls, leaps or is full before the
 *                                      last condition of the lift, or does not fill behind it. The order of the tiles
 *                                      is judged by start_tiles_staggered (test_godot_acceptance_start_look.hpp).
 *
 *              Every number comes from the criterion; a parameter it does not name stops the scenario with an empty
 *              trace, and the measure fails on it instead of running on a default. test_godot_acceptance.cpp
 *              includes this header and names the scenarios in scenario_named.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-12-11
 * @modified    2026-12-21
 * @version     00.00.01.00003 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_unit_view.hpp>
#include <ase/adp/godot/godot_start_bar.hpp>
#include <ase/adp/godot/godot_start_tiles.hpp>

#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>
#include <ase/math/math.hpp>

#include <ase/tests/acceptance_criterion.hpp>
#include <ase/tests/acceptance_measure.hpp>

#include "test_godot_unit_version.hpp"

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

namespace tile_acc = ase::tests::acceptance;

/** The number of one load phase as hub_constants.json holds it, the numbers a record of hub.unit.v1 carries. */
inline uint32_t tile_phase_number(const std::string& constants, const std::string& phase) {
    const std::string value_key = "\"value\": ";
    const std::size_t line = constants.find("\"HUB_CONST_KRN_UNIT_PHS_" + phase + "\"");
    const std::size_t value = line == std::string::npos ? line : constants.find(value_key, line);
    return value == std::string::npos
               ? 0u
               : static_cast<uint32_t>(std::strtoul(constants.c_str() + value + value_key.size(), nullptr, 10));
}

/** The five phase numbers of ase-hub. */
inline VivariumUnitPhases tile_phases() {
    const std::string constants = ase::fileio::read_text(
        ase::fileio::path_join(ASE_ADP_GODOT_ACCEPTANCE_DIR, "../../../modules/ase-hub/data/hub_constants.json"));
    VivariumUnitPhases phases;
    phases.pending = tile_phase_number(constants, "PEND");
    phases.init = tile_phase_number(constants, "INIT");
    phases.preload = tile_phase_number(constants, "PREL");
    phases.warmup = tile_phase_number(constants, "WARM");
    phases.ready = tile_phase_number(constants, "RDY");
    return phases;
}

/** False when the criterion leaves one of `names` out. */
inline bool tile_params(const std::vector<tile_acc::Param>& params, const std::vector<std::string>& names) {
    for (const std::string& name : names) {
        if (std::isnan(tile_acc::param_of(params, name))) {
            return false;
        }
    }
    return true;
}

/**
 * start_unit_floor: `tiles` units, each ready in the very frame its load begins, the loads begun over the first five
 * frames of frame_ms. skip 1 (the counter probe) shows every tile as done at once, a screen that leaves a unit out.
 */
inline tile_acc::Trace tile_floor(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"tiles", "frames", "frame_ms", "floor_ms", "skip"})) {
        return trace;
    }
    constexpr uint32_t starts = 5u;  // the loads begin over this many frames, several in each
    const auto frames = static_cast<uint32_t>(tile_acc::param_of(params, "frames"));
    const float frame_ms = tile_acc::param_of(params, "frame_ms");
    const auto floor_ms = static_cast<uint64_t>(tile_acc::param_of(params, "floor_ms"));
    const bool skip = tile_acc::param_of(params, "skip") > 0.5f;
    trace.dt = frame_ms * 0.001f;
    const VivariumUnitPhases phases = tile_phases();
    if (!unit_phases_named(phases)) {
        return trace;
    }
    std::vector<GodotStartTile> tiles(static_cast<std::size_t>(tile_acc::param_of(params, "tiles")));
    std::vector<uint64_t> first_active(tiles.size(), 0u);  // ms at which a tile was first drawn active, 0 for never
    for (uint32_t frame = 1u; frame <= frames; ++frame) {
        const auto now_ms = static_cast<uint64_t>(frame_ms * static_cast<float>(frame));
        bool wrong = false;
        for (std::size_t i = 0u; i < tiles.size(); ++i) {
            const double ms = i % 3u == 0u ? 0.0 : 1.5 * static_cast<double>(i);  // some units took no time at all
            if (frame > i % starts) {
                start_tile_load(tiles[i], phases, phases.ready, ms);
                wrong = wrong || tiles[i].ms != ms;
            }
            tiles[i].shown = skip ? GODOT_TILE_DONE : tiles[i].shown;
        }
        start_tiles_step(tiles, 0u, now_ms);  // the floor of each tile alone; the beat is judged in start_bar_monotone
        for (std::size_t i = 0u; i < tiles.size(); ++i) {
            if (tiles[i].shown == GODOT_TILE_ACTIVE && first_active[i] == 0u) {
                first_active[i] = now_ms;
            }
            const bool seen = first_active[i] != 0u && now_ms - first_active[i] >= floor_ms;
            wrong = wrong || (tiles[i].shown == GODOT_TILE_DONE && !seen);
        }
        // the load ends: a floor that never opens would hold the screen for good
        wrong = wrong || (frame == frames && !start_tiles_done(tiles));
        tile_acc::record(trace, "wrong", wrong ? 1.0f : 0.0f);
    }
    return trace;
}

/** The highest line of a surface of `width` by `height` pixels at which a picture has its version lines begin (_ui.hpp). */
inline float entry_versions_line(float width, float height);

/** The units of the bundle in `bundle` in the order of its index, then the adapter's own (defined below). */
inline std::vector<std::string> tile_units(const std::string& bundle);

/** True where two rectangles share a pixel. */
inline bool tile_overlap(const GodotLoadRect& a, const GodotLoadRect& b) {
    return a.left < b.left + b.width && b.left < a.left + a.width && a.top < b.top + b.height && b.top < a.top + a.height;
}

/** The zones and tiles of `layout` that leave the safe area, lie over one another or miss the tile's size. */
inline uint32_t tile_misplaced(const GodotLoadLayout& layout, const GodotLoadRect& safe, uint32_t tiles, float tile_w,
                               float tile_h, float stretch) {
    uint32_t wrong = 0u;
    std::vector<GodotLoadRect> placed = {layout.title, layout.spinner, layout.loading, layout.bar,
                                         layout.percent, layout.steps, layout.versions};
    for (uint32_t i = 0u; i < tiles; ++i) {
        const GodotLoadRect place = start_tile_place(layout, i);
        wrong += (std::fabs(place.width * stretch - tile_w) > 0.01f || std::fabs(place.height * stretch - tile_h) > 0.01f) ? 1u : 0u;
        placed.push_back(place);
    }
    for (std::size_t i = 0u; i < placed.size(); ++i) {
        const GodotLoadRect& one = placed[i];
        const bool inside = one.width > 0.0f && one.height > 0.0f && one.left >= safe.left && one.top >= safe.top &&
                            one.left + one.width <= safe.left + safe.width && one.top + one.height <= safe.top + safe.height;
        wrong += inside ? 0u : 1u;
        for (std::size_t j = i + 1u; j < placed.size(); ++j) {
            wrong += tile_overlap(one, placed[j]) ? 1u : 0u;
        }
    }
    return wrong;
}

/**
 * start_tiles_reflow: the screen of `tiles` units on the Pixel 8 held across, on a 4K window and on a 4:3 tablet, one
 * sample each; inset_px is the camera cut-out on the left edge. stretch above 1 (the counter probe) lays the screen
 * for a surface that many times smaller and draws it that much larger, the tiles that grow with the screen.
 */
inline tile_acc::Trace tile_grid(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"tiles", "steps", "tile_w", "tile_h", "inset_px", "stretch", "phone_w", "phone_h",
                              "phone_columns", "phone_rows", "wide_w", "wide_h", "wide_columns", "wide_rows", "tablet_w",
                              "tablet_h", "tablet_columns", "tablet_rows"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const auto tiles = static_cast<uint32_t>(tile_acc::param_of(params, "tiles"));
    const auto steps = static_cast<uint32_t>(tile_acc::param_of(params, "steps"));
    const float inset = tile_acc::param_of(params, "inset_px");
    const float stretch = tile_acc::param_of(params, "stretch");
    // the tiles of the REAL bundle (PLAN_ASE_VIVARIUM_PREP_LOADER 10.5): the count laid is the count the bundle
    // index names with the adapter's own tile, so a grid for a number the bundle does not carry counts wrong
    const bool bundled = tile_units(ASE_ADP_GODOT_TEST_BUNDLE).size() == static_cast<std::size_t>(tiles);
    for (const std::string surface : {"phone", "wide", "tablet"}) {
        const float width = tile_acc::param_of(params, surface + "_w") / stretch;
        const float height = tile_acc::param_of(params, surface + "_h") / stretch;
        const GodotLoadRect safe{inset, 0.0f, width - inset, height};
        const GodotLoadLayout layout = start_load_layout(safe, tiles, steps, entry_versions_line(width, height));
        uint32_t wrong = tile_misplaced(layout, safe, tiles, tile_acc::param_of(params, "tile_w"),
                                        tile_acc::param_of(params, "tile_h"), stretch);
        // more surface shows more tiles beside one another, and no row more than the columns need
        wrong += static_cast<float>(layout.grid.columns) < tile_acc::param_of(params, surface + "_columns") ? 1u : 0u;
        wrong += static_cast<float>(layout.grid.rows) > tile_acc::param_of(params, surface + "_rows") ? 1u : 0u;
        wrong += bundled ? 0u : 1u;
        tile_acc::record(trace, "wrong", static_cast<float>(wrong));
    }
    return trace;
}

/** The quoted word behind `key` on the line of `text` that begins at `at`; empty without it. */
inline std::string tile_word(const std::string& text, std::size_t at, const std::string& key) {
    const std::size_t found = at == std::string::npos ? at : text.find(key, at);
    const std::size_t end = at == std::string::npos ? at : text.find('\n', at);
    if (found == std::string::npos || found > end) {
        return {};
    }
    const std::size_t open = found + key.size();
    const std::size_t close = text.find('"', open);
    return close == std::string::npos ? std::string() : text.substr(open, close - open);
}

/** The word of `name` in the section `section` of the start configuration; empty without it. */
inline std::string tile_config_word(const std::string& text, const std::string& section, const std::string& name) {
    const std::string key = "\"" + name + "\": \"";
    const std::size_t start = text.find("\"" + section + "\"");
    return start == std::string::npos ? std::string() : tile_word(text, text.find(key, start), key);
}

/** The colour text #rrggbb the token `token` carries in colors.ts of SHA, its own or that of the token it names. */
inline std::string tile_colour_word(const std::string& text, const std::string& token) {
    const std::size_t line = text.find("export const " + token + " ");
    const std::size_t end = line == std::string::npos ? line : text.find('\n', line);
    const std::size_t open = line == std::string::npos ? line : text.find('\'', line);
    const std::size_t sign = line == std::string::npos ? line : text.find("= ", line);
    if (sign < end && open > end) {  // the line names another token
        std::size_t stop = sign + 2u;
        while (stop < end && (text[stop] == '_' || (text[stop] >= 'A' && text[stop] <= 'Z'))) {
            ++stop;
        }
        return tile_colour_word(text, text.substr(sign + 2u, stop - sign - 2u));
    }
    const std::size_t close = open == std::string::npos ? open : text.find('\'', open + 1u);
    return close == std::string::npos || close > end ? std::string() : text.substr(open + 1u, close - open - 1u);
}

/** The units of the bundle index of `bundle` in its order, the adapter behind them. */
inline std::vector<std::string> tile_units(const std::string& bundle) {
    std::vector<std::string> units;
    std::istringstream index(ase::fileio::read_text(ase::fileio::path_join(bundle, "avt_bundle.index")));
    std::string line;
    while (std::getline(index, line)) {
        std::istringstream words(line);
        std::string key;
        std::string sign;
        std::string unit;
        if (words >> key >> sign >> unit && key == "unit" && sign == "=") {
            units.push_back(unit);
        }
    }
    units.push_back(GODOT_TILE_ADAPTER);
    return units;
}

/** The value of KEY=... of the VERSION file of `unit`, the key `suffix` behind the unit's name; empty without it. */
inline std::string tile_version_word(const std::string& unit, const std::string& suffix) {
    return unit_version_word(ase::fileio::path_join(ASE_ADP_GODOT_ACCEPTANCE_DIR, "../../.."), unit, suffix);
}

/** The colour the criterion asks for a status, as 0xRRGGBBAA; 0 for a status it does not name. */
inline uint32_t tile_status_asked(const std::vector<tile_acc::Param>& params, const std::string& status) {
    const float asked = tile_acc::param_of(params, "rgb_" + status);
    return std::isnan(asked) ? 0u : ((static_cast<uint32_t>(asked) << 8u) | 0xFFu);
}

/**
 * start_tiles_identity: one sample per tile of the bundle and the adapter and one per status of the chain. A tile is
 * wrong without a short name of its own, with another version or status than the VERSION file of its unit, or with
 * another badge colour than rgb_<status> asks; a status is wrong where colors.ts of SHA holds another colour, where the
 * start configuration holds a colour of its own, or where a version line carries it in brackets. nameless 1 (the counter probe) leaves the units out of build.identity.
 */
inline tile_acc::Trace tile_colours(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    const std::vector<std::string> chain = {"seed", "poc", "init", "core", "feat", "refine", "alpha", "beta", "stable"};
    if (!tile_params(params, {"units", "nameless"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const bool nameless = tile_acc::param_of(params, "nameless") > 0.5f;
    const std::string config = ase::fileio::read_text(ase::fileio::path_join(
        ASE_ADP_GODOT_ACCEPTANCE_DIR, "../../../clients/avt-client-android/config/vivarium_start.json"));
    const std::vector<std::string> units = tile_units(ASE_ADP_GODOT_TEST_BUNDLE);
    GodotTileWords words;
    std::map<std::string, std::string> identity;
    for (const std::string& unit : units) {
        const std::string label = tile_config_word(config, "labels", unit);
        if (!label.empty()) {
            words.labels[unit] = label;
        }
        identity[GODOT_TILE_IDENTITY + unit] =
            nameless ? std::string() : tile_version_word(unit, "") + " " + tile_version_word(unit, "_STATUS");
    }
    const std::string colours = ase::fileio::read_text(ase::fileio::path_join(
        ASE_ADP_GODOT_ACCEPTANCE_DIR, "../../../clients/sha-client-web/sha-web-styles/src/colors.ts"));
    for (const std::string& status : chain) {
        words.colours[status] = start_tile_colour(tile_colour_word(colours, start_status_token(status)));
    }
    // one palette: the start configuration holds no colour of a status beside that of SHA
    const bool one_palette = config.find("status_colours") == std::string::npos;
    std::vector<GodotStartTile> tiles;
    start_tiles_lay(tiles, units, identity, words);
    const bool counted = tiles.size() == static_cast<std::size_t>(tile_acc::param_of(params, "units"));
    std::set<std::string> labels;
    for (const GodotStartTile& tile : tiles) {
        unsigned figures[4] = {};
        const bool version = std::sscanf(tile.version.c_str(), "%u.%u.%u.%u", &figures[0], &figures[1], &figures[2], &figures[3]) == 4 &&
                             tile.version == tile_version_word(tile.unit, "");
        const uint32_t asked = tile_status_asked(params, tile.status);
        const bool badge = asked != 0u && status_colour(words, tile.status) == asked &&
                           tile.status == tile_version_word(tile.unit, "_STATUS");
        const bool named = words.labels.count(tile.unit) == 1u && labels.insert(tile.label).second;
        if (!(counted && version && badge && named)) {
            std::printf("start_tiles_identity: %s label=%s version=%s status=%s\n", tile.unit.c_str(), tile.label.c_str(),
                        tile.version.c_str(), tile.status.c_str());
        }
        tile_acc::record(trace, "wrong", counted && version && badge && named ? 0.0f : 1.0f);
    }
    for (const std::string& status : chain) {
        const uint32_t asked = tile_status_asked(params, status);
        const UiVersionLine line = start_version_line(words, "vivarium", "00.01.02.00003", status);
        const bool right = one_palette && asked != 0u && line.colour == asked && line.status == status &&
                           line.text == "vivarium 00.01.02.00003";
        tile_acc::record(trace, "wrong", right ? 0.0f : 1.0f);
    }
    return trace;
}

/** A drawn share of 0 to 1 from the running state `state`, the same row of numbers on every machine. */
inline double tile_drawn(uint32_t& state) {
    state = state * 1664525u + 1013904223u;
    return static_cast<double>(state >> 8u) / 16777216.0;
}

/**
 * start_bar_monotone: `runs` loads of load_s seconds, in each the four phases of every tile and the client steps at
 * drawn moments, the last condition of the lift `quiet` frames behind the last of them; frames of frame_ms. raw 1
 * (the counter probe) draws the goal itself instead of the bar, which is full before the last condition stands.
 * Every tile behind the first three needs one before it, and the tiles light on the beat of the window
 * (GODOT_TILE_BEAT_MS), so a run lasts the load and one beat per tile.
 */
inline tile_acc::Trace tile_bar(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"runs", "tiles", "steps", "frame_ms", "load_s", "quiet", "per_second", "leap", "seed", "raw"})) {
        return trace;
    }
    const auto runs = static_cast<uint32_t>(tile_acc::param_of(params, "runs"));
    const auto units = static_cast<uint32_t>(tile_acc::param_of(params, "tiles"));
    const auto steps = static_cast<uint32_t>(tile_acc::param_of(params, "steps"));
    const float frame_ms = tile_acc::param_of(params, "frame_ms");
    const double load_ms = static_cast<double>(tile_acc::param_of(params, "load_s")) * 1000.0;
    const auto quiet = static_cast<uint32_t>(tile_acc::param_of(params, "quiet"));
    const double per_second = static_cast<double>(tile_acc::param_of(params, "per_second"));
    const double leap = static_cast<double>(tile_acc::param_of(params, "leap"));
    const bool raw = tile_acc::param_of(params, "raw") > 0.5f;
    if (frame_ms <= 0.0f) {
        return trace;
    }
    trace.dt = frame_ms * 0.001f;
    auto state = static_cast<uint32_t>(tile_acc::param_of(params, "seed"));
    const VivariumUnitPhases phases = tile_phases();
    if (!unit_phases_named(phases)) {
        return trace;
    }
    for (uint32_t run = 0u; run < runs; ++run) {
        std::vector<double> phase_at(static_cast<std::size_t>(units) * phases.ready);    // ms each phase stands
        std::vector<double> step_at(steps);                                              // ms each client step stands
        for (uint32_t i = 0u; i < units; ++i) {
            double at = tile_drawn(state) * load_ms * 0.5;
            for (uint32_t phase = 0u; phase < phases.ready; ++phase) {
                at += tile_drawn(state) * load_ms * 0.125;
                phase_at[static_cast<std::size_t>(i) * phases.ready + phase] = at;
            }
        }
        for (double& at : step_at) {
            at = tile_drawn(state) * load_ms;
        }
        std::vector<GodotStartTile> tiles(units);
        for (uint32_t i = 3u; i < units; ++i) {
            tiles[i].needs.push_back(i / 3u);
        }
        GodotStartBar bar;
        double before = 0.0;
        uint32_t rested = 0u;
        const double beats_ms = static_cast<double>(units) * static_cast<double>(GODOT_TILE_BEAT_MS + frame_ms);
        const auto frames =
            static_cast<uint32_t>((load_ms + beats_ms + 3000.0) / static_cast<double>(frame_ms)) + quiet;
        uint32_t full_at = 0u;  // frame in which the bar stood full, 0 before
        uint64_t last_ms = 0u;
        for (uint32_t frame = 1u; frame <= frames && full_at == 0u; ++frame) {
            const auto now_ms = static_cast<uint64_t>(static_cast<double>(frame_ms) * static_cast<double>(frame));
            for (uint32_t i = 0u; i < units; ++i) {
                uint32_t phase = 0u;
                while (phase < phases.ready &&
                       phase_at[static_cast<std::size_t>(i) * phases.ready + phase] <= static_cast<double>(now_ms)) {
                    ++phase;
                }
                start_tile_load(tiles[i], phases, phase, 0.0);
            }
            start_tiles_step(tiles, GODOT_TILE_BEAT_MS, now_ms);
            uint32_t stood = 0u;
            for (const double at : step_at) {
                stood += at <= static_cast<double>(now_ms) ? 1u : 0u;
            }
            const bool loaded = stood == steps && start_tiles_done(tiles);
            rested += loaded ? 1u : 0u;
            const bool complete = loaded && rested > quiet;
            const double goal = start_tiles_shown(tiles, now_ms);
            start_bar_step(bar, goal, complete, now_ms);
            bar.shown = raw ? goal : bar.shown;
            const double pace = ase::math::min(leap, per_second * static_cast<double>(now_ms - last_ms) * 0.001);
            const bool fell = bar.shown < before;
            const bool leapt = bar.shown - before > pace + 1e-9;
            const bool early = !complete && (start_bar_full(bar) || start_bar_percent(bar) >= 100u);
            const bool torn = start_bar_full(bar) != (start_bar_percent(bar) == 100u);
            full_at = start_bar_full(bar) ? frame : 0u;
            const bool stuck = frame == frames && full_at == 0u;
            tile_acc::record(trace, "wrong", fell || leapt || early || torn || stuck ? 1.0f : 0.0f);
            before = bar.shown;
            last_ms = now_ms;
        }
    }
    return trace;
}

}  // namespace ase::adp::godot::test
