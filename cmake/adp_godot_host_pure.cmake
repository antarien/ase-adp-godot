#[[
ASE ADAPTER BUILD GROUP

@file        adp_godot_host_pure.cmake
@brief       The units without a Godot type of the host library ase-adp-godot-host, attached to its target
@description Every pure unit of the adapter (a *_pure.cpp with its *_pure.hpp, and the header-only views and type
             headers they read): the decisions of the HUD and of the debug jumps cut out of the Godot units so the
             host tests run them without a Godot process. Cut out of the CMakeLists.txt of the adapter when it
             reached the dedication floor of 500 lines (WRFL_ASE_COMPONENT_DESIGN); one purpose, the units of the
             host tests. Included by the CMakeLists.txt of the adapter after add_library(ase-adp-godot-host);
             include() runs in the scope of its caller, so every relative path resolves against the adapter
             directory. A unit attached here is compiled into the host library exactly as one in its add_library
             list: target_sources(PRIVATE) adds it to the same source list, so no compiler command line changes.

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

target_sources(ase-adp-godot-host PRIVATE
    src/godot_hud_arc_pure.cpp       # the turn of a ring, the fade of its ends and the names of the calendar's codes, without a Godot type (usecase:101440 grow the interface with skills, EXT.6)
    src/godot_hud_ui_pen_disc_pure.cpp  # the triangles of an antialiased disc and ring as Godot lays them, without a Godot type (usecase:101440 grow the interface with skills, B1754)
    src/godot_hud_spine_pure.cpp     # where the plant card's values end beside the body rail, without a Godot type (usecase:101440 grow the interface with skills, B0937)
    src/godot_hud_figure_focus_pure.cpp  # whether the reach square of the seat's figure meets the frame, without a Godot type (usecase:101554 receive player input, B1827)
    src/godot_hud_figure_zoom_pure.cpp  # the zoom rail's pieces around its knob and the fade of its metres, without a Godot type (usecase:101440 grow the interface with skills, EXT_2 17b, 17d)
    src/godot_hud_prune_marks_pure.cpp  # the cut mark nearest to the finger where two hit circles overlap, without a Godot type (usecase:100365 prune a branch, EXT_2 135)
    src/godot_vivarium_hud_carry_spoil_pure.cpp  # which carried thing of the led figure takes which piece's spoil, without a Godot type (usecase:101440, EXT_2 19g)
    src/godot_hud_survival_band_pure.cpp  # which ends of a body value's band the comfort and danger records give, without a Godot type (usecase:101440, EXT_2 11)
    src/godot_vivarium_jump_eclipse_pure.cpp  # whether an eclipse jump stands, searches on or ends, without a Godot type (usecase:101120 clock the growth cycle, D2256)
    src/godot_vivarium_jump_grow_pure.cpp  # where a height jump writes the clock next and where the winter leg lands, without a Godot type (usecase:101120, F1958)
    src/godot_vivarium_hud_water_places_pure.cpp  # where the water marks stand: along the brooks and at every vessel with water, without a Godot type (usecase:101440, EXT_2 13f, 133)
    src/godot_vivarium_hud_stab_pure.cpp  # which ground a lower or raise acts on: the held one at the same place, without a Godot type (usecase:101440, B0941)
    src/godot_vivarium_hud_weather_pure.cpp  # the kind the place set names the weather group by and the weather line at each change, without a Godot type (usecase:101440, B1372)
    src/godot_hud_flag_pure.cpp      # the bar of a flag as long as its widest measured line plus the inner margin, without a Godot type (usecase:101440, EXT_2 R2.2)
    src/godot_hud_ui_warm_pure.cpp   # what one frame readies of a waiting line and the held clock of a waiting layer, without a Godot type (usecase:101440, P0777)
    src/godot_hud_build_pure.cpp     # whether a part of the HUD builds anew in a frame and what of its build the frame's budget carries, without a Godot type (usecase:101440, PLAN_ASE_TICK T.7)
    src/godot_hud_hand_verbs_pure.cpp  # the angle of each verb chip on its arc above the hand, without a Godot type (usecase:101440, EXT_2 U.10 P-d)
    include/ase/adp/godot/godot_hud_arc_pure.hpp        # the turn, the fade and the code names of the sky arc without a Godot type (usecase:101440, EXT.6)
    include/ase/adp/godot/godot_hud_ui_pen_disc_pure.hpp  # the triangles of an antialiased disc and ring without a Godot type (usecase:101440, B1754)
    include/ase/adp/godot/godot_hud_spine_pure.hpp      # where the plant card's values end beside the body rail without a Godot type (usecase:101440, B0937)
    include/ase/adp/godot/godot_hud_figure_focus_pure.hpp  # whether the reach square of the seat's figure meets the frame without a Godot type (usecase:101554, B1827)
    include/ase/adp/godot/godot_hud_figure_zoom_pure.hpp  # the zoom rail's pieces around its knob and the fade of its metres without a Godot type (usecase:101440, EXT_2 17b, 17d)
    include/ase/adp/godot/godot_hud_prune_marks_pure.hpp  # the cut mark nearest to the finger where two hit circles overlap without a Godot type (usecase:100365, EXT_2 135)
    include/ase/adp/godot/godot_vivarium_hud_carry_spoil_pure.hpp  # which carried thing of the led figure takes which piece's spoil without a Godot type (usecase:101440, EXT_2 19g)
    include/ase/adp/godot/godot_hud_survival_band_pure.hpp  # which ends of a body value's band the comfort and danger records give without a Godot type (usecase:101440, EXT_2 11)
    include/ase/adp/godot/godot_vivarium_jump_eclipse_pure.hpp  # whether an eclipse jump stands, searches on or ends without a Godot type (usecase:101120, D2256)
    include/ase/adp/godot/jump/types.hpp  # the words of the height jump and the record keys it reads (usecase:101120, F1958)
    include/ase/adp/godot/jump/godot_host_picture_view.hpp  # VivariumPictureView: shoot height and the hours of the picture heights per patch (usecase:101120, F1958)
    include/ase/adp/godot/jump/godot_vivarium_jump_grow_pure.hpp  # the height jump and the winter leg without a Godot type (usecase:101120, F1958)
    include/ase/adp/godot/godot_vivarium_hud_water_places_pure.hpp  # where the water marks stand along the brooks and at every vessel with water without a Godot type (usecase:101440, EXT_2 13f, 133)
    include/ase/adp/godot/godot_vivarium_hud_stab_pure.hpp  # which ground a lower or raise acts on without a Godot type (usecase:101440, B0941)
    include/ase/adp/godot/godot_vivarium_hud_weather_pure.hpp  # WeatherSeen, weather_kind, weather_line without a Godot type (usecase:101440, B1372)
    include/ase/adp/godot/godot_hud_flag_pure.hpp  # the bar of a flag as long as its widest measured line plus the inner margin without a Godot type (usecase:101440, EXT_2 R2.2)
    include/ase/adp/godot/godot_hud_ui_warm_pure.hpp  # warm_take and warm_held: the readying budget and the held clock without a Godot type (usecase:101440, P0777)
    include/ase/adp/godot/godot_hud_build_pure.hpp  # HudBuild, hud_build_open, hud_build_slice: the build of a HUD part keyed by its data under one budget a frame, without a Godot type (usecase:101440, PLAN_ASE_TICK T.7)
    include/ase/adp/godot/godot_hud_hand_verbs_pure.hpp  # hand_verb_angle: the angle of each verb chip above the hand without a Godot type (usecase:101440, EXT_2 U.10 P-d)
)
