#[[
ASE ADAPTER BUILD GROUP

@file        adp_godot_host_collect.cmake
@brief       The collector headers of the host library ase-adp-godot-host, attached to its target
@description The four L5 re-export headers of the host library, each the collector of the sub-headers a header
             ratchet cut it into (WRFL_ASE_TIER_WIPE), with the reasoning that stood above them in the
             CMakeLists.txt of the adapter. Cut out of that file when it reached the dedication floor of 500 lines
             (WRFL_ASE_COMPONENT_DESIGN), together with adp_godot_host_pure.cmake. Included by the CMakeLists.txt
             of the adapter after add_library(ase-adp-godot-host); include() runs in the scope of its caller, so
             every relative path resolves against the adapter directory. A header attached here is a header of the
             library, never a unit: no compiler command line changes with this list.

@module      ase-adp-godot
@layer       adapter (3rd-party isolation, consumed by L5 clients)
@actor       Tier Build Orchestrator (TIERBUIORC)
@usecase     usecase:100035 - compile used headers
@design      DSGN_021
@created     2026-12-09
@modified    2026-12-09
@version     00.00.01.00002 [init]

Copyright (c) Jan Ohlmann. All rights reserved.
Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
SPDX-License-Identifier: LicenseRef-ASE-LIC
]]

target_sources(ase-adp-godot-host PRIVATE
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
    godot_host_organ_view.hpp and godot_host_organ_view_instance.hpp are the collectors of the organ record and
    of the instance record of the host (A1839): each includes the sub-header of its one purpose,
    godot_host_organ_view_organ.hpp and godot_host_instance_view.hpp, and every reader includes that sub-header.
    godot_host_start_config.hpp is the collector of the start configuration of a boot (header ratchet): its
    sub-headers stand in adp_godot_host_start.cmake, and every reader includes the one of its purpose.
    port/organ/types.hpp is the collector of the organ classes, the words of their ports and the read cadence, and
    port/view/types.hpp the collector of the values the organ view lays an organ out with (A1839): neither holds
    a constant of its own, and every reader includes the header of its purpose.
    ]]
    include/ase/adp/godot/godot_host_resource_manager.hpp
    include/ase/adp/godot/godot_host_organ_view.hpp
    include/ase/adp/godot/godot_host_organ_view_instance.hpp
    include/ase/adp/godot/godot_host_start_config.hpp
    include/ase/adp/godot/godot_hud_ui_pen.hpp
    include/ase/adp/godot/hud/types.hpp
    include/ase/adp/godot/port/types.hpp
    include/ase/adp/godot/port/organ/types.hpp
    include/ase/adp/godot/port/view/types.hpp
)
