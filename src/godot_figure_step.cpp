/**
 * ASE GODOT ADAPTER - FIGURE STEP IMPLEMENTATION
 *
 * @file        godot_figure_step.cpp
 * @brief       Keeps the last fixed states of a figure, runs the draw clock and draws the figure between two states
 * @description See godot_figure_step.hpp. The lag of the draw clock, two fixed steps of the Kinetic tier, stands in
 *              the unit, which alone uses it, as the figure scene keeps its own measures (godot_figure_scene.cpp),
 *              not in types.hpp; the adapter binds no ase-ecs header, so the step of the tier is named here with
 *              its source.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-11-25
 * @modified    2026-12-17
 * @version     00.00.29.00043 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_figure_step.hpp>
#include <ase/adp/godot/godot_figure_ride.hpp>
#include <ase/adp/godot/godot_figure_ahead.hpp>

#include <ase/math/math.hpp>

#include <cmath>

namespace ase::adp::godot {

namespace {

constexpr double kFigureStepWhole = 1.0;         // the whole course: a share of 1 closes it
constexpr double kFigureFixedStep = 1.0 / 30.0;  // s - the fixed step of the Kinetic tier (TIER_CONFIGS[Kinetic].interval, ARCH_ASE_SCHEDULE 2.1)
constexpr double kFigureDrawSteps = 2.0;         // fixed steps the draw clock stands behind the wall clock: interpolation and compute time (PLAN_ASE_TICK T.5)

/** The state at `index` of `ring` into `x`, `y`, `z`. */
void figure_state_place(const FigureStepRing& ring, uint32_t index, double& x, double& y, double& z) {
    x = ring.states[index].x;
    y = ring.states[index].y;
    z = ring.states[index].z;
}

}  // namespace

void figure_ring_push(FigureStepRing& ring, double sim_s, double x, double y, double z) {
    // A PLACE THE PORT HAS NOT MEASURED NEVER ENTERS THE RING. Taken in, one NaN was drawn in every frame whose draw
    // time it bracketed, and Godot refused each visual instance of the figure (window walk 2026-12-02 11:55: 1180882
    // lines of instance_set_transform !v.is_finite(), blocks of 68 per frame). The ring keeps the states it holds.
    if (!std::isfinite(sim_s) || !std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
        return;
    }
    const FigureStepState state{sim_s, x, y, z};
    if (ring.kept == 0u || sim_s < ring.states[ring.kept - 1u].sim_s) {
        // the first state, or a time before the newest: the host started anew, the states before belong to another run
        ring = FigureStepRing{};
        ring.states[0] = state;
        ring.kept = 1u;
        return;
    }
    if (sim_s == ring.states[ring.kept - 1u].sim_s) {
        ring.states[ring.kept - 1u] = state;  // a pass without a fixed step: the same state, handed again
        return;
    }
    if (ring.kept == kFigureStepKept) {
        for (uint32_t i = 1u; i < kFigureStepKept; ++i) {
            ring.states[i - 1u] = ring.states[i];
        }
        ring.kept -= 1u;
    }
    ring.states[ring.kept] = state;
    ring.kept += 1u;
}

bool figure_ring_drawn(const FigureStepRing& ring, double draw_s, double& x, double& y, double& z) {
    if (ring.kept == 0u) {
        return false;
    }
    const uint32_t newest = ring.kept - 1u;
    if (!(draw_s < ring.states[newest].sim_s)) {
        // no finished state after the draw time: the frame holds at the newest one (AC-AVT-ADP-GODOT-0009 counts it)
        figure_state_place(ring, newest, x, y, z);
        return false;
    }
    if (draw_s <= ring.states[0].sim_s) {
        figure_state_place(ring, 0u, x, y, z);  // before the oldest state the ring keeps: the first frames of a figure
        return true;
    }
    // THE DRAWN PLACE IS THE INTERPOLATION, NEVER A DECAYING OFFSET (PLAN_ASE_TICK T.5 point 2). The two fixed states
    // the draw time lies between and its share of the span from the earlier to the later one. A standing figure hands
    // the same place in every state, so its drawn place is that place exactly and its float never walks a staircase
    // (F1912: the tail of the decay stepped one float between frames that stepped none).
    uint32_t later = 1u;
    while (later < newest && !(draw_s < ring.states[later].sim_s)) {
        later += 1u;
    }
    const FigureStepState& a = ring.states[later - 1u];
    const FigureStepState& b = ring.states[later];
    const double share = (draw_s - a.sim_s) / (b.sim_s - a.sim_s);
    x = a.x + (b.x - a.x) * share;
    y = a.y + (b.y - a.y) * share;
    z = a.z + (b.z - a.z) * share;
    return true;
}

// the three steps of the draw clock run in every frame call: their redeclaration with the attribute hot sends them to
// .text.hot, the stretch the linker lays side by side, beside GodotHostResourceManager::advance and advance_handover
// (register B3587, AC-AVT-ADP-GODOT-0010: in the build of 2026-12-17 they lay at 0x548970, two pages off the call)
__attribute__((hot)) void figure_draw_clock_start(FigureDrawClock& clock, double wall_s);
__attribute__((hot)) void figure_draw_clock_advance(FigureDrawClock& clock, double dt);
__attribute__((hot)) void figure_draw_clock_drop(FigureDrawClock& clock, double dropped_s);

void figure_draw_clock_start(FigureDrawClock& clock, double wall_s) {
    clock = FigureDrawClock{};
    clock.started = true;
    clock.wall_s = std::isfinite(wall_s) ? wall_s : 0.0;
}

void figure_draw_clock_advance(FigureDrawClock& clock, double dt) {
    // exactly the frame time, never more and never less: the draw time advances as the wall clock does (AC-AVT-ADP-GODOT-0007)
    if (!clock.started || !std::isfinite(dt) || !(dt > 0.0)) {
        return;
    }
    clock.wall_s += dt;
}

void figure_draw_clock_drop(FigureDrawClock& clock, double dropped_s) {
    // THE ACCOUNT'S NET IS THE ONLY TIME THE CLOCK GIVES UP. Seconds beyond KINETIC_SPAN_MAX never become fixed steps
    // (TickScheduler::tick, span_dropped_s); a wall clock that kept them would run ahead of every state the host
    // computes and hold in every frame after. The cap never strikes in operation (AC-AVT-ECS-0005).
    if (!clock.started || !std::isfinite(dropped_s) || !(dropped_s > clock.dropped_s)) {
        return;
    }
    clock.wall_s -= dropped_s - clock.dropped_s;
    clock.dropped_s = dropped_s;
}

double figure_draw_time(const FigureDrawClock& clock) {
    return clock.wall_s - kFigureDrawSteps * kFigureFixedStep;
}

double figure_wall_time(double draw_s) {
    // the inverse of figure_draw_time: the two fixed steps the draw clock stands behind, laid back on
    return draw_s + kFigureDrawSteps * kFigureFixedStep;
}

bool figure_step_ahead(FigureStepWay& way, const FigureStepRing& ring, double wall_s, double vel_x, double vel_z) {
    if (ring.kept == 0u) {
        return false;
    }
    // THE LED FIGURE STANDS WHERE THE PLAYER'S HAND HAS ALREADY TAKEN IT (PLAN_ASE_TICK T.5 point 4, operator
    // 2026-12-04 10:02). The interpolation of the other figures stands two fixed steps behind the wall clock; the led
    // one is drawn at the wall clock itself: the newest fixed state plus the level way its port velocity covers from
    // that state's simulated time up to now. The height stays the state's: the ground under the way is the host's
    // to answer in its next fixed step, never the frame's to guess.
    const FigureStepState& newest = ring.states[ring.kept - 1u];
    way.to_x = newest.x;
    way.to_y = newest.y;
    way.to_z = newest.z;
    way.off_x = 0.0;
    way.off_y = 0.0;
    way.off_z = 0.0;
    const double ahead_s = wall_s - newest.sim_s;
    if (!std::isfinite(ahead_s) || !(ahead_s > 0.0) || !std::isfinite(vel_x) || !std::isfinite(vel_z)) {
        return true;  // a wall clock not past the newest state, or a velocity the port has not measured: no offset
    }
    way.off_x = vel_x * ahead_s;
    way.off_z = vel_z * ahead_s;
    return true;
}
bool figure_step_take(FigureStepWay& way, const FigureStepRing& ring, double draw_s) {
    if (ring.kept == 0u) {
        return false;
    }
    double x = 0.0;
    double y = 0.0;
    double z = 0.0;
    const bool between = figure_ring_drawn(ring, draw_s, x, y, z);
    const FigureStepState& newest = ring.states[ring.kept - 1u];
    way.to_x = newest.x;
    way.to_y = newest.y;
    way.to_z = newest.z;
    way.off_x = x - newest.x;
    way.off_y = y - newest.y;
    way.off_z = z - newest.z;
    return between;
}

void figure_step_drawn(const FigureStepWay& way, double& x, double& y, double& z) {
    x = way.to_x + way.off_x;
    y = way.to_y + way.off_y;
    z = way.to_z + way.off_z;
}

void figure_step_lag(const FigureStepWay& way, double& x, double& y, double& z) {
    x = way.off_x;
    y = way.off_y;
    z = way.off_z;
}

void figure_step_ride(const FigureStepWay& way, double& x, double& y, double& z) {
    // the follow camera rides the lag of the drawn mesh behind the place of the port, the same figure_step_lag
    double lag_x = 0.0;
    double lag_y = 0.0;
    double lag_z = 0.0;
    figure_step_lag(way, lag_x, lag_y, lag_z);
    x += lag_x;
    y += lag_y;
    z += lag_z;
}

double figure_turn_closed(double dt, double rate) {
    if (dt <= 0.0 || rate <= 0.0) {
        return 0.0;
    }
    return kFigureStepWhole - static_cast<double>(ase::math::exp(static_cast<float>(-dt * rate)));
}

}  // namespace ase::adp::godot
