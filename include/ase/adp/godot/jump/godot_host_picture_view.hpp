#pragma once

/**
 * ASE GODOT ADAPTER - HOST PICTURE VIEW
 *
 * @file        godot_host_picture_view.hpp
 * @brief       The picture points of one patch as the last snapshot showed them: the measured shoot height and the
 *              game hours ase-phytomer answered for the two picture heights of the birch run
 * @description The copy GodotHostResourceManager keeps per patch object id of three values the height jump of the debug
 *              mode reads (operator order 2026-12-09 14:16, register F1958): shoot_m from the patch record, young_at_h
 *              and half_at_h from the forecast record. A view of its own and never a field of VivariumPatchView: the
 *              patch view reaches more units than the header ratchet takes (WRFL_ASE_TIER_WIPE), and only the jump
 *              reads these three. A value its record did not carry stays NaN.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066, DSGN_046
 * @category    ecs/module
 * @usecase     usecase:101120 - clock the growth cycle
 * @actor       Growth Clock Controller (GROWCLOCON)
 * @register    F1958
 * @created     2026-12-09
 * @modified    2026-12-09
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

namespace ase::adp::godot {

/** The picture points of one patch - a copy, never a reference into the App. */
struct VivariumPictureView {
    double shoot_m = 0.0;     // height of the shoot above its stem base, metres, as ase-phytomer measured it (patch record shoot_m), NaN unmeasured
    double young_at_h = 0.0;  // game hour the stem reaches PLT_CONST_HGT_YOUNG_M (forecast record young_at_h): 0 already there, negative growing days lacked, NaN not answered yet
    double half_at_h = 0.0;   // the same for PLT_CONST_HGT_HALF_M (forecast record half_at_h)
};

}  // namespace ase::adp::godot
