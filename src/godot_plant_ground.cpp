/**
 * ASE GODOT ADAPTER - GROUND AROUND THE PLANT
 *
 * @file        godot_plant_ground.cpp
 * @brief       The ground mesh from the terrain and ground cell ports, the marks its shader paints by, and its patch
 * @description See godot_plant_ground.hpp. The bytes are written as Godot writes an uncompressed surface
 *              (RenderingServer::mesh_create_surface_data_from_arrays): floats as their four bytes, the normal
 *              through the octahedral code of Vector3::octahedron_encode cut to uint16, the colour cut to uint8.
 *              Godot 4.5 gives a surface with normals and no tangents a tangent of its own, derived from the
 *              normal and coded through Vector3::octahedron_tangent_encode right behind it (normal stride 8);
 *              the patch writes that tangent too, so a moved normal never keeps the tangent of its old place.
 *              ground_code_holds holds that code against the bytes Godot made before any patch is written.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    render/pipeline/stage
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Care View Supplier (CARESUPPLY)
 * @created     2026-10-26
 * @modified    2026-11-30
 * @version     00.00.23.00023 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_plant_ground.hpp>
#include <ase/adp/godot/scene/types.hpp>
#include <ase/math/math.hpp>

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace ase::adp::godot {

namespace {

/** `value` as its four bytes at `at`, the lowest first, as a float or uint32 stands in Godot's buffers. */
void put_u32(uint8_t* at, uint32_t value) {
    at[0] = static_cast<uint8_t>(value & 0xffu);
    at[1] = static_cast<uint8_t>((value >> 8u) & 0xffu);
    at[2] = static_cast<uint8_t>((value >> 16u) & 0xffu);
    at[3] = static_cast<uint8_t>((value >> 24u) & 0xffu);
}

/** `value` as its two bytes at `at`, the lowest first. */
void put_u16(uint8_t* at, uint16_t value) {
    at[0] = static_cast<uint8_t>(value & 0xffu);
    at[1] = static_cast<uint8_t>((value >> 8u) & 0xffu);
}

/** One share of the octahedral code as Godot stores it: CLAMP(share * 65535, 0, 65535), cut to uint16. */
uint16_t octahedral_share(float share) {
    const float scaled = share * 65535.0f;
    return static_cast<uint16_t>(scaled < 0.0f ? 0.0f : (scaled > 65535.0f ? 65535.0f : scaled));
}

/** One colour share as Godot stores it: CLAMP(int(share * 255.0), 0, 255). */
uint8_t color_share(float share) {
    const int scaled = static_cast<int>(static_cast<double>(share) * 255.0);
    return static_cast<uint8_t>(scaled < 0 ? 0 : (scaled > 255 ? 255 : scaled));
}

/**
 * Vector3::octahedron_encode of (x, y, z): divided by the sum of the shares, the lower half folded over, both
 * shares moved from [-1, 1] to [0, 1] into `first` and `second`.
 */
void octahedral_code(float x, float y, float z, float& first, float& second) {
    const float sum = std::fabs(x) + std::fabs(y) + std::fabs(z);
    const float nx = x / sum;
    const float ny = y / sum;
    const float nz = z / sum;
    const float ox = nz >= 0.0f ? nx : (1.0f - std::fabs(ny)) * (nx >= 0.0f ? 1.0f : -1.0f);
    const float oy = nz >= 0.0f ? ny : (1.0f - std::fabs(nx)) * (ny >= 0.0f ? 1.0f : -1.0f);
    first = ox * 0.5f + 0.5f;
    second = oy * 0.5f + 0.5f;
}

/**
 * The tangent Godot gives a normal (nx, ny, nz) that came without one, in its code at `tangent` (4 bytes): the
 * cross product of (nz, -nx, ny) with the normalised normal, normalised, through Vector3::octahedron_tangent_encode
 * with sign 1 - the second share raised to GODOT_GROUND_TANGENT_BIAS at least and moved into the upper half.
 */
void code_tangent(float nx, float ny, float nz, uint8_t* tangent) {
    const float length = ase::math::sqrt(nx * nx + ny * ny + nz * nz);
    const float bx = length > 0.0f ? nx / length : 0.0f;
    const float by = length > 0.0f ? ny / length : 0.0f;
    const float bz = length > 0.0f ? nz / length : 0.0f;
    // (nz, -nx, ny) crossed with (bx, by, bz)
    const float tx = -nx * bz - ny * by;
    const float ty = ny * bx - nz * bz;
    const float tz = nz * by + nx * bx;
    const float across = ase::math::sqrt(tx * tx + ty * ty + tz * tz);
    float first = 0.0f;
    float second = 0.0f;
    octahedral_code(across > 0.0f ? tx / across : 0.0f, across > 0.0f ? ty / across : 0.0f,
                    across > 0.0f ? tz / across : 0.0f, first, second);
    second = second > GODOT_GROUND_TANGENT_BIAS ? second : GODOT_GROUND_TANGENT_BIAS;
    put_u16(tangent, octahedral_share(first));
    put_u16(tangent + 2, octahedral_share(second * 0.5f + 0.5f));
}

/**
 * Vertex `vertex` of `arrays` in Godot's code: its place at `place` (12 bytes), its normal at `normal` (4 bytes,
 * Vector3::octahedron_encode), the tangent Godot derives from it at `tangent` (4 bytes, code_tangent; nullptr
 * where the surface carries none), its colour at `color` (4 bytes), its texture coordinates at `uv` (8 bytes).
 */
void code_vertex(const PlantMeshArrays& arrays, uint32_t vertex, uint8_t* place, uint8_t* normal, uint8_t* tangent,
                 uint8_t* color, uint8_t* uv) {
    const std::size_t v = vertex;
    put_u32(place, std::bit_cast<uint32_t>(arrays.positions[v * 3u]));
    put_u32(place + 4, std::bit_cast<uint32_t>(arrays.positions[v * 3u + 1u]));
    put_u32(place + 8, std::bit_cast<uint32_t>(arrays.positions[v * 3u + 2u]));
    const float nx = arrays.normals[v * 3u];
    const float ny = arrays.normals[v * 3u + 1u];
    const float nz = arrays.normals[v * 3u + 2u];
    float first = 0.0f;
    float second = 0.0f;
    octahedral_code(nx, ny, nz, first, second);
    put_u16(normal, octahedral_share(first));
    put_u16(normal + 2, octahedral_share(second));
    if (tangent != nullptr) {
        code_tangent(nx, ny, nz, tangent);
    }
    for (std::size_t share = 0u; share < 4u; ++share) {
        color[share] = color_share(arrays.colors[v * 4u + share]);
    }
    put_u32(uv, std::bit_cast<uint32_t>(arrays.uvs[v * 2u]));
    put_u32(uv + 4, std::bit_cast<uint32_t>(arrays.uvs[v * 2u + 1u]));
}

/** The mark of the ground at (x, y, z) (mark_ground): `red` 1 on levelled ground, `green` 1 in a brook's bed. */
void mark_of(const std::vector<PlantGroundDisc>& discs, const std::vector<PlantGroundBed>& beds, float x, float y,
             float z, float& red, float& green) {
    // levelled: inside the disc and at its height - a disc ase-terrain has not levelled yet stays grass
    bool levelled = false;
    for (const PlantGroundDisc& disc : discs) {
        const float dx = x - disc.x;
        const float dz = z - disc.z;
        levelled = levelled || (dx * dx + dz * dz <= disc.radius * disc.radius &&
                                std::fabs(y - disc.height) <= GODOT_GROUND_LEVEL_TOLERANCE_M);
    }
    // bed: no farther from the line between the two ends than half the width
    bool bed = false;
    for (const PlantGroundBed& brook : beds) {
        const float ax = brook.end_x - brook.x;
        const float az = brook.end_z - brook.z;
        const float length2 = ax * ax + az * az;
        const float along = length2 > 0.0f ? ((x - brook.x) * ax + (z - brook.z) * az) / length2 : 0.0f;
        const float t = along < 0.0f ? 0.0f : (along > 1.0f ? 1.0f : along);
        const float dx = x - (brook.x + t * ax);
        const float dz = z - (brook.z + t * az);
        bed = bed || dx * dx + dz * dz <= brook.half_m * brook.half_m;
    }
    red = levelled ? 1.0f : 0.0f;
    green = bed ? 1.0f : 0.0f;
}

/** Widens [first, last] by `vertex`; `any` says whether the range held a vertex before. */
void widen(uint32_t vertex, bool& any, uint32_t& first, uint32_t& last) {
    first = any && first < vertex ? first : vertex;
    last = any && last > vertex ? last : vertex;
    any = true;
}

/** Appends the reach of every disc of `one` that `other` does not carry, as min x, min z, max x, max z: the ground a
 *  disc that came, went or changed can mark anew. */
void disc_reach(const std::vector<PlantGroundDisc>& one, const std::vector<PlantGroundDisc>& other,
                std::vector<float>& boxes) {
    for (const PlantGroundDisc& disc : one) {
        bool kept = false;
        for (const PlantGroundDisc& was : other) {
            kept = kept || (was.x == disc.x && was.z == disc.z && was.radius == disc.radius && was.height == disc.height);
        }
        if (!kept) {
            boxes.insert(boxes.end(),
                         {disc.x - disc.radius, disc.z - disc.radius, disc.x + disc.radius, disc.z + disc.radius});
        }
    }
}

/** Appends the reach of every bed of `one` that `other` does not carry, as min x, min z, max x, max z. */
void bed_reach(const std::vector<PlantGroundBed>& one, const std::vector<PlantGroundBed>& other,
               std::vector<float>& boxes) {
    for (const PlantGroundBed& bed : one) {
        bool kept = false;
        for (const PlantGroundBed& was : other) {
            kept = kept || (was.x == bed.x && was.z == bed.z && was.end_x == bed.end_x && was.end_z == bed.end_z &&
                            was.half_m == bed.half_m);
        }
        if (!kept) {
            const float low_x = bed.x < bed.end_x ? bed.x : bed.end_x;
            const float high_x = bed.x < bed.end_x ? bed.end_x : bed.x;
            const float low_z = bed.z < bed.end_z ? bed.z : bed.end_z;
            const float high_z = bed.z < bed.end_z ? bed.end_z : bed.z;
            boxes.insert(boxes.end(),
                         {low_x - bed.half_m, low_z - bed.half_m, high_x + bed.half_m, high_z + bed.half_m});
        }
    }
}

/** Lays the mark of `vertex` anew (mark_of) and codes it when its colour changed; `changed` says whether it did.
 *  False when the coding failed. */
bool remark(const std::vector<PlantGroundDisc>& discs, const std::vector<PlantGroundBed>& beds,
            PlantGroundSurface& surface, uint32_t vertex, bool& changed) {
    changed = false;
    PlantMeshArrays& arrays = surface.arrays;
    const std::size_t at = static_cast<std::size_t>(vertex) * 3u;
    float red = 0.0f;
    float green = 0.0f;
    mark_of(discs, beds, arrays.positions[at], arrays.positions[at + 1u], arrays.positions[at + 2u], red, green);
    float* color = arrays.colors.data() + static_cast<std::size_t>(vertex) * 4u;
    if (color[0] == red && color[1] == green) {
        return true;
    }
    color[0] = red;
    color[1] = green;
    changed = true;
    return encode_ground(surface, vertex);
}

}  // namespace

uint32_t build_ground(const std::vector<VivariumTerrainView>& samples,
                      const std::vector<VivariumGroundCellView>& cells, PlantMeshArrays& out,
                      std::vector<PlantGroundSlot>& slots) {
    // one vertex per sample, in the order of the port; its slot by object id
    std::unordered_map<uint32_t, int32_t> slot;
    slot.reserve(samples.size());
    slots.reserve(slots.size() + samples.size());
    for (const VivariumTerrainView& sample : samples) {
        const auto vertex = static_cast<int32_t>(out.positions.size() / 3u);
        if (!slot.emplace(sample.object_id, vertex).second) {
            slots.push_back(PlantGroundSlot{sample.object_id, -1});
            continue;
        }
        slots.push_back(PlantGroundSlot{sample.object_id, vertex});
        append3(out.positions, static_cast<float>(sample.x), static_cast<float>(sample.height),
                static_cast<float>(sample.z));
        append3(out.normals, static_cast<float>(sample.nx), static_cast<float>(sample.ny), static_cast<float>(sample.nz));
        out.uvs.push_back(static_cast<float>(sample.u));
        out.uvs.push_back(static_cast<float>(sample.v));
    }
    // per cell the two triangles in the order the cell names its corners (ase-render-data)
    uint32_t drawn = 0u;
    for (const VivariumGroundCellView& cell : cells) {
        const auto sw = slot.find(cell.sw);
        const auto se = slot.find(cell.se);
        const auto ne = slot.find(cell.ne);
        const auto nw = slot.find(cell.nw);
        if (sw == slot.end() || se == slot.end() || ne == slot.end() || nw == slot.end()) {
            continue;
        }
        out.indices.insert(out.indices.end(),
                           {sw->second, se->second, ne->second, sw->second, ne->second, nw->second});
        drawn += 1u;
    }
    return drawn;
}

uint32_t mark_ground(const std::vector<PlantGroundDisc>& discs, const std::vector<PlantGroundBed>& beds,
                     PlantMeshArrays& out) {
    const std::size_t vertices = out.positions.size() / 3u;
    out.colors.assign(vertices * 4u, 0.0f);
    uint32_t marked = 0u;
    for (std::size_t v = 0u; v < vertices; ++v) {
        float red = 0.0f;
        float green = 0.0f;
        mark_of(discs, beds, out.positions[v * 3u], out.positions[v * 3u + 1u], out.positions[v * 3u + 2u], red,
                green);
        out.colors[v * 4u] = red;
        out.colors[v * 4u + 1u] = green;
        out.colors[v * 4u + 3u] = 1.0f;
        marked += (red > 0.0f || green > 0.0f) ? 1u : 0u;
    }
    return marked;
}

bool encode_ground(PlantGroundSurface& surface, uint32_t vertex) {
    const PlantGroundLayout& layout = surface.layout;
    const PlantMeshArrays& arrays = surface.arrays;
    const std::size_t v = vertex;
    const std::size_t place = layout.position_offset + v * layout.position_stride;
    const std::size_t normal = layout.normal_offset + v * layout.normal_stride;
    const std::size_t color = layout.color_offset + v * layout.attribute_stride;
    const std::size_t uv = layout.uv_offset + v * layout.attribute_stride;
    if (layout.normal_stride < 4u || place + 12u > surface.vertex_bytes.size() ||
        normal + layout.normal_stride > surface.vertex_bytes.size() || color + 4u > surface.attribute_bytes.size() ||
        uv + 8u > surface.attribute_bytes.size() || (v + 1u) * 3u > arrays.positions.size() ||
        (v + 1u) * 3u > arrays.normals.size() || (v + 1u) * 4u > arrays.colors.size() ||
        (v + 1u) * 2u > arrays.uvs.size()) {
        return false;
    }
    // the ground mix where the surface carries it, on CUSTOM0 (encode_ground_mix): checked before anything is written
    if (!encode_ground_mix(surface, vertex)) {
        return false;
    }
    // a stride of 8 carries the tangent Godot derived from the normal right behind it
    uint8_t* tangent = layout.normal_stride >= 8u ? surface.vertex_bytes.data() + normal + 4u : nullptr;
    code_vertex(arrays, vertex, surface.vertex_bytes.data() + place, surface.vertex_bytes.data() + normal, tangent,
                surface.attribute_bytes.data() + color, surface.attribute_bytes.data() + uv);
    return true;
}

bool ground_code_holds(const PlantGroundSurface& surface) {
    // the normal alone (stride 4) or the normal with the tangent Godot derived from it (stride 8): both are coded
    if ((surface.layout.normal_stride != 4u && surface.layout.normal_stride != 8u) ||
        surface.arrays.positions.empty()) {
        return false;
    }
    PlantGroundSurface probe;
    probe.layout = surface.layout;
    probe.arrays = surface.arrays;
    probe.mix = surface.mix;  // the mix codes CUSTOM0 on the probe as on the surface, else its 16 bytes never match
    probe.vertex_bytes.assign(surface.vertex_bytes.size(), 0u);
    probe.attribute_bytes.assign(surface.attribute_bytes.size(), 0u);
    if (!encode_ground(probe, 0u)) {
        return false;
    }
    const PlantGroundLayout& layout = surface.layout;
    const auto same = [](const std::vector<uint8_t>& made, const std::vector<uint8_t>& coded, std::size_t at,
                         std::size_t length) {
        for (std::size_t i = at; i < at + length; ++i) {
            if (made[i] != coded[i]) {
                return false;
            }
        }
        return true;
    };
    return same(surface.vertex_bytes, probe.vertex_bytes, layout.position_offset, 12u) &&
           same(surface.vertex_bytes, probe.vertex_bytes, layout.normal_offset, layout.normal_stride) &&
           same(surface.attribute_bytes, probe.attribute_bytes, layout.color_offset, 4u) &&
           same(surface.attribute_bytes, probe.attribute_bytes, layout.uv_offset, 8u) &&
           (surface.mix.empty() || same(surface.attribute_bytes, probe.attribute_bytes, layout.custom0_offset, 16u));
}

bool code_ground_streams(PlantGroundSurface& surface, uint32_t vertices) {
    const PlantGroundLayout& layout = surface.layout;
    const std::size_t count = vertices;
    // the vertex stream ends behind the last place or the last normal, whichever block Godot laid last
    const std::size_t places_end = layout.position_offset + count * layout.position_stride;
    const std::size_t normals_end = layout.normal_offset + count * layout.normal_stride;
    surface.vertex_bytes.assign(places_end > normals_end ? places_end : normals_end, 0u);
    surface.attribute_bytes.assign(count * layout.attribute_stride, 0u);
    for (uint32_t vertex = 0u; vertex < vertices; ++vertex) {
        if (!encode_ground(surface, vertex)) {
            return false;
        }
    }
    return true;
}

bool patch_ground(const std::vector<VivariumTerrainView>& samples, const std::vector<VivariumGroundCellView>& cells,
                  const std::vector<PlantGroundDisc>& discs, const std::vector<PlantGroundBed>& beds,
                  PlantGroundSurface& surface) {
    surface.positions = PlantGroundSpan{};
    surface.normals = PlantGroundSpan{};
    surface.attributes = PlantGroundSpan{};
    surface.grown = false;
    if (!surface.patchable || samples.size() != surface.slots.size() || cells.size() != surface.cells.size()) {
        return false;
    }
    for (std::size_t i = 0u; i < cells.size(); ++i) {
        const VivariumGroundCellView& now = cells[i];
        const VivariumGroundCellView& built = surface.cells[i];
        if (now.object_id != built.object_id || now.body != built.body || now.sw != built.sw || now.se != built.se ||
            now.ne != built.ne || now.nw != built.nw) {
            return false;
        }
    }
    for (std::size_t i = 0u; i < samples.size(); ++i) {
        if (samples[i].object_id != surface.slots[i].object_id) {
            return false;
        }
    }
    PlantMeshArrays& arrays = surface.arrays;
    bool moved_any = false;
    uint32_t moved_first = 0u;
    uint32_t moved_last = 0u;
    bool marked_any = false;
    uint32_t marked_first = 0u;
    uint32_t marked_last = 0u;
    // the samples that moved: place, normal and texture coordinates as the port carries them now
    for (std::size_t i = 0u; i < samples.size(); ++i) {
        if (surface.slots[i].vertex < 0) {
            continue;
        }
        const auto vertex = static_cast<uint32_t>(surface.slots[i].vertex);
        const VivariumTerrainView& sample = samples[i];
        float* place = arrays.positions.data() + static_cast<std::size_t>(vertex) * 3u;
        float* normal = arrays.normals.data() + static_cast<std::size_t>(vertex) * 3u;
        float* uv = arrays.uvs.data() + static_cast<std::size_t>(vertex) * 2u;
        const float now[8] = {static_cast<float>(sample.x),  static_cast<float>(sample.height),
                              static_cast<float>(sample.z),  static_cast<float>(sample.nx),
                              static_cast<float>(sample.ny), static_cast<float>(sample.nz),
                              static_cast<float>(sample.u),  static_cast<float>(sample.v)};
        const bool moved = place[0] != now[0] || place[1] != now[1] || place[2] != now[2] || normal[0] != now[3] ||
                           normal[1] != now[4] || normal[2] != now[5];
        // the ground mix as the mix port carries it now (remix_ground): a share that moved is an attribute that changed
        const bool remixed = remix_ground(sample, surface, vertex);
        const bool shifted = remixed || uv[0] != now[6] || uv[1] != now[7];
        if (!moved && !shifted) {
            continue;
        }
        for (std::size_t share = 0u; share < 3u; ++share) {
            place[share] = now[share];
            normal[share] = now[3u + share];
        }
        uv[0] = now[6];
        uv[1] = now[7];
        if (!encode_ground(surface, vertex)) {
            return false;
        }
        if (moved) {
            widen(vertex, moved_any, moved_first, moved_last);
            surface.grown = surface.grown || now[1] < surface.low_m || now[1] > surface.high_m;
            surface.low_m = now[1] < surface.low_m ? now[1] : surface.low_m;
            surface.high_m = now[1] > surface.high_m ? now[1] : surface.high_m;
        }
        if (shifted) {
            widen(vertex, marked_any, marked_first, marked_last);
        }
    }
    // THE MARKS FOLLOW ONLY WHAT CHANGED (operator order 2026-11-25: the ground is written where its vertices change,
    // never whole). A dig moves vertices: each moved vertex takes its mark anew, because a mark depends on its height.
    // A disc or bed that came, went or changed marks anew the vertices within its reach and no other. Without either,
    // no vertex is visited. Soil water, condition and season reach the ground through the shader's parameters only
    // (mark_plant_stands, light_plant_ground_season) and never write a vertex.
    for (std::size_t i = 0u; i < samples.size() && moved_any; ++i) {
        if (surface.slots[i].vertex < 0) {
            continue;
        }
        const auto vertex = static_cast<uint32_t>(surface.slots[i].vertex);
        if (vertex < moved_first || vertex > moved_last) {
            continue;
        }
        bool changed = false;
        if (!remark(discs, beds, surface, vertex, changed)) {
            return false;
        }
        if (changed) {
            widen(vertex, marked_any, marked_first, marked_last);
        }
    }
    std::vector<float> boxes;
    disc_reach(discs, surface.discs, boxes);
    disc_reach(surface.discs, discs, boxes);
    bed_reach(beds, surface.beds, boxes);
    bed_reach(surface.beds, beds, boxes);
    const auto vertices = static_cast<uint32_t>(arrays.positions.size() / 3u);
    for (uint32_t v = 0u; v < vertices && !boxes.empty(); ++v) {
        const std::size_t at = static_cast<std::size_t>(v) * 3u;
        const float x = arrays.positions[at];
        const float z = arrays.positions[at + 2u];
        bool reached = false;
        for (std::size_t b = 0u; b + 3u < boxes.size() && !reached; b += 4u) {
            reached = x >= boxes[b] && z >= boxes[b + 1u] && x <= boxes[b + 2u] && z <= boxes[b + 3u];
        }
        if (!reached) {
            continue;
        }
        bool changed = false;
        if (!remark(discs, beds, surface, v, changed)) {
            return false;
        }
        if (changed) {
            widen(v, marked_any, marked_first, marked_last);
        }
    }
    surface.discs = discs;
    surface.beds = beds;
    const PlantGroundLayout& layout = surface.layout;
    if (moved_any) {
        // a reader that keeps what it derived from the places (SignMarker::follow_brook) sees them move (P0692)
        surface.revision += 1u;
        surface.positions = PlantGroundSpan{layout.position_offset + moved_first * layout.position_stride,
                                            layout.position_offset + moved_last * layout.position_stride + 12u};
        // the normal and, at stride 8, the tangent behind it: the whole slot of the last moved vertex
        surface.normals = PlantGroundSpan{layout.normal_offset + moved_first * layout.normal_stride,
                                          layout.normal_offset + (moved_last + 1u) * layout.normal_stride};
    }
    if (marked_any || moved_any) {
        // a moved vertex carries its colour and coordinates unchanged; the span covers both ranges
        const uint32_t first = marked_any && (!moved_any || marked_first < moved_first) ? marked_first : moved_first;
        const uint32_t last = marked_any && (!moved_any || marked_last > moved_last) ? marked_last : moved_last;
        surface.attributes = marked_any ? PlantGroundSpan{first * layout.attribute_stride,
                                                          (last + 1u) * layout.attribute_stride}
                                        : PlantGroundSpan{};
    }
    return true;
}

}  // namespace ase::adp::godot
