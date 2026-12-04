#pragma once

/**
 * ASE GODOT ADAPTER - VIVARIUM WATCH RECORDS
 *
 * @file        godot_vivarium_watch.hpp
 * @brief       The records the Vivarium view keeps while it measures itself: the measurement run and the ground watch
 * @description Two records of the view's own time, read and written by godot_vivarium_measure.cpp (the measurement
 *              run of acceptance A10), godot_vivarium_flatten.cpp (the ground watch after a ground act),
 *              godot_vivarium_node.cpp (the phase times of every _process) and godot_vivarium_draw.cpp (the canvas
 *              time of the HUD). They stand apart from godot_vivarium_node.hpp because only those measuring units
 *              change them: a new share of the frame recompiles the view's class through this header, never the
 *              records of the configuration, the layout or the debug mode.
 *
 *              NOTHING HERE STEERS THE VIEW: a field of these records is read back only into a log line. A frame
 *              that measures itself draws and advances exactly as one that does not.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-13
 * @modified    2026-12-04
 * @version     00.00.25.00028 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_cycle_measure.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/**
 * One measurement run (acceptance A10): real time counts down the warm-up, then the recording,
 * and every frame in the recording stores its host time (advance + snapshots) and its whole
 * _process interval. The block is written ONCE, when the recording is complete - nothing is
 * logged per frame while it runs.
 */
struct VivariumMeasurement {
    bool                  active = false;       // requested at launch and not yet reported
    bool                  recording = false;    // warm-up over, samples are stored
    double                warmup_left = 0.0;    // seconds of warm-up still to run
    double                record_left = 0.0;    // seconds of recording still to run
    uint64_t              last_usec = 0;        // Time::get_ticks_usec of the previous frame, 0 = none
    std::vector<uint32_t> host_usec;            // per recorded frame: advance() on the main thread - the handover when the host ticks on its own thread
    std::vector<uint32_t> tick_usec;            // per host tick finished in the recording: advance + snapshots, on the thread that ran it (P0749)
    uint64_t              tick_seen = 0;        // GodotHostResourceManager::tick_serial at the last recorded frame
    std::vector<uint32_t> frame_usec;           // per recorded frame: the interval since the previous frame
    std::vector<uint32_t> render_cpu_usec;      // per recorded frame: the viewport's measured render time on the CPU
    std::vector<uint32_t> render_gpu_usec;      // per recorded frame: the viewport's measured render time on the GPU
    uint64_t              pss_start_kib = 0;    // PSS when the recording began
    bool                  pss_start_read = false;
    uint32_t              returned = 0;        // returns from the background that fell into the recording
    uint32_t              boots_at_start = 0;   // host boots counted when the recording began
    CycleMeasure          cycles;               // the line of one game day (03.6), cursors since the recording began
    bool                  cycles_ready = false; // units, schedules and organ ports named, cursors set
    uint64_t              cycle_dawns = 0;      // GameDawn runs the host had counted when the current cycle began
    bool                  cycle_counted = false; // cycle_dawns was read from the running host
    CycleMeasure          warmup_census;        // the census of every storage, taken at the first measured frame (B1335)
    bool                  warmup_census_laid = false;  // the wait for a running host was noted once
    bool                  warmup_census_ready = false; // units named and the census handed to the host
};

/**
 * The frames after one ground act (P0690): the act starts the watch, every _process interval of the next
 * GODOT_GROUND_WATCH_FRAMES frames is held against the longest so far, and the watch writes ONE line when its
 * frames are counted or the next act begins. Runs in every mode, apart from the measurement run. Between acts it
 * keeps the longest interval of the last GODOT_GROUND_WATCH_FRAMES frames, so the line holds the frames after an
 * act against the frames before it, and it keeps the longest host advance among the watched frames, so the line
 * says whether the host's tick or the drawing filled the interval. Its own cycle line (03.6, godot_cycle_measure.hpp),
 * begun at the act and written with the watch's line, names the compute time of every unit and schedule over the
 * watched frames, so the line also says WHICH unit filled the host's share. The HUD's canvas time of every frame
 * is kept apart from the rest after the _process, so the line says whether the canvas or Godot's own steps
 * (physics, render, input) filled that rest.
 */
struct VivariumGroundWatch {
    std::string op;                   // the act watched: lower, raise or flatten; empty = no watch runs
    uint32_t    frames_left = 0;      // intervals still to watch
    uint32_t    frames = 0;           // intervals watched so far
    uint64_t    act_usec = 0;         // the act's own time in the host (the port call)
    uint64_t    max_usec = 0;         // the longest interval watched so far
    uint64_t    host_max_usec = 0;    // the longest host advance among the watched frames
    uint64_t    before_usec = 0;      // the longest interval of the frames before the act
    uint64_t    span_max_usec = 0;    // between acts: the longest interval of the span running now
    uint64_t    span_prev_usec = 0;   // between acts: the longest interval of the span before it
    uint32_t    span_frames = 0;      // between acts: intervals counted in the span running now
    uint64_t    last_usec = 0;        // Time::get_ticks_usec at the start of the previous frame, 0 = none
    CycleMeasure units;               // the compute time per unit and schedule since the act, cursors set at the act
    bool        units_ready = false;  // units, schedules and organ ports named, cursors set at the act
    uint64_t    units_begin_usec = 0; // the time the act's frame spent setting those cursors
    uint64_t    follow_max_usec = 0;  // the longest share of the follow_* steps before the scene among the watched frames
    uint64_t    scene_max_usec = 0;   // the longest follow_scene among the watched frames
    uint64_t    hud_max_usec = 0;     // the longest tick_hud among the watched frames
    uint64_t    process_max_usec = 0; // the longest whole _process among the watched frames
    uint64_t    rest_max_usec = 0;    // the longest interval share after the previous _process: drawing and rendering
    uint64_t    last_process_usec = 0; // the whole _process of the previous frame, 0 = none
    uint64_t    draw_max_usec = 0;    // the longest HUD canvas drawing among the watched frames
    uint64_t    last_draw_usec = 0;   // the HUD canvas drawing since the previous frame's start, 0 = none drawn
    uint64_t    last_cpu_usec = 0;    // the main thread's CPU time at the start of the previous frame, 0 = none
    uint64_t    cpu_at_max_usec = 0;  // the main thread's CPU time inside the longest watched interval
    uint64_t    draw_cpu_max_usec = 0; // the most CPU time one HUD canvas drawing took among the watched frames
    uint64_t    last_draw_cpu_usec = 0; // the CPU time of the HUD canvas drawing since the previous frame's start
    uint64_t    last_host_usec = 0;   // the host advance of the previous frame, in every frame, 0 = none
    uint64_t    last_follow_usec = 0; // the follow_* steps before the scene of the previous frame, 0 = none
    uint64_t    last_scene_usec = 0;  // follow_scene up to the HUD of the previous frame, 0 = none
    uint64_t    last_hud_usec = 0;    // tick_hud of the previous frame, 0 = none
};

/**
 * The longest frame over the floor's budget in each second (Phase 12 PERF, a walk across chunk borders): every
 * interval is summed into the second running now, an interval longer than one frame of the frame rate's floor
 * counts as over, and the longest of them keeps its shares - the main thread's CPU time, the previous _process with
 * its host advance, follow steps, scene and HUD, the rest after it, the HUD canvas drawing, the host's last tick on
 * its own thread and the viewport's render time. A second with at least one frame over writes ONE line, so a dip of
 * the frame_rate line names which share filled its longest frame without a profiler; a second without one writes
 * nothing.
 */
struct VivariumLongFrameWatch {
    uint64_t window_usec = 0;     // the intervals summed in the second running now
    uint32_t frames = 0;          // intervals counted in it
    uint32_t over = 0;            // intervals in it longer than the floor's budget
    uint64_t interval_usec = 0;   // the longest interval over the budget in it, 0 = none
    uint64_t cpu_usec = 0;        // the main thread's CPU time inside that interval
    uint64_t process_usec = 0;    // the whole _process of the frame before it
    uint64_t host_usec = 0;       // that _process's host advance - the handover when the host ticks on its own thread
    uint64_t follow_usec = 0;     // that _process's follow steps before the scene
    uint64_t scene_usec = 0;      // that _process's scene, figure, camp and ground skin
    uint64_t hud_usec = 0;        // that _process's tick_hud
    uint64_t draw_usec = 0;       // the HUD canvas drawing inside that interval
    uint64_t draw_cpu_usec = 0;   // its CPU time
    uint64_t tick_usec = 0;       // the host's last finished tick when that interval ended
    uint64_t render_cpu_usec = 0; // the viewport's measured render time on the CPU when that interval ended
    uint64_t render_gpu_usec = 0; // the viewport's measured render time on the GPU when that interval ended
    std::string draw_steps;       // the CPU time of each step of that frame's HUD draw (HudDrawShare), " draw_<step>_cpu_usec=<n>"
    uint64_t sink_usec = 0;       // the host sink's time at and under the stdout lock, read at the start of the _process that closed that interval (P0762)
    uint32_t sink_lines = 0;      // the host lines the sink wrote then
    uint64_t last_sink_usec = 0;  // the sink's time read at the start of the _process running now, set before the interval it closes is judged
    uint32_t last_sink_lines = 0; // the host lines of that read
    uint64_t lock_usec = 0;       // the main thread's wait for the host thread's lock (worker_->mutex), read at the start of the _process that closed that interval (B1754)
    uint32_t lock_waits = 0;      // how often the main thread asked for that lock then
    uint64_t last_lock_usec = 0;  // the wait read at the start of the _process running now, set before the interval it closes is judged
    uint32_t last_lock_waits = 0; // the asks of that read
    // that interval's time outside the view's _process by part (B1754): " rest_<part>_usec=<n>" for the HUD canvas
    // drawing, the other nodes' _process, physics, frame setup, render on the CPU and what none of them names
    std::string rest_parts;
    // run 1130zb and 1130ze: hud_draw_cpu_usec 38967 to 291490 in the longest frames while the steps of VivariumHud::draw
    // named a few ms; the parts of VivariumView::draw_hud around it name where the rest went
    std::string hud_parts;              // that frame's draw_hud by part, " hud_<part>_cpu_usec=<n>" for place, fill, resolve, compose, clouds, places
    uint64_t last_hud_place_usec = 0;   // place_hud of the last draw_hud, CPU
    uint64_t last_hud_fill_usec = 0;    // fill_hud, CPU
    uint64_t last_hud_resolve_usec = 0; // VivariumHud::resolve, CPU
    uint64_t last_hud_compose_usec = 0; // VivariumHud::draw and the figure's controls, CPU
    // the four parts of compose (register B1754, VM100 gdunit_20261203-145521: hud_compose_cpu_usec 79341 while the
    // steps of VivariumHud::draw named about 4 ms together): the HUD's own draw, the figure's controls, cam.mode and
    // the learning notices with the skill event rows they are fed from
    uint64_t last_hud_compose_hud_usec = 0;    // VivariumHud::draw, CPU
    uint64_t last_hud_compose_figure_usec = 0; // draw_figure_hud, CPU
    uint64_t last_hud_compose_mode_usec = 0;   // draw_cam_mode, CPU
    uint64_t last_hud_compose_notice_usec = 0; // the skill event rows fed to RsmNoticeLane and its draw, CPU
    std::size_t last_skill_event_rows = 0;     // rows of avatar.skill.evt.v1 that frame's notices were fed from
    std::size_t last_skill_rows = 0;           // skill records that frame's pairing walked per event row
    uint64_t last_hud_clouds_usec = 0;  // the cloud banks laid into the sky, CPU
    uint64_t last_hud_places_usec = 0;  // note_hud_places and the arc flank lines, CPU
};

/**
 * The survival states the HUD last logged (U0245): the rest card, the four signs of the rail SINAIS, the air mark,
 * the food of the bag and whether its spoil stands above 0, as the line `hud survival ...` that tick_hud writes on
 * every edge of one of them (godot_vivarium_hud.cpp). vivarium_acceptance.py waits on that line to lay the picture
 * of rows U02 and U05 to U08 in their state; the record only keeps the line from repeating every frame.
 */
struct VivariumSurvivalWatch {
    std::string line;  // the last `hud survival ...` line logged; empty = none yet
};

/**
 * The CPU time the calling thread has spent, in microseconds (CLOCK_THREAD_CPUTIME_ID). Held against the wall clock
 * of the same span it says how much of the span the thread computed and how much it waited for a core (P0690: on a
 * host whose load exceeds its cores a frame's interval grows while its work stays the same).
 */
uint64_t thread_cpu_usec();

}  // namespace ase::adp::godot
