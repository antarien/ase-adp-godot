/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_resource_manager.cpp
 * @brief       GodotHostResourceManager - External resource manager for the embedded ASE host of AseVivariumView
 * @description Flyweight Pattern implementation for unique_ptr<KernelEmbeddedHost> and the patch,
 *              clock, organ and template views read out of its port snapshots.
 *              The node stores ONLY uint32_t object ids, the manager owns everything behind them.
 *              The manager is split by purpose (register P2115, D3350): each member stands in the part source
 *              of its purpose (godot_host_*_resource_manager.cpp), the helpers of a check in
 *              godot_host_check_resource_manager.cpp. This file keeps thread_cpu_usec, the CPU time of the
 *              calling thread, which the host's pass and the view both link.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-10-05
 * @modified    2026-12-27
 * @version     00.00.35.00075 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   Godot node (OOP)             ResourceManager (NOT ECS!)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ uint32_t       │ ───────> │ map<uint32_t, VivariumPatchView>   │
 *   │ selected_id    │          │ unique_ptr<KernelEmbeddedHost>     │
 *   └────────────────┘          └────────────────────────────────────┘
 *                                          ▲
 *   Host log sink (any thread)             │
 *   ┌────────────────┐                     │
 *   │ queue_log_line │ ────────────────────┘
 *   │                │   written at once: logcat or the console
 *   └────────────────┘   .get_patch(selected_id)
 *
 * WHY THIS EXISTS:
 *   PLAN_ASE_VIVARIUM_PHASE_01_INTEG 01.3: AseVivariumView owns exactly ONE KernelEmbeddedHost,
 *   and the resource manager carries factory, failure and teardown. The Godot node knows ids,
 *   places, rectangles and colours; everything that touches the host - the bundle, the units,
 *   the data root, the ports, the teardown - happens here, without a Godot type, so it is tested
 *   against the real bundle.
 *
 * WHAT IT NEVER DOES:
 *   It writes no simulation value back and computes nothing a module computes. The views hold
 *   what the ports reported after the last advance; stage and condition are the codes of
 *   ase-plant as the plugin forwards them.
 *
 * NO PAUSE (PLAN 01.3 point 4):
 *   advance() hands the host the real time the frame took, uncapped, runs its one tick and files
 *   the absolute real position on the real port. A return from the background is one long frame:
 *   ase-time sets its clock forward to the filed position in ONE write (TimeClkRealCalcSystem) and
 *   reports the position it laid (TIM_REAL_LAID_S on the clock record); every module computes the
 *   span up to the new time in its own pass. Nothing is replayed in ticks and nothing is dropped.
 *
 * THE SELF-TEST STARTS ONE TEST HOST (PLAN_ASE_VIVARIUM_PHASE_02_ANDROID 02.3):
 *   self_test() creates, loads and starts one host, runs every scenario of the table on it in
 *   order - each a check of one step within a few frames - and stops it once. A start per
 *   scenario would pay the dearest step of the host again for every case and test nothing the
 *   first start did not.
 *
 * THREAD SAFETY:
 *   The log sink is the only entry from a second thread (the host's logging worker); it writes
 *   the line at once from that thread - on Android to logcat, elsewhere to the console under the
 *   stdio lock of stdout - and touches no Godot object, so a flood costs host time, never frames. Everything else runs on the thread that booted the host, and the host
 *   refuses any other.
 *
 * WHERE THE BUNDLE COMES FROM (PLAN_ASE_VIVARIUM_PHASE_02_ANDROID 02.1):
 *   The manager never opens a stage file. The caller's VivariumStageReadFn reads the bundle index
 *   and the manifests it names - through Godot's FileAccess in the app, so a stage packed into an
 *   APK reads like one on disk. The libraries are opened under library_dir, or, with an empty
 *   library_dir, by their bare file names, which Android's linker resolves in the app's own
 *   namespace; neither res:// nor a package path ever reaches dlopen. The data files are read by
 *   the units themselves, below the data root the host names: files_dir is a real directory.
 *
 * WHY THE SPLIT (register P2115):
 *   One source of ten thousand lines was rebuilt whole for every change of one member. Each part
 *   now holds the members of one purpose, and a change rebuilds that part alone; every part
 *   reaches what it shares with another through the private header of its purpose.
 *
 * ECS RESOURCE MANAGER IMPLEMENTATION COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Thread-safe via std::mutex
 * [ ] Proper cleanup in clear_all() - closes/stops BEFORE clearing
 * [ ] No ECS anti-patterns (this is intentionally OOP bridge code)
 * [ ] Implementations in .cpp to avoid mass rebuilds
 * [ ] Header contains ONLY declarations
 * [ ] Layer dependencies checked (only depend on lower layers)
 * [ ] NO file-level static/constexpr (constants → types.hpp)
 * [ ] Filename matches convention
 * [ ] 1 File = 1 ResourceManager
 * [ ] Folder structure matches convention (src/{category}/)
 * [ ] Layer dependencies respected (no upward dependencies)
 * [ ] NO std::shared_ptr in Components - stored HERE via Flyweight Pattern
 * [ ] External resources (shared_ptr, handles) accessed via registry.ctx()
 * [ ] ResourceManager registered in on_start() via registry.ctx().emplace<>()
 * [ ] clear_all() closes resources in REVERSE dependency order
 * [ ] clear_all() called from IniSystem::on_stop() or ShutdownSystem
 */

// INCLUDES - ONLY THESE ARE ALLOWED!
// FORBIDDEN: <vector>, <map>, <unordered_map>, <optional>, <algorithm>
// ALLOWED:   <cstdint>, <cmath>, <cassert>, ase-* headers

// Own header FIRST
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
// thread_cpu_usec: the CPU time of the host's thread beside the wall time of its pass (AC-AVT-ADP-GODOT-0004)
#include <ase/adp/godot/godot_vivarium_watch.hpp>
#include <ase/utils/clock.hpp>  // NANOS_PER_MICRO, the divisor of boot_nanos()

#include <cstdint>
#include <ctime>

namespace ase::adp::godot {

uint64_t thread_cpu_usec() {
    // the calling thread's own CPU clock in the base unit and divisor of ase-utils' monotonic_nanos();
    // defined in the host library, which both the host's pass (advance_span) and the view link
    timespec spent{};
    if (::clock_gettime(CLOCK_THREAD_CPUTIME_ID, &spent) != 0) {
        return 0;
    }
    const int64_t nanos = static_cast<int64_t>(spent.tv_sec) * ase::utils::NANOS_PER_SECOND +
                          static_cast<int64_t>(spent.tv_nsec);
    return static_cast<uint64_t>(nanos / ase::utils::NANOS_PER_MICRO);
}

}  // namespace ase::adp::godot
