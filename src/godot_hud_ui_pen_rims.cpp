/**
 * ASE GODOT ADAPTER - HUD PEN RIMS
 *
 * @file        godot_hud_ui_pen_rims.cpp
 * @brief       UiPenRims: the kept drawn-in pieces of the pen's opaque polygons, see godot_hud_ui_pen_rims.hpp
 * @description B1754: one rim per outline and inset, laid by Geometry2D::offset_polygon on its first ask and gone
 *              after GODOT_PEN_RIM_IDLE_FRAMES HUD draws without one. The key is FNV-1a 64 over every coordinate of the
 *              corners and the inset, each counted in steps of 1 / GODOT_PEN_RIM_STEPS_PX; a hit compares the corners
 *              themselves, and a key two outlines share lays the newer.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-04
 * @modified    2026-12-04
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_pen_rims.hpp>
#include <ase/adp/godot/pen/types.hpp>

#include <ase/math/math.hpp>
#include <ase/math/scalar.hpp>

#include <godot_cpp/classes/geometry2d.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/vector2.hpp>

namespace ase::adp::godot {

namespace {

/** `hash` carried on by one coordinate in steps of 1 / GODOT_PEN_RIM_STEPS_PX (FNV-1a 64 over counted values). */
uint64_t fold(uint64_t hash, float value) {
    const int64_t steps = static_cast<int64_t>(ase::math::round(value * GODOT_PEN_RIM_STEPS_PX));
    return (hash ^ static_cast<uint64_t>(steps)) * GODOT_PEN_RIM_HASH_PRIME;
}

/** The key of the outline `drawn` drawn in by `inset`: every corner's x and y, then the inset. */
uint64_t rim_key(const ::godot::PackedVector2Array& drawn, float inset) {
    uint64_t hash = GODOT_PEN_RIM_HASH_BASIS;
    const ::godot::Vector2* corner = drawn.ptr();
    for (int64_t index = 0; index < drawn.size(); ++index) {
        hash = fold(fold(hash, corner[index].x), corner[index].y);
    }
    return fold(hash, inset);
}

/** Whether `kept` and `drawn` hold the same corners in the same order, read through one pointer each. */
bool same_corners(const ::godot::PackedVector2Array& kept, const ::godot::PackedVector2Array& drawn) {
    const int64_t count = drawn.size();
    if (kept.size() != count) {
        return false;
    }
    const ::godot::Vector2* left = kept.ptr();
    const ::godot::Vector2* right = drawn.ptr();
    for (int64_t index = 0; index < count; ++index) {
        if (left[index] != right[index]) {
            return false;
        }
    }
    return true;
}

/** The rim of `drawn` drawn in by `inset`, as fill_rimmed laid it in every draw before it was kept. */
void lay_rim(const ::godot::PackedVector2Array& drawn, float inset, UiPenRim& out) {
    out.pieces.clear();
    out.runs.clear();
    const ::godot::TypedArray<::godot::PackedVector2Array> pieces =
        ::godot::Geometry2D::get_singleton()->offset_polygon(drawn, -inset, ::godot::Geometry2D::JOIN_MITER);
    out.whole = pieces.is_empty();
    for (int64_t index = 0; index < pieces.size(); ++index) {
        const ::godot::PackedVector2Array piece = pieces[index];
        if (piece.size() < 3) {
            continue;
        }
        ::godot::PackedVector2Array run = piece;
        run.push_back(piece[0]);
        out.pieces.push_back(piece);
        out.runs.push_back(run);
    }
}

}  // namespace

const UiPenRim& UiPenRims::rim(const ::godot::PackedVector2Array& drawn, float inset) {
    Kept& kept = kept_[rim_key(drawn, inset)];
    kept.asked = frame_;
    if (!kept.drawn.is_empty() && kept.inset == inset && same_corners(kept.drawn, drawn)) {
        return kept.rim;
    }
    kept.drawn = drawn;
    kept.inset = inset;
    lay_rim(drawn, inset, kept.rim);
    return kept.rim;
}

void UiPenRims::sweep() {
    ++frame_;
    // A rim last asked GODOT_PEN_RIM_IDLE_FRAMES draws ago or earlier goes: of an outline that moves in every draw
    // the rim of the draw before stays, and with the fill of this draw at most GODOT_PEN_RIM_IDLE_FRAMES stand.
    // erase while walking: the iterator past the erased entry stays valid in an unordered_map
    for (auto entry = kept_.begin(); entry != kept_.end();) {
        if (entry->second.asked + GODOT_PEN_RIM_IDLE_FRAMES <= frame_) {
            entry = kept_.erase(entry);
        } else {
            ++entry;
        }
    }
}

void UiPenRims::clear() {
    kept_.clear();
}

}  // namespace ase::adp::godot
