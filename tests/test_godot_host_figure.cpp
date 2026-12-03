/**
 * ASE ADAPTER TESTS - GODOT HOST FIGURE PORTS
 *
 * @file        test_godot_host_figure.cpp
 * @design      DSGN_030
 * @brief       Pins what the figure ports of one game host take and carry: the figure of the seat, the hand of Phase 06
 * @description PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.8 and 07.10, against the real bundle with the
 *              configuration of test_godot_host_support.hpp and the figure ports of the client's start
 *              configuration (test_godot_host_figure_support.hpp): boot() asks ase-pl-avatar for the figure
 *              of the seat, the body port carries it at its spawn place, a hold of a thing of the hand files a
 *              put-on request and a drop a put-down request (usecase:101625 carry a tool in hand), and every
 *              piece the gear port carries names a figure of the body port at the right hand.
 *              07.6 and 07.7: the rig port takes the measured skeleton of the figure (eye height and height,
 *              the face landing of ase-camera reads it), and the turn port turns a figure its player leads on
 *              the spot - the body port then carries the turned course (fig.turn). The dig and the heap of the
 *              led figure are booked as its work (usecase:100411).
 *
 *              THE GEAR PORT ANSWERS ONLY WITH ase-equipment IN THE SET: the plugin files the request, the
 *              equipment module puts the piece on. Until the project file names the module the port stays
 *              empty, and the case pins what holds either way - every record it carries is well formed.
 *
 *              ONE GAME HOST PER RUN, in its own executable beside those of test_godot_host.cpp and
 *              test_godot_host_scene.cpp, with the figure ports added to the shared configuration. The
 *              cameras that look at the figure (cam.mode, cam.drag, cam.zoom, the rim) are pinned in
 *              test_godot_host_camera.cpp, the vessel the figure bears (07.14, usecase:100367, usecase:100399) in
 *              test_godot_host_vessel.cpp and the cut of the figure (usecase:100411) in test_godot_host_prune.cpp,
 *              each on a game host of its own: ctest bounds each executable at TEST_TIMEOUT_S of
 *              clients/avt-client-android/build.sh, and the frames of every figure case on one host ran past it
 *              (register B1074).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101625 - carry a tool in hand
 * @actor       SS/PC
 * @created     2026-11-14
 * @modified    2026-12-03
 * @version     00.00.24.00028 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_figure_support.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/kernel/kernel_embedded_host.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

using test::AdapterEnvironment;
using test::advance_frames;
using test::any_line_carries;
using test::figure_environment;
using test::figure_of;
using test::frames_carry;
using test::kFigureBoundFrames;
using test::kFigureEyeHeight;
using test::kFigureHeight;
using test::kFigureRadius;
using test::kFigureSpawnX;
using test::kFigureSpawnZ;
using test::take_log_lines;
using test::the_figure;

namespace {

/** A figure stands within this distance of its spawn place, metres: nothing moves it without a stick. */
constexpr double kFigureSpawnSlack = 0.5;
constexpr uint32_t kLevelBoundFrames = 400u;  // frames the stabs of a Nivelar get to bring the patch to its level
constexpr double kLevelInnerShare = 0.75;     // share of the half edge inside which the samples are judged
constexpr double kStabHalfStepM = 0.05;       // m - half of TER_CONST_DIG_STEP_M: a corner comes off within it
constexpr double kLevelProbeStepM = 0.25;     // m - spacing of the places the drawn skin is asked for its height
/** The soul value of a figure its player leads (SS/PC) the code port must name: the expected value, not the one compared against. */
constexpr double kFigureSoulPlayer = 1.0;
/** One turn on the spot, radians, inside the span of one request. */
constexpr double kFigureTurn = 0.5;
/** Slack of the turned course, radians. */
constexpr double kFigureTurnSlack = 0.05;
constexpr double kFullCircle = 6.283185307179586;

/** Frames advance until the figure is led by its player, its soul the player code of the code port; a bounded number. */
bool led_by_player(GodotHostResourceManager& resources, uint32_t object_id) {
    for (uint32_t frame = 0u; frame < kFigureBoundFrames; ++frame) {
        const VivariumFigureView* figure = figure_of(resources, object_id);
        const VivariumFigureCodeView& codes = resources.get_figure_code();
        if (figure != nullptr && codes.known && figure->soul == codes.soul_player) {
            return true;
        }
        advance_frames(resources, 1u);
    }
    return false;
}

/** The course from `before` to `after`, signed and wrapped into (-π, π]. */
double turned_by(double before, double after) {
    double delta = after - before;
    while (delta > kFullCircle * 0.5) delta -= kFullCircle;
    while (delta <= -kFullCircle * 0.5) delta += kFullCircle;
    return delta;
}

}  // namespace

TEST_CASE("07.8: the host offers every figure port and the body port carries the figure of the seat at its spawn place") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    REQUIRE(resources.figure_offered());
    // boot() submits the spawn request on the spawn port; AvatarHostSpwnSystem takes it in the first frame that
    // ticks after the boot, so its line stands in the boot lines only when the boot itself ran that frame.
    CHECK((any_line_carries(env.boot_lines, "asks for its figure, spawn request filed") ||
           frames_carry(resources, "asks for its figure, spawn request filed")));

    const VivariumFigureView* figure = the_figure(resources);
    REQUIRE(figure != nullptr);
    CHECK(figure->object_id != 0u);
    CHECK(figure->x == doctest::Approx(kFigureSpawnX).epsilon(kFigureSpawnSlack / kFigureSpawnX));
    CHECK(figure->z == doctest::Approx(kFigureSpawnZ).epsilon(kFigureSpawnSlack / kFigureSpawnZ));
}

TEST_CASE("usecase:101611 animate character motion: the code port names the gait points and the soul and camera codes of the body record") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    REQUIRE(the_figure(resources) != nullptr);

    // a figure stands, so read_figures refuses a frame without the one code record: the view is known
    const VivariumFigureCodeView& codes = resources.get_figure_code();
    REQUIRE(codes.known);
    CHECK(codes.gait_stand < codes.gait_walk);
    CHECK(codes.gait_walk < codes.gait_run);
    CHECK(codes.soul_player == kFigureSoulPlayer);
    CHECK(codes.soul_ai != codes.soul_player);
    CHECK(codes.cam_fixed != codes.cam_player);
}

TEST_CASE("usecase:101625 carry a tool in hand: a hold files the put-on request, a drop the put-down request") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const VivariumFigureView* figure = the_figure(resources);
    REQUIRE(figure != nullptr);
    const uint32_t bearer = figure->object_id;

    // the spade of the hand of Phase 06: its item key as the name_id ase-pl-avatar hashes it
    const uint32_t spade = ase::kernel::KernelEmbeddedHost::name_id("pa");
    REQUIRE(spade != 0u);
    CHECK(resources.hold_figure(bearer, spade) == ase::kernel::HostStatusOk);
    CHECK(frames_carry(resources, "into the hand, put-on request filed"));

    CHECK(resources.drop_figure(bearer) == ase::kernel::HostStatusOk);
    CHECK(frames_carry(resources, "empties its hand, put-down request filed"));
}

TEST_CASE("usecase:101625 carry a tool in hand: every piece of the gear port names a figure of the body port at its right hand or its back") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    REQUIRE(the_figure(resources) != nullptr);
    CHECK(resources.hold_figure(resources.get_figures().front().object_id,
                                ase::kernel::KernelEmbeddedHost::name_id("enxada")) == ase::kernel::HostStatusOk);
    advance_frames(resources, kFigureBoundFrames);

    // the two places a figure carries a piece at: the right hand (07.10) and the back (N0590); the run shares one
    // host, so a pack an earlier case put on stays on the back
    const uint32_t hand = ase::kernel::KernelEmbeddedHost::name_id("socket_hand_r");
    const uint32_t back = ase::kernel::KernelEmbeddedHost::name_id("socket_back");
    for (const VivariumFigureGearView& piece : resources.get_figure_gear()) {
        bool borne = false;
        for (const VivariumFigureView& figure : resources.get_figures()) {
            borne = borne || figure.object_id == piece.bearer;
        }
        CHECK(borne);
        CHECK(piece.object_id != 0u);
        CHECK((piece.slot == hand || piece.slot == back));
        CHECK(piece.kind != 0u);
    }
}

TEST_CASE("usecase:101332 wear equipment in slots: a don puts the pack of the seat on the back of the figure") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const VivariumFigureView* figure = the_figure(resources);
    REQUIRE(figure != nullptr);
    const uint32_t bearer = figure->object_id;

    // the pack of the HUD travels as the name_id of its item key, never of its asset name container_backpack_leather
    const uint32_t pack = ase::kernel::KernelEmbeddedHost::name_id("ranzen");
    REQUIRE(pack != 0u);
    CHECK(resources.don_figure(bearer, pack) == ase::kernel::HostStatusOk);
    CHECK(frames_carry(resources, "on its back, put-on request filed"));
    advance_frames(resources, kFigureBoundFrames);

    // ase-equipment put it on: the gear port names it at the socket of the back, with the kind of its key
    const uint32_t back = ase::kernel::KernelEmbeddedHost::name_id("socket_back");
    bool worn = false;
    for (const VivariumFigureGearView& piece : resources.get_figure_gear()) {
        worn = worn || (piece.bearer == bearer && piece.slot == back && piece.kind == pack);
    }
    CHECK(worn);
}

TEST_CASE("07.6: the rig port takes the measured skeleton of the figure for the camera and the capsule of physics") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const VivariumFigureView* figure = the_figure(resources);
    REQUIRE(figure != nullptr);
    CHECK(resources.measure_figure(figure->object_id, kFigureEyeHeight, kFigureHeight, kFigureRadius) ==
          ase::kernel::HostStatusOk);
    CHECK(frames_carry(resources, "measured, eyes at"));
}

TEST_CASE("07.7 fig.turn: a figure its player leads turns on the spot and the body port carries the turned course") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const VivariumFigureView* first = the_figure(resources);
    REQUIRE(first != nullptr);
    const uint32_t object_id = first->object_id;

    // The host turns only a figure its player leads; the seat takes its figure back first when the AI leads it.
    if (!resources.get_figure_code().known || first->soul != resources.get_figure_code().soul_player) {
        CHECK(resources.seize_figure(object_id) == ase::kernel::HostStatusOk);
    }
    REQUIRE(led_by_player(resources, object_id));
    const VivariumFigureView* standing = figure_of(resources, object_id);
    REQUIRE(standing != nullptr);
    const double before = standing->course;

    CHECK(resources.turn_figure(object_id, kFigureTurn) == ase::kernel::HostStatusOk);
    CHECK(frames_carry(resources, "turns on the spot by"));
    advance_frames(resources, kFigureBoundFrames);
    const VivariumFigureView* turned = figure_of(resources, object_id);
    REQUIRE(turned != nullptr);
    CHECK(turned_by(before, turned->course) == doctest::Approx(kFigureTurn).epsilon(kFigureTurnSlack / kFigureTurn));
}

/*
 * THE STAB OF THE FIGURE AT A CORNER (usecase:100411 - learn skills by experience, MIG_ASE_SKILL_RSM B2, register
 * D2650; PLAN_ASE_VIVARIUM_PHASE_11_TERR T.29 point 1). The flatten port takes the place, the direction and the
 * figure of the seat; ase-pl-ptg orders the stab from ase-terrain (PtgHostVtxSystem) and books it as work of that
 * figure (HUB_SKL_WORK_DIG, taken by ase-skill, pinned in modules/ase-skill/tests/test_skill.cpp). Here: the
 * lowering and the raising stab of the led figure are booked, a stab without a figure is refused, since its bag
 * would give or take the earth, and is booked on no one.
 */
TEST_CASE("usecase:100411 learn skills by experience: the lowering and the raising stab of the led figure are booked as its work, a stab without a figure on no one") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const VivariumFigureView* first = the_figure(resources);
    REQUIRE(first != nullptr);
    const uint32_t figure = first->object_id;
    const double x = first->x + 1.0;
    const double z = first->z + 1.0;
    // The lowering stab of the figure: ordered from ase-terrain and booked as its work
    CHECK(resources.stroke_vertex(x, z, false, figure) == ase::kernel::HostStatusOk);
    CHECK(frames_carry(resources, "dig stab booked as work of figure"));

    // The raising stab of the figure at the same corner: booked the same way under its own action
    CHECK(resources.stroke_vertex(x, z, true, figure) == ase::kernel::HostStatusOk);
    CHECK(frames_carry(resources, "heap stab booked as work of figure"));

    // A stab while no figure is led: the port takes it, the plugin refuses it, no one books it
    CHECK(resources.stroke_vertex(x, z, false, GODOT_NO_OBJECT) == ase::kernel::HostStatusOk);
    std::vector<std::string> lines;
    std::vector<std::string> seen;
    for (uint32_t frame = 0u; frame < kFigureBoundFrames; ++frame) {
        advance_frames(resources, 1u);
        lines.clear();
        (void)take_log_lines(lines);
        seen.insert(seen.end(), lines.begin(), lines.end());
    }
    CHECK(any_line_carries(seen, "bearer is no whole entity id of a figure"));
    CHECK_FALSE(any_line_carries(seen, "dig stab booked as work of figure"));
}

/*
 * NIVELAR BY THE STABS OF THE LED FIGURE (usecase:5939 - adapt area terrain, PLAN_ASE_VIVARIUM_PHASE_11_TERR T.29
 * points 2 and 3, register B1508). The level port takes the patch and the figure whose stabs level it (bearer);
 * FloraHostLvlSystem lays the corners of the whole tiles under the patch with the target frozen from its ground, and
 * FloraHostLvlStabSystem files one stab per corner and tick for that figure. Here: the request of the led figure is
 * ordered and its stabs are filed, and the stem base keeps a measured height, the ground under its centre.
 */
TEST_CASE("usecase:5939 adapt area terrain: Nivelar of the led figure levels the patch by its stabs, the stem base keeps its ground") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const VivariumFigureView* first = the_figure(resources);
    REQUIRE(first != nullptr);
    const uint32_t figure = first->object_id;
    // The patch stands on the ground as it lies: its height is the answer of ase-gis under its centre, a number. The
    // answer comes some frames after the boot (ctest runs this case alone on a fresh host, ase-adp-godot-figure-level,
    // so no case before it advanced the frames): frames advance until the patch carries it, bounded like every other
    // wait of a figure case.
    uint32_t ground_frames = 0u;
    while (!std::isfinite(test::patch_at(resources, 0u).y) && ground_frames < kFigureBoundFrames) {
        advance_frames(resources, 1u);
        ++ground_frames;
    }
    CAPTURE(ground_frames);  // kFigureBoundFrames: ase-gis never answered a height under the centre of the patch
    const VivariumPatchView before = test::patch_at(resources, 0u);
    REQUIRE(std::isfinite(before.y));

    CHECK(resources.level(before.object_id, figure) == ase::kernel::HostStatusOk);
    // The order names the figure, and the corners of the patch are worked by its stabs.
    CHECK(frames_carry(resources, "levelling by figure"));
    CHECK(frames_carry(resources, "stab(s) filed in this pass"));

    // The target is the ground under the centre when the order was given: frames advance until every place well
    // inside the patch stands within half a stab step of it, a bounded number; the count shows places stood there.
    // The ground is read where the view draws it, on the skin raster (ground_raster lays the tiles the frames read
    // down, get_height answers on the triangles the shader draws): a chunk the skin carries gets no row on the
    // terrain sample port (RenderDataHubGrndPubSystem STEP 2d), so get_terrain stays empty under the patch.
    const double inner_m = kLevelInnerShare * test::kPatchHalfM;
    uint32_t inside = 0u;
    bool level = false;
    for (uint32_t frame = 0u; frame < kLevelBoundFrames && !level; ++frame) {
        advance_frames(resources, 1u);
        const GodotGrndRstResourceManager& skin = resources.ground_raster();
        const double chunk_m = static_cast<double>(skin.get_chunk_m());
        inside = 0u;
        level = true;
        for (double dx = -inner_m; dx <= inner_m; dx += kLevelProbeStepM) {
            for (double dz = -inner_m; dz <= inner_m; dz += kLevelProbeStepM) {
                double ground = 0.0;
                if (dx * dx + dz * dz < inner_m * inner_m && chunk_m > 0.0 &&
                    skin.get_height(before.x + dx, before.z + dz, chunk_m, ground)) {
                    ++inside;
                    level = level && std::fabs(ground - before.y) <= kStabHalfStepM;
                }
            }
        }
        level = level && inside > 0u;
    }
    CHECK(inside > 0u);
    CHECK(level);
    // The centre decides the level, and the stabs bring the ground to it: the stem base stays where it stood.
    CHECK(test::patch_at(resources, 0u).y == doctest::Approx(before.y).epsilon(kStabHalfStepM));

    // An object the plugin does not know is taken by the port and levels nothing; every patch stays laid.
    CHECK(resources.level(GODOT_NO_OBJECT - 1u, figure) == ase::kernel::HostStatusOk);
    advance_frames(resources, kFigureBoundFrames);
    CHECK(test::laid_patch_count(resources) == 4u);
}

}  // namespace ase::adp::godot
