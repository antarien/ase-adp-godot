#pragma once

/**
 * ASE GODOT ADAPTER - THE MATERIAL STATE OF THE GROUND AS THE PORT ptg.ground.matl.v1 SHOWED IT
 *
 * @file        godot_host_matl_view.hpp
 * @brief       VivariumMatlView - one square on the ground per owner, with its rust share, humus tint and ore tint
 * @description PLAN_ASE_AMAS UC-AMAS-29, AC-AVT-ADP-GODOT-0043. ase-render-data files the material state of every
 *              owner as a row HUB_RND_MATL (HUB_RND_MATL_RUST, HUB_RND_MATL_HUMUS, HUB_RND_MATL_ORE, and for an owner
 *              on the ground its square HUB_RND_MATL_X, _Z, _HALF). The drawing reads no hub: ase-pl-ptg files one
 *              record per row on ptg.ground.matl.v1 (keys x, z, half, rust, humus, ore). The adapter keeps those
 *              records as they came and hands them to the ground shader as its parameters; it computes none of them.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    render/pipeline/stage
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-12-09
 * @modified    2026-12-11
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** One owner of the material state that lies on the ground: its square and its three tints, each 0..1. */
struct VivariumMatlSpot {
    uint32_t owner = 0u;  // object id of the record = the owner of the material state
    double x = 0.0;       // centre of the square, metres east (HUB_RND_MATL_X)
    double z = 0.0;       // centre of the square, metres north (HUB_RND_MATL_Z)
    double half = 0.0;    // half side of the square, metres, above 0 (HUB_RND_MATL_HALF)
    double rust = 0.0;    // rust share 0..1 (HUB_RND_MATL_RUST)
    double humus = 0.0;   // humus tint 0..1 (HUB_RND_MATL_HUMUS)
    double ore = 0.0;     // ore tint 0..1 (HUB_RND_MATL_ORE)
};

/** The material state as ptg.ground.matl.v1 showed it in the last snapshot. */
struct VivariumMatlView {
    bool known = false;                   // the port was offered in the last snapshot
    std::vector<VivariumMatlSpot> spots;  // the owners on the ground, in port order
};

}  // namespace ase::adp::godot
