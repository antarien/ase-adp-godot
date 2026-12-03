/**
 * ASE ADAPTER TESTS - THE DETAIL LEVEL OF A FIGURE FOLLOWS WHAT THE CAMERA OF THE FRAME SHOWS, WITHOUT GODOT
 *
 * @file        test_godot_figure_level_draw.cpp
 * @design      DSGN_030
 * @brief       Pins that the detail level of every figure is chosen once the camera of the frame stands, from the
 *              body as it is drawn in that frame, and that one place alone notes the drawn level (register F1712)
 * @description Host test ase-adp-godot-figlevel-test. The level step needs a Camera3D and the figure nodes of a
 *              running scene, so the test reads the sources in the tree: the view calls figure_draw_levels after
 *              aim_figure_camera, fill_figures chooses no level any more, and figure_draw_levels measures from the
 *              scene's camera to the drawn body. Chosen inside fill_figures, before the camera was aimed and from
 *              the port's record, every step of the port ahead of the drawn body moved the level for one frame and
 *              back, a mesh swap and a line of the level line each (window walk 2026-12-03). A guard that falls
 *              away fails here and never only in the window.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @register    F1712
 * @created     2026-12-03
 * @modified    2026-12-03
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>

#include <cstddef>
#include <string>

namespace {

// a file of the tree, from the adapter's folder
std::string tree_text(const char* relative) {
    const std::string adapter = ase::fileio::parent_of(ase::fileio::parent_of(__FILE__));
    return ase::fileio::read_text(ase::fileio::path_join(adapter, relative));
}

// how often `needle` stands in `source`
std::size_t count_of(const std::string& source, const char* needle) {
    std::size_t found = 0;
    const std::string wanted(needle);
    for (std::size_t at = source.find(wanted); at != std::string::npos; at = source.find(wanted, at + wanted.size())) {
        ++found;
    }
    return found;
}

// the body of fill_figures: from its definition to the definition that follows it (aim_figure_camera)
std::string fill_figures_body(const std::string& scene) {
    const std::size_t from = scene.find("void fill_figures(");
    const std::size_t to = scene.find("bool aim_figure_camera(", from == std::string::npos ? 0 : from);
    return from == std::string::npos || to == std::string::npos ? std::string() : scene.substr(from, to - from);
}

}  // namespace

TEST_CASE("F1712: the detail level of a figure is chosen after the camera of the frame stands, from the drawn body") {
    const std::string view = tree_text("src/godot_vivarium_figure.cpp");
    const std::string scene = tree_text("src/godot_figure_scene.cpp");
    const std::string level = tree_text("src/godot_figure_level.cpp");
    const std::string query = tree_text("src/godot_figure_query.cpp");
    REQUIRE_FALSE(view.empty());
    REQUIRE_FALSE(scene.empty());
    REQUIRE_FALSE(level.empty());
    REQUIRE_FALSE(query.empty());

    SUBCASE("entry: the view calls the level step after it aimed the camera of this frame") {
        const std::size_t aimed = view.find("aim_figure_camera(scene_state_.scene_, camera)");
        const std::size_t levelled = view.find("figure_draw_levels(scene_state_.scene_, figures,");
        REQUIRE(aimed != std::string::npos);
        REQUIRE(levelled != std::string::npos);
        CHECK(aimed < levelled);
    }

    SUBCASE("repetition: one place notes the drawn level, from the scene's camera to the body as drawn") {
        const std::string fill = fill_figures_body(scene);
        REQUIRE_FALSE(fill.empty());
        CHECK(count_of(fill, "figure_level_for(") == 0);
        CHECK(count_of(fill, "kFigureMetaLevelDrawn") == 0);
        CHECK(count_of(view + scene + level, "set_meta(kFigureMetaLevelDrawn") == 1);
        CHECK(count_of(level, "set_meta(kFigureMetaLevelDrawn") == 1);
        CHECK(count_of(level, "figure_child_of<::godot::Camera3D>(scene, GODOT_PLANT_CAMERA)") == 1);
        CHECK(count_of(level, "distance_to(body->get_global_position() + lift)") == 1);
    }

    SUBCASE("end: the level line reads the level the step noted, once per change") {
        CHECK(count_of(query, "body->get_meta(kFigureMetaLevelDrawn)") == 1);
        CHECK(count_of(query, "body->set_meta(kFigureMetaLevelNoted, drawn)") == 1);
    }
}
