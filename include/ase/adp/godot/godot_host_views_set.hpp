#pragma once

/**
 * ASE GODOT ADAPTER - HOST VIEWS SET
 *
 * @file        godot_host_views_set.hpp
 * @brief       GodotHostViews - the set of views of the last snapshots the host's thread hands to the main thread
 * @description The views, their generation counters and the counters of the run that the back manager lays after every
 *              tick and the front manager takes by one pointer swap (P0749, host clock in the picture). One purpose of
 *              godot_host_views_class.hpp, cut off it by purpose (the header ratchet, WRFL_ASE_TIER_WIPE). The camp
 *              views are only declared here: the set holds them in vectors, and every unit that builds, moves or reads
 *              a set or a camp view includes godot_host_camp_view.hpp itself, so a field of a camp view compiles only
 *              the units that read it (register F2273).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-28
 * @modified    2026-12-28
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_arc_view.hpp>
#include <ase/adp/godot/godot_host_clock_view.hpp>
#include <ase/adp/godot/godot_host_current_view.hpp>
#include <ase/adp/godot/godot_host_figure_view.hpp>
#include <ase/adp/godot/godot_host_fire_view.hpp>
#include <ase/adp/godot/godot_host_groundwater_view.hpp>
#include <ase/adp/godot/godot_host_instance_view.hpp>
#include <ase/adp/godot/godot_host_loose_view.hpp>
#include <ase/adp/godot/godot_host_matl_view.hpp>
#include <ase/adp/godot/godot_host_organ_view_organ.hpp>
#include <ase/adp/godot/godot_host_patch_view.hpp>
#include <ase/adp/godot/godot_host_pit_view.hpp>
#include <ase/adp/godot/godot_host_rack_view.hpp>
#include <ase/adp/godot/godot_host_sap_view.hpp>
#include <ase/adp/godot/godot_host_seed_view.hpp>
#include <ase/adp/godot/godot_host_skill_view_class.hpp>     // VivariumSkillView and the other skill port views
#include <ase/adp/godot/godot_host_sky_view.hpp>
#include <ase/adp/godot/godot_host_stream_view.hpp>
#include <ase/adp/godot/godot_host_survival_view_class.hpp>  // VivariumSurvivalBodyView and the other survival port views
#include <ase/adp/godot/godot_host_template_view.hpp>
#include <ase/adp/godot/godot_host_terrain_view.hpp>
#include <ase/adp/godot/godot_host_unit_view.hpp>
#include <ase/adp/godot/godot_host_weather_view.hpp>
#include <ase/adp/godot/godot_water_kinds_reader.hpp>
#include <ase/adp/godot/port/clock/types.hpp>
#include <ase/adp/godot/port/ground/types.hpp>
#include <ase/adp/godot/port/organ/class/types.hpp>
#include <ase/adp/godot/lod/godot_host_lod_view.hpp>  // VivariumLodView, the level of a graded plant body (usecase:101657)
#include <ase/adp/godot/jump/godot_host_picture_view.hpp>  // VivariumPictureView, the picture points of a patch the height jump reads (F1958)
#include <ase/kernel/kernel_types_port.hpp>  // HostStatus, HostStatusOk: the answer of every call across the seam

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace ase::adp::godot {

struct VivariumCampBodyView;    // godot_host_camp_view.hpp: one camp part body of ingle.body.v1
struct VivariumCampRefuelView;  // godot_host_camp_view.hpp: one keeper laying wood of ingle.refuel.v1

/**
 * THE HAND-OVER OF A TICK (P0749): the views of the last snapshots, their generation counters and the counters of the
 * run, as one set the host's thread hands to the main thread. While the host ticks on a thread of its own, the manager
 * the main thread holds is the FRONT and a second manager of the same class, owned by that thread, is the BACK. The
 * back boots, ticks and reads the snapshots exactly as a manager always did; after every tick its members are laid
 * into one of these sets (GodotHostResourceManager::visit_views names each member once, beside this one) and the set
 * passes to the front by one pointer swap under a short lock; the front then takes it member by member with a move.
 * The front never calls the host, the back never serves the main thread, and no member is read by one thread while
 * the other writes it.
 */
struct GodotHostViews {
    std::unordered_map<uint32_t, VivariumPatchView>  patches_;
    std::unordered_map<uint32_t, uint32_t>           places_;      // place → object id of the last snapshot
    std::unordered_map<uint32_t, double>             caps_;        // patch object id → cap radius in metres of the cap port, last read (usecase:101362 scale the organ templates)
    uint64_t                                         cap_generation_ = 0;  // cap reads since the start that differed from the read before, or cleared it (B1754)
    std::unordered_map<uint32_t, double>             grow_shorts_; // patch object id → growing days the stand lacks to CRESCENDO (PLT_GROW_SHRT_D, forecast port, register D2676); a patch without an entry reaches it
    std::unordered_map<uint32_t, VivariumPictureView> pictures_;   // patch object id → shoot height of the patch record and the hours of the picture heights of the forecast record (register F1958)
    std::unordered_map<uint32_t, VivariumLodView>    lods_;        // patch object id → graded level of its plant body of the level port, last read (usecase:101657 grade plants by picture height)
    std::unordered_map<uint32_t, VivariumCnpyView>   cnpys_;       // patch object id → canopy of its raster cell of the canopy port, last read (usecase:100387 view the plant)
    VivariumClockView                                clock_;
    VivariumWeatherView                              weather_;     // the weather of the sky, last read (N0449)
    VivariumArcView                                  arc_;         // the shares of now of the sky arc, read every frame (N0448)
    VivariumAlmanacView                              almanac_;     // the occurrences of the set the arc's number names (N0448)
    VivariumEventCodeView                            event_codes_; // the codes the calendar numbers kinds and rings with (N0448)
    VivariumSapView                                  sap_;         // the birch's tap and bark vessel, last read (N0457)
    VivariumMatlView                                 matl_;        // the material state of the ground, last read (UC-AMAS-29)
    VivariumLooseView                                loose_;       // the soil's looseness raster, last read (N0456)
    std::vector<VivariumOrganView>                   organs_[GODOT_ORGAN_COUNT];  // index = GODOT_ORGAN_*
    std::vector<VivariumOrganView>                   no_organs_;  // the answer for an unknown class: always empty
    std::vector<VivariumInstanceView>                instances_[GODOT_DRAWN_COUNT];  // index = GODOT_ORGAN_* before the root
    std::vector<VivariumInstanceView>                no_instances_;  // the answer for a class not drawn: always empty
    uint64_t                                         organ_generation_ = 0;
    uint64_t                                         organ_runs_ = 0;  // GODOT_ORGAN_SCHEDULE runs at the last organ read
    uint32_t                                         organ_reads_due_ = 0;  // reads still owed for the last new run
    std::vector<VivariumTerrainView>                 terrain_;  // the samples of the ground, last read
    std::vector<VivariumGroundCellView>              ground_cells_;  // the cells of the ground, read with the samples
    uint64_t                                         terrain_generation_ = 0;
    uint64_t                                         terrain_runs_ = 0;  // GODOT_TERRAIN_SCHEDULE runs at the last terrain read
    uint32_t                                         terrain_reads_due_ = 0;  // reads still owed for the last new run
    std::vector<VivariumStreamView>                  streams_;  // the brooks with water, last read
    uint64_t                                         stream_generation_ = 0;
    std::vector<VivariumCurrentView>                 currents_;  // the river cells with flowing water, last read
    uint64_t                                         current_generation_ = 0;
    std::vector<VivariumPitView>                     pits_;      // the dug pits with their water, last read
    uint64_t                                         pit_generation_ = 0;
    std::vector<VivariumGroundwaterView>             groundwater_;  // the groundwater of every chunk, last read
    uint64_t                                         groundwater_generation_ = 0;
    std::vector<VivariumSaltView>                    salt_;      // the salt of every chunk, last read
    uint64_t                                         salt_generation_ = 0;
    GodotWaterKindsReader                            water_kinds_;  // the lakes, the sea and the glacier, last read (H.13)
    std::vector<VivariumTemplateCornerView>          template_corners_;    // the corners of the organ templates, every code
    std::vector<VivariumTemplateTriangleView>        template_triangles_;  // the triangles of the organ templates, every code
    uint64_t                                         template_generation_ = 0;
    VivariumSkyView                                  sky_;      // the sky and the light of the scene, last read
    uint64_t                                         star_generation_ = 0;  // star sets read since the start, never reset
    std::vector<VivariumSeedView>                    seeds_;    // the seed bodies, last read
    std::vector<VivariumRackView>                    racks_;    // the tool rack bodies, last read
    std::vector<VivariumUnitView>                    units_;    // the first load of every unit of the bundle, last read
    std::vector<VivariumSurvivalBodyView>            survival_bodies_;  // each figure's body of the survival body port, last read
    std::vector<VivariumSurvivalRestView>            survival_rests_;   // each figure's rest of the survival rest port, last read
    std::vector<VivariumSkillView>                   skills_;           // every learning entry of the skill port, last read
    std::vector<VivariumSkillBarView>                skill_bars_;       // every time slice of the skill bar port, last read
    std::vector<VivariumSkillSessView>               skill_sess_;       // every booked session of the skill session port, last read
    std::vector<VivariumSkillEventView>              skill_events_;     // every skill event of the skill event port, last read
    std::vector<VivariumSkillLevelView>              skill_levels_;     // the perception stage of each figure of the flora skill port, last read
    std::vector<VivariumSurvivalFoodView>            survival_foods_;   // the spoil of each figure's food of the survival food port, last read
    std::vector<VivariumSurvivalComfortView>         survival_comforts_;  // the comfort zone of each figure's body values of the survival comfort port, last read
    std::vector<VivariumSurvivalDangerView>          survival_dangers_;   // the bad ends of each figure's body values of the survival danger port, last read
    std::vector<VivariumSurvivalSmokeView>           survival_smokes_;  // the soot in the air of each figure's cell of the survival smoke port, last read
    std::vector<VivariumSurvivalFireView>            survival_fires_;   // every fire cell of the fire port, last read
    std::vector<VivariumCampBodyView>                camp_bodies_;      // every camp part body of ingle.body.v1, last read
    std::vector<VivariumCampRefuelView>              camp_refuels_;     // every keeper laying wood of ingle.refuel.v1, last read
    std::vector<VivariumFigureView>                  figures_;  // the figures of the body port, last read
    VivariumFigureCameraView                         figure_camera_;  // the player camera of the camera port, last read
    std::vector<VivariumFigureGearView>              figure_gear_;    // the pieces of the gear port, last read
    VivariumFigureCodeView                           figure_code_;    // the codes of the code port, last read
    std::vector<VivariumFigureBumpView>              figure_bumps_;   // the bumps of the boundary port, last read
    std::vector<VivariumFigureStandView>             figure_stands_;  // the stands of the stand port, last read
    const char*                                      failure_step_ = nullptr;
    ase::kernel::HostStatus                          failure_status_ = ase::kernel::HostStatusOk;
    double                                           elapsed_in_s_ = 0.0;
    double                                           pending_s_ = 0.0;   // filed real seconds of a return not laid yet
    double                                           return_real_s_ = 0.0;  // real position a long frame filed, 0 while no return is open
    uint64_t                                         tick_count_ = 0;
    uint32_t                                         last_steps_ = 0;
    uint64_t                                         tick_serial_ = 0;   // host ticks run since boot, one per advance that reached the host (P0749)
    uint64_t                                         tick_usec_ = 0;     // wall time of the last of them: advance + snapshots, on the thread that ran them
};

}  // namespace ase::adp::godot
