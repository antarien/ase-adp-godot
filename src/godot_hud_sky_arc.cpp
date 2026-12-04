/**
 * ASE GODOT ADAPTER - HUD SKY ARC
 *
 * @file        godot_hud_sky_arc.cpp
 * @brief       SkyArc: the sky arc of the top band, see godot_hud_sky_arc.hpp
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT package EXT.6, mockup arcStatic and arcFrame.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-11-25
 * @modified    2026-12-01
 * @version     00.00.27.00030 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_sky_arc.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/godot_vivarium_watch.hpp>
#include <ase/adp/godot/hud/touch/types.hpp>

#include <godot_cpp/classes/time.hpp>

#include <initializer_list>
#include <utility>

namespace ase::adp::godot {

bool SkyArc::bind(const UiTheme& theme, std::string& failed) {
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_arc_hit_x", &hit_x_}, {"hud_arc_hit_y", &hit_y_}, {"hud_arc_hit_w", &hit_w_}, {"hud_arc_hit_h", &hit_h_}}) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    flank_.clear();
    now_ = ArcNowWindow();
    if (!sign_.bind(theme, failed) || !needle_.bind(theme, failed) || !readout_.bind(theme, sign_, failed)) {
        return false;
    }
    for (uint32_t ring = 0u; ring < GODOT_ARC_RINGS; ++ring) {
        if (!fades_[ring].bind(theme, ring, failed) || !rings_[ring].bind(theme, ring, fades_[ring], sign_, failed)) {
            return false;
        }
    }
    return true;
}

bool SkyArc::draw(UiPen& canvas, const ::godot::Transform2D& frame, const SkyArcFrame& now, std::string& failed) {
    // The arc's own CPU time of the frame (E11): from here to the end, the fold and the lines included.
    const uint64_t cpu_begun = thread_cpu_usec();
    std::vector<ArcNowLine> lines;
    arc_now_fold(now_, now, static_cast<uint64_t>(::godot::Time::get_singleton()->get_ticks_usec()), lines);
    note_now(lines);
    cost_ = SkyArcCost{};
    // The highest ring first: the year, the month, the day, as the mockup stacks them.
    for (uint32_t ring = GODOT_ARC_RINGS; ring > 0u; --ring) {
        const uint32_t index = ring - 1u;
        if (!rings_[index].draw(canvas, frame, now.rings[index], now.seq, now.elapsed, now.still, flank_, failed)) {
            canvas.draw_set_transform_matrix(::godot::Transform2D());
            fold_cpu(thread_cpu_usec() - cpu_begun);
            return false;
        }
        cost_.lay_usec += rings_[index].lay_usec();
        cost_.strokes_usec += rings_[index].strokes_usec();
        cost_.signs_usec += rings_[index].signs_usec();
    }
    const uint64_t cpu_rings = thread_cpu_usec();
    needle_.draw(canvas, frame);
    const uint64_t cpu_needle = thread_cpu_usec();
    cost_.needle_usec = cpu_needle - cpu_rings;
    const bool shown = readout_.draw(canvas, frame, now, flank_, failed);
    cost_.readout_usec = thread_cpu_usec() - cpu_needle;
    canvas.draw_set_transform_matrix(::godot::Transform2D());
    fold_cpu(thread_cpu_usec() - cpu_begun);
    return shown;
}

::godot::Rect2 SkyArc::arc_place() const {
    return ::godot::Rect2(static_cast<float>(hit_x_), static_cast<float>(hit_y_), static_cast<float>(hit_w_),
                          static_cast<float>(hit_h_));
}

::godot::Rect2 SkyArc::needle_place() const {
    return needle_.place();
}

const char* SkyArc::hit(const ::godot::Vector2& point) const {
    return arc_place().has_point(point) ? GODOT_HUD_ACT_SKY : nullptr;
}

void SkyArc::fold_cpu(uint64_t cpu_usec) {
    std::vector<ArcNowLine> lines;
    arc_now_cpu(now_, cpu_usec, GODOT_ARC_NOW_WINDOW_USEC, lines);
    note_now(lines);
}

void SkyArc::note_now(const std::vector<ArcNowLine>& lines) {
    // The ring words as the line has always named them, in the order of the slots GODOT_ARC_SLOT_*.
    const char* const rings[GODOT_ARC_RINGS] = {"day", "lun", "year"};
    for (const ArcNowLine& line : lines) {
        std::string text = GODOT_ARC_LINE_NOW;
        for (uint32_t ring = 0u; ring < GODOT_ARC_RINGS; ++ring) {
            text += std::string(" ") + rings[ring] + "=" + hud_decimals(line.last[ring], GODOT_ARC_NOW_DECIMALS);
        }
        text += " seq=" + std::to_string(line.seq) + " t=" + hud_decimals(line.last_t, GODOT_ARC_NOW_DECIMALS) +
                " why=" + line.why + " frames=" + std::to_string(line.frames) +
                " still=" + std::to_string(line.still ? 1 : 0);
        for (uint32_t ring = 0u; ring < GODOT_ARC_RINGS; ++ring) {
            text += std::string(" first_") + rings[ring] + "=" + hud_decimals(line.first[ring], GODOT_ARC_NOW_DECIMALS);
        }
        text += " first_t=" + hud_decimals(line.first_t, GODOT_ARC_NOW_DECIMALS) +
                " gaps=" + std::to_string(line.gaps) +
                " frame_p50_ms=" + hud_decimals(line.frame_p50_ms, GODOT_ARC_MS_DECIMALS) +
                " frame_p95_ms=" + hud_decimals(line.frame_p95_ms, GODOT_ARC_MS_DECIMALS) +
                " frame_max_ms=" + hud_decimals(line.frame_max_ms, GODOT_ARC_MS_DECIMALS) +
                " frame_sum_ms=" + hud_decimals(line.frame_sum_ms, GODOT_ARC_MS_DECIMALS) +
                " cpu_frames=" + std::to_string(line.cpu_frames) +
                " draw_cpu_usec_p50=" + hud_decimals(line.cpu_p50_usec, 0) +
                " draw_cpu_usec_p95=" + hud_decimals(line.cpu_p95_usec, 0) +
                " draw_cpu_usec_max=" + hud_decimals(line.cpu_max_usec, 0);
        for (uint32_t ring = 0u; ring < GODOT_ARC_RINGS; ++ring) {
            const ArcNowSteps& steps = line.steps[ring];
            const std::string name = rings[ring];
            text += " " + name + "_steps=" + std::to_string(steps.count) +
                    " " + name + "_step_min=" + hud_decimals(steps.min, GODOT_ARC_STEP_DECIMALS) +
                    " " + name + "_step_p50=" + hud_decimals(steps.p50, GODOT_ARC_STEP_DECIMALS) +
                    " " + name + "_step_max=" + hud_decimals(steps.max, GODOT_ARC_STEP_DECIMALS) +
                    " " + name + "_still=" + std::to_string(steps.still) +
                    " " + name + "_rewinds=" + std::to_string(steps.rewinds) +
                    " " + name + "_large=" + std::to_string(steps.large);
        }
        flank_.push_back(text);
    }
}

std::vector<std::string> SkyArc::take_flank() {
    std::vector<std::string> out;
    out.swap(flank_);
    return out;
}

}  // namespace ase::adp::godot
