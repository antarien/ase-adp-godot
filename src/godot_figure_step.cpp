/**
 * ASE GODOT ADAPTER - FIGURE STEP IMPLEMENTATION
 *
 * @file        godot_figure_step.cpp
 * @brief       Sets a figure at the place of its port and lets the offset of its drawn mesh decay to zero
 * @description See godot_figure_step.hpp. The time constant of the decay stands in the unit, which alone uses it,
 *              as the figure scene keeps its own measures (godot_figure_scene.cpp), not in types.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-11-25
 * @modified    2026-12-06
 * @version     00.00.29.00040 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_figure_step.hpp>
#include <ase/adp/godot/godot_figure_ride.hpp>

#include <ase/math/math.hpp>

#include <cmath>

namespace ase::adp::godot {

namespace {

constexpr double kFigureStepWhole = 1.0;       // the whole course: a share of 1 closes it
constexpr double kFigureStepOffsetTau = 0.05;  // s - time constant of the mesh offset: after it 1/e of a correction is left, one frame of 20 Hz
constexpr double kFigureFloatEpsilon = 1.1920928955078125e-7;  // 2^-23: one float step relative to the value it stands at

/** One float step at the drawn value, within a factor of two: the node is drawn in float (F1912). */
double figure_float_step(double value) {
    return ase::math::max(ase::math::abs(value), kFigureStepWhole) * kFigureFloatEpsilon;
}

}  // namespace

void figure_step_take(FigureStepWay& way, double x, double y, double z, double vel_x, double vel_z, double dt,
                      bool fresh) {
    if (fresh) {
        // A FRESH WAY TAKES NO UNMEASURED PLACE EITHER: taken in, the NaN stood as the place of the body and the next
        // frame's offset took it up as its correction. The way keeps what it holds; the caller lays no way for a body
        // whose place is not finite (figure_way_place).
        if (std::isfinite(x) && std::isfinite(y) && std::isfinite(z)) {
            way = FigureStepWay{x, y, z, 0.0, 0.0, 0.0};
        }
        return;
    }
    // the offset decays by this frame first, free of the frame rate
    const double kept = kFigureStepWhole - figure_turn_closed(dt, kFigureStepWhole / kFigureStepOffsetTau);
    way.off_x *= kept;
    way.off_y *= kept;
    way.off_z *= kept;
    // AN OFFSET WHOSE DECAY OF THIS FRAME IS BELOW ONE FLOAT STEP IS CLOSED (F1912). The node is drawn in float: once
    // the decay of a frame is smaller than one float step at the drawn place, the drawn float walks the tail of the
    // decay as a staircase, frames that step one float between frames that step none, and the stand line flipped
    // between moves and stands at each stair (gdunit_20261205-210507: 13 of 23 moves lines on a step below 1e-5 m,
    // 12 of them 0.0000019 m). The offset closed here is below one float step over the decay share of the frame, a
    // few float steps at 60 to 120 Hz. A frame of no length decays nothing and closes nothing.
    const double decay_share = kFigureStepWhole - kept;
    if (decay_share > 0.0) {
        way.off_x = ase::math::abs(way.off_x * decay_share) < figure_float_step(way.to_x) ? 0.0 : way.off_x;
        way.off_y = ase::math::abs(way.off_y * decay_share) < figure_float_step(way.to_y) ? 0.0 : way.off_y;
        way.off_z = ase::math::abs(way.off_z * decay_share) < figure_float_step(way.to_z) ? 0.0 : way.off_z;
    }
    // A PLACE THE PORT HAS NOT MEASURED NEVER ENTERS THE WAY. Taken in, one NaN made the offset NaN for good: it is
    // kept on the body from frame to frame and NaN times the decay stays NaN, so the figure was drawn at NaN in every
    // frame after it, and Godot refused each of its visual instances (window walk 2026-12-02 11:55: 1180882 lines of
    // instance_set_transform !v.is_finite(), blocks of 68 per frame). The body keeps the last place it was given.
    if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z)) {
        return;
    }
    // the port set the body anew: the offset takes up only the correction, never the walk. The body walked
    // vel times dt in this frame; taken into the offset as well, the mesh showed the walk of the frame before, and
    // under frames of changing length the drawn figure ran at half and at twice its pace in turn. A frame whose
    // record the port did not renew walks as well: the host ticks at 30 Hz under frames of 60 Hz, and a walk added
    // only in frames with a renewed place drew the figure at 0.5826 and 1.4174 of its pace in turn (probe
    // data/probes/figure_step_gap_1205.py, worst share off 0.4174). The clamp below keeps that walk behind the body.
    const double walked_x = std::isfinite(vel_x) ? vel_x * dt : 0.0;
    const double walked_z = std::isfinite(vel_z) ? vel_z * dt : 0.0;
    way.off_x += way.to_x - x;
    way.off_y += way.to_y - y;
    way.off_z += way.to_z - z;
    // THE WALK OF THE FRAME NEVER CARRIES THE MESH AHEAD OF ITS BODY. A port that advanced less than vel * dt in this
    // frame left the whole walk ahead of the body; the next frame without a renewed place decayed that offset and drew
    // the figure back to its body, forward and back in turn (window run 20261204-074813, AC-AVT-CLIENT-ANDROID-0013).
    // The walk closes at most the trail of the mesh behind the body along the walk: `behind` is that trail in seconds
    // of walk, so a mesh at or ahead of its body (a correction against the walk) takes no walk and glides back as any
    // correction does.
    const double pace_sq = walked_x * walked_x + walked_z * walked_z;
    if (pace_sq > 0.0) {
        const double behind = -(way.off_x * walked_x + way.off_z * walked_z) / pace_sq;
        const double share = behind <= 0.0 ? 0.0 : (behind < kFigureStepWhole ? behind : kFigureStepWhole);
        way.off_x += share * walked_x;
        way.off_z += share * walked_z;
        // THE WALK CLOSES THE HEIGHT OF THE TRAIL WITH ITS LENGTH (T0631). The trail is the way back to where the
        // body stood, and its height is the climb of that way; closed only on the ground plane, the mesh stood over
        // its body uphill with the lower height of the place behind it, under the drawn ground by slope times trail
        // (window run 20261205-231327: walking -0.0244 m at x 16.93 z 16.36, standing in band). The share of the
        // trail the walk closed is share / behind; the same share of the height goes, so the mesh stays on the way.
        if (share > 0.0) {
            way.off_y -= way.off_y * (share / behind);
        }
    }
    way.to_x = x;
    way.to_y = y;
    way.to_z = z;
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
