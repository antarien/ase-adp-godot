#pragma once

/**
 * ASE GODOT ADAPTER - HOST ORGAN VIEW
 *
 * @file        godot_host_organ_view.hpp
 * @brief       Collector of the organ and instance records GodotHostResourceManager reads for the plants of the embedded host
 * @description Declares nothing itself. The record of one organ (godot_host_organ_view_organ.hpp) and of one drawn
 *              organ's instance (godot_host_organ_view_instance.hpp), each filled from its port at every snapshot.
 *              This header reached more than a hundred own units of the avt build and took no changed line (header
 *              ratchet, operator decision 2026-11-21, A1839); it is cut by purpose and stays a pure collector: a unit
 *              includes the sub-header of the purpose it reads.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-11-21
 * @modified    2026-12-03
 * @version     00.00.04.00026 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_organ_view_instance.hpp>
#include <ase/adp/godot/godot_host_organ_view_organ.hpp>
