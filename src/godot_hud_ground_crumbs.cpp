/**
 * ASE GODOT ADAPTER - HUD GROUND CRUMBS
 *
 * @file        godot_hud_ground_crumbs.cpp
 * @brief       The broken-up soil where a loosen verb or the weather loosened the ground, as a layer of the ground
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD row N08, see godot_hud_ground_crumbs.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    render/pipeline/stage
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @register    N0456 (flora.patch.v1 loose: the bridge lays the grid), carrier N0448
 * @created     2026-11-12
 * @modified    2026-12-02
 * @version     00.02.33.00134 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ground_crumbs.hpp>
#include <ase/adp/godot/host/types.hpp>

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector4.hpp>

#include <initializer_list>
#include <utility>

namespace ase::adp::godot {

bool GroundCrumbs::bind(const UiTheme& theme, std::string& failed) {
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_crumb_floor", &floor_},
             {"hud_crumb_edge", &edge_},
             {"hud_crumb_patch_m", &patch_m_},
             {"hud_crumb_warp_m", &warp_m_},
             {"hud_crumb_fine_m", &fine_m_},
             {"hud_crumb_lit_r", &lit_r_},
             {"hud_crumb_lit_g", &lit_g_},
             {"hud_crumb_lit_b", &lit_b_},
             {"hud_crumb_dark_r", &dark_r_},
             {"hud_crumb_dark_g", &dark_g_},
             {"hud_crumb_dark_b", &dark_b_},
             {"hud_crumb_alpha", &alpha_},
             {"hud_crumb_alpha_loose", &alpha_loose_}}) {
        if (!theme.measure(slot.first, *slot.second)) {
            failed = slot.first;
            return false;
        }
    }
    // the shader divides the world place by the three lengths and fades the patch in over the edge
    for (const std::pair<const char*, double>& length : std::initializer_list<std::pair<const char*, double>>{
             {"hud_crumb_edge: above 0", edge_},
             {"hud_crumb_patch_m: above 0", patch_m_},
             {"hud_crumb_warp_m: above 0", warp_m_},
             {"hud_crumb_fine_m: above 0", fine_m_}}) {
        if (!(length.second > 0.0)) {
            failed = length.first;
            return false;
        }
    }
    return true;
}

void GroundCrumbs::paint(const GroundCrumbsFrame& now) const {
    ::godot::RenderingServer* server = ::godot::RenderingServer::get_singleton();
    if (server == nullptr) {
        return;
    }
    const bool known = now.loose != nullptr && now.columns > 0 && now.rows > 0 && now.step_x_m > 0.0 &&
                       now.step_z_m > 0.0 && static_cast<int64_t>(now.loose->size()) == now.columns * now.rows;
    if (!known) {
        server->global_shader_parameter_set(GODOT_GROUND_LOOSE_SOIL, ::godot::Color(0.0f, 0.0f, 0.0f, 0.0f));
        return;
    }
    // one float per point, as Image::FORMAT_RF stores it, row by row from the south-west point
    const int64_t points = now.columns * now.rows;
    const int64_t float_bytes = 4;
    ::godot::PackedByteArray bytes;
    bytes.resize(points * float_bytes);
    int64_t loosened = 0;
    for (int64_t point = 0; point < points; ++point) {
        const double share = (*now.loose)[static_cast<size_t>(point)];
        bytes.encode_float(point * float_bytes, share);
        loosened += share > floor_ ? 1 : 0;
    }
    // the texture is written anew only when a share or the size moved; a texture of the same size is updated in place
    const ::godot::PackedByteArray held_bytes =
        server->get_meta(GODOT_GROUND_LOOSE_BYTES_META, ::godot::PackedByteArray());
    if (held_bytes != bytes) {
        const ::godot::Ref<::godot::Image> image =
            ::godot::Image::create_from_data(static_cast<int32_t>(now.columns), static_cast<int32_t>(now.rows), false,
                                             ::godot::Image::FORMAT_RF, bytes);
        // get_meta with a null default logs an error for a missing key, so the first paint asks has_meta first
        // (run 20261202-205534: one "does not have any 'meta' values" error per start)
        ::godot::Ref<::godot::ImageTexture> texture;
        if (server->has_meta(GODOT_GROUND_LOOSE_TEXTURE_META)) {
            texture = server->get_meta(GODOT_GROUND_LOOSE_TEXTURE_META);
        }
        if (texture.is_valid() && texture->get_width() == now.columns && texture->get_height() == now.rows) {
            texture->update(image);
        } else {
            texture = ::godot::ImageTexture::create_from_image(image);
            server->set_meta(GODOT_GROUND_LOOSE_TEXTURE_META, texture);
            server->global_shader_parameter_set(GODOT_GROUND_LOOSE, texture);
        }
        server->set_meta(GODOT_GROUND_LOOSE_BYTES_META, bytes);
        ::godot::UtilityFunctions::print(::godot::String("[") + GODOT_LOG_SOURCE + "] ground loose painted columns=" +
                                         ::godot::String::num_int64(now.columns) + " rows=" +
                                         ::godot::String::num_int64(now.rows) + " loosened=" +
                                         ::godot::String::num_int64(loosened) + " of " +
                                         ::godot::String::num_int64(points) + " floor=" +
                                         ::godot::String::num(floor_, 2));
    }
    // the raster's points are the centres of its texels: the rectangle reaches half a step past the outer points
    server->global_shader_parameter_set(
        GODOT_GROUND_LOOSE_RECT,
        ::godot::Vector4(static_cast<float>(now.west_x - now.step_x_m * 0.5),
                         static_cast<float>(now.south_z - now.step_z_m * 0.5),
                         static_cast<float>(static_cast<double>(now.columns) * now.step_x_m),
                         static_cast<float>(static_cast<double>(now.rows) * now.step_z_m)));
    // the soil colour at full light: the scene's sun and sky light the ground material
    const double channel_max = 255.0;
    server->global_shader_parameter_set(
        GODOT_GROUND_LOOSE_SOIL,
        ::godot::Color(static_cast<float>((lit_r_ + dark_r_) / channel_max),
                       static_cast<float>((lit_g_ + dark_g_) / channel_max),
                       static_cast<float>((lit_b_ + dark_b_) / channel_max), 1.0f));
    server->global_shader_parameter_set(
        GODOT_GROUND_LOOSE_SHAPE, ::godot::Vector4(static_cast<float>(floor_), static_cast<float>(edge_),
                                                   static_cast<float>(alpha_), static_cast<float>(alpha_loose_)));
    server->global_shader_parameter_set(
        GODOT_GROUND_LOOSE_GRAIN, ::godot::Vector3(static_cast<float>(patch_m_), static_cast<float>(warp_m_),
                                                   static_cast<float>(fine_m_)));
}

}  // namespace ase::adp::godot
