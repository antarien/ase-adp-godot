#pragma once

/**
 * ASE GODOT ADAPTER - HUD ARC, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_arc_pure.hpp
 * @brief       The turn of a ring, the fade of its ends and the names of the codes, callable by the host test
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT package EXT.6. The adapter only turns: the angle of a disc is
 *              (share of the occurrence minus share of now) times the half span of its ring, the half span a measure of
 *              SHA (hud_arc_<ring>_half_deg). arc_disc_angle is that one product and nothing else; no hour, no day and
 *              no clock stands in it. arc_fade_opacity is UiArcFade's piecewise line over the stops hud_arc_fade_*
 *              (Godot knows no mask on the canvas); arc_ring_end and arc_end_opacity end each ring by itself, alike on
 *              both sides, where it would reach the frames per second's kept room or leave the picture (EXT_2 row 2a),
 *              and arc_rate_keep is that room, the one formula UiFrameRate and the arc both call. arc_kind_name and arc_ring_index map an occurrence's kind and ring
 *              to the name of its SHA tokens by comparing against the codes of flora.event_code.v1, never against a
 *              literal. The units that draw hold Godot types; this file holds none, so ase-adp-godot-arc-test runs
 *              without a Godot process.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-11-25
 * @modified    2026-12-03
 * @version     00.00.28.00030 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/arc/types.hpp>
#include <ase/adp/godot/godot_host_arc_view.hpp>
#include <ase/adp/godot/godot_host_clock_view.hpp>
#include <ase/adp/godot/godot_hud_arc_frame.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** The angles a word may not stand at: closer than its distance to one mark, from `first` to `last` (EXT_2 T02). */
struct ArcSpan {
    double first = 0.0;  // the lowest blocked angle, degrees from the needle
    double last = 0.0;   // the highest blocked angle, degrees from the needle
};

/** The stops of the fade across the frame's width: where each stands as a share of it and the opacity there. */
struct ArcFadeStops {
    double at[GODOT_ARC_FADE_STOPS] = {};     // hud_arc_fade_<n>: the place of the stop as a share of the frame's width
    double alpha[GODOT_ARC_FADE_STOPS] = {};  // hud_arc_fade_<n>_alpha: the opacity at that stop
};

/** A rectangle of the frame no ring may reach, mockup units: the frames per second grown by their clearance. */
struct ArcKeep {
    double left = 0.0;
    double top = 0.0;
    double right = 0.0;
    double bottom = 0.0;
};

/** Where a ring ends to each side of the centre, mixed from the keep and the frame (EXT_2 row 2a). */
struct ArcRingEnd {
    double half = 0.0;   // the reach from the centre's x, the same to the left and to the right
    bool kept = false;   // a kept element set the end, so the ring fades out before it; else it leaves the picture
};

/** Which port of the arc stands silent in a frame (the register N0448 logs each once on its edge). */
struct ArcGaps {
    bool arc = false;       // flora.arc.v1 carries no record
    bool almanac = false;   // flora.almanac.v1 carries no set of the arc's number
    bool codes = false;     // flora.event_code.v1 carries no complete set of codes
    bool unnamed = false;   // an occurrence or the next event names a kind or ring no code of the calendar names
};

/** The mockup's arc of SHA (hud_bridge_arc_*): what stands while a port carries no record. */
struct ArcMockup {
    double day_now = 0.0;     // hud_bridge_arc_day_now
    double lun_now = 0.0;     // hud_bridge_arc_lun_now
    double year_now = 0.0;    // hud_bridge_arc_year_now
    double next_in_h = 0.0;   // hud_bridge_arc_next_in_h
    double next_in_d = 0.0;   // hud_bridge_arc_next_in_d
    std::string next_kind;    // hud_bridge_arc_next_kind: a name of the register
};

/**
 * The frame of the arc from the three ports. The shares of now are those of flora.arc.v1; the occurrences those of the
 * held set of flora.almanac.v1, named by the codes of flora.event_code.v1. While the arc's number is not the held
 * set's, `paired` (the arc of the last frame whose number was the set's) stands instead, so anchor and occurrences
 * never come from two states. A silent port is answered in the gaps and the mockup's values stand for it.
 */
ArcGaps arc_bridge(const VivariumArcView& arc, const VivariumAlmanacView& almanac, const VivariumEventCodeView& codes,
                   const VivariumClockView& clock, const ArcMockup& mockup, VivariumArcView& paired, SkyArcFrame& out);

/** The angle, in degrees, a disc stands from the needle: (share of the occurrence minus share of now) times half_deg. */
double arc_disc_angle(double share, double now, double half_deg);

/** The angle `degrees` from the needle straight below a ring's centre, as UiRing::point takes it (from the top, clockwise). */
double arc_ring_angle(double degrees);

/**
 * The angle nearest `turned` a word may stand at: `turned` itself when no span holds it; else the nearer end of the
 * block that the span holding it forms with every span overlapping it, directly or through others, so the word never
 * slides off one mark onto its neighbour and back (run 20261130-144704, arc:4 and arc:6).
 */
double arc_word_clear(double turned, const std::vector<ArcSpan>& spans);

/** The opacity at `place` (a share of the frame's width): the line between the two stops it lies between, clamped outside. */
double arc_fade_opacity(const ArcFadeStops& stops, double place);

/**
 * The place of the frames per second (from rate_x to the frame's edge, centred on rate_y, twice `size` high) grown by
 * `clear` on every side; with `clear` 0 it is the number's own place (UiFrameRate::bind reads both from here).
 */
ArcKeep arc_rate_keep(double rate_x, double rate_y, double size, double clear, double frame_w);

/**
 * Where the lower arc of the ring about (cx, cy) with `radius` ends: walked outward from below the centre in `step`,
 * the first place it leaves the frame (above its top, beyond a side) or enters `keep` or the same room on the other
 * side of the centre; both sides end alike (EXT_2 row 2a, Jan 27.11. 17:52 and 18:10).
 */
ArcRingEnd arc_ring_end(double cx, double cy, double radius, double frame_w, const ArcKeep& keep, double step);

/**
 * The opacity of the end at `x`: 1 within the share `1 - fade` of the reach, falling linearly to 0 at the end when a
 * kept element set it; a ring that leaves the picture keeps 1 up to its edge (the highest ring is the reference).
 */
double arc_end_opacity(const ArcRingEnd& end, double cx, double fade, double x);

/** The name of the kind `code` (GODOT_ARC_KIND_*) by the codes of the calendar; nullptr when no code is it. */
const char* arc_kind_name(const VivariumEventCodeView& codes, double code);

/** The code of the kind `name` (GODOT_ARC_KIND_*) by the codes of the calendar; false when no kind has the name. */
bool arc_kind_code(const VivariumEventCodeView& codes, const char* name, double& code);

/** The slot of the ring `code` (GODOT_ARC_SLOT_*) by the codes of the calendar; false when no ring has it. */
bool arc_ring_index(const VivariumEventCodeView& codes, double code, uint32_t& index);

/** The steps of one ring from frame to frame inside a window of the now line, within one set (E06). */
struct ArcNowSteps {
    uint32_t count = 0u;    // steps measured: frames whose predecessor stood on the same set
    double min = 0.0;       // the smallest step, a rewind below 0
    double p50 = 0.0;       // the median of the steps with a gain
    double max = 0.0;       // the largest step
    uint32_t still = 0u;    // steps without a gain
    uint32_t rewinds = 0u;  // steps below 0
    uint32_t large = 0u;    // steps above GODOT_ARC_STEP_LARGE_SHARE times the median
};

/** One now line (B1432): a window of frames, why it was written, its first and last frame whole and its spreads. */
struct ArcNowLine {
    const char* why = nullptr;              // GODOT_ARC_NOW_ENTER, GODOT_ARC_NOW_WINDOW or GODOT_ARC_NOW_END
    uint32_t frames = 0u;                   // frames of the window, its first and last included
    uint64_t seq = 0u;                      // the set every frame of the window stands on
    bool still = false;                     // every motion held in every frame of the window
    double first[GODOT_ARC_RINGS] = {};     // the shares of now of the first frame
    double first_t = 0.0;                   // the view's clock of the first frame
    double last[GODOT_ARC_RINGS] = {};      // the shares of now of the last frame
    double last_t = 0.0;                    // the view's clock of the last frame
    uint32_t gaps = 0u;                     // wall intervals measured, each from a frame's predecessor, also across windows
    double frame_p50_ms = 0.0;              // their median
    double frame_p95_ms = 0.0;              // their 95th percentile
    double frame_max_ms = 0.0;              // the longest
    double frame_sum_ms = 0.0;              // their sum: the wall time the window spans
    uint32_t cpu_frames = 0u;               // frames whose CPU time of the layer arc was folded
    double cpu_p50_usec = 0.0;              // its median
    double cpu_p95_usec = 0.0;              // its 95th percentile
    double cpu_max_usec = 0.0;              // the longest
    ArcNowSteps steps[GODOT_ARC_RINGS];     // the steps of each ring
};

/** The window of the now line the arc folds its frames into; the last frame stays across windows. */
struct ArcNowWindow {
    bool drawn = false;                             // a frame was folded since the arc was bound
    ArcNowLine line;                                // frames, set, stillness and first and last frame of the window
    uint64_t begun_usec = 0u;                       // the wall clock of the window's first frame
    uint64_t last_usec = 0u;                        // the wall clock of the frame folded last
    double last_shares[GODOT_ARC_RINGS] = {};       // its shares of now, the base of the next step
    uint64_t last_seq = 0u;                         // its set
    bool last_still = false;                        // its stillness
    std::vector<double> frame_ms;                   // the wall intervals of the window
    std::vector<double> cpu_usec;                   // the CPU times of the layer arc of the window
    std::vector<double> steps[GODOT_ARC_RINGS];     // the steps of each ring of the window
};

/**
 * Folds the frame `now`, drawn at the wall clock `wall_usec`, into `window`. A frame of another set or stillness first
 * closes the running window into `out` (GODOT_ARC_NOW_END); the first frame after the bind or after such a change is
 * written at once as a line of its own (GODOT_ARC_NOW_ENTER), before the signs of the same frame, and stays the first
 * frame of the window it opens.
 */
void arc_now_fold(ArcNowWindow& window, const SkyArcFrame& now, uint64_t wall_usec, std::vector<ArcNowLine>& out);

/**
 * Folds the CPU time of the layer arc of the frame folded last and closes the window into `out` (GODOT_ARC_NOW_WINDOW)
 * once its frames span `window_usec` of the wall clock and a ring stepped in it; a window in which every ring stood
 * still stays open until one moves, so no line repeats the shares of the line before (B1810).
 */
void arc_now_cpu(ArcNowWindow& window, uint64_t cpu_usec, uint64_t window_usec, std::vector<ArcNowLine>& out);

}  // namespace ase::adp::godot
