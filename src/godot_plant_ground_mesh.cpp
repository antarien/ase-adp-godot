/**
 * ASE GODOT ADAPTER - GROUND SURFACE IN GODOT
 *
 * @file        godot_plant_ground_mesh.cpp
 * @brief       Reads where Godot keeps the ground's vertices and hands it the spans a patch wrote
 * @description P0690, a dig reaches the drawing as a change (CAUSA_ASE_TERRAIN). After every full build of the
 *              ground, hold_ground_surface asks RenderingServer where the surface's format places the
 *              position, the normal, the colour and the texture coordinates of a vertex, and reads the
 *              vertex and attribute streams Godot made of the surface into the record patch_ground writes
 *              into (godot_plant_ground.cpp). The record is the input of the patch: patch_ground writes the
 *              moved vertices into it in Godot's code, and send_ground_patch hands Godot only the spans it
 *              names, through surface_update_vertex_region and surface_update_attribute_region. The streams
 *              are read back only until one full build proved them: in the RenderingDevice drivers
 *              mesh_get_surface reads the buffers back from the GPU, and every chunk entry builds the ground
 *              anew (B1157, run 1130s: fill_usec 40425..81300). That build holds code_ground_streams, both
 *              streams coded whole by encode_ground, against Godot's whole streams; while the proof stands for
 *              the surface format, a full build codes its streams itself and reads nothing back.
 *
 *              A patch is written only once ground_code_holds found the first vertex coded byte for byte as
 *              Godot coded it; otherwise the record stays unpatchable and every change builds the ground anew.
 *
 *              THE GALLERY GROUND IN BLOCKS (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.28 points 3, 6 and 8,
 *              usecase:101266 mesh the ground cells): fill_plant_ground_blocks draws the ground as one child mesh
 *              per block under the ground node. A change of shape lays anew only the blocks rebuild_ground_blocks
 *              reached, each with its marks, its mix and gallery shares and the ground material; a block that
 *              draws no cell leaves the scene, and every other child keeps its mesh bit for bit.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    render/pipeline/stage
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Care View Supplier (CARESUPPLY)
 * @created     2026-11-13
 * @modified    2026-12-09
 * @version     00.00.23.00025 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_plant_ground.hpp>
#include <ase/adp/godot/godot_plant_ground_block.hpp>
#include <ase/adp/godot/godot_plant_look_shader.hpp>
#include <ase/adp/godot/godot_plant_scene.hpp>
#include <ase/adp/godot/godot_plant_scene_parts.hpp>
#include <ase/adp/godot/godot_plant_template_mesh.hpp>
#include <ase/adp/godot/ground_block/godot_ground_block_scene.hpp>
#include <ase/adp/godot/ground_block/types.hpp>
#include <ase/adp/godot/scene/types.hpp>

#include <godot_cpp/classes/array_mesh.hpp>
#include <godot_cpp/classes/mesh.hpp>
#include <godot_cpp/classes/mesh_instance3d.hpp>
#include <godot_cpp/classes/node.hpp>
#include <godot_cpp/classes/rendering_server.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/core/error_macros.hpp>
#include <godot_cpp/core/memory.hpp>
#include <godot_cpp/variant/aabb.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <cstdint>
#include <unordered_set>
#include <utility>
#include <vector>

namespace ase::adp::godot {

namespace {

/** The bytes of one stream Godot made of the surface, read into `out` in their order. */
void read_stream(const ::godot::PackedByteArray& stream, std::vector<uint8_t>& out) {
    const int64_t size = stream.size();
    out.resize(static_cast<size_t>(size));
    const uint8_t* from = stream.ptr();
    for (int64_t at = 0; at < size; ++at) {
        out[static_cast<size_t>(at)] = from[at];
    }
}

/** The bytes of `stream` from `span.begin` up to `span.end`, as Godot takes a region update. */
::godot::PackedByteArray span_of(const std::vector<uint8_t>& stream, const PlantGroundSpan& span) {
    ::godot::PackedByteArray out;
    const uint32_t size = span.end - span.begin;
    out.resize(size);
    uint8_t* to = out.ptrw();
    for (uint32_t at = 0u; at < size; ++at) {
        to[at] = stream[span.begin + at];
    }
    return out;
}

}  // namespace

void hold_ground_surface(const ::godot::Ref<::godot::ArrayMesh>& mesh, PlantGroundSurface& surface) {
    surface.patchable = false;
    surface.vertex_bytes.clear();
    surface.attribute_bytes.clear();
    if (mesh.is_null() || mesh->get_surface_count() < 1) {
        return;
    }
    ::godot::RenderingServer* server = ::godot::RenderingServer::get_singleton();
    const int32_t vertices = mesh->surface_get_array_len(0);
    if (server == nullptr || vertices <= 0 ||
        static_cast<size_t>(vertices) * 3u != surface.arrays.positions.size()) {
        return;
    }
    const ::godot::BitField<::godot::RenderingServer::ArrayFormat> format(
        static_cast<int64_t>(mesh->surface_get_format(0)));
    PlantGroundLayout& layout = surface.layout;
    layout.position_offset = server->mesh_surface_get_format_offset(format, vertices, ::godot::RenderingServer::ARRAY_VERTEX);
    layout.position_stride = server->mesh_surface_get_format_vertex_stride(format, vertices);
    layout.normal_offset = server->mesh_surface_get_format_offset(format, vertices, ::godot::RenderingServer::ARRAY_NORMAL);
    layout.normal_stride = server->mesh_surface_get_format_normal_tangent_stride(format, vertices);
    layout.color_offset = server->mesh_surface_get_format_offset(format, vertices, ::godot::RenderingServer::ARRAY_COLOR);
    layout.uv_offset = server->mesh_surface_get_format_offset(format, vertices, ::godot::RenderingServer::ARRAY_TEX_UV);
    layout.custom0_offset = server->mesh_surface_get_format_offset(format, vertices, ::godot::RenderingServer::ARRAY_CUSTOM0);
    layout.custom1_offset = server->mesh_surface_get_format_offset(format, vertices, ::godot::RenderingServer::ARRAY_CUSTOM1);
    layout.attribute_stride = server->mesh_surface_get_format_attribute_stride(format, vertices);

    const ::godot::AABB box = mesh->get_aabb();
    surface.low_m = box.position.y;
    surface.high_m = box.position.y + box.size.y;
    const uint64_t code = static_cast<uint64_t>(mesh->surface_get_format(0));
    // B1157: a full build of a format whose streams code_ground_streams made byte for byte as Godot did codes them
    // itself; mesh_get_surface would read both buffers back from the GPU and hold the frame at every chunk entry
    if (surface.coded && surface.coded_format == code) {
        surface.held_back = false;
        surface.patchable = code_ground_streams(surface, static_cast<uint32_t>(vertices));
        if (!surface.patchable) {
            surface.coded = false;  // a vertex did not fit the layout: the next build reads Godot's bytes again
        }
        return;
    }
    surface.held_back = true;
    const ::godot::Dictionary held = server->mesh_get_surface(mesh->get_rid(), 0);
    read_stream(held["vertex_data"], surface.vertex_bytes);
    read_stream(held["attribute_data"], surface.attribute_bytes);
    surface.patchable = ground_code_holds(surface);
    if (!surface.patchable) {
        WARN_PRINT_ONCE("ground surface: Godot codes a vertex otherwise than encode_ground, every dig builds anew");
        return;
    }
    // the proof for every later build of this format: both streams coded whole, held against Godot's whole streams
    std::vector<uint8_t> made_vertex = std::move(surface.vertex_bytes);
    std::vector<uint8_t> made_attribute = std::move(surface.attribute_bytes);
    const bool whole = code_ground_streams(surface, static_cast<uint32_t>(vertices)) &&
                       surface.vertex_bytes == made_vertex && surface.attribute_bytes == made_attribute;
    surface.coded = whole;
    surface.coded_format = whole ? code : 0u;
    if (!whole) {
        WARN_PRINT_ONCE("ground surface: Godot's streams carry bytes code_ground_streams does not make, every build reads them back");
        surface.vertex_bytes = std::move(made_vertex);
        surface.attribute_bytes = std::move(made_attribute);
    }
}

void send_ground_patch(const ::godot::Ref<::godot::ArrayMesh>& mesh, const PlantGroundSurface& surface) {
    if (mesh.is_null()) {
        return;
    }
    if (surface.positions.end > surface.positions.begin) {
        mesh->surface_update_vertex_region(0, static_cast<int32_t>(surface.positions.begin),
                                           span_of(surface.vertex_bytes, surface.positions));
    }
    if (surface.normals.end > surface.normals.begin) {
        mesh->surface_update_vertex_region(0, static_cast<int32_t>(surface.normals.begin),
                                           span_of(surface.vertex_bytes, surface.normals));
    }
    if (surface.attributes.end > surface.attributes.begin) {
        mesh->surface_update_attribute_region(0, static_cast<int32_t>(surface.attributes.begin),
                                              span_of(surface.attribute_bytes, surface.attributes));
    }
    if (surface.grown) {
        ::godot::AABB box = mesh->get_aabb();
        box.position.y = surface.low_m;
        box.size.y = surface.high_m - surface.low_m;
        mesh->set_custom_aabb(box);
    }
}

void fill_plant_ground_blocks(::godot::Node3D* scene, const std::vector<VivariumTerrainView>& samples,
                              const std::vector<VivariumGroundCellView>& cells,
                              const std::vector<PlantGroundBlock>& discs, const std::vector<PlantGroundBed>& beds,
                              float step_m, const ::godot::Ref<::godot::Material>& material,
                              PlantGroundBlocks& blocks, PlantGroundBlockWrite& write, uint64_t& usec) {
    write = PlantGroundBlockWrite{};
    usec = 0u;
    ::godot::MeshInstance3D* ground = part_of<::godot::MeshInstance3D>(scene, GODOT_PLANT_GROUND);
    if (ground == nullptr) {
        return;
    }
    const ::godot::Time* ticks = ::godot::Time::get_singleton();
    const uint64_t start_usec = ticks->get_ticks_usec();
    // the samples whose cells changed shape since the last build; with no block held yet every sample counts
    std::unordered_set<uint32_t> moved;
    if (blocks.surfaces.empty()) {
        for (const VivariumTerrainView& sample : samples) {
            moved.insert(sample.object_id);
        }
    } else {
        (void)ground_cells_moved(blocks.cells, cells, moved);
    }
    (void)rebuild_ground_blocks(samples, cells, moved, blocks, write);
    const ::godot::Ref<::godot::ShaderMaterial> shaded = material;
    if (shaded.is_valid()) {
        shaded->set_shader_parameter(GODOT_GROUND_GRID_STEP, step_m);
    }
    // the ground node draws no mesh of its own any more: it keeps the material and the instance parameters
    // (mark_plant_stands) its block children are drawn in
    if (ground->get_mesh().is_valid()) {
        ground->set_mesh(::godot::Ref<::godot::Mesh>());
    }
    ground->set_material_override(material);
    const auto node_of = [ground](uint64_t key) {
        const ::godot::String name = ::godot::String(GODOT_GROUND_BLOCK_NODE) + ::godot::String::num_uint64(key);
        return ::godot::Object::cast_to<::godot::MeshInstance3D>(ground->get_node_or_null(::godot::NodePath(name)));
    };
    // a block the rebuild did not reach takes the moved heights in place (P0690); a block the patch refuses - its
    // child gone, Godot's code not proven, a sample the port no longer carries - is laid anew
    std::unordered_map<uint64_t, PlantGroundBlockInput> inputs;
    (void)split_ground_blocks(samples, cells, blocks, inputs);
    const std::unordered_set<uint64_t> rebuilt(write.laid.begin(), write.laid.end());
    std::vector<uint64_t> refused;
    bool moved_place = false;
    for (auto& held : blocks.surfaces) {
        if (rebuilt.count(held.first) != 0u) {
            continue;
        }
        ::godot::MeshInstance3D* drawn = node_of(held.first);
        const ::godot::Ref<::godot::ArrayMesh> mesh = drawn != nullptr ? ::godot::Ref<::godot::ArrayMesh>(drawn->get_mesh())
                                                                       : ::godot::Ref<::godot::ArrayMesh>();
        const PlantGroundBlockInput& input = inputs[held.first];
        PlantGroundSurface& surface = held.second;
        if (!mesh.is_valid() || !patch_ground(input.samples, input.cells, discs, beds, surface)) {
            refused.push_back(held.first);
            continue;
        }
        if (surface.positions.end > surface.positions.begin || surface.normals.end > surface.normals.begin ||
            surface.attributes.end > surface.attributes.begin) {
            send_ground_patch(mesh, surface);
            write.patched += 1u;
        }
        moved_place = moved_place || surface.positions.end > surface.positions.begin;
    }
    for (const uint64_t key : refused) {
        (void)lay_ground_block(samples, cells, key, blocks, write);
    }
    if (!refused.empty()) {
        (void)split_ground_blocks(samples, cells, blocks, inputs);  // the blocks laid anew pair with their new slots
    }
    if (moved_place || !refused.empty()) {
        blocks.revision += 1u;  // a vertex moved in place or a block laid anew moves the places readers derived (P0692)
    }
    // the child of a block that draws no cell any more leaves the scene
    const ::godot::TypedArray<::godot::Node> standing = ground->get_children();
    for (int64_t i = 0; i < standing.size(); ++i) {
        ::godot::Node* child = ::godot::Object::cast_to<::godot::Node>(standing[i]);
        if (child == nullptr || !child->has_meta(GODOT_GROUND_BLOCK_META)) {
            continue;
        }
        const auto key = static_cast<uint64_t>(static_cast<int64_t>(child->get_meta(GODOT_GROUND_BLOCK_META)));
        if (blocks.surfaces.count(key) == 0u) {
            ground->remove_child(child);
            child->queue_free();
        }
    }
    // every block laid anew gets its marks, its shares, a new mesh and the bytes Godot keeps of it; every other child
    // keeps its mesh bit for bit (T.28 point 6)
    for (const uint64_t key : write.laid) {
        const auto held = blocks.surfaces.find(key);
        if (held == blocks.surfaces.end()) {
            continue;
        }
        ::godot::MeshInstance3D* drawn = node_of(key);
        if (drawn == nullptr) {
            drawn = memnew(::godot::MeshInstance3D);
            drawn->set_name(::godot::String(GODOT_GROUND_BLOCK_NODE) + ::godot::String::num_uint64(key));
            drawn->set_meta(GODOT_GROUND_BLOCK_META, static_cast<int64_t>(key));
            ground->add_child(drawn);
        }
        PlantGroundSurface& surface = held->second;
        const PlantGroundBlockInput& input = inputs[key];
        surface.cells = input.cells;  // the cells a later patch_ground holds this block's cells against
        surface.discs = discs;        // the marks of a later patch follow only the discs and beds that changed since
        surface.beds = beds;
        (void)mark_ground(discs, beds, surface.arrays);
        (void)mix_ground(input.samples, surface);  // the shares of the mix port on CUSTOM0, the gallery on CUSTOM1
        const ::godot::Ref<::godot::ArrayMesh> built = ground_mesh_of(surface.arrays, surface.mix, surface.wall);
        drawn->set_mesh(built);
        drawn->set_material_override(material);
        // a format proven on any block is proven on this one: the hold then codes the streams and reads nothing back
        const auto format = static_cast<uint64_t>(built->surface_get_format(0));
        surface.coded_format = format;
        surface.coded = blocks.coded_formats.count(format) != 0u;
        hold_ground_surface(built, surface);
        if (surface.coded) {
            blocks.coded_formats.insert(format);
        } else {
            blocks.coded_formats.erase(format);
        }
    }
    usec = ticks->get_ticks_usec() - start_usec;
}

}  // namespace ase::adp::godot
