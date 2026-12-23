#pragma once

/**
 * ASE ADAPTER TESTS - THE START CONFIGURATION OF THE GODOT TEST HOSTS
 *
 * @file        test_godot_host_config.hpp
 * @design      DSGN_021
 * @brief       The client's start configuration and the stage reader every game host of the adapter tests boots with
 * @description The game hosts of the adapter tests (test_godot_host_support.hpp, environment()) boot over the SAME
 *              bundle Godot loads and with the ports, patches and figure the client's start configuration names
 *              (config/vivarium_start.json). This header holds that one configuration: the stage reader, the four
 *              patches, the measured square and its relief, and the figure ports.
 *
 *              THE PATCHES COME FROM THE START CONFIGURATION (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS):
 *              with a host present ase-pl-flora lays none of its own, and the manager asks for each
 *              configured patch with a lay request. The configuration names four, places 0 to 3, each
 *              with 100 mm field capacity and 20 mm start water (the plugin's types.hpp), a seed of a
 *              healthy stand. The tests find them by place, never by a guessed object id.
 *
 *              THE PATCHES LAY THE SPECIES OF THE CLIENT (register B1511): betula_pendula, as place 0 of
 *              config/vivarium_start.json. ase-pl-flora judges every patch against the flat-site demand of its
 *              species (PLT_SPEC_FLAT_DEV_M, PLT_SPEC_FLAT_SLOPE_SHARE, PLT_SPEC_FLAT_FURROW of
 *              plant_species.json, PLAN_ASE_VIVARIUM_PHASE_11_TERR T.27 point 3, A-37) and refuses a species
 *              without it; arosaruebe, a crop whose demand the design does not give, laid no patch and every
 *              patch height stayed unset. The seed stays 1 + place, so place 0 (seed 1) is the founder that
 *              bears lateral buds (data/probes/runs/founder_lat_buds_b1511_1202.txt).
 *
 *              THE STAGE READER IS THE TEST'S OWN (PLAN_ASE_VIVARIUM_PHASE_02_ANDROID 02.1): the node
 *              reads index and manifests through Godot's FileAccess, these tests through ase-fileio from
 *              the bundle directory - the manager sees only VivariumStageReadFn.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-02
 * @modified    2026-12-09
 * @version     00.00.02.00008 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_host_start_ops.hpp>
#include <ase/adp/godot/patch/types.hpp>
#include <ase/adp/godot/port/organ/class/types.hpp>
#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>

#include <cstdint>
#include <memory>
#include <string>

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
// The species every test patch is laid with: the catalog key of place 0 of config/vivarium_start.json, a species
// that carries its flat-site demand in plant_species.json (B1511, A-37).
inline constexpr const char* kPatchSpecies = "betula_pendula";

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
    if (!config.ops) {
        config.ops = std::make_shared<VivariumStartOps>();
    }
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
    config.ops->op_spawn = "spawn";
    config.ops->op_steer = "steer";
    config.ops->op_turn = "turn";
    config.ops->op_switch = "switch";
    config.ops->op_release = "release";
    config.ops->op_seize = "seize";
    config.ops->op_hold = "hold";
    config.ops->op_drop = "drop";
    config.ops->op_don = "don";
    config.ops->op_fill = "fill";
    config.ops->op_drain = "drain";
    config.ops->op_measure = "measure";
    config.ops->op_bind = "bind";
    // The day and the four seasons as the start configuration names them (N0460): hours_to_summer reads the day of the
    // year from the day record and the first LUNBREX of IGNIX from the season set (T0415).
    config.day_port = "flora.day.v1";
    config.season_port = "flora.season.v1";
    // The three ports of the sky arc as the start configuration names them (N0448, config/vivarium_start.json
    // section ports): without event_code_port read_arc never reads flora.event_code.v1, the codes of the kinds stay
    // unknown and every jump to a stage or a season goes nowhere (AC-AVT-ADP-GODOT-0015).
    config.arc_port = "flora.arc.v1";
    config.almanac_port = "flora.almanac.v1";
    config.event_code_port = "flora.event_code.v1";
    config.figure_seat = kFigureSeat;
    config.figure_x = kFigureSpawnX;
    config.figure_z = kFigureSpawnZ;
}

// The client's start configuration over the bundle directory `bundle`, which must outlive it: the
// libraries are opened by path there and the data root lies below it, as on the desktop.
inline VivariumStartConfig vivarium_config(std::string& bundle) {
    VivariumStartConfig config;
    config.ops = std::make_shared<VivariumStartOps>();  // the operation names of the start file, below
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
    config.ops->op_real = "real";
    // The two cases of time of the debug mode (usecase:101120): the time lapse asks a pace on the pace
    // port, a jump moves the clock once through the seek port or, as a SURA date, through the date port.
    // An empty port name is refused by the kernel's port registry before the request reaches ase-pl-flora.
    config.pace_port = "flora.pace.v1";
    config.seek_port = "flora.seek.v1";
    config.ops->op_pace = "pace";
    config.ops->op_seek = "seek";
    config.ops->op_seek_date = "seek_date";
    // The event jump and the weather jump of the debug mode as the start configuration names them (ports.event,
    // ports.weather, operations seek_event and seek_weather): without them seek_event files its request on an empty
    // port, the kernel refuses it, and no jump to a stage or a season is ever judged (AC-AVT-ADP-GODOT-0015).
    config.event_port = "flora.event.v1";
    config.weather_port = "sky.weather.v1";
    config.ops->op_seek_event = "seek_event";
    config.ops->op_seek_weather = "seek_weather";
    // The stock of the figure as the start configuration names its operation (operations.stock)
    config.ops->op_stock = "stock";
    config.scene_port = "flora.scene.v1";
    // The ground of the scene (03.8) and the sky of the scene (03.11 step 3): boot() asks the set for
    // these ports like for the others, so the tests name them as the client's start configuration does.
    config.ground_port = "ptg.ground.v1";
    config.brook_port = "water.brook.v1";
    config.terrain_port = "ptg.terrain.v1";
    // The ground skin (T.7b, P.6 point 7, T.25 point 2): a chunk the skin carries gets no row on the terrain sample
    // port (RenderDataHubGrndPubSystem STEP 2d), so a test reads the ground where the view draws it, on these four
    // ports, named as the client's start configuration names them.
    config.terrain_raster_port = "ptg.terrain.raster.v1";
    config.terrain_raster_mic_port = "ptg.terrain.raster.mic.v1";
    config.terrain_raster_flat_port = "ptg.terrain.raster.flat.v1";
    config.ground_skin_port = "ptg.ground.skin.v1";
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
    config.ops->op_irrigate = "irrigate";
    config.ops->op_prune = "prune";
    config.ops->op_level = "level";
    config.ops->op_vertex = "vertex";
    config.ops->op_loosen = "loosen";
    config.ops->op_shape = "shape";
    config.ops->op_view = "view";
    config.ops->op_lay = "lay";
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
        patch.species = kPatchSpecies;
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

}  // namespace ase::adp::godot::test
