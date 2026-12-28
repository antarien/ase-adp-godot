/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_look_resource_manager.cpp
 * @brief       GodotHostResourceManager world views - patch, clock, organs, ground, water and sky
 * @description The getters the frame thread reads the world with: get_patch, get_patch_at, the lod, canopy and cap
 *              views, the stage hours of a patch, the picture, the clock, weather, arc, almanac and event codes,
 *              sap, material and loose soil, the organs and their instances, the knots, terrain and ground cells,
 *              the ground raster and its class store, the template mesh and
 *              the sky. Each reads the set the front holds through front_view, or the manager's own store before
 *              the first; soil_code and organ_word turn a soil word and an organ class into their code and word.
 *              They stood in godot_host_resource_manager.cpp; the split of that source by purpose
 *              (register D3291, P2115) lays them here, every body unchanged.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-27
 * @modified    2026-12-27
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   host thread                  frame thread
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ handover set   │ ───────> │ front_view: get_patch, get_clock,  │
 *   │ (back → front) │          │ get_terrain, get_sky               │
 *   └────────────────┘          └────────────────────────────────────┘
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
 * [ ] NO file-level static/constexpr (constants → types.hpp)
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

#include "godot_host_read_resource_manager.hpp"    // stage_named: the stage behind a position
#include "godot_host_thread_resource_manager.hpp"  // front_view, front_set, GodotHostWorker: the set the front holds

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager, GodotHostViews
#include <ase/adp/godot/ground/godot_grnd_rst_batch.hpp>        // GodotGrndRstBatch
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>  // GodotGrndRstResourceManager
#include <ase/adp/godot/patch/types.hpp>                        // GODOT_HOUR_NONE
#include <ase/adp/godot/port/organ/class/types.hpp>             // GODOT_ORGAN_COUNT, GODOT_DRAWN_COUNT
#include <ase/adp/godot/port/organ/word/types.hpp>              // GODOT_ORGAN_WORD_*: the word of each organ class
#include <ase/adp/godot/port/plant/types.hpp>                   // GODOT_KEY_STGE_GROW, GODOT_KEY_STGE_MTUR
#include <ase/adp/godot/tube/godot_knot_resource_manager.hpp>   // GodotKnotResourceManager

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <unordered_map>
#include <vector>

namespace ase::adp::godot {

/**
 * VIEWS - the records of the last snapshots
 *
 * The pointers are valid until the next advance(), boot() or clear_all(): every snapshot
 * rebuilds the views. Hold the id or the place, never the pointer, across frames.
 */
const VivariumPatchView* GodotHostResourceManager::get_patch(uint32_t object_id) const {
    const auto& patches = front_view(worker_, patches_, &GodotHostViews::patches_);
    const auto found = patches.find(object_id);
    return found == patches.end() ? nullptr : &found->second;
}

const VivariumPatchView* GodotHostResourceManager::get_patch_at(uint32_t place) const {
    const auto& places = front_view(worker_, places_, &GodotHostViews::places_);
    const auto found = places.find(place);
    return found == places.end() ? nullptr : get_patch(found->second);
}

/**
 * The graded level of the plant body of every graded patch, keyed by the patch's object id (flora.lod.v1,
 * RND_LOD_LEVEL and RND_LOD_FADE of ase-render-data, usecase:101657 grade plants by picture height). Read with
 * every snapshot; a patch without a record of the level port has no entry and draws its body whole.
 */
const std::unordered_map<uint32_t, VivariumLodView>& GodotHostResourceManager::get_lods() const {
    return front_view(worker_, lods_, &GodotHostViews::lods_);
}

/**
 * The canopy of the raster cell under every patch whose cell reports one, keyed by the patch's object id
 * (flora.cnpy.v1, GIS_CANOPY_LAI, GIS_CANOPY_HEIGHT and PLT_CONST_CNPY_LIGHT_EXT, LOD 5, usecase:100387 view the
 * plant). Read with every snapshot; a patch without a record draws no canopy dome.
 */
const std::unordered_map<uint32_t, VivariumCnpyView>& GodotHostResourceManager::get_cnpys() const {
    return front_view(worker_, cnpys_, &GodotHostViews::cnpys_);
}

/**
 * The cap radius of the fruit body of every patch whose species carries one, in metres, keyed by the patch's
 * object id (flora.cap.v1, PHY_CAP_RADIUS, usecase:101362 scale the organ templates). Read with every snapshot;
 * a patch without a record of the cap port has no entry and shows no fruit body.
 */
const std::unordered_map<uint32_t, double>& GodotHostResourceManager::get_caps() const {
    return front_view(worker_, caps_, &GodotHostViews::caps_);
}

// The game hour ase-plant forecasts the patch to reach the stage at a position of the stage record
// (usecase:101635, D2455): the grow position takes grow_at_h, the mature position mtur_at_h, by the key
// the position is read under; every other position and an unknown one have no forecast (GODOT_HOUR_NONE).
double GodotHostResourceManager::stage_due_h(const VivariumPatchView& patch, uint8_t position) const {
    if (stage_named(position, GODOT_KEY_STGE_GROW)) {
        return patch.grow_at_h;
    }
    if (stage_named(position, GODOT_KEY_STGE_MTUR)) {
        return patch.mtur_at_h;
    }
    return GODOT_HOUR_NONE;
}

// The growing days ase-plant reports the patch lacks to the stage at a position of the stage record when its
// growth time ends first (PLT_GROW_SHRT_D, register D2676): the stage is unreachable for this individual. Only
// the grow position carries one; a reachable stage, every other position and an unknown one give NaN.
double GodotHostResourceManager::stage_short_d(const VivariumPatchView& patch, uint8_t position) const {
    // Only the grow position has a lack: ase-plant forecasts the mature stage from the age, which always grows.
    if (!stage_named(position, GODOT_KEY_STGE_GROW)) {
        return std::nan("");
    }
    const auto& shorts = front_view(worker_, grow_shorts_, &GodotHostViews::grow_shorts_);
    const auto found = shorts.find(patch.object_id);
    return found == shorts.end() ? std::nan("") : found->second;
}

// The picture points of the patch (register F1958): the shoot height ase-phytomer measured and the game hours
// it answered for the two picture heights of ase-plant, as the last patch and forecast snapshots carried them.
// nullptr for a patch neither record has named yet; a value its record did not carry is NaN.
const VivariumPictureView* GodotHostResourceManager::get_picture(uint32_t object_id) const {
    const auto& pictures = front_view(worker_, pictures_, &GodotHostViews::pictures_);
    const auto found = pictures.find(object_id);
    return found == pictures.end() ? nullptr : &found->second;
}

bool GodotHostResourceManager::has_patch(uint32_t object_id) const {
    const auto& patches = front_view(worker_, patches_, &GodotHostViews::patches_);
    return patches.find(object_id) != patches.end();
}

uint32_t GodotHostResourceManager::patch_count() const {
    return static_cast<uint32_t>(front_view(worker_, patches_, &GodotHostViews::patches_).size());
}

const VivariumClockView& GodotHostResourceManager::get_clock() const {
    return front_view(worker_, clock_, &GodotHostViews::clock_);
}

/**
 * The weather of the sky as sky.weather.v1 and sky.weather.code.v1 showed it (usecase:5606 observe the sky,
 * N0449): the current kind, temperature and wind, the forecast of each coming period and ase-atmosphere's codes.
 * Read with every snapshot; `known` and `forecast_known` stay false while a port is not offered or its records
 * are not complete, and the HUD's bridge then draws the weather of SHA.
 */
const VivariumWeatherView& GodotHostResourceManager::get_weather() const {
    return front_view(worker_, weather_, &GodotHostViews::weather_);
}

/**
 * The sky arc as its three ports showed it (N0448, PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT): the shares of now of
 * flora.arc.v1, read in EVERY frame and never held to hud_refresh_ms; the occurrences of flora.almanac.v1, read
 * again only when the arc's number differs from the set held, so anchor and occurrences never come from two states;
 * and the codes of flora.event_code.v1 that name their kinds and rings. `known` stays false while a port is not
 * offered or files no record, and the HUD's bridge then draws the mockup's arc of SHA.
 */
const VivariumArcView& GodotHostResourceManager::get_arc() const {
    return front_view(worker_, arc_, &GodotHostViews::arc_);
}

const VivariumAlmanacView& GodotHostResourceManager::get_almanac() const {
    return front_view(worker_, almanac_, &GodotHostViews::almanac_);
}

const VivariumEventCodeView& GodotHostResourceManager::get_event_codes() const {
    return front_view(worker_, event_codes_, &GodotHostViews::event_codes_);
}

/**
 * The tap in the birch and its bark vessel as flora.sap.v1 showed them (N0457): running, the litres held now and
 * the litres held when full. Read with every snapshot; `known` stays false while the port is not offered or files
 * no record, and the HUD's bridge then draws the tap of SHA.
 */
const VivariumSapView& GodotHostResourceManager::get_sap() const {
    return front_view(worker_, sap_, &GodotHostViews::sap_);
}

/**
 * The material state of the ground as ptg.ground.matl.v1 showed it (PLAN_ASE_AMAS UC-AMAS-29, AC-AVT-ADP-GODOT-0043):
 * one square per owner on the ground with its rust share, humus tint and ore tint, read with every snapshot.
 * known stays false while the port is not offered; the ground then paints no material state.
 */
const VivariumMatlView& GodotHostResourceManager::get_matl() const {
    return front_view(worker_, matl_, &GodotHostViews::matl_);
}

/**
 * The looseness raster of the soil as flora.loose.v1 showed it (N0456): one cell per cell of the owner's ase-gis
 * layer, row by row from the south-west cell. Read with every snapshot; `known` stays false while the port is not
 * offered or files no cell, and the HUD's loose bridge then draws the mockup's grid.
 */
const VivariumLooseView& GodotHostResourceManager::get_loose() const {
    return front_view(worker_, loose_, &GodotHostViews::loose_);
}

/**
 * The looseness 0..1 of the cell that holds the world point `x`, `z` (N0456): the reader asks its cell, it never
 * computes one. NaN while the raster is not known or the point lies outside it.
 */
double GodotHostResourceManager::loose_at(double x, double z) const {
    const VivariumLooseView& loose = get_loose();
    if (!loose.known) {
        return std::nan("");
    }
    const int64_t column = std::llround((x - loose.west_x) / loose.cell_m);
    const int64_t row = std::llround((z - loose.south_z) / loose.cell_m);
    if (column < 0 || row < 0 || column >= loose.columns || row >= loose.rows) {
        return std::nan("");
    }
    return loose.loose[static_cast<size_t>(row * loose.columns + column)];
}

/**
 * The organs of one class (GODOT_ORGAN_*) as their port showed them. The organ ports are read
 * when a Dissemination run passed since the last read - the only schedule in which the modules
 * change the organ rows - so a frame without one reuses the views. An unknown class answers
 * an empty set.
 */
const std::vector<VivariumOrganView>& GodotHostResourceManager::get_organs(uint32_t organ_class) const {
    // An unknown class answers the empty set no_organs_: never an index past the store.
    return organ_class < GODOT_ORGAN_COUNT ? front_view(worker_, organs_, &GodotHostViews::organs_)[organ_class]
                                           : no_organs_;
}

/**
 * The instances of one drawn class (GODOT_ORGAN_* before the root) as their instance port showed
 * them, read together with the organs. A class the view does not draw answers an empty set.
 */
const std::vector<VivariumInstanceView>& GodotHostResourceManager::get_instances(uint32_t organ_class) const {
    return organ_class < GODOT_DRAWN_COUNT ? front_view(worker_, instances_, &GodotHostViews::instances_)[organ_class]
                                           : no_instances_;
}

/** Grows by one every time the organ views were read anew; the view rebuilds its geometry then. */
uint64_t GodotHostResourceManager::organ_generation() const {
    return front_view(worker_, organ_generation_, &GodotHostViews::organ_generation_);
}

/** The knots and feet of the bark tubes as the knot and foot ports showed them, read after the organs (N0543). */
const GodotKnotResourceManager& GodotHostResourceManager::knots() const {
    // with a host thread the knots came with the set the front holds; their generation only grows, since the back
    // that counts it lives as long as the front (boot_threaded)
    const GodotHostHandover* set = front_set(worker_);
    return set != nullptr && set->knots ? *set->knots : *knots_;
}

/**
 * The terrain samples of the ground as the terrain port showed them. Read like the organs: when a
 * GODOT_TERRAIN_SCHEDULE run passed since the last read, that frame and the next.
 */
const std::vector<VivariumTerrainView>& GodotHostResourceManager::get_terrain() const {
    return front_view(worker_, terrain_, &GodotHostViews::terrain_);
}

/**
 * The cells of the ground as the ground cell port showed them, read together with the terrain
 * samples their corners name.
 */
const std::vector<VivariumGroundCellView>& GodotHostResourceManager::get_ground_cells() const {
    return front_view(worker_, ground_cells_, &GodotHostViews::ground_cells_);
}

/** Grows by one every time the terrain views were read anew; the view rebuilds the ground then. */
uint64_t GodotHostResourceManager::terrain_generation() const {
    return front_view(worker_, terrain_generation_, &GodotHostViews::terrain_generation_);
}

/** Grows by one every time the caps (get_caps) differ from the last read or are cleared; the view fills the fruit
 *  bodies anew then (B1754), never once per frame. */
uint64_t GodotHostResourceManager::cap_generation() const {
    return front_view(worker_, cap_generation_, &GodotHostViews::cap_generation_);
}

/**
 * The window store of the ground skin raster (usecase:101339 show the ground around plant, PLAN_ASE_VIVARIUM_PHASE_11_TERR
 * T.7b): the tiles of the raster port per drawing level around the chunk of the figure. The view lays its windows,
 * sets their centre and takes the changed layers here; the tiles a tick read are laid down before it is handed out
 * (with a host thread when the front adopts the tick, without one here, from the batch this manager read).
 */
GodotGrndRstResourceManager& GodotHostResourceManager::ground_raster() {
    // With a host thread the store came whole with a set and the front holds it (advance_handover, lay_back_store).
    // Without one this manager read the batch itself and lays it into its own store here.
    if (worker_ && worker_->front_raster) {
        return *worker_->front_raster;
    }
    if (grnd_rst_batch_.reset || !grnd_rst_batch_.heads.empty() || grnd_rst_batch_.morph_m > 0.0f ||
        grnd_rst_batch_.chunk_m > 0.0f) {
        (void)grnd_rst_.store_batch(grnd_rst_batch_);
        grnd_rst_batch_ = GodotGrndRstBatch{};
    }
    return grnd_rst_;
}

/**
 * The window store of the ground skin raster as the last ground_raster of the frame laid it down, for the queries
 * of the view that read the ground height (picking, PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 5). It takes no batch.
 */
const GodotGrndRstResourceManager& GodotHostResourceManager::get_ground_raster() const {
    return worker_ && worker_->front_raster ? *worker_->front_raster : grnd_rst_;
}

/**
 * The window store of the levelling classes of the finest skin level (usecase:101339 show the ground around plant,
 * PLAN_ASE_VIVARIUM_PHASE_11_TERR T.25 point 2): one class per node as the height of a tile of the flat port, laid
 * down from the batch the ticks read, in the same windows as the skin so draw_ground_flat lays them under its tiles.
 */
GodotGrndRstResourceManager& GodotHostResourceManager::ground_flat() {
    // Like ground_raster: with a host thread the class store came whole with the set the front holds; without one
    // this manager read the class batch itself and lays it into its own store here.
    if (worker_ && worker_->front_flat) {
        return *worker_->front_flat;
    }
    if (grnd_flat_batch_.reset || !grnd_flat_batch_.heads.empty() || grnd_flat_batch_.morph_m > 0.0f ||
        grnd_flat_batch_.chunk_m > 0.0f) {
        (void)grnd_flat_.store_batch(grnd_flat_batch_);
        grnd_flat_batch_ = GodotGrndRstBatch{};
    }
    return grnd_flat_;
}

/**
 * The corners of the organ templates as the template corner port showed them, every code together
 * (usecase:101011 tessellate the organ templates). ase-render-data builds the templates once when the host
 * starts, so the ports are read with every snapshot until both carry a set, and not again until a
 * new host boots.
 */
const std::vector<VivariumTemplateCornerView>& GodotHostResourceManager::get_template_corners() const {
    return front_view(worker_, template_corners_, &GodotHostViews::template_corners_);
}

/** The triangles of the organ templates as the template triangle port showed them, read with the corners. */
const std::vector<VivariumTemplateTriangleView>& GodotHostResourceManager::get_template_triangles() const {
    return front_view(worker_, template_triangles_, &GodotHostViews::template_triangles_);
}

/** Grows by one every time the template views were read; the view rebuilds its plants then. */
uint64_t GodotHostResourceManager::template_generation() const {
    return front_view(worker_, template_generation_, &GodotHostViews::template_generation_);
}

/**
 * The sky and the light of the scene as the sky port showed them, read with every snapshot: four
 * records, a few numbers, and ase-pl-sky lays them anew every frame. known stays false until the
 * plugin's light pipeline has written its state and the port carries all four records.
 */
const VivariumSkyView& GodotHostResourceManager::get_sky() const {
    return front_view(worker_, sky_, &GodotHostViews::sky_);
}

/**
 * The ground code a word of the start configuration names (GODOT_SOIL_WORD_*);
 * GODOT_CODE_UNKNOWN for any other word. The one mapping of word to code - the node reads the
 * configuration with it, the self-test its table.
 */
uint8_t GodotHostResourceManager::soil_code(const std::string& word) {
    if (word == GODOT_SOIL_WORD_MEADOW) {
        return GODOT_SOIL_MEADOW;
    }
    if (word == GODOT_SOIL_WORD_FOREST) {
        return GODOT_SOIL_FOREST;
    }
    return GODOT_CODE_UNKNOWN;
}

/**
 * The word of an organ class (GODOT_ORGAN_*): the key of its port in the start configuration and
 * its record in the self-test table; "" for a number that is no class.
 */
const char* GodotHostResourceManager::organ_word(uint32_t organ_class) {
    /**
     * THE ORGAN CLASSES, a fixed mapping: the word of each class, index = GODOT_ORGAN_*. The same words name the
     * ports in the start configuration and the records in the self-test table.
     */
    constexpr const char* kOrganWords[GODOT_ORGAN_COUNT] = {
        GODOT_ORGAN_WORD_SEGMENT, GODOT_ORGAN_WORD_LEAF,  GODOT_ORGAN_WORD_MALE,
        GODOT_ORGAN_WORD_FEMALE,  GODOT_ORGAN_WORD_FRUIT, GODOT_ORGAN_WORD_ROOT};
    return organ_class < GODOT_ORGAN_COUNT ? kOrganWords[organ_class] : "";
}

}  // namespace ase::adp::godot
