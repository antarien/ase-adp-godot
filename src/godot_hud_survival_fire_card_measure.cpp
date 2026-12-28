/**
 * ASE GODOT ADAPTER - HUD SURVIVAL FIRE CARD MEASURE
 *
 * @file        godot_hud_survival_fire_card_measure.cpp
 * @brief       Measures the fire card as one flag: the widest member its bar runs over and the depth below its elbow
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 R2.2, R2.4 and R2.5, see godot_hud_survival_fire_card.hpp. The
 *              lines of the card are one group (R2.4): the title, the five stages, the log with its fuel and burn
 *              time, and the row of air, smoke and ash share one width, the width of the widest of them, so every
 *              line ends on the same edge. The depth is how far the card reaches below the elbow's baseline, the
 *              lower bound the keep-out of the stick (UiFlag::clear) takes for the card.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0528
 * @created     2026-11-29
 * @modified    2026-12-28
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_survival_fire_card.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/hud/style/types.hpp>

#include <ase/math/math.hpp>

namespace ase::adp::godot {

double SurvivalFireCard::widest(UiPen& canvas, const ::godot::Transform2D& frame) {
    // the burning stage carries its ring, so the last stage reaches the greater of its glyph and its ring
    const double ring = ::ase::math::max(stage_size_, ring_radius_ + ring_line_ * GODOT_HALF);
    double wide = title_.width(canvas, frame, title_size_);
    wide = ::ase::math::max(wide, stage_dx_ + stage_step_ * static_cast<double>(STAGES - 1) + ring);
    wide = ::ase::math::max(wide, log_w_ + log_line_ * GODOT_HALF);
    wide = ::ase::math::max(wide, fuel_dx_ + fuel_.width(canvas, frame, fuel_size_));
    if (burning_) {
        wide = ::ase::math::max(wide, burn_dx_ + burn_.width(canvas, frame, fuel_size_));
    }
    wide = ::ase::math::max(wide, air_dx_ + air_size_);
    wide = ::ase::math::max(wide, smoke_dx_ + smoke_size_);
    wide = ::ase::math::max(wide, ash_dx_ + ash_size_);
    wide = ::ase::math::max(wide, air_word_dx_ + air_.width(canvas, frame, row_word_size_));
    wide = ::ase::math::max(wide, smoke_word_dx_ + smoke_.width(canvas, frame, row_word_size_));
    wide = ::ase::math::max(wide, ash_word_dx_ + ash_word_.width(canvas, frame, row_word_size_));
    return ::ase::math::max(wide, ash_kg_dx_ + ash_kg_.width(canvas, frame, row_word_size_));
}

double SurvivalFireCard::depth() const {
    const double ring = ::ase::math::max(stage_size_, ring_radius_ + ring_line_ * GODOT_HALF);
    double low = stage_dy_ + ring;
    low = ::ase::math::max(low, log_dy_ + log_top_ + log_h_ + log_line_ * GODOT_HALF);
    low = ::ase::math::max(low, log_dy_ + fuel_dy_);
    if (burning_) {
        low = ::ase::math::max(low, log_dy_ + burn_dy_);
    }
    low = ::ase::math::max(low, log_dy_ + row_glyph_dy_ + ::ase::math::max(air_size_, smoke_size_));
    low = ::ase::math::max(low, log_dy_ + ash_dy_ + ash_size_);
    return ::ase::math::max(low, log_dy_ + row_word_dy_);
}

void SurvivalFireCard::keep_clear(double run, double& dir, double& ey, double& column) const {
    // EXT_2 row 15 (Jan 27.11. 20:30): the flag of the fire keeps 16 lg off the resting stick; the first of keeps_ is
    // the stick's place already grown by that distance, and flag_keep_clear_all keeps leader, bend, bar and card off
    // it: the other side first, then above or below it. Context stands only on free ground (R6, T02, B1111): the
    // chips of the action fan that follow in keeps_ are kept clear the same way
    flag_.clear(keeps_, fire_, run, title_dy_ - title_size_, depth(), dir, ey, column);
}

void SurvivalFireCard::place(double fx, double fy, double run, double elbow_y, double& dir, double& ey,
                             double& column) const {
    dir = flag_.side(fx);
    ey = elbow_y + flag_.squeeze(elbow_y + title_dy_ - title_size_);  // K10: squeezed under the top, never lifted
    column = flag_.fit(flag_.bend(fx, fy, ey, dir), dir, run);
    keep_clear(run, dir, ey, column);
}

}  // namespace ase::adp::godot
