#pragma once

/**
 * ASE GODOT ADAPTER - GROUND AROUND THE PLANT
 *
 * @file        godot_plant_ground.hpp
 * @brief       The ground mesh from the terrain and ground cell ports, the marks its shader paints by, and its patch
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.8 and 03.11: build_ground takes the terrain samples and the
 *              ground cells as ase-terrain and ase-render-data laid them; mark_ground gives every vertex the
 *              colour the ground shader reads as its cover - levelled ground of a patch's block or the player's,
 *              the bed of a brook (GODOT_GROUND_SHADER_FILE). Nothing is computed about the terrain: no grid,
 *              no normal, no winding.
 *
 *              P0690, a dig reaches the drawing as a change (CAUSA_ASE_TERRAIN): the terrain port replaces the
 *              moved samples in place and keeps the order of the rest, so patch_ground writes only the vertices
 *              that moved and the colours that changed into the bytes Godot keeps of the surface, and names the
 *              spans to hand on. The whole ground is built anew only where the samples or the cells are no
 *              longer the ones the mesh was built from.
 *
 *              NO GODOT TYPE: plain numbers in, plain arrays and bytes out, so the host tests check it without a
 *              Godot process. Where Godot keeps a vertex is read from Godot (godot_plant_ground_mesh.cpp).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    render/pipeline/stage
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Care View Supplier (CARESUPPLY)
 * @created     2026-10-26
 * @modified    2026-12-09
 * @version     00.00.24.00025 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_terrain_view.hpp>
#include <ase/adp/godot/godot_plant_geometry.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/**
 * A block of levelled ground (03.8, T.29): whole levelling tiles of one patch or of the player's strokes, laid
 * by push_tile_blocks as an axis-aligned square. Its centre and half side, its height the one the ground stands
 * at once levelled. Ground that stands at this height inside the block is levelled ground - bare soil, no grass.
 */
struct PlantGroundBlock {
    float x = 0.0f;       // centre, world metres east
    float z = 0.0f;       // centre, world metres north
    float half = 0.0f;    // half side, metres
    float height = 0.0f;  // levelled height, metres
};

/** The bed of one brook (03.8), configured or laid by the player: the two ends and half its width, metres. */
struct PlantGroundBed {
    float x = 0.0f;
    float z = 0.0f;
    float end_x = 0.0f;
    float end_z = 0.0f;
    float half_m = 0.0f;
};

/** One sample of the terrain port in the order the port carried it: its object id and its vertex, -1 when an
 *  earlier sample already named that id. */
struct PlantGroundSlot {
    uint32_t object_id = 0u;
    int32_t  vertex = -1;
};

/**
 * Where Godot keeps one vertex of the ground in the two byte streams of its surface, as RenderingServer names it
 * for the surface's format (mesh_surface_get_format_offset and its strides): the vertex stream holds the place
 * as three floats and the normal as two uint16 of its octahedral code, the attribute stream the colour as four
 * uint8 and the texture coordinates as two floats. A normal stride of 8 carries behind the normal the tangent
 * Godot 4.5 derives for a surface that came without tangents, two uint16 more.
 */
struct PlantGroundLayout {
    uint32_t position_offset = 0u;
    uint32_t position_stride = 0u;
    uint32_t normal_offset = 0u;
    uint32_t normal_stride = 0u;
    uint32_t color_offset = 0u;
    uint32_t uv_offset = 0u;
    uint32_t attribute_stride = 0u;
    uint32_t custom0_offset = 0u;   // the ground mix in the attribute stream, four floats (ARRAY_CUSTOM0, RGBA float)
    uint32_t custom1_offset = 0u;   // the gallery material in the attribute stream, four floats (ARRAY_CUSTOM1, RGBA float)
};

/** Bytes of one stream to hand to Godot, from `begin` up to `end`; begin == end hands nothing. */
struct PlantGroundSpan {
    uint32_t begin = 0u;
    uint32_t end = 0u;
};

/**
 * The ground as the view last handed it to Godot: its arrays, the samples and cells it was built from, and the
 * bytes Godot keeps of its surface. `patchable` holds only once the encoding of a vertex here agreed with the
 * bytes Godot made of it; the spans and `grown` name what the last patch_ground changed.
 */
struct PlantGroundSurface {
    PlantMeshArrays                     arrays;
    std::vector<float>                  mix;            // four floats per vertex: sand, grass, dirt, 1 where the mix port named the sample (mix_ground)
    std::vector<float>                  wall;           // four floats per vertex: wall_u, wall_v, rock class, 1 on a gallery sample; empty while no sample of the ground is one (mix_ground)
    std::vector<PlantGroundSlot>        slots;
    std::vector<VivariumGroundCellView> cells;
    PlantGroundLayout                   layout;
    std::vector<uint8_t>                vertex_bytes;
    std::vector<uint8_t>                attribute_bytes;
    float                               low_m = 0.0f;   // the lowest height the mesh's bounds take in
    float                               high_m = 0.0f;  // the highest
    bool                                patchable = false;
    PlantGroundSpan                     positions;      // vertex stream: the places the last patch wrote
    PlantGroundSpan                     normals;        // vertex stream: the normals it wrote
    PlantGroundSpan                     attributes;     // attribute stream: the colours and coordinates it wrote
    bool                                grown = false;  // the last patch moved a vertex past low_m or high_m
    uint64_t                            revision = 0;   // counts every write that moved a vertex's place (P0692)
    std::vector<PlantGroundBlock>        discs;          // the levelled blocks the marks were last laid over
    std::vector<PlantGroundBed>         beds;           // the brook beds the marks were last laid over
    uint64_t                            coded_format = 0;  // the surface format whose streams code_ground_streams made byte for byte as Godot did
    bool                                coded = false;     // that proof stands: a full build of the same format codes its streams itself (B1157)
    bool                                held_back = false; // the last hold_ground_surface read the streams back from the GPU
    uint64_t                            hold_usec = 0;     // the main thread's time of the last hold_ground_surface
    // P0760: the other steps of the last full build, so the scene ground line splits fill_usec (run 1130w: 41376 to
    // 63951 us with the hold at about 6000 us); 0 after a patch
    uint64_t                            build_usec = 0;    // build_ground: the vertices of every cell
    uint64_t                            mark_usec = 0;     // mark_ground and mix_ground: the marks of discs and beds, the mix shares
    uint64_t                            mesh_usec = 0;     // ground_mesh_of: the ArrayMesh from the arrays (the upload)
    uint64_t                            set_usec = 0;      // MeshInstance3D::set_mesh of the new mesh
};

/**
 * Appends the ground of the scene to `out`, as the ports carried it: one vertex per terrain sample - its
 * world place and height (ase-terrain), its normal and texture coordinates (ase-render-data) - and per
 * ground cell the two triangles (sw, se, ne) and (sw, ne, nw) over the vertices its corners name. A cell
 * whose corner the terrain port did not carry is not drawn; a sample named twice is drawn once. Every sample
 * appends its slot to `slots`, in the order of the port.
 *
 * @return the cells drawn
 */
uint32_t build_ground(const std::vector<VivariumTerrainView>& samples,
                      const std::vector<VivariumGroundCellView>& cells, PlantMeshArrays& out,
                      std::vector<PlantGroundSlot>& slots);

/**
 * Lays the ground mix of every vertex of a ground build_ground built into `surface.mix`, four floats per vertex
 * in the order of the vertices: the shares of sand, grass and dirt the ground mix port carried for the vertex's
 * sample (ase-render-data, PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.11) and 1, or four zeros where no mix record
 * named the sample. The view derives nothing: rock is what the three leave to one, in the shader.
 * Where any sample is a gallery sample (its wall pair and rock came on its mix record, PLAN_ASE_VIVARIUM_PHASE_11_TERR
 * T.23 point 6), `surface.wall` takes four floats per vertex as well: wall_u, wall_v, the rock class and 1, or four
 * zeros on a sample of the open ground; else it stays empty and the mesh carries no CUSTOM1.
 *
 * @return the vertices that carry a mix
 */
uint32_t mix_ground(const std::vector<VivariumTerrainView>& samples, PlantGroundSurface& surface);

/**
 * Lays the ground mix of `sample` on vertex `vertex` of `surface.mix` (godot_plant_ground_mix.cpp): its three shares
 * and 1, or four zeros where the mix port named no share of it; where `surface.wall` is laid, also its wall pair,
 * rock class and 1, or four zeros off the gallery.
 *
 * @return true where a value of the vertex changed - mix_ground counts the mixed vertices by it, patch_ground the
 *         attributes to write
 */
bool remix_ground(const VivariumTerrainView& sample, PlantGroundSurface& surface, uint32_t vertex);

/**
 * Writes the ground mix of vertex `vertex` into the attribute bytes of `surface` at its CUSTOM0 place, four floats as
 * their four bytes each, and the gallery material at its CUSTOM1 place where `surface.wall` is laid. A surface without
 * a mix (`surface.mix` empty) writes nothing and holds.
 *
 * @return false where the mix or the bytes are too short for the vertex - nothing is written then
 */
bool encode_ground_mix(PlantGroundSurface& surface, uint32_t vertex);

/**
 * Gives every vertex of a ground `out` built by build_ground its colour, which the ground shader reads as
 * the cover of the ground (GODOT_GROUND_SHADER_FILE): red 1 where the vertex is levelled ground - inside a
 * block of `discs` and within GODOT_GROUND_LEVEL_TOLERANCE_M of its height, so the block is soil only once
 * ase-terrain levelled it -, green 1 where it lies in the bed of a brook of `beds` (no farther from the
 * line between its ends than half its width), blue 0, alpha 1. Replaces the colours `out` carried.
 *
 * @return the vertices marked levelled or bed
 */
uint32_t mark_ground(const std::vector<PlantGroundBlock>& discs, const std::vector<PlantGroundBed>& beds,
                     PlantMeshArrays& out);

/**
 * Writes vertex `vertex` of `surface.arrays` into the bytes of `surface` at the places its layout names, coded
 * as Godot codes an uncompressed surface: the place as floats, the normal as the octahedral code of
 * Vector3::octahedron_encode in two uint16 and, at a normal stride of 8, the tangent Godot derives from that
 * normal (Vector3::octahedron_tangent_encode) in two uint16 behind it, the colour as four uint8, the texture
 * coordinates as floats.
 *
 * @return false where the bytes are too short for the vertex - nothing is written then
 */
bool encode_ground(PlantGroundSurface& surface, uint32_t vertex);

/**
 * The positive control after a full build: encodes the first vertex as encode_ground would and holds it
 * against the bytes Godot made of it, the tangent behind the normal included. True only where the normal stride
 * is 4 or 8 and every byte agrees - a patch is written in Godot's code or not at all.
 */
bool ground_code_holds(const PlantGroundSurface& surface);

/**
 * Codes both streams of a ground of `vertices` vertices as Godot lays them out in `surface.layout`: sizes the
 * vertex stream to the end of its last place and normal and the attribute stream to `vertices` strides, zeroes
 * them and writes every vertex with encode_ground. hold_ground_surface holds the result once against the bytes
 * Godot made; while that proof stands for the format, a full build takes these bytes and reads nothing back
 * from the GPU (B1157: every chunk entry stalled the frame in mesh_get_surface).
 *
 * @return false where a vertex did not fit - the streams are then not Godot's
 */
bool code_ground_streams(PlantGroundSurface& surface, uint32_t vertices);

/**
 * Brings `surface` to the samples, cells, discs and beds of this frame by writing only what changed: the place,
 * normal and texture coordinates of every sample that moved and the colour of every vertex whose mark changed,
 * into the arrays and into the bytes, and names the spans of each stream that hold them. False - and nothing
 * written - where the surface is not patchable, the cells differ from those it was built from, or the samples
 * are not the ones it was built from in the same order; the ground is then built anew.
 */
bool patch_ground(const std::vector<VivariumTerrainView>& samples, const std::vector<VivariumGroundCellView>& cells,
                  const std::vector<PlantGroundBlock>& discs, const std::vector<PlantGroundBed>& beds,
                  PlantGroundSurface& surface);

}  // namespace ase::adp::godot
