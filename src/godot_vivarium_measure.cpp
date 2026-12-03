/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW MODES
 *
 * @file        godot_vivarium_measure.cpp
 * @brief       VivariumView - the two explicit modes: the self-test before the game host and the measurement of a run
 * @description TWO EXPLICIT MODES (PLAN_ASE_VIVARIUM_PHASE_02_ANDROID 02.3), off unless the launch names them:
 *              the self-test runs the table config/vivarium_selftest.toml on one test host of its own
 *              BEFORE the game host boots; the measurement records host and frame times after a warm-up
 *              and writes one block when the recording is complete, nothing per frame (acceptance A10).
 *              While it records, every new game day writes the line of the cycle that ended (03.6, the
 *              line the headless run writes too, godot_cycle_measure.hpp).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_016
 * @category    ecs/module
 * @usecase     usecase:101256 - run the vivarium self-test
 * @actor       Vivarium Steward (VIVARIUSTE)
 * @created     2026-10-18
 * @modified    2026-12-03
 * @version     00.00.30.00034 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_patch_focus.hpp>
#include <ase/adp/godot/godot_plant_scene.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/math/math.hpp>
#include <ase/math/scalar.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/adp/godot/hud/log/types.hpp>
#include <ase/adp/godot/port/organ/class/types.hpp>

#include <ase/adp/godot/scene/types.hpp>

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/viewport.hpp>

#include <algorithm>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

/** Nearest-rank percentile of `samples` (taken by value: the order of the recording stays). */
uint32_t percentile(std::vector<uint32_t> samples, uint32_t percent) {
    if (samples.empty()) {
        return 0u;
    }
    const std::size_t rank =
        (static_cast<std::size_t>(percent) * samples.size() + GODOT_MEASURE_PERCENT - 1u) / GODOT_MEASURE_PERCENT;
    const std::size_t index = rank == 0u ? 0u : rank - 1u;
    std::nth_element(samples.begin(), samples.begin() + static_cast<std::ptrdiff_t>(index), samples.end());
    return samples[index];
}

/** "p50=.. p95=.. p99=.. max=.." of one recorded series, in microseconds. */
::godot::String series(const std::vector<uint32_t>& samples) {
    const uint32_t largest = samples.empty() ? 0u : *std::max_element(samples.begin(), samples.end());
    return "p50=" + ::godot::String::num_uint64(percentile(samples, GODOT_MEASURE_P50)) +
           " p95=" + ::godot::String::num_uint64(percentile(samples, GODOT_MEASURE_P95)) +
           " p99=" + ::godot::String::num_uint64(percentile(samples, GODOT_MEASURE_P99)) +
           " max=" + ::godot::String::num_uint64(largest);
}

/** A microsecond count as a sample: a frame longer than 71 minutes is a stall, held at the top. */
uint32_t sample_of(uint64_t usec) {
    return usec > UINT32_MAX ? UINT32_MAX : static_cast<uint32_t>(usec);
}

/** A render time Godot reports in milliseconds as a microsecond sample; a negative or no number counts as 0. */
uint32_t sample_of_ms(double ms) {
    const double usec = ms * (GODOT_USEC_PER_SECOND / GODOT_MS_PER_SECOND);
    return usec > 0.0 ? sample_of(static_cast<uint64_t>(usec)) : 0u;
}

}  // namespace

void VivariumView::run_self_test() {
    // The table is a staged file like the start configuration; a missing one is reported by the
    // manager as a self-test that could not run - never as one without errors.
    const ::godot::String table = ::godot::FileAccess::get_file_as_string(modes_.selftest_table);
    selftest_report_.clear();
    const VivariumSelfTestResult result = resources_.self_test(start_, utf8_of(table), selftest_report_);
    selftest_ran_ = true;
    selftest_errors_ = result.errors;
}

void VivariumView::measure_frame(uint64_t frame_start_usec, uint64_t host_usec) {
    VivariumMeasurement& measurement = measurement_;
    const uint64_t previous = measurement.last_usec;
    measurement.last_usec = frame_start_usec;
    // The first frame after a start has no interval of its own.
    if (previous == 0u || frame_start_usec <= previous) {
        return;
    }
    const uint64_t interval = frame_start_usec - previous;
    const double seconds = static_cast<double>(interval) / GODOT_USEC_PER_SECOND;
    // THE WALK OF V9 (PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN: observer in the middle, then a walk at 1.4 m/s): while the run
    // warms up the observer stands in the middle of the stand, while it records it has walked measure_walk_m_s times the
    // recorded seconds along measure_walk_heading_deg. The observer is the view camera of ase-camera, from whose place
    // ase-observation measures S0; its eye is filed every frame (flora.view.v1) and the drawn camera aims along it.
    ase::kernel::HostStatus walked = ase::kernel::HostStatusOk;
    if (modes_.measure_stand_count > 0u) {
        const double walked_m =
            measurement.recording ? modes_.measure_walk_m_s * (modes_.measure_record_seconds - measurement.record_left)
                                  : 0.0;
        const float heading = static_cast<float>(modes_.measure_walk_heading_deg) * ase::math::DEG_TO_RAD;
        const PlantOrigin walker{
            static_cast<float>(modes_.measure_stand.x + walked_m * static_cast<double>(ase::math::sin(heading))), 0.0f,
            static_cast<float>(modes_.measure_stand.z + walked_m * static_cast<double>(ase::math::cos(heading)))};
        PlantSceneCamera camera = patch_focus_zoomed(scene_state_.scene_camera_, scene_state_.zoom_);
        camera.heading_deg = static_cast<float>(modes_.measure_walk_heading_deg);
        aim_plant_camera(scene_state_.scene_, camera, walker);
        const PatchFocusAim aim = patch_focus_aim(camera, walker);
        walked = resources_.view(aim.eye_x, aim.eye_y, aim.eye_z, aim.target_x, aim.target_y, aim.target_z);
    }
    if (!measurement.recording) {
        // THE CENSUS OF THE WARM-UP (B1335): the census of the recording is taken only when the warm-up ends and
        // written only at its end, so a run that filled the entity space while warming up and aborted shortly after
        // (VM100 run 1201b, 62 s) named no storage. The first measured frame of a running host takes a census of its
        // own (a host still behind the start screen is asked again next frame), and the end of the warm-up writes what
        // grew since then, before the recording begins.
        if (!measurement.warmup_census_ready) {
            lay_cycles(measurement.warmup_census);
            measurement.warmup_census_ready =
                cycle_measure_valid(measurement.warmup_census) && resources_.measure_begin(measurement.warmup_census);
            if (!measurement.warmup_census_ready && !measurement.warmup_census_laid) {
                measurement.warmup_census_laid = true;
                note("measure warmup census waits - host not running or units not readable");
            }
        }
        // EVERY STEP OF THE WARM-UP WRITES THE CENSUS TOO (B1335): run heph_window_census_1201a filled the entity space
        // and aborted in entity_at before its warm-up ended, so the census at the end of the warm-up never came. The
        // step is read from the seconds left on both sides of this frame, so the line comes once per step. The seconds
        // stay double up to the Godot edge and are floored there by ::godot::Math, never cut to float by ase::math.
        const double steps_before = ::godot::Math::floor(measurement.warmup_left / GODOT_MEASURE_WARMUP_CENSUS_S);
        measurement.warmup_left -= seconds;
        if (measurement.warmup_left > 0.0) {
            if (measurement.warmup_census_ready &&
                ::godot::Math::floor(measurement.warmup_left / GODOT_MEASURE_WARMUP_CENSUS_S) != steps_before) {
                std::string pools_line;
                if (!resources_.measure_pools_note(measurement.warmup_census, "measure warmup ", pools_line)) {
                    note("measure warmup " + text_of(pools_line));
                }
            }
            return;
        }
        if (measurement.warmup_census_ready) {
            std::string pools_line;
            if (!resources_.measure_pools_note(measurement.warmup_census, "measure warmup ", pools_line)) {
                note("measure warmup " + text_of(pools_line));
            }
        }
        measurement.recording = true;
        const auto reserved = static_cast<std::size_t>(modes_.measure_record_seconds * GODOT_MEASURE_FRAMES_RESERVED);
        measurement.host_usec.reserve(reserved);
        measurement.frame_usec.reserve(reserved);
        measurement.render_cpu_usec.reserve(reserved);
        measurement.render_gpu_usec.reserve(reserved);
        // THE RENDER TIME IS PART OF THE RECORDING (B1079): the frame_rate line names it only on a change of its
        // verdict, so at a constant rate under the floor a run reported 0.0 once and nothing after. The viewport
        // measures only once asked; asked here, every recorded frame reads its own render time.
        ::godot::RenderingServer::get_singleton()->viewport_set_measure_render_time(
            node_->get_viewport()->get_viewport_rid(), true);
        measurement.pss_start_read = resources_.read_pss_kib(measurement.pss_start_kib);
        measurement.boots_at_start = host_boots_;
        note("measure begin warmup_s=" + ::godot::String::num(modes_.measure_warmup_seconds, GODOT_LOG_DECIMALS) +
             " record_s=" + ::godot::String::num(modes_.measure_record_seconds, GODOT_LOG_DECIMALS) + " " +
             measure(GODOT_NO_PLACE));
        if (modes_.measure_stand_count > 0u) {
            note("measure walk stems=" + ::godot::String::num_uint64(modes_.measure_stand_count) +
                 " from_x=" + ::godot::String::num(modes_.measure_stand.x, GODOT_LOG_DECIMALS) +
                 " from_z=" + ::godot::String::num(modes_.measure_stand.z, GODOT_LOG_DECIMALS) +
                 " heading_deg=" + ::godot::String::num(modes_.measure_walk_heading_deg, GODOT_LOG_DECIMALS) +
                 " m_s=" + ::godot::String::num(modes_.measure_walk_m_s, GODOT_LOG_DECIMALS) +
                 " view_status=" + ::godot::String::num_int64(walked));
        }
        begin_cycles();
        return;
    }
    measurement.host_usec.push_back(sample_of(host_usec));
    // THE HOST'S TICK AS A SERIES OF ITS OWN (P0749): on its own thread the tick no longer stands inside host_usec, which
    // is only the handover; every tick that finished since the last recorded frame adds its wall time here.
    if (resources_.tick_serial() != measurement.tick_seen) {
        measurement.tick_seen = resources_.tick_serial();
        measurement.tick_usec.push_back(sample_of(resources_.last_tick_usec()));
    }
    measurement.frame_usec.push_back(sample_of(interval));
    ::godot::RenderingServer* render = ::godot::RenderingServer::get_singleton();
    const ::godot::RID viewport = node_->get_viewport()->get_viewport_rid();
    measurement.render_cpu_usec.push_back(sample_of_ms(render->viewport_get_measured_render_time_cpu(viewport)));
    measurement.render_gpu_usec.push_back(sample_of_ms(render->viewport_get_measured_render_time_gpu(viewport)));
    measure_cycle();
    measurement.record_left -= seconds;
    if (measurement.record_left <= 0.0) {
        report_measurement();
    }
}

void VivariumView::lay_cycles(CycleMeasure& cycles) const {
    // THE LINE OF 03.6, the one the headless run writes too (godot_cycle_measure.hpp): every unit of
    // the bundle, every schedule ase-ecs names, every organ port of the start configuration.
    cycles = CycleMeasure{};
    for (const VivariumBundleUnit& unit : resources_.get_bundle().units) {
        cycles.units.push_back(unit.unit);
    }
    for (uint32_t i = 0u; i < ase::kernel::KernelEmbeddedHost::schedule_count(); ++i) {
        cycles.schedules.emplace_back(ase::kernel::KernelEmbeddedHost::schedule_name(i));
    }
    for (uint32_t c = 0u; c < GODOT_ORGAN_COUNT; ++c) {
        cycles.organ_words.emplace_back(GodotHostResourceManager::organ_word(c));
        cycles.organ_ports.push_back(start_.organ_ports[c]);
    }
    // THE TIERS OF V9: the individuals in S0, S1 and S2 per game day, counted on the marks the configuration names.
    cycles.tier_words = modes_.measure_tier_words;
    cycles.tier_storages = modes_.measure_tier_storages;
}

void VivariumView::begin_cycles() {
    CycleMeasure& cycles = measurement_.cycles;
    lay_cycles(cycles);
    measurement_.cycles_ready = cycle_measure_valid(cycles) && resources_.measure_begin(cycles);
    // THE DAY TURN IS COUNTED, NOT COMPARED: ase-calendar requests one GameDawn run per crossed
    // TUMBRAE from TIM_START_GAME on, and the host counts every run. The cycle begins at the count
    // read now; while the host is not yet running, the first readable count begins it.
    measurement_.cycle_counted =
        resources_.schedule_runs(GODOT_DAY_TURN_SCHEDULE, &measurement_.cycle_dawns) == ase::kernel::HostStatusOk;
    if (!measurement_.cycles_ready) {
        note("measure cycles off - units, schedules or organ ports not readable");
    }
}

void VivariumView::measure_cycle() {
    if (!measurement_.cycles_ready) {
        return;
    }
    uint64_t dawns = 0u;
    if (resources_.schedule_runs(GODOT_DAY_TURN_SCHEDULE, &dawns) != ase::kernel::HostStatusOk) {
        return;
    }
    if (!measurement_.cycle_counted) {
        // The host started after the recording began: this count is the first cycle's start.
        measurement_.cycle_dawns = dawns;
        measurement_.cycle_counted = true;
        return;
    }
    if (dawns == measurement_.cycle_dawns) {
        return;
    }
    // The host ran a day turn since the cycle began: the cycle ends here. A jump across many turns
    // ends one cycle, whose line carries every run of the span.
    measurement_.cycle_dawns = dawns;
    std::string line;
    if (!resources_.measure_cycle_note(measurement_.cycles, "measure ", line)) {
        note("measure " + text_of(line));
    }
}

void VivariumView::report_measurement() {
    VivariumMeasurement& measurement = measurement_;
    uint64_t pss_end_kib = 0u;
    const bool pss_end_read = resources_.read_pss_kib(pss_end_kib);
    uint64_t recorded_usec = 0u;
    for (const uint32_t interval : measurement.frame_usec) {
        recorded_usec += interval;
    }
    const double recorded_seconds = static_cast<double>(recorded_usec) / GODOT_USEC_PER_SECOND;
    const double fps = recorded_seconds > 0.0 ? static_cast<double>(measurement.frame_usec.size()) / recorded_seconds : 0.0;
    // THE RECORDING CLOSES THE CYCLE IT STANDS IN (B0944): measure_cycle writes a line only on a day turn, and a
    // recording shorter than a game day had none. The acceptance run sums the units' time of every cycle line between
    // measure begin and measure end and names the unit that took the frame when the rate falls under the floor.
    if (measurement.cycles_ready) {
        std::string line;
        if (!resources_.measure_cycle_note(measurement.cycles, "measure ", line)) {
            note("measure " + text_of(line));
        }
        // THE CENSUS OF THE REGISTRY (B1076): the storages that grew between measure begin and here name the kind of
        // entity that fills the entity space. The host's own thread reads the registry; this thread only asks.
        std::string pools_line;
        if (!resources_.measure_pools_note(measurement.cycles, "measure ", pools_line)) {
            note("measure " + text_of(pools_line));
        }
    }
    // ONE BLOCK, written when the recording is complete: nothing was logged per frame.
    note("measure host_usec frames=" + ::godot::String::num_uint64(measurement.host_usec.size()) + " " +
         series(measurement.host_usec));
    note("measure tick_usec ticks=" + ::godot::String::num_uint64(measurement.tick_usec.size()) + " " +
         series(measurement.tick_usec) + " threaded=" + ::godot::String::num_uint64(resources_.threaded() ? 1u : 0u));
    note("measure frame_usec frames=" + ::godot::String::num_uint64(measurement.frame_usec.size()) + " " +
         series(measurement.frame_usec) + " fps=" + ::godot::String::num(fps, GODOT_LOG_DECIMALS) +
         " recorded_s=" + ::godot::String::num(recorded_seconds, GODOT_LOG_DECIMALS));
    note("measure render_cpu_usec frames=" + ::godot::String::num_uint64(measurement.render_cpu_usec.size()) + " " +
         series(measurement.render_cpu_usec));
    note("measure render_gpu_usec frames=" + ::godot::String::num_uint64(measurement.render_gpu_usec.size()) + " " +
         series(measurement.render_gpu_usec));
    note("measure end pss_kib_start=" +
         (measurement.pss_start_read ? ::godot::String::num_uint64(measurement.pss_start_kib) : ::godot::String("unknown")) +
         " pss_kib_end=" + (pss_end_read ? ::godot::String::num_uint64(pss_end_kib) : ::godot::String("unknown")) +
         " restarts=" + ::godot::String::num_uint64(host_boots_ - measurement.boots_at_start) +
         " returns=" + ::godot::String::num_uint64(measurement.returned) + " " + measure(GODOT_NO_PLACE));
    measurement = VivariumMeasurement{};
}

}  // namespace ase::adp::godot
