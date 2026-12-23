/**
 * ASE ADAPTER TESTS - GODOT HOST SCENE PORTS
 *
 * @file        test_godot_host_scene.cpp
 * @design      DSGN_021
 * @brief       Pins what the scene ports of one game host carry to the view: organ templates, sky, ground, stem bases
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.11, against the real bundle with the configuration and the
 *              game host of test_godot_host_support.hpp: the template ports carry the three organ templates
 *              of ase-render-data once (usecase:101011 tessellate the organ templates), the sky port lights the
 *              scene, the terrain and ground cell ports lay the ground, and the patch records carry the
 *              stem bases ase-terrain levelled. The checks pin properties of the ports, never a number the
 *              view would choose: a unit normal, a closed set of indices, a front face facing outward.
 *
 *              ONE GAME HOST PER RUN, beside the one of test_godot_host.cpp in its own executable: these
 *              cases only read, and the host goes with the process.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-10-18
 * @modified    2026-12-05
 * @version     00.00.21.00031 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/template/types.hpp>
#include <ase/adp/godot/types.hpp>
#include <ase/math/math.hpp>

#include <cmath>
#include <cstdint>
#include <unordered_map>

namespace ase::adp::godot {

using test::AdapterEnvironment;
using test::advance_frames;
using test::environment;
using test::kPatchCentres;
using test::patch_at;

namespace {

/** The key of one template corner: its code above its index. */
uint64_t corner_key(uint32_t code, uint32_t index) {
    return (static_cast<uint64_t>(code) << 32u) | index;
}

}  // namespace

TEST_CASE("usecase:101011 tessellate the organ templates: the template ports carry the three templates once, each a closed set facing outward") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;

    // ase-render-data builds the templates in the Initialization of its host and publishes their rows in
    // the Observation; the plugin reads them in the Reception and lays them in the Production after.
    constexpr uint32_t kBoundFrames = 32u;
    for (uint32_t frame = 0u; frame < kBoundFrames && resources.get_template_triangles().empty(); ++frame) {
        advance_frames(resources, 1u);
    }
    REQUIRE(!resources.get_template_corners().empty());
    REQUIRE(!resources.get_template_triangles().empty());
    const uint64_t generation = resources.template_generation();

    // every code has corners and triangles; every corner index stands once per code, with a unit normal
    std::unordered_map<uint64_t, const VivariumTemplateCornerView*> corner_of;
    uint32_t corners[GODOT_TMPL_COUNT] = {};
    uint32_t triangles[GODOT_TMPL_COUNT] = {};
    for (const VivariumTemplateCornerView& corner : resources.get_template_corners()) {
        REQUIRE(corner.code < GODOT_TMPL_COUNT);
        CHECK(corner_of.emplace(corner_key(corner.code, corner.index), &corner).second);
        corners[corner.code] += 1u;
        const float length = ase::math::sqrt(static_cast<float>(corner.nx * corner.nx + corner.ny * corner.ny +
                                                                corner.nz * corner.nz));
        CHECK(length == doctest::Approx(1.0).epsilon(1.0e-4));
    }
    // every triangle names three corners of its own code, clockwise seen from outside - Godot's front face:
    // the cross product of its first two edges points against the normal of its first corner
    for (const VivariumTemplateTriangleView& tri : resources.get_template_triangles()) {
        REQUIRE(tri.code < GODOT_TMPL_COUNT);
        triangles[tri.code] += 1u;
        const auto a = corner_of.find(corner_key(tri.code, tri.a));
        const auto b = corner_of.find(corner_key(tri.code, tri.b));
        const auto c = corner_of.find(corner_key(tri.code, tri.c));
        REQUIRE(a != corner_of.end());
        REQUIRE(b != corner_of.end());
        REQUIRE(c != corner_of.end());
        const double e1x = b->second->x - a->second->x;
        const double e1y = b->second->y - a->second->y;
        const double e1z = b->second->z - a->second->z;
        const double e2x = c->second->x - a->second->x;
        const double e2y = c->second->y - a->second->y;
        const double e2z = c->second->z - a->second->z;
        const double turn = (e1y * e2z - e1z * e2y) * a->second->nx + (e1z * e2x - e1x * e2z) * a->second->ny +
                            (e1x * e2y - e1y * e2x) * a->second->nz;
        CHECK(turn < 0.0);
    }
    for (uint32_t code = 0u; code < GODOT_TMPL_COUNT; ++code) {
        CHECK(corners[code] > 0u);
        CHECK(triangles[code] > 0u);
    }
    // the fine cylinder has more corners than the coarse one: that is the line the order budget moves
    CHECK(corners[GODOT_TMPL_FINE] > corners[GODOT_TMPL_CORS]);
    // the bent 3 x 3 leaf has more corners and triangles than the flat card of the far band (TREEGEN T.6), and
    // both leaves carry their two faces: an even number of corners and of triangles each
    CHECK(corners[GODOT_TMPL_LEAF] > corners[GODOT_TMPL_LEAF_CORS]);
    CHECK(triangles[GODOT_TMPL_LEAF] > triangles[GODOT_TMPL_LEAF_CORS]);
    CHECK(corners[GODOT_TMPL_LEAF_CORS] % 2u == 0u);
    CHECK(triangles[GODOT_TMPL_LEAF_CORS] % 2u == 0u);

    // the templates are read once and kept: more frames leave the set and its generation as they are
    advance_frames(resources, 8u);
    CHECK(resources.template_generation() == generation);
    CHECK(!resources.get_template_triangles().empty());
}

TEST_CASE("03.11: the sky port lights the scene - a unit sun direction, colours as shares, a fog that begins before it is full") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;

    // ase-pl-sky lays its four records in every Production run once its light pipeline has written
    // the manager's state (Modulation, 2 Hz) - a few frames of a quarter second after the start.
    constexpr uint32_t kBoundFrames = 32u;
    for (uint32_t frame = 0u; frame < kBoundFrames && !resources.get_sky().known; ++frame) {
        advance_frames(resources, 1u);
    }
    const VivariumSkyView& sky = resources.get_sky();
    REQUIRE(sky.known);
    const float length = ase::math::sqrt(static_cast<float>(sky.sun_x * sky.sun_x + sky.sun_y * sky.sun_y +
                                                            sky.sun_z * sky.sun_z));
    CHECK(length == doctest::Approx(1.0).epsilon(1.0e-4));
    for (const double share : {sky.sun_r, sky.sun_g, sky.sun_b, sky.sun_disc_r, sky.sun_disc_g, sky.sun_disc_b,
                               sky.ambient_r, sky.ambient_g, sky.ambient_b, sky.background_r, sky.background_g,
                               sky.background_b, sky.fog_r, sky.fog_g, sky.fog_b}) {
        CHECK(share >= 0.0);
        CHECK(share <= 1.0);
    }
    // usecase:101276: the disc is the sunlight darkened by the obscuration of an eclipse, never brighter than it
    CHECK(sky.sun_disc_r <= sky.sun_r);
    CHECK(sky.sun_disc_g <= sky.sun_g);
    CHECK(sky.sun_disc_b <= sky.sun_b);
    CHECK(sky.sun_intensity >= 0.0);
    CHECK(sky.ambient_intensity >= 0.0);
    CHECK(sky.fog_near >= 0.0);
    CHECK(sky.fog_far >= sky.fog_near);
    // usecase:101515: the shimmer of hot air ase-atmosphere computes reaches the view as a share in the fog record
    CHECK(sky.fog_shimmer >= 0.0);
    CHECK(sky.fog_shimmer <= 1.0);
    MESSAGE("shimmer of hot air " << sky.fog_shimmer);
    MESSAGE("sun towards " << sky.sun_x << ", " << sky.sun_y << ", " << sky.sun_z << " at " << sky.sun_intensity);
    // C0455: a visible moon reaches the view as a unit direction with a colour and a light of its own; whether
    // one stands in the sky depends on the hour and the phase of the run, so its properties are pinned when
    // the port carries it
    MESSAGE("moons in the sky: " << sky.moons);
    CHECK(sky.moons <= GODOT_SKY_MOONS_MAX);
    for (uint32_t m = 0u; m < sky.moons && m < GODOT_SKY_MOONS_MAX; ++m) {
        const VivariumMoonView& moon = sky.moon[m];
        const float moon_length = ase::math::sqrt(static_cast<float>(moon.x * moon.x + moon.y * moon.y + moon.z * moon.z));
        CHECK(moon_length == doctest::Approx(1.0).epsilon(1.0e-4));
        for (const double share : {moon.r, moon.g, moon.b}) {
            CHECK(share >= 0.0);
            CHECK(share <= 1.0);
        }
        CHECK(moon.intensity >= 0.0);
        CHECK(moon.intensity <= 1.0);
        // usecase:101276: the disc is the moonlight darkened by the planet's shadow, never brighter than it
        CHECK(moon.disc_r >= 0.0);
        CHECK(moon.disc_g >= 0.0);
        CHECK(moon.disc_b >= 0.0);
        CHECK(moon.disc_r <= moon.r);
        CHECK(moon.disc_g <= moon.g);
        CHECK(moon.disc_b <= moon.b);
    }

    // once known, the sky stays known while bodies rise: a publication with two moons, a comet, a planet, a
    // companion, the halves of Aurora, a belt and a shower is still one sky, each kind within its own maximum
    constexpr uint32_t kHoldFrames = 64u;
    uint32_t dark_frames = 0u;
    uint32_t most_bodies = 0u;
    for (uint32_t frame = 0u; frame < kHoldFrames; ++frame) {
        advance_frames(resources, 1u);
        const VivariumSkyView& held = resources.get_sky();
        if (!held.known) {
            dark_frames += 1u;
            continue;
        }
        const uint32_t bodies = held.moons + held.comets + held.planets + held.companions + held.fragments +
                                held.belts + held.showers;
        most_bodies = bodies > most_bodies ? bodies : most_bodies;
    }
    MESSAGE("most bodies in one sky publication: " << most_bodies);
    CHECK(dark_frames == 0u);
}

TEST_CASE("D2293: the wind record reaches the sky view - a drift on the world grid as long as the wind share, held between sets") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;

    // usecase:101530 tint the sky by weather: ase-pl-sky files its wind record (GODOT_SKY_RECORD_WIND) only once
    // ase-atmosphere handed wind over and SkyAtspWthrSystem derived the drift; the haze and the clouds move by it
    constexpr uint32_t kBoundFrames = 128u;
    for (uint32_t frame = 0u; frame < kBoundFrames && !resources.get_sky().wind_known; ++frame) {
        advance_frames(resources, 1u);
    }
    const VivariumSkyView& sky = resources.get_sky();
    REQUIRE(sky.known);
    REQUIRE(sky.wind_known);
    CHECK(sky.drift_x >= GODOT_SKY_DRIFT_MIN);
    CHECK(sky.drift_x <= GODOT_SKY_DRIFT_MAX);
    CHECK(sky.drift_z >= GODOT_SKY_DRIFT_MIN);
    CHECK(sky.drift_z <= GODOT_SKY_DRIFT_MAX);
    CHECK(sky.wind >= GODOT_SKY_WIND_MIN);
    CHECK(sky.wind <= GODOT_SKY_WIND_MAX);
    // the plugin folds the wind share into the drift: sin and cos of the bearing times the share, so the drift is
    // exactly as long as the share it carries beside it
    const float reach = ase::math::sqrt(static_cast<float>(sky.drift_x * sky.drift_x + sky.drift_z * sky.drift_z));
    CHECK(reach == doctest::Approx(sky.wind).epsilon(1.0e-4));
    MESSAGE("wind share " << sky.wind << ", drift east " << sky.drift_x << ", north " << sky.drift_z);

    // once a wind record arrived the view keeps a drift in every later sky: a set without one holds the last
    constexpr uint32_t kHoldFrames = 64u;
    uint32_t calm_frames = 0u;
    for (uint32_t frame = 0u; frame < kHoldFrames; ++frame) {
        advance_frames(resources, 1u);
        const VivariumSkyView& held = resources.get_sky();
        calm_frames += (held.known && !held.wind_known) ? 1u : 0u;
    }
    CHECK(calm_frames == 0u);
}

TEST_CASE("03.11: the ground reaches the view - unit normals on every sample, cells whose corners stand on the terrain port") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;

    // ase-terrain measures the square the game host laid once its chunk stands; ase-render-data adds the
    // vertex and the cell in the same Cyclic tick, and the plugin lays both on the ports in the frame after.
    constexpr uint32_t kBoundFrames = 64u;
    constexpr uint32_t kTestCellKindSkin = 0u;  // RND_CONST_CELL_KIND_SKIN, the kind ase-pl-ptg gives a skin cell
    // A chunk the ground skin carries gets no row on the terrain sample port (RenderDataHubGrndPubSystem STEP 2d):
    // its ground reaches the view as skin tiles, so the frames advance until the finest level holds a tile, and the
    // skin answers a height that is a number under the centre of every patch. A sample the port still carries keeps
    // the checks below.
    for (uint32_t frame = 0u; frame < kBoundFrames && !resources.ground_raster().holds_tiles(0u); ++frame) {
        advance_frames(resources, 1u);
    }
    const GodotGrndRstResourceManager& skin = resources.ground_raster();
    REQUIRE(skin.holds_tiles(0u));
    const double chunk_m = static_cast<double>(skin.get_chunk_m());
    REQUIRE(chunk_m > 0.0);
    CHECK(skin.get_side(0u) > 0u);
    // RED-WHEN: the beds are counted before ase-pl-flora's patch port files its records - FloraHostFillCalcSystem grows
    // the entity level per page from 0 over the first frames, so the count reads 0 and REQUIRE(patches > 0u) falls
    // although every bed stands. The waiting patch_at of the support header advances until the bed of place 0 is filed.
    (void)patch_at(resources, 0u);
    const uint32_t patches = test::laid_patch_count(resources);
    REQUIRE(patches > 0u);
    for (uint32_t place = 0u; place < patches; ++place) {
        const VivariumPatchView& patch = patch_at(resources, place);
        double ground = 0.0;
        // Which side refuses a height (register B1567): the chunk of the patch and whether a level holds its tile.
        // Read before the check, without a check inside, so the lazy INFO never re-enters the reporter.
        const auto patch_chunk_x = static_cast<int32_t>(ase::math::floor(static_cast<float>(patch.x / chunk_m)));
        const auto patch_chunk_z = static_cast<int32_t>(ase::math::floor(static_cast<float>(patch.z / chunk_m)));
        uint32_t holding_levels = 0u;
        for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax; ++level) {
            holding_levels += skin.has_tile(level, patch_chunk_x, patch_chunk_z) ? 1u : 0u;
        }
        INFO("patch place ", place, " x ", patch.x, " z ", patch.z, " chunk ", patch_chunk_x, ",", patch_chunk_z,
             " levels holding its tile ", holding_levels);
        CHECK(skin.get_height(patch.x, patch.z, chunk_m, ground));
        CHECK(std::isfinite(ground));
    }
    for (const VivariumTerrainView& sample : resources.get_terrain()) {
        const float length = ase::math::sqrt(static_cast<float>(sample.nx * sample.nx + sample.ny * sample.ny +
                                                                sample.nz * sample.nz));
        CHECK(length == doctest::Approx(1.0).epsilon(1.0e-4));
        CHECK(sample.ny > 0.0);            // the ground's normal points up out of it
        CHECK(sample.u == doctest::Approx(sample.x));
        CHECK(sample.v == doctest::Approx(sample.z));
    }
    // every corner names a sample of the same snapshot: the view finds each vertex it indexes
    for (const VivariumGroundCellView& cell : resources.get_ground_cells()) {
        // Which corner is missing and where its cell stands (register B1586): the place of the south-west sample
        // tells the chunk edge the cell stands on. Read before the check, so the lazy INFO never re-enters it.
        double sw_x = 0.0;
        double sw_z = 0.0;
        bool sw_found = false;
        for (const VivariumTerrainView& sample : resources.get_terrain()) {
            if (sample.object_id == cell.sw) {
                sw_x = sample.x;
                sw_z = sample.z;
                sw_found = true;
            }
        }
        // The rows beside the south-west sample the port carries, one step north and south of it within a cell's
        // reach, and whether the skin holds a tile for the chunk of the sample and for the one south of it: a
        // corner missing on the side whose chunk holds a tile was withheld for the skin while its cell was not.
        uint32_t row_north = 0u;
        uint32_t row_south = 0u;
        for (const VivariumTerrainView& sample : resources.get_terrain()) {
            const bool beside = ase::math::abs(static_cast<float>(sample.x - sw_x)) <= 2.5f;
            row_north += beside && sample.z > sw_z + 0.5 && sample.z < sw_z + 2.5 ? 1u : 0u;
            row_south += beside && sample.z < sw_z - 0.5 && sample.z > sw_z - 2.5 ? 1u : 0u;
        }
        const double grid_z = sw_z / chunk_m;
        const auto sw_chunk_x = static_cast<int32_t>(ase::math::floor(static_cast<float>(sw_x / chunk_m)));
        const auto sw_chunk_z = static_cast<int32_t>(ase::math::floor(static_cast<float>(grid_z)));
        uint32_t tile_here = 0u;   // levels holding a tile on the chunk of the sample
        uint32_t tile_south = 0u;  // levels holding a tile on the chunk south of it
        for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax; ++level) {
            tile_here += skin.has_tile(level, sw_chunk_x, sw_chunk_z) ? 1u : 0u;
            tile_south += skin.has_tile(level, sw_chunk_x, sw_chunk_z - 1) ? 1u : 0u;
        }
        for (const uint32_t corner : {cell.sw, cell.se, cell.ne, cell.nw}) {
            bool found = false;
            for (const VivariumTerrainView& sample : resources.get_terrain()) {
                found = found || sample.object_id == corner;
            }
            INFO("cell ", cell.object_id, " kind ", cell.kind, " corner ", corner, " of sw ", cell.sw, " se ", cell.se,
                 " ne ", cell.ne, " nw ", cell.nw, "; sw sample found ", sw_found, " at x ", sw_x, " z ", sw_z,
                 " (z over chunk minus its floor ", grid_z - static_cast<double>(sw_chunk_z), ", chunk ", sw_chunk_x,
                 ",", sw_chunk_z, " of ", chunk_m, " m); samples beside it north ", row_north, " south ", row_south,
                 "; levels with a tile on its chunk ", tile_here, ", on the chunk south ", tile_south, "; samples ",
                 resources.get_terrain().size());
            CHECK(found);
        }
        CHECK(cell.sw == cell.object_id);  // the cell stands on its south-west sample
        CHECK(cell.kind == kTestCellKindSkin);  // the scene lays no gallery: every cell is skin
    }
    // Does the mismatch settle with the frames (register B1586)? The cell and the terrain port are filed as two
    // sets over several passes each; a corner missing only while one set is open is gone a few frames later.
    // Read after every check above, so the frames advanced here change nothing they measured.
    for (uint32_t frame = 0u; frame <= kBoundFrames; frame += 8u) {
        uint32_t missing = 0u;
        for (const VivariumGroundCellView& cell : resources.get_ground_cells()) {
            for (const uint32_t corner : {cell.sw, cell.se, cell.ne, cell.nw}) {
                bool found = false;
                for (const VivariumTerrainView& sample : resources.get_terrain()) {
                    found = found || sample.object_id == corner;
                }
                missing += found ? 0u : 1u;
            }
        }
        MESSAGE("B1586 frame +", frame, ": ", missing, " corner(s) missing of ", resources.get_ground_cells().size(),
                " cell(s), ", resources.get_terrain().size(), " sample(s)");
        advance_frames(resources, 8u);
    }
}

TEST_CASE("03.11: the stem base reaches the view on the patch record - its centre and the height ase-terrain levelled it to") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;

    // ase-gis answers the ground under the patch centre once the chunk under it is generated, ase-spatial
    // files it on the patch as SPT_POS_Z, and ase-pl-flora lays it on the record as y.
    constexpr uint32_t kBoundFrames = 64u;
    const auto levelled = [&resources]() {
        for (uint32_t place = 0u; place < 4u; ++place) {
            const VivariumPatchView* patch = resources.get_patch_at(place);
            if (patch == nullptr || !std::isfinite(patch->y)) {
                return false;
            }
        }
        return true;
    };
    for (uint32_t frame = 0u; frame < kBoundFrames && !levelled(); ++frame) {
        advance_frames(resources, 1u);
    }
    for (uint32_t place = 0u; place < 4u; ++place) {
        const VivariumPatchView& patch = patch_at(resources, place);
        // the centre goes back as the host laid it, the height is ase-terrain's
        CHECK(patch.x == doctest::Approx(kPatchCentres[place][0]));
        CHECK(patch.z == doctest::Approx(kPatchCentres[place][1]));
        REQUIRE(std::isfinite(patch.y));
        MESSAGE("place " << place << ": stem base at (" << patch.x << ", " << patch.y << ", " << patch.z << ")");
    }
}

}  // namespace ase::adp::godot
