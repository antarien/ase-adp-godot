#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_figure_resource_manager.hpp
 * @brief       GodotHostResourceManager figure - the keys and record readers of the figure ports
 * @description The keys of the body, camera, gear, boundary, stand and code records of ase-pl-avatar and the readers
 *              that turn one record into its view. They stood in the anonymous namespace of
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291) declares them
 *              here, private to the parts under src, and defines the readers in
 *              godot_host_figure_resource_manager.cpp, every name, value, signature and comment unchanged.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-26
 * @modified    2026-12-27
 * @version     00.00.00.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   read_figures()               Figure ports (ase-pl-avatar)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ figure_view_of │ <─────── │ body, camera, gear records         │
 *   │ figure_code_of │ <─────── │ boundary, stand, code records      │
 *   └────────────────┘          └────────────────────────────────────┘
 *
 * ECS RESOURCE MANAGER HEADER COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Header contains ONLY declarations (implementations in .cpp!)
 * [ ] Thread-safe method signatures (const where possible)
 * [ ] store_*(), get_*(), remove_*(), has_*() method pattern
 * [ ] clear_all() for shutdown cleanup
 * [ ] Private mutex for thread safety
 * [ ] Private maps for resource storage
 * [ ] NO inline implementations (prevents mass rebuilds!)
 */

#include <ase/adp/godot/godot_host_figure_view.hpp>  // VivariumFigureView and the other figure views
#include <ase/kernel/kernel_embedded_host.hpp>       // KernelHostRecord

#include <cstdint>

namespace ase::adp::godot {

/**
 * THE KEYS OF THE FIGURE PORTS (PLAN_ASE_VIVARIUM_PHASE_07_FIGURE, ase-pl-avatar types.hpp AVATAR_HOST_KEY_*): the
 * body record carries place, course, horizontal velocity, gait, soul and camera value; the camera record eye and
 * aim; the stick, orbit and spawn requests their values. Only this unit reads and writes them, so they stand here
 * and not in types.hpp. The plugin lays the height as its third axis (z) and the second horizontal axis as y; the
 * view reads them into Godot's order (east, up, north) and computes nothing on them.
 */
inline constexpr const char* kFigureKeyCourse = "yaw";
inline constexpr const char* kFigureKeyCharacter = "character";  // spawn request: id of the character the figure plays, AVATAR_HOST_KEY_CHARACTER of ase-pl-avatar
inline constexpr const char* kFigureKeyForward = "forward";
inline constexpr const char* kFigureKeyStrafe = "strafe";
inline constexpr const char* kFigureKeySprint = "sprint";
inline constexpr const char* kFigureKeyJump = "jump";
inline constexpr const char* kFigureKeyRush = "rush";  // AVATAR_HOST_KEY_RUSH of ase-pl-avatar, NET_INP_RUSH
inline constexpr const char* kFigureKeyYawDelta = "yaw_delta";
inline constexpr const char* kFigureKeyPitchDelta = "pitch_delta";
inline constexpr const char* kFigureKeyZoomDelta = "zoom_delta";  // turn request: change of the orbit distance, m (AVATAR_HOST_KEY_ZOOM_DELTA)
inline constexpr const char* kFigureKeyItem = "item";      // hold request: catalog id of the thing (AVATAR_HOST_KEY_ITEM)
inline constexpr const char* kFigureKeyLitres = "litres";  // drain request: litres the release lets go (AVTR_HOST_KEY_LITRES)
inline constexpr const char* kFigureKeyPatch = "patch";    // drain request: patch object the water falls on (AVTR_HOST_KEY_PATCH, N0517)
inline constexpr const char* kFigureKeyEyeHeight = "eye_height";  // rig report: eyes above the soles, m (AVATAR_HOST_KEY_EYE_HEIGHT)
inline constexpr const char* kFigureKeyHeight = "height";         // rig report: body above the soles, m (AVATAR_HOST_KEY_HEIGHT)
inline constexpr const char* kFigureKeyRadius = "radius";         // rig report: radius of the capsule around the whole body, m (AVATAR_HOST_KEY_RADIUS)
inline constexpr const char* kFigureKeyPlate = "plate";           // bind request: entity id of the area plate (AVATAR_HOST_KEY_PLATE)
inline constexpr const char* kFigureKeyVelX = "vel_x";
inline constexpr const char* kFigureKeyVelY = "vel_y";
inline constexpr const char* kFigureKeyGait = "gait";
inline constexpr const char* kFigureKeySoul = "soul";
inline constexpr const char* kFigureKeyCamera = "camera";
inline constexpr const char* kFigureKeyLodNear = "lod_near";
inline constexpr const char* kFigureKeyLodMid = "lod_mid";
inline constexpr const char* kFigureKeyLodFar = "lod_far";
inline constexpr const char* kFigureKeyEyeX = "eye_x";
inline constexpr const char* kFigureKeyEyeY = "eye_y";
inline constexpr const char* kFigureKeyEyeZ = "eye_z";
inline constexpr const char* kFigureKeyAimX = "aim_x";
inline constexpr const char* kFigureKeyAimY = "aim_y";
inline constexpr const char* kFigureKeyAimZ = "aim_z";
inline constexpr const char* kFigureKeyBound = "bound";
inline constexpr const char* kFigureKeyEdge = "edge";
inline constexpr const char* kFigureKeyBearer = "bearer";  // gear record: the figure that carries the piece (AVATAR_HOST_KEY_BEARER); prune request: the figure that made the cut (FLRA_HOST_KEY_BEARER)
inline constexpr const char* kFigureKeySlot = "slot";      // gear record: name_id of the socket (AVATAR_HOST_KEY_SLOT)
inline constexpr const char* kFigureKeyKind = "kind";      // gear record: catalog id of the thing (AVATAR_HOST_KEY_KIND)
inline constexpr const char* kFigureKeyWater = "water_l";  // gear record: litres a vessel holds, only on a vessel (AVATAR_HOST_KEY_WATER)
inline constexpr const char* kFigureKeyPour = "mm_per_l";  // gear record: column one litre lays in the bearer's hand, mm (AVATAR_HOST_KEY_POUR)
inline constexpr const char* kFigureKeySpoil = "spoil";    // gear record: share of a food piece rotted, ENT_FOOD_ROT_LEVEL (AVATAR_HOST_KEY_SPOIL, EXT_2 19g)
inline constexpr const char* kFigureKeyWear = "wear";      // gear record: share of a piece worn, HUB_EQP_ITEM_WEAR (AVATAR_HOST_KEY_WEAR, N0643)
inline constexpr const char* kFigureKeyPiece = "piece";    // gear record: the host's id of the piece, HUB_EQP_ITEM_HOST (AVATAR_HOST_KEY_PIECE, N0644)
inline constexpr const char* kFigureKeyGaitStnd = "gait_stnd";    // code record: gait of a standing figure (AVATAR_HOST_KEY_GAIT_STND)
inline constexpr const char* kFigureKeyGaitWalk = "gait_walk";    // code record: gait of a walking figure (AVATAR_HOST_KEY_GAIT_WALK)
inline constexpr const char* kFigureKeyGaitRun = "gait_run";      // code record: gait of a running figure (AVATAR_HOST_KEY_GAIT_RUN)
inline constexpr const char* kFigureKeyGaitRush = "gait_rush";    // code record: gait of a rushing figure (AVTR_HOST_KEY_GAIT_RUSH, F1977)
inline constexpr const char* kFigureKeySoulAipc = "soul_aipc";    // code record: soul while the AI leads (AVATAR_HOST_KEY_SOUL_AIPC)
inline constexpr const char* kFigureKeySoulSspc = "soul_sspc";    // code record: soul while its player leads (AVATAR_HOST_KEY_SOUL_SSPC)
inline constexpr const char* kFigureKeyCamFixed = "cam_fixed";    // code record: camera in the fixed view (AVATAR_HOST_KEY_CAM_FIXED)
inline constexpr const char* kFigureKeyCamPlayer = "cam_player";  // code record: camera following the figure (AVATAR_HOST_KEY_CAM_PLAYER)
inline constexpr uint32_t kFigureCodeObject = 0u;  // object id of the one code record; the codes belong to no figure (AVATAR_HOST_CODE_OBJECT)
inline constexpr const char* kFigureKeyNormalX = "normal_x";  // boundary record: east share of the outward normal of the edge (AVTR_HOST_KEY_NORMAL_X)
inline constexpr const char* kFigureKeyNormalZ = "normal_z";  // boundary record: north share of the outward normal of the edge (AVTR_HOST_KEY_NORMAL_Z)
inline constexpr const char* kFigureKeyTouchX = "touch_x";    // boundary record: touched point, world metres east (AVTR_HOST_KEY_TOUCH_X)
inline constexpr const char* kFigureKeyTouchZ = "touch_z";    // boundary record: touched point, world metres north (AVTR_HOST_KEY_TOUCH_Z)
inline constexpr const char* kFigureKeyBumps = "bumps";       // boundary record: bumps of the body since it walks (AVTR_HOST_KEY_BUMPS)
inline constexpr const char* kFigureKeyGround = "ground";     // stand record: 1 while ase-physics holds the figure on its ground, else 0 (AVTR_HOST_KEY_GROUND)
inline constexpr const char* kFigureKeyFall = "fall";         // stand record: vertical speed of the body in m/s (AVTR_HOST_KEY_FALL)
inline constexpr double kFigureIdMax = 4294967295.0;       // the largest id a uint32_t holds

// THE RECORD READERS OF THE FIGURE PORTS: defined in godot_host_figure_resource_manager.cpp

/** A record value as a whole id of 32 bits; false for a value that is missing, negative, broken or too large. */
bool figure_id_of(double value, uint32_t& out);
/** One gear record as a piece view (07.10); false for a record without bearer, slot or kind or with a broken value. */
bool figure_gear_of(const ase::kernel::KernelHostRecord& record, VivariumFigureGearView& out);
/** The one code record as the code view (usecase:101611); false for a value missing or not finite. */
bool figure_code_of(const ase::kernel::KernelHostRecord& record, VivariumFigureCodeView& out);
/** One boundary record as a bump view (07.13, usecase:101612); false for a broken normal, point or count. */
bool figure_bump_of(const ase::kernel::KernelHostRecord& record, VivariumFigureBumpView& out);
/** One stand record as a stand view; false for a record whose ground is neither 0 nor 1 or whose fall is not finite. */
bool figure_stand_of(const ase::kernel::KernelHostRecord& record, VivariumFigureStandView& out);
/** One body record as a figure view; false for a record that misses a value or carries one that is not finite. */
bool figure_view_of(const ase::kernel::KernelHostRecord& record, VivariumFigureView& out);
/** One camera record as the player camera view; false for a record that misses a value or carries one not finite. */
bool figure_camera_of(const ase::kernel::KernelHostRecord& record, VivariumFigureCameraView& out);

}  // namespace ase::adp::godot
