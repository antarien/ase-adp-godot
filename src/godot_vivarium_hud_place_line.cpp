/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES: THE LINE FORMAT
 *
 * @file        godot_vivarium_hud_place_line.cpp
 * @brief       The format of the place lines and drawn lines the view logs for the window acceptance
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD 06.5 and 06.11, EXT_2 U.0: the three formatters of
 *              godot_vivarium_hud_place_line.hpp, cut out of godot_vivarium_hud_place.cpp, which keeps the choice
 *              of the places. A place line carries the rect through the HUD's frame, cut to whole logical pixels;
 *              a drawn line carries the rect as the canvas tallied it, and the corners of a mark's frame rounded.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-11-30
 * @modified    2026-12-01
 * @version     00.00.02.00003 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_hud_place_line.hpp>
#include <ase/adp/godot/hud/debug/types.hpp>
#include <ase/adp/godot/patch/types.hpp>
#include <ase/math/math.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace ase::adp::godot {

namespace {

/** A length in logical pixels to a tenth, `<n>.<n>`: the step the floor of T04 (11.2) is written in. */
std::string tenths(float value) {
    const int64_t count = static_cast<int64_t>(ase::math::round(value * 10.0f));
    return std::to_string(count / 10) + "." + std::to_string(count % 10);
}

}  // namespace

const char* place_part(const DebugLayerHit& act, uint32_t& index) {
    index = UINT32_MAX;
    if (act.handle) {
        return "handle";
    }
    if (act.fold) {
        return "fold";
    }
    if (act.tab != GODOT_HUD_DEBUG_NONE) {
        index = act.tab;
        return "tab";
    }
    if (act.view != GODOT_HUD_DEBUG_NONE) {
        index = act.view;  // GODOT_HUD_DEBUG_VIEW_*: 0 SYSTEM, 1 RSM, 2 STATUS (usecase:101305)
        return "view";
    }
    if (act.button != GODOT_HUD_DEBUG_NONE) {
        index = act.button;
        return "button";
    }
    if (act.jump != GODOT_HUD_DEBUG_NONE) {
        index = act.jump;
        return "jump";
    }
    if (act.step != GODOT_HUD_DEBUG_NONE) {
        index = act.step;
        return "step";
    }
    if (act.go) {
        return "go";
    }
    if (act.now) {
        return "now";
    }
    if (act.field != GODOT_DATE_PART_NONE) {
        index = act.field;  // the GODOT_DATE_PART_* the cell picks
        return "field";
    }
    if (act.key != GODOT_HUD_DEBUG_NONE) {
        index = act.key;
        return "key";
    }
    if (act.clear) {
        return "clear";
    }
    if (act.relief != GODOT_HUD_DEBUG_NONE) {
        index = act.relief;
        return "relief";
    }
    return "none";
}

std::string place_line(const char* part, uint32_t index, const std::string& key, const ::godot::Transform2D& frame,
                       const ::godot::Rect2& rect) {
    const ::godot::Vector2 from = frame.xform(rect.position);
    const ::godot::Vector2 to = frame.xform(rect.position + rect.size);
    std::string line = std::string("debug place part=") + part;
    if (index != UINT32_MAX) {
        line += " index=" + std::to_string(index);
    }
    if (!key.empty()) {
        line += " key=" + key;
    }
    line += " x=" + std::to_string(static_cast<int64_t>(from.x)) + " y=" + std::to_string(static_cast<int64_t>(from.y)) +
            " w=" + std::to_string(static_cast<int64_t>(to.x - from.x)) +
            " h=" + std::to_string(static_cast<int64_t>(to.y - from.y));
    return line;
}

std::string drawn_line(const std::string& layer, uint32_t index, const ::godot::Rect2& rect,
                       const ::godot::Transform2D* frame, float size, float digit,
                       const ::godot::PackedVector2Array* outline) {
    std::string line = "debug drawn layer=" + layer;
    if (index != UINT32_MAX) {
        line += " index=" + std::to_string(index);
    }
    line += " x=" + std::to_string(static_cast<int64_t>(rect.position.x)) +
            " y=" + std::to_string(static_cast<int64_t>(rect.position.y)) +
            " w=" + std::to_string(static_cast<int64_t>(rect.size.x)) +
            " h=" + std::to_string(static_cast<int64_t>(rect.size.y));
    if (frame != nullptr) {
        const ::godot::Vector2 corners[] = {frame->xform(::godot::Vector2(0.0f, 0.0f)),
                                            frame->xform(::godot::Vector2(1.0f, 0.0f)),
                                            frame->xform(::godot::Vector2(1.0f, 1.0f)),
                                            frame->xform(::godot::Vector2(0.0f, 1.0f))};
        const char* names[] = {"a", "b", "c", "d"};
        for (size_t corner = 0; corner < 4; ++corner) {
            line += std::string(" ") + names[corner] + "x=" +
                    std::to_string(static_cast<int64_t>(ase::math::round(corners[corner].x))) + " " + names[corner] +
                    "y=" + std::to_string(static_cast<int64_t>(ase::math::round(corners[corner].y)));
        }
    }
    if (size > 0.0f) {
        // the font size and the drawn height of the line's digit, each to a tenth of a logical pixel
        line += " size=" + tenths(size) + " numeral=" + (digit > 0.0f ? "1" : "0") + " digit=" + tenths(digit);
    }
    if (outline != nullptr && outline->size() > 2) {
        // the convex ink of a hexagonal chip point by point, `outline=x,y;x,y;...` (EXT_2 T02)
        line += " outline=";
        for (int64_t point = 0; point < outline->size(); ++point) {
            const ::godot::Vector2 at = (*outline)[point];
            line += (point == 0 ? "" : ";") + std::to_string(static_cast<int64_t>(ase::math::round(at.x))) + "," +
                    std::to_string(static_cast<int64_t>(ase::math::round(at.y)));
        }
    }
    return line;
}

std::string rate_line(float size, float digit) {
    return "debug rate size=" + tenths(size) + " digit=" + tenths(digit);
}

std::string weather_kind(const std::string& key) {
    // The wind is written as a decimal with no underscore, so the last underscore parts the kind from the wind.
    const size_t cut = key.rfind('_');
    return cut == std::string::npos ? key : key.substr(0, cut);
}

std::string weather_line(bool shown, const std::string& key, std::string& seen, uint32_t& frames) {
    const std::string now = shown ? key : std::string("out");
    if (now == seen) {
        frames += 1u;
        return std::string();
    }
    const std::string line = "debug weather key=" + now + " was=" + (seen.empty() ? std::string("out") : seen) +
                             " held=" + std::to_string(frames);
    seen = now;
    frames = 1u;
    return line;
}

}  // namespace ase::adp::godot
