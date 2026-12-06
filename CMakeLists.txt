cmake_minimum_required(VERSION 3.25)

#[[
ASE GODOT ADAPTER BUILD CONFIGURATION

@file        CMakeLists.txt
@brief       Build configuration for ase-adp-godot
@description 3rd-party isolation module for Godot 4.5 (godot-cpp). The ONLY place that registers a
             Godot class (AseVivariumView, through the GDExtension class interface - no C++ type
             derives from a Godot type) and that holds the GDExtension entry
             ase::adp::godot::vivarium_library_init (PLAN_ASE_VIVARIUM_PHASE_01_INTEG 01.2).

             Built inside the embedded closure of clients/avt-client-android: it binds godot::cpp
             and ase::kernel-embedded - never a unit of the set the host loads, never a module or
             plugin header. The host part (GodotHostResourceManager) is a separate static library
             WITHOUT any Godot type, so its tests run without a Godot process.

             The version of this adapter reaches the program through build.identity, staged by
             scripts/stage_native.py (identity_text) and read with identity_value(identity_,
             "adapter_version"); no source of the adapter reads a compile definition of it.

@module      ase-adp-godot
@layer       adapter (3rd-party isolation, consumed by L5 clients)
@actor       Vivarium Steward (VIVARIUSTE)
@usecase     usecase:101019 - start the client window
@design      DSGN_016
@created     2026-10-05
@modified    2026-12-06

Copyright (c) Jan Ohlmann. All rights reserved.
Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
SPDX-License-Identifier: LicenseRef-ASE-LIC
]]

#[[ VERBOTEN: no module or plugin header and no unit of the embedded set - the adapter binds
    godot::cpp, ase::kernel-embedded and header-only L0 libraries only, never ase::log (the log
    runtime lives once, inside libase_kernel_embedded.so) ]]

# Parse local VERSION (SSOT) if not building from root
if(NOT DEFINED ASE_ADP_GODOT_VERSION)
    if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION")
        message(FATAL_ERROR "VERSION file not found: ${CMAKE_CURRENT_SOURCE_DIR}/VERSION")
    endif()
    file(STRINGS "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" _VERSION_LINES)
    foreach(_LINE ${_VERSION_LINES})
        if(_LINE MATCHES "^ASE_ADP_GODOT=(.*)$")
            set(ASE_ADP_GODOT_VERSION "${CMAKE_MATCH_1}")
        endif()
    endforeach()
    if(NOT DEFINED ASE_ADP_GODOT_VERSION)
        message(FATAL_ERROR "ASE_ADP_GODOT version not found in VERSION file")
    endif()
endif()

project(ase-adp-godot VERSION ${ASE_ADP_GODOT_VERSION} LANGUAGES CXX)

message(STATUS "Configuring ${PROJECT_NAME} v${PROJECT_VERSION}")

# ── Inputs from the embedding closure - named, never silently replaced ─────
foreach(_adp_godot_dep godot::cpp ase::kernel-embedded ase::fileio ase::utils ase::math tomlplusplus::tomlplusplus)
    if(NOT TARGET ${_adp_godot_dep})
        message(FATAL_ERROR "ase-adp-godot: target ${_adp_godot_dep} missing - the embedding CMake (clients/avt-client-android) adds it before this adapter")
    endif()
endforeach()

# ── Host part: one KernelEmbeddedHost behind a resource manager, the placement of the view's layout
#    on a surface of any aspect ratio, the plant geometry from the organ views and the template ports, the visible orders by
#    frame time and the asset binding (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.1, 03.2) - no Godot type
#    in any of them, so all are tested without a Godot process ──
add_library(ase-adp-godot-host STATIC
    src/godot_host_resource_manager.cpp
    src/godot_host_record.cpp        # the value under a key of a port record (usecase:101344 carry host records to app)
    src/godot_hud_arc_pure.cpp       # the turn of a ring, the fade of its ends and the names of the calendar's codes, without a Godot type (usecase:101440 grow the interface with skills, EXT.6)
    src/godot_hud_ui_pen_disc_pure.cpp  # the triangles of an antialiased disc and ring as Godot lays them, without a Godot type (usecase:101440 grow the interface with skills, B1754)
    src/godot_hud_spine_pure.cpp     # where the plant card's values end beside the body rail, without a Godot type (usecase:101440 grow the interface with skills, B0937)
    src/godot_hud_figure_focus_pure.cpp  # whether the reach square of the seat's figure meets the frame, without a Godot type (usecase:101554 receive player input, B1827)
    src/godot_hud_figure_zoom_pure.cpp  # the zoom rail's pieces around its knob and the fade of its metres, without a Godot type (usecase:101440 grow the interface with skills, EXT_2 17b, 17d)
    src/godot_hud_prune_marks_pure.cpp  # the cut mark nearest to the finger where two hit circles overlap, without a Godot type (usecase:100365 prune a branch, EXT_2 135)
    src/godot_vivarium_hud_carry_spoil_pure.cpp  # which carried thing of the led figure takes which piece's spoil, without a Godot type (usecase:101440, EXT_2 19g)
    src/godot_hud_survival_band_pure.cpp  # which ends of a body value's band the comfort and danger records give, without a Godot type (usecase:101440, EXT_2 11)
    src/godot_vivarium_jump_eclipse_pure.cpp  # whether an eclipse jump stands, searches on or ends, without a Godot type (usecase:101120 clock the growth cycle, D2256)
    src/godot_vivarium_hud_water_places_pure.cpp  # where the water marks stand: along the brooks and at every vessel with water, without a Godot type (usecase:101440, EXT_2 13f, 133)
    src/godot_vivarium_hud_stab_pure.cpp  # which ground a lower or raise acts on: the held one at the same place, without a Godot type (usecase:101440, B0941)
    src/godot_vivarium_hud_weather_pure.cpp  # the kind the place set names the weather group by and the weather line at each change, without a Godot type (usecase:101440, B1372)
    src/godot_vivarium_hud_place_set.cpp     # place_change_notes: a place set as the lines that came and went, without a Godot type (usecase:101440, B1448)
    src/godot_hud_sign_brook_tell.cpp        # brook_tell: the brook line told when its cause key changes, without a Godot type (usecase:101440, Phase 13 LOG)
    src/godot_vivarium_camp_hull.cpp         # camp_hull_frame: the hull corners one camp frame files, never more than the port queue holds (usecase:5436, B1467)
    src/godot_hud_flag_pure.cpp      # the bar of a flag as long as its widest measured line plus the inner margin, without a Godot type (usecase:101440, EXT_2 R2.2)
    src/godot_hud_ui_warm_pure.cpp   # what one frame readies of a waiting line and the held clock of a waiting layer, without a Godot type (usecase:101440, P0777)
    src/godot_hud_hand_verbs_pure.cpp  # the angle of each verb chip on its arc above the hand, without a Godot type (usecase:101440, EXT_2 U.10 P-d)
    src/godot_organ_records.cpp     # organ, bark, tile, sway and instance records as views (usecase:100974 lay out organ records)
    src/godot_terrain_samples.cpp    # terrain records as ground samples (usecase:100971 lay out terrain samples)
    src/godot_view_layout.cpp
    src/godot_plant_geometry.cpp
    src/godot_plant_instances.cpp    # the instance buffers of the plants (usecase:101348 hand organ instances to app, 03.11)
    src/godot_plant_tubes.cpp        # the bark tube of every axis per body (usecase:101613 lay bark tubes, B0295 point 4)
    src/tube/godot_knot_resource_manager.cpp  # the knots and feet of the tubes from the knot and foot ports (usecase:101613, PLAN_ASE_VIVARIUM_TREEGEN T.6)
    src/tube/godot_tube_bend.cpp     # the intermediate rings of a bent piece on the Hermite curve (usecase:101643 ring the tubes by curvature)
    src/tube/godot_tube_ring.cpp     # one ring with the corners K of its axis and the K a knot walks down to (usecase:101644 count ring corners by size)
    src/godot_plant_impostor.cpp     # from where a far body is drawn as its card, and the size of card and texture (usecase:101613, B0295 point 4)
    src/godot_plant_level.cpp        # the share of body and view card by the graded level of ase-render-data (usecase:101657 grade plants by picture height, B0897)
    src/godot_plant_templates.cpp    # the organ templates from the template ports (usecase:101342 hand organ shapes to app, 03.11)
    src/godot_cap_scale.cpp          # the scale of a fruit body to its cap radius and the cap role and node of a species (usecase:101362 scale the organ templates, B0605)
    src/ground/godot_ground_tops.cpp  # the highest sample per tile of the ground and the sight line over it (usecase:101650 show the river water, P0733)
    src/ground/godot_grnd_rst_resource_manager.cpp  # the window store of the ground skin raster per drawing level (usecase:101339 show the ground around plant, T.7b)
    src/ground/godot_grnd_clip_grid.cpp  # the fixed ring grid of every drawing level of the ground skin (usecase:101339 show the ground around plant, T.7b)
    src/ground/godot_grnd_rst_reader.cpp  # the changed tiles of the raster port of the host into the window store (usecase:101339 show the ground around plant, T.7b)
    src/ground/godot_grnd_mic_reader.cpp  # the micro parts of the finest level laid into one tile per chunk of the batch (usecase:101339 show the ground around plant, P.6 point 7)
    src/ground/godot_grnd_clip_place.cpp  # where every ring of the ground skin stands around the figure's chunk and what it leaves open (usecase:101339 show the ground around plant, T.7b)
    src/ground/godot_grnd_rst_pick.cpp  # the first place a ray meets the ground skin, from the heights of the window store (usecase:101339 show the ground around plant, T.7b)
    src/ground/godot_grnd_rst_mark.cpp  # the levelled discs and brook beds the skin shader paints, judged on the window store (usecase:101339 show the ground around plant, T.7b)
    src/ground/godot_grnd_rst_lay.cpp  # the skin under the water, the glaciers and the brook sign, laid from the window store (usecase:101339 show the ground around plant, T.7b point 4)
    src/godot_plant_ground.cpp       # the ground mesh and the marks of its shader (usecase:101339 show the ground around plant, 03.8)
    src/godot_plant_ground_build.cpp # the vertices of every terrain sample and the triangles of every ground cell (usecase:101339, P0760)
    src/godot_plant_ground_mix.cpp   # the shares of sand, grass and dirt per ground vertex on CUSTOM0 (usecase:101339, 03.11)
    src/godot_plant_water.cpp        # the water in every bed and its line for the brook's sign (usecase:100399 carry brook water, 03.11, B0285)
    src/godot_plant_water_ribbon.cpp # the ribbon of water along a course, build_water (usecase:100399 carry brook water, B0285)
    src/godot_plant_water_pit.cpp    # the water of every pit ase-hydro fills, pit_water_levels (usecase:101339 show the ground around plant, D2506)
    src/godot_plant_water_band.cpp   # the reaches of the water bands LOD 0 to 4, its tiles per chunk and the chunk plane (usecase:101363 band entities by distance, H.13)
    src/godot_plant_water_kinds_geom.cpp  # the surfaces of the lake, the sea chunk and the ice over a chunk, without a Godot type (usecase:101339)
    src/godot_water_kinds_reader.cpp      # the lake, sea and glacier ports of ase-pl-water as views with change detection (usecase:100364)
    src/godot_scene_exposure.cpp     # the exposure of the scene camera for the sky's light (usecase:101415 hand sky light to app, D1721)
    src/godot_order_budget.cpp
    src/godot_cycle_measure.cpp      # the measurement line of one cycle, also compiled into avt-headless (03.6)
    src/godot_garden_return.cpp      # the return from the background and the frame that sees it laid (usecase:100390 return to the garden, 03.6)
    src/godot_patch_focus.cpp        # the focused patch and the camera's near view onto it (usecase:100386 select a patch, 03.1)
    src/godot_new_seed.cpp           # the seed of every sowing, a new one with every Reiniciar (usecase:100388 sow a new seed, 03.1)
    src/godot_client_window.cpp      # whether the client window opened and its log line (usecase:101019 start the client window)
    src/godot_start_hold.cpp         # the step that holds the start screen, in the one order of the bar (usecase:100387 view the plant, B0357)
    src/godot_asset_binding.cpp
    src/godot_asset_showcase.cpp     # the plan of the asset showcase (PLAN_ASE_VIVARIUM_PHASE_04_PIPELINE 04.7)
    src/godot_hud_context_resolver.cpp  # the brain of the HUD: mode, layers, fan, signs, offers, level (usecase:101440 grow the interface with skills, 06.2)
    src/godot_hud_context_every.cpp     # the state of the debug view "show everything" from the rules (usecase:101440, PHASE_06_HUD_EXT_2 U.0)
    src/godot_hud_frame_rate.cpp        # HudFrameRate: the frames per second of a window and their verdict against the floor (usecase:101440 grow the interface with skills)
    src/godot_hud_debug_rsm.cpp         # the clock, the column order and the ring shares of the RSM table of the debug layer, without a Godot type (usecase:101305 show skill progress)
    src/godot_hud_activity_bars.cpp     # the order, the places, the lit sum and the hit of the activity bars, without a Godot type (usecase:101305 show skill progress, MIG_ASE_SKILL_RSM B5)
    src/godot_hud_rsm_notice.cpp        # the queue, the merge and the clock of the learning notices, without a Godot type (usecase:101440, RSM EXT.3 step 6)
    src/godot_hud_activity_goal.cpp     # the goal of the lit action, its strip share, its record height and gold, without a Godot type (usecase:101305, RSM step 7)
    src/godot_hud_activity_sess.cpp     # the curve of the last sessions of a held activity bar, without a Godot type (usecase:101305, RSM EXT.5 item 2)
    src/godot_hud_context.cpp           # the rules of the chip spine the six buttons still run on, until ContextResolver carries them (usecase:101440, 06.11)
    src/godot_figure_pose.cpp           # the pose of a figure at the camp fire from its rest record (usecase:2157 go to Sleep, FIRECAMP T.11)
    src/godot_figure_step.cpp           # the way a figure is drawn on between two fixed steps, its turn free of the frame rate (usecase:101588 move player figure over ground, B0943)
    src/stroke/godot_stroke_mesh.cpp    # the round-joined mesh of ui_stroke as plain numbers, held against its bound by a host test (usecase:101440, P0692, T0357)

    #[[
    L5 RE-EXPORT HEADERS
    godot_host_resource_manager.hpp is the collector of the views the resource manager keeps: pragma
    once, the includes of the fifteen sub-headers it was cut into, no content of its own (WRFL_ASE_TIER_WIPE,
    the header ratchet, rule 6). No translation unit of the tree includes it, and that is its purpose:
    every reader includes the sub-header of the types it uses (rule 4), the collector stands for a
    consumer that takes the views as a whole. Form after core/ase-websocket/CMakeLists.txt.
    godot_hud_ui_pen.hpp is the collector of the HUD pen in the same form (usecase:101440 grow the interface
    with skills, P0722): its name, its measures and its class, each a sub-header of its own, and every reader
    includes the sub-header of its purpose, never the collector.
    hud/types.hpp is the collector of the thirteen purpose headers the HUD constants were dedicated into
    (usecase:100387 view the plant, header ratchet): it holds no constant of its own, and every reader includes
    the narrowest purpose header, never the collector.
    port/types.hpp is the collector of the six purpose headers the port keys of ase-pl-flora were cut into
    (usecase:100387 view the plant, A1839): plant, clock, organ, record, view and ground; it holds no constant
    of its own, and every reader includes the header of its purpose, never the collector.
    ]]
    include/ase/adp/godot/godot_host_resource_manager.hpp
    include/ase/adp/godot/godot_hud_ui_pen.hpp
    include/ase/adp/godot/hud/types.hpp
    include/ase/adp/godot/port/types.hpp
    include/ase/adp/godot/godot_host_resource_manager_class.hpp  # the class and the survival body view, apart from the view types (wipe_guard ratchet)
    include/ase/adp/godot/godot_host_bundle_info.hpp    # the bundle info of a boot
    include/ase/adp/godot/godot_host_camp_view.hpp      # the camp body and refuel views (usecase:5436 kindle fire)
    include/ase/adp/godot/godot_host_clock_view.hpp     # the clock view of the host
    include/ase/adp/godot/godot_host_arc_view.hpp       # the sky arc views of the host: flora.arc.v1, flora.almanac.v1, flora.event_code.v1 (usecase:101440, EXT.6)
    include/ase/adp/godot/godot_hud_arc_pure.hpp        # the turn, the fade and the code names of the sky arc without a Godot type (usecase:101440, EXT.6)
    include/ase/adp/godot/godot_hud_spine_pure.hpp      # where the plant card's values end beside the body rail without a Godot type (usecase:101440, B0937)
    include/ase/adp/godot/godot_hud_figure_focus_pure.hpp  # whether the reach square of the seat's figure meets the frame without a Godot type (usecase:101554, B1827)
    include/ase/adp/godot/godot_hud_figure_zoom_pure.hpp  # the zoom rail's pieces around its knob and the fade of its metres without a Godot type (usecase:101440, EXT_2 17b, 17d)
    include/ase/adp/godot/godot_hud_prune_marks_pure.hpp  # the cut mark nearest to the finger where two hit circles overlap without a Godot type (usecase:100365, EXT_2 135)
    include/ase/adp/godot/godot_vivarium_hud_carry_spoil_pure.hpp  # which carried thing of the led figure takes which piece's spoil without a Godot type (usecase:101440, EXT_2 19g)
    include/ase/adp/godot/godot_hud_survival_band_pure.hpp  # which ends of a body value's band the comfort and danger records give without a Godot type (usecase:101440, EXT_2 11)
    include/ase/adp/godot/godot_vivarium_jump_eclipse_pure.hpp  # whether an eclipse jump stands, searches on or ends without a Godot type (usecase:101120, D2256)
    include/ase/adp/godot/godot_vivarium_hud_water_places_pure.hpp  # where the water marks stand along the brooks and at every vessel with water without a Godot type (usecase:101440, EXT_2 13f, 133)
    include/ase/adp/godot/godot_vivarium_hud_stab_pure.hpp  # which ground a lower or raise acts on without a Godot type (usecase:101440, B0941)
    include/ase/adp/godot/godot_vivarium_hud_weather_pure.hpp  # WeatherSeen, weather_kind, weather_line without a Godot type (usecase:101440, B1372)
    include/ase/adp/godot/godot_hud_flag_pure.hpp  # the bar of a flag as long as its widest measured line plus the inner margin without a Godot type (usecase:101440, EXT_2 R2.2)
    include/ase/adp/godot/godot_hud_ui_warm_pure.hpp  # warm_take and warm_held: the readying budget and the held clock without a Godot type (usecase:101440, P0777)
    include/ase/adp/godot/godot_hud_hand_verbs_pure.hpp  # hand_verb_angle: the angle of each verb chip above the hand without a Godot type (usecase:101440, EXT_2 U.10 P-d)
    include/ase/adp/godot/arc/types.hpp                 # the keys of the three arc ports and the names the arc's units share (usecase:101440, EXT.6)
    include/ase/adp/godot/godot_host_figure_view.hpp    # the figure view (PLAN_ASE_VIVARIUM_PHASE_07_FIGURE)
    include/ase/adp/godot/godot_host_fire_view.hpp      # the fire view of ase-survival
    include/ase/adp/godot/godot_host_organ_view.hpp     # the organ view
    include/ase/adp/godot/godot_host_patch_view.hpp     # the patch view
    include/ase/adp/godot/godot_host_rack_view.hpp      # the rack view
    include/ase/adp/godot/godot_host_seed_view.hpp      # the seed view
    include/ase/adp/godot/godot_host_self_test.hpp      # the self-test view
    include/ase/adp/godot/godot_host_sky_view.hpp       # the sky and star view
    include/ase/adp/godot/godot_host_stream_view.hpp    # the stream view
    include/ase/adp/godot/godot_host_current_view.hpp   # the river current view
    include/ase/adp/godot/godot_host_pit_view.hpp       # the pit water view
    include/ase/adp/godot/godot_host_groundwater_view.hpp  # the groundwater view
    include/ase/adp/godot/godot_host_template_view.hpp  # the template view
    include/ase/adp/godot/godot_host_terrain_view.hpp   # the terrain view
    include/ase/adp/godot/godot_host_weather_view.hpp   # the weather view of sky.weather.v1 and sky.weather.code.v1 of ase-pl-sky (usecase:100364, N0449)
    include/ase/adp/godot/godot_host_sap_view.hpp       # the sap view of flora.sap.v1: the birch's tap and bark vessel (usecase:100364, N0457)
    include/ase/adp/godot/godot_host_loose_view.hpp     # the loose view of flora.loose.v1: the soil's looseness raster cell by cell (usecase:100364, N0456)
    include/ase/adp/godot/godot_host_record.hpp
    include/ase/adp/godot/godot_organ_records.hpp
    include/ase/adp/godot/godot_salt_records.hpp       # salt_view_of: one record of hydrogeology.salt.v1 as a view, callable by the host tests (usecase:100364, H.9 I-4)
    include/ase/adp/godot/godot_groundwater_line.hpp   # the groundwater line told when its figures change, callable by the host tests (usecase:100364, F1526)
    include/ase/adp/godot/godot_terrain_samples.hpp
    include/ase/adp/godot/godot_view_layout.hpp
    include/ase/adp/godot/godot_plant_geometry.hpp
    include/ase/adp/godot/godot_plant_origin_move.hpp  # origin_moves: one folded line per placement of the stem bases (usecase:100387, F1461)
    include/ase/adp/godot/godot_plant_instances.hpp
    include/ase/adp/godot/godot_plant_tubes.hpp
    include/ase/adp/godot/tube/godot_knot_resource_manager.hpp
    include/ase/adp/godot/tube/godot_tube_bend.hpp
    include/ase/adp/godot/tube/godot_tube_ring.hpp
    include/ase/adp/godot/tube/types.hpp
    include/ase/adp/godot/leaf/types.hpp
    include/ase/adp/godot/lineage/types.hpp
    include/ase/adp/godot/godot_host_organ_view_organ.hpp     # one organ record of the host, cut by purpose from godot_host_organ_view.hpp (usecase:100364, A1839)
    include/ase/adp/godot/godot_host_organ_view_instance.hpp  # collector of the instance record of the host, dedicated (usecase:100364, A1839)
    include/ase/adp/godot/godot_host_instance_view.hpp        # one instance record of the host, the one purpose of godot_host_organ_view_instance.hpp (usecase:100364, A1839)
    include/ase/adp/godot/port/plant/types.hpp   # patch records and lay requests, cut by purpose from port/types.hpp (usecase:100387, A1839)
    include/ase/adp/godot/port/clock/types.hpp   # clock, date, day, phase and season records and the SURA line (usecase:100387, A1839)
    include/ase/adp/godot/port/organ/types.hpp   # collector of the organ classes, the words of their ports and the read cadence (usecase:100387, A1839)
    include/ase/adp/godot/port/organ/class/types.hpp  # organ classes and the classes the view draws (usecase:100387, A1839)
    include/ase/adp/godot/port/organ/word/types.hpp   # words that name the organ and instance ports (usecase:100387, A1839)
    include/ase/adp/godot/port/organ/read/types.hpp   # schedule of the organ rows and the reads after a run (usecase:100387, A1839)
    include/ase/adp/godot/port/record/types.hpp  # organ, view, tile, sway and instance record keys (usecase:100387, A1839)
    include/ase/adp/godot/port/view/types.hpp    # collector of the values the organ view lays an organ out with (usecase:100387, A1839)
    include/ase/adp/godot/port/view/instance/types.hpp  # width of one instance record (usecase:100387, A1839)
    include/ase/adp/godot/port/view/default/types.hpp   # tile and sway of an organ without its record (usecase:100387, A1839)
    include/ase/adp/godot/port/view/bark/types.hpp      # key of the bark share on a segment record (usecase:100387, A1839)
    include/ase/adp/godot/port/ground/types.hpp  # ground, brook, stream, terrain and ground cell records (usecase:100387, A1839)
    include/ase/adp/godot/port/real/types.hpp
    include/ase/adp/godot/port/cell/types.hpp   # the cell kind key of the ground cell port, a header of its own because port/types.hpp takes no new line (usecase:100364, A1839)
    include/ase/adp/godot/scene/types.hpp
    include/ase/adp/godot/asset/types.hpp
    include/ase/adp/godot/patch/types.hpp
    include/ase/adp/godot/loose/types.hpp
    include/ase/adp/godot/noise/types.hpp     # the words of the self-test's noise action, the bits of T.1 on the device (usecase:100364, T0512)
    include/ase/adp/godot/host/types.hpp
    include/ase/adp/godot/pen/types.hpp       # the HUD pen's measures in screen pixels, cut from godot_hud_ui_pen.hpp (usecase:101440, P0722)
    include/ase/adp/godot/godot_hud_ui_pen_decl.hpp   # the name UiPen for a header that passes the pen on by reference (usecase:101440, P0722)
    include/ase/adp/godot/godot_hud_ui_shade_rule.hpp # whether the bars and rings draw through their shader or flat, without a Godot type (usecase:101440, D2782)
    include/ase/adp/godot/godot_hud_ui_pen_class.hpp  # the class UiPen for a unit that draws with the pen (usecase:101440, P0722)
    include/ase/adp/godot/godot_hud_ui_pen_disc_pure.hpp # the triangles of an antialiased disc and ring, callable by the host test (usecase:101440)
    include/ase/adp/godot/godot_hud_ui_pen_discs.hpp  # UiPenDiscs: one kept mesh per disc and ring size the pen draws (usecase:101440)
    include/ase/adp/godot/godot_hud_ui_pen_rims.hpp   # UiPenRims: the kept drawn-in pieces of every opaque outline the pen fills (usecase:101440, B1754)
    include/ase/adp/godot/glyph/types.hpp     # a HUD glyph's oversampling and design size at the text server, cut from godot_hud_ui_icon.hpp (usecase:101440, P0722)
    include/ase/adp/godot/godot_hud_ui_raster.hpp     # hud_raster: the whole screen pixel size a HUD glyph is rastered at (usecase:101440, P0722)
    include/ase/adp/godot/godot_hud_ui_icon_class.hpp # the class UiIcon for a block that holds or draws an icon (usecase:101440, P0722)
    include/ase/adp/godot/godot_hud_ui_text_place.hpp # UiTextPlace: where and how a block lays its line this frame (usecase:101440, P0722)
    include/ase/adp/godot/godot_hud_ui_text_class.hpp # collector of the line class's sub-headers: line, glyph records, icons (usecase:101440, P0722, P0777)
    include/ase/adp/godot/godot_hud_ui_text_line.hpp  # the class UiTextBlock for a block that holds and draws a line (usecase:101440, P0777)
    include/ase/adp/godot/godot_hud_ui_text_glyph.hpp # UiTextGlyph and UiTextWarm: a shaped glyph and a readying pass of a line (usecase:101440, P0777)
    include/ase/adp/godot/godot_hud_ui_text_icon.hpp  # UiTextIcon: one icon of a line at the centre of its advance (usecase:101440, P0777)
    include/ase/adp/godot/godot_hud_ui_ink.hpp        # hud_text_ink: the union of a shaped line's glyph bitmaps, the debug view's marks (usecase:101440, D2725)
    include/ase/adp/godot/stroke/types.hpp    # the corner and index counts that bound the stroke mesh's arrays (usecase:101440, P0692)
    include/ase/adp/godot/stroke/godot_stroke_mesh.hpp  # stroke_run, stroke_bound, stroke_lay: the stroke mesh without a Godot type (usecase:101440, T0357)
    include/ase/adp/godot/godot_vivarium_hud_place_line.hpp  # place_line, drawn_line, place_part: the one format of the place and drawn lines, cut from godot_vivarium_hud_place.cpp (usecase:101440, 06.11)
    include/ase/adp/godot/godot_vivarium_hud_place_set.hpp   # place_change_notes: a place set as the lines that came and went (usecase:101440, B1448)
    include/ase/adp/godot/godot_hud_sign_brook_tell.hpp      # brook_tell, BrookTold: the brook line told by its cause key (usecase:101440, Phase 13 LOG)
    include/ase/adp/godot/godot_vivarium_camp_hull.hpp       # camp_hull_frame: the hull corners of one camp frame (usecase:5436, B1467)
    include/ase/adp/godot/godot_vivarium_hud_sample.hpp  # VivariumHudSample: the last HUD sample the view holds as hud_shown_, cut from godot_vivarium_node.hpp (R0217)
    include/ase/adp/godot/godot_plant_impostor.hpp
    include/ase/adp/godot/godot_plant_water_band.hpp  # water_band_reach, water_band_tiles, water_band_plane without a Godot type (usecase:101363 band entities by distance, H.13)
    include/ase/adp/godot/godot_host_lake_view.hpp           # the lake and pond bodies of water.lake.v1
    include/ase/adp/godot/godot_host_sea_view.hpp            # the salt chunks of water.sea.v1
    include/ase/adp/godot/godot_host_glacier_view.hpp        # the chunks with ice of water.glacier.v1
    include/ase/adp/godot/godot_water_kinds_reader.hpp       # the reader of the three ports and its record functions
    include/ase/adp/godot/godot_plant_water_kinds_geom.hpp   # the surfaces of the three kinds without a Godot type
    include/ase/adp/godot/godot_plant_water_kinds.hpp        # the three nodes of lake, sea and glacier water and their fill
    include/ase/adp/godot/godot_plant_templates.hpp
    include/ase/adp/godot/godot_plant_template_mesh.hpp  # template_mesh_of: an organ template with its tangents on ARRAY_TANGENT (PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN T.6)
    include/ase/adp/godot/template/types.hpp  # the record keys and template codes of the organ template ports, corner, triangle and tangent (usecase:101342, usecase:101011, T.6)
    include/ase/adp/godot/forecast/types.hpp  # the forecast key of an unreachable growing stage (usecase:100387 view the plant, D2676)
    include/ase/adp/godot/cap/types.hpp       # the cap port key, the cap role and the cap node of a fruit body (usecase:101362 scale the organ templates, B0605)
    include/ase/adp/godot/cap/godot_plant_cap.hpp  # the cap template bound, scaled to the cap radius and drawn at the stem base (usecase:101362 scale the organ templates, B0605)
    include/ase/adp/godot/cap/godot_cap_scale.hpp  # cap_scale, cap_role_of, cap_species_of, cap_node_of without a Godot type (usecase:101362 scale the organ templates, B0605)
    include/ase/adp/godot/shape/types.hpp     # the material band keys of the shape request on the elevation port (usecase:100364 host the engine embedded, B1052)
    include/ase/adp/godot/ground/types.hpp    # the tile edge and the no-place mark of the sight line over the ground (usecase:101650 show the river water, P0733)
    include/ase/adp/godot/ground/godot_ground_tops.hpp  # GroundTops and GroundSightLine without a Godot type (usecase:101650 show the river water, P0733)
    include/ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp  # GodotGrndRstResourceManager, the raster tiles per drawing level without a Godot type (usecase:101339 show the ground around plant, T.7b)
    include/ase/adp/godot/ground/godot_grnd_clip_grid.hpp  # GodotGrndClipGrid, the node numbers and triangles of one level without a Godot type (usecase:101339 show the ground around plant, T.7b)
    include/ase/adp/godot/ground/godot_grnd_rst_reader.hpp  # GodotGrndRstReader, the revision of the raster port and its read buffers (usecase:101339 show the ground around plant, T.7b)
    include/ase/adp/godot/ground/godot_grnd_mic_reader.hpp  # GodotGrndMicReader, the micro parts of the finest level per chunk (usecase:101339 show the ground around plant, P.6 point 7)
    include/ase/adp/godot/ground_micro/types.hpp  # the parts per chunk edge and the level of the micro parts (usecase:101339 show the ground around plant, P.6 point 7)
    include/ase/adp/godot/ground/godot_grnd_clip_place.hpp  # GodotGrndClipPlace, the place of every ring around the figure's chunk without a Godot type (usecase:101339 show the ground around plant, T.7b)
    include/ase/adp/godot/ground/godot_grnd_rst_pick.hpp  # pick_raster, the ray and its hit on the ground skin without a Godot type (usecase:101339 show the ground around plant, T.7b)
    include/ase/adp/godot/ground/godot_grnd_rst_mark.hpp  # mark_raster and GodotGrndRstMarks, the marks of the ground state without a Godot type (usecase:101339 show the ground around plant, T.7b)
    include/ase/adp/godot/ground/godot_grnd_rst_lay.hpp  # lay_raster_ground and water_ground_boxes, the skin under the water without a Godot type (usecase:101339 show the ground around plant, T.7b point 4)
    include/ase/adp/godot/ground_lay/types.hpp  # the normal unit and strides of the skin under the water (usecase:101339 show the ground around plant, T.7b point 4)
    include/ase/adp/godot/ground/godot_grnd_clip_view.hpp  # GodotGrndClipState and draw_ground_clip, the ring meshes and height textures of the ground skin (usecase:101339 show the ground around plant, T.7b)
    include/ase/adp/godot/ground/godot_grnd_flat_view.hpp  # GodotGrndFlatState and draw_ground_flat, the class texture of the levelling raster (usecase:101339 show the ground around plant, T.25)
    include/ase/adp/godot/ground_raster/types.hpp  # the window marks and bounds of the ground skin raster store (usecase:101339 show the ground around plant, T.7b)
    include/ase/adp/godot/lod/types.hpp       # the level port keys, the code step and the drawn parts of a plant (usecase:101657 grade plants by picture height, B0897)
    include/ase/adp/godot/lod/godot_host_lod_view.hpp  # VivariumLodView and level_share without a Godot type (usecase:101657 grade plants by picture height, B0897)
    include/ase/adp/godot/lod/godot_plant_level_scene.hpp  # show_plant_levels and show_plant_share, body or card by the level (usecase:101657 grade plants by picture height, B0897)
    include/ase/adp/godot/lod/godot_plant_atlas.hpp  # drawn_parts, atlas_of and wait_for_view_tile, shared by the impostor and the atlas file (usecase:100969 instance the plant organs, T.10)
    include/ase/adp/godot/godot_plant_ground.hpp
    include/ase/adp/godot/godot_plant_water.hpp
    include/ase/adp/godot/godot_scene_exposure.hpp
    include/ase/adp/godot/godot_order_budget.hpp
    include/ase/adp/godot/godot_cycle_measure.hpp
    include/ase/adp/godot/godot_garden_return.hpp
    include/ase/adp/godot/godot_patch_focus.hpp
    include/ase/adp/godot/godot_new_seed.hpp
    include/ase/adp/godot/godot_client_window.hpp
    include/ase/adp/godot/godot_start_hold.hpp
    include/ase/adp/godot/godot_hud_context_resolver.hpp
    include/ase/adp/godot/godot_hud_context_every.hpp  # context_every without a Godot type, callable by the host tests (usecase:101440, PHASE_06_HUD_EXT_2 U.0)
    include/ase/adp/godot/godot_hud_frame_rate.hpp    # HudFrameRate without a Godot type, callable by the host tests (usecase:101440 grow the interface with skills)
    include/ase/adp/godot/godot_hud_ui_frame_rate.hpp # UiFrameRate: the small number of the frames per second beside the battery (usecase:101440 grow the interface with skills)
    include/ase/adp/godot/godot_hud_context.hpp
    include/ase/adp/godot/godot_hud_debug_rsm.hpp     # the entries, the clock, the column order and the ring shares of the RSM table without a Godot type (usecase:101305 show skill progress)
    include/ase/adp/godot/godot_hud_activity_bars.hpp # the slices, the layout and the places of the activity bars without a Godot type (usecase:101305 show skill progress, MIG_ASE_SKILL_RSM B5)
    include/ase/adp/godot/godot_hud_rsm_notice.hpp    # RsmNoticeQueue: the queue of learning notices without a Godot type (usecase:101440, RSM EXT.3 step 6)
    include/ase/adp/godot/godot_hud_activity_goal.hpp # ActivityGoal: the milestone strip and the record line without a Godot type (usecase:101305, RSM step 7)
    include/ase/adp/godot/godot_hud_activity_sess.hpp # ActivitySess: the curve of the last sessions of a held bar without a Godot type (usecase:101305, RSM EXT.5 item 2)
    include/ase/adp/godot/rsm/types.hpp               # the views of the debug status area and the numbers of the RSM table (usecase:101305)
    include/ase/adp/godot/godot_figure_pose.hpp
    include/ase/adp/godot/godot_figure_step.hpp   # FigureStepWay, figure_step_take, figure_turn_closed without a Godot type (usecase:101588 move player figure over ground)
    include/ase/adp/godot/godot_figure_ride.hpp   # figure_step_ride, figure_way_ride: the follow camera rides the drawn offset (usecase:101588 move player figure over ground)
    include/ase/adp/godot/godot_stick_wish.hpp    # stick_wish: the thumb's deflection as forward, strafe and sprint without a Godot type (usecase:101554 receive player input)
    include/ase/adp/godot/godot_asset_binding.hpp
    include/ase/adp/godot/godot_asset_showcase.hpp
    include/ase/adp/godot/types.hpp
)
add_library(ase::adp::godot-host ALIAS ase-adp-godot-host)
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/adp_godot_host_start.cmake)  # the start configuration headers (header ratchet)

target_include_directories(ase-adp-godot-host
    PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:include>
)
target_compile_features(ase-adp-godot-host PUBLIC cxx_std_20)
target_link_libraries(ase-adp-godot-host
    PUBLIC
        ase::kernel-embedded   # host facade and port contract
    PRIVATE
        ase::fileio            # /proc/self/smaps_rollup for the PSS of acceptance A10 (header-only, L0)
        ase::math              # floor of the whole-number test of a record's place and codes (header-only, L0)
        ase::utils             # str_copy / str_equal for the port keys, number text (header-only, L0)
        tomlplusplus::tomlplusplus  # the self-test table config/vivarium_selftest.toml (header-only)
)
# NEVER ase::log here: the log runtime exists ONCE, linked whole into libase_kernel_embedded.so.
# A second copy in this library would own a logger slot nobody installs - the adapter's own lines
# go through KernelEmbeddedHost::note instead. On Android the sink writes to logcat itself
# (PLAN_ASE_VIVARIUM_PHASE_02_ANDROID 02.1): the platform's log library, bound here and nowhere
# else - it is a system library of every Android, never shipped in the APK.
if(ANDROID)
    find_library(ASE_ADP_GODOT_ANDROID_LOG log REQUIRED)
    target_link_libraries(ase-adp-godot-host PRIVATE ${ASE_ADP_GODOT_ANDROID_LOG})
endif()

# ── GDExtension library loaded by Godot ─────────────────────────────────────
add_library(ase-adp-godot SHARED
    src/godot_registration.cpp   # GDExtension entry vivarium_library_init + class binding
    src/godot_vivarium_node.cpp  # VivariumView: lifecycle, host boot, frame
    src/godot_vivarium_exit.cpp  # VivariumView::exit_tree: everything held on the engine let go while its servers stand (usecase:100387 view the plant, F1582, B1754)
    src/godot_vivarium_log.cpp          # VivariumView: the one log stream, patch baseline, stage and condition events
    src/godot_vivarium_config.cpp       # VivariumView: start configuration, stage, modes, view section
    src/godot_vivarium_host_config.cpp  # VivariumView: record ports, pour
    src/godot_vivarium_request_config.cpp  # read_request_config: request ports and every submit operation
    src/godot_vivarium_host_land.cpp  # VivariumView: patches, ground, brooks
    src/godot_vivarium_layout.cpp       # VivariumView: logical surface, bands, places, buttons, texts
    src/godot_vivarium_assets.cpp       # VivariumView: asset list of the play stage and its manifest (03.2)
    src/godot_vivarium_input.cpp        # VivariumView: taps and the selection of a patch
    src/godot_vivarium_water.cpp        # VivariumView: Regar, the pour to the patch port
    src/godot_vivarium_camp.cpp         # VivariumView: the camp fire laid through ase-pl-ingle, its bodies drawn, wood laid (usecase:5436 kindle fire, T.3)
    src/godot_vivarium_camp_flame.cpp   # follow_camp_flames: tongue, light, smoke, sparks and ash bed of every fire cell (Endabnahme im Bild B2-B6)
    src/godot_vivarium_camp_config.cpp  # read_camp_config: the ports of ase-pl-ingle, the camp place and its parts (T.0, T.3)
    src/godot_vivarium_level.cpp        # VivariumView: Nivelar, the level request to the level port (03.8)
    src/godot_vivarium_prune.cpp        # VivariumView: cutting mode, the internode under the finger, the cut
    src/godot_vivarium_bed.cpp          # VivariumView: bed mode, the ground under the finger, the bed the player lays (03.8)
    src/godot_vivarium_flatten.cpp      # VivariumView: flatten mode, the disc the player levels where he taps (03.8)
    src/godot_vivarium_debug.cpp        # VivariumView: debug buttons, the time lapse of this host's clock (usecase:101120 clock the growth cycle)
    src/godot_vivarium_clock.cpp        # VivariumView: the opening of every boot and the debug seek to an hour of the game day (usecase:101120)
    src/godot_vivarium_jump.cpp         # VivariumView: the debug jump to a stage, an hour or a SURA date (usecase:101120 clock the growth cycle)
    src/godot_vivarium_weather_hold.cpp # VivariumView: the weather hold of the debug mode and the note of its answer, B2155 (usecase:5606 observe the sky)
    src/godot_vivarium_date.cpp         # VivariumView: the free date entry of the debug mode, any SURA date ahead or back (usecase:101120)
    src/godot_vivarium_date_type.cpp    # VivariumView: the typed date entry, a field picked and its value typed key by key (usecase:101120)
    src/godot_vivarium_moonrise.cpp     # VivariumView: the debug jump to the next rise of a moon into the fixed view (usecase:100390)
    src/godot_vivarium_rewind.cpp       # VivariumView: the free date entry's jump behind the clock, a rewound host and the seek ahead (usecase:101120)
    src/godot_vivarium_draw.cpp        # VivariumView: placement on the visible surface and the canvas
    src/godot_vivarium_start.cpp       # VivariumView: the start screen, its progress bar and the versions from build.identity (B0357, usecase:100387)
    src/godot_vivarium_scene.cpp        # VivariumView: what a frame fills of the 3D scene (03.1)
    src/godot_vivarium_scene_counts.cpp # VivariumView: the scene's count line for the window acceptance (D1647)
    src/godot_vivarium_scene_water.cpp  # VivariumView::fill_scene_water: the waters of the scene, each on a move of its port (usecase:100399 carry brook water)
    src/godot_vivarium_figure.cpp       # VivariumView::follow_figure: the figure's body in the scene, the player camera, its two rims and the keys that lead it (usecase:101554 receive player input, 07.4 to 07.9, 07-G)
    src/godot_vivarium_figure_config.cpp # VivariumView::load_figure_config: the ports, operations and spawn place of the figure of the seat (usecase:101554 receive player input, 07.8)
    src/godot_vivarium_figure_controls.cpp # VivariumView: the phone's stick, orbit drag and the figure's focus with cam.mode and soul.mode (usecase:101554 receive player input, 07.9, 07.11)
    src/godot_vivarium_figure_steer.cpp  # VivariumView::steer_figure_input: W A S D, Shift, Space and the phone's stick to ase-pl-avatar before the host step (usecase:101554 receive player input, 07.4, 07.9, T0304)
    src/godot_vivarium_figure_input.cpp  # VivariumView::figure_input: the phone's fingers on stick, orbit half, arc, rail, pinch and taps through the ports of ase-pl-avatar (usecase:101554 receive player input, 07.6, 07.7, 07.9, 07.11)
    src/godot_vivarium_measure.cpp      # VivariumView: self-test and measurement modes (02.3)
    src/godot_vivarium_window.cpp       # VivariumView: the client window it opened in (usecase:101019 start the client window)
    src/godot_vivarium_hud.cpp          # VivariumView: the HUD's frame from the ports (usecase:101440, 06.5)
    src/godot_vivarium_hud_draw.cpp     # VivariumView: the HUD's drawing, the debug layer's frame and the error panel (usecase:101440, 06.5)
    src/godot_vivarium_hud_config.cpp   # VivariumView: the HUD's configuration at load and the still mode of the platform (usecase:101440, 06.5, T09)
    src/godot_vivarium_hud_world.cpp    # VivariumView: the frames of the blocks placed in the world, the cut under the trunk among them (usecase:101440, 06.5)
    src/godot_vivarium_hud_skill.cpp    # VivariumView: the time slices and goals of the seat's figure for the activity bars (usecase:101305, RSM step 7)
    src/godot_vivarium_hud_bridge.cpp   # VivariumView: the mockup's values the bridge writes while a port is silent (usecase:101440, 06.5)
    src/godot_vivarium_hud_bridge_clock.cpp  # VivariumView: the clock record and its pace while their ports are silent, N0460 N0459 (usecase:101440, 06.5)
    src/godot_vivarium_hud_bridge_weather.cpp  # VivariumView: the weather and the forecast while sky.weather.v1 of ase-pl-sky is silent, N0449 (usecase:101440, 06.5)
    src/godot_vivarium_hud_bridge_survival.cpp  # VivariumView: body, rest and food of survival.body.v1, .rest.v1, .food.v1 and every mockup value, N0530 N0555 (usecase:101440, U01-U08)
    src/godot_vivarium_hud_bridge_camp.cpp  # VivariumView: camp fire on its fuel body, air and water marks at the brook, B0657 B0662 N0532 N0639 (usecase:101440, U04 U06 U08, EXT_2 U.7)
    src/godot_vivarium_hud_signs.cpp    # VivariumView: the signs the mockup's signs() reports while no port reports a sign case (usecase:100370, 06.10)
    src/godot_vivarium_hud_hand.cpp     # VivariumHandBridge: the hand's readings by the mockup's rules while their ports are silent (usecase:100367, 06.4)
    src/godot_vivarium_hud_loose.cpp    # VivariumLooseBridge: the mockup's loosened soil point by point while flora.patch.v1 is silent, N0456 (usecase:5939, 06.4 N08)
    src/godot_vivarium_hud_sign_rules.cpp  # VivariumSignRules: the thresholds and values of the mockup's signs() while no port reports a sign (usecase:100370, 06.10)
    src/godot_vivarium_hud_trail.cpp    # VivariumTrailBridge: the mockup's S.log while flora.trail.v1 files no event (usecase:100390, 06.4)
    src/godot_vivarium_hud_carry.cpp    # VivariumCarryBridge: the mockup's carry rules and acts while flora.stow.v1 judges no move (usecase:101440, 06.7-06.9)
    src/godot_vivarium_hud_carry_frame.cpp  # VivariumCarryBridge: the mockup's inventory read from SHA into the HUD's frame (usecase:101440, 06.7-06.9)
    src/godot_vivarium_hud_carry_plant.cpp  # VivariumCarryBridge: dig the planting hole, lay the seed in, cover it, sowTap (usecase:100388 sow a new seed, B0292)
    src/godot_vivarium_hud_carry_spoil.cpp  # VivariumCarryBridge: the spoil ase-entropy lays on each carried piece of food (usecase:101440, EXT_2 19g)
    src/godot_vivarium_hud_verb.cpp         # VivariumView::send_hud_verb: a terrain verb through its port, the planting hole of the spade (usecase:100388, B0292)
    src/godot_vivarium_hud_input.cpp   # VivariumView: the touches through the HUD, its clock and its requests over the ports (usecase:101440, 06.5)
    src/godot_vivarium_hud_flag.cpp    # VivariumView: the one open flag, opened by its pictogram, closed beside, by a swipe or untouched (usecase:101440, EXT_2 Anhang A R1)
    src/godot_vivarium_hud_place.cpp    # VivariumView: the places a tap reaches the HUD through, logged on change (usecase:101440, 06.5/06.11)
    src/godot_vivarium_hud_place_brook.cpp  # brook_place: the pixel of the brook's bed a tap lands in, for the place lines (usecase:101440, 06.11)
    src/godot_vivarium_hud_place_sky.cpp    # sky_place_lines: the place lines of the SURA date, its fan, the ring ends and the calendar sheet (usecase:101440, EXT_2 T05, T06, Z123)
    src/godot_vivarium_hud_place_card.cpp   # card_place_lines: the place lines of the pearl chains, Conforto, the skill rings, the plant card and CORPO's rows (usecase:101440, EXT_2 T03, T08, T09, T13)
    src/godot_vivarium_hud_place_figure.cpp # figure_place_lines: the figure's controls, the rest pictogram and the world marks, cut at the drawn surface (usecase:101440, 07-G, T10, F1720)
    src/godot_vivarium_hud_place_line.cpp   # place_line, drawn_line, place_part: the format of the place and drawn lines (usecase:101440, 06.11)
    src/godot_vivarium_return.cpp       # VivariumView: background, foreground and the return to the garden, the HUD opens on the trail (usecase:100390, 03.6/06.4 A08)
    src/godot_vivarium_frame_rate.cpp   # VivariumView: the frames per second of every frame and the line of an edge (usecase:101440 grow the interface with skills)
    src/godot_config_read.cpp           # readers of one key of the start configuration
    src/godot_view_support.cpp          # text conversion, font and editor check of the view
    src/godot_vivarium_hud_bridge_arc.cpp  # VivariumArcBridge and VivariumView::bridge_arc: the arc's frame, the mockup's while a port is silent, bridge gap N0448 (usecase:101440, EXT.6)
    src/godot_vivarium_host_config_arc.cpp # read_arc_ports: the names of the three arc ports of the start configuration (usecase:101440, EXT.6)
    src/godot_asset_loader.cpp   # the one loader of bound asset files: GLTFDocument, template mesh, material (03.2)
    src/godot_asset_showcase_scene.cpp  # the asset showcase in Godot: sphere, plane, model (04.7)
    src/godot_plant_scene.cpp    # the 3D scene of the care view: camera, sun, sky, ground, bark, instances (03.1)
    src/godot_plant_scene_patch.cpp # the bodies on the patch beside the plants: seeds and caps (usecase:101362)
    src/godot_plant_scene_mesh.cpp # the meshes of that scene: one surface, the instance buffers, the bark tube of a body (usecase:101613, B0295)
    src/godot_plant_scene_impostor.cpp # the card, billboard and canopy dome of a far plant and the share each shows (usecase:100969, B0295 point 4)
    src/godot_plant_scene_atlas.cpp # the shared view and billboard pages, the slot of each plant and the tiles drawn per frame (usecase:100969, T.10)
    src/godot_plant_environment.cpp  # sky colour as a Sky shader, ambient light, fog and exposure of that scene (B0184)
    src/godot_plant_sky.cpp      # the moon light and the discs of sun and moon in that scene (usecase:101384 place sun and moon spatially, 03.11)
    src/godot_plant_sky_disc.cpp # the middle of the sky dome and the discs of the sky on it (usecase:101384, B0262)
    src/godot_plant_stars.cpp    # the starfield of that scene, turned with the sky (usecase:5606 observe the sky, 03.11)
    src/godot_plant_clouds.cpp   # the cloud banks of an overcast sky in that scene, behind hills and tree (usecase:5606, 06.4 N04)
    src/godot_plant_sun_halo.cpp # the halo the mockup draws around the sun in that scene (usecase:5606, 06.4 N03)
    src/godot_plant_horizon_ridge.cpp # the two ridges of hills the mockup draws on the horizon of that scene (usecase:5606, 06.4 N05)
    src/godot_plant_ground_season.cpp # the ground of that scene in the colour of its season, snow, depth and horizon (usecase:100387, 06.4 N06)
    src/godot_plant_leaf_season.cpp # the leaf of that scene in the colour of its season and drought (usecase:100387, B0278)
    src/godot_plant_ground_mesh.cpp # where Godot keeps the ground's vertices, and the spans a dig hands it (usecase:101339, P0690)
    src/ground/godot_grnd_clip_view.cpp # the ring meshes of the ground skin and the height textures of every level (usecase:101339 show the ground around plant, T.7b)
    src/ground/godot_vivarium_ground_skin.cpp # VivariumView: the ground skin drawn around the led figure's chunk, frame by frame (usecase:101339, T.7b)
    src/ground/godot_grnd_flat_view.cpp # the class texture of the levelling raster and its next pass over the finest level of the skin (usecase:101339, T.25)
    src/godot_plant_brook_reflection.cpp # the sky the water of that scene reflects and the strokes of its current (usecase:101339, 06.4 N07)
    src/godot_plant_haze.cpp     # the shimmer of hot air over that scene (usecase:101515 veil sight with weather, 03.11)
    src/godot_plant_brook.cpp    # the water of the brooks in that scene (usecase:100399 carry brook water, 03.11)
    src/godot_plant_water_kinds.cpp  # the nodes of the lake, sea and glacier water in that scene (usecase:101339)
    src/godot_plant_look.cpp    # the materials and organ template files of that scene, bound once (03.2)
    src/godot_figure_scene.cpp  # the figures of the body port in that scene and the player camera at its eye (usecase:101611 animate character motion, 07.9)
    src/godot_figure_query.cpp  # height, rig, place and face read back from a figure's node for the view (usecase:101611 animate character motion, 07.3)
    src/godot_figure_way.cpp    # the way of a figure kept on its node, the place a frame draws it at (usecase:101588 move player figure over ground, B0943)
    src/godot_figure_stand.cpp  # the stand phase of the led figure's drawn node and its flank line with the port place (usecase:101588 move player figure over ground, T0648)
    src/godot_figure_level.cpp  # the detail levels of the figure file and its soles in the node's origin (usecase:101588 move player figure over ground, PHASE_11_TERR P.2)
    src/godot_figure_load.cpp   # the figure file parsed and packed by a task of the WorkerThreadPool (usecase:101611 animate character motion, 07.9)
    src/godot_camp_load.cpp     # the camp exports parsed by a task of the WorkerThreadPool into makes, hulls and meshes (usecase:5436 kindle fire, T.1)
    src/godot_figure_rig.cpp    # the clip mix of the figure file and the eye height of its skeleton (usecase:101611 animate character motion, 07.6)
    src/godot_figure_hand.cpp   # the tool a figure carries below its hand socket, from the gear port (usecase:101625 carry a tool in hand, 07.10)
    src/godot_figure_glass.cpp  # the red glass pane where a walking body bumps the chunk edge, from the boundary port (usecase:101612 keep figure in loaded area, 07.13)
    src/godot_plant_shader.cpp  # every shader of that scene, loaded from its file under shaders/ (usecase:100387 view the plant)
)
add_library(ase::adp::godot ALIAS ase-adp-godot)

# The headers of the GDExtension library stand in their own group; include() runs in the scope of
# this file, so the group attaches them to ase-adp-godot with paths relative to this directory.
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/adp_godot_headers.cmake)
# The units of the HUD stand in their own group in the same form; no unit changes its command line.
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/adp_godot_hud_units.cmake)

set_target_properties(ase-adp-godot PROPERTIES OUTPUT_NAME ase_adp_godot)
target_compile_features(ase-adp-godot PRIVATE cxx_std_20)
target_link_libraries(ase-adp-godot
    PRIVATE
        ase::adp::godot-host
        ase::math              # sqrt / floor of the drawing (header-only, L0)
        ase::utils             # boot_nanos: the real time of a frame, a suspend of the device included (header-only, L0)
        godot::cpp
)

# ── Installation: the headers of both libraries, for a client that embeds the adapter ─────
include(GNUInstallDirs)

install(DIRECTORY include/
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
)

if(ASE_BUILD_TESTS)
    add_subdirectory(tests)
endif()
