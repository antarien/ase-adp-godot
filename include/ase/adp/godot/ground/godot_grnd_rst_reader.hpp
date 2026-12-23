#pragma once

/**
 * ASE GODOT ADAPTER - THE GROUND SKIN RASTER PORT: COLLECTOR OF ITS BATCH AND ITS READER
 *
 * @file        godot_grnd_rst_reader.hpp
 * @brief       Collector of godot_grnd_rst_batch.hpp (GodotGrndRstBatch) and godot_grnd_rst_reader_class.hpp (GodotGrndRstReader)
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 1. The header ratchet (operator decision 2026-11-21) cut
 *              this header by purpose: the batch of changed tiles that travels from the host thread to a store, and
 *              the reader of the raster port. A reader of one purpose includes its sub-header directly; this
 *              collector holds only their includes.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-12-07
 * @version     00.00.01.00003 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/ground/godot_grnd_rst_batch.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_reader_class.hpp>
