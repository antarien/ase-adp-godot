/**
 * ASE GODOT ADAPTER - GROUND MIX OF THE GROUND AROUND THE PLANT
 *
 * @file        godot_plant_ground_mix.cpp
 * @brief       The shares of sand, grass and dirt per ground vertex on CUSTOM0, the gallery material on CUSTOM1
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.11: the ground mix port ptg.ground.mix.v1 carries per terrain
 *              sample the shares of sand, grass and dirt (ase-render-data, one record per sample joined by object
 *              id, GodotHostResourceManager::read_terrain); the view derives nothing and lays them on CUSTOM0 of
 *              the ground mesh, four floats per vertex, alpha 1 where a record named the sample.
 *              plant_ground.gdshader splats by them; rock is what the three leave to one, in the shader.
 *              PLAN_ASE_VIVARIUM_PHASE_11_TERR T.23 point 6: a gallery sample carries on the same record its wall
 *              pair (metres along the edge, metres of height) and the rock class of its chunk; they lie on CUSTOM1,
 *              four floats per vertex, alpha 1 on a gallery sample, so the shader takes the wall pair on a wall face
 *              and paints the tube by its rock.
 *
 *              WHY A FILE OF ITS OWN: the mix is one responsibility beside the mesh and the marks of
 *              godot_plant_ground.cpp - it comes from its own port, changes on its own and is written into its
 *              own channel of the attribute stream. encode_ground and patch_ground call it per vertex.
 *
 *              NO GODOT TYPE: plain numbers in, plain arrays and bytes out, like godot_plant_ground.cpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    render/pipeline/stage
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Care View Supplier (CARESUPPLY)
 * @created     2026-11-29
 * @modified    2026-12-01
 * @version     00.00.02.00002 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_plant_ground.hpp>

#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <vector>

namespace ase::adp::godot {

namespace {

/** Whether the mix record of `sample` carried its wall pair and rock: a sample of a gallery. */
bool on_gallery(const VivariumTerrainView& sample) {
    return std::isfinite(sample.wall_u) && std::isfinite(sample.wall_v) && std::isfinite(sample.rock);
}

}  // namespace

uint32_t mix_ground(const std::vector<VivariumTerrainView>& samples, PlantGroundSurface& surface) {
    const std::size_t vertices = surface.arrays.positions.size() / 3u;
    surface.mix.assign(vertices * 4u, 0.0f);
    // the gallery material only where the ground holds a gallery: a ground without one keeps its format without CUSTOM1
    bool gallery = false;
    for (const VivariumTerrainView& sample : samples) {
        gallery = gallery || on_gallery(sample);
    }
    surface.wall.assign(gallery ? vertices * 4u : 0u, 0.0f);
    uint32_t mixed = 0u;
    // the slot of every sample names its vertex (build_ground); a sample named twice wrote no vertex
    for (std::size_t i = 0u; i < samples.size() && i < surface.slots.size(); ++i) {
        const int32_t vertex = surface.slots[i].vertex;
        if (vertex < 0 || static_cast<std::size_t>(vertex) >= vertices) {
            continue;
        }
        mixed += remix_ground(samples[i], surface, static_cast<uint32_t>(vertex)) ? 1u : 0u;
    }
    return mixed;
}

bool remix_ground(const VivariumTerrainView& sample, PlantGroundSurface& surface, uint32_t vertex) {
    const std::size_t at = static_cast<std::size_t>(vertex) * 4u;
    if (at + 4u > surface.mix.size()) {
        return false;
    }
    // a share the mix port did not carry (NaN, GodotHostResourceManager::mix_into) leaves the vertex without a mix.
    // The shares are narrowed to float on purpose: CUSTOM0 is RGBA float, and a share of 0..1 keeps in float far more
    // than the steps a colour on the screen can show.
    const bool known = std::isfinite(sample.sand) && std::isfinite(sample.grass) && std::isfinite(sample.dirt);
    const float now[4] = {known ? static_cast<float>(sample.sand) : 0.0f, known ? static_cast<float>(sample.grass) : 0.0f,
                          known ? static_cast<float>(sample.dirt) : 0.0f, known ? 1.0f : 0.0f};
    bool changed = false;
    for (std::size_t share = 0u; share < 4u; ++share) {
        changed = changed || surface.mix[at + share] != now[share];
        surface.mix[at + share] = now[share];
    }
    if (at + 4u > surface.wall.size()) {
        return changed;
    }
    // the wall pair and the rock class of a gallery sample, narrowed to float like the shares: a coordinate in metres
    // and a class of 1..13 keep in float far more than a texel shows
    const bool gallery = on_gallery(sample);
    const float material[4] = {gallery ? static_cast<float>(sample.wall_u) : 0.0f,
                               gallery ? static_cast<float>(sample.wall_v) : 0.0f,
                               gallery ? static_cast<float>(sample.rock) : 0.0f, gallery ? 1.0f : 0.0f};
    for (std::size_t value = 0u; value < 4u; ++value) {
        changed = changed || surface.wall[at + value] != material[value];
        surface.wall[at + value] = material[value];
    }
    return changed;
}

bool encode_ground_mix(PlantGroundSurface& surface, uint32_t vertex) {
    if (surface.mix.empty()) {
        return true;
    }
    const std::size_t v = vertex;
    const std::size_t custom0 = surface.layout.custom0_offset + v * surface.layout.attribute_stride;
    if ((v + 1u) * 4u > surface.mix.size() || custom0 + 16u > surface.attribute_bytes.size()) {
        return false;
    }
    const bool walled = !surface.wall.empty();
    const std::size_t custom1 = surface.layout.custom1_offset + v * surface.layout.attribute_stride;
    if (walled && ((v + 1u) * 4u > surface.wall.size() || custom1 + 16u > surface.attribute_bytes.size())) {
        return false;
    }
    // four floats as Godot keeps ARRAY_CUSTOM_RGBA_FLOAT: each its four bytes, the lowest first
    for (std::size_t share = 0u; share < 4u; ++share) {
        const uint32_t bits = std::bit_cast<uint32_t>(surface.mix[v * 4u + share]);
        for (std::size_t byte = 0u; byte < 4u; ++byte) {
            surface.attribute_bytes[custom0 + share * 4u + byte] = static_cast<uint8_t>(bits >> (8u * byte));
        }
    }
    for (std::size_t value = 0u; walled && value < 4u; ++value) {
        const uint32_t bits = std::bit_cast<uint32_t>(surface.wall[v * 4u + value]);
        for (std::size_t byte = 0u; byte < 4u; ++byte) {
            surface.attribute_bytes[custom1 + value * 4u + byte] = static_cast<uint8_t>(bits >> (8u * byte));
        }
    }
    return true;
}

}  // namespace ase::adp::godot
