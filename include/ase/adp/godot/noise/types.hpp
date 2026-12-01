#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the words of the noise action of the self-test table
 * @description PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN T.1 asks for the same bits of the noise on Linux and on the
 *              device. Android runs no test binary (PLAN_ASE_VIVARIUM_PHASE_02_ANDROID 02.1), so the bit case of
 *              foundation/ase-math/tests/growth_math_test.cpp ("perlin3 - the same bits on every device") stands
 *              in config/vivarium_selftest.toml as the action noise, and both readers of the table evaluate it:
 *              the adapter's self-test on the device, tests/avt_headless_table.cpp on Linux. Each point names
 *              its expected IEEE-754 single bits, each corner the expected hash of noise3_corner, both taken from
 *              data/probes/t1_noise_bits_1123.py (run data/probes/runs/t1_noise_bits_1123.txt).
 *
 *              WHY A HEADER OF ITS OWN: host/types.hpp and port/types.hpp are included by many own units of the
 *              avt build; these words have one reader in the adapter, the self-test, and are cut out by that
 *              purpose.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * ECS TYPES COMPLIANCE
 *
 * [ ] All constants defined (no magic numbers in code)
 * [ ] Every constant has inline comment (English, explains purpose)
 * [ ] NO enum class (only constexpr uint8_t for enumeration values)
 * [ ] Type aliases defined
 * [ ] InvalidEntityId = UINT32_MAX defined (if needed)
 * [ ] Abbreviations documented
 * [ ] NO structs (structs belong in Components)
 */

#include <cstdint>

namespace ase::adp::godot {

constexpr const char* GODOT_SELFTEST_KEY_NOISE = "noise";      // action: evaluate perlin3 and noise3_corner and compare their bits (T.1)
constexpr const char* GODOT_SELFTEST_KEY_POINTS = "points";    // noise: the points, each [x, y, z, bits] with bits the expected float32 pattern of perlin3; its lattice corners, each [ix, iy, iz, hash], stand under GODOT_SELFTEST_KEY_CORNERS of host/types.hpp
constexpr uint32_t GODOT_NOISE_ROW_FIELDS = 4u;   // fields of one point or corner row: three coordinates and the expected pattern
constexpr uint32_t GODOT_NOISE_FIELD_X = 0u;      // row field: x of the point, ix of the corner
constexpr uint32_t GODOT_NOISE_FIELD_Y = 1u;      // row field: y of the point, iy of the corner
constexpr uint32_t GODOT_NOISE_FIELD_Z = 2u;      // row field: z of the point, iz of the corner
constexpr uint32_t GODOT_NOISE_FIELD_EXPECT = 3u; // row field: the expected float32 bits of perlin3 or the expected hash of noise3_corner

}  // namespace ase::adp::godot
