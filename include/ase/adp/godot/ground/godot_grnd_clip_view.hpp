#pragma once

/**
 * ASE GODOT ADAPTER - THE GROUND SKIN IN THE SCENE: ONE TEXTURE ARRAY AND ONE RING GRID PER DRAWING LEVEL
 *
 * @file        godot_grnd_clip_view.hpp
 * @brief       draw_ground_clip - the windows of the raster store as texture arrays, the fixed grids as nodes
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b points 1 to 3. Every drawing level of the ground skin is one node
 *              of the scene: the ring grid of GodotGrndClipGrid laid once, drawn by GODOT_GROUND_CLIP_SHADER_FILE, with
 *              three texture arrays of the level (R32F heights, RG8 normals, R8 holes), one layer per chunk of its
 *              window as GodotGrndRstResourceManager wraps it. The node of a level comes with the first tile of the
 *              level, when the side of its tiles is known; from then a frame rewrites only the layers the store lists
 *              as changed - a figure that changes its chunk writes the chunks that entered, a dig the layer of its
 *              chunk - and sets the place of the window (GodotGrndClipPlace) and the blend band of the skin port as
 *              uniforms. An empty layer is all hole, so a chunk not yet laid draws nothing. The paint of the ground
 *              (ground_paint_uniforms.gdshaderinc) is taken over by name from the material of the focused ground,
 *              so the skin and the galleries meet in one colour. The adapter computes no height and no normal; the
 *              CPU writes no vertex height.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    render/pipeline/stage
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/ground/godot_grnd_rst_mark.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>

#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture2d_array.hpp>

#include <ase/adp/godot/godot_host_matl_view.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

// The shader of the skin (sha-web-shader/godot/ground_clip.gdshader, staged under GODOT_SHA_SHADER_DIR) and its
// uniforms; an edit of the shader compiles no unit.
constexpr const char* GODOT_GROUND_CLIP_SHADER_FILE = "res://shaders/sha/ground_clip.gdshader";  // the skin of every drawing level
constexpr const char* GODOT_GROUND_CLIP_NODE = "GroundClip";             // name of the node of a level, its level number appended
constexpr const char* GODOT_GROUND_CLIP_HEIGHTS = "clip_heights";        // uniform: the height array of the level
constexpr const char* GODOT_GROUND_CLIP_NORMALS = "clip_normals";        // uniform: the normal array of the level
constexpr const char* GODOT_GROUND_CLIP_HOLES = "clip_holes";            // uniform: the hole array of the level
constexpr const char* GODOT_GROUND_CLIP_COARSE_HEIGHTS = "coarse_heights";  // uniform: the height array of the level it blends into
constexpr const char* GODOT_GROUND_CLIP_CELLS = "clip_cells";            // uniform: GodotGrndClipPlace::cells
constexpr const char* GODOT_GROUND_CLIP_COARSE_CELLS = "coarse_cells";   // uniform: GodotGrndClipPlace::coarse_cells
constexpr const char* GODOT_GROUND_CLIP_RATIO = "clip_ratio";            // uniform: GodotGrndClipPlace::ratio
constexpr const char* GODOT_GROUND_CLIP_WINDOW = "clip_window";          // uniform: GodotGrndClipPlace::window
constexpr const char* GODOT_GROUND_CLIP_COARSE_WINDOW = "coarse_window"; // uniform: GodotGrndClipPlace::coarse_window
constexpr const char* GODOT_GROUND_CLIP_FIRST = "clip_first";            // uniform: GodotGrndClipPlace::first_x, first_z
constexpr const char* GODOT_GROUND_CLIP_COARSE_FIRST = "coarse_first";   // uniform: GodotGrndClipPlace::coarse_first_x, coarse_first_z
constexpr const char* GODOT_GROUND_CLIP_CHUNK_M = "chunk_m";             // uniform: the edge of one chunk, metres
constexpr const char* GODOT_GROUND_CLIP_MORPH_BAND = "morph_band_m";     // uniform: the blend band of the skin port, metres
constexpr const char* GODOT_GROUND_CLIP_MORPH = "morph_coarse";          // uniform: GodotGrndClipPlace::morph
constexpr const char* GODOT_GROUND_CLIP_MARK_DISCS = "mark_discs";       // uniform: the levelled discs of mark_raster that hold
constexpr const char* GODOT_GROUND_CLIP_MARK_DISC = "mark_disc";         // uniform: per disc centre east, centre north, radius
constexpr const char* GODOT_GROUND_CLIP_MARK_BEDS = "mark_beds";         // uniform: the brook beds of mark_raster that hold
constexpr const char* GODOT_GROUND_CLIP_MARK_BED = "mark_bed";           // uniform: per bed one end east and north, the other end
constexpr const char* GODOT_GROUND_CLIP_MARK_BED_HALF = "mark_bed_half"; // uniform: per bed half its width, metres
constexpr int64_t GODOT_GROUND_CLIP_FLOAT_BYTES = 4;                     // bytes of one height in an R32F layer
constexpr uint32_t GODOT_GROUND_CLIP_NORMAL_CHANNELS = 2u;               // channels of an RG8 layer: the normal bytes east and north of a node
constexpr uint32_t GODOT_GROUND_CLIP_TAKE_CAPACITY = 289u;               // layers one take may name: the widest window, 17 x 17 chunks (GODOT_GRND_RST_REACH_MAX)

/** The parts of one drawing level in the scene, made with its first tile. */
struct GodotGrndClipLevel {
    uint32_t side = 0u;                                   // nodes per tile side the arrays were made for, 0 = none yet
    uint32_t window = 0u;                                 // chunks per window side the arrays were made for
    float low_m = 0.0f;                                   // lowest height the layers held at their last write
    float high_m = 0.0f;                                  // highest height the layers held at their last write
    ::godot::Ref<::godot::Texture2DArray> heights;        // R32F, one layer per chunk of the window
    ::godot::Ref<::godot::Texture2DArray> normals;        // RG8, the two normal bytes of every node
    ::godot::Ref<::godot::Texture2DArray> holes;          // R8, GODOT_GRND_RST_HOLE_OPEN where a cell is cut
    ::godot::Ref<::godot::ShaderMaterial> material;       // GODOT_GROUND_CLIP_SHADER_FILE with the arrays bound
    bool marked = false;                                  // the material holds the marks of GodotGrndClipState::marks
};

/** The skin of the view: one entry per drawing level, the material whose paint it carries. */
struct GodotGrndClipState {
    std::vector<GodotGrndClipLevel> levels;               // per drawing level, HostRasterLevelsMax entries once drawn
    ::godot::Ref<::godot::Material> painted;              // the ground material the paint was last taken from
    GodotGrndRstMarks marks;                              // the marks the materials were last handed (mark_raster)
};

/**
 * Draw the skin of `store` in `scene` for the frame: the store's windows centred on (centre_x, centre_z), the chunk
 * edge `chunk_m` in metres (TER_CONST_CHUNK_SIZE as a port carried it), the paint of `paint`, the levelled discs and
 * brook beds of `marks` (mark_raster), handed to a material only when they changed or the material is new. A level
 * without a window or a tile stays undrawn. Returns the layers written this frame over all levels.
 */
uint32_t draw_ground_clip(::godot::Node3D* scene, GodotGrndRstResourceManager& store, int32_t centre_x,
                          int32_t centre_z, double chunk_m, const ::godot::Ref<::godot::Material>& paint,
                          const GodotGrndRstMarks& marks, GodotGrndClipState& state);

/**
 * Hand the material state of the ground (PLAN_ASE_AMAS UC-AMAS-29, AC-AVT-ADP-GODOT-0043) to the material of every
 * drawn level of the skin: matl_count owners, each with its square matl_place (x, z, half) and its three tints
 * HUB_RND_MATL_RUST, HUB_RND_MATL_HUMUS and HUB_RND_MATL_ORE as matl_rust, matl_humus and matl_ore, at most the 32
 * places the shader holds. The values go over as the port ptg.ground.matl.v1 carried them; the adapter computes none.
 */
void paint_ground_material(GodotGrndClipState& state, const VivariumMatlView& matl);

/** Remove every node of the skin from `scene` and forget its arrays: a new host lays the skin anew. */
void clear_ground_clip(::godot::Node3D* scene, GodotGrndClipState& state);

}  // namespace ase::adp::godot
