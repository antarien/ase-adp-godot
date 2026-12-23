#[[
ASE ADAPTER TEST GROUP

@file        adp_godot_acceptance.cmake
@brief       The acceptance test of the adapter: every criterion of acceptance/ judged over the Godot-free parts
@description ase-adp-godot-acceptance-test reads every criterion of adapter/ase-adp-godot/acceptance/, runs the
             scenario it names over the Godot-free parts of the adapter (boot_steps: start_hold_shown of
             godot_start_hold.hpp), judges the trace, runs its counter probe and lets RapidCheck draw the
             parameters of its ranges. These are the unit criteria under the window criteria
             AC-AVT-CLIENT-ANDROID-0005 and 0007: the cause of a red window criterion is a criterion with its
             test in the unit that computes it. A criterion is a file, not a case: a new one needs no line here
             and no build of anything but this target. The two build groups beside this file attach headers and
             units to the library; this one adds a test target and attaches nothing to the library.

             Included by tests/CMakeLists.txt of the adapter; include() runs in the scope of its caller, so the
             source path resolves against the tests directory. It links ase::tests-acceptance (shared/ase-tests,
             added by the embedding CMake of clients/avt-client-android under the same ASE_BUILD_TESTS), the
             acceptance kernel with RapidCheck. The folder of the criteria reaches the program as a compile
             definition, so the run reads them from the tree and never from a copy beside the binary. It carries
             the TIMEOUT of the other acceptance runs of this build (ase-physics-acceptance-test): the 30 s of a
             unit test is never the bound of a run over drawn parameter sets.

             ase-adp-godot-stick-acceptance-test judges the criteria naming the scenario of the touch stick
             (test_godot_acceptance_stick.cpp) into verdict/stick.json; the host program judges the rest into
             verdict.json (register B2337). It needs no bundle: stick_wish is a Godot-free rule of the adapter, so
             it links the host library and the kernel without booting a host.

@module      ase-adp-godot
@layer       adapter (3rd-party isolation, consumed by L5 clients)
@actor       Plant Keeper (PLNTKEEPER)
@usecase     usecase:100387 - view the plant
@design      DSGN_016
@created     2026-12-05
@modified    2026-12-06
@version     00.00.01.00006 [seed]

Copyright (c) Jan Ohlmann. All rights reserved.
Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
SPDX-License-Identifier: LicenseRef-ASE-LIC
]]

# No TARGET check of ase::tests-acceptance here: the embedding CMake adds the adapter (its line 330) before
# shared/ase-tests (its line 345), and target_link_libraries resolves a target name only when the build files are
# generated, after every add_subdirectory ran.
add_executable(ase-adp-godot-acceptance-test test_godot_acceptance.cpp)
target_compile_features(ase-adp-godot-acceptance-test PRIVATE cxx_std_20)
target_compile_definitions(ase-adp-godot-acceptance-test
    PRIVATE
        DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN
        ASE_ADP_GODOT_ACCEPTANCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../acceptance"
        ASE_ACCEPTANCE_BUILD="${CMAKE_BINARY_DIR}"
        # host_tick_budget boots the embedded host on the bundle of the build, as the bundle targets of the tests do
        # (tests/CMakeLists.txt): the bundle folder, the selftest table and a log file of its own.
        ASE_ADP_GODOT_TEST_BUNDLE="${ASE_ADP_GODOT_TEST_BUNDLE_DIR}"
        ASE_ADP_GODOT_TEST_SELFTEST="${ASE_ADP_GODOT_TEST_SELFTEST_TABLE}"
        ASE_ADP_GODOT_TEST_LOG="${CMAKE_CURRENT_BINARY_DIR}/test-logs/ase-adp-godot-acceptance-test.log"
)
target_link_libraries(ase-adp-godot-acceptance-test
    PRIVATE
        ase::adp::godot-host
        ase::fileio
        ase::utils
        ase::tests-acceptance
        doctest::doctest
)
# The plugins are loaded from the bundle, not linked: without this edge the run would boot a bundle not written yet.
add_dependencies(ase-adp-godot-acceptance-test ${ASE_ADP_GODOT_TEST_BUNDLE_TARGET})
set_target_properties(ase-adp-godot-acceptance-test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
# THE UNIT HOOK RUNS THIS PROGRAM, NEVER CTEST (operator 2026-12-06: acceptance criteria run through the hooks
# at the write and are no step of the app build). tools/ase-forge/ase-harness/lib/unit_acceptance.py builds this
# target alone after a write into its unit or its closure, runs it within ASE_ACCEPTANCE_DEADLINE_S and keeps the
# run record of its verdict (ARCH_ASE_AUT, section Der Hook-Lauf).
set_target_properties(ase-adp-godot-acceptance-test PROPERTIES EXCLUDE_FROM_ALL ON ASE_ACCEPTANCE_DEADLINE_S 300)

# The cases of the step that holds the start screen (test_godot_start_hold.cpp, PLAN_ASE_VIVARIUM_PREP_LOADER AP 3.4)
# run with the stick program: both judge Godot-free rules of the adapter without a bundle. The test main stands in
# one source alone, so the definition hangs on that file and not on the target.
add_executable(ase-adp-godot-stick-acceptance-test test_godot_acceptance_stick.cpp test_godot_start_hold.cpp)
set_source_files_properties(test_godot_acceptance_stick.cpp PROPERTIES
    COMPILE_DEFINITIONS DOCTEST_CONFIG_IMPLEMENT_WITH_MAIN)
target_compile_features(ase-adp-godot-stick-acceptance-test PRIVATE cxx_std_20)
target_compile_definitions(ase-adp-godot-stick-acceptance-test
    PRIVATE
        ASE_ADP_GODOT_ACCEPTANCE_DIR="${CMAKE_CURRENT_SOURCE_DIR}/../acceptance"
        ASE_ACCEPTANCE_BUILD="${CMAKE_BINARY_DIR}"
)
target_link_libraries(ase-adp-godot-stick-acceptance-test
    PRIVATE
        ase::adp::godot-host
        ase::fileio
        ase::utils
        ase::tests-acceptance
        doctest::doctest
)
set_target_properties(ase-adp-godot-stick-acceptance-test PROPERTIES RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
# THE UNIT HOOK RUNS THIS PROGRAM, NEVER CTEST (operator 2026-12-06: acceptance criteria run through the hooks
# at the write and are no step of the app build). tools/ase-forge/ase-harness/lib/unit_acceptance.py builds this
# target alone after a write into its unit or its closure, runs it within ASE_ACCEPTANCE_DEADLINE_S and keeps the
# run record of its verdict (ARCH_ASE_AUT, section Der Hook-Lauf).
set_target_properties(ase-adp-godot-stick-acceptance-test PROPERTIES EXCLUDE_FROM_ALL ON ASE_ACCEPTANCE_DEADLINE_S 300)
