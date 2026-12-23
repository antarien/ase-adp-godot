#pragma once

/**
 * ASE ADAPTER TESTS - THE SCENARIOS OF THE DRAWING BETWEEN TWO FIXED STEPS
 *
 * @file        test_godot_acceptance_draw.hpp
 * @brief       figure_drawn_pace and draw_clock: the drawing of the figure and the draw clock, judged without Godot
 * @description PLAN_ASE_TICK, T.1, T.4 point 3 and T.5, AC-AVT-ADP-GODOT-0006 to 0009. Both scenarios run without
 *              Godot and without a host: the body walks in fixed steps of 1/30 s (its true state at every step is
 *              pace times the step time), a host stub finishes a pass every pass_s of wall time and hands the state
 *              it reached with its simulated time into the ring of the hand-over (figure_ring_push), and the frames
 *              of the main thread draw from that ring by the adapter's own draw clock (godot_figure_step.hpp).
 *                figure_drawn_pace  the adapter's draw clock (figure_draw_clock_advance, figure_draw_time) and its
 *                                   interpolation (figure_step_take, figure_step_drawn) draw the figure; speed_step
 *                                   is the change of the drawn speed per physics step the frame covers, jump_m the
 *                                   distance of the drawn place from the interpolation between the two fixed
 *                                   states around the draw time (two steps behind the wall clock,
 *                                   ARCH_ASE_KERNEL_EMBEDDED, Bridge to the Drawing)
 *                draw_clock         the adapter's draw clock; draw_clock_error_s is the distance of its advance from
 *                                   the frame time, holds counts the frames without a finished state after the
 *                                   draw time (figure_ring_drawn answers false)
 *              The counter probes: set_last draws the handed place itself (the place of the last pass set, no
 *              interpolation); frame_skip advances the draw clock by twice the frame.
 *
 *              THE HUD BUILD (AC-AVT-ADP-GODOT-0011 and 0012, PLAN_ASE_TICK T.7 point 5). The scenario hud_rebuild
 *              calls the adapter's own decision, hud_build_slice of godot_hud_build_pure.hpp, the function ArcReadout,
 *              SkyBand and SkillRings build their text by in the window; the seam hud_rebuild_today, which built
 *              every part in every frame as VivariumHud::draw did, is gone with it. Per frame one budget of
 *              frame_budget_ms in whole microseconds carries the builds of all three parts, each of the cost its
 *              first build had in the window. needless_builds is 1 for a frame that spends work on a part whose data
 *              already equal the data it last built whole (the criterion's "since the last build"); build_over_ms is
 *              the sum of the frame's work above the budget. The counter probe every_frame builds every part whole in
 *              every frame.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    process/validation/check
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-12-06
 * @modified    2026-12-12
 * @version     00.00.01.00002 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_figure_step.hpp>
#include <ase/adp/godot/godot_hud_build_pure.hpp>
#include <ase/ecs/internal/tick_scheduler.hpp>

#include <ase/tests/acceptance_criterion.hpp>
#include <ase/tests/acceptance_measure.hpp>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

namespace draw_acc = ase::tests::acceptance;

/** The fixed step of the Kinetic tier (ARCH_ASE_SCHEDULE 2.1) and the lag of the draw clock (two steps). */
inline constexpr double kDrawStep = 1.0 / 30.0;
inline constexpr double kDrawBehind = 2.0 * kDrawStep;

/** The schedules of the stub's scheduler run nothing: only its account of whole fixed steps is read. */
inline void draw_host_run(void* /*user*/, ase::ecs::Schedule /*schedule*/, float /*dt*/) {}
inline void draw_host_drain(void* /*user*/) {}

/**
 * THE HOST STUB HANDS EACH STATE WITH ITS SIMULATED TIME (PLAN_ASE_TICK T.4 points 3 and 4). Every pass of pass_s that
 * ended by `wall` and was not handed yet (`passes` counts the handed ones) gives the wall span it covered to `host`,
 * the scheduler the embedded host ticks (TickScheduler::tick), and lays the state it reached into `ring`, the ring of
 * the hand-over, through the adapter's figure_ring_push, stamped with TickScheduler::kinetic_time_s as the handover
 * of App stamps it: a body at `pace` stands at pace times the simulated time. A pass of no compute time (pass_s 0)
 * gives the span up to `wall` itself (`handed_wall` holds where the last pass ended). The handed time comes from the
 * scheduler's own account of whole steps, never from a rebuild of it in the test (PLAN_ASE_TICK, finding point 20).
 */
inline void draw_host_hand(FigureStepRing& ring, ase::ecs::internal::TickScheduler& host, double wall, double pass_s,
                           double pace, uint64_t& passes, double& handed_wall) {
    if (!(pass_s > 0.0)) {
        host.tick(static_cast<float>(wall - handed_wall), &draw_host_run, &draw_host_drain, nullptr);
        handed_wall = wall;
        const double sim = host.kinetic_time_s();
        figure_ring_push(ring, sim, pace * sim, 0.0, 0.0);
        return;
    }
    while (static_cast<double>(passes + 1u) * pass_s <= wall + 1.0e-12) {
        passes += 1u;
        const double end = static_cast<double>(passes) * pass_s;
        host.tick(static_cast<float>(end - handed_wall), &draw_host_run, &draw_host_drain, nullptr);
        handed_wall = end;
        const double sim = host.kinetic_time_s();
        figure_ring_push(ring, sim, pace * sim, 0.0, 0.0);
    }
}

/** Frames of frame_s and half of it in turn: the changing frame lengths of a window. */
inline double draw_frame(uint32_t f, double frame_s) {
    return f % 2u == 0u ? frame_s : 0.5 * frame_s;
}

/** AC-AVT-ADP-GODOT-0006 (speed_step) and 0008 (jump_m). */
inline draw_acc::Trace figure_drawn_pace(const std::vector<draw_acc::Param>& params) {
    draw_acc::Trace trace;
    const float frame_s = draw_acc::param_of(params, "frame_s");
    const float pass_s = draw_acc::param_of(params, "pass_s");
    const float pace = draw_acc::param_of(params, "pace");
    const float seconds = draw_acc::param_of(params, "seconds");
    const float set_last = draw_acc::param_of(params, "set_last");
    if (!(frame_s > 0.0f) || !(pass_s > 0.0f) || !(seconds > 0.0f) || std::isnan(pace) || std::isnan(set_last)) {
        return trace;
    }
    trace.dt = frame_s;
    // the boot: the state of simulated time 0 in the hand-over, the draw clock started at the wall clock of the boot
    FigureStepRing ring;
    figure_ring_push(ring, 0.0, 0.0, 0.0, 0.0);
    FigureDrawClock clock;
    figure_draw_clock_start(clock, 0.0);
    FigureStepWay way;
    ase::ecs::internal::TickScheduler host;  // the scheduler the stub's passes tick, as the embedded host does
    double handed_wall = 0.0;
    uint64_t passes = 0u;
    double wall = 0.0;
    double last_x = 0.0;
    double last_v = 0.0;
    double last_draw_t = -kDrawBehind;  // the draw time of the frame before: the boot stands two steps before time 0
    bool have_v = false;
    for (uint32_t f = 0u; wall < seconds && !draw_acc::stopped(trace); ++f) {
        const double dt = draw_frame(f, frame_s);
        wall += dt;
        draw_host_hand(ring, host, wall, pass_s, pace, passes, handed_wall);
        // the main thread: the clock advances by the frame, the figure is drawn between the states around its time
        figure_draw_clock_advance(clock, dt);
        (void)figure_step_take(way, ring, figure_draw_time(clock));
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
        figure_step_drawn(way, x, y, z);
        if (set_last > 0.5f) {
            x = ring.states[ring.kept - 1u].x;  // the counter probe: the place of the last pass, set as it came
        }
        const double v = (x - last_x) / dt;
        const double draw_t = wall - kDrawBehind;
        if (draw_t >= kDrawStep) {
            const double steps = std::max(1.0, dt / kDrawStep);
            if (have_v) {
                draw_acc::record(trace, "speed_step", static_cast<float>(std::fabs(v - last_v) / steps));
            }
            // the interpolation between the fixed states k and k + 1 around draw_t of a body at pace: pace * draw_t
            draw_acc::record(trace, "jump_m", static_cast<float>(std::fabs(x - pace * draw_t)));
            // the speed of this frame is a speed of the walk only when the draw before stood in it too: before time 0
            // the body stood at the state of the boot, and a frame of 0.125 s reaches back there from a draw past one step
            have_v = last_draw_t >= 0.0;
        }
        last_draw_t = draw_t;
        last_x = x;
        last_v = v;
    }
    return trace;
}

/** AC-AVT-ADP-GODOT-0007 (draw_clock_error_s) and 0009 (holds). */
inline draw_acc::Trace draw_clock(const std::vector<draw_acc::Param>& params) {
    draw_acc::Trace trace;
    const float frame_s = draw_acc::param_of(params, "frame_s");
    const float pass_s = draw_acc::param_of(params, "pass_s");
    const float seconds = draw_acc::param_of(params, "seconds");
    const float frame_skip = draw_acc::param_of(params, "frame_skip");
    if (!(frame_s > 0.0f) || !(pass_s >= 0.0f) || !(seconds > 0.0f) || std::isnan(frame_skip)) {
        return trace;
    }
    trace.dt = frame_s;
    // the boot: the state of simulated time 0 in the hand-over, the draw clock started at the wall clock of the boot
    FigureStepRing ring;
    figure_ring_push(ring, 0.0, 0.0, 0.0, 0.0);
    FigureDrawClock clock;
    figure_draw_clock_start(clock, 0.0);
    ase::ecs::internal::TickScheduler host;  // the scheduler the stub's passes tick, as the embedded host does
    double handed_wall = 0.0;
    uint64_t passes = 0u;
    double wall = 0.0;
    double last_draw = figure_draw_time(clock);
    for (uint32_t f = 0u; wall < seconds && !draw_acc::stopped(trace); ++f) {
        const double dt = draw_frame(f, frame_s);
        wall += dt;
        draw_host_hand(ring, host, wall, pass_s, 0.0, passes, handed_wall);
        // the main thread: the adapter's clock advances by the frame; the counter probe advances it by twice the frame
        figure_draw_clock_advance(clock, frame_skip > 0.5f ? 2.0 * dt : dt);
        const double draw = figure_draw_time(clock);
        if (wall > kDrawBehind + kDrawStep) {
            draw_acc::record(trace, "draw_clock_error_s", static_cast<float>(std::fabs((draw - last_draw) - dt)));
            // a finished state after the draw time: the adapter's interpolation answers whether the ring holds one
            double x = 0.0;
            double y = 0.0;
            double z = 0.0;
            draw_acc::record(trace, "holds", figure_ring_drawn(ring, draw, x, y, z) ? 0.0f : 1.0f);
        }
        last_draw = draw;
    }
    return trace;
}

/**
 * THE HUD BUILD WITHOUT GODOT (PLAN_ASE_TICK T.7 point 5, AC-AVT-ADP-GODOT-0011 and 0012). The compose steps of
 * VivariumHud (godot_hud_compose_draw.cpp) draw onto a ::godot::CanvasItem through UiPen and cannot run without the
 * Godot runtime; the decision whether a part builds in a frame, and how much of its build the frame's budget carries,
 * stands Godot-free in the adapter (godot_hud_build_pure.hpp), and ArcReadout::ready, SkyBand::ready and
 * SkillRings::ready take it in the window. This scenario calls the same function, per part (arc_readout, band, skill)
 * with the key of the data it draws.
 */
enum HudPart : uint32_t { HUD_PART_ARC_READOUT = 0u, HUD_PART_BAND = 1u, HUD_PART_SKILL = 2u, HUD_PART_COUNT = 3u };

/** The key of the data one part draws at `game_s`: it changes every interval_s of game time. */
inline uint64_t hud_part_key(double game_s, double interval_s) {
    return static_cast<uint64_t>(std::floor(game_s / interval_s + 1.0e-9));
}

/** `ms` as whole microseconds: the unit of the build budget, so a frame's sum never rounds past its budget. */
inline int64_t hud_usec(double ms) {
    return static_cast<int64_t>(std::llround(ms * 1000.0));
}

/**
 * AC-AVT-ADP-GODOT-0011 (needless_builds) and 0012 (build_over_ms). The arc readout's data change once per game
 * minute (arc_s), the band's once per second (band_s), the skill's at skill_s; frames of frame_s. Each frame carries
 * one budget of frame_budget_ms for the three parts, taken in their order; each part builds by hud_build_slice at the
 * cost its first build had in the window (params *_build_ms). needless_builds is 1 for a frame that spends work on a
 * part whose data equal the data it last built whole; build_over_ms is the sum of the frame's work above
 * frame_budget_ms. The counter probe every_frame builds every part whole in every frame, as VivariumHud::draw did.
 */
inline draw_acc::Trace hud_rebuild(const std::vector<draw_acc::Param>& params) {
    draw_acc::Trace trace;
    const char* names[] = {"frame_s", "seconds", "arc_s", "band_s", "skill_s", "frame_budget_ms", "arc_build_ms",
                           "band_build_ms", "skill_build_ms", "every_frame"};
    for (const char* name : names) {
        if (std::isnan(draw_acc::param_of(params, name))) {
            return trace;
        }
    }
    const double frame_s = draw_acc::param_of(params, "frame_s");
    const double seconds = draw_acc::param_of(params, "seconds");
    const double interval[HUD_PART_COUNT] = {draw_acc::param_of(params, "arc_s"), draw_acc::param_of(params, "band_s"),
                                             draw_acc::param_of(params, "skill_s")};
    const int64_t cost_usec[HUD_PART_COUNT] = {hud_usec(draw_acc::param_of(params, "arc_build_ms")),
                                               hud_usec(draw_acc::param_of(params, "band_build_ms")),
                                               hud_usec(draw_acc::param_of(params, "skill_build_ms"))};
    const int64_t budget_usec = hud_usec(draw_acc::param_of(params, "frame_budget_ms"));
    const bool every_frame = draw_acc::param_of(params, "every_frame") > 0.5f;
    if (!(frame_s > 0.0) || !(seconds > 0.0) || budget_usec <= 0 || !(interval[0] > 0.0) || !(interval[1] > 0.0) ||
        !(interval[2] > 0.0)) {
        return trace;
    }
    trace.dt = static_cast<float>(frame_s);
    HudBuild builds[HUD_PART_COUNT];
    for (double game = 0.0; game < seconds; game += frame_s) {
        int64_t budget = budget_usec;  // the frame's one budget, for the three parts together
        int64_t spent = 0;
        float needless = 0.0f;
        for (uint32_t part = 0u; part < HUD_PART_COUNT; ++part) {
            const uint64_t now = hud_part_key(game, interval[part]);
            // taken before the frame's step: the step that ends a build makes its key the built one
            const bool settled = hud_build_settled(builds[part], now);
            int64_t work = 0;
            if (every_frame) {
                // the counter probe: the part built whole in this frame, whatever stands built
                work = cost_usec[part];
                builds[part].built = now;
                builds[part].built_any = true;
                builds[part].open = false;
                builds[part].done = 0;
            } else {
                work = hud_build_slice(builds[part], now, cost_usec[part], budget);
            }
            needless = (work > 0 && settled) ? 1.0f : needless;
            spent += work;
        }
        const int64_t over_usec = spent > budget_usec ? spent - budget_usec : 0;
        draw_acc::record(trace, "needless_builds", needless);
        draw_acc::record(trace, "build_over_ms", static_cast<float>(static_cast<double>(over_usec) / 1000.0));
    }
    return trace;
}

}  // namespace ase::adp::godot::test
