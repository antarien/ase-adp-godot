#pragma once

/**
 * ASE GODOT ADAPTER - THE BAR OF A FLAG, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_flag_pure.hpp
 * @brief       How long the bar of a flag runs: as long as its widest measured line plus the inner margin on both sides,
 *              never shorter than the least bar and never longer than the greatest, callable by the host test
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 Anhang A rule R2.2 (Jan 27.11.2026): the length of a flag's bar is
 *              the widest measured text or content of the flag (UiTextBlock::width) plus twice the inner margin of 8 lg,
 *              at least 96 lg and at most 45 % of the picture's width (324 lg); content that is wider breaks into lines
 *              below each other. R2.6 replaces the fixed runs of the flags (hud_sign_run first) by this measure. The
 *              three bounds are SHA tokens (hud_flag_pad, hud_flag_run_min, hud_flag_run_max), read by each flag.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

namespace ase::adp::godot {

/**
 * The run of a flag's bar in theme units: the widest measured line plus `pad` on both sides, held between `run_min`
 * and `run_max`. A widest line below 0 counts as none, so an empty flag still carries the least bar.
 */
double flag_run(double widest, double pad, double run_min, double run_max);

}  // namespace ase::adp::godot
