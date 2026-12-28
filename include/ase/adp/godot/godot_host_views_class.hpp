#pragma once

/**
 * ASE GODOT ADAPTER - HOST VIEWS
 *
 * @file        godot_host_views_class.hpp
 * @brief       Collector of what the host's thread hands to the main thread after every tick
 * @description A pure collector of its sub-headers, one per purpose (the header ratchet, WRFL_ASE_TIER_WIPE, register
 *              F2273): the forward declarations of the thread types, the stages of a call, the answers of the host and
 *              the set of views. Every unit that names GodotHostResourceManager reaches them through it, as before; a
 *              reader of one purpose includes the sub-header of that purpose directly.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-27
 * @modified    2026-12-28
 * @version     00.00.00.00002 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_answers.hpp>
#include <ase/adp/godot/godot_host_call_stages.hpp>
#include <ase/adp/godot/godot_host_thread_decl.hpp>
#include <ase/adp/godot/godot_host_views_set.hpp>
