#pragma once

/**
 * ASE GODOT ADAPTER - HOST THREAD DECLARATIONS
 *
 * @file        godot_host_thread_decl.hpp
 * @brief       Forward declarations of the thread types GodotHostResourceManager names by pointer
 * @description The host's thread, its console writer, its hand-over set, its requests and its measure jobs are defined
 *              in the private headers under src/; the class header names them only by pointer, so this header carries
 *              their names and nothing else. One purpose of godot_host_views_class.hpp, cut off it by purpose (the
 *              header ratchet, WRFL_ASE_TIER_WIPE): a change to a thread type compiles only the units that define it.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-28
 * @modified    2026-12-28
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

namespace ase::adp::godot {

class GodotKnotResourceManager;  // tube/godot_knot_resource_manager.hpp: the knots and feet of the bark tubes (N0543)
struct GodotConsoleWriter;       // src/godot_host_console_resource_manager.hpp: the thread that writes the host's lines to the console (P0866)
struct GodotHostWorker;          // src/godot_host_thread_resource_manager.hpp: the thread of the host and the hand it hands over by
struct GodotHostHandover;        // src/godot_host_thread_resource_manager.hpp: one finished tick - the views, the answers, the status
struct GodotHostRequest;         // src/godot_host_thread_resource_manager.hpp: one submit or one log line a front queued for the thread
struct GodotHostMeasureJob;      // src/godot_host_thread_resource_manager.hpp: one measure begin or cycle a front queued for the thread

}  // namespace ase::adp::godot
