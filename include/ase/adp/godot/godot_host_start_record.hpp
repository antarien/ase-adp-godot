#pragma once

/**
 * ASE GODOT ADAPTER - HOST START RECORD
 *
 * @file        godot_host_start_record.hpp
 * @brief       VivariumStartConfig - everything boot() and self_test() need: reader, ports, seat, patches, ground, brooks
 * @description One purpose of the dissolved godot_host_start_config.hpp (WRFL_ASE_TIER_WIPE, the header ratchet): the
 *              record the node fills from res://config/vivarium_start.json and from the stage Godot loaded this library
 *              from. GodotHostResourceManager holds it by value, so every unit of the manager reads this header. The
 *              submit operation names are no part of it: they stand in godot_host_start_ops.hpp behind the shared
 *              pointer ops, read only by the units that submit, so a new operation never compiles the whole manager.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-05
 * @modified    2026-12-06
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_start_animal.hpp>
#include <ase/adp/godot/godot_host_start_brook.hpp>
#include <ase/adp/godot/godot_host_start_camp_part.hpp>
#include <ase/adp/godot/godot_host_start_ground.hpp>
#include <ase/adp/godot/godot_host_start_patch.hpp>
#include <ase/adp/godot/godot_host_start_stage_read.hpp>
#include <ase/adp/godot/godot_host_start_stock.hpp>
#include <ase/adp/godot/port/organ/class/types.hpp>

#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace ase::adp::godot {

struct VivariumStartOps;  // godot_host_start_ops.hpp: the submit operation names, complete only where a unit submits

/**
 * Everything boot() and self_test() need. The node fills it from res://config/vivarium_start.json
 * and from the stage Godot loaded this library from; no value of it lives in a unit.
 */
struct VivariumStartConfig {
    VivariumStageReadFn read_stage = nullptr;  // REQUIRED: reads the bundle index and the manifests
    void*       read_stage_user = nullptr;     // handed back to read_stage unchanged
    std::shared_ptr<VivariumStartOps> ops;      // REQUIRED: the submit operation names; every record holding this pointer reads the same names, a test that changes one gives its record names of its own
    std::string library_dir;         // ABSOLUTE directory the unit libraries lie in; EMPTY: every
                                     // library is opened by its file name and the platform linker
                                     // resolves it in the app's own namespace (Android, PLAN 02.1)
    std::string files_dir;           // ABSOLUTE directory of the stage on this device's file system:
                                     // the bundle's data root lies below it (the stage itself on a
                                     // desktop, the directory its data files are placed in where the
                                     // stage is a package)
    std::string log_file;            // ABSOLUTE log file under user://, empty = callback only
    bool        start_fresh = false; // the start screen chose "offline, from the initial state": the
                                     // host starts without the last state of the owners
                                     // (KernelEmbeddedHost::set_start_fresh); false = resume from it
    bool        host_thread = false; // the host is created and ticked on a thread of its own, so the frame never waits
                                     // for a tick (P0749, host clock in the picture): advance() files the frame's
                                     // seconds and hands back the views of the last finished tick; false = the host
                                     // ticks on the thread that calls advance(), as the tests of the manager run it
    std::string patch_port;          // host port of the patches (ase-pl-flora: flora.patch.v1)
    std::string forecast_port;       // host port of the stage forecasts, one record per forecast patch (ase-pl-flora: flora.forecast.v1)
    std::string soil_port;           // host port of the soil water, one record per patch whose soil row stands (ase-pl-flora: flora.soil.v1, usecase:101340 - show the bed condition)
    std::string cond_port;           // host port of the condition codes of ase-plant, one record (ase-pl-flora: flora.cond.v1, usecase:101340 - show the bed condition)
    std::string stage_port;          // host port of the stage codes of ase-plant, one record (ase-pl-flora: flora.stage.v1, usecase:101635 - show the plant stage)
    std::string stem_port;           // host port of the stem feet ase-physics holds, one record per standing stem (ase-pl-flora: flora.stem.v1)
    std::string autumn_port;         // host port of the autumn colours, one record per patch whose colour stands (ase-pl-flora: flora.autumn.v1, usecase:101646 colour the leaves in autumn)
    std::string cap_port;            // host port of the cap radii, one record per patch whose fruit body has a cap (ase-pl-flora: flora.cap.v1, usecase:101362 scale the organ templates)
    std::string lod_port;            // host port of the graded levels, one record per patch whose plant body is graded (ase-pl-flora: flora.lod.v1, usecase:101657 grade plants by picture height)
    std::string cnpy_port;           // host port of the canopy of the whole, one record per patch whose raster cell reports a canopy (ase-pl-flora: flora.cnpy.v1, LOD 5, usecase:100387 view the plant)
    std::string clock_port;          // host port of the game clock (ase-pl-flora: flora.clock.v1)
    std::string scene_port;          // host port the patches are laid through (ase-pl-flora: flora.scene.v1)
    std::string organ_ports[GODOT_ORGAN_COUNT];  // one host port per organ class, index = GODOT_ORGAN_*
    std::string instance_ports[GODOT_DRAWN_COUNT];  // one instance port per drawn class, index = GODOT_ORGAN_* before the root
    std::string ground_port;         // host port the ground square is laid through (ase-pl-ptg: ptg.ground.v1)
    std::string brook_port;          // host port the brooks are laid through (ase-pl-water: water.brook.v1, H.8)
    std::string terrain_port;        // host port of the terrain samples (ase-pl-ptg: ptg.terrain.v1)
    std::string ground_cell_port;    // host port of the ground cells (ase-pl-ptg: ptg.ground.cell.v1)
    std::string ground_mix_port;     // host port of the ground material mix per sample (ase-pl-ptg: ptg.ground.mix.v1), read once offered
    std::string sky_port;            // host port of the sky and the light of the scene (ase-pl-sky: sky.scene.v1)
    std::string stars_port;          // host port of the visible star set at its places on the celestial sphere (ase-pl-sky: sky.stars.v1)
    std::string seed_port;           // host port of the seed bodies of ase-physics (ase-pl-flora: flora.seed.v1)
    std::string toolrack_scene_port; // host port the tool rack of a patch is laid through (ase-pl-toolrack: toolrack.scene.v1)
    std::string toolrack_rack_port;  // host port of the tool rack bodies of ase-physics (ase-pl-toolrack: toolrack.rack.v1)
    std::string survival_body_port;  // host port of each figure's body for the rail CORPO (survival.body.v1, N0530, P0715)
    std::string survival_rest_port;  // host port of each figure's rest and sleep for the rest card (survival.rest.v1, U05, N0555)
    std::string survival_comfort_port; // host port of the good bounds of every body value per figure for the bands of the rail CORPO (survival.comfort.v1, T0449)
    std::string survival_danger_port;  // host port of the bad bounds of every body value per figure for the bands of the rail CORPO (survival.danger.v1, T0449)
    std::string skill_port;          // host port of every learning entry of a figure for the RSM table of the debug layer (avatar.skill.v1, usecase:101305, MIG_ASE_SKILL_RSM B3)
    std::string skill_qnt_port;      // host port of the running time slice of each learning entry, joined to skill_port by the entry (avatar.skill.qnt.v1, usecase:101305, MIG_ASE_SKILL_RSM B3)
    std::string skill_bar_port;    // host port of every time slice of the activity bars, ordered by the adapter from slot and slc_head (avatar.skill.bar.v1, usecase:101305, MIG_ASE_SKILL_RSM B3)
    std::string skill_prg_port;    // host port of the progress, the rate, the measured time, the work and the goal values (tuc_left, tul_gain, slc_gain, slc_best) of each learning entry, joined to skill_port by the entry (avatar.skill.prg.v1, usecase:101305, MIG_ASE_SKILL_RSM B3, PLAN_ASE_VIVARIUM_RSM_HUD_EXT)
    std::string skill_evt_port;    // host port of every skill event of a figure for the notice lane, object id = the event row, a new id a new event (avatar.skill.evt.v1, usecase:101305, PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.3)
    std::string skill_lvl_port;    // host port of the level and the real bonuses of each learning entry, object id = the entry, keys bearer action l01 ssp_next lvl next_lvl (avatar.skill.lvl.v1, usecase:101305, PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.4 item 3)
    std::string skill_sess_port;   // host port of the booked sessions of each activity, object id = the session row, keys bearer acvt slot head len tuc (avatar.skill.sess.v1, usecase:101305, PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.5)
    std::string skill_level_port;  // host port of the perception stage of each figure, object id = the figure, the key level (flora.skill.v1, usecase:101440, PLAN_ASE_VIVARIUM_RSM_HUD_EXT Z1)
    std::string survival_fire_port;  // host port of every fire cell for the card FOGUEIRA (ase-pl-ingle: ingle.fire.v1, B0657)
    std::string survival_left_port;  // host port of the ash and the burn time of every fire cell for the card FOGUEIRA (ase-pl-ingle: ingle.left.v1, E0257)
    std::string survival_food_port;  // host port of the spoil of the food each figure carries for the ring ESTRAGO (survival.food.v1, U07, N0530)
    std::string survival_smoke_port; // host port of the soot in the air of each figure's cell for the smoke plume of the air mark (survival.smoke.v1, U06, D2500)
    std::string survival_stock_port; // host port the start stock of the bag is filed through (survival.stock.v1, T.8)
    std::string camp_place_port;     // host port the camp place is laid through (ase-pl-ingle: ingle.camp.v1, T.0, T.3)
    std::string camp_hull_port;      // host port each hull corner of a camp make is filed through (ase-pl-ingle: ingle.hull.v1, T.1)
    std::string camp_part_port;      // host port each part of the camp is laid through (ase-pl-ingle: ingle.part.v1, T.3)
    std::string camp_body_port;      // host port of the place and turn of every camp part body (ase-pl-ingle: ingle.body.v1, T.3)
    std::string camp_refuel_port;    // host port of the keepers laying wood this pass (ase-pl-ingle: ingle.refuel.v1, T.7)
    std::string tile_port;           // host port of the bark tiling of the internodes (ase-pl-flora: flora.tile.v1)
    std::string lineage_port;        // host port of the lineage of every shown organ (ase-pl-flora: flora.lineage.v1, TREEGEN T.9)
    std::string sway_port;           // host port of the sway of the organs on a branch (ase-pl-flora: flora.sway.v1)
    std::string bend_port;           // host port of the bend of every leaf card (ase-pl-flora: flora.bend.v1, TREEGEN T.6)
    std::string tint_port;           // host port of the colour offset of every leaf card (ase-pl-flora: flora.tint.v1, TREEGEN T.6)
    std::string atlas_port;          // host port of the atlas cell of every leaf card (ase-pl-flora: flora.atlas.v1, TREEGEN T.6)
    std::string knot_port;           // host port of the knots where a branch leaves its axis (ase-pl-flora: flora.mesh.knot.v1, N0543)
    std::string foot_port;           // host port of the foot flare of every stem at the ground (ase-pl-flora: flora.mesh.foot.v1, N0543)
    std::string scar_port;           // host port of the scars a cut branch leaves on its axis (ase-pl-flora: flora.mesh.scar.v1, N0543)
    std::string stream_port;         // host port of the water of the brooks (ase-pl-water: water.stream.v1, H.8)
    std::string current_port;        // host port of the flowing water of every river cell (ase-pl-water: water.current.v1, H.13), read once offered
    std::string quality_port;        // host port of what the water of every current cell carries (ase-pl-water: water.quality.v1, D2508), read once offered
    std::string pit_port;            // host port of the open water of every dug pit (ase-pl-hydrogeology: hydrogeology.pit.v1, H.4), read once offered
    std::string groundwater_port;    // host port of the groundwater of every chunk (ase-pl-hydrogeology: hydrogeology.groundwater.v1, H.3), read once offered
    std::string lake_port;           // host port of the lake and pond bodies (ase-pl-water: water.lake.v1, H.13), read once offered
    std::string sea_port;            // host port of the salt chunks of the sea (ase-pl-water: water.sea.v1, H.13), read once offered
    std::string glacier_port;        // host port of the chunks with glacier ice (ase-pl-water: water.glacier.v1, H.13), read once offered
    std::string terrain_raster_port; // raster port of the ground skin, one tile per chunk and drawing level (ase-pl-ptg: ptg.terrain.raster.v1, usecase:101339, T.7b), read once offered
    std::string terrain_raster_mic_port; // raster port of the 16 micro parts of a chunk at the finest level (ase-pl-ptg: ptg.terrain.raster.mic.v1, usecase:101339, P.6 point 7), read once offered
    std::string terrain_raster_flat_port; // raster port of the levelling classes of the 16 micro parts, one class per node as its height block (ase-pl-ptg: ptg.terrain.raster.flat.v1, usecase:101339, T.25 point 2), read once offered
    std::string ground_skin_port;    // host port of the blend band of the ground skin, one record (ase-pl-ptg: ptg.ground.skin.v1, usecase:101339, T.7b point 3), read once offered
    std::string salt_port;           // host port of the salt of every chunk, water half, soil half and sum (ase-pl-hydrogeology: hydrogeology.salt.v1, H.9 I-4), read once offered
    std::string level_port;          // host port the player levels a patch through (ase-pl-flora: flora.level.v1)
    std::string flatten_port;        // host port the player levels, digs and heaps the ground through, one stab at a corner (ase-pl-ptg: ptg.flatten.v1, T.29)
    std::string loosen_port;         // host port the player loosens the soil at a place through, the hoe (ase-pl-ptg: ptg.loosen.v1, B0649)
    std::string pace_port;          // host port the debug mode asks the pace of the game clock through (ase-pl-flora: flora.pace.v1)
    std::string seek_port;           // host port the debug mode moves the game clock to a computed hour through (ase-pl-flora: flora.seek.v1)
    std::string real_port;           // host port every frame files the absolute real position on, sleep included (ase-pl-flora: flora.real.v1)
    std::string date_port;           // host port of the SURA date record and of the date jumps of the debug mode (ase-pl-flora: flora.date.v1)
    std::string event_port;          // host port of the event jumps of the debug mode: the next occurrence of a kind, ase-calendar computes its date (ase-pl-flora: flora.event.v1)
    std::string day_port;            // host port of the day record: sunrise, sunset, daylight, season and the shares of day and year (ase-pl-flora: flora.day.v1, N0460)
    std::string phase_port;          // host port of the six phase records: start hour and share of each period (ase-pl-flora: flora.phase.v1, N0460)
    std::string season_port;         // host port of the four season records: first LUN and hours of light (ase-pl-flora: flora.season.v1, N0460)
    std::string arc_port;            // host port of the one record of the sky arc's shares of now, read every frame (ase-pl-flora: flora.arc.v1, N0448)
    std::string almanac_port;        // host port of the occurrences of the sky arc, one record each (ase-pl-flora: flora.almanac.v1, N0448)
    std::string event_code_port;     // host port of the codes of the calendar's kinds and rings, two records (ase-pl-flora: flora.event_code.v1, N0448)
    std::string weather_port;        // host port of the current weather and the forecast of each coming period (ase-pl-sky: sky.weather.v1, N0449)
    std::string weather_code_port;   // host port of the one record of ase-atmosphere's weather kind codes (ase-pl-sky: sky.weather.code.v1, N0449)
    std::string weather_hold_port;   // host port of the hold cases of the debug mode, one record per case (ase-pl-sky: sky.weather.hold.v1, B2155)
    std::string sap_port;            // host port of the one record of the birch's tap and bark vessel (ase-pl-flora: flora.sap.v1, N0457)
    std::string loose_port;          // host port of the soil's looseness raster, one record per cell of its ase-gis layer (ase-terrain, the owner of the compaction: terrain.loose.v1, N0456)
    std::string elevation_port;      // host port the relief of the ground is shaped through (ase-pl-ptg: ptg.elevation.v1)
    std::string view_port;           // host port the view hands the place of its camera through (ase-pl-flora: flora.view.v1)
    std::string template_corner_port;   // host port of the corners of the organ templates (ase-pl-flora: flora.template.corner.v1)
    std::string template_triangle_port;  // host port of the triangles of the organ templates (ase-pl-flora: flora.template.triangle.v1)
    std::string template_tangent_port;   // host port of the tangents of the organ template corners (ase-pl-flora: flora.template.tangent.v1, T.6)
    std::string figure_body_port;    // host port of the figures the view draws (ase-pl-avatar: avatar.body.v1)
    std::string figure_camera_port;  // host port of the player camera while it follows a figure (ase-pl-avatar: avatar.camera.v1)
    std::string figure_spawn_port;   // host port the view asks for the figure of its seat through (ase-pl-avatar: avatar.spawn.v1)
    std::string figure_stick_port;   // host port the stick of the left half leads the figure through (ase-pl-avatar: avatar.stick.v1)
    std::string figure_orbit_port;   // host port the drag of the right half turns the player camera through (ase-pl-avatar: avatar.orbit.v1)
    std::string figure_switch_port;  // host port the button cam.mode switches the camera through (ase-pl-avatar: avatar.switch.v1)
    std::string figure_release_port; // host port soul.mode hands the figure to the AI through (ase-pl-avatar: avatar.release.v1)
    std::string figure_seize_port;   // host port soul.mode takes the figure back from the AI through (ase-pl-avatar: avatar.seize.v1)
    std::string figure_hold_port;    // host port the hand of Phase 06 puts its thing into the figure's hand through (ase-pl-avatar: avatar.hold.v1)
    std::string figure_drop_port;    // host port the hand of Phase 06 empties the figure's hand through (ase-pl-avatar: avatar.drop.v1)
    std::string figure_don_port;     // host port the pack of the seat goes on the figure's back through (ase-pl-avatar: avatar.don.v1, N0590)
    std::string figure_fill_port;   // host port brookTap fills the vessel of the figure's hand through (ase-pl-avatar: avatar.fill.v1)
    std::string figure_drain_port;   // host port the release of the can lets its litres go through (ase-pl-avatar: avatar.drain.v1)
    std::string figure_gear_port;   // host port of the pieces every figure carries (ase-pl-avatar: avatar.gear.v1)
    std::string figure_code_port;    // host port of the codes gait, soul and camera of the body record are compared against (ase-pl-avatar: avatar.code.v1)
    std::string figure_rig_port;     // host port the scene reports the measured skeleton of a figure through (ase-pl-avatar: avatar.rig.v1)
    std::string figure_turn_port;    // host port the drag of the right half turns the figure itself through (ase-pl-avatar: avatar.turn.v1)
    std::string figure_area_port;    // host port the view binds a figure to the area plate it stands on through (ase-pl-avatar: avatar.area.v1)
    std::string figure_boundary_port;  // host port of the bumps of walking bodies against the chunk edge (ase-pl-avatar: avatar.boundary.v1)
    std::string figure_stand_port;     // host port of whether ase-physics holds each figure on its ground (ase-pl-avatar: avatar.stand.v1, usecase:101588)
    std::string don;                 // the item key the figure of this seat wears on its back from its first stand (ranzen)
    std::vector<VivariumStockSpec> stock;  // the start stock of the bag of the figure of this seat, one request per piece
    double      camp_x = 0.0;        // the centre of the stone ring, world metres east (entry camp, measured in T.0)
    double      camp_z = 0.0;        // the centre of the stone ring, world metres north (entry camp, measured in T.0)
    uint32_t    camp_place = 0;      // the patch whose stem foot the parts are placed from (entry camp.place)
    std::vector<VivariumCampPartSpec> camp_parts;  // every body of the camp fire, one part request each (camp.parts)
    uint32_t    figure_seat = 0;     // the seat of this view: ase-player names the figure it spawns after it
    double      figure_x = 0.0;      // spawn place of the figure, world metres east
    double      figure_z = 0.0;      // spawn place of the figure, world metres north
    uint32_t    figure_place = 0;    // place of the patch whose plate the figure of this seat is bound to (07.7): a relation, never found by where the figure stands
    std::string figure_character;    // key of the character the figure of this seat plays, as data/creation_characters.json of ase-creation names it; the spawn request carries its hash
    double      irrigate_amount_mm = 0.0;  // water one press of Regar pours, mm
    std::string animal_spawn_port;           // host port the animals are laid through (ase-pl-fauna: fauna.spawn.v1, usecase:100932 - spawn a wild creature); empty = the start file names none
    std::vector<VivariumAnimalSpec> animals;  // the animals the game host lays through the spawn port of ase-pl-fauna
    std::vector<VivariumPatchSpec> patches;  // the patches the game host lays, every place once
    VivariumGroundSpec ground;               // the square of terrain the view draws
    std::vector<VivariumBrookSpec> brooks;   // the brooks the game host lays
};

}  // namespace ase::adp::godot
