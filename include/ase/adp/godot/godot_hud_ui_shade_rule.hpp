#pragma once

/**
 * ASE GODOT ADAPTER - HUD SHADE RULE
 *
 * @file        godot_hud_ui_shade_rule.hpp
 * @brief       Whether the activity bars and the skill rings draw through their shader or flat through the pen
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rule R1 and run T02, register item D2782. The shaded bars and
 *              rings lie on a child item above every shape of the pen (UiShade), so a part that comes and goes and
 *              is drawn after them would stand under them in the picture: the bag window (pack or pouch), a drag, a
 *              toast while it stands and the debug view. While one of them stands both draw flat through the pen,
 *              in the order of the layers (VivariumHud::compose writes the verdict into ActivityBarsFrame::flat and
 *              SkillRingsFrame::flat). A part draws through its shader only when its UiShade is handed over, its
 *              ShaderMaterial bound and nothing stands over it (ActivityBars::draw, SkillRings::draw).
 *
 *              THE RULE WITHOUT A GODOT TYPE. Both verdicts are plain truth values, so the host tests hold them
 *              against every covering part without a canvas, a material or the RenderingServer.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-03
 * @modified    2026-12-03
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

namespace ase::adp::godot {

/** True while a part drawn after the shaded bars and rings stands over them: the open pack or pouch of the bag
 *  window, a drag, a toast while it stands, the debug view. A toast covers only while it stands, never because one
 *  was posted once (run bars_20261201-161100 drew every bar flat for the rest of the session after one toast). */
inline bool hud_shade_covered(bool pack_open, bool pouch_open, bool dragging, bool toast_standing, bool debug_on) {
    return pack_open || pouch_open || dragging || toast_standing || debug_on;
}

/** True when a part draws through its shader: its UiShade is handed over, its ShaderMaterial is bound and nothing
 *  stands over it; else it draws flat through the pen. */
inline bool hud_shade_wanted(bool has_shade, bool material_bound, bool flat) {
    return has_shade && material_bound && !flat;
}

}  // namespace ase::adp::godot
