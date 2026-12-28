/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_steer_resource_manager.cpp
 * @brief       GodotHostResourceManager figure requests - spawn, stick, camera, soul, hand, rig, turn and area
 * @description The requests the frame thread files for a figure of ase-pl-avatar: spawn_figure lays one on a seat,
 *              steer_figure hands the stick, turn_figure_camera, zoom_figure_camera and switch_figure_camera move
 *              its camera, release_figure and seize_figure hand it to the AI and back, hold_figure, don_figure,
 *              drop_figure, fill_figure and drain_figure work its hand and back, measure_figure reports the rig,
 *              turn_figure turns it and bind_figure_area binds it to an area plate; figure_offered says whether
 *              every figure port stands. They stood in godot_host_resource_manager.cpp; the split of that source by
 *              purpose (register D3291, P2115) lays them here, every body unchanged.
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
 *   frame thread                 host thread (ase-kernel host)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ steer_figure   │ ───────> │ submit_request: the figure ports   │
 *   │ hold_figure    │ ───────> │ of ase-pl-avatar, before the tick  │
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

#include "godot_host_check_resource_manager.hpp"   // put_value: one value of a request
#include "godot_host_figure_resource_manager.hpp"  // kFigureKey*: the keys of the figure requests

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager
#include <ase/adp/godot/godot_host_start_ops.hpp>               // VivariumStartOps: the operation names behind config_.ops
#include <ase/adp/godot/port/record/types.hpp>                  // GODOT_KEY_X, GODOT_KEY_Y
#include <ase/kernel/kernel_embedded_host.hpp>                  // HostStatus, KernelHostInput, KernelEmbeddedHost

#include <cstdint>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelEmbeddedHost;
using ase::kernel::KernelHostInput;

/**
 * Ask for the figure of this view's seat (PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.8): a spawn request on the
 * spawn port, object id the seat, with the place `x` east and `z` north, metres. ase-pl-avatar files it as
 * HUB_PLR_SPWN_REQ and ase-player spawns the figure there; boot() asks once for the configured seat.
 * HostStatusNotFound while the host offers no figure port (ase-pl-avatar not in the unit set).
 */
HostStatus GodotHostResourceManager::spawn_figure(uint32_t seat, double x, double z) {
    // The request names the seat and a place: the figure is ase-player's, the place on the ground the plugin's to
    // check. The plugin's second horizontal axis is Godot's north.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = seat;
    (void)put_value(input, GODOT_KEY_X, x);
    (void)put_value(input, GODOT_KEY_Y, z);
    // The character of the seat, as the id the units key their catalogs with; ase-pl-avatar carries it on
    // the spawn row and ase-creation gives the figure the genome and the start values of that character.
    (void)put_value(input, kFigureKeyCharacter,
                    static_cast<double>(KernelEmbeddedHost::name_id(config_.figure_character.c_str())));
    return submit_request(config_.figure_spawn_port.c_str(), config_.ops->op_spawn.c_str(), &input);
}

/**
 * Lead the figure with the stick of the left half (07.4): a steer request on the stick port, object id the
 * figure, with the forward and sideways axis and the levels of the sprint, jump and rush wish (rush: the share
 * of the way from run to rush, PLAN_ASE_VIVARIUM_LANDSCAPE step 3). The course the
 * stick points along is no value of the request: it is the course of the active camera, which ase-camera
 * owns and ase-pl-avatar reads. Which values are valid is the plugin's to check.
 */
HostStatus GodotHostResourceManager::steer_figure(uint32_t figure, double forward, double strafe, double sprint,
                                                  double jump, double rush) {
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    (void)put_value(input, kFigureKeyForward, forward);
    (void)put_value(input, kFigureKeyStrafe, strafe);
    (void)put_value(input, kFigureKeySprint, sprint);
    (void)put_value(input, kFigureKeyJump, jump);
    (void)put_value(input, kFigureKeyRush, rush);
    return submit_request(config_.figure_stick_port.c_str(), config_.ops->op_steer.c_str(), &input);
}

/** Turn the player camera of the figure by a drag of the right half (07.5): radians around and up. */
HostStatus GodotHostResourceManager::turn_figure_camera(uint32_t figure, double yaw_delta, double pitch_delta) {
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    // AvatarHostOrbtSystem turns a camera only on a whole request: yaw, pitch AND zoom; a drag leaves the distance.
    (void)put_value(input, kFigureKeyYawDelta, yaw_delta);
    (void)put_value(input, kFigureKeyPitchDelta, pitch_delta);
    (void)put_value(input, kFigureKeyZoomDelta, 0.0);
    return submit_request(config_.figure_orbit_port.c_str(), config_.ops->op_turn.c_str(), &input);
}

/**
 * cam.zoom (07.4, 07.6): move the player camera of the figure along its zoom rail by `zoom_delta` metres,
 * negative towards the figure. The same turn request on the orbit port as the drag, course unchanged;
 * ase-camera clamps the distance to the rail HUB_CAM_ORBT_DIST_MIN..MAX, down to the face band.
 */
HostStatus GodotHostResourceManager::zoom_figure_camera(uint32_t figure, double zoom_delta) {
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    // The same whole turn request as the drag, with the course left alone: only the orbit distance moves.
    KernelHostInput input{};
    input.object_id = figure;
    (void)put_value(input, kFigureKeyYawDelta, 0.0);
    (void)put_value(input, kFigureKeyPitchDelta, 0.0);
    (void)put_value(input, kFigureKeyZoomDelta, zoom_delta);
    return submit_request(config_.figure_orbit_port.c_str(), config_.ops->op_turn.c_str(), &input);
}

/** cam.mode (07.5): move the active mark between the fixed view and the camera following the figure. */
HostStatus GodotHostResourceManager::switch_figure_camera(uint32_t figure) {
    // The switch carries no value: which camera is active is ase-camera's, the view only asks for the other one.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    return submit_request(config_.figure_switch_port.c_str(), config_.ops->op_switch.c_str(), &input);
}

/** soul.mode (07.11) on a figure the player leads: the AI leads it on, the same figure keeps place and pose. */
HostStatus GodotHostResourceManager::release_figure(uint32_t figure) {
    // soul.mode on a figure the player leads (07.11): the AI leads it on; no value, the port names the direction.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    return submit_request(config_.figure_release_port.c_str(), config_.ops->op_release.c_str(), &input);
}

/** soul.mode (07.11) on a figure the AI leads: its player takes it back. */
HostStatus GodotHostResourceManager::seize_figure(uint32_t figure) {
    // soul.mode on a figure the AI leads (07.11): the player takes it back; no value, the port names the direction.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    return submit_request(config_.figure_seize_port.c_str(), config_.ops->op_seize.c_str(), &input);
}

/**
 * The hand of Phase 06 took a thing (07.10): a hold request on the hold port, object id the figure, with the
 * item as its catalog id (KernelEmbeddedHost::name_id of the item key). ase-pl-avatar files it as
 * HUB_EQP_SLOT_REQ at socket_hand_r; which item is valid is the plugin's to check.
 */
HostStatus GodotHostResourceManager::hold_figure(uint32_t figure, uint32_t item) {
    // The hand of Phase 06 took a thing (07.10): the item travels as its catalog id; what the thing is and
    // whether the figure may carry it are ase-pl-avatar's and ase-equipment's to check.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    (void)put_value(input, kFigureKeyItem, static_cast<double>(item));
    return submit_request(config_.figure_hold_port.c_str(), config_.ops->op_hold.c_str(), &input);
}

/**
 * The pack of the seat goes on the back (N0590, usecase:101332 - wear equipment in slots): a don request on the
 * don port, object id the figure, with the item as its catalog id (KernelEmbeddedHost::name_id of the item key,
 * never of its asset name). ase-pl-avatar files it as HUB_EQP_SLOT_REQ at socket_back; which item is valid is
 * the plugin's to check, and the gear port shows the result.
 */
HostStatus GodotHostResourceManager::don_figure(uint32_t figure, uint32_t item) {
    // The pack on the back (N0590): one port per place, so the back has its own port and the hand keeps its own;
    // the item travels as the catalog id of its key, what it is and whether it fits the back are ase-pl-avatar's
    // and ase-equipment's to check.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    (void)put_value(input, kFigureKeyItem, static_cast<double>(item));
    return submit_request(config_.figure_don_port.c_str(), config_.ops->op_don.c_str(), &input);
}

/** The hand of Phase 06 let its thing go (07.10): a drop request on the drop port, object id the figure. */
HostStatus GodotHostResourceManager::drop_figure(uint32_t figure) {
    // The hand of Phase 06 let its thing go (07.10): no value, the port names the slot it empties.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    return submit_request(config_.figure_drop_port.c_str(), config_.ops->op_drop.c_str(), &input);
}

/**
 * brookTap under SS/PC (07.14, usecase:100399 carry brook water): a fill request on the fill port, object id the
 * figure, no value. ase-pl-avatar files it as HUB_EQP_WATR_REQ under HUB_EQP_WATR_DRAW, ase-equipment fills the
 * vessel in the hand to its room; the level comes back on the gear port as water_l.
 */
HostStatus GodotHostResourceManager::fill_figure(uint32_t figure) {
    // brookTap under SS/PC (07.14): no value, the engine fills the vessel in the hand to its room.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    return submit_request(config_.figure_fill_port.c_str(), config_.ops->op_fill.c_str(), &input);
}

/**
 * The release of the can under SS/PC (07.14): a drain request on the drain port, object id the figure, with the
 * litres the pour let go and the patch object the water falls on. ase-pl-avatar files it under HUB_EQP_WATR_POUR,
 * ase-equipment lets go no more than the vessel holds and lays its column on that soil (N0517); which litres and
 * which patch are valid is the plugin's to check.
 */
HostStatus GodotHostResourceManager::drain_figure(uint32_t figure, double litres, uint32_t patch) {
    // The release of the can (07.14): the litres and the patch they fall on travel as they are; their range is
    // ase-pl-avatar's to check, and the soil column of the patch is ase-equipment's (N0517).
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    (void)put_value(input, kFigureKeyLitres, litres);
    (void)put_value(input, kFigureKeyPatch, static_cast<double>(patch));
    return submit_request(config_.figure_drain_port.c_str(), config_.ops->op_drain.c_str(), &input);
}

/**
 * Report the skeleton of a figure as the scene built it (07.6): a measure request on the rig port, object id
 * the figure, with the eye height and the height of its body above the soles and the radius of the capsule
 * around its whole body, metres. ase-pl-avatar files them for ase-camera, whose face landing lifts its aim to
 * that eye height, and for ase-physics, which collides the walking body as that capsule. Which values are valid
 * is the plugin's.
 */
HostStatus GodotHostResourceManager::measure_figure(uint32_t figure, double eye_height, double height, double radius) {
    // The scene measured the skeleton it built (07.6): eye height, height and body radius go to the plugin as they
    // are; their range is ase-pl-avatar's to check, the face landing of ase-camera reads the eye height from there and
    // ase-physics height and radius as the capsule the walking body collides with.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    (void)put_value(input, kFigureKeyEyeHeight, eye_height);
    (void)put_value(input, kFigureKeyHeight, height);
    (void)put_value(input, kFigureKeyRadius, radius);
    return submit_request(config_.figure_rig_port.c_str(), config_.ops->op_measure.c_str(), &input);
}

/**
 * fig.turn (07.7): turn the figure itself on the spot by `yaw_delta` radians, a turn request on the turn port.
 * ase-pl-avatar lays it down as NET_INP_TURN; ase-player turns the figure and shows the gait of turning.
 */
HostStatus GodotHostResourceManager::turn_figure(uint32_t figure, double yaw_delta) {
    // fig.turn (07.7): the same operation as the orbit, on the figure's own turn port; the plugin bounds the delta.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    (void)put_value(input, kFigureKeyYawDelta, yaw_delta);
    return submit_request(config_.figure_turn_port.c_str(), config_.ops->op_turn.c_str(), &input);
}

/**
 * Bind the figure to the area plate it stands on (07.7, usecase:101612 keep figure in loaded area): a bind
 * request on the area port, object id the figure, with the plate - the patch whose anchor ase-terrain filed
 * (TRN_FLAT_HGT, TRN_FLAT_X, TRN_FLAT_Z). ase-pl-avatar files it as HUB_PLR_AREA_PLATE; ase-player bounds the
 * figure to the chunk borders of the loaded ase-gis raster (HUB_GIS_GRND) and marks the rim when it reaches one.
 */
HostStatus GodotHostResourceManager::bind_figure_area(uint32_t figure, uint32_t plate) {
    // 07.7: the plate travels as f64, which holds every u32 id exactly; whether it names a living plate and the
    // figure a figure of the star is ase-pl-avatar's to check (AvatarHostAreaSystem).
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!figure_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = figure;
    (void)put_value(input, kFigureKeyPlate, static_cast<double>(plate));
    return submit_request(config_.figure_area_port.c_str(), config_.ops->op_bind.c_str(), &input);
}

/** true when the running host offers every figure port of the start configuration. */
bool GodotHostResourceManager::figure_offered() const {
    // every figure port of the configuration, or none: a half offered plugin is no figure
    return has_host() &&!config_.figure_body_port.empty() && port_offered(config_.figure_body_port.c_str()) &&
           port_offered(config_.figure_camera_port.c_str()) && port_offered(config_.figure_spawn_port.c_str()) &&
           port_offered(config_.figure_stick_port.c_str()) && port_offered(config_.figure_orbit_port.c_str()) &&
           port_offered(config_.figure_switch_port.c_str()) && port_offered(config_.figure_release_port.c_str()) &&
           port_offered(config_.figure_seize_port.c_str()) && port_offered(config_.figure_hold_port.c_str()) &&
           port_offered(config_.figure_drop_port.c_str()) && port_offered(config_.figure_don_port.c_str()) &&
           port_offered(config_.figure_fill_port.c_str()) &&
           port_offered(config_.figure_drain_port.c_str()) && port_offered(config_.figure_gear_port.c_str()) &&
           port_offered(config_.figure_rig_port.c_str()) && port_offered(config_.figure_turn_port.c_str()) &&
           port_offered(config_.figure_code_port.c_str()) && port_offered(config_.figure_area_port.c_str()) &&
           port_offered(config_.figure_boundary_port.c_str()) &&
           port_offered(config_.figure_stand_port.c_str());
}

}  // namespace ase::adp::godot
