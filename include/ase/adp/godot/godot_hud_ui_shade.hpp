#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI SHADE
 *
 * @file        godot_hud_ui_shade.hpp
 * @brief       One shader of the HUD on a canvas item of its own, a child of the pen's item, fed triangles in screen pixels
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 5 (usecase:101305 show skill progress). A Godot material belongs to a
 *              canvas item, never to a single draw command, and the HUD draws every shape through one UiPen onto one
 *              item. A part that wants its own look (the activity bars with hud_rsm_bar.gdshader, the skill rings with
 *              hud_rsm_ring.gdshader) therefore lays its triangles onto a UiShade: an item of the RenderingServer whose
 *              parent is the pen's item and whose material is the part's ShaderMaterial. A child draws after its
 *              parent, so the shaded triangles stand above what the pen drew this frame.
 *              WHO HOLDS AND CLEARS. The view holds one shade per shader (VivariumHudState) and hands it to the part
 *              through the part's frame; the part binds its material every frame (bind keeps the item's material while
 *              it stays the same) and lays its triangles. A child keeps its commands while the parent is cleared, so
 *              the view clears the item at the start of each frame and again before a start screen or a failure panel
 *              takes the surface; a part that draws nothing in a frame leaves an empty item, never last frame's shape.
 *              WHERE A VERTEX STANDS. lay() takes the points in screen pixels, as ui_stroke lays its mesh: the item is
 *              set to the inverse of the pen's screen(), and the points join the debug view's tally through the pen
 *              (cover, EXT_2 U.0, T02). Every vertex carries a colour and a UV; what they mean is the contract of the
 *              shader file, written in its head.
 *              Without a material (the shader file did not load, load_plant_shader logs it) ready() is false and
 *              the part draws its flat form through the pen instead.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @category    render/pipeline/stage
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/transform2d.hpp>

namespace ase::adp::godot {

/** One HUD shader on a child canvas item of the pen's item. */
class UiShade {
public:
    UiShade() = default;
    ~UiShade();
    UiShade(const UiShade&) = delete;
    UiShade& operator=(const UiShade&) = delete;

    /** The material the item draws with, kept while the same one comes again; a null reference leaves it not ready. */
    void bind(const ::godot::Ref<::godot::ShaderMaterial>& material);

    /** The material is bound: the part lays its triangles here, else it draws its flat form through the pen. */
    bool ready() const;

    /** The material bound last. */
    const ::godot::Ref<::godot::ShaderMaterial>& material() const;

    /** Drops every triangle laid since the last clear; the view calls it at the start of each frame. */
    void clear();

    /**
     * Triangles `indices` over `points` in screen pixels, each point with its colour and UV, onto the item under the
     * pen's canvas item. The points join the pen's tally of this layer; the pen's own transform is set back to `frame`.
     */
    void lay(UiPen& canvas, const ::godot::Transform2D& frame, const ::godot::PackedInt32Array& indices,
             const ::godot::PackedVector2Array& points, const ::godot::PackedColorArray& colors,
             const ::godot::PackedVector2Array& uvs);

private:
    ::godot::Ref<::godot::ShaderMaterial> material_;  // the part's ShaderMaterial, null while the shader is absent
    ::godot::RID item_;                               // the child canvas item, created at the first lay
    ::godot::RID parent_;                             // the pen's canvas item the child hangs under
};

}  // namespace ase::adp::godot
