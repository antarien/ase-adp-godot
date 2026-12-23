/**
 * ASE ADAPTER TESTS - GODOT HOST CAMERA PORTS
 *
 * @file        test_godot_host_camera.cpp
 * @design      DSGN_030
 * @brief       Pins what the camera ports of one game host take and carry: the switch, the drag, the zoom and the rim
 * @description PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.5, 07.6, 07-A and 07-G, against the real bundle with the
 *              configuration of test_godot_host_support.hpp and the figure ports of the client's start
 *              configuration (test_godot_host_figure_support.hpp). 07-A on the switch port: one tap on
 *              cam.mode moves the active mark to the other camera and a second tap brings back the view it
 *              left (usecase:101588 move player figure over ground), so the fixed view of Phase 06 never
 *              doubles. 07.5 and 07.6 on the orbit port: a drag is a whole turn request the plugin takes, and
 *              a zoom towards the figure shortens the distance of the player camera from its eye to its aim.
 *              07-G: a bound figure led against a chunk border of the loaded ase-gis raster stops on its rim,
 *              the bump of ase-physics names one raster axis, and the camera carries edge.
 *
 *              WHICH CAMERA IS ACTIVE IS ase-camera's: the camera port carries a record exactly while the
 *              player camera is the active one. The view only asks for the other camera; every case here
 *              reads the answer from the port, never from the request it filed.
 *
 *              ONE GAME HOST PER RUN, in its own executable beside test_godot_host_figure.cpp, which drives
 *              the body, the gear and the motion of the same figure on a game host of its own.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-11-18
 * @modified    2026-12-13
 * @version     00.00.26.00028 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_figure_support.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>

#include <cmath>
#include <cstdint>

namespace ase::adp::godot {

using test::AdapterEnvironment;
using test::advance_frames;
using test::figure_environment;
using test::figure_of;
using test::frames_carry;
using test::kFigureBoundFrames;
using test::kFigureEyeHeight;
using test::kFigureHeight;
using test::kFigureRadius;
using test::the_figure;

namespace {

/** One step of the zoom rail towards the figure, metres, well inside the rail from the shoulder to the face. */
constexpr double kFigureZoomStep = -1.0;
/** The share of the zoom step the distance must have moved once the frames ran, against smoothing. */
constexpr double kFigureZoomShare = 0.5;
/** A small drag of the right half, radians around. */
constexpr double kFigureDragYaw = 0.1;
/** The test patch the figure is bound to for the rim: the plate whose anchor the figure walks on. */
constexpr uint32_t kFigureRimPlace = 1u;
/**
 * Slack of a held place, metres: a figure held on a rim stands within the margin ase-player keeps from a chunk
 * border (the ase-player catalog row area_and_water.area_edge_m, 0.35 m) plus one frame of rounding, and half a cell farther in where no raster lies
 * beyond (T0292); a frame that leaves the figure still this close to the border ahead counts as held.
 */
constexpr double kFigureRimSlack = 0.75;
/** The side of a chunk of the loaded raster, metres (TER_CONST_CHUNK_SIZE 32): every border lies on a multiple. */
constexpr double kFigureChunkSideM = 32.0;
/** The step below which a frame moved the figure not at all, metres (the ase-player catalog row area_and_water.area_rim_m, one rounding step). */
constexpr double kFigureStillM = 0.01;
/** The place the walk carries the figure to, metres east: ten metres past the first chunk border (kFigureChunkSideM). */
constexpr double kFigureRimGoalX = 42.0;
/** The place the figure of place 1 starts on, metres east. */
constexpr double kFigureRimStartX = 16.5;
/** The run speed of the figure under a full stick, metres per second. */
constexpr double kFigureRunSpeed = 8.0;
/** The time before the figure runs at full speed, seconds: about 12 frames of 1/30 s of fall and 13 of ramp-up. */
constexpr double kFigureSettleSeconds = 25.0 / 30.0;
/**
 * Frames the stick leads the figure east. The walkable ground grows with the figure (PLAN_ASE_VIVARIUM_PHASE_11_TERR
 * T.3): ase-terrain gives every generated chunk of the streaming hull to the area (TerrainHubAreaPubSystem,
 * HUB_TERN_AREA), so the rim moves ahead of the step and a walk never meets it (A-4, register T0467). The walk ends
 * near kFigureRimGoalX, past the border at 32 m a rim of the first chunk would have stood on; every frame farther
 * streams, seeds and levels a column of the hull, the cost a ctest bound counts.
 *
 * THE FRAMES COME FROM THE TIME OF A TEST FRAME. A test frame is kTestFrameSeconds of game time (advance_frames),
 * never 1/30 s: a fixed count of 120 frames carried the figure from x 16.53 to x 245.78 (run camera_test_1202j),
 * through seven chunk borders instead of one, and the case alone ran past the ctest bound of 30 s.
 */
constexpr uint32_t kFigureRimFrames = static_cast<uint32_t>(
    (kFigureSettleSeconds + (kFigureRimGoalX - kFigureRimStartX) / kFigureRunSpeed) / test::kTestFrameSeconds + 1.0);
/**
 * The stick of the walk: sideways to the east. With the course of the camera at yaw 0 the forward axis leads
 * along -z, and ase-player turns the sideways axis into move_x = strafe * cos(yaw) (player_ctrl_mov_sys.cpp,
 * measured: move_x = -1 for a strafe of -1), so a strafe of +1 leads along +x.
 */
constexpr double kFigureRimStrafe = 1.0;

/** Frames advance until the camera port carries the record of the active player camera; a bounded number. */
bool player_camera_known(GodotHostResourceManager& resources) {
    for (uint32_t frame = 0u; frame < kFigureBoundFrames; ++frame) {
        if (resources.get_figure_camera().known) {
            return true;
        }
        advance_frames(resources, 1u);
    }
    return resources.get_figure_camera().known;
}

/** Frames advance until the camera port carries a record exactly when `known`; a bounded number. */
bool camera_known_is(GodotHostResourceManager& resources, bool known) {
    for (uint32_t frame = 0u; frame < kFigureBoundFrames; ++frame) {
        advance_frames(resources, 1u);
        if (resources.get_figure_camera().known == known) {
            return true;
        }
    }
    return false;
}

/** What one walk of kFigureRimFrames frames saw of the rim: the frames whose camera record carried it, and more. */
struct RimWalk {
    uint32_t marked = 0u;   // frames whose camera record carried edge
    uint32_t unknown = 0u;  // frames whose camera port carried no record of the player camera
    uint32_t held = 0u;     // frames that left the figure still on the slack before the chunk border ahead
    uint32_t lost = 0u;     // frames whose body port carried no record of the figure
};

/** Frames advance one at a time under the held stick; each frame is read on the camera and on the body port. */
RimWalk rim_walk(GodotHostResourceManager& resources, uint32_t object_id, double start_x) {
    RimWalk walk;
    double last_x = start_x;
    for (uint32_t frame = 0u; frame < kFigureRimFrames; ++frame) {
        advance_frames(resources, 1u);
        walk.unknown += resources.get_figure_camera().known ? 0u : 1u;
        walk.marked += resources.get_figure_camera().edge ? 1u : 0u;
        const VivariumFigureView* now = figure_of(resources, object_id);
        if (now == nullptr) {
            ++walk.lost;
            continue;
        }
        const double ahead = std::ceil(now->x / kFigureChunkSideM) * kFigureChunkSideM - now->x;
        walk.held += std::fabs(now->x - last_x) < kFigureStillM && ahead <= kFigureRimSlack ? 1u : 0u;
        last_x = now->x;
    }
    return walk;
}

/** The distance from the eye of the player camera to its aim, metres, as the camera port carries it now. */
double camera_distance(const VivariumFigureCameraView& camera) {
    const double dx = camera.eye_x - camera.aim_x;
    const double dy = camera.eye_y - camera.aim_y;
    const double dz = camera.eye_z - camera.aim_z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

}  // namespace

TEST_CASE("07-A usecase:101588 cam.mode: one tap moves the active mark to the other camera, a second tap brings back the view it left") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const VivariumFigureView* figure = the_figure(resources);
    REQUIRE(figure != nullptr);
    const uint32_t object_id = figure->object_id;

    // The fixed view of Phase 06 is the start view of the run: no switch was filed yet, so no player camera stands.
    const bool start = resources.get_figure_camera().known;
    CHECK_FALSE(start);
    CHECK(resources.switch_figure_camera(object_id) == ase::kernel::HostStatusOk);
    CHECK(camera_known_is(resources, !start));
    CHECK(resources.switch_figure_camera(object_id) == ase::kernel::HostStatusOk);
    CHECK(camera_known_is(resources, start));
}

TEST_CASE("07.5 cam.drag: a drag of the right half is a whole turn request the plugin takes, never one it refuses") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const VivariumFigureView* figure = the_figure(resources);
    REQUIRE(figure != nullptr);
    CHECK(resources.turn_figure_camera(figure->object_id, kFigureDragYaw, 0.0) == ase::kernel::HostStatusOk);
    // AvatarHostOrbtSystem refuses a request without yaw_delta, pitch_delta and zoom_delta with this line.
    CHECK_FALSE(frames_carry(resources, "a turn request needs yaw_delta, pitch_delta and zoom_delta"));
}

TEST_CASE("07.6 cam.zoom: a zoom towards the figure shortens the distance of the player camera along its rail") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const VivariumFigureView* first = the_figure(resources);
    REQUIRE(first != nullptr);
    const uint32_t object_id = first->object_id;

    // The fixed view of Phase 06 is the start view; cam.mode moves the active mark to the camera following the figure.
    if (!resources.get_figure_camera().known) {
        CHECK(resources.switch_figure_camera(object_id) == ase::kernel::HostStatusOk);
    }
    REQUIRE(player_camera_known(resources));
    const double before = camera_distance(resources.get_figure_camera());

    CHECK(resources.zoom_figure_camera(object_id, kFigureZoomStep) == ase::kernel::HostStatusOk);
    CHECK_FALSE(frames_carry(resources, "a turn request needs yaw_delta, pitch_delta and zoom_delta"));
    REQUIRE(resources.get_figure_camera().known);
    const double after = camera_distance(resources.get_figure_camera());
    CHECK(before - after > -kFigureZoomStep * kFigureZoomShare);
}

TEST_CASE("07-G RAND DES AREALS: a bound figure led east through the first chunk borders never meets the rim, the area grows with it") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const VivariumFigureView* first = the_figure(resources);
    REQUIRE(first != nullptr);
    const uint32_t object_id = first->object_id;
    if (!resources.get_figure_camera().known) {
        CHECK(resources.switch_figure_camera(object_id) == ase::kernel::HostStatusOk);
    }
    REQUIRE(player_camera_known(resources));

    // Unbound, the figure has no area and so no rim: the camera record carries edge 0.
    CHECK_FALSE(resources.get_figure_camera().edge);

    // The Godot host measures the skeleton of every figure it spawns; this executable stands in for it. The rim
    // mark is the mark of ase-physics (HUB_PHYS_STAND_BNDY), and ase-physics holds only a body with a capsule.
    CHECK(resources.measure_figure(object_id, kFigureEyeHeight, kFigureHeight, kFigureRadius) ==
          ase::kernel::HostStatusOk);

    // Bound to the plate of place 1, the figure walks inside the chunk borders of the loaded ase-gis raster
    // (HUB_GIS_GRND, CAUSA_ASE_GIS B0541), and the area grows with it: ase-terrain gives every generated chunk of
    // the hull around the figure to the area (TerrainHubAreaPubSystem, PLAN_ASE_VIVARIUM_PHASE_11_TERR T.3), so the
    // rim stays ahead of the step. The stick leads it east at run speed (kFigureRimStrafe) through the borders of the
    // first chunks; no frame carries edge, ase-physics files no bump for it, and no frame leaves it held before the
    // border ahead (A-4). Where no chunk lies beyond, the owners hold and mark the rim in their own tests:
    // test_player.cpp ("the rim sets a figure back inside the chunk borders"), test_physics_ground.cpp ("the figure
    // is held at the edge of the area"), test_avatar.cpp ("the rim mark of the followed figure reaches the camera
    // record as edge 1").
    const VivariumPatchView* plate = resources.get_patch_at(kFigureRimPlace);
    REQUIRE(plate != nullptr);
    const VivariumFigureView* start = figure_of(resources, object_id);
    REQUIRE(start != nullptr);
    const double start_x = start->x;
    CHECK(resources.bind_figure_area(object_id, plate->object_id) == ase::kernel::HostStatusOk);
    CHECK(resources.steer_figure(object_id, 0.0, kFigureRimStrafe, 1.0, 0.0) == ase::kernel::HostStatusOk);
    const RimWalk walk = rim_walk(resources, object_id, start_x);
    CHECK(resources.steer_figure(object_id, 0.0, 0.0, 0.0, 0.0) == ase::kernel::HostStatusOk);
    const VivariumFigureView* end = figure_of(resources, object_id);
    REQUIRE(end != nullptr);
    uint32_t bumps = 0u;
    for (const VivariumFigureBumpView& candidate : resources.get_figure_bumps()) {
        bumps += candidate.object_id == object_id ? candidate.bumps : 0u;
    }
    MESSAGE("07-G area · start x " << start_x << " · end x " << end->x << " · edge frames " << walk.marked
                                   << " · held frames " << walk.held << " · unknown camera " << walk.unknown
                                   << " · lost figure " << walk.lost << " · bumps " << bumps);
    CHECK(resources.get_figure_camera().figure == object_id);
    CHECK(end->x > kFigureChunkSideM);  // past the east border of the first chunk, where the rim stood (D2530)
    CHECK(walk.marked == 0u);
    CHECK(walk.held == 0u);
    CHECK(walk.unknown == 0u);
    CHECK(walk.lost == 0u);
    CHECK(bumps == 0u);
}

}  // namespace ase::adp::godot
