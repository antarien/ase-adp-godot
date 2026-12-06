#pragma once

/**
 * ASE GODOT ADAPTER - HOST START OPERATIONS
 *
 * @file        godot_host_start_ops.hpp
 * @brief       The submit operation names of the start configuration, read only by the units that submit
 * @description One purpose of the dissolved godot_host_start_config.hpp (WRFL_ASE_TIER_WIPE, the header ratchet): the
 *              names of the submit operations the view hands to the owners through their host ports, filled from the
 *              operations block of res://config/vivarium_start.json and from the figure block. VivariumStartConfig
 *              holds them behind a shared pointer, so only the units that read or write an operation name include
 *              this header, and a new operation compiles those units again, never every unit of the manager.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @register    carrier B2155
 * @created     2026-12-05
 * @modified    2026-12-05
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <string>

namespace ase::adp::godot {

/** The submit operations of the start configuration, one name per operation the view submits. */
struct VivariumStartOps {
    std::string op_measure;         // submit operation that reports eye height and height of a figure's skeleton
    std::string op_bind;             // submit operation that binds a figure to the area plate it stands on (07.7, usecase:101612)
    std::string op_spawn;           // submit operation that asks for the figure of a seat at a place, and for each animal on the spawn port of ase-pl-fauna (FAUNA_HOST_OP_SPAWN)
    std::string op_steer;            // submit operation that leads the figure with the stick
    std::string op_turn;             // submit operation that turns the player camera by a drag
    std::string op_switch;           // submit operation that moves the active mark between fixed view and player camera
    std::string op_release;          // submit operation that hands the soul of the figure to the AI (SS/PC to AI/PC)
    std::string op_seize;            // submit operation that takes the soul of the figure back (AI/PC to SS/PC)
    std::string op_hold;             // submit operation that puts an item into the right hand of the figure (07.10)
    std::string op_drop;             // submit operation that empties the right hand of the figure (07.10)
    std::string op_don;              // submit operation that puts an item on the back of the figure (N0590, usecase:101332)
    std::string op_fill;             // submit operation that fills the vessel in the figure's hand at the brook (07.14)
    std::string op_drain;            // submit operation that lets litres of the vessel in the figure's hand go (07.14)
    std::string op_stock;            // submit operation that lays one piece of food into the figure's bag (T.8)
    std::string op_irrigate;        // submit operation that pours on one patch
    std::string op_prune;            // submit operation that cuts the branch an internode sits on (03.10 step 9)
    std::string op_level;            // submit operation that levels the ground of one patch (03.8 point 2)
    std::string op_vertex;           // submit operation that stabs one corner of the levelling raster at a place (T.29, ptg.flatten.v1 kind vertex)
    std::string op_loosen;           // submit operation that loosens a block of the topsoil at a place (a hoe stroke, B0649)
    std::string op_pace;             // submit operation that runs the host's game clock at a time scale (debug time lapse)
    std::string op_seek;             // submit operation that moves the host's game clock to an absolute game hour (a host joining a world)
    std::string op_seek_date;        // submit operation that moves the host's game clock to a SURA date, ase-calendar computes its hour
    std::string op_seek_event;       // submit operation that moves the host's game clock to the next occurrence of an event kind, ase-calendar computes its date and lead
    std::string op_seek_weather;     // submit operation that has ase-atmosphere hold the air of a named weather case through the weather port (debug mode, B2155)
    std::string op_real;             // submit operation that files the host's real seconds since its start (a return from the background is one such filing)
    std::string op_shape;            // submit operation that sets the height amplitude and the ground level of the relief
    std::string op_view;             // submit operation that tells the engine where the view's camera stands (level of detail)
    std::string op_lay;              // submit operation that lays one patch, the ground square or a brook
};

}  // namespace ase::adp::godot
