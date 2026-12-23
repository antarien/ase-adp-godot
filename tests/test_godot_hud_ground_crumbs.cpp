/**
 * ASE ADAPTER TESTS - THE LOOSENED SOIL IS A LAYER OF THE GROUND MATERIAL, WITHOUT GODOT
 *
 * @file        test_godot_hud_ground_crumbs.cpp
 * @design      DSGN_066
 * @brief       Pins that the loosened soil (PLAN_ASE_VIVARIUM_PHASE_06_HUD row N08) is handed to the ground material
 *              as global shader parameters and is never drawn over the picture as an ellipse with a hard rim
 * @description Host test ase-adp-godot-crumbs-test. GroundCrumbs::paint needs Godot's RenderingServer, so the test
 *              reads the sources in the tree: every global the header names (ground_loose, _rect, _soil, _shape,
 *              _grain) is set by paint, declared in SHA's paint uniforms, defaulted in the shader globals of the
 *              project and mixed into the ground colour by SHA's paint; a frame without a raster hands alpha 0; and
 *              paint calls no drawing of a canvas. A relapse to the ellipse fails here and never only in the window
 *              (B1096).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-30
 * @modified    2026-12-09
 * @version     00.00.01.00004 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>

#include <string>
#include <utility>

namespace {

// the adapter's folder, from this tests/ folder
std::string adapter_dir() {
    return std::string(ASE_ADP_GODOT_DIR);
}

// a file of the tree, from the root of the repository (two folders above the adapter)
std::string root_text(const char* relative) {
    const std::string root = ase::fileio::parent_of(ase::fileio::parent_of(adapter_dir()));
    return ase::fileio::read_text(ase::fileio::path_join(root, relative));
}

// a file of the adapter
std::string adapter_text(const char* relative) {
    return ase::fileio::read_text(ase::fileio::path_join(adapter_dir(), relative));
}

// true when `source` holds `needle`
bool holds(const std::string& source, const std::string& needle) {
    return source.find(needle) != std::string::npos;
}

// the constant of the header, its name in the shader
const std::pair<const char*, const char*> LOOSE_GLOBALS[] = {
    {"GODOT_GROUND_LOOSE", "ground_loose"},
    {"GODOT_GROUND_LOOSE_RECT", "ground_loose_rect"},
    {"GODOT_GROUND_LOOSE_SOIL", "ground_loose_soil"},
    {"GODOT_GROUND_LOOSE_SHAPE", "ground_loose_shape"},
    {"GODOT_GROUND_LOOSE_GRAIN", "ground_loose_grain"},
};

}  // namespace

TEST_CASE("N08: every global of the loosened soil is set by paint, declared by SHA and defaulted by the project") {
    const std::string header = adapter_text("include/ase/adp/godot/godot_hud_ground_crumbs.hpp");
    const std::string paint = adapter_text("src/godot_hud_ground_crumbs.cpp");
    const std::string uniforms = root_text("clients/sha-client-web/sha-web-shader/godot/ground_paint_uniforms.gdshaderinc");
    const std::string project = root_text("clients/avt-client-android/godot/project.godot");
    REQUIRE_FALSE(header.empty());
    REQUIRE_FALSE(paint.empty());
    REQUIRE_FALSE(uniforms.empty());
    REQUIRE_FALSE(project.empty());

    for (const std::pair<const char*, const char*>& global : LOOSE_GLOBALS) {
        const std::string key = global.first;
        const std::string name = global.second;
        // the header names the global once, the shader by the same word
        CHECK_MESSAGE(holds(header, key + " = \"" + name + "\""), key);
        // paint hands it to the RenderingServer, on its own line or after a break
        const bool handed = holds(paint, "global_shader_parameter_set(" + key + ",") ||
                            holds(paint, "global_shader_parameter_set(\n        " + key + ",");
        CHECK_MESSAGE(handed, key);
        // SHA's paint declares it as a global uniform, the project gives it a default
        CHECK_MESSAGE(holds(uniforms, "global uniform "), name);
        CHECK_MESSAGE(holds(uniforms, " " + name + ";"), name);
        CHECK_MESSAGE(holds(project, "\n" + name + "={"), name);
    }
}

TEST_CASE("N08: SHA's paint mixes the crumbly soil into the ground colour only while a raster stands") {
    const std::string mix = root_text("clients/sha-client-web/sha-web-shader/godot/ground_paint.gdshaderinc");
    const std::string paint = adapter_text("src/godot_hud_ground_crumbs.cpp");
    REQUIRE_FALSE(mix.empty());
    REQUIRE_FALSE(paint.empty());
    // the layer opens on the alpha of the soil colour and reads the raster as a texture of the ground material
    CHECK(holds(mix, "ground_loose_soil.a > 0.5"));
    CHECK(holds(mix, "texture(ground_loose,"));
    // a frame without a raster hands alpha 0, so the default paints nothing
    CHECK(holds(paint, "global_shader_parameter_set(GODOT_GROUND_LOOSE_SOIL, ::godot::Color(0.0f, 0.0f, 0.0f, 0.0f))"));
}

TEST_CASE("N08: no ellipse over the picture - paint takes no canvas and calls no drawing") {
    const std::string header = adapter_text("include/ase/adp/godot/godot_hud_ground_crumbs.hpp");
    const std::string paint = adapter_text("src/godot_hud_ground_crumbs.cpp");
    REQUIRE_FALSE(header.empty());
    REQUIRE_FALSE(paint.empty());
    CHECK_FALSE(holds(paint, "draw_"));
    CHECK_FALSE(holds(paint, "CanvasItem"));
    CHECK_FALSE(holds(header, "CanvasItem"));
    // the positive control: the reading finds a word that stands in the source
    CHECK(holds(paint, "GroundCrumbs::paint"));
}

TEST_CASE("T.29 point 1: a loosen stroke works on the square block of the raster, never on a round area") {
    const std::string bridge = adapter_text("src/godot_vivarium_hud_loose.cpp");
    const std::string reticle = adapter_text("src/godot_hud_ground_reticle.cpp");
    REQUIRE_FALSE(bridge.empty());
    REQUIRE_FALSE(reticle.empty());
    // the bridge loosens every point within the half side along both axes, alike, as TerrainMutCultSystem does
    CHECK(holds(bridge, "void VivariumLooseBridge::loosen(double x, double z, double half_m)"));
    CHECK(holds(bridge, "ase::math::abs(dx) > half_m"));
    CHECK(holds(bridge, "ase::math::abs(dz) > half_m"));
    CHECK(holds(bridge, "point = ase::math::min(1.0, point + gain_);"));
    // no distance in the plane and no fall-off with it
    CHECK_FALSE(holds(bridge, "dx * dx + dz * dz) / "));
    CHECK_FALSE(holds(bridge, "reach * reach"));
    // the reticle draws the block's outline for the brush verb, the ring stays the mark of a point verb
    CHECK(holds(reticle, "block_outline(*now.ground, *now.anchor, now.brush_x, now.brush_z, reach, steps, points)"));
    CHECK(holds(reticle, "const bool point_verb = code == GODOT_HUD_VERB_OP_BED || code == GODOT_HUD_VERB_OP_MEASURE;"));
    // the terrain owner of the same stroke loosens the same block: the half side along both axes
    const std::string owner = root_text("modules/ase-terrain/src/mutation/terrain_mut_cult_sys.cpp");
    REQUIRE_FALSE(owner.empty());
    CHECK(holds(owner, "gap <= blck.half"));
}

TEST_CASE("T.24 point 8: levelled ground is marked on whole levelling tiles, the skin shader tests a square") {
    const std::string scene = adapter_text("src/godot_vivarium_scene.cpp");
    const std::string shader = root_text("clients/sha-client-web/sha-web-shader/godot/ground_clip.gdshader");
    REQUIRE_FALSE(scene.empty());
    REQUIRE_FALSE(shader.empty());
    // fill_ground lays every patch and every area the player levelled on whole tiles of the skin record's edge
    CHECK(holds(scene, "const float tile_m = skin.get_tile_m();"));
    CHECK(holds(scene, "push_tile_blocks(static_cast<float>(patch->x), static_cast<float>(patch->z)"));
    CHECK(holds(scene, "push_tile_blocks(flat.x, flat.z, flat.half, static_cast<float>(ground), tile_m, discs);"));
    CHECK(holds(scene, "ase::math::floor((x - half) / tile_m) * tile_m"));
    CHECK(holds(scene, "ase::math::ceil((x + half) / tile_m) * tile_m"));
    // the skin shader marks a square, never a disc
    CHECK(holds(shader, "soil = max(soil, step(max(off.x, off.y), mark_disc[d].z));"));
    CHECK_FALSE(holds(shader, "step(dot(off, off), mark_disc[d].z * mark_disc[d].z)"));
}

TEST_CASE("T.25a point 5: a levelling raster shader missing from the package leaves the ground bare and raises the panel") {
    const std::string view = adapter_text("src/ground/godot_grnd_flat_view.cpp");
    const std::string skin = adapter_text("src/ground/godot_vivarium_ground_skin.cpp");
    REQUIRE_FALSE(view.empty());
    REQUIRE_FALSE(skin.empty());
    // draw_ground_flat hangs no pass without a shader: the ground stays as the skin draws it, no stand-in shader
    const size_t guard = view.find("if (state.material->get_shader().is_null()) {");
    const size_t pass = view.find("skin.material->set_next_pass(state.material);");
    REQUIRE(guard != std::string::npos);
    REQUIRE(pass != std::string::npos);
    CHECK(guard < pass);
    CHECK(view.find("hide(clip, state);", guard) < pass);
    // the view names the file on its error panel, once
    CHECK(holds(skin, "flat->get_shader().is_null() && failure_text_.is_empty()"));
    CHECK(holds(skin, "fail_hud(std::string(\"levelling raster shader missing \") + GODOT_GROUND_FLAT_SHADER_FILE);"));
}
