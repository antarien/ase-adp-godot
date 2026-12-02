/**
 * ASE RESOURCE MANAGER IMPLEMENTATION
 *
 * @file        godot_grnd_rst_resource_manager.cpp
 * @brief       GodotGrndRstResourceManager - one window of chunk tiles per drawing level, the bytes the textures take
 * @description Every window wraps the chunk coordinates around its side; a layer remembers the chunk it holds. The
 *              buffers of a level are sized when its first tile names its side, and every layer of that level is
 *              then side x side nodes. PURE store/read - NO Registry, NO entity, NO Godot type. Godot main thread only,
 *              so no lock is taken. See godot_grnd_rst_resource_manager.hpp (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-12-02
 * @version     00.00.02.00004 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *   The nodes of every tile live here, outside every registry; the drawing reaches a layer by its level and number.
 *
 * A LAYER IS WRITTEN WHOLE OR FREED WHOLE. A tile of the port is always read whole (KernelHostRasterRegistry::read),
 *   so a layer never mixes the nodes of two revisions; a layer whose chunk leaves its window keeps no bytes a later
 *   chunk could show.
 *
 * WHOLE NUMBERS IN FLOAT, HEIGHTS IN DOUBLE. The chunk and the cell of a place are floored in float (ase::math::floor),
 *   which holds every whole chunk and node number of the view exactly; the place inside the cell and the height on
 *   its triangle are taken in double, so a foot on the ground lands where the shader draws it.
 *
 * ECS RESOURCE MANAGER IMPLEMENTATION COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Thread-safe via std::mutex
 * [ ] Proper cleanup in clear_all() - closes/stops BEFORE clearing
 * [ ] No ECS anti-patterns (this is intentionally OOP bridge code)
 * [ ] Implementations in .cpp to avoid mass rebuilds
 * [ ] Header contains ONLY declarations
 * [ ] Layer dependencies checked (only depend on lower layers)
 * [ ] NO file-level static/constexpr (constants belong in types.hpp)
 * [ ] Filename matches convention
 * [ ] 1 File = 1 ResourceManager
 * [ ] Folder structure matches convention (src/{category}/)
 * [ ] Layer dependencies respected (no upward dependencies)
 * [ ] NO std::shared_ptr in Components - stored HERE via Flyweight Pattern
 * [ ] External resources (shared_ptr, handles) accessed via registry.ctx()
 * [ ] ResourceManager registered in on_start() via registry.ctx().emplace<>()
 * [ ] clear_all() closes resources in REVERSE dependency order
 * [ ] clear_all() called from IniSystem::on_stop() or ShutdownSystem
 */

#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>

// The bounds and marks of the windows
#include <ase/adp/godot/ground_raster/types.hpp>

#include <ase/math/math.hpp>

#include <cstdint>

namespace ase::adp::godot {

GodotGrndRstResourceManager::GodotGrndRstResourceManager()
    : reach_(ase::kernel::HostRasterLevelsMax, 0u),
      window_(ase::kernel::HostRasterLevelsMax, 0u),
      side_(ase::kernel::HostRasterLevelsMax, 0u),
      held_x_(ase::kernel::HostRasterLevelsMax),
      held_z_(ase::kernel::HostRasterLevelsMax),
      held_(ase::kernel::HostRasterLevelsMax),
      listed_(ase::kernel::HostRasterLevelsMax),
      changed_(ase::kernel::HostRasterLevelsMax),
      heights_(ase::kernel::HostRasterLevelsMax),
      normals_(ase::kernel::HostRasterLevelsMax),
      holes_(ase::kernel::HostRasterLevelsMax) {}

bool GodotGrndRstResourceManager::lay_level(uint32_t level, uint32_t reach) {
    if (level >= ase::kernel::HostRasterLevelsMax || reach > GODOT_GRND_RST_REACH_MAX) {
        return false;
    }
    const uint32_t window = reach * GODOT_GRND_RST_WINDOW_SIDES + 1u;
    const uint32_t layers = window * window;
    reach_[level] = reach;
    window_[level] = window;
    side_[level] = 0u;
    held_x_[level].assign(layers, 0);
    held_z_[level].assign(layers, 0);
    held_[level].assign(layers, 0u);
    listed_[level].assign(layers, 0u);
    changed_[level].clear();
    heights_[level].clear();
    normals_[level].clear();
    holes_[level].clear();
    return true;
}

uint32_t GodotGrndRstResourceManager::set_centre(int32_t chunk_x, int32_t chunk_z) {
    if (centred_ && centre_x_ == chunk_x && centre_z_ == chunk_z) {
        return 0u;
    }
    // A held layer whose chunk enters or leaves its window is listed, so the drawing writes it as its tile or as open
    // ground; its tile stays (ase-render-data sends a tile once, the store never drops one by the centre).
    const bool was_centred = centred_;
    const int32_t was_x = centre_x_;
    const int32_t was_z = centre_z_;
    centre_x_ = chunk_x;
    centre_z_ = chunk_z;
    centred_ = true;
    uint32_t moved = 0u;
    for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax; ++level) {
        const auto reach = static_cast<int32_t>(reach_[level]);
        const auto layers = static_cast<uint32_t>(held_[level].size());
        for (uint32_t layer = 0u; layer < layers; ++layer) {
            if (held_[level][layer] == 0u) {
                continue;
            }
            const bool before = was_centred && ase::math::abs(held_x_[level][layer] - was_x) <= reach &&
                                ase::math::abs(held_z_[level][layer] - was_z) <= reach;
            if (before != drawn(level, layer)) {
                list_layer(level, layer);
                ++moved;
            }
        }
    }
    return moved;
}

uint32_t GodotGrndRstResourceManager::store_tile(const ase::kernel::KernelHostRasterTile& head, const float* heights,
                                                 const uint8_t* normals, const uint8_t* holes) {
    const uint32_t level = head.level;
    const int32_t chunk_x = get_chunk_of_key(head.chunk_hi);
    const int32_t chunk_z = get_chunk_of_key(head.chunk_lo);
    // The layer the chunk wraps to, whatever the centre: a tile is sent once, so one that comes before the centre or
    // for a ring the figure walks into waits on its layer until the centre draws it.
    const uint32_t layer = layer_of(level, chunk_x, chunk_z);
    if (layer == GODOT_GRND_RST_LAYER_NONE) {
        return GODOT_GRND_RST_LAYER_NONE;
    }
    if (head.side == 0u) {
        if (held_[level][layer] != 0u && held_x_[level][layer] == chunk_x && held_z_[level][layer] == chunk_z) {
            remove_layer(level, layer);
        }
        return layer;
    }
    const bool blocks = heights != nullptr && normals != nullptr && holes != nullptr;
    if (!blocks || head.side < GODOT_GRND_RST_CELL_NODES_MIN || head.side > ase::kernel::HostRasterSideMax) {
        return GODOT_GRND_RST_LAYER_NONE;
    }
    // A level takes the side of its tiles; a tile of another side lays every layer of the level anew.
    const uint32_t layers = window_[level] * window_[level];
    const uint32_t nodes = head.side * head.side;
    if (side_[level] != head.side) {
        for (uint32_t other = 0u; other < layers; ++other) {
            if (held_[level][other] != 0u) {
                remove_layer(level, other);
            }
        }
        side_[level] = head.side;
        heights_[level].assign(static_cast<size_t>(layers) * nodes, 0.0f);
        normals_[level].assign(static_cast<size_t>(layers) * nodes * ase::kernel::HostRasterNormalBytes, 0u);
        holes_[level].assign(static_cast<size_t>(layers) * nodes, 0u);
    }
    const size_t first = static_cast<size_t>(layer) * nodes;
    for (uint32_t node = 0u; node < nodes; ++node) {
        heights_[level][first + node] = heights[node];
        holes_[level][first + node] = holes[node];
    }
    const size_t pair_first = first * ase::kernel::HostRasterNormalBytes;
    const uint32_t pairs = nodes * ase::kernel::HostRasterNormalBytes;
    for (uint32_t part = 0u; part < pairs; ++part) {
        normals_[level][pair_first + part] = normals[part];
    }
    held_x_[level][layer] = chunk_x;
    held_z_[level][layer] = chunk_z;
    held_[level][layer] = 1u;
    list_layer(level, layer);
    return layer;
}

uint32_t GodotGrndRstResourceManager::store_batch(const GodotGrndRstBatch& batch) {
    uint32_t taken = 0u;
    // The blend band of the skin (T.7b point 3): a restarted host files its band anew, a batch without one keeps it
    if (batch.reset) {
        morph_m_ = 0.0f;
        chunk_m_ = 0.0f;
        tile_m_ = 0.0f;
    }
    if (batch.morph_m > 0.0f) {
        morph_m_ = batch.morph_m;
    }
    if (batch.chunk_m > 0.0f) {
        chunk_m_ = batch.chunk_m;
    }
    if (batch.tile_m > 0.0f) {
        tile_m_ = batch.tile_m;
    }
    // The window of every level from the reach ase-pl-ptg filed (T.7b point 1), laid before the tiles of the batch
    // land on it; a reach that stays keeps the window and its tiles.
    const auto filed = static_cast<uint32_t>(batch.reaches.size());
    for (uint32_t level = 0u; level < filed && level < ase::kernel::HostRasterLevelsMax; ++level) {
        const uint32_t reach = batch.reaches[level];
        if (reach != GODOT_GRND_RST_REACH_NONE && (window_[level] == 0u || reach_[level] != reach)) {
            (void)lay_level(level, reach);
        }
    }
    if (batch.reset) {
        // A restarted host: no tile of the old one stays drawn; the windows and their reach stay laid.
        for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax; ++level) {
            const auto layers = static_cast<uint32_t>(held_[level].size());
            for (uint32_t layer = 0u; layer < layers; ++layer) {
                if (held_[level][layer] != 0u) {
                    remove_layer(level, layer);
                }
            }
        }
    }
    size_t first = 0u;
    for (const ase::kernel::KernelHostRasterTile& head : batch.heads) {
        if (head.side == 0u) {
            if (store_tile(head, nullptr, nullptr, nullptr) != GODOT_GRND_RST_LAYER_NONE) {
                ++taken;
            }
            continue;
        }
        const size_t nodes = static_cast<size_t>(head.side) * head.side;
        if (first + nodes > batch.holes.size() || first + nodes > batch.heights.size() ||
            (first + nodes) * ase::kernel::HostRasterNormalBytes > batch.normals.size()) {
            break;
        }
        if (store_tile(head, batch.heights.data() + first,
                       batch.normals.data() + first * ase::kernel::HostRasterNormalBytes,
                       batch.holes.data() + first) != GODOT_GRND_RST_LAYER_NONE) {
            ++taken;
        }
        first += nodes;
    }
    return taken;
}

int32_t GodotGrndRstResourceManager::get_chunk_of_key(uint32_t key) {
    const uint32_t bits = key & GODOT_GRND_RST_KEY_MASK;
    return bits >= GODOT_GRND_RST_KEY_SIGN ? static_cast<int32_t>(bits) - GODOT_GRND_RST_KEY_SPAN
                                           : static_cast<int32_t>(bits);
}

float GodotGrndRstResourceManager::get_morph_band() const {
    return morph_m_;
}

float GodotGrndRstResourceManager::get_chunk_m() const {
    return chunk_m_;
}

float GodotGrndRstResourceManager::get_tile_m() const {
    return tile_m_;
}

uint64_t GodotGrndRstResourceManager::get_revision() const {
    return revision_;
}

uint32_t GodotGrndRstResourceManager::get_window(uint32_t level) const {
    return level < ase::kernel::HostRasterLevelsMax ? window_[level] : 0u;
}

uint32_t GodotGrndRstResourceManager::get_side(uint32_t level) const {
    return level < ase::kernel::HostRasterLevelsMax ? side_[level] : 0u;
}

uint32_t GodotGrndRstResourceManager::get_layer(uint32_t level, int32_t chunk_x, int32_t chunk_z) const {
    if (level >= ase::kernel::HostRasterLevelsMax || window_[level] == 0u || !inside(level, chunk_x, chunk_z)) {
        return GODOT_GRND_RST_LAYER_NONE;
    }
    return wrap(chunk_x, window_[level]) + wrap(chunk_z, window_[level]) * window_[level];
}

bool GodotGrndRstResourceManager::has_tile(uint32_t level, int32_t chunk_x, int32_t chunk_z) const {
    const uint32_t layer = get_layer(level, chunk_x, chunk_z);
    return layer != GODOT_GRND_RST_LAYER_NONE && held_[level][layer] != 0u && held_x_[level][layer] == chunk_x &&
           held_z_[level][layer] == chunk_z;
}

bool GodotGrndRstResourceManager::holds_tiles(uint32_t level) const {
    if (level >= ase::kernel::HostRasterLevelsMax) {
        return false;
    }
    for (const uint8_t held : held_[level]) {
        if (held != 0u) {
            return true;
        }
    }
    return false;
}

const float* GodotGrndRstResourceManager::get_heights(uint32_t level, uint32_t layer) const {
    if (level >= ase::kernel::HostRasterLevelsMax || layer >= held_[level].size() || !drawn(level, layer)) {
        return nullptr;
    }
    return heights_[level].data() + static_cast<size_t>(layer) * side_[level] * side_[level];
}

const uint8_t* GodotGrndRstResourceManager::get_normals(uint32_t level, uint32_t layer) const {
    if (level >= ase::kernel::HostRasterLevelsMax || layer >= held_[level].size() || !drawn(level, layer)) {
        return nullptr;
    }
    return normals_[level].data() +
           static_cast<size_t>(layer) * side_[level] * side_[level] * ase::kernel::HostRasterNormalBytes;
}

const uint8_t* GodotGrndRstResourceManager::get_holes(uint32_t level, uint32_t layer) const {
    if (level >= ase::kernel::HostRasterLevelsMax || layer >= held_[level].size() || !drawn(level, layer)) {
        return nullptr;
    }
    return holes_[level].data() + static_cast<size_t>(layer) * side_[level] * side_[level];
}

uint32_t GodotGrndRstResourceManager::take_changed(uint32_t level, uint32_t* layers, uint32_t capacity) {
    if (level >= ase::kernel::HostRasterLevelsMax || layers == nullptr) {
        return 0u;
    }
    auto& waiting = changed_[level];
    const auto taken = ase::math::min(capacity, static_cast<uint32_t>(waiting.size()));
    for (uint32_t at = 0u; at < taken; ++at) {
        layers[at] = waiting[at];
        listed_[level][waiting[at]] = 0u;
    }
    waiting.erase(waiting.begin(), waiting.begin() + taken);
    return taken;
}

bool GodotGrndRstResourceManager::get_height(double x, double z, double chunk_m, double& out) const {
    if (!(chunk_m > 0.0)) {
        return false;
    }
    const auto chunk_x = static_cast<int32_t>(ase::math::floor(static_cast<float>(x / chunk_m)));
    const auto chunk_z = static_cast<int32_t>(ase::math::floor(static_cast<float>(z / chunk_m)));
    for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax; ++level) {
        // The height of a place is the tile the store HOLDS for its chunk, never what the drawing shows: the centre is
        // set by the clip view each frame (set_centre), and a reader without a drawn frame - a host test, a stab
        // before the first frame, a patch outside the drawn ring - asks the same bytes (register B1567).
        const uint32_t layer = layer_of(level, chunk_x, chunk_z);
        if (layer == GODOT_GRND_RST_LAYER_NONE || held_[level][layer] == 0u || held_x_[level][layer] != chunk_x ||
            held_z_[level][layer] != chunk_z) {
            continue;
        }
        const uint32_t side = side_[level];
        const double spacing = chunk_m / static_cast<double>(side - 1u);
        const double column = (x - static_cast<double>(chunk_x) * chunk_m) / spacing;
        const double row = (z - static_cast<double>(chunk_z) * chunk_m) / spacing;
        const uint32_t last_cell = side - GODOT_GRND_RST_CELL_NODES_MIN;
        const auto column_floor = static_cast<uint32_t>(ase::math::floor(static_cast<float>(column)));
        const auto row_floor = static_cast<uint32_t>(ase::math::floor(static_cast<float>(row)));
        const uint32_t cell_col = ase::math::min(column_floor, last_cell);
        const uint32_t cell_row = ase::math::min(row_floor, last_cell);
        const double east = column - static_cast<double>(cell_col);
        const double north = row - static_cast<double>(cell_row);
        const size_t first = static_cast<size_t>(layer) * side * side;
        const uint8_t* holes = holes_[level].data() + first;
        const float* heights = heights_[level].data() + first;
        const uint32_t south_west = cell_row * side + cell_col;
        if (holes[south_west] == GODOT_GRND_RST_HOLE_OPEN) {
            return false;
        }
        const auto h00 = static_cast<double>(heights[south_west]);
        const auto h10 = static_cast<double>(heights[south_west + 1u]);
        const auto h01 = static_cast<double>(heights[south_west + side]);
        const auto h11 = static_cast<double>(heights[south_west + side + 1u]);
        // The south-west to north-east diagonal splits the cell: east of it the south-east triangle, else the north-west.
        out = east >= north ? h00 + east * (h10 - h00) + north * (h11 - h10)
                            : h00 + north * (h01 - h00) + east * (h11 - h01);
        return true;
    }
    return false;
}

bool GodotGrndRstResourceManager::get_cell(double x, double z, double chunk_m, double& out) const {
    if (!(chunk_m > 0.0)) {
        return false;
    }
    const auto chunk_x = static_cast<int32_t>(ase::math::floor(static_cast<float>(x / chunk_m)));
    const auto chunk_z = static_cast<int32_t>(ase::math::floor(static_cast<float>(z / chunk_m)));
    for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax; ++level) {
        // the held tile of the chunk, drawn or not, like get_height (register B1567)
        const uint32_t layer = layer_of(level, chunk_x, chunk_z);
        if (layer == GODOT_GRND_RST_LAYER_NONE || held_[level][layer] == 0u || held_x_[level][layer] != chunk_x ||
            held_z_[level][layer] != chunk_z) {
            continue;
        }
        const uint32_t side = side_[level];
        const size_t first = static_cast<size_t>(layer) * side * side;
        const double spacing = chunk_m / static_cast<double>(side - 1u);
        const double column = (x - static_cast<double>(chunk_x) * chunk_m) / spacing;
        const double row = (z - static_cast<double>(chunk_z) * chunk_m) / spacing;
        const uint32_t last_cell = side - GODOT_GRND_RST_CELL_NODES_MIN;
        const uint32_t cell_col = ase::math::min(static_cast<uint32_t>(ase::math::floor(static_cast<float>(column))),
                                                 last_cell);
        const uint32_t cell_row = ase::math::min(static_cast<uint32_t>(ase::math::floor(static_cast<float>(row))),
                                                 last_cell);
        const uint32_t south_west = cell_row * side + cell_col;
        if (holes_[level][first + south_west] == GODOT_GRND_RST_HOLE_OPEN) {
            return false;
        }
        // the node's own value: a class is the tile's whole number, a blend of two tiles would name neither
        out = static_cast<double>(heights_[level][first + south_west]);
        return true;
    }
    return false;
}

void GodotGrndRstResourceManager::clear_all() {
    for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax; ++level) {
        reach_[level] = 0u;
        window_[level] = 0u;
        side_[level] = 0u;
        held_x_[level].clear();
        held_z_[level].clear();
        held_[level].clear();
        listed_[level].clear();
        changed_[level].clear();
        heights_[level].clear();
        normals_[level].clear();
        holes_[level].clear();
    }
    centre_x_ = 0;
    centre_z_ = 0;
    centred_ = false;
    morph_m_ = 0.0f;
    chunk_m_ = 0.0f;
    tile_m_ = 0.0f;
    revision_ += 1u;  // an empty store is a change to every reader of its heights
}

uint32_t GodotGrndRstResourceManager::layer_of(uint32_t level, int32_t chunk_x, int32_t chunk_z) const {
    if (level >= ase::kernel::HostRasterLevelsMax || window_[level] == 0u) {
        return GODOT_GRND_RST_LAYER_NONE;
    }
    return wrap(chunk_x, window_[level]) + wrap(chunk_z, window_[level]) * window_[level];
}

bool GodotGrndRstResourceManager::drawn(uint32_t level, uint32_t layer) const {
    return held_[level][layer] != 0u && inside(level, held_x_[level][layer], held_z_[level][layer]);
}

uint32_t GodotGrndRstResourceManager::wrap(int32_t coordinate, uint32_t window) {
    const auto side = static_cast<int32_t>(window);
    return static_cast<uint32_t>(((coordinate % side) + side) % side);
}

bool GodotGrndRstResourceManager::inside(uint32_t level, int32_t chunk_x, int32_t chunk_z) const {
    const auto reach = static_cast<int32_t>(reach_[level]);
    return centred_ && ase::math::abs(chunk_x - centre_x_) <= reach && ase::math::abs(chunk_z - centre_z_) <= reach;
}

void GodotGrndRstResourceManager::remove_layer(uint32_t level, uint32_t layer) {
    const uint32_t nodes = side_[level] * side_[level];
    const size_t first = static_cast<size_t>(layer) * nodes;
    for (uint32_t node = 0u; node < nodes && first + node < heights_[level].size(); ++node) {
        heights_[level][first + node] = 0.0f;
        holes_[level][first + node] = 0u;
    }
    const size_t pair_first = first * ase::kernel::HostRasterNormalBytes;
    const uint32_t pairs = nodes * ase::kernel::HostRasterNormalBytes;
    for (uint32_t part = 0u; part < pairs && pair_first + part < normals_[level].size(); ++part) {
        normals_[level][pair_first + part] = 0u;
    }
    held_[level][layer] = 0u;
    list_layer(level, layer);
}

void GodotGrndRstResourceManager::list_layer(uint32_t level, uint32_t layer) {
    // every change to a held or drawn layer passes here, listed or already waiting: the readers of get_height see it
    revision_ += 1u;
    if (listed_[level][layer] == 0u) {
        listed_[level][layer] = 1u;
        changed_[level].push_back(layer);
    }
}

}  // namespace ase::adp::godot
