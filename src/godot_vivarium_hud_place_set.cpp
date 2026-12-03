/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES: THE SET AS ITS CHANGES
 *
 * @file        godot_vivarium_hud_place_set.cpp
 * @brief       A place set written as the lines that came and went since the set before
 * @description PLAN_ASE_VIVARIUM_PHASE_13_LOG, register B1448: place_change_notes of
 *              godot_vivarium_hud_place_set.hpp. The place lines of the set before stand first in the noted text,
 *              one per row; each line now is matched once against one of them, so a line that stands twice is held
 *              twice or came once more. The end line names the size of the whole set, so a reader that knows the set
 *              before rebuilds the set now without a line lost.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-12-01
 * @modified    2026-12-03
 * @version     00.00.02.00008 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_hud_place_set.hpp>

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

/** The place a line names: its text before ` x=`, empty where the line carries no rect. */
std::string place_of(const std::string& line) {
    const size_t at = line.find(" x=");
    return at == std::string::npos ? std::string() : line.substr(0, at);
}

/** The integer behind `name` in `line` (` x=`, ` y=`, ` w=`, ` h=`); false where it is missing. */
bool place_field(const std::string& line, const char* name, int64_t& value) {
    const size_t at = line.find(name);
    if (at == std::string::npos) {
        return false;
    }
    const char* from = line.c_str() + at + std::char_traits<char>::length(name);
    char* end = nullptr;
    value = static_cast<int64_t>(std::strtoll(from, &end, 10));
    return end != from;
}

/** The place lines of `text`, one per row, up to the first row without the place prefix. */
std::vector<std::string> place_rows(const std::string& text) {
    const std::string prefix = "debug place part=";
    std::vector<std::string> rows;
    size_t cut = 0;
    while (cut < text.size() && text.compare(cut, prefix.size(), prefix) == 0) {
        const size_t stop = text.find('\n', cut);
        const size_t end = stop == std::string::npos ? text.size() : stop;
        rows.push_back(text.substr(cut, end - cut));
        cut = stop == std::string::npos ? text.size() : stop + 1;
    }
    return rows;
}

/** The one row of `rows` naming `place`; empty where none or more than one does. */
std::string sole_row(const std::vector<std::string>& rows, const std::string& place) {
    std::string found;
    uint32_t count = 0;
    for (const std::string& row : rows) {
        if (place_of(row) == place) {
            found = row;
            count += 1u;
        }
    }
    return count == 1u ? found : std::string();
}

/** The row of `rows` naming `place`; rows.size() where none or more than one does. */
size_t sole_index(const std::vector<std::string>& rows, const std::string& place) {
    size_t found = rows.size();
    uint32_t count = 0;
    for (size_t row = 0; row < rows.size(); ++row) {
        if (place_of(rows[row]) == place) {
            found = row;
            count += 1u;
        }
    }
    return count == 1u ? found : rows.size();
}

/** Whether the inner half of the told span (`told_from` over `told_size`, from a quarter to three quarters of it)
 *  lies on the span from `from` over `size`, both ends included; counted in quarters, so no division rounds a pixel
 *  away. A told span of no size is its own point. */
bool on_span(int64_t told_from, int64_t told_size, int64_t from, int64_t size) {
    const int64_t told_low = told_size < 0 ? told_from + told_size : told_from;
    const int64_t told_len = told_size < 0 ? -told_size : told_size;
    const int64_t low = size < 0 ? from + size : from;
    const int64_t high = size < 0 ? from : from + size;
    return 4 * low <= 4 * told_low + told_len && 4 * told_low + 3 * told_len <= 4 * high;
}

/** Whether `now` is near the told place `told`, so the told line still serves its reader.
 *  THE PLACE: the reader (vivarium_figure_acceptance.py, figure_free_point, called by Figure._comb_open under
 *  Figure.open_focus) taps the centre of the told place, or where a drawn place covers the centre the nearest free
 *  point of a grid over the inner half of the told box. Every such tap hits while the inner half of the told place
 *  lies on the place as it stands now, on both axes (F1720); a place of unchanged size may so move a quarter of its
 *  size, a place that grew more, one that shrank less. The told middle alone is no bound: at a covered centre the
 *  tap lands up to a quarter of the size beside it.
 *  THE SIZE: width and height may change by less than 1/kPlaceSettleShare of the smaller of the told and the present
 *  size; a size that did not change is always near. A chain line 1 px wide has a share of 0, and the strict compare
 *  alone made even its unchanged width far, so every frame of the growing SINAIS rail was told as gone, came and end
 *  (register F1676: 45 came and 43 gone rail lines in the window run gdunit_20261203-052015). */
bool place_near(const std::string& told, const std::string& now) {
    int64_t tx = 0, ty = 0, tw = 0, th = 0, nx = 0, ny = 0, nw = 0, nh = 0;
    if (!place_field(told, " x=", tx) || !place_field(told, " y=", ty) || !place_field(told, " w=", tw) ||
        !place_field(told, " h=", th) || !place_field(now, " x=", nx) || !place_field(now, " y=", ny) ||
        !place_field(now, " w=", nw) || !place_field(now, " h=", nh)) {
        return false;
    }
    if (!on_span(tx, tw, nx, nw) || !on_span(ty, th, ny, nh)) {
        return false;  // a tap the reader may lay in the told place misses the place as it stands
    }
    const int64_t told_w = std::llabs(tw);
    const int64_t told_h = std::llabs(th);
    const int64_t now_w = std::llabs(nw);
    const int64_t now_h = std::llabs(nh);
    const int64_t bound_w = (now_w < told_w ? now_w : told_w) / kPlaceSettleShare;
    const int64_t bound_h = (now_h < told_h ? now_h : told_h) / kPlaceSettleShare;
    const auto near = [](int64_t changed, int64_t bound) { return changed == 0 || changed < bound; };
    return near(std::llabs(nw - tw), bound_w) && near(std::llabs(nh - th), bound_h);
}

}  // namespace

bool place_on_surface(double surface_x, double surface_y, double surface_w, double surface_h, double x, double y,
                      double w, double h) {
    // the far edges of the surface; a place of no size (a knee, a ring number) counts where its point lies on it
    const double right = surface_x + surface_w;
    const double bottom = surface_y + surface_h;
    if (w <= 0.0 || h <= 0.0) {
        return x >= surface_x && x <= right && y >= surface_y && y <= bottom;
    }
    return x < right && x + w > surface_x && y < bottom && y + h > surface_y;
}

uint32_t place_settle(const std::string& told, std::string& seen, std::vector<double>& since, double now,
                      std::vector<std::string>& lines) {
    const std::vector<std::string> told_rows = place_rows(told);
    const std::vector<std::string> seen_rows = place_rows(seen);
    // Per line as placed now: the clock at which it was placed first - kept from the frame before while the line
    // stands unchanged there, this frame where it moved, came or the frame before held it more than once
    std::vector<double> placed_since(lines.size(), now);
    seen.clear();
    for (size_t at = 0; at < lines.size(); ++at) {
        seen += lines[at];
        seen += '\n';
        const size_t before = sole_index(seen_rows, place_of(lines[at]));
        const bool stood = before < seen_rows.size() && before < since.size() && seen_rows[before] == lines[at];
        placed_since[at] = stood ? since[before] : now;
    }
    uint32_t held = 0;
    for (size_t at = 0; at < lines.size(); ++at) {
        std::string& line = lines[at];
        const std::string place = place_of(line);
        if (place.empty() || sole_row(lines, place) != line) {
            continue;  // no rect, or the place stands more than once now: told as it is
        }
        const std::string told_row = sole_row(told_rows, place);
        if (told_row.empty() || told_row == line || now - placed_since[at] >= kPlaceRestS) {
            continue;  // new, unchanged, or at rest at this place for kPlaceRestS: told as it is (F1689)
        }
        if (place_near(told_row, line)) {
            line = told_row;
            held += 1u;
        }
    }
    // The clocks of this frame are the ones the next frame reads beside `seen`: kept only locally, every place was
    // placed "now" in every frame and none ever came to rest (B1833).
    since = placed_since;
    return held;
}

bool place_change_notes(const std::string& before, const std::vector<std::string>& lines, const std::string& after,
                        std::vector<std::string>& notes) {
    uint32_t drift = 0;
    return place_change_notes(before, lines, after, notes, drift);
}

bool place_change_notes(const std::string& before, const std::vector<std::string>& lines, const std::string& after,
                        std::vector<std::string>& notes, uint32_t& drift) {
    // The rest of the text before begins at the first row without the place prefix (the rate, the drawn lines, the
    // unplaced brook).
    const std::string prefix = "debug place part=";
    std::vector<std::string> old_lines;
    size_t cut = 0;
    while (cut < before.size() && before.compare(cut, prefix.size(), prefix) == 0) {
        const size_t stop = before.find('\n', cut);
        const size_t end = stop == std::string::npos ? before.size() : stop;
        old_lines.push_back(before.substr(cut, end - cut));
        cut = stop == std::string::npos ? before.size() : stop + 1;
    }
    std::vector<bool> kept(old_lines.size(), false);
    std::vector<bool> came(lines.size(), true);
    size_t held = 0;
    for (size_t now = 0; now < lines.size(); ++now) {
        for (size_t old = 0; old < old_lines.size(); ++old) {
            if (!kept[old] && old_lines[old] == lines[now]) {
                kept[old] = true;
                came[now] = false;
                held += 1;
                break;
            }
        }
    }
    if (held != lines.size() || held != old_lines.size()) {
        size_t gone = 0;
        for (size_t old = 0; old < old_lines.size(); ++old) {
            if (!kept[old]) {
                notes.push_back("debug place gone part=" + old_lines[old].substr(prefix.size()));
                gone += 1;
            }
        }
        for (size_t now = 0; now < lines.size(); ++now) {
            if (came[now]) {
                notes.push_back(lines[now]);
            }
        }
        notes.push_back("debug place end count=" + std::to_string(lines.size()) + " came=" +
                        std::to_string(lines.size() - held) + " gone=" + std::to_string(gone) +
                        " held=" + std::to_string(held) +
                        (drift > 0u ? " drift=" + std::to_string(drift) : std::string()));
        drift = 0u;  // told in this end line
    }
    return before.compare(cut, std::string::npos, after) != 0;
}

}  // namespace ase::adp::godot
