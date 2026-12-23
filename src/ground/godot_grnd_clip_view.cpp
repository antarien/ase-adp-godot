/**
 * ASE GODOT ADAPTER - THE GROUND SKIN IN THE SCENE: ONE TEXTURE ARRAY AND ONE RING GRID PER DRAWING LEVEL
 *
 * @file        godot_grnd_clip_view.cpp
 * @brief       draw_ground_clip, clear_ground_clip - the windows of the raster store drawn on the fixed ring grids
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b points 1 to 3. A level is made once its first tile came: the ring
 *              grid of its side and reach (the hole of the next finer window cut out), one node with an ArrayMesh of
 *              node numbers (VERTEX and CUSTOM0), three texture arrays of one layer per chunk of the window and the
 *              material of the skin shader with the arrays bound. Every frame moves the windows to the chunk of the
 *              figure, rewrites the layers the store lists as changed, sets the place of the window and the blend
 *              band, and bounds the node by the window and the heights its layers held, since the shader lays the
 *              world place itself and the mesh carries none. A layer without a tile is written as zero heights and
 *              all hole, so it draws nothing.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    render/pipeline/stage
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-12-09
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/ground/godot_grnd_clip_view.hpp>

#include <ase/adp/godot/godot_plant_look_shader.hpp>
#include <ase/adp/godot/godot_plant_shader.hpp>
#include <ase/adp/godot/ground/godot_grnd_clip_grid.hpp>
#include <ase/adp/godot/ground/godot_grnd_clip_place.hpp>
#include <ase/adp/godot/ground_mark/types.hpp>
#include <ase/adp/godot/ground_raster/types.hpp>
#include <ase/kernel/kernel_host_raster.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/shader.hpp>
#include <godot_cpp/variant/aabb.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_float32_array.hpp>
#include <godot_cpp/variant/packed_int32_array.hpp>
#include <godot_cpp/variant/packed_vector3_array.hpp>
#include <godot_cpp/variant/packed_vector4_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/vector2i.hpp>
#include <godot_cpp/variant/vector3.hpp>
#include <godot_cpp/variant/vector4.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

static_assert(ase::kernel::HostRasterNormalBytes == GODOT_GROUND_CLIP_NORMAL_CHANNELS,
              "an RG8 layer holds the normal bytes of a node as the port carries them");

namespace {

// The paint of the ground (ground_paint_uniforms.gdshaderinc) the skin takes over by name from the focused ground's
// material, the uniforms godot_plant_look.cpp binds on every ground material.
constexpr const char* kPaintUniforms[] = {
    GODOT_GROUND_COVER_COLOR, GODOT_GROUND_COVER_ALBEDO, GODOT_GROUND_COVER_UV,      GODOT_GROUND_SOIL,
    GODOT_GROUND_BANK,        GODOT_GROUND_BED,          GODOT_GROUND_SAND,          GODOT_GROUND_ROCK,
    GODOT_GROUND_GRID,        GODOT_GROUND_SLOPE_BANK,   GODOT_GROUND_SLOPE_STEEP,   GODOT_GROUND_GRID_STEP,
    GODOT_GROUND_GRID_MAJOR_KEY, GODOT_GROUND_CONTOUR,   GODOT_GROUND_GRID_WEIGHT,   GODOT_GROUND_MAJOR_WEIGHT,
    GODOT_GROUND_CONTOUR_WEIGHT, GODOT_GROUND_WET,       GODOT_GROUND_ROUGH,         GODOT_GROUND_FRAME_STEP};

::godot::String node_name(uint32_t level) {
    return ::godot::String(GODOT_GROUND_CLIP_NODE) + ::godot::String::num_uint64(level);
}

::godot::MeshInstance3D* node_of(::godot::Node3D* scene, uint32_t level) {
    return ::godot::Object::cast_to<::godot::MeshInstance3D>(scene->get_node_or_null(::godot::NodePath(node_name(level))));
}

/** The three images of one layer as the store holds it; zero heights and all hole for a layer without a tile. */
void layer_images(const GodotGrndRstResourceManager& store, uint32_t level, uint32_t layer, uint32_t side,
                  ::godot::Ref<::godot::Image>& heights, ::godot::Ref<::godot::Image>& normals,
                  ::godot::Ref<::godot::Image>& holes, GodotGrndClipLevel& drawn) {
    const int64_t nodes = static_cast<int64_t>(side) * static_cast<int64_t>(side);
    const float* height_at = store.get_heights(level, layer);
    const uint8_t* normal_at = store.get_normals(level, layer);
    const uint8_t* hole_at = store.get_holes(level, layer);
    ::godot::PackedByteArray height_bytes;
    height_bytes.resize(nodes * GODOT_GROUND_CLIP_FLOAT_BYTES);
    ::godot::PackedByteArray normal_bytes;
    normal_bytes.resize(nodes * GODOT_GROUND_CLIP_NORMAL_CHANNELS);
    ::godot::PackedByteArray hole_bytes;
    hole_bytes.resize(nodes);
    uint8_t* normal_out = normal_bytes.ptrw();
    uint8_t* hole_out = hole_bytes.ptrw();
    for (int64_t node = 0; node < nodes; ++node) {
        const float height = height_at != nullptr ? height_at[node] : 0.0f;
        height_bytes.encode_float(node * GODOT_GROUND_CLIP_FLOAT_BYTES, height);
        if (height_at != nullptr) {
            drawn.low_m = height < drawn.low_m ? height : drawn.low_m;
            drawn.high_m = height > drawn.high_m ? height : drawn.high_m;
        }
        hole_out[node] = hole_at != nullptr ? hole_at[node] : GODOT_GRND_RST_HOLE_OPEN;
    }
    for (int64_t part = 0; part < nodes * GODOT_GROUND_CLIP_NORMAL_CHANNELS; ++part) {
        normal_out[part] = normal_at != nullptr ? normal_at[part] : 0u;
    }
    const auto edge = static_cast<int32_t>(side);
    heights = ::godot::Image::create_from_data(edge, edge, false, ::godot::Image::FORMAT_RF, height_bytes);
    normals = ::godot::Image::create_from_data(edge, edge, false, ::godot::Image::FORMAT_RG8, normal_bytes);
    holes = ::godot::Image::create_from_data(edge, edge, false, ::godot::Image::FORMAT_R8, hole_bytes);
}

/** Take the paint of `paint` over onto `material` by name; a paint that is no shader material leaves it as it was. */
void take_paint(const ::godot::Ref<::godot::Material>& paint, const ::godot::Ref<::godot::ShaderMaterial>& material) {
    const ::godot::Ref<::godot::ShaderMaterial> source = paint;
    if (!source.is_valid() || !material.is_valid()) {
        return;
    }
    for (const char* uniform : kPaintUniforms) {
        material->set_shader_parameter(uniform, source->get_shader_parameter(uniform));
    }
}

/**
 * Make the parts of `level`: grid, node, arrays and material, every layer written from the store. False when the
 * grid cannot be laid; the level then stays undrawn.
 */
bool make_level(::godot::Node3D* scene, GodotGrndRstResourceManager& store, uint32_t level,
                const GodotGrndClipPlace& place, const ::godot::Ref<::godot::Material>& paint,
                GodotGrndClipLevel& drawn) {
    if (::godot::MeshInstance3D* old = node_of(scene, level); old != nullptr) {
        scene->remove_child(old);
        old->queue_free();
    }
    drawn = GodotGrndClipLevel{};
    // the ring leaves open the window of the next finer level; the finest level is a full grid
    uint32_t hole_reach = GODOT_GRND_CLIP_HOLE_NONE;
    if (level > 0u && store.get_window(level - 1u) > 0u) {
        hole_reach = (store.get_window(level - 1u) - 1u) / GODOT_GRND_RST_WINDOW_SIDES;
    }
    GodotGrndClipGrid grid;
    if (!grid.build(level, static_cast<uint32_t>(place.cells), place.reach, hole_reach)) {
        return false;
    }
    const std::vector<float>& positions = grid.get_positions();
    const std::vector<float>& custom = grid.get_custom();
    const std::vector<int32_t>& indices = grid.get_indices();
    ::godot::PackedVector3Array vertices;
    vertices.resize(static_cast<int64_t>(positions.size() / GODOT_GRND_CLIP_POSITION_FLOATS));
    ::godot::Vector3* vertex_at = vertices.ptrw();
    for (std::size_t v = 0u; v < positions.size() / GODOT_GRND_CLIP_POSITION_FLOATS; ++v) {
        vertex_at[v] = ::godot::Vector3(positions[v * GODOT_GRND_CLIP_POSITION_FLOATS],
                                        positions[v * GODOT_GRND_CLIP_POSITION_FLOATS + 1u],
                                        positions[v * GODOT_GRND_CLIP_POSITION_FLOATS + 2u]);
    }
    ::godot::PackedFloat32Array customs;
    customs.resize(static_cast<int64_t>(custom.size()));
    float* custom_at = customs.ptrw();
    for (std::size_t c = 0u; c < custom.size(); ++c) {
        custom_at[c] = custom[c];
    }
    ::godot::PackedInt32Array triangles;
    triangles.resize(static_cast<int64_t>(indices.size()));
    int32_t* index_at = triangles.ptrw();
    for (std::size_t i = 0u; i < indices.size(); ++i) {
        index_at[i] = indices[i];
    }
    ::godot::Array surface;
    surface.resize(::godot::Mesh::ARRAY_MAX);
    surface[::godot::Mesh::ARRAY_VERTEX] = vertices;
    surface[::godot::Mesh::ARRAY_CUSTOM0] = customs;
    surface[::godot::Mesh::ARRAY_INDEX] = triangles;
    const int64_t format = static_cast<int64_t>(::godot::Mesh::ARRAY_CUSTOM_RGBA_FLOAT)
                           << ::godot::Mesh::ARRAY_FORMAT_CUSTOM0_SHIFT;
    ::godot::Ref<::godot::ArrayMesh> mesh;
    mesh.instantiate();
    mesh->add_surface_from_arrays(::godot::Mesh::PRIMITIVE_TRIANGLES, surface, ::godot::TypedArray<::godot::Array>(),
                                  ::godot::Dictionary(), ::godot::BitField<::godot::Mesh::ArrayFormat>(format));

    // the arrays: every layer of the window as the store holds it now
    const uint32_t side = static_cast<uint32_t>(place.cells) + 1u;
    const uint32_t window = static_cast<uint32_t>(place.window);
    drawn.side = side;
    drawn.window = window;
    drawn.low_m = 0.0f;
    drawn.high_m = 0.0f;
    ::godot::TypedArray<::godot::Image> height_layers;
    ::godot::TypedArray<::godot::Image> normal_layers;
    ::godot::TypedArray<::godot::Image> hole_layers;
    for (uint32_t layer = 0u; layer < window * window; ++layer) {
        ::godot::Ref<::godot::Image> heights;
        ::godot::Ref<::godot::Image> normals;
        ::godot::Ref<::godot::Image> holes;
        layer_images(store, level, layer, side, heights, normals, holes, drawn);
        height_layers.push_back(heights);
        normal_layers.push_back(normals);
        hole_layers.push_back(holes);
    }
    drawn.heights.instantiate();
    drawn.normals.instantiate();
    drawn.holes.instantiate();
    (void)drawn.heights->create_from_images(height_layers);
    (void)drawn.normals->create_from_images(normal_layers);
    (void)drawn.holes->create_from_images(hole_layers);
    // the layers just written leave the list of changes, so the next frame does not write them again
    uint32_t taken[GODOT_GROUND_CLIP_TAKE_CAPACITY];
    while (store.take_changed(level, taken, GODOT_GROUND_CLIP_TAKE_CAPACITY) > 0u) {
    }

    drawn.material.instantiate();
    drawn.material->set_shader(load_plant_shader(GODOT_GROUND_CLIP_SHADER_FILE));
    drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_HEIGHTS, drawn.heights);
    drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_NORMALS, drawn.normals);
    drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_HOLES, drawn.holes);
    take_paint(paint, drawn.material);

    auto* node = memnew(::godot::MeshInstance3D);
    node->set_name(node_name(level));
    node->set_mesh(mesh);
    node->set_material_override(drawn.material);
    scene->add_child(node);
    return true;
}

/** Rewrite the layers of `level` the store lists as changed; the layers written. */
uint32_t write_changed(GodotGrndRstResourceManager& store, uint32_t level, GodotGrndClipLevel& drawn) {
    uint32_t written = 0u;
    uint32_t taken[GODOT_GROUND_CLIP_TAKE_CAPACITY];
    uint32_t count = store.take_changed(level, taken, GODOT_GROUND_CLIP_TAKE_CAPACITY);
    while (count > 0u) {
        for (uint32_t t = 0u; t < count; ++t) {
            if (taken[t] >= drawn.window * drawn.window) {
                continue;
            }
            ::godot::Ref<::godot::Image> heights;
            ::godot::Ref<::godot::Image> normals;
            ::godot::Ref<::godot::Image> holes;
            layer_images(store, level, taken[t], drawn.side, heights, normals, holes, drawn);
            const auto layer = static_cast<int32_t>(taken[t]);
            drawn.heights->update_layer(heights, layer);
            drawn.normals->update_layer(normals, layer);
            drawn.holes->update_layer(holes, layer);
            ++written;
        }
        count = store.take_changed(level, taken, GODOT_GROUND_CLIP_TAKE_CAPACITY);
    }
    return written;
}

/** Hand `marks` to `material`: the counts and the arrays at their full length, the entries past a count zero. */
void mark_level(const ::godot::Ref<::godot::ShaderMaterial>& material, const GodotGrndRstMarks& marks) {
    ::godot::PackedVector3Array discs;
    ::godot::PackedVector4Array beds;
    ::godot::PackedFloat32Array halves;
    const auto disc_count = static_cast<uint32_t>(marks.discs.size() / GODOT_GRND_MARK_BLOCK_FLOATS);
    const auto bed_count = static_cast<uint32_t>(marks.halves.size());
    for (uint32_t d = 0u; d < GODOT_GRND_MARK_BLOCKS_MAX; ++d) {
        const size_t at = static_cast<size_t>(d) * GODOT_GRND_MARK_BLOCK_FLOATS;
        discs.push_back(d < disc_count ? ::godot::Vector3(marks.discs[at], marks.discs[at + 1u], marks.discs[at + 2u])
                                       : ::godot::Vector3());
    }
    for (uint32_t b = 0u; b < GODOT_GRND_MARK_BEDS_MAX; ++b) {
        const size_t at = static_cast<size_t>(b) * GODOT_GRND_MARK_BED_FLOATS;
        beds.push_back(b < bed_count ? ::godot::Vector4(marks.beds[at], marks.beds[at + 1u], marks.beds[at + 2u],
                                                        marks.beds[at + 3u])
                                     : ::godot::Vector4());
        halves.push_back(b < bed_count ? marks.halves[b] : 0.0f);
    }
    material->set_shader_parameter(GODOT_GROUND_CLIP_MARK_DISCS, static_cast<int64_t>(disc_count));
    material->set_shader_parameter(GODOT_GROUND_CLIP_MARK_DISC, discs);
    material->set_shader_parameter(GODOT_GROUND_CLIP_MARK_BEDS, static_cast<int64_t>(bed_count));
    material->set_shader_parameter(GODOT_GROUND_CLIP_MARK_BED, beds);
    material->set_shader_parameter(GODOT_GROUND_CLIP_MARK_BED_HALF, halves);
}

}  // namespace

uint32_t draw_ground_clip(::godot::Node3D* scene, GodotGrndRstResourceManager& store, int32_t centre_x,
                          int32_t centre_z, double chunk_m, const ::godot::Ref<::godot::Material>& paint,
                          const GodotGrndRstMarks& marks, GodotGrndClipState& state) {
    if (scene == nullptr || !(chunk_m > 0.0)) {
        return 0u;
    }
    (void)store.set_centre(centre_x, centre_z);  // the held layers whose chunk left or entered a window are listed, their tiles kept
    state.levels.resize(ase::kernel::HostRasterLevelsMax);
    const bool repaint = paint != state.painted;
    state.painted = paint;
    const bool remark = !same_marks(marks, state.marks);
    if (remark) {
        state.marks = marks;
    }
    uint32_t written = 0u;
    for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax; ++level) {
        GodotGrndClipLevel& drawn = state.levels[level];
        GodotGrndClipPlace place;
        if (!clip_place_of(store, level, centre_x, centre_z, place)) {
            continue;
        }
        const uint32_t side = static_cast<uint32_t>(place.cells) + 1u;
        const auto window = static_cast<uint32_t>(place.window);
        if (drawn.side != side || drawn.window != window || node_of(scene, level) == nullptr) {
            if (!make_level(scene, store, level, place, paint, drawn)) {
                continue;
            }
            written += window * window;
        } else {
            written += write_changed(store, level, drawn);
            if (repaint) {
                take_paint(paint, drawn.material);
            }
        }
        // the place of the window and the blend into the coarser level
        const GodotGrndClipLevel& coarse = state.levels[place.coarse];
        drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_COARSE_HEIGHTS,
                                             coarse.heights.is_valid() ? coarse.heights : drawn.heights);
        drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_CELLS, place.cells);
        drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_COARSE_CELLS, place.coarse_cells);
        drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_RATIO, place.ratio);
        drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_WINDOW, place.window);
        drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_COARSE_WINDOW, place.coarse_window);
        drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_FIRST, ::godot::Vector2i(place.first_x, place.first_z));
        drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_COARSE_FIRST,
                                             ::godot::Vector2i(place.coarse_first_x, place.coarse_first_z));
        drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_CHUNK_M, static_cast<float>(chunk_m));
        drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_MORPH_BAND, store.get_morph_band());
        drawn.material->set_shader_parameter(GODOT_GROUND_CLIP_MORPH, place.morph);
        // the marks of the ground state, judged on the heights of the store (T.7b point 5)
        if (remark || !drawn.marked) {
            mark_level(drawn.material, state.marks);
            drawn.marked = true;
        }
        // the mesh carries node numbers, never a world place: the node is bounded by its window and its heights
        if (::godot::MeshInstance3D* node = node_of(scene, level); node != nullptr) {
            const auto edge = static_cast<float>(chunk_m);
            node->set_custom_aabb(::godot::AABB(
                ::godot::Vector3(static_cast<float>(place.first_x) * edge, drawn.low_m,
                                 static_cast<float>(place.first_z) * edge),
                ::godot::Vector3(static_cast<float>(place.window) * edge, drawn.high_m - drawn.low_m,
                                 static_cast<float>(place.window) * edge)));
        }
    }
    return written;
}

void paint_ground_material(GodotGrndClipState& state, const VivariumMatlView& matl) {
    // THE MATERIAL STATE AS SHADER PARAMETERS (UC-AMAS-29, AC-AVT-ADP-GODOT-0043): every drawn level of the skin gets
    // the squares and the three tints of the owners on the ground, read from ptg.ground.matl.v1 (the rows HUB_RND_MATL
    // of ase-render-data, filed by ase-pl-ptg). ground_paint.gdshaderinc paints the first matl_count places.
    constexpr uint32_t kMatlPlacesMax = 32u;  // matl_place[32], matl_rust[32], matl_humus[32], matl_ore[32]
    ::godot::PackedVector3Array place;
    ::godot::PackedFloat32Array rust;   // HUB_RND_MATL_RUST
    ::godot::PackedFloat32Array humus;  // HUB_RND_MATL_HUMUS
    ::godot::PackedFloat32Array ore;    // HUB_RND_MATL_ORE
    const uint32_t count = ase::math::min(static_cast<uint32_t>(matl.spots.size()), kMatlPlacesMax);
    for (uint32_t m = 0u; m < kMatlPlacesMax; ++m) {
        if (m < count) {
            const VivariumMatlSpot& spot = matl.spots[m];
            place.push_back(::godot::Vector3(static_cast<float>(spot.x), static_cast<float>(spot.z),
                                             static_cast<float>(spot.half)));
            rust.push_back(static_cast<float>(spot.rust));
            humus.push_back(static_cast<float>(spot.humus));
            ore.push_back(static_cast<float>(spot.ore));
        } else {
            place.push_back(::godot::Vector3());
            rust.push_back(0.0f);
            humus.push_back(0.0f);
            ore.push_back(0.0f);
        }
    }
    for (GodotGrndClipLevel& drawn : state.levels) {
        if (!drawn.material.is_valid()) {
            continue;
        }
        drawn.material->set_shader_parameter("matl_count", static_cast<int64_t>(count));
        drawn.material->set_shader_parameter("matl_place", place);
        drawn.material->set_shader_parameter("matl_rust", rust);
        drawn.material->set_shader_parameter("matl_humus", humus);
        drawn.material->set_shader_parameter("matl_ore", ore);
    }
}

void clear_ground_clip(::godot::Node3D* scene, GodotGrndClipState& state) {
    if (scene != nullptr) {
        for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax; ++level) {
            if (::godot::MeshInstance3D* node = node_of(scene, level); node != nullptr) {
                scene->remove_child(node);
                node->queue_free();
            }
        }
    }
    state = GodotGrndClipState{};
}

}  // namespace ase::adp::godot
