#pragma once

/**
 * ASE ADAPTER TESTS - GODOT HOST SUPPORT
 *
 * @file        test_godot_host_support.hpp
 * @design      DSGN_021
 * @brief       The start configuration, the stage reader, the game host and the log matching the host test executables use
 * @description The manager is tested against the SAME bundle Godot loads (clients/avt-client-android,
 *              AvtRuntime.cmake) in three executables: test_godot_host_refusal.cpp starts no game host - the
 *              refusals and the self-test on its own test host - while test_godot_host.cpp (boot, pour,
 *              organs, return, teardown) and test_godot_host_scene.cpp (templates, sky, ground, stem
 *              base) each start the one game host of their run. All read the bundle through the same
 *              stage reader, configure the same ports and patches as the client's start configuration,
 *              and match the host's lines in the form ase-log displays them; these functions are that one
 *              shared part. Each executable takes
 *              its doctest entry point from its own target (tests/CMakeLists.txt), never from this header.
 *
 *              THE PATCHES COME FROM THE START CONFIGURATION (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS):
 *              with a host present ase-pl-flora lays none of its own, and the manager asks for each
 *              configured patch with a lay request. The configuration names four, places 0 to 3, each
 *              with 100 mm field capacity and 20 mm start water (the plugin's types.hpp), a seed of a
 *              healthy stand. The tests find them by place, never by a guessed object id.
 *
 *              THE STAGE READER IS THE TEST'S OWN (PLAN_ASE_VIVARIUM_PHASE_02_ANDROID 02.1): the node
 *              reads index and manifests through Godot's FileAccess, these tests through ase-fileio from
 *              the bundle directory - the manager sees only VivariumStageReadFn.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Component System (ECS)
 * @created     2026-10-18
 * @modified    2026-12-02
 * @version     00.00.28.00031 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/patch/types.hpp>
#include <ase/adp/godot/port/types.hpp>
#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>
#include <ase/fileio/text_writer.hpp>
#include <ase/log/log_display.hpp>
#include <ase/utils/fs.hpp>

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

// Where the four test patches lie: centres in world metres (east, north) inside the measured square
// of 16 +- 12 m, and the half edge of each - the radius of the disc ase-terrain levels.
inline constexpr double kPatchCentres[4][2] = {{10.0, 10.0}, {22.0, 10.0}, {10.0, 22.0}, {22.0, 22.0}};
inline constexpr double kPatchHalfM = 2.0;
// The soil and gravity every test patch is laid with: field capacity in mm and gravity relative to g,
// inside the bounds ase-pl-flora checks (FLORA_WATER_MIN_MM..MAX_MM, GRV_CONST_AREA_REL_MIN..MAX).
inline constexpr double kPatchCapacityMm = 100.0;
inline constexpr double kPatchGravityRel = 1.0;
// The Startstand every test patch is laid with: a seed, 0 game days since germination (usecase:100390),
// so the four patches start as seeds as every check of the stage below expects.
inline constexpr double kPatchAgeDays = 0.0;

// The tests' VivariumStageReadFn: one file of the bundle directory `user` names.
inline bool read_bundle_file(const char* name, std::string& out, void* user) {
    const std::string path = ase::fileio::path_join(*static_cast<const std::string*>(user), name);
    if (!ase::fileio::file_exists(path)) {
        return false;
    }
    out = ase::fileio::read_text(path);
    return true;
}

/** The seat and spawn place of the client's start configuration ("figure"): the planting place by the birch. */
inline constexpr uint32_t kFigureSeat = 1u;
inline constexpr double kFigureSpawnX = 16.5;
inline constexpr double kFigureSpawnZ = 13.6;

/**
 * The figure ports and operations as the client's start configuration names them (config/vivarium_start.json,
 * "ports" figure_*). THE GAME HOST OF EVERY RUN STANDS AROUND A LIVING FIGURE, as the app's does: boot() asks for
 * the figure of the seat on the spawn port, ase-terrain streams ground only around a living being with a place
 * (TerrainStrmObsSyncSystem walks HUB_LIFE_ALIV), and ase-gis answers the flat ground of a patch only on a streamed
 * chunk. Without the figure no patch gets a height (patch.y not finite) and the view port refuses every eye
 * placed over it (register B1071, measured 2026-12-02 in ase-adp-godot-host-test, -lod, -prune, -scene, -short,
 * -tree).
 */
inline void add_figure_ports(VivariumStartConfig& config) {
    config.figure_body_port = "avatar.body.v1";
    config.figure_camera_port = "avatar.camera.v1";
    config.figure_spawn_port = "avatar.spawn.v1";
    config.figure_stick_port = "avatar.stick.v1";
    config.figure_orbit_port = "avatar.orbit.v1";
    config.figure_switch_port = "avatar.switch.v1";
    config.figure_release_port = "avatar.release.v1";
    config.figure_seize_port = "avatar.seize.v1";
    config.figure_hold_port = "avatar.hold.v1";
    config.figure_drop_port = "avatar.drop.v1";
    config.figure_don_port = "avatar.don.v1";  // N0590: the pack on the back
    config.figure_fill_port = "avatar.fill.v1";
    config.figure_drain_port = "avatar.drain.v1";
    config.figure_gear_port = "avatar.gear.v1";
    config.figure_rig_port = "avatar.rig.v1";
    config.figure_turn_port = "avatar.turn.v1";
    config.figure_area_port = "avatar.area.v1";
    config.figure_code_port = "avatar.code.v1";
    config.figure_boundary_port = "avatar.boundary.v1";  // 07.13: the bumps against the chunk edge
    config.figure_stand_port = "avatar.stand.v1";        // usecase:101588: whether ase-physics holds each figure on its ground
    config.skill_port = "avatar.skill.v1";               // MIG_ASE_SKILL_RSM B3: the learning entries of each figure
    config.skill_qnt_port = "avatar.skill.qnt.v1";       // the running time slice of each entry
    config.skill_bar_port = "avatar.skill.bar.v1";       // every booked time slice
    config.skill_prg_port = "avatar.skill.prg.v1";       // the progress, rate, measured time, work and goal values of each entry
    config.skill_evt_port = "avatar.skill.evt.v1";       // every skill event of the notice lane (PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.3)
    config.skill_level_port = "flora.skill.v1";          // the perception stage of each figure, key level (Z1, CAUSA_ASE_SKILL L6c)
    config.skill_lvl_port = "avatar.skill.lvl.v1";       // level and real bonuses of each learning entry (EXT.4 item 3, usecase:101305)
    config.skill_sess_port = "avatar.skill.sess.v1";     // the booked sessions of each activity, the curve on hold (EXT.5, usecase:101305)
    config.op_spawn = "spawn";
    config.op_steer = "steer";
    config.op_turn = "turn";
    config.op_switch = "switch";
    config.op_release = "release";
    config.op_seize = "seize";
    config.op_hold = "hold";
    config.op_drop = "drop";
    config.op_don = "don";
    config.op_fill = "fill";
    config.op_drain = "drain";
    config.op_measure = "measure";
    config.op_bind = "bind";
    // The day and the four seasons as the start configuration names them (N0460): hours_to_summer reads the day of the
    // year from the day record and the first LUNBREX of IGNIX from the season set (T0415).
    config.day_port = "flora.day.v1";
    config.season_port = "flora.season.v1";
    config.figure_seat = kFigureSeat;
    config.figure_x = kFigureSpawnX;
    config.figure_z = kFigureSpawnZ;
}

// The client's start configuration over the bundle directory `bundle`, which must outlive it: the
// libraries are opened by path there and the data root lies below it, as on the desktop.
inline VivariumStartConfig vivarium_config(std::string& bundle) {
    VivariumStartConfig config;
    config.read_stage = &read_bundle_file;
    config.read_stage_user = &bundle;
    config.library_dir = bundle;
    config.files_dir = bundle;
    config.patch_port = "flora.patch.v1";
    // The stage forecasts (usecase:101120): read_snapshot merges them into the patches by object id, so
    // boot() asks the set for this port as well.
    config.forecast_port = "flora.forecast.v1";
    // The soil water (usecase:101340): read_snapshot merges it into the patches by object id, so boot() asks
    // the set for this port as well.
    config.soil_port = "flora.soil.v1";
    // The condition codes of ase-plant (usecase:101340 - show the bed condition, D2454): read_snapshot compares
    // every patch condition against this one record, so boot() asks the set for this port as well.
    config.cond_port = "flora.cond.v1";
    // The stage codes of ase-plant (usecase:101635 - show the plant stage, D2455): read_snapshot turns every patch
    // stage into its position among this one record, so boot() asks the set for this port as well.
    config.stage_port = "flora.stage.v1";
    // The stem feet ase-physics holds (usecase:100708, N0487): read_snapshot merges their height into the
    // patches by object id, so boot() asks the set for this port as well.
    config.stem_port = "flora.stem.v1";
    // The autumn colours of the individuals (usecase:101646 colour the leaves in autumn): read_snapshot merges them
    // into the patches by object id, so boot() asks the set for this port as well.
    config.autumn_port = "flora.autumn.v1";
    // The cap radii of the fruit bodies (usecase:101362 scale the organ templates): read_snapshot keeps them per
    // patch object id, so boot() asks the set for this port as well.
    config.cap_port = "flora.cap.v1";
    // The graded levels of the plant bodies (usecase:101657 grade plants by picture height): read_snapshot keeps them
    // per patch object id, so boot() asks the set for this port as well.
    config.lod_port = "flora.lod.v1";
    // The canopy of the raster cell under a patch (LOD 5, usecase:100387 view the plant): read_snapshot keeps it per
    // patch object id beside the level, so boot() asks the set for this port as well.
    config.cnpy_port = "flora.cnpy.v1";
    config.clock_port = "flora.clock.v1";
    // The SURA date record (FloraHostClkExptSystem): snapshot() reads it beside the clock, so boot()
    // asks the set for this port as well.
    config.date_port = "flora.date.v1";
    // The real position of the host (01.3 point 4): every frame files the real seconds there, and a
    // return from the background is over once the clock record's real_laid_s reaches them.
    config.real_port = "flora.real.v1";
    config.op_real = "real";
    // The two cases of time of the debug mode (usecase:101120): the time lapse asks a pace on the pace
    // port, a jump moves the clock once through the seek port or, as a SURA date, through the date port.
    // An empty port name is refused by the kernel's port registry before the request reaches ase-pl-flora.
    config.pace_port = "flora.pace.v1";
    config.seek_port = "flora.seek.v1";
    config.op_pace = "pace";
    config.op_seek = "seek";
    config.op_seek_date = "seek_date";
    config.scene_port = "flora.scene.v1";
    // The ground of the scene (03.8) and the sky of the scene (03.11 step 3): boot() asks the set for
    // these ports like for the others, so the tests name them as the client's start configuration does.
    config.ground_port = "ptg.ground.v1";
    config.brook_port = "water.brook.v1";
    config.terrain_port = "ptg.terrain.v1";
    config.sky_port = "sky.scene.v1";
    // The visible star set of ase-pl-sky: boot() asks the set for this port as well.
    config.stars_port = "sky.stars.v1";
    // The seed bodies of ase-physics (03.11 step 4): boot() asks the set for this port as well.
    config.seed_port = "flora.seed.v1";
    // The bark tiling of the internodes (03.11 step 2): boot() asks the set for this port as well.
    config.tile_port = "flora.tile.v1";
    // The lineage of every shown organ (TREEGEN T.9 round trip): boot() asks the set for this port as well.
    config.lineage_port = "flora.lineage.v1";
    // The sway of the internodes (usecase:101335): boot() asks the set for this port as well.
    config.sway_port = "flora.sway.v1";
    // The bend of every leaf card (TREEGEN T.6): boot() asks the set for this port as well.
    config.bend_port = "flora.bend.v1";
    // The colour offset of every leaf card (TREEGEN T.6): boot() asks the set for this port as well.
    config.tint_port = "flora.tint.v1";
    // The atlas cell of every leaf card (TREEGEN T.6): boot() asks the set for this port as well.
    config.atlas_port = "flora.atlas.v1";
    // The knot, foot and scar records of the bark tubes (usecase:101613, N0543); boot() asks the set for
    // these ports as well and refuses a configuration without them (ports_named).
    config.knot_port = "flora.mesh.knot.v1";
    config.foot_port = "flora.mesh.foot.v1";
    config.scar_port = "flora.mesh.scar.v1";
    // The water of the brooks (usecase:100399): boot() asks the set for this port as well. ase-pl-water serves
    // the brook and its water since PLAN_ASE_VIVARIUM_PHASE_10_HYDRO H.8, as the start configuration names it.
    config.stream_port = "water.stream.v1";
    // The water of every kind beside the brooks (PLAN_ASE_VIVARIUM_PHASE_10_HYDRO): read once its plugin offers it,
    // so every snapshot of a host test runs the three readers against the records the real bundle lays.
    config.current_port = "water.current.v1";
    config.pit_port = "hydrogeology.pit.v1";
    config.groundwater_port = "hydrogeology.groundwater.v1";
    config.salt_port = "hydrogeology.salt.v1";  // the salt of every chunk (H.9, I-4), read as the groundwater
    // The level requests of the player (03.8 point 2): boot() asks the set for this port as well.
    config.level_port = "flora.level.v1";
    // The stabs of the player at a corner of the levelling raster (usecase:5939, T.29): aplanar, cavar and
    // amontoar all go through this port; boot() asks the set for it as well.
    config.flatten_port = "ptg.flatten.v1";
    config.loosen_port = "ptg.loosen.v1";
    // The relief of the ground: boot() shapes it on this port before the first patch is laid.
    config.elevation_port = "ptg.elevation.v1";
    // The place of the view's camera (03.11 point 7, the level of detail): view() submits on this port.
    config.view_port = "flora.view.v1";
    // The organ templates of ase-render-data (usecase:101011 tessellate the organ templates): all three ports as
    // well, the tangent of every corner on its own (TREEGEN T.6).
    config.template_corner_port = "flora.template.corner.v1";
    config.template_triangle_port = "flora.template.triangle.v1";
    config.template_tangent_port = "flora.template.tangent.v1";
    config.organ_ports[GODOT_ORGAN_SEGMENT] = "flora.organ.segment.v1";
    config.organ_ports[GODOT_ORGAN_LEAF] = "flora.organ.leaf.v1";
    config.organ_ports[GODOT_ORGAN_MALE] = "flora.organ.male.v1";
    config.organ_ports[GODOT_ORGAN_FEMALE] = "flora.organ.female.v1";
    config.organ_ports[GODOT_ORGAN_FRUIT] = "flora.organ.fruit.v1";
    config.organ_ports[GODOT_ORGAN_ROOT] = "flora.organ.root.v1";
    // The ground cells beside the terrain samples (03.11 step 2): boot() asks the set for the port.
    config.ground_cell_port = "ptg.ground.cell.v1";
    // The camp ports of ase-pl-ingle (PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP T.0 to T.7): run_camp_action refuses
    // every camp step while camp_place_port is empty, so the fixture names all six, as the start set does.
    config.camp_place_port = "ingle.camp.v1";
    config.camp_hull_port = "ingle.hull.v1";
    config.camp_part_port = "ingle.part.v1";
    config.camp_body_port = "ingle.body.v1";
    config.camp_refuel_port = "ingle.refuel.v1";
    config.survival_fire_port = "ingle.fire.v1";
    // The instance ports of the drawn classes (03.11 step 2): boot() asks the set for them as well.
    config.instance_ports[GODOT_ORGAN_SEGMENT] = "flora.instance.segment.v1";
    config.instance_ports[GODOT_ORGAN_LEAF] = "flora.instance.leaf.v1";
    config.instance_ports[GODOT_ORGAN_MALE] = "flora.instance.male.v1";
    config.instance_ports[GODOT_ORGAN_FEMALE] = "flora.instance.female.v1";
    config.instance_ports[GODOT_ORGAN_FRUIT] = "flora.instance.fruit.v1";
    config.op_irrigate = "irrigate";
    config.op_prune = "prune";
    config.op_level = "level";
    config.op_vertex = "vertex";
    config.op_loosen = "loosen";
    config.op_shape = "shape";
    config.op_view = "view";
    config.op_lay = "lay";
    config.irrigate_amount_mm = 25.0;
    // The measured square of the client's start configuration (config/vivarium_start.json, "ground"):
    // boot() lays it on the ground port, so a square of zero edge would ask ase-terrain for nothing.
    config.ground.x = 16.0;
    config.ground.z = 16.0;
    config.ground.half_m = 12.0;
    config.ground.step_m = 0.5;
    // The relief of the client's start configuration (config/vivarium_start.json, "ground"): a floodplain.
    config.ground.height_scale_m = 0.9;
    config.ground.base_height_m = 0.35;
    // The material bands of the same floodplain: sand only in the bed of the brook, grass over the meadow (B1052)
    config.ground.sand_max_m = -0.5;
    config.ground.grass_max_m = 5.0;
    config.ground.dirt_max_m = 8.0;
    // Four patches on the places 0 to 3, the set every case finds by place; place 3 on the forest floor,
    // so the ground travels through the port both ways. Each lies in the world - a lay request without a
    // centre and a positive half edge is refused by ase-pl-flora and places nothing
    // (FloraHostPlcmSystem) - on a corner of the measured square, 12 m apart, so no two levelled discs
    // touch.
    for (uint32_t place = 0u; place < 4u; ++place) {
        VivariumPatchSpec patch;
        patch.place = place;
        patch.species = "arosaruebe";
        patch.seed = 1u + place;
        patch.soil = place == 3u ? GODOT_SOIL_FOREST : GODOT_SOIL_MEADOW;
        patch.x = kPatchCentres[place][0];
        patch.z = kPatchCentres[place][1];
        patch.half_m = kPatchHalfM;
        patch.capacity_mm = kPatchCapacityMm;
        patch.gravity_rel = kPatchGravityRel;
        patch.age_days = kPatchAgeDays;
        config.patches.push_back(patch);
    }
    add_figure_ports(config);
    return config;
}

// A host line without its colour sequences. ase-log colours words of a certain shape inside the
// message body (log_display.cpp, colorize_log_line), so a phrase can stand split by them. A CSI
// sequence runs from ESC '[' to the first byte in '@'..'~', as ansi_len reads it there.
inline std::string without_colour(const std::string& line) {
    std::string plain;
    plain.reserve(line.size());
    for (std::string::size_type i = 0; i < line.size(); ++i) {
        if (line[i] == '\x1b' && i + 1 < line.size() && line[i + 1] == '[') {
            std::string::size_type end = i + 2;
            while (end < line.size() && !(line[end] >= '@' && line[end] <= '~')) {
                ++end;
            }
            i = end;  // the loop steps over the final byte
            continue;
        }
        plain.push_back(line[i]);
    }
    return plain;
}

// `text` as ase-log displays it INSIDE a line: shorten_display_line puts every known word in its
// short form and drops fillers - but keeps a filler at the very start of a line. So the text is
// walked behind a bracket group, which the walk passes unchanged, and cut off again. The function
// is the runtime's own, exported by libase_kernel_embedded.so; these tests link it from there only.
inline std::string displayed(const std::string& text) {
    const std::string shown = ase::log::shorten_display_line("[] " + text);
    return shown.substr(shown.compare(0, 3, "[] ") == 0 ? 3u : 2u);
}

// Whether one of the host's lines carries `text`, compared in the form the lines arrive in.
inline bool any_line_carries(const std::vector<std::string>& lines, const std::string& text) {
    const std::string marker = displayed(text);
    for (const std::string& line : lines) {
        if (without_colour(line).find(marker) != std::string::npos) {
            return true;
        }
    }
    return false;
}

// THE HOST'S LINES, READ WHERE THEY LAND: the log file of the target (ASE_ADP_GODOT_TEST_LOG). The sink of
// the adapter writes each line at once to the console (logcat on Android) and keeps no queue a case could
// take from; the file sink of the same process logger carries every line in the same message form (%~ in
// both formatters, log_capture.cpp) and is flushed per line (install_logger, flush_on trace). `out` takes
// the complete lines written since the last call of this process, without their break; the cursor starts
// over when the file is gone or shorter than it (a case removed it before its host opened it, or the
// rotating sink turned it). Returns the number of lines taken.
inline uint32_t take_log_lines(std::vector<std::string>& out) {
    static std::string::size_type cursor = 0u;
    const std::string path = ASE_ADP_GODOT_TEST_LOG;
    if (!ase::fileio::file_exists(path)) {
        cursor = 0u;
        return 0u;
    }
    const std::string text = ase::fileio::read_text(path);
    cursor = text.size() < cursor ? 0u : cursor;
    uint32_t taken = 0u;
    std::string::size_type start = cursor;
    for (std::string::size_type nl = text.find('\n', start); nl != std::string::npos;
         nl = text.find('\n', start)) {
        out.push_back(text.substr(start, nl - start));
        ++taken;
        start = nl + 1u;
    }
    cursor = start;
    return taken;
}

// THE GAME HOST OF A RUN: one manager, booted on the first call of environment() with the log file of
// the executable (ASE_ADP_GODOT_TEST_LOG, one per target), torn down by the last case about it or with
// the process. Its boot lines are taken from the log file right after the boot (take_log_lines), so a case
// about the boot lines does not depend on what the cases before it took. What the boot returned is kept and reported by
// every case - a failed boot is never retried, because a second boot would be a second test environment.
struct AdapterEnvironment {
    bool attempted = false;
    std::string bundle;
    GodotHostResourceManager resources;
    ase::kernel::HostStatus booted = ase::kernel::HostStatusInvalidState;
    std::vector<std::string> boot_lines;
};

// The one environment of the run, never booted here: the boot belongs to environment(), the teardown
// below reaches it without starting a host only to stop it.
inline AdapterEnvironment& environment_storage() {
    static AdapterEnvironment env;
    return env;
}

// The one boot of the run.
// The ports a target names beyond the shared configuration (the figure ports of ase-pl-avatar); only the
// first call of environment() boots, so a target passes its extension on every call or on none.
using ConfigExtension = void (*)(VivariumStartConfig&);

inline AdapterEnvironment& environment(ConfigExtension extend = nullptr) {
    AdapterEnvironment& env = environment_storage();
    if (env.attempted) {
        return env;
    }
    env.attempted = true;
    env.bundle = ASE_ADP_GODOT_TEST_BUNDLE;
    const std::string path = ASE_ADP_GODOT_TEST_LOG;
    (void)ase::utils::fs::remove(path);
    VivariumStartConfig config = vivarium_config(env.bundle);
    if (extend != nullptr) {
        extend(config);
    }
    config.log_file = path;
    env.booted = env.resources.boot(config);
    (void)take_log_lines(env.boot_lines);
    return env;
}

// THE HOST LEAVES WHEN THE RUN ENDS, NOT WHEN THE PROCESS DOES. The environment is a function-local
// static built before the host exists; boot() builds the log resources of ase-log (its filter cache among
// them), further function-local statics, after it. Statics end in reverse order of construction, so at
// exit those end FIRST, and the manager's destructor - whose clear_all() stops the host, and the App logs
// its shutdown sequence - would reach a cache that is gone (measured 2026-10-21: SIGSEGV in should_log_loc
// from print_shutdown_sequence under ~AdapterEnvironment, after every case passed). doctest tells its
// listeners when the last case is done, inside main and before any static ends; there the host is
// stopped, and the destructor later finds nothing left to stop.
struct AdapterEnvironmentTeardown : doctest::IReporter {
    explicit AdapterEnvironmentTeardown(const doctest::ContextOptions& /*options*/) {}
    void report_query(const doctest::QueryData& /*query*/) override {}
    void test_run_start() override {}
    void test_run_end(const doctest::TestRunStats& /*stats*/) override {
        AdapterEnvironment& env = environment_storage();
        if (env.attempted) {
            env.resources.clear_all();
        }
    }
    void test_case_start(const doctest::TestCaseData& /*test*/) override {}
    void test_case_reenter(const doctest::TestCaseData& /*test*/) override {}
    void test_case_end(const doctest::CurrentTestCaseStats& /*stats*/) override {}
    void test_case_exception(const doctest::TestCaseException& /*exception*/) override {}
    void subcase_start(const doctest::SubcaseSignature& /*signature*/) override {}
    void subcase_end() override {}
    void log_assert(const doctest::AssertData& /*data*/) override {}
    void log_message(const doctest::MessageData& /*data*/) override {}
    void test_case_skipped(const doctest::TestCaseData& /*test*/) override {}
};

DOCTEST_REGISTER_LISTENER("adapter_environment_teardown", 1, AdapterEnvironmentTeardown);

// n frames of a quarter second each - one tick each and one filed real position each.
inline void advance_frames(GodotHostResourceManager& resources, uint32_t frames) {
    for (uint32_t frame = 0u; frame < frames; ++frame) {
        REQUIRE(resources.advance(0.25) == ase::kernel::HostStatusOk);
    }
}

inline const VivariumPatchView& patch_at(const GodotHostResourceManager& resources, uint32_t place) {
    const VivariumPatchView* patch = resources.get_patch_at(place);
    REQUIRE(patch != nullptr);
    return *patch;
}

// THE FOUR BEDS OF THE BUNDLE ARE FOUND BY THEIR PLACE (usecase:100364): ase-pl-flora also sows the chunks around
// them (FloraChnkSeedCalcSystem, usecase:100388), each drawn plant a patch of its own on a place above the places of
// the beds, so the host carries more patches than the four beds and the count of all patches says nothing about
// them. Counts the places 0 to 3 that resolve to a patch of exactly that place; a drawn plant on the place of a
// bed takes the bed out of the place index (GodotHostResourceManager::read_snapshot) and the bed out of this count.
inline uint32_t laid_patch_count(const GodotHostResourceManager& resources) {
    uint32_t laid = 0u;
    for (uint32_t place = 0u; place < 4u; ++place) {
        const VivariumPatchView* bed = resources.get_patch_at(place);
        if (bed != nullptr && bed->place == place) {
            ++laid;
        }
    }
    return laid;
}

// THE CAPACITY OF THE SOIL CLASS COMES SOME FRAMES AFTER THE PATCH (usecase:100364): the soil record of a patch
// stands on its port one Dissemination run per link after the patch record (HYD_SOIL_WATER_REL →
// GisHydSoilSynSystem → GIS_SOIL_WATER → FloraInpSoilComponent → flora.soil.v1), and until HydroSoilCapCalcSystem
// replaced it, the port carries NaN and then the lay capacity kPatchCapacityMm. A case that reads the capacity as
// a bound - how much to pour until a seed sprouts - reads it only after this wait: a NaN bound ends every loop
// before its first pass. Bounded by `bound_frames`; true once every one of the four patches carries its class.
inline bool await_soil_class(GodotHostResourceManager& resources, uint32_t bound_frames) {
    for (uint32_t frame = 0u; frame <= bound_frames; ++frame) {
        bool all = laid_patch_count(resources) == 4u;
        for (uint32_t place = 0u; all && place < 4u; ++place) {
            const VivariumPatchView* waiting = resources.get_patch_at(place);
            all = waiting != nullptr && !std::isnan(waiting->capacity_mm) &&
                  waiting->capacity_mm != kPatchCapacityMm;
        }
        if (all) {
            return true;
        }
        if (frame < bound_frames) {
            advance_frames(resources, 1u);
        }
    }
    return false;
}

}  // namespace ase::adp::godot::test
