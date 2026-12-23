/**
 * ASE GODOT ADAPTER - START EFFECT
 *
 * @file        godot_start_effect.cpp
 * @brief       StartEffect - the canvas item of one shader over a picture of the start screen
 * @description Described in godot_start_effect.hpp. The RenderingServer frees the item when the effect goes.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    render/pipeline/stage
 * @usecase     usecase:101019 - start the client window
 * @actor       Vivarium Steward (VIVARIUSTE)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_plant_shader.hpp>
#include <ase/adp/godot/godot_start_effect.hpp>

#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/shader.hpp>

namespace ase::adp::godot {

StartEffect::~StartEffect() {
    ::godot::RenderingServer* server = ::godot::RenderingServer::get_singleton();
    if (server != nullptr && item_.is_valid()) {
        server->free_rid(item_);
    }
}

void StartEffect::bind(const char* path) {
    material_.unref();
    const ::godot::Ref<::godot::Shader> shader = load_plant_shader(path);
    if (shader.is_valid()) {
        material_.instantiate();
        material_->set_shader(shader);
    }
}

void StartEffect::set(const char* name, const ::godot::Variant& value) {
    if (material_.is_valid()) {
        material_->set_shader_parameter(name, value);
    }
}

void StartEffect::lay(::godot::CanvasItem& canvas, const ::godot::Transform2D& frame,
                      const ::godot::Ref<::godot::Texture2D>& picture, const ::godot::Rect2& part) {
    ::godot::RenderingServer* server = ::godot::RenderingServer::get_singleton();
    if (server == nullptr || material_.is_null() || picture.is_null()) {
        return;
    }
    if (!item_.is_valid()) {
        item_ = server->canvas_item_create();
    }
    const ::godot::RID parent = canvas.get_canvas_item();
    if (parent_ != parent) {
        server->canvas_item_set_parent(item_, parent);
        parent_ = parent;
    }
    server->canvas_item_set_material(item_, material_->get_rid());
    server->canvas_item_add_set_transform(item_, frame);
    server->canvas_item_add_texture_rect_region(item_, part, picture->get_rid(), part);
}

void StartEffect::clear() {
    ::godot::RenderingServer* server = ::godot::RenderingServer::get_singleton();
    if (server != nullptr && item_.is_valid()) {
        server->canvas_item_clear(item_);
    }
}

}  // namespace ase::adp::godot
