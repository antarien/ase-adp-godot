#pragma once

/**
 * ASE ADAPTER TESTS - THE SCENARIOS OF THE START WORLD RUN
 *
 * @file        test_godot_acceptance_world.hpp
 * @brief       start_world_hold and host_lapse_end: the start world run, judged on the host
 * @description AC-AVT-ADP-GODOT-0013 and 0014. The scenarios run the embedded host on the start world, booted as the
 *              window boots it (window_boot: the host ticks on a thread of its own), and judge what a world run of
 *              the window meets before any window draws.
 *
 *                start_world_hold  the parts the start screen waits for, read from the host frame by frame of
 *                                  frame_s wall time: the four beds announced with stage and condition, the brooks of
 *                                  the start configuration on the stream port, the finest ground level, the scene the
 *                                  host serves (terrain, streams, templates and the focused birch on the first bed,
 *                                  the fifth part of the scene), sky and clock, and the figures standing on ground
 *                                  ase-physics answered. The figure file and the pipelines are the window's and stand
 *                                  here. lifted is 1 once start_hold_step names GODOT_HOLD_RENDER. The counter probe
 *                                  figure_hidden reads the figures as not standing, the hold the window met.
 *                host_lapse_end   one long frame of jump_lapses times step_s, the return from the background advance()
 *                                  files, lands the clock where T.3 spent the entity space, the workshop growing the
 *                                  birch there in one jump; after_lapses long frames of step_s follow. No frame waits
 *                                  for wall time: each is followed only until the host laid it (pending_seconds 0).
 *                                  abort is 0 when the long frame ended OK and was laid, 1 otherwise, and one more
 *                                  sample is 1 when the whole run took longer than wall_s. A lapse that kills the
 *                                  process (EnTT entity_at at the entity mask) ends the program before its verdict
 *                                  turns green, and the crash stays red at this unit.
 *
 *              The third scenario of the start world, birch_stage_windows (AC-AVT-ADP-GODOT-0015), stands in
 *              test_godot_acceptance_birch.hpp; it boots through window_boot of this header and waits for the start
 *              world in birch_world_loaded here, the loading of the start world being this header's part.
 *
 *              Unlike the unit tests of the drawn figure, whose numbers are the test's own on purpose, every number
 *              here comes from the criterion; a parameter the criterion does not name stops the scenario with an
 *              empty trace, and the measure fails on it instead of running on a default. ONE TARGET, ONE SOURCE
 *              (cmake/adp_godot_acceptance.cmake): test_godot_acceptance.cpp, the unit of
 *              ase-adp-godot-acceptance-test, includes this header and names both scenarios in scenario_named.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-07
 * @modified    2026-12-24
 * @version     00.00.01.00015 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_start_hold.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_laid.hpp>

#include <ase/kernel/kernel_host_raster_tile.hpp>

#include <ase/tests/acceptance_criterion.hpp>
#include <ase/tests/acceptance_measure.hpp>

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <fstream>
#include <map>
#include <string>
#include <system_error>
#include <thread>
#include <vector>

namespace ase::adp::godot::test {

namespace world_acc = ase::tests::acceptance;

/** The boot the window runs: the host ticks on a thread of its own (godot_vivarium_node.cpp, sown.host_thread), on
 *  the start world of the bundle, as the start screen's offline start from the initial state boots it (sown.start_fresh):
 *  the kernel reads no last state, so a run never resumes where the previous run of the shared bundle ended (register
 *  B3776: the drafts run of 2026-12-15 20:56:58 read TIM_REQ_TIME_SEEK_SEQ 5 back and jumped the fresh seed by years). */
inline void window_boot(VivariumStartConfig& config) {
    config.host_thread = true;
    config.start_fresh = true;
}

/** Per scenario and value of its counter parameter: what the last run of the start world ended on, for the verdict. */
inline std::map<std::string, std::string>& start_diag() {
    static std::map<std::string, std::string> diag;
    return diag;
}

/** The time the living threads of this program computed and the time they stood ready without a core, in seconds. */
struct ThreadShare {
    double ran_s = 0.0;
    double waited_s = 0.0;
};

/** Reads ThreadShare from /proc/self/task/<id>/schedstat (nanoseconds on a core, nanoseconds in the run queue). */
inline ThreadShare thread_share() {
    ThreadShare share;
    std::error_code fault;
    for (const auto& task : std::filesystem::directory_iterator("/proc/self/task", fault)) {
        std::ifstream file(task.path() / "schedstat");
        double ran_ns = 0.0;
        double waited_ns = 0.0;
        if (file >> ran_ns >> waited_ns) {
            share.ran_s += ran_ns / 1.0e9;
            share.waited_s += waited_ns / 1.0e9;
        }
    }
    return share;
}

/** What the machine gave the threads since `from`: a red start world on a crowded machine shows a long wait here, one
 *  that waits for the code shows none (register B4804). */
inline std::string share_line(const ThreadShare& from) {
    const ThreadShare now = thread_share();
    return "the threads computed " + std::to_string(now.ran_s - from.ran_s) + " s and waited " +
           std::to_string(now.waited_s - from.waited_s) + " s for a core";
}

/** The names start_world_hold reads, every one required of the criterion. */
inline const std::vector<std::string>& hold_params() {
    static const std::vector<std::string> names = {"frame_s", "seconds", "figure_hidden"};
    return names;
}

/** The places of the beds of the start world the start screen waits for (VivariumView::announce_patches). */
inline constexpr uint32_t START_BEDS = 4u;

/** Every bed of the start world carries its record with a published stage and a known condition. */
inline bool beds_announced(const GodotHostResourceManager& resources) {
    for (uint32_t place = 0u; place < START_BEDS; ++place) {
        const VivariumPatchView* bed = resources.get_patch_at(place);
        if (bed == nullptr || bed->stage == GODOT_CODE_UNKNOWN || !bed->cond_known) {
            return false;
        }
    }
    return true;
}

/**
 * The start screen of the start world read from the host, one sample per frame of frame_s wall time: 1 once
 * start_hold_step names GODOT_HOLD_RENDER. The frame is paced to wall time as the window draws it, so the host
 * thread works each frame (B2328). An empty trace when the host does not boot.
 */
inline world_acc::Trace start_world_hold(const std::vector<world_acc::Param>& params) {
    world_acc::Trace trace;
    for (const std::string& name : hold_params()) {
        if (std::isnan(world_acc::param_of(params, name))) {
            return trace;
        }
    }
    const float frame_s = world_acc::param_of(params, "frame_s");
    const float seconds = world_acc::param_of(params, "seconds");
    const bool figure_hidden = world_acc::param_of(params, "figure_hidden") >= 0.5f;
    if (frame_s <= 0.0f || seconds <= 0.0f) {
        return trace;
    }
    AdapterEnvironment& env = environment(window_boot);
    if (env.booted != ase::kernel::HostStatusOk) {
        return trace;
    }
    // the brooks of the start configuration the boot of this run took
    std::string bundle = env.bundle;
    const std::size_t brooks = vivarium_config(bundle).brooks.size();
    trace.dt = frame_s;
    const auto frames = static_cast<uint32_t>(seconds / frame_s);
    const auto frame = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
        std::chrono::duration<double>(static_cast<double>(frame_s)));
    auto due = std::chrono::steady_clock::now();
    const ThreadShare share_from = thread_share();
    uint8_t holding = GODOT_HOLD_PATCHES;  // the step that holds the screen, named at the end of the run
    double laid = 0.0;
    std::vector<float> ready_at;  // seconds of the run at which each unit's first load was over, negative before
    for (uint32_t i = 0u; i < frames; ++i) {
        if (world_acc::stopped(trace)) {
            break;
        }
        due += frame;
        if (env.resources.advance(static_cast<double>(frame_s)) != ase::kernel::HostStatusOk) {
            return world_acc::Trace{};
        }
        const GodotHostResourceManager& host = env.resources;
        // the windows of the ground follow the figure's chunk, as VivariumView::follow_ground_skin moves them
        GodotGrndRstResourceManager& skin = env.resources.ground_raster();
        if (!host.get_figures().empty() && skin.get_chunk_m() > 0.0f) {
            const VivariumFigureView& led = host.get_figures().front();
            (void)skin.set_centre(static_cast<int32_t>(std::floor(led.x / skin.get_chunk_m())),
                                  static_cast<int32_t>(std::floor(led.z / skin.get_chunk_m())));
        }
        const VivariumPatchView* focused = host.get_patch_at(0u);
        StartHoldReading reading;
        reading.patches_announced = beds_announced(host);
        reading.brooks_carried = host.get_streams().size() >= brooks;
        reading.ground_laid = ground_laid_share(skin) >= 1.0;
        reading.scene_built = host.terrain_generation() > 0u && host.stream_generation() > 0u &&
                              host.template_generation() > 0u && focused != nullptr && focused->place == 0u;
        reading.sky_and_clock = host.get_sky().known && host.get_clock().known;
        reading.figure_loading = false;
        reading.figures_standing = !figure_hidden && host.figures_standing();
        reading.units_ready = host.units_ready();
        reading.jumping = false;
        const std::vector<VivariumUnitView>& units = host.get_units();
        ready_at.resize(units.size(), -1.0f);
        for (std::size_t u = 0u; u < units.size(); ++u) {
            if (ready_at[u] < 0.0f && unit_ready(units[u])) {
                ready_at[u] = static_cast<float>(i) * frame_s;
                std::printf("start_world_hold: %s ready after %.2f s, %.1f ms of its own\n",
                            host.get_bundle().units[u].unit.c_str(), static_cast<double>(ready_at[u]), units[u].ms);
            }
        }
        holding = start_hold_step(reading);
        laid = ground_laid_share(skin);
        world_acc::record(trace, "lifted", holding == GODOT_HOLD_RENDER ? 1.0f : 0.0f);
        std::this_thread::sleep_until(due);
    }
    std::printf("start_world_hold: ends on step %s, ground laid %.3f\n", start_hold_name(holding), laid);
    {
        const std::vector<VivariumUnitView>& units = env.resources.get_units();
        std::size_t ready = 0u;
        std::string pending;
        for (std::size_t u = 0u; u < units.size() && u < ready_at.size(); ++u) {
            ready += ready_at[u] >= 0.0f ? 1u : 0u;
            pending += ready_at[u] < 0.0f ? " " + env.resources.get_bundle().units[u].unit : "";
        }
        start_diag()["start_world_hold" + std::to_string(world_acc::param_of(params, "figure_hidden"))] =
            std::string("ends on step ") + start_hold_name(holding) + ", ground laid " + std::to_string(laid) + ", " +
            std::to_string(ready) + " of " + std::to_string(units.size()) + " units ready" +
            (pending.empty() ? "" : ", not ready:" + pending) + "; " + share_line(share_from);
    }
    // THE PARTS OF THE STEP scene (register B4533, AC-AVT-ADP-GODOT-0013): a run that ends on scene after every unit
    // was ready names which of the three generations and the focus bed at place 0 it still waits for
    {
        const VivariumPatchView* focus = env.resources.get_patch_at(0u);
        std::printf("start_world_hold: scene parts terrain_generation %llu stream_generation %llu template_generation %llu "
                    "focus %s place %u\n",
                    static_cast<unsigned long long>(env.resources.terrain_generation()),
                    static_cast<unsigned long long>(env.resources.stream_generation()),
                    static_cast<unsigned long long>(env.resources.template_generation()),
                    focus != nullptr ? "found" : "absent", focus != nullptr ? focus->place : 0u);
    }
    // THE BEDS THE STEP patches WAITS FOR (register B3630): which place has no record, no published stage or no known
    // condition at the end of the run, so a run that ends on patches names the bed and the missing part
    for (uint32_t place = 0u; place < START_BEDS; ++place) {
        const VivariumPatchView* bed = env.resources.get_patch_at(place);
        if (bed == nullptr) {
            std::printf("start_world_hold: bed %u has no record\n", place);
            continue;
        }
        // the raw condition of the record tells the two causes apart: NaN means ase-pl-flora filed no condition key
        // (its input row of ase-plant does not stand), a number means the code record of the port is not read
        std::printf("start_world_hold: bed %u object %u stage %u%s condition %s (raw %.3f) coverage %.3f\n", place,
                    bed->object_id, static_cast<unsigned>(bed->stage),
                    bed->stage == GODOT_CODE_UNKNOWN ? " (unknown)" : "", bed->cond_known ? "known" : "unknown",
                    bed->condition, bed->coverage);
    }
    // the ground per level: which level of the view windows the share above misses (registers B3630, B3664)
    const GodotGrndRstResourceManager& skin = env.resources.ground_raster();
    for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax; ++level) {
        const uint32_t layers = skin.get_window(level) * skin.get_window(level);
        uint32_t held = 0u;
        for (uint32_t layer = 0u; layer < layers; ++layer) {
            held += skin.get_heights(level, layer) != nullptr ? 1u : 0u;
        }
        std::printf("start_world_hold: ground level %u holds %u of %u fields\n", level, held, layers);
        // every chunk of the window around the centre chunk that holds no tile: which row or column the level misses
        const auto reach = static_cast<int32_t>(skin.get_window(level) / 2u);
        const int32_t centre_x = skin.get_chunk_m() > 0.0f && !env.resources.get_figures().empty()
                                     ? static_cast<int32_t>(std::floor(env.resources.get_figures().front().x / skin.get_chunk_m()))
                                     : 0;
        const int32_t centre_z = skin.get_chunk_m() > 0.0f && !env.resources.get_figures().empty()
                                     ? static_cast<int32_t>(std::floor(env.resources.get_figures().front().z / skin.get_chunk_m()))
                                     : 0;
        for (int32_t dz = -reach; layers > 0u && dz <= reach; ++dz) {
            for (int32_t dx = -reach; dx <= reach; ++dx) {
                if (!skin.has_tile(level, centre_x + dx, centre_z + dz)) {
                    std::printf("start_world_hold: ground level %u misses chunk %d,%d\n", level, centre_x + dx,
                                centre_z + dz);
                }
            }
        }
    }
    // the chunk the windows centred on against the metres of the led figure: ase-player keys the figure by the
    // chunk address of its position, the window by the metres over the chunk edge (register B3664)
    if (!env.resources.get_figures().empty() && skin.get_chunk_m() > 0.0f) {
        const VivariumFigureView& led = env.resources.get_figures().front();
        std::printf("start_world_hold: led figure at x %.3f z %.3f m, chunk edge %.3f m, centre chunk %d,%d\n", led.x,
                    led.z, static_cast<double>(skin.get_chunk_m()),
                    static_cast<int32_t>(std::floor(led.x / skin.get_chunk_m())),
                    static_cast<int32_t>(std::floor(led.z / skin.get_chunk_m())));
    }
    return trace;
}

/** The names host_lapse_end reads, every one required of the criterion. */
inline const std::vector<std::string>& lapse_params() {
    static const std::vector<std::string> names = {"step_s", "jump_lapses", "after_lapses", "wall_s"};
    return names;
}

/**
 * How each long frame over the start world ends, one sample per frame: the jump of jump_lapses times step_s to the
 * place T.3 aborted, then after_lapses frames of step_s. 0 when the frame ended OK and the host laid it before the
 * wall time of the run passed wall_s, 1 otherwise; one sample more is 1 when the run took longer than wall_s. The
 * frame goes to the host as the criterion names it, so one it refuses is an abort the measure sees. No frame is
 * paced to wall time. An empty trace when the host does not boot.
 */
inline world_acc::Trace host_lapse_end(const std::vector<world_acc::Param>& params) {
    world_acc::Trace trace;
    for (const std::string& name : lapse_params()) {
        if (std::isnan(world_acc::param_of(params, name))) {
            return trace;
        }
    }
    const double step_s = static_cast<double>(world_acc::param_of(params, "step_s"));
    const double jump_lapses = static_cast<double>(world_acc::param_of(params, "jump_lapses"));
    const auto after_lapses = static_cast<uint32_t>(world_acc::param_of(params, "after_lapses"));
    const double wall_s = static_cast<double>(world_acc::param_of(params, "wall_s"));
    if (step_s == 0.0 || !(jump_lapses >= 1.0) || !(wall_s > 0.0)) {
        return trace;
    }
    AdapterEnvironment& env = environment(window_boot);
    if (env.booted != ase::kernel::HostStatusOk) {
        return trace;
    }
    trace.dt = std::fabs(step_s);
    const auto started = std::chrono::steady_clock::now();
    const auto deadline = started + std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                                        std::chrono::duration<double>(wall_s));
    // One frame to the host, followed until the host thread laid it or the run passed wall_s; never paced.
    // A frame that does not end OK names its status, the failing step, its wall time and the seconds still pending
    // in the run output (register B3637): the host notes the step only in its own log file, which the next run of
    // the program removes at boot, so a red run of AC-AVT-ADP-GODOT-0014 kept no cause.
    auto hand = [&](double span_s) {
        const auto handed = std::chrono::steady_clock::now();
        ase::kernel::HostStatus status = env.resources.advance(span_s);
        while (status == ase::kernel::HostStatusOk && env.resources.pending_seconds() > 0.0 &&
               std::chrono::steady_clock::now() < deadline) {
            status = env.resources.advance(0.0);
            std::this_thread::yield();
        }
        const bool ended_ok = status == ase::kernel::HostStatusOk && env.resources.pending_seconds() <= 0.0;
        if (!ended_ok) {
            const char* step = env.resources.failure_step();
            std::printf("host_lapse_end: frame of %.0f s ended %s at step %s after %.2f s wall, %.0f s pending\n",
                        span_s, ase::adp::godot::GodotHostResourceManager::status_name(status),
                        step != nullptr ? step : "none",
                        std::chrono::duration<double>(std::chrono::steady_clock::now() - handed).count(),
                        env.resources.pending_seconds());
        }
        world_acc::record(trace, "abort", ended_ok ? 0.0f : 1.0f);
    };
    hand(jump_lapses * step_s);
    for (uint32_t i = 0u; i < after_lapses; ++i) {
        if (world_acc::stopped(trace)) {
            break;
        }
        hand(step_s);
    }
    world_acc::record(trace, "abort", std::chrono::steady_clock::now() <= deadline ? 0.0f : 1.0f);
    return trace;
}

// Seconds of wall time the world may load before the birch run gives it up, the hold of the start screen in
// AC-AVT-ADP-GODOT-0013 (params.seconds).
inline constexpr double BIRCH_LOAD_S = 30.0;

/**
 * The start world ends its loading before birch_stage_windows (test_godot_acceptance_birch.hpp) acts, one frame per
 * frame_s of wall time as the window draws it: the start screen hides the world until every unit is ready, so nobody
 * acts under it, and neither does the scenario. The bound of the loading judges nothing: false, with the cause in the
 * output, when the host refuses a frame or the loading never ends, and the output names the units it waited for.
 */
inline bool birch_world_loaded(GodotHostResourceManager& host, double frame_s) {
    const auto frame = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
        std::chrono::duration<double>(frame_s));
    const auto frames = static_cast<uint32_t>(BIRCH_LOAD_S / frame_s);
    auto due = std::chrono::steady_clock::now();
    for (uint32_t i = 0u; i < frames && !host.units_ready(); ++i) {
        due += frame;
        const ase::kernel::HostStatus status = host.advance(frame_s);
        if (status != ase::kernel::HostStatusOk) {
            std::printf("birch loading refused frame=%u status=%u\n", i, static_cast<uint32_t>(status));
            return false;
        }
        std::this_thread::sleep_until(due);
    }
    if (!host.units_ready()) {
        std::printf("birch loading never ended in %.1f s\n", BIRCH_LOAD_S);
        // the units the start screen still waits for, by name, phase and the ready phase they did not reach
        for (const VivariumBundleUnit& named : host.get_bundle().units) {
            const uint32_t id = ase::kernel::KernelEmbeddedHost::name_id(named.unit.c_str());
            for (const VivariumUnitView& unit : host.get_units()) {
                if (unit.object_id == id && !unit_ready(unit)) {
                    std::printf("birch unit not ready unit=%s phase=%u ready=%u ms=%.1f\n", named.unit.c_str(),
                                unit.phase, unit.phases.ready, unit.ms);
                }
            }
        }
        return false;
    }
    return true;
}

}  // namespace ase::adp::godot::test
