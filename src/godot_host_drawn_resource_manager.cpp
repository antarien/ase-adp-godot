/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_drawn_resource_manager.cpp
 * @brief       GodotHostResourceManager drawn views - camp bodies, figures and camera handed at the draw time
 * @description get_camp_bodies hands every camp body turned at the draw time, get_figures every figure at its course
 *              of the draw time and get_figure_camera eye and aim at the draw time, each drawn once per draw time and
 *              kept with the set the front holds (PLAN_ASE_TICK T.5 point 2); get_figure_ring and get_draw_time_s
 *              hand the place ring and the draw time the scene draws the place with. camp_turn_quat,
 *              camp_turn_drawn and figure_course_drawn give the slerp between two fixed states. They stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291, P2115) lays
 *              them here, every body unchanged but the two slerp bounds, now constants of camp_turn_drawn.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-27
 * @modified    2026-12-27
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   scene (draw time)            set the front holds
 *   ┌───────────────────┐       ┌────────────────────────────────────┐
 *   │ get_camp_bodies   │ <──── │ camp views, turn rings             │
 *   │ get_figures       │ <──── │ figure views, course rings         │
 *   │ get_figure_camera │ <──── │ camera view, eye and aim rings     │
 *   └───────────────────┘       └────────────────────────────────────┘
 *
 * ECS RESOURCE MANAGER IMPLEMENTATION COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Thread-safe via std::mutex
 * [ ] Proper cleanup in clear_all() - closes/stops BEFORE clearing
 * [ ] No ECS anti-patterns (this is intentionally OOP bridge code)
 * [ ] Implementations in .cpp to avoid mass rebuilds
 * [ ] Header contains ONLY declarations
 * [ ] Layer dependencies checked (only depend on lower layers)
 * [ ] NO file-level static/constexpr (constants → types.hpp)
 * [ ] Filename matches convention
 * [ ] 1 File = 1 ResourceManager
 * [ ] Folder structure matches convention (src/{category}/)
 * [ ] Layer dependencies respected (no upward dependencies)
 * [ ] NO std::shared_ptr in Components - stored HERE via Flyweight Pattern
 * [ ] External resources (shared_ptr, handles) accessed via registry.ctx()
 * [ ] ResourceManager registered in on_start() via registry.ctx().emplace<>()
 * [ ] clear_all() closes resources in REVERSE dependency order
 * [ ] clear_all() called from IniSystem::on_stop() or ShutdownSystem
 */

#include "godot_host_thread_resource_manager.hpp"  // GodotHostWorker, GodotHostHandover, front_set, front_view

#include <ase/adp/godot/godot_figure_step.hpp>                  // FigureStepRing, figure_ring_drawn, figure_draw_time
#include <ase/adp/godot/godot_host_camp_view.hpp>               // VivariumCampBodyView
#include <ase/adp/godot/godot_host_figure_view.hpp>             // VivariumFigureView, VivariumFigureCameraView
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager
#include <ase/math/math.hpp>                                    // sqrt, sin, cos, acos, atan2, floor, clamp, max

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

namespace {

/** The unit quaternion of the rotation vector `x`, `y`, `z` (axis the direction, angle the length; none at 0). */
void camp_turn_quat(double x, double y, double z, float& qw, float& qx, float& qy, float& qz) {
    const float angle = ase::math::sqrt(static_cast<float>(x * x + y * y + z * z));
    if (!(angle > 0.0f)) {
        qw = 1.0f;
        qx = 0.0f;
        qy = 0.0f;
        qz = 0.0f;
        return;
    }
    const float half_sine = ase::math::sin(0.5f * angle) / angle;
    qw = ase::math::cos(0.5f * angle);
    qx = static_cast<float>(x) * half_sine;
    qy = static_cast<float>(y) * half_sine;
    qz = static_cast<float>(z) * half_sine;
}

/**
 * The turn of a camp body at the draw time `draw_s` into the rotation vector `tx`, `ty`, `tz`: the slerp between the
 * two fixed turns of `turns` (rotation vectors in x, y, z) the draw time lies between, with the share the place takes
 * between the same states. figure_ring_drawn over the numbers of the states names the earlier state and the share, so
 * the bracket is the one of the place ring; before the oldest turn the oldest stands, from the newest on the newest.
 * The ring holds at least one turn.
 */
void camp_turn_drawn(const FigureStepRing& turns, double draw_s, double& tx, double& ty, double& tz) {
    constexpr float kCampTurnNearLinear = 0.9995f;  // cosine of the half angle above which the slerp is taken linear (nlerp)
    constexpr float kCampTurnNoAngle = 1.0e-6f;     // sine of the half angle below which a quaternion carries no axis
    FigureStepRing numbered = turns;
    for (uint32_t i = 0u; i < numbered.kept; ++i) {
        numbered.states[i].x = static_cast<double>(i);
    }
    double at = 0.0;
    double unused_y = 0.0;
    double unused_z = 0.0;
    figure_ring_drawn(numbered, draw_s, at, unused_y, unused_z);
    const uint32_t newest = turns.kept - 1u;
    const float floor_at = ase::math::floor(static_cast<float>(at));
    const uint32_t earlier = floor_at < static_cast<float>(newest) ? static_cast<uint32_t>(floor_at) : newest;
    const uint32_t later = earlier < newest ? earlier + 1u : newest;
    const float share = ase::math::clamp(static_cast<float>(at - static_cast<double>(earlier)), 0.0f, 1.0f);
    const FigureStepState& a = turns.states[earlier];
    const FigureStepState& b = turns.states[later];
    float aw = 0.0f, ax = 0.0f, ay = 0.0f, az = 0.0f;
    float bw = 0.0f, bx = 0.0f, by = 0.0f, bz = 0.0f;
    camp_turn_quat(a.x, a.y, a.z, aw, ax, ay, az);
    camp_turn_quat(b.x, b.y, b.z, bw, bx, by, bz);
    float cosine = aw * bw + ax * bx + ay * by + az * bz;
    if (cosine < 0.0f) {  // the shorter way round: q and -q are the same turn
        bw = -bw;
        bx = -bx;
        by = -by;
        bz = -bz;
        cosine = -cosine;
    }
    float keep_a = 1.0f - share;
    float keep_b = share;
    if (cosine < kCampTurnNearLinear) {
        const float theta = ase::math::acos(cosine);
        const float sine = ase::math::sin(theta);
        keep_a = ase::math::sin((1.0f - share) * theta) / sine;
        keep_b = ase::math::sin(share * theta) / sine;
    }
    float qw = keep_a * aw + keep_b * bw;
    float qx = keep_a * ax + keep_b * bx;
    float qy = keep_a * ay + keep_b * by;
    float qz = keep_a * az + keep_b * bz;
    const float length = ase::math::sqrt(qw * qw + qx * qx + qy * qy + qz * qz);
    if (length > 0.0f) {
        qw /= length;
        qx /= length;
        qy /= length;
        qz /= length;
    }
    if (qw < 0.0f) {
        qw = -qw;
        qx = -qx;
        qy = -qy;
        qz = -qz;
    }
    const float half_sine = ase::math::sqrt(ase::math::max(0.0f, 1.0f - qw * qw));
    if (half_sine < kCampTurnNoAngle) {
        tx = 0.0;
        ty = 0.0;
        tz = 0.0;
        return;
    }
    const float angle = 2.0f * ase::math::acos(ase::math::clamp(qw, -1.0f, 1.0f));
    tx = static_cast<double>(qx / half_sine * angle);
    ty = static_cast<double>(qy / half_sine * angle);
    tz = static_cast<double>(qz / half_sine * angle);
}

/**
 * The course of a figure at the draw time `draw_s`: between the two fixed courses of `courses` (in x) the draw time
 * lies between, along the shorter way round, with the share the place takes between the same states. A turn about
 * the one up axis, so this is the slerp of the two turns. Before the oldest course the oldest stands, from the newest
 * on the newest. The ring holds at least one course.
 */
double figure_course_drawn(const FigureStepRing& courses, double draw_s) {
    FigureStepRing numbered = courses;
    for (uint32_t i = 0u; i < numbered.kept; ++i) {
        numbered.states[i].x = static_cast<double>(i);
    }
    double at = 0.0;
    double unused_y = 0.0;
    double unused_z = 0.0;
    figure_ring_drawn(numbered, draw_s, at, unused_y, unused_z);
    const uint32_t newest = courses.kept - 1u;
    const float floor_at = ase::math::floor(static_cast<float>(at));
    const uint32_t earlier = floor_at < static_cast<float>(newest) ? static_cast<uint32_t>(floor_at) : newest;
    const uint32_t later = earlier < newest ? earlier + 1u : newest;
    const double share = static_cast<double>(
        ase::math::clamp(static_cast<float>(at - static_cast<double>(earlier)), 0.0f, 1.0f));
    const double from = courses.states[earlier].x;
    const float span = static_cast<float>(courses.states[later].x - from);
    const double gap = static_cast<double>(ase::math::atan2(ase::math::sin(span), ase::math::cos(span)));
    return from + gap * share;
}

}  // namespace

/** Every camp part body as ingle.body.v1 showed it, read with every snapshot; empty without the port. */
const std::vector<VivariumCampBodyView>& GodotHostResourceManager::get_camp_bodies() const {
    // EVERY CAMP BODY IS HANDED TURNED AT THE DRAW TIME (PLAN_ASE_TICK T.5 point 2): the turn the slerp gives between
    // the two fixed turns the draw time lies between, the place as the port gave it (follow_camp draws the place from
    // the place ring). Turned once per draw time and kept with the set; a set without turns hands the port's views.
    const GodotHostHandover* set = front_set(worker_);
    if (set == nullptr || set->turns.empty()) {
        return front_view(worker_, camp_bodies_, &GodotHostViews::camp_bodies_);
    }
    const double draw_s = figure_draw_time(draw_clock_);
    if (!set->camp_drawn_known || set->camp_drawn_s != draw_s) {
        set->camp_drawn.assign(set->views.camp_bodies_.begin(), set->views.camp_bodies_.end());
        for (VivariumCampBodyView& body : set->camp_drawn) {
            const auto turns = set->turns.find(body.object_id);
            if (turns != set->turns.end() && turns->second.kept > 0u) {
                camp_turn_drawn(turns->second, draw_s, body.tx, body.ty, body.tz);
            }
        }
        set->camp_drawn_s = draw_s;
        set->camp_drawn_known = true;
    }
    return set->camp_drawn;
}

/**
 * The figures as the body port showed them, read with every snapshot: ase-player moves them in every
 * frame. Empty while the host offers no body port or no figure stands.
 */
const std::vector<VivariumFigureView>& GodotHostResourceManager::get_figures() const {
    // EVERY FIGURE IS HANDED AT ITS COURSE OF THE DRAW TIME (PLAN_ASE_TICK T.5 point 2): the course between the two
    // fixed courses the draw time lies between, the place as the port gave it (the scene draws the place from the
    // place ring). Turned once per draw time and kept with the set; a set without courses hands the port's views.
    const GodotHostHandover* set = front_set(worker_);
    if (set == nullptr || set->courses.empty()) {
        return front_view(worker_, figures_, &GodotHostViews::figures_);
    }
    const double draw_s = figure_draw_time(draw_clock_);
    if (!set->figures_drawn_known || set->figures_drawn_s != draw_s) {
        set->figures_drawn.assign(set->views.figures_.begin(), set->views.figures_.end());
        for (VivariumFigureView& figure : set->figures_drawn) {
            const auto courses = set->courses.find(figure.object_id);
            if (courses != set->courses.end() && courses->second.kept > 0u) {
                figure.course = figure_course_drawn(courses->second, draw_s);
            }
        }
        set->figures_drawn_s = draw_s;
        set->figures_drawn_known = true;
    }
    return set->figures_drawn;
}

/**
 * The three last fixed states of the figure `object_id`, each with the simulated time of the state it came from
 * (PLAN_ASE_TICK T.4 point 3); nullptr for a figure the host never handed with a Kinetic time.
 */
const FigureStepRing* GodotHostResourceManager::get_figure_ring(uint32_t object_id) const {
    const GodotHostHandover* set = front_set(worker_);
    const auto& rings = set != nullptr ? set->rings : figure_rings_;  // the rings came with the set the front holds
    const auto found = rings.find(object_id);
    return found == rings.end() ? nullptr : &found->second;
}

/**
 * The draw time of this frame: two fixed steps behind the simulated time of the wall clock, advanced by exactly
 * the frame time in every advance() (PLAN_ASE_TICK T.5 point 1).
 */
double GodotHostResourceManager::get_draw_time_s() const {
    return figure_draw_time(draw_clock_);
}

/** The player camera as the camera port showed it, read with every snapshot; known false in the fixed view. */
const VivariumFigureCameraView& GodotHostResourceManager::get_figure_camera() const {
    // THE CAMERA IS HANDED AT THE DRAW TIME (PLAN_ASE_TICK T.5 point 2): eye and aim linear between the two fixed
    // states the draw time lies between, the same draw time the figure it follows is drawn at; drawn once per draw
    // time and kept with the set. A set without camera rings hands the port's view.
    const GodotHostHandover* set = front_set(worker_);
    if (set == nullptr || set->camera_eyes.kept == 0u || set->camera_aims.kept == 0u ||
        !set->views.figure_camera_.known) {
        return front_view(worker_, figure_camera_, &GodotHostViews::figure_camera_);
    }
    const double draw_s = figure_draw_time(draw_clock_);
    if (!set->camera_drawn_known || set->camera_drawn_s != draw_s) {
        set->camera_drawn = set->views.figure_camera_;
        figure_ring_drawn(set->camera_eyes, draw_s, set->camera_drawn.eye_x, set->camera_drawn.eye_y,
                          set->camera_drawn.eye_z);
        figure_ring_drawn(set->camera_aims, draw_s, set->camera_drawn.aim_x, set->camera_drawn.aim_y,
                          set->camera_drawn.aim_z);
        set->camera_drawn_s = draw_s;
        set->camera_drawn_known = true;
    }
    return set->camera_drawn;
}

}  // namespace ase::adp::godot
