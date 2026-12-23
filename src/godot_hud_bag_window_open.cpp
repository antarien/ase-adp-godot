/**
 * ASE GODOT ADAPTER - HUD BAG WINDOW OPEN
 *
 * @file        godot_hud_bag_window_open.cpp
 * @brief       BagWindow toggle_pack, toggle_pouch, close_pouch - which window is open and where a further one opens
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.7 and PLAN_ASE_VIVARIUM_LANDSCAPE place correction K9,
 *              dedicated out of godot_hud_bag_window.cpp by purpose: the opening and closing of the pack and the
 *              pouch window. Closing the pack closes the pouch with it. A further open bag opens left beside the open
 *              one, by its own side plus hud_bag_window_gap, at the same top; a finger moves it from there (grab).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0451 (flora.carry.v1), carrier N0448
 * @created     2026-12-09
 * @modified    2026-12-09
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_bag_window.hpp>

namespace ase::adp::godot {

void BagWindow::toggle_pack() {
    pack_open_ = !pack_open_;
    if (!pack_open_) {
        pouch_open_ = false;
    }
}

void BagWindow::toggle_pouch() {
    pouch_open_ = !pouch_open_;
    if (pouch_open_ && pack_open_) {
        pouch_at_ = ::godot::Vector2(pack_at_.x - static_cast<float>(look_.pouch.w + look_.pack.window_gap), pack_at_.y);
    }
}

void BagWindow::close_pouch() {
    pouch_open_ = false;
}

}  // namespace ase::adp::godot
