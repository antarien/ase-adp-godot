#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_grnd_rst_resource_manager.hpp
 * @brief       GodotGrndRstResourceManager - one window of chunk tiles per drawing level, the bytes the textures take
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b points 1 and 5. Every drawing level of the ground skin is one
 *              window of (2 x reach + 1) by (2 x reach + 1) chunks around the chunk of the figure: level 0 one
 *              chunk, the coarser ones the rings ase-render-data lays its tiles in. A chunk finds its layer by
 *              wrapping its coordinates into the window, so a figure that changes its chunk moves the window and
 *              only the chunks that enter it are written; a chunk that leaves frees its layer and lists it as
 *              changed. A tile of the raster port of the host is laid down byte for byte: heights, the two normal
 *              bytes and the hole byte of every node, as the port brings them. The store computes no height, no
 *              normal and no level (INST_ASE_ECS, the adapter is a translation, never a simulation); the drawing
 *              level and its side come with the tiles, the reach of every window from the configuration of the
 *              scene. It lives OUTSIDE every ECS registry and carries no Godot type.
 *
 *              The layers a call changed are listed per level until the drawing takes them, so the texture array
 *              of a level is written layer by layer, never whole. Picking, the foot of the figure and the marks on
 *              the ground ask the height of a place here (get_height), from the same bytes the texture carries.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-12-02
 * @version     00.00.02.00003 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *   A tile is up to 257 x 257 nodes, far beyond what a component may carry. The nodes live here, one layer per
 *   chunk of a window; the drawing knows a layer only by its uint32_t number and the level.
 *
 * THE CHUNK FINDS ITS LAYER BY ARITHMETIC. The window wraps chunk x and chunk z around its side, so the layer of a
 *   chunk needs no search and two chunks of one window never share a layer. A layer remembers which chunk it holds,
 *   so a lookup asks whether the layer is that chunk's own before it reads.
 *
 * THREADING: Godot main thread only, deliberately no lock - the port is read in the frame of the view.
 *
 * USAGE:
 *   // VivariumView::ready() (Godot's _ready)
 *   GodotGrndRstResourceManager skin;              // member of the view: no global, no singleton
 *   skin.lay_level(level, reach);                  // once per drawing level, the reach from the configuration
 *
 *   // VivariumView::process (Godot's _process)
 *   skin.set_centre(chunk_x, chunk_z);             // the chunk of the figure
 *   skin.store_tile(head, heights, normals, holes);  // every tile the port lists as changed
 *   const uint32_t taken = skin.take_changed(level, layers, capacity);  // the layers the texture rewrites
 *
 * THIS IS NOT A COMPONENT!
 *
 * ECS RESOURCE MANAGER HEADER COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Header contains ONLY declarations (implementations in .cpp!)
 * [ ] Thread-safe method signatures (const where possible)
 * [ ] store_*(), get_*(), remove_*(), has_*() method pattern
 * [ ] clear_all() for shutdown cleanup
 * [ ] Private mutex for thread safety
 * [ ] Private maps for resource storage
 * [ ] NO inline implementations (prevents mass rebuilds!)
 */

#include <ase/adp/godot/ground/godot_grnd_rst_reader.hpp>
#include <ase/kernel/kernel_host_raster.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

/** The tiles of the ground skin per drawing level in a window around the chunk of the figure (NOT ECS!). */
class GodotGrndRstResourceManager {
public:
    GodotGrndRstResourceManager();

    /**
     * Lay the window of `level`: (2 x reach + 1) squared layers, every layer empty. The side of its tiles comes
     * with the first tile of the level. False for a level at or above HostRasterLevelsMax or a reach above
     * GODOT_GRND_RST_REACH_MAX; the window stays as it was.
     */
    bool lay_level(uint32_t level, uint32_t reach);

    /**
     * Move every window to the chunk of the figure. The centre decides only what is drawn: a held layer whose chunk
     * enters or leaves its window is listed as changed, so the drawing writes it as its tile or as open ground; no
     * tile is dropped, since ase-render-data sends a tile once and drops it itself (a head with side 0). Returns the
     * layers listed over all levels.
     */
    uint32_t set_centre(int32_t chunk_x, int32_t chunk_z);

    /**
     * Lay down one tile of the port: heights, normals and holes of side x side nodes, as the port read gives
     * them, on the layer its chunk wraps to, whatever the centre: a tile that comes before the figure's chunk is
     * known, or for a ring the figure is walking into, waits there until the centre draws it. A head with side 0
     * removes the tile. Returns the layer written or emptied, GODOT_GRND_RST_LAYER_NONE when the level has no window,
     * the side is below GODOT_GRND_RST_CELL_NODES_MIN or above HostRasterSideMax, or a block is missing.
     */
    uint32_t store_tile(const ase::kernel::KernelHostRasterTile& head, const float* heights, const uint8_t* normals,
                        const uint8_t* holes);

    /**
     * Lay down every tile of a batch of the host's thread in its order (store_tile per head; the nodes of the heads
     * with a side follow each other in the blocks). A batch with reset set first removes every tile the store holds,
     * the windows stay laid. A batch that carries the reach of a level lays that window first when its reach moved
     * (the window of every level comes from the ground skin port of ase-pl-ptg, never from a configuration), and a
     * chunk edge replaces the one held. Returns the tiles the store took, written or removed; a batch whose blocks
     * end before its heads do stops at the first head without its nodes.
     */
    uint32_t store_batch(const GodotGrndRstBatch& batch);

    /** The chunk coordinate a 16-bit key of the port carries, with its sign. */
    static int32_t get_chunk_of_key(uint32_t key);

    /** The chunks per side of the window of `level`; 0 for a level without a window. */
    uint32_t get_window(uint32_t level) const;

    /** The nodes per tile side of `level`, 0 before its first tile. */
    uint32_t get_side(uint32_t level) const;

    /** The layer the chunk takes in the window of `level`, held or not; GODOT_GRND_RST_LAYER_NONE outside it. */
    uint32_t get_layer(uint32_t level, int32_t chunk_x, int32_t chunk_z) const;

    /** Whether the layer of the chunk holds that chunk's tile. */
    bool has_tile(uint32_t level, int32_t chunk_x, int32_t chunk_z) const;

    /**
     * Whether any layer of `level` holds a tile, drawn or not: the skin has ground to lay once the first tile of the
     * finest level landed, whatever the centre. False for a level at or above HostRasterLevelsMax.
     */
    bool holds_tiles(uint32_t level) const;

    /** The heights of one layer, side x side nodes row by row; nullptr without a tile. */
    const float* get_heights(uint32_t level, uint32_t layer) const;

    /** The normal bytes of one layer, HostRasterNormalBytes per node; nullptr without a tile. */
    const uint8_t* get_normals(uint32_t level, uint32_t layer) const;

    /** The hole bytes of one layer, one per node; nullptr without a tile. */
    const uint8_t* get_holes(uint32_t level, uint32_t layer) const;

    /**
     * The layers of `level` changed since the last take, into `layers` up to `capacity`; the taken ones leave
     * the list. Returns how many were written.
     */
    uint32_t take_changed(uint32_t level, uint32_t* layers, uint32_t capacity);

    /**
     * The height of the ground at a world place, from the finest level that holds its chunk, on the triangles of
     * the south-west to north-east split grid the shader draws. False where no level holds the chunk or the cell
     * is open. `chunk_m` is the edge of one chunk in metres; node 0 of a chunk stands at chunk x chunk_m.
     */
    bool get_height(double x, double z, double chunk_m, double& out) const;

    /**
     * The value of the south-west node of the cell a world place lies in, from the finest level that holds its
     * chunk, never blended with its neighbours: the store of the levelling classes files on every node the class of
     * the tile its cell lies in (T.25 point 2), so this is the class of the tile under the place. False where no
     * level holds the chunk or the cell is open.
     */
    bool get_cell(double x, double z, double chunk_m, double& out) const;

    /**
     * The width in metres of the band in which every ring of the skin blends into the next coarser level, as the
     * ground skin port of ase-pl-ptg last carried it (T.7b point 3); 0 before the first band came.
     */
    float get_morph_band() const;

    /**
     * The edge of one chunk in metres (knots times knot spacing of ase-gis), as the ground skin port last carried
     * it; 0 before the first came. The drawing lays the world place of every node with it.
     */
    float get_chunk_m() const;

    /**
     * The edge of one levelling tile in metres (TER_CONST_FLAT_TILE_M of ase-terrain), as the ground skin port last
     * carried it; 0 before the first came. The GroundReticle snaps flatten, lower and raise to the nearest corner of
     * this raster (T.25 point 5), the raster ase-terrain snaps the stab to.
     */
    float get_tile_m() const;

    /**
     * The count of changes to what the store holds and draws: it moves with every layer listed as changed (a tile
     * written or removed, a chunk entering or leaving its window) and with clear_all, never back. A reader that lays
     * something on the heights of get_height lays it anew only when this moved (UiGround, T.7b point 5).
     */
    uint64_t get_revision() const;

    /** Every window empty, no centre, no band, no chunk edge. */
    void clear_all();

private:
    /** The layer a chunk wraps to in the window of `level`, whatever the centre; GODOT_GRND_RST_LAYER_NONE without a window. */
    uint32_t layer_of(uint32_t level, int32_t chunk_x, int32_t chunk_z) const;

    /** Whether a held layer shows its chunk: the chunk lies inside the window around the centre. */
    bool drawn(uint32_t level, uint32_t layer) const;

    /** The place of one coordinate in a window of `window` chunks per side, by wrapping. */
    static uint32_t wrap(int32_t coordinate, uint32_t window);

    /** Whether a chunk lies inside the window of `level` around the centre. */
    bool inside(uint32_t level, int32_t chunk_x, int32_t chunk_z) const;

    /** Free one layer of one level and list it as changed. */
    void remove_layer(uint32_t level, uint32_t layer);

    /** List a layer as changed once. */
    void list_layer(uint32_t level, uint32_t layer);

    std::vector<uint32_t> reach_;                    // chunks every window reaches from its centre
    std::vector<uint32_t> window_;                   // chunks per side of every window, 0 = no window
    std::vector<uint32_t> side_;                     // nodes per tile side of every level
    std::vector<std::vector<int32_t>> held_x_;       // per level and layer: chunk x the layer holds
    std::vector<std::vector<int32_t>> held_z_;       // per level and layer: chunk z the layer holds
    std::vector<std::vector<uint8_t>> held_;         // per level and layer: 1 while the layer holds a tile
    std::vector<std::vector<uint8_t>> listed_;       // per level and layer: 1 while the layer waits in changed_
    std::vector<std::vector<uint32_t>> changed_;     // per level: the layers changed since the last take
    std::vector<std::vector<float>> heights_;        // per level: side x side heights of every layer
    std::vector<std::vector<uint8_t>> normals_;      // per level: side x side x HostRasterNormalBytes of every layer
    std::vector<std::vector<uint8_t>> holes_;        // per level: side x side hole bytes of every layer
    int32_t centre_x_ = 0;                           // chunk x of the figure
    int32_t centre_z_ = 0;                           // chunk z of the figure
    bool centred_ = false;                           // whether a centre was set since the last clear
    float morph_m_ = 0.0f;                           // the blend band of the skin, metres, 0 = none came yet
    float chunk_m_ = 0.0f;                           // the edge of one chunk, metres, 0 = none came yet
    float tile_m_ = 0.0f;                            // the edge of one levelling tile, metres, 0 = none came yet
    uint64_t revision_ = 0u;                         // changes listed since the store was made (get_revision)
};

}  // namespace ase::adp::godot
