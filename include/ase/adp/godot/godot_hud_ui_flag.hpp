#pragma once

/**
 * ASE GODOT ADAPTER - HUD FLAG
 *
 * @file        godot_hud_ui_flag.hpp
 * @brief       The one unit every flag of the HUD measures and breaks its lines with: the bounds of its bar from SHA,
 *              the run of the bar from its widest content, content wider than the greatest bar in lines below each other
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 Anhang A rule R2 (Jan 27.11.2026). R2.6 names one shared unit
 *              UiFlag in place of the fixed runs of the sign flag, the select flag, the fire card, the rest card and
 *              the warmth scale. This unit holds the measure:
 *
 *              BOUNDS. hud_flag_pad (inner margin on each side of the widest line, 8 lg), hud_flag_run_min (the least
 *              bar, 96 lg) and hud_flag_run_max (the greatest bar, 45 % of the picture, 324 lg), read from SHA.
 *
 *              RUN. run(widest): the widest measured line or content plus the margin on both sides, held between the
 *              bounds (flag_run, godot_hud_flag_pure.cpp).
 *
 *              BREAK. wrap(): a line whose measured width stays within the greatest bar less both margins
 *              (flag_text_max) stays one line; a wider one is cut into its words at the spaces of its text runs, every
 *              word measured on the face it is drawn with, and set in lines below each other where flag_breaks breaks.
 *              An icon run belongs to the word it stands in.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-29
 * @modified    2026-12-28
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_text_class.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/vector2.hpp>

#include <string>
#include <vector>

namespace ase::adp::godot {

/** The measure of a flag: its bounds, the run of its bar and the lines its content breaks into. */
class UiFlag {
public:
    /**
     * Binds hud_flag_pad, hud_flag_run_min, hud_flag_run_max and the region's edges hud_flag_room_left,
     * hud_flag_room_right, hud_flag_room_top and hud_flag_room_bottom; false with the missing name in `failed`.
     */
    bool bind(const UiTheme& theme, std::string& failed);

    /** The side the flag opens to from its anchor at `x`: the one with more room inside the region (R2.5). */
    double side(double x) const;

    /** The column of a bar of `run` towards `dir`, moved back from `column` so the bar never leaves the region. */
    double fit(double column, double dir, double run) const;

    /**
     * Places the whole flag anchored at `anchor` off every place in `keeps` inside the region (flag_keep_clear_all,
     * EXT_2 row 15 and R6): leader, bend, bar of `run` and the card from `ey + top_dy` to `ey + depth`; the other side
     * first, then above or below the places; `dir`, `ey` and `column` come back as placed.
     */
    void clear(const std::vector<::godot::Rect2>& keeps, const ::godot::Vector2& anchor, double run, double top_dy,
               double depth, double& dir, double& ey, double& column) const;

    /** How far a flag from `top` to `bottom` moves vertically so it stays between the region's top and bottom. */
    double lift(double top, double bottom) const;

    /** How far the elbow of a flag whose top stands at `top` moves down so it ends under the region's top (K10). */
    double squeeze(double top) const;

    /** The x of the leader line's bend from the anchor at (`ax`, `ay`) to the bar's height `ey` towards `dir`: 45° (R2.1). */
    double bend(double ax, double ay, double ey, double dir) const;

    /**
     * The leader line and the bar of a flag (R2.1): from `anchor` up or down at 45° to the bend at the bar's height
     * `ey` (bend()), then the bar along `ey` to `end`, the flag's flush edge or where its own bar such as a scale takes
     * over. The three points anchor, bend, bar end; the flag draws them with its own pen and draw-in.
     */
    ::godot::PackedVector2Array leader(const ::godot::Vector2& anchor, double ey, double dir, double end) const;

    /** The run of the bar for the flag's widest content (R2.2). */
    double run(double widest) const;

    /** The widest a line may run before it breaks: the greatest bar less the margin on both sides. */
    double text_max() const;

    /** The text box of a bar of `run` from `column` towards `dir`: lines start at `left`, bars end at `right` (R2.3). */
    void box(double column, double dir, double run, double& left, double& right) const;

    /**
     * Breaks `runs` into `lines` no wider than text_max() less `from`, the distance the line starts from the column
     * (0 for a line at the column, more for a word beside a chip), each word measured in `block` at `size` under
     * `frame` on `canvas`: the block of the face the line is drawn with, whose runs this call leaves changed. The
     * widest line set goes into `widest`. False with the reason in `failed`.
     */
    bool wrap(UiPen& canvas, const ::godot::Transform2D& frame, UiTextBlock& block, const std::vector<HudRun>& runs,
              double size, double from, std::vector<std::vector<HudRun>>& lines, double& widest,
              std::string& failed) const;

    /**
     * Breaks `runs` as wrap() does and sets one block of `rows` per line; every row takes the face, spacing and case
     * `face` was bound with. Only a change in the count of lines binds the rows anew; UiTextBlock::set keeps a row's
     * shaped glyphs while that row's own text and icons stay, and shapes every changed row anew. `from` plus the widest
     * line raises `widest`. False with the reason in `failed`.
     */
    bool rows(UiPen& canvas, const ::godot::Transform2D& frame, UiTextBlock& face, const std::vector<HudRun>& runs,
              double size, double from, std::vector<UiTextBlock>& rows, double& widest, std::string& failed) const;

private:
    double pad_ = 0.0;      // hud_flag_pad
    double run_min_ = 0.0;  // hud_flag_run_min
    double run_max_ = 0.0;  // hud_flag_run_max
    double room_left_ = 0.0;   // hud_flag_room_left: the left edge of the world region (R3)
    double room_right_ = 0.0;  // hud_flag_room_right: the right edge of the world region (R3)
    double room_top_ = 0.0;    // hud_flag_room_top: the top edge of the world region (R3)
    double room_bottom_ = 0.0; // hud_flag_room_bottom: the bottom edge of the world region (R3)
};

}  // namespace ase::adp::godot
