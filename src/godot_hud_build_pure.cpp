/**
 * ASE GODOT ADAPTER - HUD BUILD, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_build_pure.cpp
 * @brief       Whether a part of the HUD builds anew this frame, and how much of its build one frame's budget carries
 * @description PLAN_ASE_TICK T.7 point 5, see godot_hud_build_pure.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    PLAN_ASE_TICK T.7
 * @created     2026-12-07
 * @modified    2026-12-07
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_build_pure.hpp>

#include <cstring>

namespace ase::adp::godot {

namespace {

/** The fold of `key` before its first byte: a key of 0 starts at the basis. */
uint64_t fold_start(uint64_t key) {
    return key == 0u ? GODOT_HUD_BUILD_FOLD_BASIS : key;
}

/** `hash` with one more byte folded in, FNV-1a. */
uint64_t fold_byte(uint64_t hash, unsigned char byte) {
    return (hash ^ static_cast<uint64_t>(byte)) * GODOT_HUD_BUILD_FOLD_PRIME;
}

}  // namespace

bool hud_build_open(HudBuild& build, uint64_t key) {
    if (build.built_any && build.built == key) {
        // the data stand built: a build under way built data no longer current and ends here unfinished
        build.open = false;
        build.done = 0;
        return false;
    }
    if (build.open && build.building == key) {
        return true;
    }
    // the first data, new data, or data that changed under a build: the build begins again at no units spent
    build.open = true;
    build.building = key;
    build.done = 0;
    return true;
}

void hud_build_spend(HudBuild& build, int64_t units) {
    if (build.open && units > 0) {
        build.done += units;
    }
}

void hud_build_close(HudBuild& build, bool finished) {
    if (!build.open || !finished) {
        return;
    }
    build.built = build.building;
    build.built_any = true;
    build.open = false;
    build.done = 0;
}

bool hud_build_settled(const HudBuild& build, uint64_t key) {
    return build.built_any && build.built == key;
}

int64_t hud_build_slice(HudBuild& build, uint64_t key, int64_t cost, int64_t& budget) {
    if (!hud_build_open(build, key)) {
        return 0;
    }
    const int64_t left = cost > build.done ? cost - build.done : 0;
    const int64_t room = budget > 0 ? budget : 0;
    const int64_t work = left < room ? left : room;
    budget -= work;
    hud_build_spend(build, work);
    hud_build_close(build, build.done >= cost);
    return work;
}

uint64_t hud_build_text(uint64_t key, const std::string& text) {
    uint64_t hash = fold_start(key);
    for (const char letter : text) {
        hash = fold_byte(hash, static_cast<unsigned char>(letter));
    }
    return hud_build_number(hash, static_cast<int64_t>(text.size()));  // "ab" then "c" and "a" then "bc" fold apart
}

uint64_t hud_build_number(uint64_t key, int64_t value) {
    unsigned char bytes[sizeof(value)];
    std::memcpy(bytes, &value, sizeof(value));
    uint64_t hash = fold_start(key);
    for (const unsigned char byte : bytes) {
        hash = fold_byte(hash, byte);
    }
    return hash;
}

uint64_t hud_build_real(uint64_t key, double value) {
    const double plain = value == 0.0 ? 0.0 : value;  // -0.0 and 0.0 draw the same
    int64_t bits = 0;
    std::memcpy(&bits, &plain, sizeof(bits));
    return hud_build_number(key, bits);
}

}  // namespace ase::adp::godot
