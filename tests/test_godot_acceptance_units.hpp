#pragma once

/**
 * ASE ADAPTER TESTS - THE SCENARIO OF THE UNITS' FIRST LOAD
 *
 * @file        test_godot_acceptance_units.hpp
 * @brief       unit_load_ready: every unit of the bundle reports its first load over, judged on the host
 * @description AC-AVT-ADP-GODOT-0023. The scenario runs the embedded host on the start world, booted as the window
 *              boots it (window_boot of test_godot_acceptance_world.hpp), and reads each frame the units as the
 *              adapter keeps them, one per unit of the bundle index in its order, from the port hub.unit.v1.
 *              units_ready is 1 in a frame in which each stands with the phase of a ready unit.
 *
 *              Every number comes from the criterion; a parameter it does not name stops the scenario with an empty
 *              trace, and the measure fails on it instead of running on a default. test_godot_acceptance.cpp
 *              includes this header and names the scenario in scenario_named.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-11
 * @modified    2026-12-24
 * @version     00.00.01.00003 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_acceptance_world.hpp"

#include <ase/adp/godot/godot_host_unit_view.hpp>
#include <ase/adp/godot/godot_start_tiles.hpp>

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

namespace ase::adp::godot::test {

/** The names unit_load_ready reads, every one required of the criterion. */
inline const std::vector<std::string>& unit_params() {
    static const std::vector<std::string> names = {"frame_s", "seconds", "units_hidden"};
    return names;
}

/** The name of the phase a unit stands in, by the five numbers its record carries; "unnamed" before the port named them. */
inline const char* unit_phase_name(const VivariumUnitView& view) {
    const VivariumUnitPhases& phases = view.phases;
    if (!unit_phases_named(phases)) {
        return "unnamed";
    }
    if (view.phase >= phases.ready) {
        return "ready";
    }
    if (view.phase >= phases.warmup) {
        return "warmup";
    }
    if (view.phase >= phases.preload) {
        return "preload";
    }
    return view.phase >= phases.init ? "init" : "pending";
}

/** One line per unit of the bundle that is not ready, empty once each is; `hidden` reads none of them. */
inline std::string units_missing(const GodotHostResourceManager& host, bool hidden) {
    const std::vector<VivariumBundleUnit>& units = host.get_bundle().units;
    const std::vector<VivariumUnitView>& views = host.get_units();
    if (units.empty() || views.size() != units.size() || hidden) {
        return "\n  " + std::to_string(views.size()) + " units read of " + std::to_string(units.size());
    }
    std::string missing;
    for (const VivariumBundleUnit& unit : units) {
        // the unit is found by the id of its name, never by its place in the list: exactly one view carries it
        const uint32_t id = ase::kernel::KernelEmbeddedHost::name_id(unit.unit.c_str());
        uint32_t found = 0u;
        const VivariumUnitView* held = nullptr;
        for (const VivariumUnitView& view : views) {
            if (view.object_id == id) {
                held = &view;
                ++found;
            }
        }
        if (found != 1u) {
            missing += "\n  " + unit.unit + ": " + std::to_string(found) + " views under its id";
        } else if (!unit_ready(*held)) {
            // "unit <name> phase <p> of ready <r>" is what the harness reads to bind a red loading to the unit that did
            // not get ready (lib/unit_acceptance.py READY_UNIT, register B5098)
            missing += "\n  unit " + unit.unit + " phase " + std::to_string(held->phase) + " of ready " +
                       std::to_string(held->phases.ready) + " (" + unit_phase_name(*held) + ") ms " +
                       std::to_string(held->ms) + ";";
        }
    }
    return missing;
}

/**
 * One sample per frame of frame_s wall time: 1 once every unit of the bundle stands ready among the units the
 * adapter read. The units missing in the last frame go to the standard output, so a red run names them. An empty
 * trace when the host does not boot.
 */
inline world_acc::Trace unit_load_ready(const std::vector<world_acc::Param>& params) {
    world_acc::Trace trace;
    for (const std::string& name : unit_params()) {
        if (std::isnan(world_acc::param_of(params, name))) {
            return trace;
        }
    }
    const float frame_s = world_acc::param_of(params, "frame_s");
    const float seconds = world_acc::param_of(params, "seconds");
    const bool hidden = world_acc::param_of(params, "units_hidden") >= 0.5f;
    if (frame_s <= 0.0f || seconds <= 0.0f) {
        return trace;
    }
    AdapterEnvironment& env = environment(window_boot);
    if (env.booted != ase::kernel::HostStatusOk) {
        return trace;
    }
    trace.dt = frame_s;
    const auto frames = static_cast<uint32_t>(seconds / frame_s);
    const auto frame = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
        std::chrono::duration<double>(static_cast<double>(frame_s)));
    auto due = std::chrono::steady_clock::now();
    std::string missing;
    for (uint32_t i = 0u; i < frames; ++i) {
        if (world_acc::stopped(trace)) {
            break;
        }
        due += frame;
        if (env.resources.advance(static_cast<double>(frame_s)) != ase::kernel::HostStatusOk) {
            return world_acc::Trace{};
        }
        missing = units_missing(env.resources, hidden);
        world_acc::record(trace, "units_ready", missing.empty() ? 1.0f : 0.0f);
        std::this_thread::sleep_until(due);
    }
    std::printf("unit_load_ready: %s%s\n", missing.empty() ? "every unit is ready" : "units not ready:",
                missing.c_str());
    start_diag()["unit_load_ready" + std::to_string(world_acc::param_of(params, "units_hidden"))] =
        missing.empty() ? "every unit is ready" : "units not ready:" + missing;
    return trace;
}

/** The names start_tiles_loaded reads, every one required of the criterion. */
inline const std::vector<std::string>& tiles_loaded_params() {
    static const std::vector<std::string> names = {"frame_s", "seconds", "side_by_side", "withheld"};
    return names;
}

/**
 * start_tiles_loaded: the tiles of the real bundle over its real load, stepped as the window steps them. A unit that
 * does not load is an error (operator 2026-12-21): one sample per frame of frame_s wall time, tiles_loaded 1 once every
 * tile has lit and is done, no tile lit ahead of its unit, and side_by_side tiles or more faded in side by side, as
 * units that load on several cores show. The tiles that stay grey or loading go to the standard output by unit. withheld 1
 * (the counter probe) keeps the first unit of the load order from loading: its tile and every tile that needs it stay
 * grey.
 *
 * WALL TIME IS WAITED ONLY WHILE A UNIT LOADS. The load runs on threads of its own, so its frames are paced; once every
 * unit reports ready the rest is the clock of the screen alone, which goes on by frame_s per frame without a wait and
 * never slower than the wall. A done tile stays done, so with every tile done the world is still and the run leaps to
 * its last frame (acc::leap). The two runs waited 50 s each and held the fast run of the adapter for 101.8 s.
 */
inline world_acc::Trace start_tiles_loaded(const std::vector<world_acc::Param>& params) {
    world_acc::Trace trace;
    for (const std::string& name : tiles_loaded_params()) {
        if (std::isnan(world_acc::param_of(params, name))) {
            return trace;
        }
    }
    const float frame_s = world_acc::param_of(params, "frame_s");
    const float seconds = world_acc::param_of(params, "seconds");
    const auto side_by_side = static_cast<uint32_t>(world_acc::param_of(params, "side_by_side"));
    const bool withheld = world_acc::param_of(params, "withheld") >= 0.5f;
    if (frame_s <= 0.0f || seconds <= 0.0f) {
        return trace;
    }
    AdapterEnvironment& env = environment(window_boot);
    if (env.booted != ase::kernel::HostStatusOk) {
        return trace;
    }
    const std::vector<VivariumBundleUnit>& bundle = env.resources.get_bundle().units;
    std::vector<GodotStartTile> tiles(bundle.size());
    for (std::size_t i = 0u; i < bundle.size(); ++i) {
        tiles[i].unit = bundle[i].unit;
        tiles[i].needs = bundle[i].needs;
    }
    trace.dt = frame_s;
    const auto frames = static_cast<uint32_t>(seconds / frame_s);
    const auto frame = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
        std::chrono::duration<double>(static_cast<double>(frame_s)));
    const ThreadShare share_from = thread_share();
    const auto began = std::chrono::steady_clock::now();
    auto due = began;
    uint64_t show_ms = 0u;
    uint64_t wall_ms = 0u;
    uint32_t together = 0u;  // the most tiles that faded in side by side
    bool ahead = false;      // a tile lit while its unit did not load
    world_acc::Rest rest;    // asleep once every tile is done
    for (uint32_t i = 0u; i < frames && !world_acc::stopped(trace); ++i) {
        i = world_acc::leap(trace, i, frames, rest);
        due += frame;
        if (env.resources.advance(static_cast<double>(frame_s)) != ase::kernel::HostStatusOk) {
            return world_acc::Trace{};
        }
        const std::vector<VivariumUnitView>& views = env.resources.get_units();
        bool loading = views.size() != tiles.size();
        for (const VivariumUnitView& view : views) {
            loading = loading || !unit_ready(view);
        }
        for (std::size_t t = 0u; t < tiles.size() && t < views.size(); ++t) {
            const uint32_t phase = withheld && t == 0u ? views[t].phases.pending : views[t].phase;
            start_tile_load(tiles[t], views[t].phases, phase, views[t].ms);
        }
        const auto stood_ms = static_cast<uint64_t>(
            std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - began).count());
        const auto frame_ms = static_cast<uint64_t>(static_cast<double>(i) * static_cast<double>(frame_s) * 1000.0);
        const uint64_t now_ms = loading || stood_ms > frame_ms ? stood_ms : frame_ms;
        show_ms += start_show_step(now_ms - wall_ms);
        wall_ms = now_ms;
        start_tiles_open(tiles, GODOT_TILE_BEAT_MS, now_ms, show_ms);
        uint32_t fading = 0u;
        for (const GodotStartTile& tile : tiles) {
            const bool lit = tile.shown != GODOT_TILE_WAITING;
            fading += lit && show_ms - tile.active_since_ms < GODOT_TILE_BEAT_MS ? 1u : 0u;
            ahead = ahead || (lit && tile.phase < tile.phases.preload);
        }
        together = fading > together ? fading : together;
        const bool loaded = !tiles.empty() && start_tiles_done(tiles) && !ahead && together >= side_by_side;
        world_acc::record(trace, "tiles_loaded", loaded ? 1.0f : 0.0f);
        rest.asleep = !tiles.empty() && start_tiles_done(tiles);
        if (loading) {
            std::this_thread::sleep_until(due);
        }
    }
    std::string grey;
    for (const GodotStartTile& tile : tiles) {
        if (tile.shown != GODOT_TILE_DONE) {
            grey += "\n  " + tile.unit + (tile.shown == GODOT_TILE_WAITING ? ": grey" : ": loading");
        }
    }
    std::printf("start_tiles_loaded: %u of %zu tiles done, %u faded in side by side at most%s%s\n", start_tiles_ready(tiles),
                tiles.size(), together, ahead ? ", a tile lit ahead of its unit" : "", grey.c_str());
    start_diag()["start_tiles_loaded" + std::to_string(world_acc::param_of(params, "withheld"))] =
        std::to_string(start_tiles_ready(tiles)) + " of " + std::to_string(tiles.size()) + " tiles done, " +
        std::to_string(together) + " faded in side by side at most" + (ahead ? ", a tile lit ahead of its unit" : "") +
        grey + "; " + share_line(share_from);
    return trace;
}

}  // namespace ase::adp::godot::test
