#[[
ASE ADAPTER TEST GROUP

@file        adp_godot_pure_sources.cmake
@brief       The source each target of pure computation of the adapter compiles, by its short name
@description The name table of the loop over the targets of pure computation in tests/CMakeLists.txt of the adapter
             (neither bundle nor Godot): for the short name in _adp_godot_pure_test it sets _adp_godot_pure_source,
             the one test unit of the target ase-adp-godot-<name>-test (ONE TARGET, ONE SOURCE). Cut out of that
             file when it reached the dedication floor of 500 lines (WRFL_ASE_COMPONENT_DESIGN); one purpose, the
             table. Included inside the loop body; include() runs in the scope of its caller, so the variables are
             the loop's own and every source path resolves against the tests directory. A name the table does not
             know compiles the asset showcase, as the loop did before the cut.

@module      ase-adp-godot
@layer       adapter (3rd-party isolation, consumed by L5 clients)
@actor       Tier Build Orchestrator (TIERBUIORC)
@usecase     usecase:100035 - compile used headers
@design      DSGN_021
@created     2026-12-09
@modified    2026-12-09
@version     00.00.01.00001 [init]

Copyright (c) Jan Ohlmann. All rights reserved.
Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
SPDX-License-Identifier: LicenseRef-ASE-LIC
]]

if(_adp_godot_pure_test STREQUAL "layout")
    set(_adp_godot_pure_source test_godot_view_layout.cpp)
elseif(_adp_godot_pure_test STREQUAL "plant")
    set(_adp_godot_pure_source test_godot_plant_view.cpp)
elseif(_adp_godot_pure_test STREQUAL "instances")
    set(_adp_godot_pure_source test_godot_plant_instances.cpp)
elseif(_adp_godot_pure_test STREQUAL "bark")
    set(_adp_godot_pure_source test_godot_plant_bark.cpp)
elseif(_adp_godot_pure_test STREQUAL "bend")
    set(_adp_godot_pure_source test_godot_plant_bend.cpp)  # usecase:6540 generate plant organs, TREEGEN T.6
elseif(_adp_godot_pure_test STREQUAL "tubes")
    set(_adp_godot_pure_source test_godot_plant_tubes.cpp)  # usecase:101613 lay bark tubes
elseif(_adp_godot_pure_test STREQUAL "ring")
    set(_adp_godot_pure_source test_godot_tube_ring.cpp)  # usecase:101644 count ring corners by size
elseif(_adp_godot_pure_test STREQUAL "stroke")
    set(_adp_godot_pure_source test_godot_stroke_mesh.cpp)  # usecase:101440 grow the interface with skills, T0357
elseif(_adp_godot_pure_test STREQUAL "knots")
    set(_adp_godot_pure_source test_godot_knot_store.cpp)  # usecase:101613 lay bark tubes, N0543
elseif(_adp_godot_pure_test STREQUAL "impostor")
    set(_adp_godot_pure_source test_godot_plant_impostor.cpp)  # usecase:101613, the card of a far body
elseif(_adp_godot_pure_test STREQUAL "level")
    set(_adp_godot_pure_source test_godot_plant_level.cpp)  # usecase:101657 grade plants by picture height, B0897
elseif(_adp_godot_pure_test STREQUAL "templates")
    set(_adp_godot_pure_source test_godot_plant_templates.cpp)
elseif(_adp_godot_pure_test STREQUAL "capscale")
    set(_adp_godot_pure_source test_godot_cap_scale.cpp)  # usecase:101362 scale the organ templates
elseif(_adp_godot_pure_test STREQUAL "groundtops")
    set(_adp_godot_pure_source test_godot_ground_tops.cpp)  # usecase:101650 show the river water, P0733
elseif(_adp_godot_pure_test STREQUAL "grndrst")
    set(_adp_godot_pure_source test_godot_grnd_rst_store.cpp)  # usecase:101339 show the ground around plant, T.7b: the window store of the ground skin raster
elseif(_adp_godot_pure_test STREQUAL "grndbatch")
    set(_adp_godot_pure_source test_godot_grnd_rst_batch.cpp)  # usecase:101339 show the ground around plant, T.7b: the batch between the host's thread and the window store
elseif(_adp_godot_pure_test STREQUAL "grndmic")
    set(_adp_godot_pure_source test_godot_grnd_mic_reader.cpp)  # usecase:101339 show the ground around plant, P.6 point 7: the micro parts laid into one tile per chunk
elseif(_adp_godot_pure_test STREQUAL "grndclip")
    set(_adp_godot_pure_source test_godot_grnd_clip_grid.cpp)  # usecase:101339 show the ground around plant, T.7b: the fixed ring grid of every drawing level
elseif(_adp_godot_pure_test STREQUAL "grndplace")
    set(_adp_godot_pure_source test_godot_grnd_clip_place.cpp)  # usecase:101339 show the ground around plant, T.7b: the place of every drawing level around the figure's chunk
elseif(_adp_godot_pure_test STREQUAL "grndpick")
    set(_adp_godot_pure_source test_godot_grnd_rst_pick.cpp)  # usecase:101339 show the ground around plant, T.7b: the first place a ray meets the ground skin
elseif(_adp_godot_pure_test STREQUAL "grndmark")
    set(_adp_godot_pure_source test_godot_grnd_rst_mark.cpp)  # usecase:101339 show the ground around plant, T.7b: the marks of the ground state on the skin
elseif(_adp_godot_pure_test STREQUAL "grndlay")
    set(_adp_godot_pure_source test_godot_grnd_rst_lay.cpp)  # usecase:101339 show the ground around plant, T.7b point 4: the skin under the water
elseif(_adp_godot_pure_test STREQUAL "framerate")
    set(_adp_godot_pure_source test_godot_hud_frame_rate.cpp)  # usecase:101440 grow the interface with skills
elseif(_adp_godot_pure_test STREQUAL "stand")
    set(_adp_godot_pure_source test_godot_plant_stand.cpp)
elseif(_adp_godot_pure_test STREQUAL "binding")
    set(_adp_godot_pure_source test_godot_asset_binding.cpp)
elseif(_adp_godot_pure_test STREQUAL "ground")
    set(_adp_godot_pure_source test_godot_plant_ground.cpp)
elseif(_adp_godot_pure_test STREQUAL "groundbuild")
    set(_adp_godot_pure_source test_godot_plant_ground_build.cpp)  # usecase:101339 show the ground around plant, P0760: the flat slot table and the map lay the same ground
elseif(_adp_godot_pure_test STREQUAL "groundmix")
    set(_adp_godot_pure_source test_godot_plant_ground_mix.cpp)  # usecase:101339 show the ground around plant, 03.11: the ground mix on CUSTOM0
elseif(_adp_godot_pure_test STREQUAL "figlayout")
    set(_adp_godot_pure_source test_godot_hud_figure_layout.cpp)  # usecase:101440 grow the interface with skills
elseif(_adp_godot_pure_test STREQUAL "figswitch")
    set(_adp_godot_pure_source test_godot_hud_figure_switch_hit.cpp)  # usecase:101554 receive player input
elseif(_adp_godot_pure_test STREQUAL "figzoom")
    set(_adp_godot_pure_source test_godot_hud_figure_zoom.cpp)  # usecase:101440 grow the interface with skills, EXT_2 rows 4a, 7, 8a, 17 to 17e
elseif(_adp_godot_pure_test STREQUAL "figlevel")
    set(_adp_godot_pure_source test_godot_figure_level_draw.cpp)  # usecase:101588 move player figure over ground, F1712
elseif(_adp_godot_pure_test STREQUAL "bagstate")
    set(_adp_godot_pure_source test_godot_hud_bag_state.cpp)  # usecase:101440 grow the interface with skills, EXT_2 rows 19b and 142
elseif(_adp_godot_pure_test STREQUAL "prunemarks")
    set(_adp_godot_pure_source test_godot_hud_prune_marks.cpp)  # usecase:100365 prune a branch, EXT_2 row 135
elseif(_adp_godot_pure_test STREQUAL "debuggate")
    set(_adp_godot_pure_source test_godot_hud_debug_gate.cpp)  # usecase:101440 grow the interface with skills, EXT_2 rows 1c, 3a, 6, 122, 272
elseif(_adp_godot_pure_test STREQUAL "rulebounds")
    set(_adp_godot_pure_source test_godot_hud_rule_bounds.cpp)  # usecase:101440 grow the interface with skills, EXT_2 rules R1 point 3 and R3
elseif(_adp_godot_pure_test STREQUAL "waterfire")
    set(_adp_godot_pure_source test_godot_hud_water_fire.cpp)  # usecase:101440 grow the interface with skills, EXT_2 rows 13f, 133, 16, 16a
elseif(_adp_godot_pure_test STREQUAL "crumbs")
    set(_adp_godot_pure_source test_godot_hud_ground_crumbs.cpp)  # usecase:101339 show the ground around plant, HUD row N08 (B1096)
elseif(_adp_godot_pure_test STREQUAL "flagkeep")
    set(_adp_godot_pure_source test_godot_hud_flag_keep.cpp)  # usecase:101440 grow the interface with skills, EXT_2 row 15: the whole fire flag off the resting stick
elseif(_adp_godot_pure_test STREQUAL "warmth")
    set(_adp_godot_pure_source test_godot_hud_warmth_scale.cpp)  # usecase:101440 grow the interface with skills, EXT_2 rows 9, 9b and 9e: the colours of CONFORTO
elseif(_adp_godot_pure_test STREQUAL "focuslayout")
    set(_adp_godot_pure_source test_godot_hud_focus_layout.cpp)  # usecase:100387 view the plant
elseif(_adp_godot_pure_test STREQUAL "skyweather")
    set(_adp_godot_pure_source test_godot_hud_sky_band_weather.cpp)  # usecase:5606 observe the sky, EXT_2 rows 5a to 5c
elseif(_adp_godot_pure_test STREQUAL "hold")
    set(_adp_godot_pure_source test_godot_start_hold.cpp)  # usecase:100387 view the plant
elseif(_adp_godot_pure_test STREQUAL "water")
    set(_adp_godot_pure_source test_godot_plant_water.cpp)
elseif(_adp_godot_pure_test STREQUAL "waterpit")
    set(_adp_godot_pure_source test_godot_plant_water_pit.cpp)  # usecase:101339, the water of the pits (D2506)
elseif(_adp_godot_pure_test STREQUAL "waterband")
    set(_adp_godot_pure_source test_godot_plant_water_band.cpp)  # usecase:101363 band entities by distance, H.13
elseif(_adp_godot_pure_test STREQUAL "waterkinds")
    set(_adp_godot_pure_source test_godot_plant_water_kinds.cpp)  # usecase:101339, the lake, sea and glacier water
elseif(_adp_godot_pure_test STREQUAL "keeper")
    set(_adp_godot_pure_source test_godot_keeper_flow.cpp)
elseif(_adp_godot_pure_test STREQUAL "focus")
    set(_adp_godot_pure_source test_godot_patch_focus.cpp)
elseif(_adp_godot_pure_test STREQUAL "seed")
    set(_adp_godot_pure_source test_godot_new_seed.cpp)
elseif(_adp_godot_pure_test STREQUAL "exposure")
    set(_adp_godot_pure_source test_godot_scene_exposure.cpp)
elseif(_adp_godot_pure_test STREQUAL "window")
    set(_adp_godot_pure_source test_godot_client_window.cpp)
elseif(_adp_godot_pure_test STREQUAL "context")
    set(_adp_godot_pure_source test_godot_hud_context_resolver.cpp)  # usecase:101440 grow the interface with skills
elseif(_adp_godot_pure_test STREQUAL "signs")
    set(_adp_godot_pure_source test_godot_hud_context_signs.cpp)  # usecase:101440 grow the interface with skills
elseif(_adp_godot_pure_test STREQUAL "chips")
    set(_adp_godot_pure_source test_godot_hud_context.cpp)  # usecase:101440 grow the interface with skills
elseif(_adp_godot_pure_test STREQUAL "pose")
    set(_adp_godot_pure_source test_godot_figure_pose.cpp)  # usecase:2157 go to Sleep, FIRECAMP T.11: no figure sleeps standing
elseif(_adp_godot_pure_test STREQUAL "rsmtable")
    set(_adp_godot_pure_source test_godot_hud_debug_rsm.cpp)  # usecase:101305 show skill progress, MIG_ASE_SKILL_RSM B6
elseif(_adp_godot_pure_test STREQUAL "registro")
    set(_adp_godot_pure_source test_godot_hud_debug_registro.cpp)  # usecase:101120 clock the growth cycle, PHASE_06_HUD_EXT D01: the row REGISTRO of SALTO inside the drawer
elseif(_adp_godot_pure_test STREQUAL "step")
    set(_adp_godot_pure_source test_godot_figure_step.cpp)  # usecase:101588 move player figure over ground, B0943: smooth between steps, turn free of the frame rate
elseif(_adp_godot_pure_test STREQUAL "arc")
    set(_adp_godot_pure_source test_godot_hud_arc.cpp)  # usecase:101440 grow the interface with skills, EXT.6: the turn, the fade, the codes and the bridge of the sky arc
elseif(_adp_godot_pure_test STREQUAL "arcnow")
    set(_adp_godot_pure_source test_godot_hud_arc_now.cpp)  # usecase:101440 grow the interface with skills, B1432: the now line of the sky arc folds its frames into windows
elseif(_adp_godot_pure_test STREQUAL "activityart")
    set(_adp_godot_pure_source test_godot_hud_activity_art.cpp)  # usecase:101440 grow the interface with skills, MIG_ASE_SKILL_RSM B7: the thirteen activity symbols
elseif(_adp_godot_pure_test STREQUAL "activitybars")
    set(_adp_godot_pure_source test_godot_hud_activity_bars.cpp)  # usecase:101305 show skill progress, MIG_ASE_SKILL_RSM B5: the order, the places and the hit of the activity bars
elseif(_adp_godot_pure_test STREQUAL "rsmnotice")
    set(_adp_godot_pure_source test_godot_hud_rsm_notice.cpp)  # usecase:101440 grow the interface with skills, RSM EXT.3 step 6: a new row once, the merge, one notice at a time, none while a menu is used
elseif(_adp_godot_pure_test STREQUAL "uiwarm")
    set(_adp_godot_pure_source test_godot_hud_ui_warm.cpp)  # usecase:101440 grow the interface with skills, P0777: a waiting line readies a budget a frame, the held clock of a waiting layer
elseif(_adp_godot_pure_test STREQUAL "activitygoal")
    set(_adp_godot_pure_source test_godot_hud_activity_goal.cpp)  # usecase:101305 show skill progress, RSM step 7: the goal picked, the strip share, the record height and its gold
elseif(_adp_godot_pure_test STREQUAL "activitysess")
    set(_adp_godot_pure_source test_godot_hud_activity_sess.cpp)  # usecase:101305 show skill progress, RSM EXT.5 item 2: the session curve of a held bar, its order, shares and activity filter
elseif(_adp_godot_pure_test STREQUAL "jumpeclipse")
    set(_adp_godot_pure_source test_godot_jump_eclipse.cpp)  # usecase:101120 clock the growth cycle, D2256: an eclipse jump stands, searches on to the next prediction or ends as no_eclipse
elseif(_adp_godot_pure_test STREQUAL "jumpgrow")
    set(_adp_godot_pure_source test_godot_jump_grow.cpp)  # usecase:101120 clock the growth cycle, F1958: a height jump seeks the hour ase-phytomer answered, the winter leg goes to the first LUNBREX of GLACIX
elseif(_adp_godot_pure_test STREQUAL "handstab")
    set(_adp_godot_pure_source test_godot_hud_hand_stab.cpp)  # usecase:101440 grow the interface with skills, B0941: ten lowers at one finger point act on one ground
elseif(_adp_godot_pure_test STREQUAL "weatherline")
    set(_adp_godot_pure_source test_godot_hud_weather_line.cpp)  # usecase:101440 grow the interface with skills, B1372: a wind step writes one line and rewrites no place set
elseif(_adp_godot_pure_test STREQUAL "placeset")
    set(_adp_godot_pure_source test_godot_hud_place_set.cpp)  # usecase:101440 grow the interface with skills, B1448: a place set written as the lines that came and went
elseif(_adp_godot_pure_test STREQUAL "brooktell")
    set(_adp_godot_pure_source test_godot_hud_brook_tell.cpp)  # usecase:101440 grow the interface with skills, Phase 13 LOG: the brook line told when its cause key changes, the run of the key before whole
elseif(_adp_godot_pure_test STREQUAL "gwline")
    set(_adp_godot_pure_source test_godot_groundwater_line.cpp)  # usecase:100364 host the engine embedded, F1526: the groundwater line told when its figures change, never per moved stock
elseif(_adp_godot_pure_test STREQUAL "camphull")
    set(_adp_godot_pure_source test_godot_camp_hull.cpp)  # usecase:5436 kindle fire, B1467: the hull corners of one camp frame never pass the room of the port queue
elseif(_adp_godot_pure_test STREQUAL "survivalband")
    set(_adp_godot_pure_source test_godot_hud_survival_band.cpp)  # usecase:101440 grow the interface with skills, EXT_2 row 11: each body value's band from survival.comfort.v1 and survival.danger.v1 over the SHA band
elseif(_adp_godot_pure_test STREQUAL "shaderule")
    set(_adp_godot_pure_source test_godot_hud_ui_shade.cpp)  # usecase:101440 grow the interface with skills, D2782: the bars and rings through their shader only with nothing over them, flat under pack, pouch, drag, toast and debug
elseif(_adp_godot_pure_test STREQUAL "pendisc")
    set(_adp_godot_pure_source test_godot_hud_ui_pen_disc.cpp)  # usecase:101440 grow the interface with skills, B1754: the kept disc and ring of the pen cover what Godot's antialiased circle covered
elseif(_adp_godot_pure_test STREQUAL "handverbs")
    set(_adp_godot_pure_source test_godot_hud_hand_verbs.cpp)  # usecase:101440 grow the interface with skills, EXT_2 U.10 P-d: the verb chips above the hand never overlap
else()
    set(_adp_godot_pure_source test_godot_asset_showcase.cpp)
endif()
