/**
 * ASE GODOT ADAPTER - VIVARIUM ENTRY PICK
 *
 * @file        godot_vivarium_entry_pick.cpp
 * @brief       Draws the picture of the entry menu, never the one before it
 * @description Described in godot_vivarium_entry_pick.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_016
 * @category    ecs/module
 * @usecase     usecase:101019 - start the client window
 * @actor       Vivarium Steward (VIVARIUSTE)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_entry_pick.hpp>
#include <ase/math/random.hpp>

#include <cstdint>
#include <cstdlib>
#include <string>

namespace ase::adp::godot {

void VivariumEntryPick::begin(uint32_t seed, uint32_t count, const std::string& stored) {
    seed_ = seed;
    count_ = count;
    draws_ = 0u;
    last_ = 0u;
    char* rest = nullptr;
    const unsigned long draws = std::strtoul(stored.c_str(), &rest, 10);
    if (rest == stored.c_str() || *rest != ' ') {
        return;  // no line of a start before
    }
    const char* word = rest + 1;
    const unsigned long last = std::strtoul(word, &rest, 10);
    if (rest == word || draws == 0u || last >= count) {
        return;
    }
    draws_ = static_cast<uint32_t>(draws);
    last_ = static_cast<uint32_t>(last);
}

uint32_t VivariumEntryPick::next() {
    if (count_ < 2u) {
        return 0u;
    }
    const uint32_t draw = ase::math::random_hash_u32(seed_, draws_);
    // behind the first draw one of the others: the step from the last picture is 1 to count - 1
    last_ = draws_ == 0u ? draw % count_ : (last_ + 1u + draw % (count_ - 1u)) % count_;
    ++draws_;
    return last_;
}

std::string VivariumEntryPick::stored() const {
    return std::to_string(draws_) + " " + std::to_string(last_);
}

}  // namespace ase::adp::godot
