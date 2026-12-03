#pragma once

/**
 * ASE GODOT ADAPTER - SOW A NEW SEED
 *
 * @file        godot_new_seed.hpp
 * @brief       The seed a patch is sown with: the configured one first, a new one with every Reiniciar
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.1 point 2 and V7: Reiniciar sows the patch anew, and a new
 *              birch grows from seed - the same species in another shape. The shape of a plant is a function
 *              of its seed (the same seed grows the same birch, vivarium_start.json "_patches"), so a sowing
 *              that took the configured seed again would grow the same birch again. The first sowing of a
 *              view takes the seed of the start configuration, every later one a seed drawn from it and the
 *              number of the sowing (ase-math random_hash_u32): the same series of sowings grows the same
 *              series of birches, and every sowing a birch of its own.
 *
 *              THE SEED IS THE KEEPER'S INPUT, NOT A COMPUTED PLANT: the adapter only chooses the number the
 *              game host lays the patch with; the plant grows in the modules from it.
 *
 *              THE STAND IS SOWN BY ONE RULE, AND ITS LINE NAMES THE RULE (PLAN_ASE_VIVARIUM_PHASE_13_LOG,
 *              register B1823). The measure run sows a stand of stems from its first patch, stem i on place
 *              first + i with the start seed first + i (VivariumView sow_stand); the boot wrote one sow line per
 *              stem, 10002 lines in the second 09:53:33 of the VM100 window run 20261203-095330. sow_stand_line
 *              writes the rule once: the stems, the places, the start seeds, the sowing and the last sown seed,
 *              from which every stem's place and seed is computed again with sown_seed.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    biology/lifecycle/reproduction
 * @usecase     usecase:100388 - sow a new seed
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-10-12
 * @modified    2026-12-03
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_start_config.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/**
 * The seed a patch is sown with in sowing number `sowing`: GODOT_SOWING_FIRST takes `start_seed` as the start
 * configuration names it, every later sowing random_hash_u32(start_seed, sowing).
 */
[[nodiscard]] uint32_t sown_seed(uint32_t start_seed, uint32_t sowing);

/**
 * The one sow line of a stand of `stems` stems whose first stands on `first_place` with the start seed `first_seed`:
 * stem i stands on first_place + i and is sown with sown_seed(first_seed + i, sowing). Empty for a stand of no stem.
 */
[[nodiscard]] std::string sow_stand_line(uint32_t stems, uint32_t first_place, uint32_t first_seed, uint32_t sowing);

/**
 * The sow lines of one boot: `sown` holds the patches with their sown seeds, `start` the same patches with their start
 * seeds, its last `stand_stems` the stems of the measure stand. Every configured patch gets its line
 * "sow place=<place> seed=<sown seed> sowing=<sowing>" (vivarium_acceptance.py sow_seeds reads it per place), the
 * stand its one sow_stand_line.
 */
[[nodiscard]] std::vector<std::string> sow_lines(const std::vector<VivariumPatchSpec>& sown,
                                                 const std::vector<VivariumPatchSpec>& start, uint32_t stand_stems,
                                                 uint32_t sowing);

}  // namespace ase::adp::godot
