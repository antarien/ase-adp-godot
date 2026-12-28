/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_figure_resource_manager.cpp
 * @brief       GodotHostResourceManager figure reads - the body, camera, gear, boundary, stand and code ports
 * @description The record readers of the figure ports and GodotHostResourceManager::read_figures, which reads every
 *              snapshot the figures of ase-pl-avatar, puts each fixed state of a figure and of a camp body into its
 *              ring, and reads the player camera, the gear, the bumps, the stands and the codes. They stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291) lays them
 *              here, every name, signature and body unchanged.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-26
 * @modified    2026-12-26
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   read_snapshot()              Figure ports (ase-pl-avatar)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ figures_       │ <─────── │ body, camera, gear                 │
 *   │ figure_rings_  │ <─────── │ boundary, stand, code              │
 *   └────────────────┘          └────────────────────────────────────┘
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

#include "godot_host_figure_resource_manager.hpp"
#include "godot_host_read_resource_manager.hpp"
#include "godot_host_thread_resource_manager.hpp"  // GodotHostWorker: the rings handed with every set

#include <ase/adp/godot/godot_figure_step.hpp>   // FigureStepRing, figure_ring_push
#include <ase/adp/godot/godot_host_record.hpp>   // record_value
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/port/record/types.hpp>   // GODOT_KEY_X, GODOT_KEY_Y, GODOT_KEY_Z
#include <ase/math/math.hpp>                     // ase::math::abs

#include <cmath>
#include <cstdint>
#include <unordered_map>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostRecord;

/**
 * A record value as a whole id of 32 bits; false for a value that is missing, negative, broken or too large.
 * whole() of godot_host_record.cpp compares in float and cannot tell two hash ids above 2^24 apart.
 */
bool figure_id_of(double value, uint32_t& out) {
    if (!std::isfinite(value) || value < 0.0 || value > kFigureIdMax ||
        static_cast<double>(static_cast<uint32_t>(value)) != value) {
        return false;
    }
    out = static_cast<uint32_t>(value);
    return true;
}

/**
 * One gear record as a piece view (07.10). false for a record that misses one of its three values or carries one
 * that is no whole id: the gear port writes bearer, slot and kind of every piece (AvatarHostGearExptSystem). A
 * vessel adds water_l (07.14): a record without it is no vessel, one with a negative or endless value is broken.
 * A vessel also carries mm_per_l, the column one of its litres lays in its bearer's hand (N0517); missing it
 * stays 0 (the owner has not laid it yet), a negative or endless one breaks the record. A piece of food carries
 * spoil, the share ase-entropy has rotted (EXT_2 row 19g): a record without it is no food, one outside 0 to 1 is broken.
 * Every other piece with a condition carries wear, the share ase-equipment has abraded (N0643): without it the piece
 * has no condition, outside 0 to 1 the record is broken. piece is the id the host gave the piece when it asked for it
 * (N0644): without it the host named none and it stays 0, a value that is no whole id above 0 breaks the record.
 */
bool figure_gear_of(const KernelHostRecord& record, VivariumFigureGearView& out) {
    out = VivariumFigureGearView{};
    out.object_id = record.object_id;
    if (!figure_id_of(record_value(record, kFigureKeyBearer), out.bearer) ||
        !figure_id_of(record_value(record, kFigureKeySlot), out.slot) ||
        !figure_id_of(record_value(record, kFigureKeyKind), out.kind)) {
        return false;
    }
    const double wear = record_value(record, kFigureKeyWear);
    if (!std::isnan(wear)) {
        if (!(wear >= 0.0 && wear <= 1.0)) {
            return false;
        }
        out.worn = true;
        out.wear = wear;
    }
    const double piece = record_value(record, kFigureKeyPiece);
    if (!std::isnan(piece) && (!figure_id_of(piece, out.piece) || out.piece == 0u)) {
        return false;
    }
    const double spoil = record_value(record, kFigureKeySpoil);
    if (!std::isnan(spoil)) {
        if (!(spoil >= 0.0 && spoil <= 1.0)) {
            return false;
        }
        out.food = true;
        out.spoil = spoil;
    }
    const double water = record_value(record, kFigureKeyWater);
    if (std::isnan(water)) {
        return true;
    }
    if (!std::isfinite(water) || water < 0.0) {
        return false;
    }
    out.vessel = true;
    out.water_l = water;
    const double pour = record_value(record, kFigureKeyPour);
    if (std::isnan(pour)) {
        return true;
    }
    if (!std::isfinite(pour) || pour < 0.0) {
        return false;
    }
    out.mm_per_l = pour;
    return true;
}

/**
 * The one code record as the code view (usecase:101611). false for a record that misses one of its eight values or
 * carries one that is not finite: the code port writes all eight every pass (AvatarHostCodeExptSystem).
 */
bool figure_code_of(const KernelHostRecord& record, VivariumFigureCodeView& out) {
    out = VivariumFigureCodeView{};
    const double values[] = {record_value(record, kFigureKeyGaitStnd), record_value(record, kFigureKeyGaitWalk),
                             record_value(record, kFigureKeyGaitRun),  record_value(record, kFigureKeyGaitRush),
                             record_value(record, kFigureKeySoulAipc), record_value(record, kFigureKeySoulSspc),
                             record_value(record, kFigureKeyCamFixed), record_value(record, kFigureKeyCamPlayer)};
    for (const double value : values) {
        if (!std::isfinite(value)) {
            return false;
        }
    }
    out.gait_stand = values[0];
    out.gait_walk = values[1];
    out.gait_run = values[2];
    out.soul_ai = values[4];
    out.soul_player = values[5];
    out.cam_fixed = values[6];
    out.cam_player = values[7];
    out.known = true;
    return true;
}

/**
 * One boundary record as a bump view (07.13, usecase:101612). false for a record that misses one of its five values,
 * carries one that is not finite, a normal that is no unit share of an edge or a count that is no whole id: the
 * boundary port writes all five of every bumping body (AvatarHostBndyExptSystem).
 */
bool figure_bump_of(const KernelHostRecord& record, VivariumFigureBumpView& out) {
    out = VivariumFigureBumpView{};
    out.object_id = record.object_id;
    out.normal_x = record_value(record, kFigureKeyNormalX);
    out.normal_z = record_value(record, kFigureKeyNormalZ);
    out.touch_x = record_value(record, kFigureKeyTouchX);
    out.touch_z = record_value(record, kFigureKeyTouchZ);
    if (!std::isfinite(out.normal_x) || !std::isfinite(out.normal_z) || !std::isfinite(out.touch_x) ||
        !std::isfinite(out.touch_z) || ase::math::abs(out.normal_x) > 1.0 || ase::math::abs(out.normal_z) > 1.0) {
        return false;
    }
    return figure_id_of(record_value(record, kFigureKeyBumps), out.bumps);
}

/** One stand record as a stand view; false for a record whose ground is neither 0 nor 1 or whose fall is not finite. */
bool figure_stand_of(const KernelHostRecord& record, VivariumFigureStandView& out) {
    out = VivariumFigureStandView{};
    out.object_id = record.object_id;
    const double ground = record_value(record, kFigureKeyGround);
    out.fall = record_value(record, kFigureKeyFall);
    if ((ground != 0.0 && ground != 1.0) || !std::isfinite(out.fall)) {
        return false;
    }
    out.ground = ground == 1.0;
    return true;
}

/**
 * One body record as a figure view. false for a record that misses a value or carries one that is not finite:
 * the body port writes all twelve values of every figure (AvatarHostBodyExptSystem), the three detail bands last.
 */
bool figure_view_of(const KernelHostRecord& record, VivariumFigureView& out) {
    out = VivariumFigureView{};
    out.object_id = record.object_id;
    const double values[] = {record_value(record, GODOT_KEY_X),        record_value(record, GODOT_KEY_Z),
                             record_value(record, GODOT_KEY_Y),        record_value(record, kFigureKeyCourse),
                             record_value(record, kFigureKeyVelX),     record_value(record, kFigureKeyVelY),
                             record_value(record, kFigureKeyGait),     record_value(record, kFigureKeySoul),
                             record_value(record, kFigureKeyCamera),   record_value(record, kFigureKeyLodNear),
                             record_value(record, kFigureKeyLodMid),   record_value(record, kFigureKeyLodFar)};
    for (const double value : values) {
        if (!std::isfinite(value)) {
            return false;
        }
    }
    out.x = values[0];
    out.y = values[1];  // the plugin's height axis
    out.z = values[2];  // the plugin's second horizontal axis
    out.course = values[3];
    out.vel_x = values[4];
    out.vel_z = values[5];
    out.gait = values[6];
    out.soul = values[7];
    out.camera = values[8];
    out.lod_near = values[9];
    out.lod_mid = values[10];
    out.lod_far = values[11];
    return true;
}

/** One camera record as the player camera view; false for a record that misses a value or carries one not finite. */
bool figure_camera_of(const KernelHostRecord& record, VivariumFigureCameraView& out) {
    out = VivariumFigureCameraView{};
    out.figure = record.object_id;
    const double values[] = {record_value(record, kFigureKeyEyeX), record_value(record, kFigureKeyEyeZ),
                             record_value(record, kFigureKeyEyeY), record_value(record, kFigureKeyAimX),
                             record_value(record, kFigureKeyAimZ), record_value(record, kFigureKeyAimY),
                             record_value(record, kFigureKeyBound), record_value(record, kFigureKeyEdge)};
    for (const double value : values) {
        if (!std::isfinite(value)) {
            return false;
        }
    }
    // the rim state is a mark of ase-camera: 1 while it holds the camera on the rim of the loaded area, else 0
    if (values[6] != 0.0 && values[6] != 1.0) {
        return false;
    }
    out.bound = values[6] == 1.0;
    // the rim state of the followed figure is a mark of ase-physics (HUB_PHYS_STAND_BNDY): 1 in every step it holds
    // the walking body at a chunk border of the loaded ground, else 0 - RAND DES AREALS (07-G, 07.13)
    if (values[7] != 0.0 && values[7] != 1.0) {
        return false;
    }
    out.edge = values[7] == 1.0;
    out.eye_x = values[0];
    out.eye_y = values[1];  // the plugin's eye height
    out.eye_z = values[2];
    out.aim_x = values[3];
    out.aim_y = values[4];  // the plugin's aim height
    out.aim_z = values[5];
    out.known = true;
    return true;
}

HostStatus GodotHostResourceManager::read_figures() {
    // THE FIGURES ARE READ EVERY SNAPSHOT (07.8): ase-player moves a figure in every frame and ase-pl-avatar lays the
    // body port anew in every Production run (AvatarHostBodyExptSystem), the camera port after it
    // (AvatarHostCamExptSystem). A host without the plugin offers neither port: no figure, nothing broken.
    figures_.clear();
    figure_camera_ = VivariumFigureCameraView{};
    figure_gear_.clear();
    figure_code_ = VivariumFigureCodeView{};
    figure_bumps_.clear();
    figure_stands_.clear();
    if (!figure_offered()) {
        return ase::kernel::HostStatusOk;
    }
    uint32_t written = 0u;
    HostStatus status = snapshot_all(*host_, config_.figure_body_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    figures_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumFigureView view;
        if (!figure_view_of(organ_records_[i], view)) {
            figures_.clear();
            return refuse_record(*host_, config_.figure_body_port, organ_records_[i].object_id,
                                 "figure body incomplete or not finite");
        }
        figures_.push_back(view);
    }
    // THE FIXED STATES OF EVERY FIGURE (PLAN_ASE_TICK T.4 point 3): each read state goes into the ring of its figure
    // with the simulated time of the state, the three last are kept; a figure the port no longer carries takes its
    // ring with it. Without a Kinetic time no state enters, and the figure is drawn at the newest place.
    std::unordered_map<uint32_t, FigureStepRing> rings;
    rings.reserve(figures_.size());
    for (const VivariumFigureView& figure : figures_) {
        FigureStepRing& ring = rings[figure.object_id];
        const auto kept = figure_rings_.find(figure.object_id);
        if (kept != figure_rings_.end()) {
            ring = kept->second;
        }
        if (kinetic_known_) {
            figure_ring_push(ring, kinetic_sim_s_, figure.x, figure.y, figure.z);
        }
    }
    // EVERY CAMP BODY OF THE SET GETS ITS RING AS WELL (PLAN_ASE_TICK T.5 point 2): the camp bodies were read before
    // the stamp in this pass, so their place enters with the simulated time of the same state, and the camp draws each
    // body between the two fixed states its draw time lies between (godot_vivarium_camp.cpp, follow_camp).
    for (const VivariumCampBodyView& body : camp_bodies_) {
        FigureStepRing& ring = rings[body.object_id];
        const auto kept = figure_rings_.find(body.object_id);
        if (kept != figure_rings_.end()) {
            ring = kept->second;
        }
        if (kinetic_known_) {
            figure_ring_push(ring, kinetic_sim_s_, body.x, body.y, body.z);
        }
    }
    figure_rings_.swap(rings);
    // THE TURN OF EVERY CAMP BODY GOES INTO A RING OF ITS OWN WITH THE SAME TIME (PLAN_ASE_TICK T.5 point 2): the
    // rotation vector of the state in x, y and z, kept on the host thread and handed with every set, so the camp body
    // is turned at the draw time by slerp between the two fixed turns its place is drawn between (get_camp_bodies).
    if (hand_ != nullptr) {
        std::unordered_map<uint32_t, FigureStepRing> turns;
        turns.reserve(camp_bodies_.size());
        for (const VivariumCampBodyView& body : camp_bodies_) {
            FigureStepRing& turn = turns[body.object_id];
            const auto kept = hand_->camp_turns.find(body.object_id);
            if (kept != hand_->camp_turns.end()) {
                turn = kept->second;
            }
            if (kinetic_known_) {
                figure_ring_push(turn, kinetic_sim_s_, body.tx, body.ty, body.tz);
            }
        }
        hand_->camp_turns.swap(turns);
        // THE COURSE OF EVERY FIGURE GOES INTO A RING OF ITS OWN WITH THE SAME TIME (PLAN_ASE_TICK T.5 point 2): the
        // figure is turned at the draw time between the two fixed courses its place is drawn between (get_figures)
        std::unordered_map<uint32_t, FigureStepRing> courses;
        courses.reserve(figures_.size());
        for (const VivariumFigureView& figure : figures_) {
            FigureStepRing& course = courses[figure.object_id];
            const auto kept = hand_->figure_courses.find(figure.object_id);
            if (kept != hand_->figure_courses.end()) {
                course = kept->second;
            }
            if (kinetic_known_) {
                figure_ring_push(course, kinetic_sim_s_, figure.course, 0.0, 0.0);
            }
        }
        hand_->figure_courses.swap(courses);
    }
    // one active camera at most: the camera port carries a record only while that camera follows a figure
    status = snapshot_all(*host_, config_.figure_camera_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    if (written > 1u) {
        return refuse_record(*host_, config_.figure_camera_port, organ_records_[0].object_id,
                             "more than one active player camera");
    }
    if (written == 1u && !figure_camera_of(organ_records_[0], figure_camera_)) {
        figure_camera_ = VivariumFigureCameraView{};
        return refuse_record(*host_, config_.figure_camera_port, organ_records_[0].object_id,
                             "player camera without eye or aim");
    }
    // THE EYE AND THE AIM OF THE PLAYER CAMERA GO INTO RINGS WITH THE SAME TIME AS THE FIGURE (PLAN_ASE_TICK T.5
    // point 2): the camera follows the figure, so it is drawn at the same draw time between the same two fixed
    // states (get_figure_camera); a camera that follows no figure, or another one, starts its rings afresh.
    if (hand_ != nullptr) {
        const bool follows = written == 1u && figure_camera_.known;
        if (!follows || figure_camera_.figure != hand_->camera_figure) {
            hand_->camera_eyes = FigureStepRing{};
            hand_->camera_aims = FigureStepRing{};
            hand_->camera_figure = follows ? figure_camera_.figure : 0u;
        }
        if (follows && kinetic_known_) {
            figure_ring_push(hand_->camera_eyes, kinetic_sim_s_, figure_camera_.eye_x, figure_camera_.eye_y,
                             figure_camera_.eye_z);
            figure_ring_push(hand_->camera_aims, kinetic_sim_s_, figure_camera_.aim_x, figure_camera_.aim_y,
                             figure_camera_.aim_z);
        }
    }
    // what the figures carry (07.10): the plugin closes the gear set every Production run after the camera
    // (AvatarHostGearExptSystem), so a figure without a record holds nothing this frame
    status = snapshot_all(*host_, config_.figure_gear_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    figure_gear_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumFigureGearView piece;
        if (!figure_gear_of(organ_records_[i], piece)) {
            figure_gear_.clear();
            return refuse_record(*host_, config_.figure_gear_port, organ_records_[i].object_id,
                                 "gear piece without bearer, slot or kind as whole id, or with a broken water_l");
        }
        figure_gear_.push_back(piece);
    }
    // the bumps against the edge of the first own chunk (07.13, usecase:101612): the plugin closes the boundary set
    // every Production run after the organism record (AvatarHostBndyExptSystem), one record per walking body that
    // bumped since it walks. The edge is the terrain's and holds every walking body, so the set is read before the
    // codes and stands with or without a figure the view draws
    status = snapshot_all(*host_, config_.figure_boundary_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    figure_bumps_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumFigureBumpView bump;
        if (!figure_bump_of(organ_records_[i], bump)) {
            figure_bumps_.clear();
            return refuse_record(*host_, config_.figure_boundary_port, organ_records_[i].object_id,
                                 "bump without normal, touched point or count, or with a value not finite");
        }
        figure_bumps_.push_back(bump);
    }
    // whether ase-physics holds each figure on its ground (usecase:101588): the plugin closes the stand set every
    // Production run after the skill ports (AvatarHostStndExptSystem), one record per figure of the pass; the start
    // screen holds on the step physics until every figure of the body port has one with ground 1
    status = snapshot_all(*host_, config_.figure_stand_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    figure_stands_.reserve(written);
    for (uint32_t i = 0u; i < written; ++i) {
        VivariumFigureStandView stand;
        if (!figure_stand_of(organ_records_[i], stand)) {
            figure_stands_.clear();
            return refuse_record(*host_, config_.figure_stand_port, organ_records_[i].object_id,
                                 "stand with a ground neither 0 nor 1, or with a fall not finite");
        }
        figure_stands_.push_back(stand);
    }
    // what gait, soul and camera of the body record mean (usecase:101611): the plugin files one code record every
    // Production run (AvatarHostCodeExptSystem), so standing figures without it are a broken plugin, never a view
    // that guesses the codes
    status = snapshot_all(*host_, config_.figure_code_port, organ_records_, written);
    if (status != ase::kernel::HostStatusOk) {
        return status;
    }
    if (written > 1u) {
        return refuse_record(*host_, config_.figure_code_port, organ_records_[0].object_id,
                             "more than one code record");
    }
    if (written == 0u) {
        return figures_.empty() ? ase::kernel::HostStatusOk
                                : refuse_record(*host_, config_.figure_code_port, kFigureCodeObject,
                                                "figures without their codes");
    }
    if (!figure_code_of(organ_records_[0], figure_code_)) {
        figure_code_ = VivariumFigureCodeView{};
        return refuse_record(*host_, config_.figure_code_port, organ_records_[0].object_id,
                             "code record incomplete or not finite");
    }
    return ase::kernel::HostStatusOk;
}

}  // namespace ase::adp::godot
