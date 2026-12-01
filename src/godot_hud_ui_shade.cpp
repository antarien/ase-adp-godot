/**
 * ASE GODOT ADAPTER - HUD UI SHADE
 *
 * @file        godot_hud_ui_shade.cpp
 * @brief       One shader of the HUD on a canvas item of its own, a child of the pen's item, fed triangles in screen pixels
 * @description PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 5, see godot_hud_ui_shade.hpp. The child item is created at the first
 *              lay, under the pen's canvas item, with the part's material; a later lay under another item hangs it
 *              there. The RenderingServer frees the item when the shade goes.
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

#include <ase/adp/godot/godot_hud_ui_shade.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_cover.hpp>

#include <godot_cpp/classes/rendering_server.hpp>

namespace ase::adp::godot {

UiShade::~UiShade() {
    ::godot::RenderingServer* server = ::godot::RenderingServer::get_singleton();
    if (server != nullptr && item_.is_valid()) {
        server->free_rid(item_);
    }
}

void UiShade::bind(const ::godot::Ref<::godot::ShaderMaterial>& material) {
    if (material_ == material) {
        return;  // the part hands its material every frame: the item keeps it while it stays the same
    }
    material_ = material;
    ::godot::RenderingServer* server = ::godot::RenderingServer::get_singleton();
    if (server != nullptr && item_.is_valid()) {
        server->canvas_item_set_material(item_, material_.is_valid() ? material_->get_rid() : ::godot::RID());
    }
}

bool UiShade::ready() const {
    return material_.is_valid();
}

const ::godot::Ref<::godot::ShaderMaterial>& UiShade::material() const {
    return material_;
}

void UiShade::clear() {
    ::godot::RenderingServer* server = ::godot::RenderingServer::get_singleton();
    if (server != nullptr && item_.is_valid()) {
        server->canvas_item_clear(item_);
    }
}

void UiShade::lay(UiPen& canvas, const ::godot::Transform2D& frame, const ::godot::PackedInt32Array& indices,
                  const ::godot::PackedVector2Array& points, const ::godot::PackedColorArray& colors,
                  const ::godot::PackedVector2Array& uvs) {
    ::godot::RenderingServer* server = ::godot::RenderingServer::get_singleton();
    if (server == nullptr || !material_.is_valid() || indices.is_empty() || points.is_empty()) {
        return;
    }
    const ::godot::RID parent = canvas.get_canvas_item();
    if (!item_.is_valid()) {
        item_ = server->canvas_item_create();
        server->canvas_item_set_material(item_, material_->get_rid());
    }
    if (parent_ != parent) {
        server->canvas_item_set_parent(item_, parent);
        parent_ = parent;
    }
    // The triangles lie in screen pixels: the child under the inverse of screen(), as ui_stroke sets the pen's item.
    const ::godot::Transform2D screen = canvas.screen();
    canvas.draw_set_transform_matrix(screen.affine_inverse());
    canvas.cover(points);  // the shape's reach joins the debug view's tally of this layer (EXT_2 U.0, T02)
    canvas.draw_set_transform_matrix(frame);
    server->canvas_item_add_set_transform(item_, screen.affine_inverse());
    server->canvas_item_add_triangle_array(item_, indices, points, colors, uvs);
}

}  // namespace ase::adp::godot
