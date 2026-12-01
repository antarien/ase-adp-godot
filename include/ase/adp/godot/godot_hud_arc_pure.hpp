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
 * @modified    2026-11-28
 * @version     00.00.28.00028 [init]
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

}  // namespace ase::adp::godot
