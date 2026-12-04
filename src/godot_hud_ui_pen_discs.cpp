/**
 * ASE GODOT ADAPTER - HUD PEN DISCS
 *
 * @file        godot_hud_ui_pen_discs.cpp
 * @brief       UiPenDiscs: the kept meshes of the pen's discs and rings, see godot_hud_ui_pen_discs.hpp
 * @description B1754: a mesh per disc and ring size on the rendering server, laid from godot_hud_ui_pen_disc_pure.cpp
 *              on its first ask and freed after GODOT_PEN_DISC_IDLE_FRAMES frames without one.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-04
 * @modified    2026-12-04
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_pen_discs.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_disc_pure.hpp>
#include <ase/adp/godot/pen/types.hpp>

#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>

#include <vector>

namespace ase::adp::godot {

void UiPenDiscs::clear() {
    ::godot::RenderingServer* server = ::godot::RenderingServer::get_singleton();
    if (server != nullptr) {
        for (const auto& entry : kept_) {
            server->free_rid(entry.second.mesh);
        }
    }
    kept_.clear();
}

::godot::RID UiPenDiscs::disc(float radius) {
    return keep(pen_disc_key(radius, -1.0f), radius, -1.0f);
}

::godot::RID UiPenDiscs::ring(float radius, float width) {
    return keep(pen_disc_key(radius, width), radius, width);
}

::godot::RID UiPenDiscs::keep(uint64_t key, float radius, float width) {
    auto found = kept_.find(key);
    if (found != kept_.end()) {
        found->second.asked = frame_;
        return found->second.mesh;
    }
    PenDiscMesh laid;
    if (width < 0.0f) {
        pen_disc_lay(radius, laid);
    } else {
        pen_ring_lay(radius, width, laid);
    }
    // white at the coverage of each corner: the mesh command's modulate brings the circle's colour, as Godot's
    // feather keeps the colour and lowers its alpha to 0 at the outer edge
    ::godot::PackedVector2Array points;
    ::godot::PackedColorArray colors;
    ::godot::PackedInt32Array indices;
    const auto corners = static_cast<int64_t>(laid.corners.size());
    points.resize(corners);
    colors.resize(corners);
    ::godot::Vector2* point = points.ptrw();
    ::godot::Color* color = colors.ptrw();
    for (int64_t index = 0; index < corners; ++index) {
        const PenDiscCorner& corner = laid.corners[static_cast<size_t>(index)];
        point[index] = ::godot::Vector2(corner.x, corner.y);
        color[index] = ::godot::Color(1.0f, 1.0f, 1.0f, corner.alpha);
    }
    indices.resize(static_cast<int64_t>(laid.indices.size()));
    int32_t* index_at = indices.ptrw();
    for (size_t index = 0; index < laid.indices.size(); ++index) {
        index_at[index] = laid.indices[index];
    }
    ::godot::Array arrays;
    arrays.resize(::godot::RenderingServer::ARRAY_MAX);
    arrays[::godot::RenderingServer::ARRAY_VERTEX] = points;
    arrays[::godot::RenderingServer::ARRAY_COLOR] = colors;
    arrays[::godot::RenderingServer::ARRAY_INDEX] = indices;
    ::godot::RenderingServer* server = ::godot::RenderingServer::get_singleton();
    Kept made;
    made.mesh = server->mesh_create();
    server->mesh_add_surface_from_arrays(made.mesh, ::godot::RenderingServer::PRIMITIVE_TRIANGLES, arrays);
    made.asked = frame_;
    kept_.emplace(key, made);
    return made.mesh;
}

void UiPenDiscs::sweep() {
    ++frame_;
    if (frame_ <= GODOT_PEN_DISC_IDLE_FRAMES) {
        return;
    }
    const uint64_t oldest = frame_ - GODOT_PEN_DISC_IDLE_FRAMES;
    ::godot::RenderingServer* server = ::godot::RenderingServer::get_singleton();
    // erase while walking: the iterator past the erased entry stays valid in an unordered_map
    for (auto entry = kept_.begin(); entry != kept_.end();) {
        if (entry->second.asked < oldest) {
            server->free_rid(entry->second.mesh);
            entry = kept_.erase(entry);
        } else {
            ++entry;
        }
    }
}

}  // namespace ase::adp::godot
