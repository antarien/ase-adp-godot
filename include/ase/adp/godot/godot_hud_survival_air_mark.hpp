#pragma once

/**
 * ASE GODOT ADAPTER - HUD SURVIVAL AIR MARK
 *
 * @file        godot_hud_survival_air_mark.hpp
 * @brief       The air mark AR TÓXICO in the sky band under the wind, drawn as the survival mockup's air(st)
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, row U06 (mockup VIVARIUM_PHASE_08_SURVIVAL_HUD_V1,
 *              s.html 233, element S6). While the air is worse than normal the mockup draws, in one group fading in
 *              with the view (class fade):
 *
 *                glyph    the smoke glyph hud_survival_fire_glyph_smoke at (glyph_x, glyph_y), size glyph_size,
 *                         stroked at glyph_line in DOMAIN_ALERT
 *                word     survival.air.toxic at (word_x, word_y), size word_size, in DOMAIN_ALERT
 *
 *              Every name above stands for hud_survival_air_<name>. The rating of the air is the owner's:
 *              AtmoSimGasBthSystem of ase-atmosphere publishes ATM_GAS_BTH_STATE, the protocol constant of normal
 *              air stands in hub_constants.json. The mark draws what the frame says; it never asks a port (the bridge
 *              writes the frame, gap N0530 under the carrier N0448).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0528 (survival rows of the inventory), N0530 (survival facets without a value), D2500 (the glyph also
 *              stands while soot of GIS_LOCAL_SOOT hangs in the seat's cell, the facet Rauch), N0593 (the cell's soot
 *              is never carried off by the wind, so the smoke facet stays on once laid), carrier N0448
 * @created     2026-11-20
 * @modified    2026-11-30
 * @version     00.00.22.00022 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_motion.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_path.hpp>
#include <ase/adp/godot/godot_hud_ui_text_class.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <string>
#include <vector>

namespace ase::adp::godot {

/** The rating of the air for the air mark, written by the bridge from the owner's port or the SHA defaults. */
struct SurvivalAirFrame {
    static constexpr const char* GAP_AIR = "N0530";     // the bridge gap: no survival.body.v1 record or no breath on it
    static constexpr const char* GAP_SOOT = "D2500";    // the bridge gap: no port carries GIS_LOCAL_SOOT
    bool toxic = false;  // st.air: the owner rates the air worse than normal, the mark shows
    double soot = 0.0;   // GIS_LOCAL_SOOT of the seat's figure (survival.smoke.v1): kg of soot in the air of its cell; the plume stands above 0
    double smell = 0.0;  // PER_SMELL_SMOKE of the seat's figure (survival.smoke.v1): the share its nose caught in its sphere; the plume stands above 0
    bool opened = false; // a tap on the glyph opened the mark's flag (or "show everything"): the word stands (EXT_2 Anhang A R1)
};

/** The air mark in the sky band. */
class SurvivalAirMark {
public:
    /** Binds every hud_survival_air_* token, the smoke glyph, the alert ink and the word survival.air.toxic. */
    bool bind(const UiTheme& theme, std::string& failed);

    /** The mark of `air` for this frame; false with the reason. */
    bool set(const SurvivalAirFrame& air, std::string& failed);

    /** Draws the mark under `frame`, `elapsed` seconds after the view appeared; `still` holds every motion. */
    void draw(UiPen& canvas, const ::godot::Transform2D& frame, double elapsed, bool still);

    /** Appends the boxes of the glyph and the word as last drawn, a context part a world sign never covers. */
    void places(std::vector<::godot::Rect2>& out) const;

    /** True when `point` (mockup units) lies on the glyph as last drawn: the tap that opens the mark's flag. */
    bool hit(const ::godot::Vector2& point) const;

private:
    const UiTheme* theme_ = nullptr;
    std::vector<::godot::Rect2> drawn_; // the boxes of the mark as last drawn, the glyph first
    UiMotion fade_;                     // hud_anim_fade: the group's fade-in
    UiTextBlock word_;                  // survival.air.toxic
    std::vector<UiSvgOutline> glyph_;   // hud_survival_fire_glyph_smoke: GL.smoke
    ::godot::Color alert_;              // DOMAIN_ALERT: glyph and word
    double glyph_x_ = 0.0;              // hud_survival_air_glyph_x
    double glyph_y_ = 0.0;              // hud_survival_air_row_y + hud_survival_air_glyph_dy: its own row under the band
    double glyph_size_ = 0.0;           // hud_survival_air_glyph_size: k
    double glyph_line_ = 0.0;           // hud_survival_air_glyph_line
    double word_x_ = 0.0;               // hud_survival_air_word_x
    double word_y_ = 0.0;               // hud_survival_air_row_y + hud_survival_air_word_dy: its own row under the band
    double word_size_ = 0.0;            // hud_survival_air_word_size
    bool toxic_ = false;                // st.air of this frame
    bool smoky_ = false;                // the plan's facet Rauch (T.8): soot hangs in the air of the seat's cell this frame
    bool opened_ = false;               // the mark's flag is open this frame: the word AR TÓXICO stands (EXT_2 Anhang A R1)
};

}  // namespace ase::adp::godot
