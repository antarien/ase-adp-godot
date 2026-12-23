#pragma once

/**
 * ASE GODOT ADAPTER - THE READER OF THE GROUND SKIN RASTER PORT
 *
 * @file        godot_grnd_rst_reader_class.hpp
 * @brief       GodotGrndRstReader - reads the changed tiles of the raster port of the host into a batch of tiles
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 1. ase-pl-ptg exports the height raster of the ground skin
 *              as a raster port of the host, one tile per chunk and drawing level; the host lists the tiles changed
 *              after a revision and reads one tile whole. The reader asks the revision of the port once per tick and
 *              reads only when it moved: the heads changed after the revision it holds, then every changed tile into a
 *              GodotGrndRstBatch (godot_grnd_rst_batch.hpp), a dropped tile (side 0) as a head without nodes. A tile
 *              the host dropped between the list and the read is skipped, its drop comes with the next revision. A
 *              revision below the held one is a restarted host: the reader starts again at 0 and reads every tile
 *              anew. A port the configuration does not name or the plugin does not offer yet reads as nothing. The
 *              reader computes no height, no normal and no level; it carries no Godot type.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-12-07
 * @modified    2026-12-07
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/kernel/kernel_embedded_host.hpp>
#include <ase/kernel/kernel_host_raster_tile.hpp>
#include <ase/kernel/kernel_types_port.hpp>

#include <ase/adp/godot/ground/godot_grnd_rst_batch.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** The held revision of the raster port and the list the changed heads are read into. */
class GodotGrndRstReader {
public:
    GodotGrndRstReader();

    /**
     * Read the tiles of `port` changed since the held revision onto the end of `batch`. Returns the first status of
     * the host that is neither Ok nor NotFound; Ok also for a port that is not named or not offered, or whose
     * revision did not move.
     */
    ase::kernel::HostStatus read(ase::kernel::KernelEmbeddedHost& host, const std::string& port,
                                 GodotGrndRstBatch& batch);

    /** The revision of the port whose tiles were all read. */
    [[nodiscard]] uint32_t get_revision() const;

    /** Forget the revision, as a host restart does: the next read takes every tile anew. */
    void clear();

private:
    uint32_t revision_ = 0u;                                // revision of the port whose tiles were all read
    std::vector<ase::kernel::KernelHostRasterTile> heads_;  // heads of the changed tiles, HostRasterTilesMax places
};

}  // namespace ase::adp::godot
