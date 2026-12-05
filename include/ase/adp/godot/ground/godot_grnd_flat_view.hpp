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
 * @modified    2026-12-05
 * @version     00.00.01.00005 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/ground/godot_grnd_clip_view.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_mark.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>

#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture2d_array.hpp>
#include <godot_cpp/variant/color.hpp>

#include <cstdint>
#include <string>

namespace ase::adp::godot {

class UiTheme;

// The shader of the levelling raster (sha-web-shader/godot/ground_flat_tiles.gdshader, staged under GODOT_SHA_SHADER_DIR)
// and its uniform; an edit of the shader compiles no unit.
constexpr const char* GODOT_GROUND_FLAT_SHADER_FILE = "res://shaders/sha/ground_flat_tiles.gdshader";  // the next pass over the finest level
constexpr const char* GODOT_GROUND_FLAT_CLASS = "flat_class";      // uniform: the class array of the window
constexpr const char* GODOT_GROUND_FLAT_DIGITS = "flat_digits";    // uniform: the glyph strip of the height number of a square
constexpr const char* GODOT_GROUND_FLAT_DIGITS_FILE = "res://shaders/sha/ground_flat_digits.svg";  // the glyph strip, staged beside the shader
// The colours of the squares, each a uniform of the shader and its name in the colour SSOT (sha-web-styles colors.ts,
// staged as res://config/colors.json): level, half the friction angle, slipping, not levellable, the height number.
constexpr uint32_t GODOT_GROUND_FLAT_COLOURS = 5u;
constexpr const char* GODOT_GROUND_FLAT_COLOUR_UNIFORMS[GODOT_GROUND_FLAT_COLOURS] = {
    "flat_plane_color", "flat_mid_color", "flat_steep_color", "flat_grey_color", "flat_digit_color"};
constexpr const char* GODOT_GROUND_FLAT_COLOUR_TOKENS[GODOT_GROUND_FLAT_COLOURS] = {
    "DOMAIN_GROUND_FLAT_PLANE", "DOMAIN_GROUND_FLAT_MID", "DOMAIN_GROUND_FLAT_STEEP", "DOMAIN_GROUND_FLAT_GREY",
    "DOMAIN_GROUND_FLAT_INK"};
constexpr uint32_t GODOT_GROUND_FLAT_CHANNELS = 2u;                // channels of an RG8 layer: the class and whether it came
constexpr uint8_t GODOT_GROUND_FLAT_KNOWN = 255u;                  // g of a node whose chunk carried its classes
constexpr uint8_t GODOT_GROUND_FLAT_UNKNOWN = 0u;                  // g of a node of a layer without classes; the shader leaves it undrawn

/** The levelling raster of the view: the class array and the material laid on the finest level of the skin. */
struct GodotGrndFlatState {
    uint32_t side = 0u;                                   // nodes per tile side the array was made for, 0 = none yet
    uint32_t window = 0u;                                 // chunks per window side the array was made for
    ::godot::Ref<::godot::Texture2DArray> classes;        // RG8, one layer per chunk of the window
    ::godot::Ref<::godot::ShaderMaterial> material;       // GODOT_GROUND_FLAT_SHADER_FILE with the array bound
    bool shown = false;                                   // the material is the next pass of the finest level of the skin
    ::godot::Color colours[GODOT_GROUND_FLAT_COLOURS];    // the colours of the SSOT in the order of GODOT_GROUND_FLAT_COLOUR_TOKENS
    bool coloured = false;                                // the colours were read from the theme
};

/**
 * Read the colours of the levelling raster from the colour SSOT of `theme` into `state`; they are laid on the material
 * whenever it is made and survive clear_ground_flat. False with the missing token in `failed`.
 */
bool bind_ground_flat_colours(const UiTheme& theme, GodotGrndFlatState& state, std::string& failed);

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

}  // namespace ase::adp::godot
