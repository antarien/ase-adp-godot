/**
 * ASE ADAPTER TESTS - THE SHADE RULE OF THE BARS AND RINGS WITHOUT GODOT
 *
 * @file        test_godot_hud_ui_shade.cpp
 * @design      DSGN_067
 * @brief       Pins when the activity bars and the skill rings draw through their shader and when flat (D2782)
 * @description Host test ase-adp-godot-shaderule-test. PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rule R1 and run T02: the
 *              shaded bars and rings lie above every shape of the pen, so each part that comes and goes over them
 *              turns them flat: the open pack, the open pouch, a drag, a standing toast, the debug view, each one
 *              alone (hud_shade_covered, as VivariumHud::compose calls it). With none of them they draw through
 *              hud_rsm_bar.gdshader and hud_rsm_ring.gdshader, but only with their UiShade handed over and their
 *              ShaderMaterial bound; a missing shade or an unbound material draws flat (hud_shade_wanted, as
 *              ActivityBars::draw and SkillRings::draw call it).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    D2782
 * @created     2026-12-03
 * @modified    2026-12-03
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_ui_shade_rule.hpp>

namespace ase::adp::godot {

TEST_CASE("EXT_2 R1 and D2782: nothing over the bars and rings, they draw through their shader") {
    const bool covered = hud_shade_covered(false, false, false, false, false);
    CHECK_FALSE(covered);
    CHECK(hud_shade_wanted(true, true, covered));
}

TEST_CASE("EXT_2 R1 and D2782: each covering part alone turns the bars and rings flat") {
    CHECK(hud_shade_covered(true, false, false, false, false));  // the open pack of the bag window
    CHECK(hud_shade_covered(false, true, false, false, false));  // the open pouch
    CHECK(hud_shade_covered(false, false, true, false, false));  // a drag
    CHECK(hud_shade_covered(false, false, false, true, false));  // a toast while it stands
    CHECK(hud_shade_covered(false, false, false, false, true));  // the debug view
    CHECK_FALSE(hud_shade_wanted(true, true, true));             // covered: flat through the pen
}

TEST_CASE("EXT_2 R1 and D2782: without the shade or its bound material the parts draw flat") {
    CHECK_FALSE(hud_shade_wanted(false, true, false));  // no UiShade handed over
    CHECK_FALSE(hud_shade_wanted(true, false, false));  // the shader did not load, the material is unbound
    CHECK_FALSE(hud_shade_wanted(false, false, false));
}

}  // namespace ase::adp::godot
