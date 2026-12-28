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
 * @modified    2026-12-28
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstddef>
#include <vector>

namespace ase::adp::godot {

/**
 * The run of a flag's bar in theme units: the widest measured line plus `pad` on both sides, held between `run_min`
 * and `run_max`. A widest line below 0 counts as none, so an empty flag still carries the least bar.
 */
double flag_run(double widest, double pad, double run_min, double run_max);

/** The widest a line of a flag may run before it breaks: the greatest bar less the inner margin on both sides. */
double flag_text_max(double pad, double run_max);

/**
 * The text box of a flag whose bar runs `run` from `column` towards `dir` (+1 right, -1 left), inset by `pad` on both
 * sides (R2.2, R2.3): every line starts at `left`, and every bar or underline of the flag ends at `right`, so the flag
 * is a rectangle with a flush edge on whichever side it opens.
 */
void flag_box(double column, double dir, double run, double pad, double& left, double& right);

/**
 * The side a flag opens to from its anchor at `x` (R2.5): +1 when the room to the region's right edge `right` is at
 * least the room to its left edge `left`, else -1.
 */
double flag_side(double x, double left, double right);

/**
 * The column of a bar of `run` towards `dir`, moved back from `column` just far enough that the bar ends inside
 * [left, right] (R2.5, R3): a flag never reaches over a region edge. A bar wider than the region starts at the edge
 * it opens from.
 */
double flag_fit(double column, double dir, double run, double left, double right);

/**
 * The square of the length of the part of the segment from (`x0`, `y0`) to (`x1`, `y1`) that runs inside the
 * rectangle [left, right] x [top, bottom] (Liang-Barsky clipping; the square orders lengths alike and needs no root);
 * 0 for a segment that misses it or only touches its edge or a corner.
 */
double flag_segment_inside(double x0, double y0, double x1, double y1, double left, double top, double right,
                           double bottom);

/**
 * True when the segment from (`x0`, `y0`) to (`x1`, `y1`) runs through the inside of the rectangle [left, right] x
 * [top, bottom] (flag_segment_inside above 0); a segment that only touches its edge or a corner does not.
 */
bool flag_segment_meets(double x0, double y0, double x1, double y1, double left, double top, double right,
                        double bottom);

/**
 * The place of a whole flag that must not cover the place keep [keep_left, keep_right] x [keep_top, keep_bottom]
 * (EXT_2 row 15: the fire flag keeps 16 lg off the resting stick, keep already grown by that distance). The flag is
 * what UiFlag draws (R2.1): the leader from its anchor (`ax`, `ay`) at 45° to the bend at the bar's height `ey`, the
 * bar from the bend to the far end of `run`, and the card from `ey + top_dy` to `ey + depth` over the bar, its
 * column fitted into the region at the bend. The flag stands as it is when no part of it meets keep; else it takes,
 * in this order, the other side at the same height, then above or below keep (the shorter way first, either side)
 * inside the region [room_left, room_right] x [room_top, room_bottom], the first place where no part meets keep.
 * From an anchor where every 45° slant crosses keep (inside keep, or beneath it with no room for a card below the
 * anchor) no such place exists; then bar and card still miss keep, and of those places the one whose slant runs the
 * shortest way through keep is taken. `dir`, `ey` and `column` come back as placed; nothing fits, they keep the flag
 * as given.
 */
void flag_keep_clear(double ax, double ay, double run, double top_dy, double depth, double keep_left, double keep_top,
                     double keep_right, double keep_bottom, double room_left, double room_top, double room_right,
                     double room_bottom, double& dir, double& ey, double& column);

/**
 * flag_keep_clear over several places at once (EXT_2 R6, T02: the fire flag keeps off the resting stick and off every
 * chip of the action fan): `keeps` holds four values per place, left, top, right and bottom; a place without area
 * counts as none. A part of the flag meets the set when it meets one of them. The heights tried are the flag's own,
 * then above and below each place, nearest to the flag's own first (above before below at the same distance), each
 * on the same side first and then the other; of the places where bar and card miss all of them and every slant
 * crosses one, the one whose slants run the shortest way through them in sum is taken. One place gives exactly
 * flag_keep_clear.
 */
void flag_keep_clear_all(double ax, double ay, double run, double top_dy, double depth, const std::vector<double>& keeps,
                         double room_left, double room_top, double room_right, double room_bottom, double& dir,
                         double& ey, double& column);

/**
 * How far a flag reaching from `top` down to `bottom` moves down (positive) or up (negative) so it never reaches
 * over the region's top edge `room_top` or bottom edge `room_bottom` (R2.5, R3); a flag taller than the region keeps
 * its top at the top edge.
 */
double flag_lift(double top, double bottom, double room_top, double room_bottom);

/**
 * How far the elbow of a flag whose top stands at `top` moves down so the flag ends under the region's free top edge
 * `room_top` (PLAN_ASE_VIVARIUM_LANDSCAPE K10, Jan 09.12. 14:44): the line is bounded from above only and squeezed,
 * never scaled; flag, text and glyphs keep their size, and nothing lifts a flag upwards. Zero when the flag stands
 * under the edge.
 */
double flag_squeeze(double top, double room_top);

/**
 * The x of the bend of a flag's leader line (R2.1): the line leaves its anchor at (`ax`, `ay`) towards `dir` and turns
 * at 45° into the bar, so the bend lies as far to the side as the bar's height `ey` lies above or below the anchor.
 */
double flag_bend(double ax, double ay, double ey, double dir);

/**
 * Where the lines of a flag break (R2.2: content wider than the greatest bar is set in lines below each other): the
 * index of the first word of every line, greedy from the first word on. `word_w` is the measured width of each word,
 * `space_w` the width of the space between two words, `text_max` the widest a line may run (flag_text_max). A word
 * wider than `text_max` stands alone on its line. No word gives no line.
 */
std::vector<std::size_t> flag_breaks(const std::vector<double>& word_w, double space_w, double text_max);

}  // namespace ase::adp::godot
