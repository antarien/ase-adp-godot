#pragma once

/**
 * ASE GODOT ADAPTER - HUD SURVIVAL WATER MARK
 *
 * @file        godot_hud_survival_water_mark.hpp
 * @brief       The water marks in the world at the brook: the drop at each place water is filled, or ÁGUA TURVA while
 *              the figure is poisoned, in the forms of the mockup's water(st)
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD section survival, row U08 (mockup VIVARIUM_PHASE_08_SURVIVAL_HUD_V1,
 *              s.html 236, element S8), placed by PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 13f and 133 (U.7, Jan
 *              27.11. 19:11): a water mark never stands fixed on the screen but in the world near water, several
 *              along a brook about every hud_survival_water_spacing_m metres; it names where a figure fills or draws
 *              water. The bridge lays the places (SurvivalWaterFrame::places, projected into mockup units each
 *              frame); the mark draws one of two forms at every place:
 *
 *                calm     the drop hud_survival_glyph_thirst at the place, size drop_size, stroked at
 *                         hud_survival_glyph_line in OVERLAY_INK_FAINT (--hud3), outside any fade
 *                poison   in one group fading in with the view (class fade): the same drop at size poison_size in
 *                         DOMAIN_ALERT with the cross hud_rail_state_poison_mark stroked at
 *                         hud_rail_state_poison_mark_line (GL.poison), and survival.water.murky at the place moved
 *                         by (word_dx, word_dy), size word_size, in DOMAIN_ALERT
 *
 *              Every name above without a prefix stands for hud_survival_water_<name>. The form follows the sign
 *              poison of the figure (st.sign.includes('poison')): the mark reads SurvivalBodyFrame::poisoned, the
 *              same state the rail SINAIS draws (TAG_MTB_POISONED of ase-metabolism), so the poison state has one
 *              place in the frame and the mark never asks a port.
 *
 *              THE COLOUR OF A MARK IS THE WATER AT ITS PLACE, AND ITS FILL WHAT THE FIGURE'S SKILL RECOGNISES OF IT
 *              (row 13f, s.html 84 S8 "Tropfen rein oder belastet"). What the water carries is the owners': ase-hydro
 *              files algae, rot and salt per current cell, ase-signature the hue the eye sees of it (curr_hue_deg,
 *              CAUSA_ASE_SIGNATURE "The hue of water per cell"), laid on water.quality.v1 and joined onto each cell by
 *              GodotHostResourceManager. The bridge gives every place the hue of its nearest current cell that
 *              answered one, the rule the brook's own water draws by (hue_of_water); the calm drop then stands in
 *              DOMAIN_WATER turned to that hue with its own saturation and value, as plant_water.gdshader turns the
 *              water, and in OVERLAY_INK_FAINT where no cell answered. Whether that water is fit to drink no owner
 *              grades yet (N0639: ase-metabolism computes no effect of rot in drunk water). How much of the water the
 *              figure recognizes follows its skill (PLAN_ASE_VIVARIUM_RSM_HUD_EXT Z8): the perception stage ase-skill
 *              files on flora.skill.v1 (SurvivalWaterFrame::level) picks the row hud_survival_water_known_<stage> of
 *              SHA (water_known_share), empty at stage I, half at II, full at III; the mark computes no skill.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0528 (survival rows of the inventory), N0530 (survival facets without a value), N0592 (the toadstool
 *              carries no gustatory signature yet, so no meal sets TAG_MTB_POISONED and the poison form has no case),
 *              N0639 (no owner grades brook water fit or unfit to drink), carrier N0448
 * @created     2026-11-20
 * @modified    2026-12-01
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_survival_body_rail.hpp>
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

/** One water mark of this frame: where it stands and the hue of the water there. */
struct SurvivalWaterPlace {
    ::godot::Vector2 centre;  // the mark's centre in mockup units, projected this frame
    bool hued = false;        // the nearest current cell answered a hue on water.quality.v1
    double turn = 0.0;        // that hue over a turn of the colour circle (curr_hue_deg / GODOT_WATER_HUE_TURN_DEG)
    double known = 0.0;       // the share of the water's grade the figure recognizes by its skill, 0 empty to 1 full (EXT_2 13f, N0639)
};

/** The places of the water marks of this frame, written by the water bridge. */
struct SurvivalWaterFrame {
    static constexpr const char* GAP_GRADE = "N0639";  // the bridge gap: no owner grades the water fit or unfit to drink
    std::vector<SurvivalWaterPlace> places;             // every mark of this frame
    bool opened = false;                                 // a tap on a drop opened the marks' flag (or "show everything"): the word stands (EXT_2 Anhang A R1)
    uint32_t level = 0;                                  // the perception stage of the seat's figure as the HUD resolved it from flora.skill.v1 (Z8)
};

/** The water marks in the world. */
class SurvivalWaterMark {
public:
    /** Binds every hud_survival_water_* token, the drop and the cross, both inks and the word survival.water.murky. */
    bool bind(const UiTheme& theme, std::string& failed);

    /** The form of the marks for the figure's `body` and their places in `water` of this frame; false with the reason. */
    bool set(const SurvivalBodyFrame& body, const SurvivalWaterFrame& water, std::string& failed);

    /** Draws every mark under `frame`, `elapsed` seconds after the view appeared; `still` holds every motion. */
    void draw(UiPen& canvas, const ::godot::Transform2D& frame, double elapsed, bool still);

    /** Appends the boxes of every drop and word as last drawn at the brook, a context part a world sign never covers. */
    void places(std::vector<::godot::Rect2>& out) const;

    /** True when `point` (mockup units) lies on a drop as last drawn: the tap that opens the marks' flag. */
    bool hit(const ::godot::Vector2& point) const;

private:
    const UiTheme* theme_ = nullptr;
    std::vector<::godot::Rect2> drawn_;     // the boxes of the marks as last drawn
    UiMotion fade_;                         // hud_anim_fade: the poison group's fade-in
    UiTextBlock word_;                      // survival.water.murky
    std::vector<UiSvgOutline> drop_;        // hud_survival_glyph_thirst: GL.thirst
    std::vector<UiSvgOutline> cross_;       // hud_rail_state_poison_mark: the cross of GL.poison
    std::vector<SurvivalWaterPlace> places_;  // the marks of this frame
    std::vector<double> known_;             // hud_survival_water_known_<stage> from stage 1 on: the drop's fill per perception stage (Z8)
    ::godot::Color faint_;                  // OVERLAY_INK_FAINT (--hud3): the calm drop where no cell answered a hue
    ::godot::Color water_;                  // DOMAIN_WATER: the calm drop, turned to the hue of the water at its place
    ::godot::Color alert_;                  // DOMAIN_ALERT: the poisoned drop, its cross and the word
    double drop_size_ = 0.0;                // hud_survival_water_drop_size: k of the calm drop
    double poison_size_ = 0.0;              // hud_survival_water_poison_size: k of GL.poison
    double drop_line_ = 0.0;                // hud_survival_glyph_line: the drop's stroke
    double cross_line_ = 0.0;               // hud_rail_state_poison_mark_line: the cross's stroke
    double word_dx_ = 0.0;                  // hud_survival_water_word_dx: the word's start right of the drop
    double word_dy_ = 0.0;                  // hud_survival_water_word_dy: the word's baseline under the drop's centre
    double word_size_ = 0.0;                // hud_survival_water_word_size
    bool poisoned_ = false;                 // st.sign.includes('poison') of this frame
    bool opened_ = false;                   // the marks' flag is open this frame: the word ÁGUA TURVA stands (EXT_2 Anhang A R1)
};

}  // namespace ase::adp::godot
