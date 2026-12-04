/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW BED
 *
 * @file        godot_vivarium_bed.cpp
 * @brief       VivariumView - Cauce: the bed mode, the ground under the finger and the bed the player lays
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.8, operator order of 2026-10-25 (shape the stream bed
 *              to fit): the player shapes the ground with the mouse or the finger. In
 *              the bed mode the first tap on the ground marks where a bed starts, the second where it
 *              ends, and the bed goes to the host as one more brook, the lay request the configured
 *              brooks take at the start: the width, depth, base flow and catchment of the first configured
 *              brook, the two ends the player's. ase-terrain carves it, ase-hydro lets its water run, and
 *              the view shows the new ground once the terrain port carries it - never an optimistic shape.
 *              The ground shader marks the bed like a configured one (fill_ground). The tap that leads
 *              here is godot_vivarium_input.cpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_015
 * @category    ecs/module
 * @usecase     usecase:5939 - adapt area terrain
 * @actor       Game Areal Plate (AREAL)
 * @created     2026-10-25
 * @modified    2026-11-29
 * @version     00.00.22.00023 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_pick.hpp>
#include <ase/adp/godot/types.hpp>
#include <ase/kernel/kernel_types_port.hpp>

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <cstdint>

namespace ase::adp::godot {

using ase::kernel::HostStatus;

bool VivariumView::can_bed() const {
    // A running host, a scene to tap into, a configured brook whose width and water the bed takes, and the skin the
    // tap is picked on (pick_ground, pick_raster).
    return resources_.running() && failure_text_.is_empty() && scene_state_.scene_ != nullptr && !start_.brooks.empty() &&
           resources_.get_ground_raster().holds_tiles(0u);
}

void VivariumView::toggle_bedding() {
    if (!scene_state_.bedding_ && !can_bed()) {
        note("bed mode result=disabled");
        return;
    }
    scene_state_.bedding_ = !scene_state_.bedding_;
    scene_state_.bed_started_ = false;
    // one mode at a time: a tap in the scene either cuts, lays a bed or levels a disc
    scene_state_.pruning_ = false;
    scene_state_.flattening_ = false;
    note(::godot::String("bed mode ") + (scene_state_.bedding_ ? "on" : "off"));
    node_->queue_redraw();
}

bool VivariumView::pick_ground(const ::godot::Vector2& at, float& x, float& z, float& nearest_px) const {
    // THE GROUND UNDER THE FINGER (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 5). The ray of the current camera
    // through the finger walks over the heights of the ground skin (pick_raster on the window store, the same bytes
    // the skin texture carries) up to the far plane; the first place it passes below the ground is hit. The view
    // computes no height of its own and reads no mesh. nearest_px is how far the hit projects from the finger, -1
    // on a miss.
    nearest_px = -1.0f;
    if (scene_state_.scene_ == nullptr) {
        return false;
    }
    ::godot::Camera3D* camera = node_->get_viewport()->get_camera_3d();
    if (camera == nullptr) {
        return false;
    }
    const ::godot::Vector3 origin = camera->project_ray_origin(at);
    const ::godot::Vector3 toward = camera->project_ray_normal(at);
    GodotGrndRstRay ray;
    ray.origin_x = origin.x;
    ray.origin_y = origin.y;
    ray.origin_z = origin.z;
    ray.toward_x = toward.x;
    ray.toward_y = toward.y;
    ray.toward_z = toward.z;
    ray.reach_m = camera->get_far();
    GodotGrndRstHit hit;
    if (!pick_raster(resources_.get_ground_raster(), ray, hit)) {
        return false;
    }
    const ::godot::Vector3 place(static_cast<float>(hit.x), static_cast<float>(hit.y), static_cast<float>(hit.z));
    nearest_px = camera->unproject_position(place).distance_to(at);
    x = static_cast<float>(hit.x);
    z = static_cast<float>(hit.z);
    return true;
}

bool VivariumView::bed(const ::godot::Vector2& at) {
    float x = 0.0f;
    float z = 0.0f;
    float nearest_px = -1.0f;
    if (!pick_ground(at, x, z, nearest_px)) {
        note("bed at " + ::godot::String::num(at.x, 0) + "," + ::godot::String::num(at.y, 0) +
             " result=none nearest_px=" + ::godot::String::num(nearest_px, 1));
        return false;
    }
    if (!scene_state_.bed_started_) {
        scene_state_.bed_started_ = true;
        scene_state_.bed_x_ = x;
        scene_state_.bed_z_ = z;
        note("bed start x=" + ::godot::String::num(x, 2) + " z=" + ::godot::String::num(z, 2));
        node_->queue_redraw();
        return false;  // the first tap only marks where the bed starts: nothing laid, no toast (applyTerr's bedA)
    }
    scene_state_.bed_started_ = false;
    // the bed of the player: the two ends tapped, width, depth and water of the first configured brook
    VivariumBrookSpec brook = start_.brooks.front();
    brook.x = scene_state_.bed_x_;
    brook.z = scene_state_.bed_z_;
    brook.end_x = x;
    brook.end_z = z;
    const HostStatus status = resources_.lay_brook(brook);
    if (status == ase::kernel::HostStatusOk) {
        scene_state_.player_beds_.push_back(brook);
    }
    note("bed lay from x=" + ::godot::String::num(brook.x, 2) + " z=" + ::godot::String::num(brook.z, 2) +
         " to x=" + ::godot::String::num(brook.end_x, 2) + " z=" + ::godot::String::num(brook.end_z, 2) +
         " result=" + GodotHostResourceManager::status_name(status));
    node_->queue_redraw();
    return status == ase::kernel::HostStatusOk;  // LEITO ABERTO only once the port laid the bed
}

}  // namespace ase::adp::godot
