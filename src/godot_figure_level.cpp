/**
 * ASE GODOT ADAPTER - FIGURE LEVEL IMPLEMENTATION
 *
 * @file        godot_figure_level.cpp
 * @brief       Reads the detail level from a mesh name, marks and shows the meshes, stands the file on its soles
 * @description See godot_figure_level.hpp. The level a mesh carries stands as meta on the mesh under the name of
 *              godot_figure_node.hpp, so the figure queries read it with the same name; the mark, the band of a
 *              level in the name and the count of levels stand here, since only this unit reads them.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101588 - move player figure over ground
 * @actor       SS/PC
 * @created     2026-11-30
 * @modified    2026-12-03
 * @version     00.00.27.00029 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_figure_level.hpp>
#include <ase/adp/godot/godot_figure_node.hpp>
#include <ase/adp/godot/scene/types.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/aabb.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <cstdint>

namespace ase::adp::godot {

namespace {

/** THE LEVELS OF THE FIGURE FILE. Only this unit reads them from the names, so they stand here, not in types.hpp. */
constexpr const char* kFigureLodMark = "_lod";  // a mesh name carries its level as _lod<k>_ (villager_body_lod0_Tunic)
constexpr int64_t kFigureLodDigitAt = 4;        // characters from the start of the mark to the digit of the level
constexpr int32_t kFigureLodLevels = 4;         // detail levels of the figure file, 0 the finest
constexpr double kFigureDistMin = 1.0e-3;       // camera closer than this (metres) draws level 0

/** The detail level a node name carries as _lod<k>_, -1 when it carries none. */
int32_t level_of_name(const ::godot::String& name) {
    const int64_t at = name.find(kFigureLodMark);
    const int64_t digit_at = at + kFigureLodDigitAt;
    if (at < 0 || digit_at + 1 >= name.length()) {
        return -1;
    }
    const int32_t level = static_cast<int32_t>(name[digit_at]) - static_cast<int32_t>('0');
    if (level < 0 || level >= kFigureLodLevels || name[digit_at + 1] != '_') {
        return -1;
    }
    return level;
}

/** The walk of figure_mark_levels: `inherited` is the level of the nearest named ancestor, `frame` its transform. */
void mark_below(::godot::Node* node, int32_t inherited, const ::godot::Transform3D& frame, double& bottom,
                double& top) {
    const int32_t own = level_of_name(::godot::String(node->get_name()));
    const int32_t level = own >= 0 ? own : inherited;
    ::godot::Transform3D here = frame;
    if (auto* spatial = ::godot::Object::cast_to<::godot::Node3D>(node)) {
        here = frame * spatial->get_transform();
    }
    if (auto* mesh = ::godot::Object::cast_to<::godot::MeshInstance3D>(node); mesh != nullptr && level >= 0) {
        mesh->set_meta(kFigureMetaLevel, level);
        if (level == 0) {
            const ::godot::AABB box = here.xform(mesh->get_aabb());
            bottom = ase::math::min(bottom, static_cast<double>(box.position.y));
            top = ase::math::max(top, static_cast<double>(box.position.y + box.size.y));
        }
    }
    for (int32_t i = 0; i < node->get_child_count(); ++i) {
        mark_below(node->get_child(i), level, here, bottom, top);
    }
}

}  // namespace

void figure_mark_levels(::godot::Node* model, double& bottom, double& top) {
    if (model == nullptr) {
        return;
    }
    mark_below(model, -1, ::godot::Transform3D(), bottom, top);
}

void figure_stand_on_soles(::godot::Node* model, double bottom) {
    // THE SOLE LIES IN THE BODY ORIGIN (PLAN_ASE_VIVARIUM_PHASE_11_TERR P.2): the place of the body port is the
    // foot point ase-physics stands on the ground, so the file is moved down by the lower edge of its level-0
    // meshes. The turn of the file is about y and leaves that edge where it is; the eye and the radius of the
    // figure are measured against the same edge, so moving the file changes neither. No number is set by hand,
    // and the adapter neither lifts nor lowers the figure (G-8, VIS_ASE_EMERGENCE A4.2). The edge is narrowed to
    // float on purpose: Godot holds a node place as floats, and a figure's edge in metres keeps far more there
    // than the millimetre a sole shows.
    if (auto* spatial = ::godot::Object::cast_to<::godot::Node3D>(model)) {
        const ::godot::Vector3 place = spatial->get_position();
        spatial->set_position(::godot::Vector3(place.x, place.y - static_cast<float>(bottom), place.z));
    }
}

void figure_show_level(::godot::Node* node, int32_t level) {
    if (node == nullptr) {
        return;
    }
    if (auto* mesh = ::godot::Object::cast_to<::godot::MeshInstance3D>(node); mesh != nullptr &&
                                                                              mesh->has_meta(kFigureMetaLevel)) {
        mesh->set_visible(static_cast<int32_t>(mesh->get_meta(kFigureMetaLevel)) == level);
    }
    for (int32_t i = 0; i < node->get_child_count(); ++i) {
        figure_show_level(node->get_child(i), level);
    }
}

int32_t figure_level_for(const ::godot::Camera3D* eye, double height, double distance, const VivariumFigureView& figure) {
    if (eye == nullptr || distance < kFigureDistMin) {
        return 0;
    }
    const float half_fov = static_cast<float>(eye->get_fov()) * ase::math::PI / 360.0f;
    const double share = height / (2.0 * distance * static_cast<double>(ase::math::tan(half_fov)));
    if (share > figure.lod_near) {
        return 0;
    }
    if (share > figure.lod_mid) {
        return 1;
    }
    return share > figure.lod_far ? 2 : 3;
}

void figure_draw_levels(::godot::Node3D* scene, const std::vector<VivariumFigureView>& figures, double look_lift) {
    // THE LEVEL FOLLOWS WHAT THE CAMERA SHOWS (register F1712): eye and body both stand where this frame draws them.
    // Chosen inside fill_figures, before the camera was aimed, the distance ran from the eye of the frame before to
    // the port's record, a fixed step ahead of the drawn body; every such step moved the level for one frame and
    // back (window walk 2026-12-03: every level other than 1 returned within 50 ms), a mesh swap and a line each.
    ::godot::Node3D* holder = scene == nullptr ? nullptr : figure_child_of<::godot::Node3D>(scene, kFigureHolder);
    if (holder == nullptr) {
        return;
    }
    const ::godot::Camera3D* eye = figure_child_of<::godot::Camera3D>(scene, GODOT_PLANT_CAMERA);
    const ::godot::Vector3 lift(0.0f, static_cast<float>(look_lift), 0.0f);
    for (const VivariumFigureView& figure : figures) {
        ::godot::Node3D* body = figure_child_of<::godot::Node3D>(holder, figure_node_name(figure.object_id));
        if (body == nullptr || !body->has_meta(kFigureMetaHeight)) {
            continue;  // a figure without a measured place waits unseen (fill_figures) and has no level to draw
        }
        const double height = static_cast<double>(body->get_meta(kFigureMetaHeight));
        const double distance =
            eye == nullptr ? 0.0
                           : static_cast<double>(eye->get_global_position().distance_to(body->get_global_position() + lift));
        const int32_t level = figure_level_for(eye, height, distance, figure);
        body->set_meta(kFigureMetaLevelDrawn, level);  // the level line of the view reads it per change (07-G)
        figure_show_level(body, level);
    }
}

}  // namespace ase::adp::godot
