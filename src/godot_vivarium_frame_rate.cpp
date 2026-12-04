/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW FRAME RATE
 *
 * @file        godot_vivarium_frame_rate.cpp
 * @brief       VivariumView - the frames per second of every frame, their place on the surface and the line of an edge
 * @description Operator order 2026-11-24: a run names a rate under the floor. process() hands every frame's real
 *              distance here, before the host advances, so the number counts the frames the player saw, the start
 *              screen's among them. The place is the top band of the placed layout, as the HUD's band zone: below a
 *              camera cut-out, on every surface.
 *
 *              THE NUMBER STANDS WITH AND WITHOUT THE DEBUG VIEW (operator order 2026-11-30, newer than row 1c of
 *              PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 of Jan 27.11. 17:52 that made it a developer text): it is laid
 *              whenever the placed layout has a scale and the HUD a band zone, in its colours red, yellow or green,
 *              whether VivariumHud::debug_on holds or not. Without a placed layout the label gets no scale and hides,
 *              while the count goes on frame by frame, so the edge line below still comes.
 *
 *              ONE LINE PER EDGE: `frame_rate fps=<n> floor=<n> under=<0|1>` with the first reading and with every
 *              change of the verdict, never per frame. The acceptance run reads the spans under the floor from them;
 *              which module took the time is the measure's answer (godot_vivarium_measure.cpp). The line ends with
 *              `shown=<0|1>`, whether the label stands in the picture, so T01 of EXT_2 judges 1c present without debug.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-24
 * @modified    2026-12-04
 * @version     00.00.07.00011 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>

#include <godot_cpp/classes/performance.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector2.hpp>

namespace ase::adp::godot {

void VivariumView::follow_frame_rate(double elapsed_s) {
    ::godot::Rect2 head;
    float scale = 0.0f;
    ::godot::Vector2 origin;
    // Every player sees the number (operator 2026-11-30): a placed layout and the band zone give the scale, debug or not;
    // without them no scale, and UiFrameRate::frame hides the label and counts.
    if (placement_.scale > 0.0f && hud_state_.hud_.theme().zone("band", head)) {
        scale = static_cast<float>(static_cast<double>(placement_.scale) * hud_state_.hud_unit_);
        origin = ::godot::Vector2(placement_.offset_x, band_offset(layout_.bands, placement_, head.position.y));
    }
    ::godot::RenderingServer* render = ::godot::RenderingServer::get_singleton();
    const ::godot::RID viewport = node_->get_viewport()->get_viewport_rid();
    // THE VIEWPORT MEASURES ITS RENDER TIME ONLY ONCE ASKED, AND ONLY FOR THE FRAMES AFTER THE ASKING. Asked in the
    // call that prints the first edge, it was read in that same call and stood at 0.0 in every line of 2026-11-25
    // (fps 3, 7, 9, 10). Asked over the frames of the first window instead, the first edge reads a rendered frame.
    if (!hud_state_.frame_rate_.rate().known()) {
        render->viewport_set_measure_render_time(viewport, true);
    }
    if (!hud_state_.frame_rate_.frame(*node_, elapsed_s, origin, scale)) {
        return;
    }
    const HudFrameRate& rate = hud_state_.frame_rate_.rate();
    // THE EDGE NAMES WHERE THE FRAME WENT (operator order 2026-11-25): Godot's own clocks for the process step (the
    // host and the view, HUD drawing included), the physics step and the viewport's render on CPU and GPU, so a run
    // under the floor says which share to cut without a measuring mode of its own.
    const ::godot::Performance* perf = ::godot::Performance::get_singleton();
    note("frame_rate fps=" + ::godot::String::num_int64(rate.shown()) +
         " floor=" + ::godot::String::num_int64(rate.floor_rate()) + " under=" + (rate.under() ? "1" : "0") +
         " process_s=" + ::godot::String::num(perf->get_monitor(::godot::Performance::TIME_PROCESS), 4) +
         " physics_s=" + ::godot::String::num(perf->get_monitor(::godot::Performance::TIME_PHYSICS_PROCESS), 4) +
         " render_cpu_ms=" + ::godot::String::num(render->viewport_get_measured_render_time_cpu(viewport), 2) +
         " render_gpu_ms=" + ::godot::String::num(render->viewport_get_measured_render_time_gpu(viewport), 2) +
         // UiFrameRate::frame shows the label for a known rate and a positive scale, and an edge reads a known rate:
         // the scale given above is the label's visibility in this frame (T01, row 1c present without debug_on).
         " shown=" + (scale > 0.0f ? "1" : "0"));
}

void VivariumView::follow_long_frame(uint64_t interval_usec, uint64_t cpu_usec, uint64_t process_usec,
                                     uint64_t draw_usec, uint64_t draw_cpu_usec) {
    // THE EDGE SAYS THAT A SECOND FELL UNDER THE FLOOR, NOT WHICH SHARE OF ITS LONGEST FRAME FILLED IT (Phase 12 PERF,
    // run 1130e: fps 24 with process_s 0.0632, the profile of the main thread as full as in a second at 83 fps). One
    // frame of the floor is the budget; the longest interval over it in each second keeps the shares the ground watch
    // takes of every frame, and the second ends with one line when any interval went over.
    const uint64_t host_usec = ground_watch_.last_host_usec;
    const uint64_t follow_usec = ground_watch_.last_follow_usec;
    const uint64_t scene_usec = ground_watch_.last_scene_usec;
    const uint64_t hud_usec = ground_watch_.last_hud_usec;
    ground_watch_.last_host_usec = 0;
    ground_watch_.last_follow_usec = 0;
    ground_watch_.last_scene_usec = 0;
    ground_watch_.last_hud_usec = 0;
    const int32_t floor = hud_state_.frame_rate_.rate().floor_rate();
    if (floor <= 0) {
        return;
    }
    const uint64_t budget_usec = static_cast<uint64_t>(GODOT_USEC_PER_SECOND / static_cast<double>(floor));
    VivariumLongFrameWatch& watch = long_frame_;
    // THE MAIN THREAD'S WAIT FOR THE HOST THREAD'S LOCK, taken every frame so each interval holds only its own (B1754):
    // note, submit_request and advance_handover take worker_->mutex, which the host thread holds while it hands a
    // tick over; a long frame copies it beside sink_usec
    resources_.take_lock_wait(watch.last_lock_usec, watch.last_lock_waits);
    watch.window_usec += interval_usec;
    ++watch.frames;
    if (interval_usec > budget_usec) {
        ++watch.over;
        if (interval_usec > watch.interval_usec) {
            ::godot::RenderingServer* render = ::godot::RenderingServer::get_singleton();
            const ::godot::RID viewport = node_->get_viewport()->get_viewport_rid();
            watch.interval_usec = interval_usec;
            watch.cpu_usec = cpu_usec;
            watch.process_usec = process_usec;
            watch.host_usec = host_usec;
            watch.follow_usec = follow_usec;
            watch.scene_usec = scene_usec;
            watch.hud_usec = hud_usec;
            watch.draw_usec = draw_usec;
            watch.draw_cpu_usec = draw_cpu_usec;
            watch.tick_usec = resources_.last_tick_usec();
            watch.render_cpu_usec = static_cast<uint64_t>(
                render->viewport_get_measured_render_time_cpu(viewport) * GODOT_USEC_PER_SECOND / GODOT_MS_PER_SECOND);
            watch.render_gpu_usec = static_cast<uint64_t>(
                render->viewport_get_measured_render_time_gpu(viewport) * GODOT_USEC_PER_SECOND / GODOT_MS_PER_SECOND);
            // THE REST OUTSIDE THE VIEW'S _process, SPLIT (B1754, VM100 v00.125.11.06261 run 20261204-063708: in the 8
            // longest frames rest_usec held a median of 128586 of an interval median of 138488, scene_usec 7564): the
            // HUD canvas drawing (draw_usec), the _process of every other node and the physics step as Godot's monitors
            // count them for the frame before, the frame setup and the render on the CPU, and what none of them names.
            // The monitors read the last finished frame, so the parts and the rest are of neighbouring frames and
            // rest_other_usec is a bound, never a measured step: a large value points outside every named part
            const ::godot::Performance* perf = ::godot::Performance::get_singleton();
            const auto monitor_usec = [perf](::godot::Performance::Monitor monitor) {
                const double seconds = perf->get_monitor(monitor);
                return seconds > 0.0 ? static_cast<uint64_t>(seconds * GODOT_USEC_PER_SECOND) : uint64_t{0};
            };
            const uint64_t rest = process_usec <= interval_usec ? interval_usec - process_usec : 0u;
            const uint64_t godot_process = monitor_usec(::godot::Performance::TIME_PROCESS);
            const uint64_t nodes = godot_process > process_usec ? godot_process - process_usec : 0u;
            const uint64_t physics = monitor_usec(::godot::Performance::TIME_PHYSICS_PROCESS);
            const auto setup = static_cast<uint64_t>(render->get_frame_setup_time_cpu() * GODOT_USEC_PER_SECOND /
                                                     GODOT_MS_PER_SECOND);
            const uint64_t named = draw_usec + nodes + physics + setup + watch.render_cpu_usec;
            watch.rest_parts = " rest_hud_draw_usec=" + std::to_string(draw_usec) +
                               " rest_nodes_usec=" + std::to_string(nodes) +
                               " rest_physics_usec=" + std::to_string(physics) +
                               " rest_setup_usec=" + std::to_string(setup) +
                               " rest_render_cpu_usec=" + std::to_string(watch.render_cpu_usec) +
                               " rest_other_usec=" + std::to_string(rest > named ? rest - named : 0u);
            // THE COMMANDS OF THE LAST RENDERED FRAME (B1754, B2005, B2017): Godot's own count of draw calls and
            // primitives, so a run shows whether laying many strokes as one triangle array lowered the commands. Which
            // passes Godot counts in them the run tells: a 0 in a frame that drew HUD strokes says the canvas is not
            // among them.
            const auto monitor_count = [perf](::godot::Performance::Monitor monitor) {
                const double count = perf->get_monitor(monitor);
                return count > 0.0 ? static_cast<uint64_t>(count) : uint64_t{0};
            };
            watch.rest_parts +=
                " render_draw_calls=" +
                std::to_string(monitor_count(::godot::Performance::RENDER_TOTAL_DRAW_CALLS_IN_FRAME)) +
                " render_primitives=" +
                std::to_string(monitor_count(::godot::Performance::RENDER_TOTAL_PRIMITIVES_IN_FRAME));
            // run 1130t: hud_draw_cpu_usec grew from 19530 to 108560 in the player camera; the steps of the draw name
            // the one that grew (HudDrawShare of the last VivariumHud::draw, the frame this interval closed)
            // what the host sink's writes cost since the _process before: the time at the stdout lock and the lines
            watch.sink_usec = watch.last_sink_usec;
            watch.sink_lines = watch.last_sink_lines;
            // the main thread's wait for the host thread's lock in the frame this interval closed (B1754)
            watch.lock_usec = watch.last_lock_usec;
            watch.lock_waits = watch.last_lock_waits;
            // the parts of draw_hud in the frame this interval closed (godot_vivarium_hud_draw.cpp)
            watch.hud_parts = " hud_place_cpu_usec=" + std::to_string(watch.last_hud_place_usec) +
                              " hud_fill_cpu_usec=" + std::to_string(watch.last_hud_fill_usec) +
                              " hud_resolve_cpu_usec=" + std::to_string(watch.last_hud_resolve_usec) +
                              " hud_compose_cpu_usec=" + std::to_string(watch.last_hud_compose_usec) +
                              " hud_compose_hud_cpu_usec=" + std::to_string(watch.last_hud_compose_hud_usec) +
                              " hud_compose_figure_cpu_usec=" + std::to_string(watch.last_hud_compose_figure_usec) +
                              " hud_compose_mode_cpu_usec=" + std::to_string(watch.last_hud_compose_mode_usec) +
                              " hud_compose_notice_cpu_usec=" + std::to_string(watch.last_hud_compose_notice_usec) +
                              " skill_event_rows=" + std::to_string(watch.last_skill_event_rows) +
                              " skill_rows=" + std::to_string(watch.last_skill_rows) +
                              " hud_clouds_cpu_usec=" + std::to_string(watch.last_hud_clouds_usec) +
                              " hud_places_cpu_usec=" + std::to_string(watch.last_hud_places_usec);
            watch.draw_steps.clear();
            for (const HudDrawShare& share : hud_state_.hud_.shares()) {
                watch.draw_steps += " draw_" + share.step + "_cpu_usec=" + std::to_string(share.cpu_usec);
            }
        }
    }
    if (static_cast<double>(watch.window_usec) < GODOT_USEC_PER_SECOND) {
        return;
    }
    if (watch.over > 0u) {
        // the rest is the interval after the previous _process: Godot's canvas drawing, physics, render and input
        const uint64_t rest_usec = watch.process_usec <= watch.interval_usec ? watch.interval_usec - watch.process_usec : 0u;
        note("long_frame over=" + ::godot::String::num_uint64(watch.over) +
             " frames=" + ::godot::String::num_uint64(watch.frames) +
             " budget_usec=" + ::godot::String::num_uint64(budget_usec) +
             " interval_usec=" + ::godot::String::num_uint64(watch.interval_usec) +
             " cpu_usec=" + ::godot::String::num_uint64(watch.cpu_usec) +
             " view_process_usec=" + ::godot::String::num_uint64(watch.process_usec) +
             " host_usec=" + ::godot::String::num_uint64(watch.host_usec) +
             " follow_usec=" + ::godot::String::num_uint64(watch.follow_usec) +
             " scene_usec=" + ::godot::String::num_uint64(watch.scene_usec) +
             " hud_usec=" + ::godot::String::num_uint64(watch.hud_usec) +
             " rest_usec=" + ::godot::String::num_uint64(rest_usec) +
             " hud_draw_usec=" + ::godot::String::num_uint64(watch.draw_usec) +
             " hud_draw_cpu_usec=" + ::godot::String::num_uint64(watch.draw_cpu_usec) +
             " tick_usec=" + ::godot::String::num_uint64(watch.tick_usec) +
             " render_cpu_usec=" + ::godot::String::num_uint64(watch.render_cpu_usec) +
             " render_gpu_usec=" + ::godot::String::num_uint64(watch.render_gpu_usec) +
             " sink_usec=" + ::godot::String::num_uint64(watch.sink_usec) +
             " sink_lines=" + ::godot::String::num_uint64(watch.sink_lines) +
             " lock_usec=" + ::godot::String::num_uint64(watch.lock_usec) +
             " lock_waits=" + ::godot::String::num_uint64(watch.lock_waits) +
             ::godot::String::utf8(watch.rest_parts.c_str()) + ::godot::String::utf8(watch.hud_parts.c_str()) + ::godot::String::utf8(watch.draw_steps.c_str()));
    }
    watch = VivariumLongFrameWatch();
}

}  // namespace ase::adp::godot
