/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW SCENE WATER
 *
 * @file        godot_vivarium_scene_water.cpp
 * @brief       VivariumView::fill_scene_water - the waters of the 3D scene a frame lays anew from the ports
 * @description The waters follow_scene (godot_vivarium_scene.cpp) hands on every frame: the skin under the water
 *              from the window store, the water of the brooks and the dug pits in their beds and floors (usecase:100399
 *              carry brook water), and the standing and frozen waters of H.13, the lake and pond bodies, the sea and
 *              the ice, each from its own port of ase-pl-water. Each is laid anew only when its port, the skin under it
 *              or the hue of a current cell moved, never once per frame.
 *
 *              WHY A UNIT OF ITS OWN: the water is one responsibility of the scene with its own ports, marks
 *              (VivariumWaterMarks) and log lines (`scene water`, `scene water kinds`); the ground, the plants, the
 *              light and the bodies on the patch stay in follow_scene. Cut out of godot_vivarium_scene.cpp when the
 *              fruit bodies there got their generation (B1754) and the file reached the dedication band.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @design      DSGN_066
 * @usecase     usecase:101650 - show the river water
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-12-04
 * @modified    2026-12-07
 * @version     00.00.01.00003 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_plant_scene.hpp>
#include <ase/adp/godot/godot_plant_brook.hpp>
#include <ase/adp/godot/godot_plant_water_kinds.hpp>
#include <ase/adp/godot/godot_vivarium_water_marks.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_lay.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/adp/godot/scene/types.hpp>

#include <godot_cpp/classes/time.hpp>

#include <cmath>
#include <cstdint>

namespace ase::adp::godot {

void VivariumView::fill_scene_water() {
    ::godot::Time* ticks = ::godot::Time::get_singleton();
    // the water of the brooks (usecase:100399 carry brook water): in every bed at its bed plus the depth ase-hydro
    // gives it, and in every pit ase-hydro fills at its floor plus the depth of its record (build_water_table,
    // D2506); laid anew when ase-hydro changed a stream or a pit, when a current cell answered a new hue of its
    // water (water.quality.v1 curr_hue_deg, the look ase-signature files per cell, CAUSA_ASE_SIGNATURE) or the
    // ground under the water moved, never once per frame
    const uint64_t streams = resources_.stream_generation();
    const uint64_t pits = resources_.pit_generation();
    const uint64_t currents = resources_.current_generation();
    const uint64_t glaciers = resources_.glacier_generation();
    // the ground under the water, from the window store of the skin (T.7b point 4): laid anew when the store moved or
    // a record that places a box did, before either water reads it; a skin unchanged under the boxes stays (F1665)
    // The host thread's two buffers alternate as the front's store, each counting its own revision (B2598): a revision
    // equal to the last one read says nothing once the store is another, so the store itself is followed as well.
    const GodotGrndRstResourceManager& raster_store = resources_.get_ground_raster();
    const uint64_t raster = raster_store.get_revision();
    const void* raster_at = &raster_store;
    const bool water_ports_moved = streams != scene_state_.water_marks_.streams || pits != scene_state_.water_marks_.pits ||
                                   glaciers != scene_state_.water_marks_.glaciers;
    bool water_ground_moved = false;
    if (raster != scene_state_.scene_raster_ || raster_at != scene_state_.scene_raster_store_ || water_ports_moved) {
        scene_state_.scene_raster_ = raster;
        scene_state_.scene_raster_store_ = raster_at;
        PlantMeshArrays laid;
        (void)lay_raster_ground(resources_.get_ground_raster(),
                                water_ground_boxes(resources_.get_streams(), resources_.get_pits(), resources_.get_glaciers()), laid);
        water_ground_moved = water_ground_due(scene_state_.water_marks_, water_ports_moved, laid, scene_state_.water_ground_);
        scene_state_.water_ground_revision_ += water_ground_moved ? 1u : 0u;  // a reader of the water ground derives anew (P0692)
    }
    if (water_ground_moved || currents != scene_state_.water_marks_.currents) {
        scene_state_.water_marks_.streams = streams;
        scene_state_.water_marks_.pits = pits;
        scene_state_.water_marks_.currents = currents;
        // the edge of the bridge for the groundwater beside a brook (N0484): the stream port carries no level
        // until ase-gis has mapped the cell at the start of the bed (GIS_HYD_CELL_LEVEL, filed by
        // WaterHostStrmExptSystem of ase-pl-water since H.8); logged once on its edge, the water stays in the beds
        // meanwhile
        constexpr const char* GAP_GROUNDWATER = "N0484";
        constexpr const char* GROUNDWATER_FIELD = "water.stream.v1.groundwater_level_m";
        bool groundwater = false;
        for (const VivariumStreamView& stream : resources_.get_streams()) {
            groundwater = groundwater || std::isfinite(stream.groundwater_level_m);
        }
        if (groundwater) {
            close_gap(GAP_GROUNDWATER, GROUNDWATER_FIELD);
        } else if (!resources_.get_streams().empty()) {
            open_gap(GAP_GROUNDWATER, GROUNDWATER_FIELD);
        }
        const uint64_t water_start_usec = ticks->get_ticks_usec();
        // the skin under the water as lay_raster_ground just laid it: the table reads its vertices, never the ports by
        // object id; the current cells hand every vertex of the brook water the hue of the nearest cell that
        // answered one
        const uint32_t wet = fill_plant_water(scene_state_.scene_, resources_.get_streams(), resources_.get_pits(),
                                              resources_.get_currents(), scene_state_.water_ground_);
        const uint64_t water_usec = ticks->get_ticks_usec() - water_start_usec;
        // THE MEASURING POINT OF H.3 (the 3 m pit beside the brook stands just below the brook stage): every pit
        // with the place, the open water and the ice its record carries, every brook with its depth and the table
        // beside its bed, so a picture of the pit is read against the numbers the view drew it from
        ::godot::String waters = " ground_still=" + ::godot::String::num_uint64(scene_state_.water_marks_.ground_still);
        for (const VivariumPitView& pit : resources_.get_pits()) {
            waters += " pit x=" + ::godot::String::num(pit.x, 2) + " z=" + ::godot::String::num(pit.z, 2) +
                      " depth_m=" + ::godot::String::num(pit.depth_m, 3) + " ice_m=" +
                      ::godot::String::num(pit.ice_m, 3);
        }
        for (const VivariumStreamView& stream : resources_.get_streams()) {
            waters += " brook depth_m=" + ::godot::String::num(stream.depth_m, 3) + " table_m=" +
                      ::godot::String::num(stream.groundwater_level_m, 3);
        }
        note("scene water cells " + ::godot::String::num_int64(static_cast<int64_t>(wet)) + " brooks " +
             ::godot::String::num_int64(static_cast<int64_t>(resources_.get_streams().size())) + " pits " +
             ::godot::String::num_int64(static_cast<int64_t>(resources_.get_pits().size())) +
             " fill_usec=" + ::godot::String::num_uint64(water_usec) + waters);
    }
    // the standing and frozen waters of H.13: the lake and pond bodies ase-terrain files at the top face of their
    // box, the sea at NN0 over every salt chunk, the ice over the ground of every chunk that holds it - each read
    // from its own port of ase-pl-water, each in its own shader; laid anew when one of the three ports moved or the
    // ground under the ice did, never once per frame. A record short of a value draws nothing (L-3) and opens the gap
    // of its port under the register task of H.13
    const uint64_t lakes = resources_.lake_generation();
    const uint64_t seas = resources_.sea_generation();
    if (water_kinds_due(scene_state_.water_marks_, water_ground_moved, !resources_.get_glaciers().empty(), lakes, seas, glaciers)) {
        scene_state_.water_marks_.lakes = lakes;
        scene_state_.water_marks_.seas = seas;
        scene_state_.water_marks_.glaciers = glaciers;
        const uint64_t kinds_start_usec = ticks->get_ticks_usec();
        const WaterKindsFilled kinds = fill_plant_water_kinds(scene_state_.scene_, resources_.get_lakes(), resources_.get_seas(),
                                                              resources_.get_glaciers(), scene_state_.water_ground_);
        const uint64_t kinds_usec = ticks->get_ticks_usec() - kinds_start_usec;
        constexpr const char* GAP_WATER_KINDS = "F1252";
        constexpr const char* LAKE_FIELD = "water.lake.v1";
        constexpr const char* SEA_FIELD = "water.sea.v1";
        constexpr const char* GLACIER_FIELD = "water.glacier.v1";
        if (kinds.lake_gaps > 0u) {
            open_gap(GAP_WATER_KINDS, LAKE_FIELD);
        } else if (kinds.lakes > 0u) {
            close_gap(GAP_WATER_KINDS, LAKE_FIELD);
        }
        if (kinds.sea_gaps > 0u) {
            open_gap(GAP_WATER_KINDS, SEA_FIELD);
        } else if (kinds.seas > 0u) {
            close_gap(GAP_WATER_KINDS, SEA_FIELD);
        }
        if (kinds.glacier_gaps > 0u) {
            open_gap(GAP_WATER_KINDS, GLACIER_FIELD);
        } else if (kinds.glaciers > 0u) {
            close_gap(GAP_WATER_KINDS, GLACIER_FIELD);
        }
        note("scene water kinds lakes " + ::godot::String::num_int64(static_cast<int64_t>(kinds.lakes)) + "/" +
             ::godot::String::num_int64(static_cast<int64_t>(resources_.get_lakes().size())) + " seas " +
             ::godot::String::num_int64(static_cast<int64_t>(kinds.seas)) + "/" +
             ::godot::String::num_int64(static_cast<int64_t>(resources_.get_seas().size())) + " glaciers " +
             ::godot::String::num_int64(static_cast<int64_t>(kinds.glaciers)) + "/" +
             ::godot::String::num_int64(static_cast<int64_t>(resources_.get_glaciers().size())) + " ice_tris " +
             ::godot::String::num_int64(static_cast<int64_t>(kinds.glacier_triangles)) + " fill_usec=" +
             ::godot::String::num_uint64(kinds_usec) + " ground_moves=" + ::godot::String::num_uint64(scene_state_.water_marks_.ground_moves));
    }
}

}  // namespace ase::adp::godot
