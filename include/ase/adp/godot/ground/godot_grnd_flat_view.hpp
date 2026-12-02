#pragma once

/**
 * ASE GODOT ADAPTER - THE LEVELLING RASTER OVER THE GROUND SKIN: ONE CLASS TEXTURE AND ONE NEXT PASS
 *
 * @file        godot_grnd_flat_view.hpp
 * @brief       draw_ground_flat - the levelling classes of the window store as a texture array, drawn as next pass
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.25 points 1 and 2. ase-render-data judges every levelling tile and
 *              files its class on every node of the tile; ase-pl-ptg hands the classes on through the raster port
 *              ptg.terrain.raster.flat.v1 as the height block of a micro part, a second GodotGrndMicReader lays the
 *              parts of a chunk into one tile of the finest level, and a second GodotGrndRstResourceManager keeps them
 *              in the window of that level. Here the window becomes one RG8 texture array of the layout of the height
 *              array of the finest level of the skin (one layer per chunk, wrapped as the skin wraps it): r the class,
 *              g GODOT_GROUND_FLAT_KNOWN where the classes of the chunk came. The material of
 *              GODOT_GROUND_FLAT_SHADER_FILE is the next pass of the material of that level while the levelling view is
 *              on; every frame it takes over the clip uniforms of that material by name, so it lies on the same nodes.
 *              The adapter computes no class and no slope; a layout that does not match the skin is not drawn.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    render/pipeline/stage
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-12-01
 * @modified    2026-12-02
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/ground/godot_grnd_clip_view.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture2d_array.hpp>

#include <cstdint>

namespace ase::adp::godot {

// The shader of the levelling raster (sha-web-shader/godot/ground_flat_tiles.gdshader, staged under GODOT_SHA_SHADER_DIR)
// and its uniform; an edit of the shader compiles no unit.
constexpr const char* GODOT_GROUND_FLAT_SHADER_FILE = "res://shaders/sha/ground_flat_tiles.gdshader";  // the next pass over the finest level
constexpr const char* GODOT_GROUND_FLAT_CLASS = "flat_class";      // uniform: the class array of the window
constexpr uint32_t GODOT_GROUND_FLAT_CHANNELS = 2u;                // channels of an RG8 layer: the class and whether it came
constexpr uint8_t GODOT_GROUND_FLAT_KNOWN = 255u;                  // g of a node whose chunk carried its classes
constexpr uint8_t GODOT_GROUND_FLAT_UNKNOWN = 0u;                  // g of a node of a layer without classes; the shader leaves it undrawn
constexpr float GODOT_GROUND_FLAT_CLASS_MAX = 255.0f;              // the highest class a byte holds, RNDR_GRND_FLAT_GREY

/** The levelling raster of the view: the class array and the material laid on the finest level of the skin. */
struct GodotGrndFlatState {
    uint32_t side = 0u;                                   // nodes per tile side the array was made for, 0 = none yet
    uint32_t window = 0u;                                 // chunks per window side the array was made for
    ::godot::Ref<::godot::Texture2DArray> classes;        // RG8, one layer per chunk of the window
    ::godot::Ref<::godot::ShaderMaterial> material;       // GODOT_GROUND_FLAT_SHADER_FILE with the array bound
    bool shown = false;                                   // the material is the next pass of the finest level of the skin
};

/**
 * Draw the levelling raster of `flats` for the frame: its window centred on (centre_x, centre_z) like the skin, the
 * layers listed as changed rewritten, the clip uniforms of the finest level of `clip` handed over, and the material
 * laid as next pass of that level while `shown`; off, the pass is taken away and the store keeps listing its changes.
 * Nothing is drawn before the skin has its finest level or while the side or the window of the classes differs from
 * it. Returns the layers written this frame.
 */
uint32_t draw_ground_flat(GodotGrndRstResourceManager& flats, int32_t centre_x, int32_t centre_z, bool shown,
                          GodotGrndClipState& clip, GodotGrndFlatState& state);

/** Take the pass away from the skin of `clip` and forget the array: a new host lays the classes anew. */
void clear_ground_flat(GodotGrndClipState& clip, GodotGrndFlatState& state);

/**
 * Whether the levelling tile under (x, z) is grey in `flats`: its class, read at the south-west node of the cell
 * without blending, stands at GODOT_GROUND_FLAT_CLASS_MAX (RNDR_GRND_FLAT_GREY of ase-render-data: rock under a thin
 * earth, a mouth, a stem, roots or a building; T.25 point 3). A place whose chunk carried no classes yet is not grey:
 * ase-terrain judges the stab itself. The GroundReticle draws its arrow in DOMAIN_ALERT there, and a tap of a stab
 * verb there sends nothing (T.25 point 5).
 */
bool ground_flat_grey(const GodotGrndRstResourceManager& flats, double x, double z);

}  // namespace ase::adp::godot
