/**
 * ASE ADAPTER TESTS - THE FIRST LOAD OF THE BUNDLE UNDER THE LOADING SCREEN
 *
 * @file        test_godot_host_unitload.cpp
 * @design      DSGN_016
 * @brief       Integration test 10.3: the real bundle from the first frame to the lift of the loading screen
 * @description PLAN_ASE_VIVARIUM_PREP_LOADER AP 10, test 10.3 (V5, V6): GodotHostResourceManager boots the SAME
 *              bundle Godot loads (test_godot_host_support.hpp) and the case drives its game host frame by frame
 *              until every unit of the bundle stands READY on the port hub.unit.v1, bounded by the hold period of the
 *              loading screen (seconds of AC-AVT-ADP-GODOT-0023). Each frame it reads what the loading screen reads:
 *              the records of the port (get_units), the share of the main bar (units_share) and the tiles the view
 *              lays from them (start_tiles_lay, start_tile_load, start_tiles_step of godot_start_tiles.hpp), on a
 *              clock of its own that walks the frame length. It holds:
 *                the port carries one record per unit of the bundle once every unit is ready
 *                the share of the main bar never falls and stands at 1 once every unit is ready
 *                no unit's phase falls back from one frame to the next
 *                the tiles are done only once every unit is READY, and each tile showed its load for
 *                GODOT_TILE_FLOOR_MS at least (V5) before it turned done
 *              The view's own tile (GODOT_TILE_ADAPTER) is carried by the view's reading of its scene, not by the
 *              port, so the case lays the tiles of the bundle's units alone; the bundle and that tile make 58.
 *              The cases after it run on the same game host in file order:
 *                10.4 the terrain samples covered the start field and its five rings at the frame of the last
 *                     READY, around the place the figure starts on; standing, no ring grows; on a walk of 100 m
 *                     east and 100 m north a new ring stands only within half a field behind a field border
 *                10.5 start_load_layout of the 58 tiles on 2400 x 1080, 3840 x 2160 and 2048 x 1536: tiles of
 *                     208 x 76 on each, the columns of the formula of V3, every tile inside the safe area
 *                10.6 start_tiles_lay with build.identity as the stage writes it from each unit's VERSION file:
 *                     each tile carries that version, the bundle staged the same one, and the badge of its status
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-11
 * @modified    2026-12-23
 * @version     00.00.00.00003 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_figure_support.hpp"
#include "test_godot_unit_version.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_host_terrain_view.hpp>
#include <ase/adp/godot/godot_host_unit_view.hpp>
#include <ase/adp/godot/godot_start_hold.hpp>
#include <ase/adp/godot/godot_start_tiles.hpp>
#include <ase/fileio/path.hpp>

#include <cmath>
#include <cstdint>
#include <map>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace ase::adp::godot {

using test::AdapterEnvironment;
using test::advance_frames;
using test::environment;
using test::figure_of;
using test::kFigureEyeHeight;
using test::kFigureHeight;
using test::kFigureRadius;
using test::the_figure;
using test::unit_version_word;

namespace {

// s - the hold period of the loading screen within which every unit of the bundle reports ready
// (params.seconds of adapter/ase-adp-godot/acceptance/AC-AVT-ADP-GODOT-0023.json)
constexpr double kHoldSeconds = 30.0;
// s - the frame the hold period is walked in (params.frame_s of the same criterion): the load passes of the case are
// those of the app at its frame, never those of the 0.25 s frames of the other host cases (register T0785; host run of
// 2026-12-22 23:35: 120 frames of 0.25 s held 54 of 58 units READY, ase-pl-flora filing its flat questions at
// PLT_CONST_FLAT_ROWS_PER_LOAD_PASS per pass)
constexpr double kHoldFrameSeconds = 0.0167;
// ms per second, for the clock of the tiles that walks the frame length
constexpr double kMsPerSecond = 1000.0;
// tiles of the loading screen: the 58 units of vivarium.ase.yaml (PLAN_ASE_VIVARIUM_PREP_LOADER, "jede der 58
// Einheiten"; 10.3 "58 mal READY") and the adapter's own
constexpr uint32_t kLoaderUnits = 58u;
constexpr uint32_t kLoaderTiles = kLoaderUnits + 1u;

// m - side of a terrain field, every field border lies on a multiple (TER_CONST_CHUNK_SIZE 32)
constexpr double kFieldSideM = 32.0;
// rings of fields around the start field before READY: the view distance (TER_CONST_STRM_VIEW_DIST 4) and the
// preload ring beyond it (TRN_STRM_PRE_RINGS 1, ase-terrain types/streaming/types.hpp), PLAN_ASE_VIVARIUM_PREP_LOADER 2.1, 2.3
constexpr uint32_t kReadyRings = 5u;
// frames the game host runs after READY with the figure standing: the start ring never grows in play (AP 2.6)
constexpr uint32_t kStillFrames = 16u;
// m - each leg of the walk, east and then north (PLAN_ASE_VIVARIUM_PREP_LOADER 10.4)
constexpr double kLegM = 100.0;
// m/s - run speed of the figure under a full stick (test_godot_host_camera.cpp kFigureRunSpeed)
constexpr double kRunSpeed = 8.0;
// s - fall and ramp-up before the figure runs at full speed (test_godot_host_camera.cpp kFigureSettleSeconds)
constexpr double kSettleSeconds = 25.0 / 30.0;
// frames of one leg: the time of the settle and of the leg at run speed
constexpr uint32_t kLegFrames = static_cast<uint32_t>((kSettleSeconds + kLegM / kRunSpeed) / test::kTestFrameSeconds + 1.0);
// frames a new ring may follow a field border: the time to run half a field, a ring stands before the figure
// reaches the middle of the field it entered
constexpr uint32_t kRingLagFrames = static_cast<uint32_t>(kFieldSideM * 0.5 / kRunSpeed / test::kTestFrameSeconds + 1.0);
// the test plate the figure is bound to (test_godot_host_camera.cpp kFigureRimPlace)
constexpr uint32_t kFigurePlace = 1u;

/** The screens of 10.5 in pixels: the Pixel 8 held across, a 4K window, a 4:3 tablet (AC-AVT-ADP-GODOT-0026). */
struct LoaderScreen {
    const char* name;
    float width;
    float height;
};
constexpr LoaderScreen kScreens[] = {{"phone", 2400.0f, 1080.0f}, {"wide", 3840.0f, 2160.0f}, {"tablet", 2048.0f, 1536.0f}};

/** What the load of 10.3 saw at the first frame every unit stood READY, for 10.4 (doctest runs the cases in file order). */
struct ReadySeen {
    bool reached = false;          // a frame with every unit READY came within the hold period
    std::size_t fields = 0u;       // terrain fields the samples covered at that frame
    double centre_x = 0.0;         // m east of the middle of the covered fields
    double centre_z = 0.0;         // m north of the middle of the covered fields
};

ReadySeen& ready_seen() {
    static ReadySeen seen;
    return seen;
}

/** The field a place lies in, as (east, north) counts of kFieldSideM. */
std::pair<int64_t, int64_t> field_of(double x, double z) {
    return {static_cast<int64_t>(std::floor(x / kFieldSideM)), static_cast<int64_t>(std::floor(z / kFieldSideM))};
}

/** The fields the terrain samples of the view cover now. */
std::set<std::pair<int64_t, int64_t>> terrain_fields(const GodotHostResourceManager& resources) {
    std::set<std::pair<int64_t, int64_t>> fields;
    for (const VivariumTerrainView& sample : resources.get_terrain()) {
        fields.insert(field_of(sample.x, sample.z));
    }
    return fields;
}

/** The root of the source tree, two folders above the adapter (the folder ASE_ADP_GODOT_DIR names). */
std::string source_root() {
    return ase::fileio::path_join(ASE_ADP_GODOT_DIR, "../..");
}

/** What one leg of the walk saw of the fields and the rings. */
struct RingWalk {
    uint32_t borders = 0u;     // frames the figure entered another field
    uint32_t grown = 0u;       // frames the terrain samples covered more fields than the frame before
    uint32_t unprompted = 0u;  // of them, frames more than kRingLagFrames after the last border, or before any
    uint32_t lost = 0u;        // frames whose body port carried no record of the figure
};

/** One leg of kLegFrames frames under the held stick, each frame read on the body port and the terrain port. */
RingWalk ring_leg(GodotHostResourceManager& resources, uint32_t object_id, double forward, double strafe) {
    RingWalk walk;
    const VivariumFigureView* start = figure_of(resources, object_id);
    if (start == nullptr) {
        walk.lost = kLegFrames;
        return walk;
    }
    std::pair<int64_t, int64_t> field = field_of(start->x, start->z);
    std::size_t fields = terrain_fields(resources).size();
    uint32_t since_border = kRingLagFrames + 1u;
    CHECK(resources.steer_figure(object_id, forward, strafe, 1.0, 0.0) == ase::kernel::HostStatusOk);
    for (uint32_t frame = 0u; frame < kLegFrames; ++frame) {
        advance_frames(resources, 1u);
        ++since_border;
        const VivariumFigureView* now = figure_of(resources, object_id);
        if (now == nullptr) {
            ++walk.lost;
            continue;
        }
        const std::pair<int64_t, int64_t> entered = field_of(now->x, now->z);
        if (entered != field) {
            field = entered;
            ++walk.borders;
            since_border = 0u;
        }
        const std::size_t covered = terrain_fields(resources).size();
        if (covered > fields) {
            ++walk.grown;
            walk.unprompted += since_border > kRingLagFrames ? 1u : 0u;
        }
        fields = covered;
    }
    CHECK(resources.steer_figure(object_id, 0.0, 0.0, 0.0, 0.0) == ase::kernel::HostStatusOk);
    return walk;
}

}  // namespace

TEST_CASE("10.3: the bundle loads under the screen - every unit on the port, the bar only rises, the lift after READY") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    const std::vector<VivariumBundleUnit>& bundle = resources.get_bundle().units;
    REQUIRE_FALSE(bundle.empty());

    std::vector<std::string> names;
    for (const VivariumBundleUnit& unit : bundle) {
        names.push_back(unit.unit);
    }
    std::vector<GodotStartTile> tiles;
    start_tiles_lay(tiles, names, std::map<std::string, std::string>(), GodotTileWords());
    REQUIRE(tiles.size() == bundle.size());

    // the units stand in the load order of the kernel (B4327): each behind every unit its manifest requires, and the
    // set carries such requirements at all
    std::size_t required = 0u;
    std::size_t behind = 0u;
    for (std::size_t i = 0u; i < bundle.size(); ++i) {
        tiles[i].needs = bundle[i].needs;
        for (const uint32_t need : bundle[i].needs) {
            ++required;
            behind += need < i ? 1u : 0u;
        }
    }
    CHECK(required > 0u);
    CHECK(behind == required);

    const auto bound = static_cast<uint32_t>(kHoldSeconds / kHoldFrameSeconds);
    const auto frame_ms = static_cast<uint64_t>(kHoldFrameSeconds * kMsPerSecond);
    std::map<uint32_t, uint32_t> phase_of;
    double share_before = 0.0;
    uint32_t share_falls = 0u;
    uint32_t phase_falls = 0u;
    uint32_t done_early = 0u;
    uint64_t now_ms = 0u;
    uint32_t frame = 0u;
    bool ready = false;
    bool done = false;
    // after the last READY the tiles still stand GODOT_TILE_FLOOR_MS before they turn done: a few frames more
    while (!done && frame < bound) {
        REQUIRE(resources.advance(kHoldFrameSeconds) == ase::kernel::HostStatusOk);
        ++frame;
        now_ms += frame_ms;
        const std::vector<VivariumUnitView>& units = resources.get_units();
        const double share = resources.units_share();
        share_falls += share < share_before ? 1u : 0u;
        share_before = share;
        for (const VivariumUnitView& unit : units) {
            const auto known = phase_of.find(unit.object_id);
            phase_falls += known != phase_of.end() && unit.phase < known->second ? 1u : 0u;
            phase_of[unit.object_id] = unit.phase;
        }
        const std::size_t listed = units.size() < tiles.size() ? units.size() : tiles.size();
        for (std::size_t i = 0u; i < listed; ++i) {
            start_tile_load(tiles[i], units[i].phases, units[i].phase, units[i].ms);
        }
        start_tiles_step(tiles, 0u, now_ms);  // the load of the real set, without the beat of the window
        ready = resources.units_ready();
        if (ready && !ready_seen().reached) {
            // 10.4: the rings the terrain laid under the screen, at the frame the last unit reported READY
            const std::set<std::pair<int64_t, int64_t>> fields = terrain_fields(resources);
            ready_seen().reached = true;
            ready_seen().fields = fields.size();
            int64_t low_z = fields.empty() ? 0 : fields.begin()->second;
            int64_t high_z = low_z;
            for (const std::pair<int64_t, int64_t>& field : fields) {
                low_z = field.second < low_z ? field.second : low_z;
                high_z = field.second > high_z ? field.second : high_z;
            }
            if (!fields.empty()) {
                ready_seen().centre_x =
                    static_cast<double>(fields.begin()->first + fields.rbegin()->first + 1) * kFieldSideM * 0.5;
                ready_seen().centre_z = static_cast<double>(low_z + high_z + 1) * kFieldSideM * 0.5;
            }
        }
        done = start_tiles_done(tiles);
        done_early += done && !ready ? 1u : 0u;
    }
    const std::vector<VivariumUnitView>& units = resources.get_units();
    uint32_t standing = 0u;
    std::string waiting;  // each unit short of READY at the bound: the id of its name, its phase and its READY phase
    for (const VivariumUnitView& unit : units) {
        const bool stands = unit_ready(unit);
        standing += stands ? 1u : 0u;
        if (!stands) {
            waiting += " " + std::to_string(unit.object_id) + " phase " + std::to_string(unit.phase) + " of " +
                       std::to_string(unit.phases.ready) + ", " + std::to_string(unit.ms) + " ms;";
        }
    }
    INFO("frames " << frame << " of " << bound << ", records " << units.size() << " of " << bundle.size()
                   << " units, ready " << standing << ", bar " << resources.units_share() << ", tiles done "
                   << start_tiles_ready(tiles) << " of " << tiles.size() << ", short of READY:" << waiting);
    CHECK(ready);
    CHECK(done);
    CHECK(bundle.size() == kLoaderUnits);  // 58 times READY; the adapter's own tile stands beside them
    CHECK(units.size() == bundle.size());
    CHECK(standing == bundle.size());
    CHECK(resources.units_share() == doctest::Approx(1.0));
    CHECK(share_falls == 0u);
    CHECK(phase_falls == 0u);
    CHECK(done_early == 0u);
}

TEST_CASE("10.4: the terrain rings stand before READY, and in play a ring follows only a field border") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;

    // Under the screen: at the frame the last unit stood READY the samples covered the start field and every
    // ring of the view distance and of the preload around it (ase-terrain, ase-pl-ptg, ase-render-data report
    // READY only then, AP 2.1 and 2.3).
    const std::size_t side = 2u * kReadyRings + 1u;
    INFO("fields at READY " << ready_seen().fields << ", rings asked " << kReadyRings << " (" << side * side
                            << " fields)");
    REQUIRE(ready_seen().reached);
    CHECK(ready_seen().fields >= side * side);

    // In play with the figure standing, the start ring never grows (AP 2.6).
    const std::size_t standing = terrain_fields(resources).size();
    std::size_t grown_still = 0u;
    for (uint32_t frame = 0u; frame < kStillFrames; ++frame) {
        advance_frames(resources, 1u);
        const std::size_t covered = terrain_fields(resources).size();
        grown_still += covered > standing ? 1u : 0u;
    }
    CHECK(grown_still == 0u);

    // The figure walks kLegM east and kLegM north: a new ring stands only behind a field border it crossed.
    // Strafe +1 leads along +x, forward -1 along +z (test_godot_host_camera.cpp kFigureRimStrafe, ase-player
    // player_ctrl_mov_sys.cpp); the figure bound to the plate area and measured as the scene measures it.
    const VivariumFigureView* figure = the_figure(resources);
    REQUIRE(figure != nullptr);
    const uint32_t object_id = figure->object_id;
    const double start_x = figure->x;
    const double start_z = figure->z;
    // the rings stand around the place the figure starts on: its field lies within one field of their middle
    CHECK(std::fabs(start_x - ready_seen().centre_x) <= 1.5 * kFieldSideM);
    CHECK(std::fabs(start_z - ready_seen().centre_z) <= 1.5 * kFieldSideM);
    CHECK(resources.measure_figure(object_id, kFigureEyeHeight, kFigureHeight, kFigureRadius) ==
          ase::kernel::HostStatusOk);
    const VivariumPatchView* plate = resources.get_patch_at(kFigurePlace);
    REQUIRE(plate != nullptr);
    CHECK(resources.bind_figure_area(object_id, plate->object_id) == ase::kernel::HostStatusOk);
    // THE STICK STEERS BY THE COURSE OF THE ACTIVE CAMERA (AvatarHostStikSystem reads CAM_ACT_OWNER and its
    // CAM_MOV_YAW): the view switches to the camera of the figure as the player does with C
    // (godot_vivarium_figure.cpp VivariumView::send_figure_switch), the camera test before it steers
    // (test_godot_host_camera.cpp). The host run of 2026-12-22 20:01 walked without it: HUB_NOT_FOUND for CAM_ACT_OWNER,
    // and the figure stood on both legs.
    if (!resources.get_figure_camera().known) {
        CHECK(resources.switch_figure_camera(object_id) == ase::kernel::HostStatusOk);
    }
    const RingWalk east = ring_leg(resources, object_id, 0.0, 1.0);
    const RingWalk north = ring_leg(resources, object_id, -1.0, 0.0);
    const VivariumFigureView* end = figure_of(resources, object_id);
    REQUIRE(end != nullptr);
    MESSAGE("10.4 walk · x " << start_x << " -> " << end->x << " · z " << start_z << " -> " << end->z
                             << " · east borders " << east.borders << " grown " << east.grown << " unprompted "
                             << east.unprompted << " · north borders " << north.borders << " grown " << north.grown
                             << " unprompted " << north.unprompted << " · lost " << east.lost + north.lost);
    // each leg crosses the field borders its length passes: 100 m over fields of 32 m
    const auto borders_per_leg = static_cast<uint32_t>(kLegM / kFieldSideM);
    CHECK(end->x - start_x >= kLegM * 0.5);
    CHECK(end->z - start_z >= kLegM * 0.5);
    CHECK(east.borders >= borders_per_leg);
    CHECK(north.borders >= borders_per_leg);
    CHECK(east.grown >= 1u);
    CHECK(north.grown >= 1u);
    CHECK(east.unprompted == 0u);
    CHECK(north.unprompted == 0u);
    CHECK(east.lost + north.lost == 0u);
}

TEST_CASE("10.5: the tile grid of the bundle - one tile size on every screen, columns by formula, every tile seen") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    const auto tiles = static_cast<uint32_t>(env.resources.get_bundle().units.size() + 1u);  // and the adapter's tile
    CHECK(tiles == kLoaderTiles);
    for (const LoaderScreen& screen : kScreens) {
        const GodotLoadRect safe{0.0f, 0.0f, screen.width, screen.height};
        // the version lines stand at the foot of the safe area, as high as their lines (GODOT_LOAD_VERSION_*);
        // the line of each picture of SHA's entry layout is judged in AC-AVT-ADP-GODOT-0026
        const float versions_top = screen.height - GODOT_TILE_MARGIN -
                                   static_cast<float>(GODOT_LOAD_VERSION_LINES) * GODOT_LOAD_VERSION_HEIGHT;
        const GodotLoadLayout layout = start_load_layout(safe, tiles, GODOT_HOLD_STEPS, versions_top);
        // the formula of V3: as many tiles of 208 px with their gap as the width holds between the margins
        const auto fitting = static_cast<uint32_t>((screen.width - 2.0f * GODOT_TILE_MARGIN + GODOT_TILE_GAP) /
                                                   (GODOT_TILE_WIDTH + GODOT_TILE_GAP));
        const uint32_t columns = fitting < tiles ? fitting : tiles;
        const uint32_t rows = (tiles + columns - 1u) / columns;
        uint32_t outside = 0u;
        uint32_t resized = 0u;
        for (uint32_t index = 0u; index < tiles; ++index) {
            const GodotLoadRect place = start_tile_place(layout, index);
            resized += std::fabs(place.width - GODOT_TILE_WIDTH) > 0.01f || std::fabs(place.height - GODOT_TILE_HEIGHT) > 0.01f
                           ? 1u
                           : 0u;
            const bool inside = place.left >= safe.left && place.top >= safe.top &&
                                place.left + place.width <= safe.left + safe.width && place.top + place.height <= versions_top;
            outside += inside ? 0u : 1u;
        }
        INFO(screen.name << " " << screen.width << " x " << screen.height << ": columns " << layout.grid.columns
                         << " of " << columns << ", rows " << layout.grid.rows << " of " << rows << ", scale "
                         << layout.grid.scale << ", resized " << resized << ", outside " << outside);
        CHECK(layout.grid.columns == columns);
        CHECK(layout.grid.rows == rows);
        CHECK(layout.grid.scale == doctest::Approx(1.0));
        CHECK(resized == 0u);
        CHECK(outside == 0u);
    }
}

// RED-WHEN: a side of a tile stands between two pixels or its frame is thinner than one, so the line covers no pixel
// centre and is missing (pictures of v00.157.43.07893, window 1920 x 864, where the grid shrinks to fit).
TEST_CASE("10.5: every side of every tile and its frame cover whole pixels, also where the grid shrinks to fit") {
    const auto off = [](float at) { return std::fabs(at - std::round(at)) > 0.001f; };
    for (const float share : {0.4f, 0.8f, 1.0f}) {  // of the screen 2400 x 1080; 0.8 is the window of the pictures
        const GodotLoadRect safe{0.0f, 0.0f, 2400.0f * share, 1080.0f * share};
        const GodotLoadLayout layout = start_load_layout(safe, kLoaderTiles, GODOT_HOLD_STEPS, 940.0f * share);
        uint32_t laid_between = 0u;
        uint32_t drawn_between = 0u;
        for (uint32_t index = 0u; index < kLoaderTiles; ++index) {
            const GodotLoadRect laid = start_tile_place(layout, index);
            const GodotLoadRect drawn = start_tile_snapped(laid);
            const auto between = [&off](const GodotLoadRect& place) {
                return off(place.left) || off(place.top) || off(place.left + place.width) || off(place.top + place.height);
            };
            laid_between += between(laid) ? 1u : 0u;
            drawn_between += between(drawn) ? 1u : 0u;
            CHECK(std::fabs(drawn.left - laid.left) <= 0.501f);
            CHECK(std::fabs(drawn.top - laid.top) <= 0.501f);
        }
        const float edge = start_tile_edge(1.0f, layout.grid.scale);
        INFO("share " << share << ", scale " << layout.grid.scale << ": laid between pixels " << laid_between
                      << ", drawn between pixels " << drawn_between << ", frame " << edge);
        CHECK(drawn_between == 0u);
        CHECK(edge >= 1.0f);
        CHECK_FALSE(off(edge));
        if (layout.grid.scale < 1.0f) {
            CHECK(laid_between > 0u);  // the case is real: without the snapping tiles do stand between the pixels
        }
    }
}

TEST_CASE("10.6: every tile carries its unit's version and the badge of its status, as the VERSION file holds them") {
    AdapterEnvironment& env = environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    const std::vector<VivariumBundleUnit>& bundle = env.resources.get_bundle().units;
    std::vector<std::string> names;
    std::map<std::string, std::string> identity;
    GodotTileWords words;
    // build.identity as stage_native.py writes it: unit.<name> = <version> <status>, both from the unit's VERSION file
    for (const VivariumBundleUnit& unit : bundle) {
        names.push_back(unit.unit);
    }
    names.push_back(GODOT_TILE_ADAPTER);
    for (const std::string& name : names) {
        identity[GODOT_TILE_IDENTITY + name] =
            unit_version_word(source_root(), name, "") + " " + unit_version_word(source_root(), name, "_STATUS");
    }
    // one badge colour per status of the chain, distinct, so a tile that took another status shows another colour
    uint32_t colour = 1u;
    for (const char* status : GODOT_STATUS_CHAIN) {
        words.colours[status] = colour++;
    }
    std::vector<GodotStartTile> tiles;
    start_tiles_lay(tiles, names, identity, words);
    REQUIRE(tiles.size() == names.size());
    uint32_t wrong = 0u;
    for (std::size_t i = 0u; i < tiles.size(); ++i) {
        const GodotStartTile& tile = tiles[i];
        const std::string version = unit_version_word(source_root(), tile.unit, "");
        const std::string status = unit_version_word(source_root(), tile.unit, "_STATUS");
        // the bundle staged the same version the VERSION file holds (avt_bundle.index), the adapter's tile excepted
        const bool staged = i >= bundle.size() || bundle[i].version == version;
        const bool right = !version.empty() && tile.version == version && tile.status == status &&
                           !start_status_token(status).empty() && status_colour(words, tile.status) == words.colours[status] &&
                           staged;
        if (!right) {
            MESSAGE("10.6 " << tile.unit << ": tile " << tile.version << " " << tile.status << ", VERSION " << version
                            << " " << status << ", bundle " << (i < bundle.size() ? bundle[i].version : std::string("-")));
        }
        wrong += right ? 0u : 1u;
    }
    CHECK(tiles.size() == kLoaderTiles);
    CHECK(wrong == 0u);
}

}  // namespace ase::adp::godot
