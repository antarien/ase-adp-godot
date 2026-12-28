/**
 * ASE GODOT ADAPTER - HUD FLAG
 *
 * @file        godot_hud_ui_flag.cpp
 * @brief       UiFlag: the bounds of a flag's bar from SHA, the run of the bar from its widest content, and content
 *              wider than the greatest bar broken into lines below each other
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 Anhang A rule R2.2 and R2.6, see godot_hud_ui_flag.hpp. The
 *              arithmetic without a Godot type lives in godot_hud_flag_pure.cpp (flag_run, flag_text_max,
 *              flag_breaks), where the host test calls it.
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

#include <ase/adp/godot/godot_hud_ui_flag.hpp>
#include <ase/adp/godot/godot_hud_flag_pure.hpp>

#include <ase/math/math.hpp>

#include <cstddef>
#include <initializer_list>
#include <utility>

namespace ase::adp::godot {

namespace {

/** Appends `run` to the last word of `words`, opening a first word where there is none. */
void join_word(std::vector<std::vector<HudRun>>& words, bool& open, const HudRun& run) {
    if (!open) {
        words.emplace_back();
        open = true;
    }
    words.back().push_back(run);
}

}  // namespace

bool UiFlag::bind(const UiTheme& theme, std::string& failed) {
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_flag_pad", &pad_},
             {"hud_flag_run_min", &run_min_},
             {"hud_flag_run_max", &run_max_},
             {"hud_flag_room_left", &room_left_},
             {"hud_flag_room_right", &room_right_},
             {"hud_flag_room_top", &room_top_},
             {"hud_flag_room_bottom", &room_bottom_}}) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    return true;
}

double UiFlag::run(double widest) const {
    return flag_run(widest, pad_, run_min_, run_max_);
}

double UiFlag::text_max() const {
    return flag_text_max(pad_, run_max_);
}

void UiFlag::box(double column, double dir, double run, double& left, double& right) const {
    flag_box(column, dir, run, pad_, left, right);
}

double UiFlag::side(double x) const {
    return flag_side(x, room_left_, room_right_);
}

double UiFlag::fit(double column, double dir, double run) const {
    return flag_fit(column, dir, run, room_left_, room_right_);
}

void UiFlag::clear(const std::vector<::godot::Rect2>& keeps, const ::godot::Vector2& anchor, double run, double top_dy,
                   double depth, double& dir, double& ey, double& column) const {
    std::vector<double> edges;
    for (const ::godot::Rect2& keep : keeps) {
        edges.push_back(static_cast<double>(keep.position.x));
        edges.push_back(static_cast<double>(keep.position.y));
        edges.push_back(static_cast<double>(keep.get_end().x));
        edges.push_back(static_cast<double>(keep.get_end().y));
    }
    flag_keep_clear_all(static_cast<double>(anchor.x), static_cast<double>(anchor.y), run, top_dy, depth, edges,
                        room_left_, room_top_, room_right_, room_bottom_, dir, ey, column);
}

double UiFlag::lift(double top, double bottom) const {
    return flag_lift(top, bottom, room_top_, room_bottom_);
}

double UiFlag::squeeze(double top) const {
    return flag_squeeze(top, room_top_);
}

double UiFlag::bend(double ax, double ay, double ey, double dir) const {
    return flag_bend(ax, ay, ey, dir);
}

::godot::PackedVector2Array UiFlag::leader(const ::godot::Vector2& anchor, double ey, double dir, double end) const {
    const double ax = static_cast<double>(anchor.x);
    const double ay = static_cast<double>(anchor.y);
    ::godot::PackedVector2Array points;
    points.push_back(anchor);
    points.push_back(::godot::Vector2(static_cast<float>(bend(ax, ay, ey, dir)), static_cast<float>(ey)));
    points.push_back(::godot::Vector2(static_cast<float>(end), static_cast<float>(ey)));
    return points;
}

bool UiFlag::wrap(UiPen& canvas, const ::godot::Transform2D& frame, UiTextBlock& block,
                  const std::vector<HudRun>& runs, double size, double from,
                  std::vector<std::vector<HudRun>>& lines, double& widest, std::string& failed) const {
    lines.clear();
    widest = 0.0;
    if (!block.set(runs, failed)) {
        return false;
    }
    const double whole = block.width(canvas, frame, size);
    const double limit = ::ase::math::max(text_max() - from, 0.0);
    if (whole <= limit) {
        lines.push_back(runs);
        widest = whole;
        return true;
    }
    // THE WORDS OF THE LINE: a space in a text run ends a word, a run boundary does not; an icon stays in its word.
    std::vector<std::vector<HudRun>> words;
    bool open = false;
    for (const HudRun& run : runs) {
        if (!run.icon.empty()) {
            join_word(words, open, run);
            continue;
        }
        std::size_t from = 0;
        while (from <= run.text.size()) {
            const std::size_t space = run.text.find(' ', from);
            const std::size_t to = space == std::string::npos ? run.text.size() : space;
            if (to > from) {
                join_word(words, open, HudRun{run.text.substr(from, to - from), std::string()});
            }
            if (space == std::string::npos) {
                break;
            }
            open = false;
            from = space + 1;
        }
    }
    std::vector<double> word_w;
    for (const std::vector<HudRun>& word : words) {
        if (!block.set(word, failed)) {
            return false;
        }
        word_w.push_back(block.width(canvas, frame, size));
    }
    const std::vector<HudRun> space_run{HudRun{" ", std::string()}};
    if (!block.set(space_run, failed)) {
        return false;
    }
    const double space_w = block.width(canvas, frame, size);
    const std::vector<std::size_t> starts = flag_breaks(word_w, space_w, limit);
    for (std::size_t line = 0; line < starts.size(); ++line) {
        const std::size_t end = line + 1 < starts.size() ? starts[line + 1] : words.size();
        std::vector<HudRun> joined;
        double wide = 0.0;
        for (std::size_t word = starts[line]; word < end; ++word) {
            if (word > starts[line]) {
                joined.push_back(space_run.front());
                wide += space_w;
            }
            joined.insert(joined.end(), words[word].begin(), words[word].end());
            wide += word_w[word];
        }
        lines.push_back(joined);
        widest = ::ase::math::max(widest, wide);
    }
    return true;
}

bool UiFlag::rows(UiPen& canvas, const ::godot::Transform2D& frame, UiTextBlock& face,
                  const std::vector<HudRun>& runs, double size, double from, std::vector<UiTextBlock>& rows,
                  double& widest, std::string& failed) const {
    std::vector<std::vector<HudRun>> lines;
    double wide = 0.0;
    if (!wrap(canvas, frame, face, runs, size, from, lines, wide, failed)) {
        return false;
    }
    if (rows.size() != lines.size()) {
        rows.assign(lines.size(), face);
    }
    for (std::size_t line = 0; line < lines.size(); ++line) {
        if (!rows[line].set(lines[line], failed)) {
            return false;
        }
    }
    widest = ::ase::math::max(widest, from + wide);
    return true;
}

}  // namespace ase::adp::godot
