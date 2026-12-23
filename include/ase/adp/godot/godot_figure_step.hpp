#pragma once

/**
 * ASE GODOT ADAPTER - FIGURE STEP
 *
 * @file        godot_figure_step.hpp
 * @brief       The place a frame draws a figure at: the interpolation between the two fixed states around the draw time
 * @description The Kinetic tier moves a figure in fixed steps of 1/30 s (TickScheduler::tick, PLAN_ASE_TICK T.2), and
 *              every hand-over of the host carries the simulated time of the state it ends (GodotHostHandover,
 *              PLAN_ASE_TICK T.4 point 3). The figure is drawn the way professional physics engines draw a body
 *              of a fixed step (PLAN_ASE_TICK, Stand der Technik; ARCH_ASE_KERNEL_EMBEDDED, Bridge to the Drawing):
 *
 *                FigureStepRing   the three last fixed states of one figure, each with its simulated time, oldest
 *                                 first; the hand-over keeps it, the main thread only swaps it
 *                FigureDrawClock  the draw clock: it stands fixed two fixed steps (2/30 s) behind the simulated time
 *                                 of the wall clock, one step for the interpolation and one for the compute time of a
 *                                 pass, and advances in every frame by exactly the frame time; it never waits and
 *                                 never jumps (PLAN_ASE_TICK T.5 point 1)
 *                FigureStepWay    the place the port gave last and the offset of the drawn place from it; the drawn
 *                                 place is the linear interpolation between the two fixed states the draw time lies
 *                                 between (PLAN_ASE_TICK T.5 point 2)
 *
 *              THE DRAWN PACE IS THE PACE OF THE BODY. Between two fixed states the drawn place moves by the walk of
 *              the body times the share of the step the frame covers, so under frames of changing length the drawn
 *              figure keeps its pace (operator 2026-12-01: speed changes although the ground does not;
 *              AC-AVT-ADP-GODOT-0006). The offset is no longer a decaying correction: it is the interpolation's
 *              distance behind the newest state, computed anew in every frame, 0 for a standing figure.
 *
 *              THE CAMERA RIDES THE DRAWN PLACE. The player camera files eye and aim from the same fixed step as the
 *              newest state of the body it follows; the offset of the drawn place from that state is laid on eye and
 *              aim as well, so the camera keeps its distance to the drawn body in every frame
 *              (godot_figure_ride.hpp, godot_figure_scene.cpp, aim_figure_camera).
 *
 *              No Godot type stands here, so ring, clock and interpolation are tested without a Godot process
 *              (tests/test_godot_figure_step.cpp, the scenarios figure_drawn_pace and draw_clock of
 *              tests/test_godot_acceptance_draw.hpp); the node of a figure keeps its way as meta
 *              (godot_figure_way.hpp).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-11-25
 * @modified    2026-12-07
 * @version     00.00.29.00034 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>

namespace ase::adp::godot {

/** The fixed states a ring keeps: one for the interpolation, one for the compute time of a pass, one in hand. */
inline constexpr uint32_t kFigureStepKept = 3u;

/** One fixed state of a figure as a hand-over carried it: its simulated time and its place, in the scene frame. */
struct FigureStepState {
    double sim_s = 0.0;  // simulated time of the state: the Kinetic time after its last fixed step (host.kinetic)
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
};

/** The kFigureStepKept last fixed states of one figure, oldest first; `kept` of them stand. */
struct FigureStepRing {
    FigureStepState states[kFigureStepKept] = {};
    uint32_t        kept = 0u;
};

/** The draw clock of the main thread, in the simulated time of the host. */
struct FigureDrawClock {
    bool   started = false;  // the clock took its start from the hand-over of the boot
    double wall_s = 0.0;     // simulated time of the wall clock: the start plus every frame filed since
    double dropped_s = 0.0;  // the seconds the host's account did not hold that the clock has already given up
};

/** The place the port gave last and the offset of the drawn place from it, in the scene frame. */
struct FigureStepWay {
    double to_x = 0.0;   // the newest fixed state the hand-over carried: the body stands here
    double to_y = 0.0;
    double to_z = 0.0;
    double off_x = 0.0;  // the drawn place minus the newest state: the interpolation's distance behind it
    double off_y = 0.0;
    double off_z = 0.0;
};

/**
 * Lays the fixed state of simulated time `sim_s` at `x`, `y`, `z` into `ring`. A state of the time of the newest
 * replaces it (a pass without a fixed step hands the same state again), a later one is appended and pushes the oldest
 * out once kFigureStepKept stand, an earlier one starts the ring anew (a host booted again). A place or a time that
 * is not finite never enters the ring.
 */
void figure_ring_push(FigureStepRing& ring, double sim_s, double x, double y, double z);

/**
 * The place of `ring` at the draw time `draw_s`, into `x`, `y`, `z`: the linear interpolation between the two fixed
 * states the draw time lies between, the oldest state before it, the newest state after it. True while a state after
 * the draw time stands, so the frame draws toward a finished state; false for a frame that holds at the newest state,
 * and for an empty ring, which leaves the outputs as they were.
 */
bool figure_ring_drawn(const FigureStepRing& ring, double draw_s, double& x, double& y, double& z);

/** Starts `clock` at the simulated time `wall_s` of the wall clock, as the hand-over of the boot gives it. */
void figure_draw_clock_start(FigureDrawClock& clock, double wall_s);

/** Advances a started `clock` by exactly the frame time `dt`; a frame of no length, or not finite, moves nothing. */
void figure_draw_clock_advance(FigureDrawClock& clock, double dt);

/**
 * Takes the seconds `dropped_s` the host's account did not hold since its start (host.kinetic, dropped_s, the net
 * KINETIC_SPAN_MAX; 0 in operation): the wall clock gives up the part it has not given up yet, so the draw clock
 * stays behind the states the host computed.
 */
void figure_draw_clock_drop(FigureDrawClock& clock, double dropped_s);

/** The draw time of `clock`: two fixed steps behind the simulated time of its wall clock. */
double figure_draw_time(const FigureDrawClock& clock);

/**
 * Takes the place of `ring` at the draw time `draw_s` into `way`: the newest state as the place of the port, the
 * interpolated place minus it as the offset. Returns what figure_ring_drawn returns; an empty ring leaves `way` as
 * it was.
 */
bool figure_step_take(FigureStepWay& way, const FigureStepRing& ring, double draw_s);

/** The place the frame draws the mesh at: the place of the port plus the offset, into `x`, `y`, `z`. */
void figure_step_drawn(const FigureStepWay& way, double& x, double& y, double& z);

/**
 * The offset of the drawn place from the place the port gave last, into `x`, `y`, `z`: 0 for a standing figure.
 * The player camera adds it to its eye and its aim (godot_figure_scene.cpp).
 */
void figure_step_lag(const FigureStepWay& way, double& x, double& y, double& z);

/** The share of the open course a frame of `dt` seconds closes at `rate` per second: 1 - e^(-rate dt), 0 to 1. */
double figure_turn_closed(double dt, double rate);

}  // namespace ase::adp::godot
