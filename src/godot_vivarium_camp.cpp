/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW CAMP FIRE
 *
 * @file        godot_vivarium_camp.cpp
 * @brief       VivariumView::follow_camp - the camp fire laid once through ase-pl-ingle, its bodies drawn, wood laid
 * @description PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP T.0, T.1, T.3, T.7 (usecase:5436 - kindle fire). The view computes
 *              nothing of the fire: it hands the host what the start file and the exports carry and draws what the
 *              host reports. In this order, each step once per host:
 *
 *                1. every role of camp.parts loads its export in a task of the WorkerThreadPool (godot_camp_load.hpp);
 *                2. the camp place goes out on ingle.camp.v1, measured in T.0 on the height cells of ase-terrain;
 *                3. once every load is taken, every hull corner of every make goes out on ingle.hull.v1 - ase-physics
 *                   builds the collision form from them, never the plugin and never the view;
 *                4. on a later frame every part goes out on ingle.part.v1 in the frame of the patch of camp.place;
 *                   ase-physics drops it under GRV_CONST_ACCELERATION onto the height field, tips it and lets it rest.
 *
 *              Every frame the bodies of ingle.body.v1 are drawn with the mesh of their make, placed and turned as
 *              ase-physics holds them. A keeper ase-bdi sets to laying wood (ingle.refuel.v1) gets one new log laid as
 *              a part of its own above the body he tends, once while that action stands: ase-fire never adds wood to
 *              a burning cell, the new log becomes a fuel body and a fire cell of its own where it lands.
 *
 *              A role the stage binds no file for, a part whose variant the export does not carry, a body whose make
 *              has no mesh: each is named on its own line and stays out - never drawn as a stand-in shape.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_068
 * @category    ecs/module
 * @usecase     usecase:5436 - kindle fire
 * @actor       Funken (FNKN)
 * @created     2026-11-21
 * @modified    2026-12-08
 * @version     00.00.22.00033 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_camp_load.hpp>
#include <ase/adp/godot/godot_host_camp_view.hpp>  // VivariumCampBodyView, VivariumCampRefuelView: the camp bodies and keepers this file draws
#include <ase/adp/godot/godot_figure_step.hpp>  // figure_ring_drawn: a camp body drawn between its two fixed states (PLAN_ASE_TICK T.5)
#include <ase/adp/godot/godot_vivarium_camp.hpp>
#include <ase/adp/godot/godot_vivarium_camp_hull.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/adp/godot/types.hpp>
#include <ase/math/math.hpp>  // sqrt, abs, max: the reach of a hull and the change of the ground under a body
#include <ase/kernel/kernel_types_port.hpp>  // HostRequestsMax: the room of a port queue, the corners one frame files (B1467)

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/variant/basis.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <cmath>
#include <cstdint>
#include <iterator>
#include <string>
#include <unordered_set>

namespace ase::adp::godot {

namespace {

constexpr const char* kCampLogRole = "camp.log";    // the role of the logs a keeper lays (ingle.refuel.v1, T.7)
constexpr const char* kCampRootName = "Camp";        // the node the camp bodies are drawn under
constexpr const char* kCampBodyName = "CampBody_";   // the prefix of a body node, followed by its entity id
constexpr uint32_t kCampKeeperShift = 32u;           // keeper << 32 | body: one key per keeper and the body he tends
constexpr double kCampStandMoveM = 0.0002;           // a body whose place moved further than this, metres, writes its stand line again (vivarium_camp_geometry.py)
constexpr int kCampStandPlaceDigits = 4;             // decimals of the place in the stand line, metres
constexpr int kCampStandTurnDigits = 5;              // decimals of the rotation vector and of the ground in the stand line

using ase::kernel::HostStatus;

/** The make of `role` and `variant` among the taken loads; nullptr when the export carries no such node. */
const CampMake* find_make(const VivariumCampState& camp, const std::string& role, uint32_t variant) {
    const auto load = camp.loads.find(role);
    if (load == camp.loads.end()) {
        return nullptr;
    }
    for (const CampMake& make : load->second.makes) {
        if (make.variant == variant) {
            return &make;
        }
    }
    return nullptr;
}

/** The turn of a rotation vector: its direction the axis, its length the angle in radians; none at length 0. */
::godot::Basis turn_of(const VivariumCampBodyView& body) {
    const ::godot::Vector3 turn(static_cast<float>(body.tx), static_cast<float>(body.ty), static_cast<float>(body.tz));
    const float angle = turn.length();
    if (!(angle > 0.0f)) {
        return ::godot::Basis();
    }
    return ::godot::Basis(turn / angle, angle);
}

// metres from the centre of mass of a make to its farthest hull corner: the arm a turn moves its end on
double hull_reach(const CampMake& make) {
    float reach = 0.0f;
    for (size_t i = 0u; i + 2u < make.hull.size(); i += 3u) {
        const float east = static_cast<float>(make.hull[i]);
        const float up = static_cast<float>(make.hull[i + 1u]);
        const float north = static_cast<float>(make.hull[i + 2u]);
        reach = ase::math::max(reach, ase::math::sqrt(east * east + up * up + north * north));
    }
    return static_cast<double>(reach);
}

// whether the ground of a body changed since its last stand line: measured for the first time, lost, or moved
// further than kCampStandMoveM; NaN stands for not measured
bool camp_low_changed(double before, double now) {
    const bool had = std::isfinite(before);
    const bool has = std::isfinite(now);
    return had != has || (had && ase::math::abs(now - before) > kCampStandMoveM);
}

}  // namespace

void restart_camp(VivariumCampState& camp) {
    camp.camp_laid = false;
    camp.hulls_filed = false;
    camp.hulls_taken = 0u;
    camp.hulls_refused = 0u;
    camp.parts_filed = false;
    camp.refuels_laid.clear();
    camp.next_log = 0u;
    camp.wait_frames = 0u;
    camp.wait_bodies = 0u;
    for (auto& [body, node] : camp.drawn) {
        if (node != nullptr) {
            node->queue_free();
        }
    }
    camp.drawn.clear();
    camp.framed.clear();
    camp.stood.clear();
    camp.stood_low.clear();
    for (auto& [cell, flame] : camp.flames) {
        if (flame != nullptr) {
            flame->queue_free();
        }
    }
    camp.flames.clear();
    camp.flame_noted.clear();
}

void end_camp(VivariumCampState& camp) {
    for (auto& [role, load] : camp.loads) {
        end_camp_load(load);
    }
    // Every mesh a taken load handed on and the flame material go here too, while the rendering server still
    // stands: held until ~VivariumView, their last unreference freed a resource on a server Godot had already torn
    // down: Godot aborted with SIGABRT in memdelete<Mesh> under the map of CampRoleLoad in ~VivariumView
    // (avt-gdunit-window of 2026-12-04 04:00, core dump 04:01:00, register F1582 and B1770)
    camp.meshes.clear();
    camp.flame_material.unref();
}

void VivariumView::follow_camp() {
    if (!configured_ || scene_state_.scene_ == nullptr) {
        return;
    }
    // 1. THE EXPORTS: every role of camp.parts and the logs of a refuel, each in a task of its own.
    if (!camp_.loads_started) {
        camp_.loads_started = true;
        std::unordered_set<std::string> roles{kCampLogRole};
        for (const VivariumCampPartSpec& part : start_.camp_parts) {
            roles.insert(part.role);
        }
        for (const std::string& role : roles) {
            CampRoleLoad& load = camp_.loads[role];
            load.role = role;
            const auto name = scene_state_.asset_roles_.find(role);
            const auto file = name != scene_state_.asset_roles_.end() ? scene_state_.assets_.files.find(name->second) : scene_state_.assets_.files.end();
            if (file == scene_state_.assets_.files.end()) {
                note("camp role " + text_of(role) + " bound to no file");
                continue;
            }
            load.file = file->second;
            start_camp_load(load, scene_state_.asset_root_);
        }
    }
    bool loading = false;
    for (auto& [role, load] : camp_.loads) {
        if (take_camp_load(load)) {
            for (const CampMake& make : load.makes) {
                camp_.meshes[make.make] = make.mesh;
                camp_.reach[make.make] = hull_reach(make);
            }
            note("camp role " + text_of(role) + " makes=" + ::godot::String::num_uint64(load.makes.size()) +
                 " refused=" + ::godot::String::num_uint64(load.refused) +
                 (load.refusal.empty() ? ::godot::String() : " first=" + text_of(load.refusal)));
        }
        loading = loading || load.task >= 0;
    }
    if (!resources_.running() || !resources_.camp_offered()) {
        return;
    }
    // 2. THE PLACE (T.0), once per host.
    if (!camp_.camp_laid) {
        camp_.camp_laid = true;
        const HostStatus laid = resources_.lay_camp(start_.camp_place, start_.camp_x, start_.camp_z);
        note("camp lay place=" + ::godot::String::num_uint64(start_.camp_place) + " x=" +
             ::godot::String::num(start_.camp_x, 3) + " z=" + ::godot::String::num(start_.camp_z, 3) +
             " result=" + GodotHostResourceManager::status_name(laid));
    }
    if (loading) {
        return;
    }
    // 3. THE HULLS (T.1): every corner of every make, before the first part of it. The request queue of the port holds
    // HostRequestsMax corners, fewer than the camp carries, and empties once per host tick (IngleHostHullSystem). A
    // frame files only the corners the queue holds (camp_hull_frame, register B1467: filing until the port refused
    // one wrote a sure refusal and its CAPACITY_REACHED in every frame); the corners go on from the first one it did not
    // take, on the next frame, until every corner stands. The window assumes an empty queue, and only a host tick
    // empties it: advance runs a frame with 0 or 1 tick, so a frame without a tick since the last filing files nothing
    // (camp_hull_due; the run 2026-12-01 21:38 wrote 14 full spells, 168 CAPACITY_REACHED lines, each a frame that met
    // the queue its previous frame had filled). A part goes out only after that - IngleHostPartSystem files no body
    // for a make whose corners are short.
    if (!camp_.hulls_filed && !camp_hull_due(camp_.hulls_taken, camp_.hulls_tick, resources_.tick_count())) {
        return;
    }
    if (!camp_.hulls_filed) {
        camp_.hulls_tick = resources_.tick_count();
        uint64_t total = 0u;
        for (const auto& [role, load] : camp_.loads) {
            for (const CampMake& make : load.makes) {
                total += make.hull.size() / 3u;
            }
        }
        const CampHullFrame frame = camp_hull_frame(camp_.hulls_taken, total, ase::kernel::HostRequestsMax);
        uint64_t index = 0u;
        uint64_t refused = 0u;
        bool full = false;
        // A make goes into the frame whole (camp_hull_make_fits, register F1446): one that would cross the end of the
        // frame waits for the next one, and every make after it with it, so the corners keep their order.
        bool cut = false;
        for (const auto& [role, load] : camp_.loads) {
            for (const CampMake& make : load.makes) {
                if (index >= frame.begin && index < frame.end &&
                    !camp_hull_make_fits(frame, index, make.hull.size() / 3u)) {
                    cut = true;
                }
                for (size_t i = 0u; i + 2u < make.hull.size(); i += 3u, ++index) {
                    if (full || cut || index < frame.begin || index >= frame.end) {
                        continue;  // taken earlier, beyond this frame, cut at a make, or the queue is full
                    }
                    const HostStatus status = resources_.file_hull(static_cast<uint32_t>(i / 3u), make.make,
                                                                   make.hull[i], make.hull[i + 1u], make.hull[i + 2u]);
                    if (status == ase::kernel::HostStatusCapacity) {
                        full = true;  // the port takes the rest after the host tick drained it
                        continue;
                    }
                    refused += status == ase::kernel::HostStatusOk ? 0u : 1u;
                    camp_.hulls_taken = index + 1u;
                }
            }
        }
        camp_.hulls_refused += refused;
        if (refused > 0u) {
            note("camp hulls refused=" + ::godot::String::num_uint64(refused) + " (not a full queue)");
        }
        if (full || cut || !frame.last) {
            return;
        }
        camp_.hulls_filed = true;
        note("camp hulls filed=" + ::godot::String::num_uint64(total - camp_.hulls_refused) + " of " +
             ::godot::String::num_uint64(total) + " refused=" + ::godot::String::num_uint64(camp_.hulls_refused));
        return;
    }
    // 4. THE PARTS (T.3): in the frame of the patch of camp.place, each once, laid in its turn as the pyramid of
    //    camp.parts names it; ase-physics lets them settle.
    //    The frame stands once ase-terrain levelled the patch (VivariumPatchView::y, NaN before): a part laid before
    //    it lies on the unlevelled bed, locks the tiles of its footprint, and the levelling of the bed is refused for
    //    good (FloraFlatJdgCalcSystem "36 of 36 tile(s) locked", VM100 2026-12-02) - the bed then never gets its
    //    height, the camp never its frame and the camera never its focus, so the start screen holds at the scene.
    const VivariumPatchView* patch = resources_.get_patch_at(start_.camp_place);
    const bool framed = patch != nullptr && std::isfinite(patch->x) && std::isfinite(patch->y) &&
                        std::isfinite(patch->z);
    if (!camp_.parts_filed && framed) {
        camp_.parts_filed = true;
        for (const VivariumCampPartSpec& part : start_.camp_parts) {
            const CampMake* make = find_make(camp_, part.role, part.variant);
            if (make == nullptr) {
                note("camp part " + text_of(part.role) + "." + ::godot::String::num_uint64(part.variant) +
                     " has no make in its export");
                continue;
            }
            const HostStatus status =
                resources_.file_part(patch->object_id, part.east, part.north, part.drop, part.fall, make->mass_kg,
                                     make->make, make->roughness_m, part.tx, part.ty, part.tz, part.fuel);
            note("camp part " + text_of(make->name) + " east=" + ::godot::String::num(part.east, 3) + " north=" +
                 ::godot::String::num(part.north, 3) + " result=" + GodotHostResourceManager::status_name(status));
        }
    }
    // THE BODIES: placed and turned as ase-physics holds them, in the frame of their patch.
    if (camp_.root == nullptr) {
        camp_.root = memnew(::godot::Node3D);
        camp_.root->set_name(kCampRootName);
        scene_state_.scene_->add_child(camp_.root);
    }
    // THE PICTURE: a body counts as framed when its place lies in the frustum of the camera that draws the frame,
    // the same measure as the figure (take_figure_pose); the line is written when the body enters or leaves it,
    // so the acceptance judges each shot from the lines of the same frame, never from a body merely drawn.
    const ::godot::Camera3D* eye = node_->get_viewport() != nullptr ? node_->get_viewport()->get_camera_3d() : nullptr;
    std::unordered_set<uint32_t> seen;
    uint32_t waiting = 0u;               // bodies of this frame without a measured place (B1633)
    uint32_t waiting_body = 0u;          // the last of them, written whole into the line
    uint32_t waiting_patch = 0u;
    double waiting_frame_y = 0.0;        // the height its patch carries: NaN until ase-terrain levelled the disc
    double waiting_body_y = 0.0;
    uint32_t drawn_now = 0u;             // bodies this frame drew as a new node (F1909: one line over them)
    uint64_t drawn_last = 0u;            // the last of them, named whole in that line
    uint64_t drawn_last_make = 0u;
    for (const VivariumCampBodyView& body : resources_.get_camp_bodies()) {
        const VivariumPatchView* frame = resources_.get_patch(body.patch);
        const auto mesh = camp_.meshes.find(body.make);
        if (frame == nullptr || mesh == camp_.meshes.end() || mesh->second.is_null()) {
            continue;
        }
        // THE FRAME STANDS ONCE ITS PLACE IS MEASURED. The patch port files y only after ase-terrain levelled the
        // disc and leaves it NaN until then (VivariumPatchView::y), and a body laid in a frame without a height
        // has no place in the world: Godot refuses every transform that is not finite and names each refusal in
        // the log (VM100 v00.94.40.04740, 2026-12-02: 749765 lines of instance_set_transform !v.is_finite() in one
        // run, gdb probe nan_transform_gdb_1202.py on follow_camp). The body waits unseen, as an unmeasured value
        // is drawn as nothing; its flame takes its place from the node and waits with it (follow_camp_flames).
        // The turn belongs to the same transform: a rotation vector of infinite length makes turn_of's basis NaN.
        if (!std::isfinite(frame->x) || !std::isfinite(frame->y) || !std::isfinite(frame->z) ||
            !std::isfinite(body.x) || !std::isfinite(body.y) || !std::isfinite(body.z) || std::isinf(body.tx) ||
            std::isinf(body.ty) || std::isinf(body.tz)) {
            waiting += 1u;
            waiting_body = body.object_id;
            waiting_patch = body.patch;
            waiting_frame_y = frame->y;
            waiting_body_y = body.y;
            continue;
        }
        seen.insert(body.object_id);
        ::godot::MeshInstance3D*& node = camp_.drawn[body.object_id];
        if (node == nullptr) {
            node = memnew(::godot::MeshInstance3D);
            node->set_name(::godot::String(kCampBodyName) + ::godot::String::num_uint64(body.object_id));
            node->set_mesh(mesh->second);
            camp_.root->add_child(node);
            drawn_now += 1u;
            drawn_last = body.object_id;
            drawn_last_make = body.make;
        }
        // THE BODY IS DRAWN BETWEEN ITS TWO FIXED STATES (PLAN_ASE_TICK T.5 point 2): the place at the draw time of this
        // frame, the linear interpolation of the two states of its ring the draw time lies between; a body the host
        // never handed with a Kinetic time stands at the place of the port.
        double drawn_x = body.x;
        double drawn_y = body.y;
        double drawn_z = body.z;
        if (const FigureStepRing* ring = resources_.get_figure_ring(body.object_id)) {
            figure_ring_drawn(*ring, resources_.get_draw_time_s(), drawn_x, drawn_y, drawn_z);
        }
        const ::godot::Vector3 origin(static_cast<float>(frame->x + drawn_x), static_cast<float>(frame->y + drawn_y),
                                      static_cast<float>(frame->z + drawn_z));
        node->set_transform(::godot::Transform3D(turn_of(body), origin));
        const bool inside = eye != nullptr && eye->is_position_in_frustum(origin);
        const auto noted = camp_.framed.find(body.object_id);
        if (noted == camp_.framed.end() || noted->second != inside) {
            camp_.framed[body.object_id] = inside;
            // the place in the frame of the patch, as ase-physics holds it: beside the east and north of the part
            // (`camp part ... east= north=`) it shows whether a body rests where it was laid or left the ring
            note("camp body " + ::godot::String::num_uint64(body.object_id) + " framed " + (inside ? "1" : "0") +
                 " make " + ::godot::String::num_uint64(body.make) + " east=" + ::godot::String::num(body.x, 3) +
                 " up=" + ::godot::String::num(body.y, 3) + " north=" + ::godot::String::num(body.z, 3));
        }
        // THE STAND OF A BODY AS ase-physics HOLDS IT (register B5271): place and turn in the frame of the patch and the
        // height of the lowest hull corner over the ground under it (HUB_PHYS_BODY_LOW, nan until measured), written
        // when the body is first placed and again whenever its place moved further than kCampStandMoveM, its turn
        // moved its farthest hull corner further than that, or its ground was measured, lost or changed by more:
        // a body that rests writes no further line, one that slides, tips or sinks writes the line that shows it
        const ::godot::Transform3D pose(turn_of(body), ::godot::Vector3(static_cast<float>(body.x),
                                                                      static_cast<float>(body.y),
                                                                      static_cast<float>(body.z)));
        const auto stood = camp_.stood.find(body.object_id);
        const auto stood_low = camp_.stood_low.find(body.object_id);
        const auto reach = camp_.reach.find(body.make);
        const double arm = reach == camp_.reach.end() ? 0.0 : reach->second;
        const bool first = stood == camp_.stood.end() || stood_low == camp_.stood_low.end();
        const bool moved = !first && stood->second.origin.distance_to(pose.origin) > kCampStandMoveM;
        const bool tipped = !first && static_cast<double>(stood->second.basis.get_rotation_quaternion().angle_to(
                                          pose.basis.get_rotation_quaternion())) * arm > kCampStandMoveM;
        const bool grounded = !first && camp_low_changed(stood_low->second, body.low);
        if (first || moved || tipped || grounded) {
            camp_.stood[body.object_id] = pose;
            camp_.stood_low[body.object_id] = body.low;
            note("camp stand " + ::godot::String::num_uint64(body.object_id) + " make " +
                 ::godot::String::num_uint64(body.make) + " east=" + ::godot::String::num(body.x, kCampStandPlaceDigits) +
                 " up=" + ::godot::String::num(body.y, kCampStandPlaceDigits) +
                 " north=" + ::godot::String::num(body.z, kCampStandPlaceDigits) +
                 " tx=" + ::godot::String::num(body.tx, kCampStandTurnDigits) +
                 " ty=" + ::godot::String::num(body.ty, kCampStandTurnDigits) +
                 " tz=" + ::godot::String::num(body.tz, kCampStandTurnDigits) +
                 " low=" + ::godot::String::num(body.low, kCampStandTurnDigits));
        }
    }
    // THE NEW NODES AS ONE LINE OVER THEM (F1909, INST_ASE_LOG 6.2): a frame that drew bodies for the first time names
    // how many of how many and the last of them whole; a frame that drew none writes nothing.
    if (drawn_now > 0u) {
        note("camp bodies drawn: " + ::godot::String::num_uint64(drawn_now) + " new of " +
             ::godot::String::num_uint64(resources_.get_camp_bodies().size()) + "; last body " +
             ::godot::String::num_uint64(drawn_last) + " make " + ::godot::String::num_uint64(drawn_last_make));
    }
    // THE WAIT AS A LINE AT ITS EDGES (register B1633): one line when bodies begin to wait for a measured place,
    // one when their number changes, one when the last of them is placed; the frames between are counted in
    // VivariumCampState. The line names the height of the patch, the measuring point of the cause.
    const CampWaitLine wait = camp_wait_step(camp_.wait_frames, camp_.wait_bodies, waiting);
    if (wait.begins || wait.changes) {
        note("camp bodies wait for a measured place: " + ::godot::String::num_uint64(waiting) + " of " +
             ::godot::String::num_uint64(resources_.get_camp_bodies().size()) + " (before " +
             ::godot::String::num_uint64(wait.last) + ", frame " + ::godot::String::num_uint64(wait.frames) +
             "); last body " + ::godot::String::num_uint64(waiting_body) + " patch " +
             ::godot::String::num_uint64(waiting_patch) + " patch_y=" + ::godot::String::num(waiting_frame_y, 3) +
             " body_up=" + ::godot::String::num(waiting_body_y, 3));
    }
    if (wait.ends) {
        note("camp bodies placed after waiting " + ::godot::String::num_uint64(wait.frames) + " frame(s), " +
             ::godot::String::num_uint64(wait.last) + " waited in the last of them");
    }
    for (auto drawn = camp_.drawn.begin(); drawn != camp_.drawn.end();) {
        if (seen.count(drawn->first) == 0u) {
            if (drawn->second != nullptr) {
                drawn->second->queue_free();
            }
            camp_.framed.erase(drawn->first);
            drawn = camp_.drawn.erase(drawn);
        } else {
            ++drawn;
        }
    }
    // THE FLAME: over every body ase-fire burns, shaped from the cell the owner holds (godot_vivarium_camp_flame.cpp)
    std::vector<::godot::String> flame_lines;
    follow_camp_flames(camp_, resources_.get_survival_fires(), eye, flame_lines);
    for (const ::godot::String& line : flame_lines) {
        note(line);
    }
    // THE WOOD (T.7): one new log above the body a keeper tends, once while his action stands.
    const auto& logs = camp_.loads[kCampLogRole].makes;
    const VivariumCampPartSpec* log_spec = nullptr;
    for (const VivariumCampPartSpec& part : start_.camp_parts) {
        if (part.role == kCampLogRole && log_spec == nullptr) {
            log_spec = &part;
        }
    }
    std::unordered_set<uint64_t> standing;
    for (const VivariumCampRefuelView& refuel : resources_.get_camp_refuels()) {
        const uint64_t key = (static_cast<uint64_t>(refuel.keeper) << kCampKeeperShift) | refuel.body;
        standing.insert(key);
        if (camp_.refuels_laid.count(key) != 0u) {
            continue;
        }
        const VivariumCampBodyView* target = nullptr;
        for (const VivariumCampBodyView& body : resources_.get_camp_bodies()) {
            if (body.object_id == refuel.body) {
                target = &body;
            }
        }
        if (target == nullptr) {
            continue;  // ingle.body.v1 shows the body on a later frame
        }
        camp_.refuels_laid.insert(key);
        if (logs.empty() || log_spec == nullptr) {
            note("camp refuel keeper=" + ::godot::String::num_uint64(refuel.keeper) + " has no log to lay");
            continue;
        }
        const CampMake& log = logs[camp_.next_log % logs.size()];
        camp_.next_log += 1u;
        // The new log is laid as the first log of camp.parts lies, leaning into the fire in its turn, its centre of
        // mass that log's height above the tended body; ase-physics lets it settle on the pile.
        const HostStatus status =
            resources_.file_part(target->patch, target->x, target->z, target->y + log_spec->drop, log_spec->fall,
                                 log.mass_kg, log.make, log.roughness_m, log_spec->tx, log_spec->ty, log_spec->tz,
                                 true);
        note("camp refuel keeper=" + ::godot::String::num_uint64(refuel.keeper) + " body=" +
             ::godot::String::num_uint64(refuel.body) + " log=" + text_of(log.name) +
             " result=" + GodotHostResourceManager::status_name(status));
    }
    for (auto laid = camp_.refuels_laid.begin(); laid != camp_.refuels_laid.end();) {
        laid = standing.count(*laid) == 0u ? camp_.refuels_laid.erase(laid) : std::next(laid);
    }
}

}  // namespace ase::adp::godot
