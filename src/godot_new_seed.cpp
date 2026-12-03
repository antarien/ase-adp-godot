/**
 * ASE GODOT ADAPTER - SOW A NEW SEED
 *
 * @file        godot_new_seed.cpp
 * @brief       The seed a patch is sown with: the configured one first, a new one with every Reiniciar
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.1 point 2 and V7, see godot_new_seed.hpp.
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

#include <ase/adp/godot/godot_new_seed.hpp>
#include <ase/adp/godot/host/types.hpp>

#include <ase/math/random.hpp>

namespace ase::adp::godot {

uint32_t sown_seed(uint32_t start_seed, uint32_t sowing) {
    if (sowing == GODOT_SOWING_FIRST) {
        return start_seed;
    }
    return ase::math::random_hash_u32(start_seed, sowing);
}

std::string sow_stand_line(uint32_t stems, uint32_t first_place, uint32_t first_seed, uint32_t sowing) {
    if (stems == 0u) {
        return std::string();
    }
    const uint32_t last = stems - 1u;
    return "sow stand stems=" + std::to_string(stems) + " place=" + std::to_string(first_place) + ".." +
           std::to_string(first_place + last) + " start_seed=" + std::to_string(first_seed) + ".." +
           std::to_string(first_seed + last) + " sowing=" + std::to_string(sowing) +
           ": stem i on place " + std::to_string(first_place) + "+i, sown from start seed " +
           std::to_string(first_seed) + "+i; the last seed=" + std::to_string(sown_seed(first_seed + last, sowing));
}

std::vector<std::string> sow_lines(const std::vector<VivariumPatchSpec>& sown,
                                   const std::vector<VivariumPatchSpec>& start, uint32_t stand_stems,
                                   uint32_t sowing) {
    const size_t stand = static_cast<size_t>(stand_stems) <= sown.size() ? static_cast<size_t>(stand_stems) : 0u;
    const size_t configured = sown.size() - stand;
    std::vector<std::string> lines;
    lines.reserve(configured + 1u);
    for (size_t index = 0u; index < configured; ++index) {
        lines.push_back("sow place=" + std::to_string(sown[index].place) + " seed=" +
                        std::to_string(sown[index].seed) + " sowing=" + std::to_string(sowing));
    }
    if (stand > 0u && configured < start.size()) {
        lines.push_back(sow_stand_line(static_cast<uint32_t>(stand), start[configured].place, start[configured].seed,
                                       sowing));
    }
    return lines;
}

}  // namespace ase::adp::godot
