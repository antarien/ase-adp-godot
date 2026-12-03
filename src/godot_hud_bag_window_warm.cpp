/**
 * ASE GODOT ADAPTER - HUD BAG WINDOW WARM
 *
 * @file        godot_hud_bag_window_warm.cpp
 * @brief       Readies the faces of the pack and pouch windows a budget a frame before a window first opens
 * @description Register entry P0777, see godot_hud_bag_window.hpp (ready, bind_warm) and godot_hud_ui_text_line.hpp
 *              (warm). Cut from godot_hud_bag_window.cpp by purpose: that source binds, draws and hits the windows,
 *              this one readies their texts while the inventory layer is not drawn, so the first frame that opens
 *              the pack or the pouch rasters no glyph of its title, load, mouth, counts or condition.
 *
 *              ONE PASS A RASTER. UiTextBlock keeps one readying pass and begins it anew at another raster; the
 *              windows draw the title face at two sizes and the data face at three, so a block readying each size in
 *              turn would begin anew every frame and never finish. The first size of a face is readied by the block
 *              that draws it (title_, data_), every further size by a block of its own that readies it and never
 *              draws (pouch_title_warm_, mouth_warm_, pouch_load_warm_); the text server holds a glyph per face and
 *              size, so the block that draws finds it rastered.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    P0777
 * @created     2026-12-03
 * @modified    2026-12-03
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_bag_window.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>

#include <initializer_list>
#include <utility>

namespace ase::adp::godot {

bool BagWindow::bind_warm(const UiTheme& theme, std::string& failed) {
    return pouch_title_warm_.bind_title(theme, failed) && mouth_warm_.bind_data(theme, failed) &&
           pouch_load_warm_.bind_data(theme, failed);
}

void BagWindow::ready(const UiPen& canvas, const ::godot::Transform2D& frame, int64_t& budget) {
    // THE ORDER IS THE ORDER OF SHOWING: the pack opens first, with its title and load, its mouth from a higher
    // level; the pouch opens from inside the pack. Each line takes one slice of the frame's one budget, and what it
    // leaves goes to the next, so the windows never ready more than the frame's budget.
    for (const std::pair<UiTextBlock*, double>& line : std::initializer_list<std::pair<UiTextBlock*, double>>{
             {&title_, look_.pack.title_size},
             {&data_, look_.pack.load_size},
             {&mouth_warm_, look_.pack.mouth_size},
             {&pouch_title_warm_, look_.pouch.title_size},
             {&pouch_load_warm_, look_.pouch.load_size}}) {
        line.first->warm(canvas, frame, line.second, budget);
    }
    // the things in a window carry their count and their condition in the data face (BagContents)
    pack_contents_.ready(canvas, frame, budget);
    pouch_contents_.ready(canvas, frame, budget);
}

}  // namespace ase::adp::godot
