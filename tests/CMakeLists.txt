cmake_minimum_required(VERSION 3.20)

#[[
ASE-ADP-GODOT TESTS (PLAN_ASE_VIVARIUM_PHASE_01_INTEG 01.2/01.3)

ONE TARGET, ONE SOURCE: the doctest entry point stands as a compile definition on the TARGET
(MACRO_DEFINITION_FORBIDDEN in the file head), so two units in one target would give two main.
The same form as plugins/ase-pl-vegetation/tests.

  ase-adp-godot-host-test     GodotHostResourceManager against the REAL bundle of the client, with its
                              one game host: boot with four patches, start values, the log, pouring,
                              the organ and instance ports, the cycle line, the self-test beside the game
                              host and the idempotent teardown. No Godot in the process - that is what the
                              host part carries no Godot type for.
  ase-adp-godot-clock-test    The clock of a game host of its own (PLAN_ASE_VIVARIUM_PHASE_01_INTEG L5):
                              a long frame as one tick and one filed real position, the time lapse as a
                              pace of ase-time's clock, refused dt.
  ase-adp-godot-refusal-test  The same manager without a game host: the bundle index, a missing bundle,
                              every incomplete configuration and every port the set does not offer, the
                              words of the start configuration, a missing unit (L8), and the self-test
                              (PLAN_ASE_VIVARIUM_PHASE_02_ANDROID 02.3) with the client's table and its
                              positive control.
  ase-adp-godot-scene-test    The scene ports of a game host of its own (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS
                              03.11): the organ templates of ase-render-data, the sky, the ground and
                              the stem bases.
  ase-adp-godot-tree-test     A birch the clock jumped to MADURA, its stem on the bark port (B0295 point 4,
                              usecase:101613 lay bark tubes): the rings meet along each internode,
                              one wave on the whole axis, a share that never falls up the stem.
  ase-adp-godot-figure-test   The figure ports of ase-pl-avatar on a game host of its own
                              (PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.8, 07.10, usecase:101625 carry a tool
                              in hand): the figure of the seat at its spawn place, hold and drop filed as
                              put-on and put-down requests, every gear piece at the right hand of a figure.
  ase-adp-godot-vessel-test   The vessel the figure bears on a game host of its own (07.14, usecase:100367
                              water a patch, usecase:100399 carry brook water): the litres of ase-equipment on
                              the gear port, the fill and drain requests, a fill never lowers the litres.
  ase-adp-godot-prune-test    The cut of the led figure on a game host of its own (usecase:100411 learn skills
                              by experience): the shoot grows to MADURA and its days, a tap on a branch fells
                              it, a tap on the stem leaves it. Apart from the figure test: ctest bounds each
                              executable at TEST_TIMEOUT_S, every figure case on one host ran past it (B1074).
  ase-adp-godot-camera-test   The camera ports of ase-pl-avatar on a game host of its own
                              (PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.5, 07.6, 07-A, 07-G, usecase:101588 move
                              player figure over ground): cam.mode there and back to the fixed view, the drag
                              and the zoom of the player camera, the rim of the area on the camera record.
  ase-adp-godot-cap-test      The cap port of ase-pl-flora on a game host of its own (usecase:101362 scale
                              the organ templates, B0605): the death cap on place 1 carries the radius of
                              its catalog row, a species without the key carries no record.
  ase-adp-godot-patchqueue-test The scene port of ase-pl-flora on a game host of its own (usecase:100364 host the
                              engine embedded, B1298): more start patches than the port queues boot, and every
                              one is laid as the port drains, none refused, none dropped.
  ase-adp-godot-portheld-test The host thread on a game host of its own (usecase:100364 host the engine
                              embedded, B1340): more hull corners than ingle.hull.v1 queues are filed before
                              a frame, and no delivery meets the full port, so no full-queue warning and no
                              refusal line stand in the log.
  ase-adp-godot-stick-test    The host thread on a game host of its own (usecase:100364 host the engine
                              embedded, B1860): bursts of steers filed between two frames reach
                              avatar.stick.v1 as one steer per figure and tick, the newest, so the stick port
                              never meets its full queue.
  ase-adp-godot-layout-test   place_view, band_offset and in_one_band on the surfaces of the Android
                              market (PLAN_ASE_VIVARIUM_PHASE_02_ANDROID 02.3): logical size, a 9:20
                              handset, camera and gesture bar insets, a 3:4 tablet, a safe area too
                              small, a surface without room, the band edges. Pure computation, needs
                              neither bundle nor Godot.
  ase-adp-godot-plant-test    The stem base and the order budget by frame time (03.1, 03.6). Pure computation.
  ase-adp-godot-instances-test rows_by_body: the instance records to body and order split (03.11). Pure.
  ase-adp-godot-bark-test     The bark share and tiling as custom data of each instance (03.11). Pure.
  ase-adp-godot-tubes-test    tubes_by_body: the bark port laid out into one mesh per body, the knot rings
                              shared, the ring radius and axis order beside every vertex (B0295). Pure.
  ase-adp-godot-stroke-test   stroke_run, stroke_bound, stroke_lay: the mesh of ui_stroke never lays more corners
                              or indices than the bound its arrays are sized to, open, closed, one point, a
                              hairpin, a thick zigzag (P0692, T0357). Pure computation.
  ase-adp-godot-impostor-test impostor_of: from where the card of a far body takes over, by the one-pixel
                              rule of the bark shader, and the size of card and texture (B0295). Pure.
  ase-adp-godot-templates-test build_template from the template ports (03.11). Pure computation.
  ase-adp-godot-capscale-test cap_scale and the cap role and node of a species (usecase:101362 scale the
                              organ templates, B0605). Pure computation.
  ase-adp-godot-groundtops-test GroundTops against the march of every step over a carved bed: the same first
                              place and ground on every line, fewer heights asked (usecase:101650 show the river
                              water, P0733). Pure computation.
  ase-adp-godot-grndbatch-test append_grnd_rst_batch and store_batch: tiles in order, a restart, the band, the
                              chunk edge and the reach of every level ride with the batch, a window laid from its
                              reach (usecase:101339 show the ground around plant, T.7b). Pure computation.
  ase-adp-godot-grndmic-test  GodotGrndMicReader::assemble: the 16 micro parts of a chunk laid into one tile of the
                              finest level, a negative key, the hole bytes of a part's own cells, a held chunk's
                              drop taken out, a dropped part dropping the tile unless the raster port laid it again
                              (usecase:101339 show the ground around plant, P.6 point 7). Pure computation.
  ase-adp-godot-grndclip-test GodotGrndClipGrid: the full grid of the finest level, the ring of every coarser one,
                              the cell diagonal, the closed rim of every hole, the origin by whole chunks
                              (usecase:101339 show the ground around plant, T.7b). Pure computation.
  ase-adp-godot-grndplace-test clip_place_of: origin, cells, coarser neighbour and blend of every drawing level around
                              the figure's chunk (usecase:101339 show the ground around plant, T.7b). Pure computation.
  ase-adp-godot-grndpick-test pick_raster: a ray down and an oblique one onto flat ground, the hit on a slope at the
                              height get_height gives, no hit upward, too short, without a chunk edge or on open
                              cells (usecase:101339 show the ground around plant, T.7b). Pure computation.
  ase-adp-godot-grndmark-test mark_raster: a disc whose centre the store holds at its height is marked, one not
                              levelled yet or without ground is not, every bed is, past the arrays of the shader
                              counted (usecase:101339 show the ground around plant, T.7b). Pure computation.
  ase-adp-godot-grndlay-test  lay_raster_ground and water_ground_boxes: the nodes of a box on the tile heights with
                              their normals, a point box its one cell, the finest level of a chunk, open cells left
                              out, a chunk box nothing beyond its edge, the boxes of bed, wet pit and glacier
                              (usecase:101339 show the ground around plant, T.7b point 4). Pure computation.
  ase-adp-godot-framerate-test HudFrameRate: the frames per second of a window, the floor of the frame budget,
                              one edge each way, the time away no frame (usecase:101440 grow the interface with
                              skills). Pure computation.
  ase-adp-godot-rsmtable-test The RSM table of the debug layer: the clock HH:MM:SS, the column order, the ring shares, the
                              order of the slices of an entry and the view a tap chooses (usecase:101305 show skill
                              progress, MIG_ASE_SKILL_RSM B6). Pure computation.
  ase-adp-godot-registro-test The row REGISTRO of the SALTO tab: every event jump of vivarium_start.json lies inside the
                              debug drawer, hud_debug_registro_per_row to a row, the note above the foot
                              (usecase:101120 clock the growth cycle, PHASE_06_HUD_EXT D01). Pure computation.
  ase-adp-godot-activityart-test activity-art.json of SHA (MIG_ASE_SKILL_RSM B7, usecase:101440): the thirteen
                              symbols in the format of item-art.json, their colours, their words and the way the file
                              reaches UiActivityArt. Pure computation.
  ase-adp-godot-activitybars-test The activity bars (MIG_ASE_SKILL_RSM B5, usecase:101305): the youngest slice left, at
                              most twenty, a slice without a number left out, the height clamped, the lit sum, the
                              strip and the bar a touch chooses. Pure computation.
  ase-adp-godot-rsmnotice-test The queue of the learning notice lane (RSM EXT.3 step 6, usecase:101440): a row taken
                              once, equal notices of one activity merged, one notice at a time with its gap, none
                              started while a menu is used. Pure computation.
  ase-adp-godot-uiwarm-test  A waiting line readies a budget a frame before it shows (P0777, usecase:101440): no frame
                              takes more than SHA's --ase-hud-text-warm-glyphs, a size opened alone in its frame, the
                              held clock of a waiting layer on a clock of 0.5 s a frame. Pure computation.
  ase-adp-godot-shaderule-test The shade rule of the bars and rings (EXT_2 R1, D2782, usecase:101440): through their
                              shader only with nothing over them and their material bound, flat under pack, pouch,
                              drag, a standing toast and debug, each one alone. Pure computation.
  ase-adp-godot-activitygoal-test The goal over the activity bars (RSM step 7, usecase:101305): the first lit action
                              with a limit, the strip share and its fullness, the record height by the unit of the
                              measure, and the record's gold. Pure computation.
  ase-adp-godot-activitysess-test The curve of the last sessions of a held bar (RSM EXT.5 item 2, usecase:101305): the
                              oldest left, the newest right, the height over the best time of the activity, only the
                              held activity, no curve from one session. Pure computation.
  ase-adp-godot-jumpeclipse-test The landing of an eclipse jump (D2256, usecase:101120): standing on its eclipse,
                              searching on to ase-ephemeris' next prediction up to debug.eclipse_hops, the end as
                              no_eclipse, solar or lunar prediction by the range. Pure computation.
  ase-adp-godot-stand-test   Soil water and condition of a patch for its materials (03.2). Pure.
  ase-adp-godot-binding-test  bind_assets against a test manifest, stand-in colours (03.2). Pure.
  ase-adp-godot-ground-test   build_ground, mark_ground (levelled disc, brook bed) and the uniforms of
                              the ground shader (03.8, 03.11). Pure computation.
  ase-adp-godot-figlayout-test The display rows of the HUD: the flag CONFORTO, the CORPO bars, SINAIS on the right
                              edge and its pearl line, the ENERGIA format, read from SHA's theme.css (EXT_2
                              rows 9 to 11i). Pure computation.
  ase-adp-godot-figswitch-test The tap square of cam.mode against the band of Phase 06: sky field, season
                              word, debug switch, read from SHA's theme.css (07.1, B0352). Pure computation.
  ase-adp-godot-figzoom-test  The zoom rail cam.zoom: its place under CORPO, its pearl chain, the fade of its
                              metres and its symbol, and the calendar rows the band gave up, read from SHA's
                              theme.css (EXT_2 rows 4a, 7, 8a, 17 to 17e). Pure computation.
  ase-adp-godot-figlevel-test The detail level of a figure chosen after the camera of the frame stands, from the
                              body as drawn, with one place noting it (register F1712). Pure text.
  ase-adp-godot-survivalband-test The band of each CORPO value: every end survival.comfort.v1 and survival.danger.v1
                              carry replaces the SHA end, a set out of order keeps the SHA band whole (EXT_2
                              row 11, band_merge). Pure computation.
  ase-adp-godot-bagstate-test The spoil ring ESTRAGO of the bag: red arc as thick as the FocusRing's arcs, the
                              word 12 lg higher, read from SHA's theme.css (EXT_2 row 19b). Pure computation.
  ase-adp-godot-warmth-test   The colours of the flag CONFORTO: its leader by the state of the felt temperature
                              and its scale's cold, comfort and heat zones, read from SHA's theme.css and the
                              drawer's source (EXT_2 rows 9, 9b and 9e). Pure computation.
  ase-adp-godot-prunemarks-test The cut mark a tap takes: the nearer of two overlapping marks wins, the hit
                              radius read from SHA's theme.css (EXT_2 row 135). Pure computation.
  ase-adp-godot-debuggate-test Every developer text hangs on the debug switch: the frame rate, the trail's case
                              line and the R4 lines of every drawer, the switch only off in the release
                              build, the mini fan of the SURA date (EXT_2 rows 1c, 3a, 6, 122, 272). Pure text.
  ase-adp-godot-rulebounds-test The rules R1 point 3 and R3 of EXT_2 Anhang A: an alarm lets the pictogram of a
                              closed body row pulse and opens no flag, no flag reaches over the world region, CORPO
                              and the zoom rail stand right of it, read from the drawers, SHA's theme.css and
                              vivarium_start.json. Pure text and computation.
  ase-adp-godot-waterfire-test The water marks along every brook and at every vessel with water, the fire card
                              on the fire, opened by a tap or a fire skill (EXT_2 rows 13f, 133, 16, 16a).
                              Pure computation and text.
  ase-adp-godot-crumbs-test   The loosened soil as a layer of the ground material: every global GroundCrumbs::paint
                              hands over is declared by SHA's paint and defaulted by project.godot, and paint
                              draws on no canvas (HUD row N08, B1096). Pure text.
  ase-adp-godot-focuslayout-test The plant card and the action fan of the focus: clearance, pearl leader, next
                              sizes, fan places, read from SHA's theme.css (EXT_2 rows 12, 12d, 14, 13d). Pure
                              computation.
  ase-adp-godot-skyweather-test The weather group of the sky band: its times of rise, hold and fade and its
                              place and size, read from SHA's theme.css (EXT_2 rows 5a to 5c). Pure computation.
  ase-adp-godot-weatherline-test The weather line of the place set: the kind the set names the group by, one line
                              at each change of <kind>_<wind> with the key it replaces and its frames, a repeat
                              only counted, the end as key out (PLAN_ASE_VIVARIUM_PHASE_13_LOG, B1372). Pure
                              computation.
  ase-adp-godot-hold-test     start_hold_step: the one order in which the steps hold the start screen,
                              the figure file before a jump (07.9, B0357). Pure computation.
  ase-adp-godot-water-test    build_water, build_water_table and build_water_line in the beds (03.11, B0285).
  ase-adp-godot-waterpit-test The water of the pits ase-hydro fills, pit_water_levels (D2506). Pure computation.
  ase-adp-godot-waterband-test The reaches of the water bands LOD 0 to 4 by the pixel rule, the tiles per
                              chunk and the chunk plane (usecase:101363, H.13). Pure computation.
  ase-adp-godot-waterkinds-test The lake at the top of its box, the sea chunk at NN0 and the ice over the
                              ground of its own chunk, and the records of the three ports (usecase:101339,
                              H.13). Pure computation.
  ase-adp-godot-keeper-test   The return to the garden of the Plant Keeper (03.1, 03.6, V6). Pure computation.
  ase-adp-godot-focus-test    The selected patch: the place the camera looks at, its near view and the
                              zoom (03.1, V2). Pure computation.
  ase-adp-godot-seed-test     The seed of every sowing (03.1, V7). Pure computation.
  ase-adp-godot-exposure-test The exposure of the scene camera for the sky's light (D1721). Pure computation.
  ase-adp-godot-showcase-test The asset showcase (PLAN_ASE_VIVARIUM_PHASE_04_PIPELINE 04.7). Pure
                              computation against a test binding.

THE BUNDLE AND THE SELF-TEST TABLE COME FROM THE EMBEDDING CMAKE (clients/avt-client-android): the
directory and the target of the bundle, the path of the table. Without them there is nothing these
tests could run against - a test against an invented bundle or a table of its own would pass every
case without touching the path Godot takes.

@usecase     usecase:100051 - resolve module dependencies
@design      DSGN_016

Copyright (c) Jan Ohlmann. All rights reserved.
Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
SPDX-License-Identifier: LicenseRef-ASE-LIC
]]

foreach(_adp_godot_test_input ASE_ADP_GODOT_TEST_BUNDLE_DIR ASE_ADP_GODOT_TEST_BUNDLE_TARGET
                              ASE_ADP_GODOT_TEST_SELFTEST_TABLE ASE_ADP_GODOT_TEST_FIGURE_CASES
                              ASE_ADP_GODOT_TEST_SCENE_CASES)
    if(NOT DEFINED ${_adp_godot_test_input})
        message(FATAL_ERROR "ase-adp-godot tests: ${_adp_godot_test_input} missing - the embedding CMake (clients/avt-client-android) sets it before add_subdirectory")
    endif()
endforeach()

find_package(doctest QUIET)
if(NOT doctest_FOUND)
    include(FetchContent)
    FetchContent_Declare(doctest GIT_REPOSITORY https://github.com/doctest/doctest.git GIT_TAG v2.4.12)
    FetchContent_MakeAvailable(doctest)
endif()

# The targets against the real bundle. A file is named after its target, never after the
# manager it drives: a .cpp whose name carries resource_manager is a resource manager implementation
# (file_types.json, resource_mgr_impl). Each target writes its own log file - ABSOLUTE, like the
# user:// path the node hands over - so no run rotates the file of another.
foreach(_adp_godot_bundle_test host clock refusal scene tree figure vessel prune camera cap lod skill short patchqueue portheld stick measure)
    if(_adp_godot_bundle_test STREQUAL "host")
        set(_adp_godot_bundle_source test_godot_host.cpp)
    else()
        set(_adp_godot_bundle_source test_godot_host_${_adp_godot_bundle_test}.cpp)
    endif()
    set(_adp_godot_bundle_target ase-adp-godot-${_adp_godot_bundle_test}-test)
    add_executable(${_adp_godot_bundle_target} ${_adp_godot_bundle_source})
    target_compile_features(${_adp_godot_bundle_target} PRIVATE cxx_std_20)
    target_compile_definitions(${_adp_godot_bundle_target}
        PRIVATE
            DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
            ASE_ADP_GODOT_TEST_BUNDLE="${ASE_ADP_GODOT_TEST_BUNDLE_DIR}"
            ASE_ADP_GODOT_TEST_SELFTEST="${ASE_ADP_GODOT_TEST_SELFTEST_TABLE}"
            ASE_ADP_GODOT_TEST_LOG="${CMAKE_CURRENT_BINARY_DIR}/test-logs/${_adp_godot_bundle_target}.log"
    )
    target_link_libraries(${_adp_godot_bundle_target}
        PRIVATE
            ase::adp::godot-host
            ase::fileio
            ase::utils
            doctest::doctest
    )
    # The plugin is loaded from the bundle, not linked - without this edge the test would run
    # against a bundle that is not written yet.
    add_dependencies(${_adp_godot_bundle_target} ${ASE_ADP_GODOT_TEST_BUNDLE_TARGET})
    # ONE PROCESS PER LONG FIGURE CASE (register B1520, the house pattern of P0707): the figure entry ran all its
    # cases on one host and passed the bound of TEST_TIMEOUT_S in build v00.116.34.05834 with no failed check
    # (data/probes/runs/figure_test_timeout_b1520_1203.txt). The embedding CMake names the long cases in
    # ASE_ADP_GODOT_TEST_FIGURE_CASES and gives each its own entry on this binary after its closure check; the
    # figure entry excludes exactly them with -tce, so a case added later runs here until it gets an entry.
    if(_adp_godot_bundle_test STREQUAL "figure")
        list(JOIN ASE_ADP_GODOT_TEST_FIGURE_CASES "," _adp_godot_figure_filter)
        add_test(NAME ${_adp_godot_bundle_target} COMMAND ${_adp_godot_bundle_target} --duration=true "-tce=${_adp_godot_figure_filter}")
    elseif(_adp_godot_bundle_test STREQUAL "scene")
        # The scene entry ran its five cases on one host in 30.0 s and passed TEST_TIMEOUT_S with all 7252 checks
        # green (register B1586, ctest of 2026-12-05 12:15): the sky, wind and ground cases took 8.0, 8.3 and
        # 10.2 s. The embedding CMake names them in ASE_ADP_GODOT_TEST_SCENE_CASES and gives each its own entry;
        # the scene entry excludes exactly them, the house pattern of the figure cases above.
        list(JOIN ASE_ADP_GODOT_TEST_SCENE_CASES "," _adp_godot_scene_filter)
        add_test(NAME ${_adp_godot_bundle_target} COMMAND ${_adp_godot_bundle_target} --duration=true "-tce=${_adp_godot_scene_filter}")
    else()
        add_test(NAME ${_adp_godot_bundle_target} COMMAND ${_adp_godot_bundle_target})
    endif()
    set_target_properties(${_adp_godot_bundle_target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endforeach()

# The targets of pure computation: neither bundle nor Godot.
foreach(_adp_godot_pure_test layout plant instances bark bend tubes ring stroke knots impostor level templates capscale groundtops grndrst grndbatch grndmic grndclip grndplace grndpick grndmark grndlay framerate stand binding ground groundbuild groundmix figlayout figswitch figzoom figlevel bagstate prunemarks debuggate rulebounds waterfire crumbs flagkeep warmth focuslayout skyweather hold water waterpit waterband waterkinds keeper focus seed exposure window context signs chips pose step arc arcnow rsmtable registro activityart activitybars rsmnotice uiwarm activitygoal activitysess jumpeclipse handstab weatherline placeset brooktell gwline camphull survivalband shaderule pendisc handverbs showcase)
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
    set(_adp_godot_pure_target ase-adp-godot-${_adp_godot_pure_test}-test)
    add_executable(${_adp_godot_pure_target} ${_adp_godot_pure_source})
    target_compile_features(${_adp_godot_pure_target} PRIVATE cxx_std_20)
    target_compile_definitions(${_adp_godot_pure_target} PRIVATE DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN)
    target_link_libraries(${_adp_godot_pure_target}
        PRIVATE
            ase::adp::godot-host
            doctest::doctest
    )
    if(_adp_godot_pure_test STREQUAL "ground" OR _adp_godot_pure_test STREQUAL "figlayout" OR _adp_godot_pure_test STREQUAL "activityart"
       OR _adp_godot_pure_test STREQUAL "rsmtable" OR _adp_godot_pure_test STREQUAL "registro"
       OR _adp_godot_pure_test STREQUAL "context" OR _adp_godot_pure_test STREQUAL "skyweather"
       OR _adp_godot_pure_test STREQUAL "figswitch" OR _adp_godot_pure_test STREQUAL "focuslayout"
       OR _adp_godot_pure_test STREQUAL "window" OR _adp_godot_pure_test STREQUAL "figzoom"
       OR _adp_godot_pure_test STREQUAL "bagstate" OR _adp_godot_pure_test STREQUAL "prunemarks"
       OR _adp_godot_pure_test STREQUAL "debuggate" OR _adp_godot_pure_test STREQUAL "waterfire"
       OR _adp_godot_pure_test STREQUAL "crumbs" OR _adp_godot_pure_test STREQUAL "figlevel"
       OR _adp_godot_pure_test STREQUAL "warmth" OR _adp_godot_pure_test STREQUAL "rulebounds"
       OR _adp_godot_pure_test STREQUAL "handverbs")
        # the handverbs test reads SHA's theme.css: the distance, radius and angles of the verb chips above the hand
        # (usecase:101440, EXT_2 U.10 P-d)
        # the rulebounds test reads the body rail's sources, SHA's theme.css and vivarium_start.json: the alarm pulse
        # of a closed row and the regions of the flags (usecase:101440, EXT_2 rules R1 point 3 and R3)
        # the warmth test reads SHA's theme.css and godot_hud_survival_warmth_scale.cpp: the leader of CONFORTO by
        # state and the cold, comfort and heat zones of its scale (usecase:101440, EXT_2 rows 9, 9b and 9e)
        # the debuggate test reads the drawers' sources: every developer text hangs on the debug switch
        # (usecase:101440, EXT_2 rows 1c, 122 and 272)
        # the figlevel test reads the view, the figure scene, the level unit and the figure queries: the detail level
        # is chosen after the camera of the frame stands, from the drawn body (usecase:101588, register F1712)
        # the waterfire test reads the bridge, the water mark, the fire card and SHA's theme.css: the marks and the
        # card stand in the world (usecase:101440, EXT_2 rows 13f, 133, 16 and 16a)
        # the crumbs test reads the crumbs drawer, SHA's ground paint and project.godot: the loosened soil is a layer
        # of the ground material, never an ellipse over the picture (usecase:101339, HUD row N08, B1096)
        # the bagstate test reads SHA's theme.css and godot_hud_survival_spoil_ring.cpp: the red spoil arc as thick as
        # the FocusRing's arcs and the word ESTRAGO 12 lg higher (usecase:101440, EXT_2 row 19b), and
        # vivarium_start.json with the composition: an open bag window closes every other flag (EXT_2 row 142)
        # the prunemarks test reads the hit radius of the cut marks from SHA's theme.css (usecase:100365 prune a
        # branch, EXT_2 row 135)
        # the figzoom test reads SHA's theme.css: the place, pearl chain, metres and symbol of the zoom rail and the
        # calendar rows the band gave up (usecase:101440 grow the interface with skills)
        # the window test reads export_presets.cfg, godot_vivarium_window.cpp, theme.css, colors.ts and the hud words:
        # the handset keeps the Android status bar and the HUD draws no clock and no battery (usecase:101019 start the
        # client window, PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 1a and 1b)
        # the skyweather test reads SHA's theme.css: the times, places and sizes of the sky band's weather group
        # (usecase:5606 observe the sky); the figswitch test the tap square of cam.mode (usecase:101554 receive
        # player input), the focuslayout test the plant card and the fan (usecase:100387 view the plant)
        # the context test reads SHA's theme.css: where the plant card's values end beside the body rail (B0937)
        # the ground test reads shaders/plant_ground.gdshader, the figlayout and the rsmtable test SHA's theme.css (the
        # rsmtable test the place of the debug console at the foot), the registro test theme.css and the start config
        # vivarium_start.json (the row REGISTRO of SALTO inside the drawer) and the activityart test
        # SHA's activity-art.json with its cascade files from the tree;
        # only these targets take ase-fileio, so no other unit's command line changes (usecase:101339 show the
        # ground around plant, usecase:101554 receive player input)
        target_link_libraries(${_adp_godot_pure_target} PRIVATE ase::fileio)
        # their files are found from the adapter folder, never from __FILE__ (a ccache base_dir makes it relative)
        target_compile_definitions(${_adp_godot_pure_target} PRIVATE ASE_ADP_GODOT_DIR="${PROJECT_SOURCE_DIR}")
    endif()
    add_test(NAME ${_adp_godot_pure_target} COMMAND ${_adp_godot_pure_target})
    set_target_properties(${_adp_godot_pure_target} PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
endforeach()

# The acceptance test: every criterion of ../acceptance/ judged as data (its own group, it links one more target).
include(${CMAKE_CURRENT_SOURCE_DIR}/../cmake/adp_godot_acceptance.cmake)
