/**
 * ASE ADAPTER TESTS - GODOT HOST VESSEL OF THE FIGURE
 *
 * @file        test_godot_host_vessel.cpp
 * @design      DSGN_024
 * @brief       Pins what the gear, fill and drain ports of one game host carry for the vessel the figure bears
 * @description PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.10 and 07.14, against the real bundle with the configuration of
 *              test_godot_host_support.hpp and the figure ports of the client's start configuration
 *              (test_godot_host_figure_support.hpp): a vessel of the gear port carries the litres of ase-equipment
 *              and every other piece none (usecase:100367 water a patch), the fill and drain ports file the
 *              requests of the figure while the level stays ase-equipment's (usecase:100399 carry brook water),
 *              and a fill never lowers the litres of the vessel the figure bears - the rise of those litres is what
 *              fires the bend at the brook in the scene (07.14).
 *
 *              ONE GAME HOST PER RUN, in its own executable beside test_godot_host_figure.cpp (the body, the gear
 *              and the motion of the figure) and test_godot_host_prune.cpp (the cut of the figure): ctest bounds
 *              each executable at TEST_TIMEOUT_S of clients/avt-client-android/build.sh, and the frames of every
 *              figure case on one host ran past it (register B1074).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100399 - carry brook water
 * @actor       Groundwater Simulator (GROUNDWSIM)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_figure_support.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/kernel/kernel_embedded_host.hpp>

#include <cmath>
#include <cstdint>
#include <string>

namespace ase::adp::godot {

using test::AdapterEnvironment;
using test::advance_frames;
using test::figure_environment;
using test::frames_carry;
using test::kFigureBoundFrames;
using test::the_figure;

TEST_CASE("usecase:100367 water a patch: a vessel of the gear port carries the litres of ase-equipment, every other piece none") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    REQUIRE(the_figure(resources) != nullptr);
    const uint32_t can = ase::kernel::KernelEmbeddedHost::name_id("regador");
    CHECK(resources.hold_figure(resources.get_figures().front().object_id, can) == ase::kernel::HostStatusOk);
    advance_frames(resources, kFigureBoundFrames);

    for (const VivariumFigureGearView& piece : resources.get_figure_gear()) {
        if (piece.vessel) {
            CHECK(piece.kind == can);
            CHECK(std::isfinite(piece.water_l));
            CHECK(piece.water_l >= 0.0);
        } else {
            CHECK(piece.water_l == 0.0);
        }
    }
}

TEST_CASE("usecase:100399 carry brook water: the fill and drain ports file the requests of the figure, the level stays ase-equipment's") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    REQUIRE(the_figure(resources) != nullptr);
    const uint32_t figure = resources.get_figures().front().object_id;
    const uint32_t can = ase::kernel::KernelEmbeddedHost::name_id("regador");
    CHECK(resources.hold_figure(figure, can) == ase::kernel::HostStatusOk);
    advance_frames(resources, kFigureBoundFrames);

    // The fill names no litres; ase-pl-avatar files it, whether the cell under the figure holds water decides
    // ase-equipment (GIS_HYD_CELL_DEPTH), so the vessel holds 0 up to its room and never a level the view set.
    CHECK(resources.fill_figure(figure) == ase::kernel::HostStatusOk);
    CHECK(frames_carry(resources, "fills its vessel, fill request filed"));
    // The release names the patch the water falls on (N0517): the patch of place 0 the shared configuration lays,
    // whose soil column ase-equipment wets - the same patch object the scene hands on from get_patch_at.
    const VivariumPatchView* patch = resources.get_patch_at(0u);
    REQUIRE(patch != nullptr);
    CHECK(resources.drain_figure(figure, 1.0, patch->object_id) == ase::kernel::HostStatusOk);
    CHECK(frames_carry(resources, "lets 1 litres go over patch " + std::to_string(patch->object_id) +
                                      ", drain request filed"));
    for (const VivariumFigureGearView& piece : resources.get_figure_gear()) {
        if (piece.vessel) {
            CHECK(std::isfinite(piece.water_l));
            CHECK(piece.water_l >= 0.0);
        }
    }

    // A figure the host does not know is the plugin's to refuse: the port still takes the request.
    CHECK(resources.drain_figure(0u, 1.0, patch->object_id) == ase::kernel::HostStatusOk);
}

TEST_CASE("07.14 usecase:101611 the bend at the brook: the vessel the figure bears stands in the gear port and a fill never lowers its litres") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    REQUIRE(the_figure(resources) != nullptr);
    const uint32_t figure = resources.get_figures().front().object_id;
    const uint32_t can = ase::kernel::KernelEmbeddedHost::name_id("regador");
    CHECK(resources.hold_figure(figure, can) == ase::kernel::HostStatusOk);
    advance_frames(resources, kFigureBoundFrames);

    // The scene fires the bend when the litres of the vessel its figure bears rise between two frames
    // (godot_figure_scene.cpp, carried_water): it finds that vessel by bearer, so every vessel names a figure of
    // the body port, and the level it compares is ase-equipment's, read again after the fill.
    double before = 0.0;
    for (const VivariumFigureGearView& piece : resources.get_figure_gear()) {
        if (piece.vessel && piece.bearer == figure) {
            before = piece.water_l;
        }
    }
    CHECK(resources.fill_figure(figure) == ase::kernel::HostStatusOk);
    advance_frames(resources, kFigureBoundFrames);
    for (const VivariumFigureGearView& piece : resources.get_figure_gear()) {
        if (!piece.vessel) {
            continue;
        }
        bool borne = false;
        for (const VivariumFigureView& body : resources.get_figures()) {
            borne = borne || body.object_id == piece.bearer;
        }
        CHECK(borne);
        if (piece.bearer == figure) {
            CHECK(std::isfinite(piece.water_l));
            CHECK(piece.water_l >= before);
        }
    }
}

}  // namespace ase::adp::godot
