#pragma once

/**
 * ASE GODOT ADAPTER - HOST ORGAN VIEW, ONE INSTANCE
 *
 * @file        godot_host_organ_view_instance.hpp
 * @brief       Collector of the instance record GodotHostResourceManager reads for one drawn organ
 * @description Declares nothing itself. The instance record of one drawn organ, filled from its instance port at
 *              every snapshot (godot_host_instance_view.hpp). This header reached more than a hundred own units of
 *              the avt build and took no changed line (header ratchet, operator decision 2026-11-21, A1839); it is
 *              dedicated and stays a pure collector: a unit includes the sub-header of the purpose it reads.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-03
 * @modified    2026-12-03
 * @version     00.00.02.00002 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_instance_view.hpp>
