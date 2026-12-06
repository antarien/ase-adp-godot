#pragma once

/**
 * ASE ADAPTER TESTS - THE SCENARIOS OF THE DRAWING BETWEEN TWO FIXED STEPS
 *
 * @file        test_godot_acceptance_draw.hpp
 * @brief       figure_drawn_pace and draw_clock: the drawing of the figure and the draw clock, judged without Godot
 * @description PLAN_ASE_TICK, T.1, AC-AVT-ADP-GODOT-0006 to 0009. Both scenarios run without
 *              Godot and without a host: the body walks in fixed steps of 1/30 s (its true state at every step is
 *              pace times the step time), a host stub finishes a pass every pass_s of wall time and hands the state
 *              it reached, and the frames of the main thread take what the handover holds.
 *                figure_drawn_pace  the real godot_figure_step.hpp of the adapter takes the handed place and
 *                                   draws the figure; speed_step is the change of the drawn speed per physics
 *                                   step the frame covers, jump_m the distance of the drawn place from the
 *                                   interpolation between the two fixed states around the draw time (two steps
 *                                   behind the wall clock, ARCH_ASE_KERNEL_EMBEDDED, Bridge to the Drawing)
 *                draw_clock         the draw time the handover of today yields (the simulated time of the latest
 *                                   finished state, the handover carries no time of its own and no state before
 *                                   it); draw_clock_error_s is the distance of its advance from the frame time,
 *                                   holds counts the frames without a finished state after the draw time
 *              The counter probes: set_last draws the handed place itself (the place of the last pass set, no
 *              offset); frame_skip advances the draw time by twice the frame.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    process/validation/check
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-12-06
 * @modified    2026-12-06
 * @version     00.00.01.00001 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_figure_step.hpp>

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

/**
 * The wall time the host stub has finished its last pass by `wall`: passes of pass_s back to back from 0. A pass of
 * no compute time (pass_s 0, the low end of ranges.pass_s) finishes the moment it starts, at `wall` itself.
 */
inline double draw_last_pass_end(double wall, double pass_s) {
    if (!(pass_s > 0.0)) {
        return wall;
    }
    return std::floor(wall / pass_s + 1.0e-9) * pass_s;
}

/** The simulated time of the state the host stub hands at `wall`: today the stub's pass covers the wall time up to
 *  its end, whole fixed steps stepped; the handover carries the place only. */
inline double draw_handed_time(double wall, double pass_s) {
    return std::floor(draw_last_pass_end(wall, pass_s) / kDrawStep + 1.0e-9) * kDrawStep;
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
    FigureStepWay way;
    figure_step_take(way, 0.0, 0.0, 0.0, 0.0, 0.0, frame_s, true);
    double wall = 0.0;
    double last_x = 0.0;
    double last_v = 0.0;
    bool have_v = false;
    for (uint32_t f = 0u; wall < seconds; ++f) {
        const double dt = draw_frame(f, frame_s);
        wall += dt;
        const double handed = pace * draw_handed_time(wall, pass_s);
        figure_step_take(way, handed, 0.0, 0.0, pace, 0.0, dt, false);
        double x = 0.0;
        double y = 0.0;
        double z = 0.0;
        figure_step_drawn(way, x, y, z);
        if (set_last > 0.5f) {
            x = handed;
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
            have_v = true;
        }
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
    double wall = 0.0;
    double last_draw = -1.0;
    for (uint32_t f = 0u; wall < seconds; ++f) {
        const double dt = draw_frame(f, frame_s);
        wall += dt;
        double draw = draw_handed_time(wall, pass_s);   // today: the time of the latest finished state
        if (frame_skip > 0.5f && last_draw >= 0.0) {
            draw = last_draw + 2.0 * dt;
        }
        if (last_draw >= 0.0 && wall > kDrawBehind + kDrawStep) {
            draw_acc::record(trace, "draw_clock_error_s", static_cast<float>(std::fabs((draw - last_draw) - dt)));
            // a finished state after the draw time: the handover holds states up to draw_handed_time(wall)
            draw_acc::record(trace, "holds", draw_handed_time(wall, pass_s) > draw + 1.0e-9 ? 0.0f : 1.0f);
        }
        last_draw = draw;
    }
    return trace;
}

/**
 * THE GODOT-FREE SEAM OF THE HUD BUILD (PLAN_ASE_TICK T.7 point 5, AC-AVT-ADP-GODOT-0011 and 0012). The compose steps
 * of VivariumHud (godot_hud_compose_draw.cpp) draw onto a ::godot::CanvasItem through UiPen and cannot run without
 * the Godot runtime, so the decision they take each frame stands here on its own: per part (arc_readout, band,
 * skill) the fingerprint of the data it draws, and whether the frame builds the part anew. hud_rebuild_today is
 * the rule of today's adapter: VivariumHud::draw clears its shares and walks every part in every frame
 * (godot_hud_compose_draw.cpp, VivariumHud::draw), whatever changed. The fix of T.7 replaces this rule by the
 * adapter's own Godot-free decision, and this seam then calls that function.
 */
enum HudPart : uint32_t { HUD_PART_ARC_READOUT = 0u, HUD_PART_BAND = 1u, HUD_PART_SKILL = 2u, HUD_PART_COUNT = 3u };

inline bool hud_rebuild_today(uint64_t before, uint64_t now) {
    (void)before;
    (void)now;
    return true;
}

/** The fingerprint of the data one part draws at `game_s`: it changes every interval_s of game time. */
inline uint64_t hud_part_key(double game_s, double interval_s) {
    return static_cast<uint64_t>(std::floor(game_s / interval_s + 1.0e-9));
}

/**
 * AC-AVT-ADP-GODOT-0011 (needless_builds) and 0012 (build_over_ms). The arc readout's data change once per game
 * minute (arc_s), the band's once per second (band_s), the skill's at skill_s; frames of frame_s. needless_builds is
 * 1 for a frame that builds a part whose data did not change; build_over_ms is the time by which one build of a part
 * exceeds frame_budget_ms, its cost the build time of that part measured in the window (params *_build_ms). The
 * counter probe every_frame builds every part in every frame.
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
    const double cost[HUD_PART_COUNT] = {draw_acc::param_of(params, "arc_build_ms"),
                                         draw_acc::param_of(params, "band_build_ms"),
                                         draw_acc::param_of(params, "skill_build_ms")};
    const double budget_ms = draw_acc::param_of(params, "frame_budget_ms");
    const bool every_frame = draw_acc::param_of(params, "every_frame") > 0.5f;
    if (!(frame_s > 0.0) || !(seconds > 0.0) || !(budget_ms > 0.0) || !(interval[0] > 0.0) || !(interval[1] > 0.0) ||
        !(interval[2] > 0.0)) {
        return trace;
    }
    trace.dt = static_cast<float>(frame_s);
    uint64_t before[HUD_PART_COUNT] = {};
    bool built_once[HUD_PART_COUNT] = {};
    for (double game = 0.0; game < seconds; game += frame_s) {
        float needless = 0.0f;
        float over = 0.0f;
        for (uint32_t part = 0u; part < HUD_PART_COUNT; ++part) {
            const uint64_t now = hud_part_key(game, interval[part]);
            const bool changed = !built_once[part] || now != before[part];
            const bool build = every_frame || hud_rebuild_today(before[part], now);
            if (build) {
                needless = (!changed) ? 1.0f : needless;
                over = std::max(over, static_cast<float>(std::max(0.0, cost[part] - budget_ms)));
                built_once[part] = true;
            }
            before[part] = now;
        }
        draw_acc::record(trace, "needless_builds", needless);
        draw_acc::record(trace, "build_over_ms", over);
    }
    return trace;
}

}  // namespace ase::adp::godot::test
