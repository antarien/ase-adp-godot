#[[
ASE ADAPTER BUILD GROUP

@file        adp_godot_host_start.cmake
@brief       The start configuration headers of the host library ase-adp-godot-host, attached to its target
@description The collector godot_host_start_config.hpp and the sub-headers it was cut into by the header ratchet
             (WRFL_ASE_TIER_WIPE): the record VivariumStartConfig, the submit operation names it points to, the
             reader of the staged bundle and one header each for the patch, the animal, the ground square, the
             brook, the stock piece and the camp part. Included by the CMakeLists.txt of the adapter after
             add_library(ase-adp-godot-host); include() runs in the scope of its caller, so every relative path
             resolves against the adapter directory. A header attached here is a header of the library, never a
             unit: no compiler command line changes with this list.

@module      ase-adp-godot
@layer       adapter (3rd-party isolation, consumed by L5 clients)
@actor       Tier Build Orchestrator (TIERBUIORC)
@usecase     usecase:100035 - compile used headers
@design      DSGN_021
@created     2026-12-05
@modified    2026-12-05
@version     00.00.01.00001 [init]

Copyright (c) Jan Ohlmann. All rights reserved.
Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
SPDX-License-Identifier: LicenseRef-ASE-LIC
]]

target_sources(ase-adp-godot-host PRIVATE
    include/ase/adp/godot/godot_host_start_config.hpp      # collector of the start configuration of a boot
    include/ase/adp/godot/godot_host_start_record.hpp      # the start record VivariumStartConfig
    include/ase/adp/godot/godot_host_start_ops.hpp         # the submit operation names the record points to
    include/ase/adp/godot/godot_host_start_stage_read.hpp  # the reader of the staged bundle
    include/ase/adp/godot/godot_host_start_patch.hpp       # one patch of the start file
    include/ase/adp/godot/godot_host_start_animal.hpp      # one animal of the start file
    include/ase/adp/godot/godot_host_start_ground.hpp      # the ground square of the start file
    include/ase/adp/godot/godot_host_start_brook.hpp       # one brook of the start file
    include/ase/adp/godot/godot_host_start_stock.hpp       # one stock piece of the figure's bag
    include/ase/adp/godot/godot_host_start_camp_part.hpp   # one part of the camp fire
)
