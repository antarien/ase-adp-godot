#[[
ASE ADAPTER BUILD GROUP

@file        adp_godot_host_parts.cmake
@brief       The part sources of GodotHostResourceManager in the host library ase-adp-godot-host, attached to its target
@description GodotHostResourceManager is split by purpose (register P2115, D3350): godot_host_resource_manager.cpp
             keeps thread_cpu_usec, and every member stands in the part source of its purpose, each named
             godot_host_<purpose>_resource_manager.cpp beside it. A change of one member rebuilds its part alone,
             where the single source of ten thousand lines was rebuilt whole. Included by the CMakeLists.txt of
             the adapter after add_library(ase-adp-godot-host); include() runs in the scope of its caller, so
             every relative path resolves against the adapter directory.

@module      ase-adp-godot
@layer       adapter (3rd-party isolation, consumed by L5 clients)
@actor       Entity Registry Steward (ENTIREGSTE)
@usecase     usecase:100364 - host the engine embedded
@design      DSGN_016
@created     2026-12-27
@modified    2026-12-27
@version     00.00.00.00001 [init]

Copyright (c) Jan Ohlmann. All rights reserved.
Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
SPDX-License-Identifier: LicenseRef-ASE-LIC
]]

target_sources(ase-adp-godot-host PRIVATE
    src/godot_host_action_resource_manager.cpp       # the runners of the self-test actions
    src/godot_host_answer_resource_manager.cpp       # the answers of the host to the requests of a frame
    src/godot_host_arc_resource_manager.cpp          # the sky arc records
    src/godot_host_boot_resource_manager.cpp         # the boot of the host and its start steps
    src/godot_host_camp_resource_manager.cpp         # the camp fire: its place, hull, parts and keepers
    src/godot_host_check_resource_manager.cpp        # the helpers of a check and the request values
    src/godot_host_clear_resource_manager.cpp        # the teardown of host, views and bundle
    src/godot_host_clock_resource_manager.cpp        # the stage stamps of the frame call
    src/godot_host_console_resource_manager.cpp      # the console writer of the host's log lines
    src/godot_host_date_resource_manager.cpp         # the clock and date records
    src/godot_host_drawn_resource_manager.cpp        # the drawn instances of the organs
    src/godot_host_figure_resource_manager.cpp       # the figure records: body, camera, gear
    src/godot_host_frame_resource_manager.cpp        # the frame call and its stages
    src/godot_host_ground_resource_manager.cpp       # the ground cells and the ground skin raster
    src/godot_host_handover_resource_manager.cpp     # the set the host thread hands the front
    src/godot_host_hydro_resource_manager.cpp        # the water view getters
    src/godot_host_index_resource_manager.cpp        # the reader of the bundle index
    src/godot_host_look_resource_manager.cpp         # the world view getters
    src/godot_host_organ_resource_manager.cpp        # the organ records of the plants
    src/godot_host_part_resource_manager.cpp         # the camp part bodies
    src/godot_host_pass_resource_manager.cpp         # the pass of the host thread
    src/godot_host_patch_resource_manager.cpp        # the patch records
    src/godot_host_read_resource_manager.cpp         # the snapshot of a port and the codes it carries
    src/godot_host_salt_resource_manager.cpp         # the salt records of the soil
    src/godot_host_sap_resource_manager.cpp          # the sap records of the plants
    src/godot_host_seed_resource_manager.cpp         # the seed records
    src/godot_host_selftest_resource_manager.cpp     # the self-test of one test host
    src/godot_host_skill_resource_manager.cpp        # the skill records of the figures
    src/godot_host_sky_resource_manager.cpp          # the sky and star records
    src/godot_host_sky_scene_resource_manager.cpp    # the scene light of the sky
    src/godot_host_snapshot_resource_manager.cpp     # the snapshot of every port after a tick
    src/godot_host_stand_resource_manager.cpp        # the survival, skill, camp and figure getters
    src/godot_host_state_resource_manager.cpp        # the state and the measurement of the host
    src/godot_host_steer_resource_manager.cpp        # the figure requests: spawn, stick, camera, gear
    src/godot_host_stream_resource_manager.cpp       # the stream records of the water
    src/godot_host_survival_resource_manager.cpp     # the survival records and the start stock
    src/godot_host_template_resource_manager.cpp     # the organ templates
    src/godot_host_tend_resource_manager.cpp         # the tending requests: irrigate, prune, level, seek
    src/godot_host_terrain_resource_manager.cpp      # the terrain samples
    src/godot_host_trial_resource_manager.cpp        # the scenarios of the self-test table
    src/godot_host_unit_resource_manager.cpp         # the units of the bundle
    src/godot_host_water_resource_manager.cpp        # the water records
    src/godot_host_weather_resource_manager.cpp      # the weather records
    src/godot_host_worker_resource_manager.cpp       # the life of the manager and the host thread
)
