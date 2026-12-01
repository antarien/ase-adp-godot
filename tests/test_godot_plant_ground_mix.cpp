/**
 * ASE ADAPTER TESTS - GROUND MIX OF THE PLANT VIEW WITHOUT GODOT
 *
 * @file        test_godot_plant_ground_mix.cpp
 * @design      DSGN_066
 * @brief       Pins the shares of sand, grass and dirt per ground vertex, their bytes on CUSTOM0 and their patch
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.11, the ground mix of the 3D view without a Godot type: the
 *              shares the ground mix port ptg.ground.mix.v1 carried lie per vertex as they came (mix_ground), four
 *              zeros where no record named the sample; encode_ground writes them on CUSTOM0 as four floats beside
 *              colour and texture coordinates, ground_code_holds holds them against the bytes Godot made, and
 *              patch_ground writes a share that moved and no other attribute. The shares and the byte layout of the
 *              cases are numbers of the test, on purpose - shares a float holds exactly and the layout of an
 *              uncompressed surface with CUSTOM0 as RenderingServer names it - never a value of the adapter. The
 *              shader side - the uniforms sand_color and rock_color - stands in test_godot_plant_ground.cpp, which
 *              reads the shader file. PLAN_ASE_VIVARIUM_PHASE_11_TERR T.23 point 6: a gallery sample's wall pair and
 *              rock class lie on CUSTOM1 beside the mix, four zeros on the open ground, none at all on a ground
 *              without a gallery; a gallery sample on such a ground is no patch but a new build.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Care View Supplier (CARESUPPLY)
 * @created     2026-11-29
 * @modified    2026-12-01
 * @version     00.00.02.00002 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_plant_ground.hpp>

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace ase::adp::godot {

namespace {

/**
 * Three samples in a row as GodotHostResourceManager::read_terrain hands them: the first two named by a mix record
 * (sand, grass and dirt as the port carried them), the third by none, so its shares stand at NaN.
 */
std::vector<VivariumTerrainView> mixed_samples() {
    std::vector<VivariumTerrainView> samples(3u);
    for (uint32_t i = 0u; i < 3u; ++i) {
        samples[i].object_id = i + 1u;
        samples[i].x = static_cast<double>(i);
        samples[i].ny = 1.0;
    }
    samples[0].sand = 0.5;
    samples[0].grass = 0.25;
    samples[0].dirt = 0.125;
    samples[1].sand = 0.0;
    samples[1].grass = 1.0;
    samples[1].dirt = 0.0;
    samples[2].sand = std::nan("");
    samples[2].grass = std::nan("");
    samples[2].dirt = std::nan("");
    return samples;
}

/** The float whose four bytes stand at `at` in `bytes`, the lowest first. */
float float_at(const std::vector<uint8_t>& bytes, std::size_t at) {
    const uint32_t bits = static_cast<uint32_t>(bytes[at]) | (static_cast<uint32_t>(bytes[at + 1u]) << 8u) |
                          (static_cast<uint32_t>(bytes[at + 2u]) << 16u) | (static_cast<uint32_t>(bytes[at + 3u]) << 24u);
    return std::bit_cast<float>(bits);
}

/**
 * The surface of those samples as Godot lays an uncompressed one with CUSTOM0: places and normals in the vertex
 * stream (16 bytes each), colour, texture coordinates and the mix in the attribute stream (28 bytes each, the mix
 * at 12). Every vertex encoded.
 */
PlantGroundSurface mixed_surface(const std::vector<VivariumTerrainView>& samples) {
    PlantGroundSurface surface;
    (void)build_ground(samples, {}, surface.arrays, surface.slots);
    (void)mark_ground({}, {}, surface.arrays);
    (void)mix_ground(samples, surface);
    surface.layout = PlantGroundLayout{0u, 12u, 36u, 4u, 0u, 4u, 28u, 12u};
    surface.vertex_bytes.assign(48u, 0u);
    surface.attribute_bytes.assign(84u, 0u);
    for (uint32_t v = 0u; v < 3u; ++v) {
        (void)encode_ground(surface, v);
    }
    surface.patchable = ground_code_holds(surface);
    return surface;
}

}  // namespace

TEST_CASE("03.11: the ground mix lies per vertex as the mix port carried it, four zeros where no record named it") {
    const std::vector<VivariumTerrainView> samples = mixed_samples();
    PlantGroundSurface surface;
    (void)build_ground(samples, {}, surface.arrays, surface.slots);
    CHECK(mix_ground(samples, surface) == 2u);
    REQUIRE(surface.mix.size() == 12u);
    const std::vector<float> laid = {0.5f, 0.25f, 0.125f, 1.0f, 0.0f, 1.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    for (std::size_t i = 0u; i < laid.size(); ++i) {
        CHECK_MESSAGE(surface.mix[i] == laid[i], i);
    }
}

TEST_CASE("03.11: the mix is written on CUSTOM0 as four floats, and a share that moves rewrites only it") {
    std::vector<VivariumTerrainView> samples = mixed_samples();
    PlantGroundSurface surface = mixed_surface(samples);
    REQUIRE(surface.patchable);
    // the first vertex: sand, grass, dirt and 1 behind colour and texture coordinates
    CHECK(float_at(surface.attribute_bytes, 12u) == 0.5f);
    CHECK(float_at(surface.attribute_bytes, 16u) == 0.25f);
    CHECK(float_at(surface.attribute_bytes, 20u) == 0.125f);
    CHECK(float_at(surface.attribute_bytes, 24u) == 1.0f);
    // the third vertex: no record named it, so alpha 0 and the shader keeps the cover
    CHECK(float_at(surface.attribute_bytes, 2u * 28u + 24u) == 0.0f);

    // the positive control sees a mix byte that is not the code
    PlantGroundSurface off = surface;
    off.attribute_bytes[12u] ^= 0x01u;
    CHECK_FALSE(ground_code_holds(off));

    // a record names the third sample now: only its attributes are written, no place and no normal
    samples[2].sand = 0.25;
    samples[2].grass = 0.5;
    samples[2].dirt = 0.125;
    REQUIRE(patch_ground(samples, {}, {}, {}, surface));
    CHECK(surface.positions.begin == surface.positions.end);
    CHECK(surface.normals.begin == surface.normals.end);
    CHECK(surface.attributes.begin == 2u * 28u);
    CHECK(surface.attributes.end == 3u * 28u);
    CHECK(float_at(surface.attribute_bytes, 2u * 28u + 12u) == 0.25f);
    CHECK(float_at(surface.attribute_bytes, 2u * 28u + 16u) == 0.5f);
    CHECK(float_at(surface.attribute_bytes, 2u * 28u + 20u) == 0.125f);
    CHECK(float_at(surface.attribute_bytes, 2u * 28u + 24u) == 1.0f);

    // nothing moved since: the patch writes nothing
    REQUIRE(patch_ground(samples, {}, {}, {}, surface));
    CHECK(surface.attributes.begin == surface.attributes.end);

    // bytes too short for the mix of a vertex: encode_ground writes nothing and says so
    surface.attribute_bytes.resize(2u * 28u + 20u);
    CHECK_FALSE(encode_ground(surface, 2u));
}

TEST_CASE("T.23 point 6: a gallery sample's wall pair and rock lie on CUSTOM1, the open ground's four zeros") {
    // the open ground carries no gallery: no CUSTOM1 at all, and a gallery sample arriving there is a new build
    std::vector<VivariumTerrainView> samples = mixed_samples();
    PlantGroundSurface open = mixed_surface(samples);
    CHECK(open.wall.empty());
    REQUIRE(open.patchable);
    samples[1].wall_u = 2.5;
    samples[1].wall_v = -1.0;
    samples[1].rock = 5.0;
    CHECK_FALSE(patch_ground(samples, {}, {}, {}, open));

    // the second sample lies on a gallery: all rock, its wall pair and the rock class of its chunk
    samples[1].sand = 0.0;
    samples[1].grass = 0.0;
    samples[1].dirt = 0.0;
    PlantGroundSurface surface;
    (void)build_ground(samples, {}, surface.arrays, surface.slots);
    (void)mark_ground({}, {}, surface.arrays);
    CHECK(mix_ground(samples, surface) == 2u);
    REQUIRE(surface.wall.size() == 12u);
    const std::vector<float> laid = {0.0f, 0.0f, 0.0f, 0.0f, 2.5f, -1.0f, 5.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f};
    for (std::size_t i = 0u; i < laid.size(); ++i) {
        CHECK_MESSAGE(surface.wall[i] == laid[i], i);
    }

    // an uncompressed surface with CUSTOM0 and CUSTOM1: colour, texture coordinates, mix at 12, gallery at 28 (44 each)
    surface.layout = PlantGroundLayout{0u, 12u, 36u, 4u, 0u, 4u, 44u, 12u, 28u};
    surface.vertex_bytes.assign(48u, 0u);
    surface.attribute_bytes.assign(132u, 0u);
    for (uint32_t v = 0u; v < 3u; ++v) {
        REQUIRE(encode_ground(surface, v));
    }
    surface.patchable = ground_code_holds(surface);
    REQUIRE(surface.patchable);
    CHECK(float_at(surface.attribute_bytes, 44u + 28u) == 2.5f);
    CHECK(float_at(surface.attribute_bytes, 44u + 32u) == -1.0f);
    CHECK(float_at(surface.attribute_bytes, 44u + 36u) == 5.0f);
    CHECK(float_at(surface.attribute_bytes, 44u + 40u) == 1.0f);
    CHECK(float_at(surface.attribute_bytes, 40u) == 0.0f);

    // the positive control sees a gallery byte of the first vertex, the one ground_code_holds codes, that is not the code
    PlantGroundSurface off = surface;
    off.attribute_bytes[28u] ^= 0x01u;
    CHECK_FALSE(ground_code_holds(off));

    // ase-gis files another rock class for the chunk: only the second vertex's attributes are written
    samples[1].rock = 7.0;
    REQUIRE(patch_ground(samples, {}, {}, {}, surface));
    CHECK(surface.positions.begin == surface.positions.end);
    CHECK(surface.attributes.begin == 44u);
    CHECK(surface.attributes.end == 2u * 44u);
    CHECK(float_at(surface.attribute_bytes, 44u + 36u) == 7.0f);

    // bytes too short for the gallery of a vertex: encode_ground writes nothing and says so
    surface.attribute_bytes.resize(2u * 44u + 40u);
    CHECK_FALSE(encode_ground(surface, 2u));
}

}  // namespace ase::adp::godot
