#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_resource_manager_class.hpp
 * @brief       GodotHostResourceManager - External resource manager for the embedded ASE host of AseVivariumView
 * @description Holds the ONE std::unique_ptr<ase::kernel::KernelEmbeddedHost> of a Vivarium
 *              view, the start configuration it was booted with, the bundle it loaded, the views
 *              of the last snapshots of the patch, clock, organ and template ports, and the queue of
 *              log lines the host's logging thread hands over. Lives OUTSIDE every ECS registry - the
 *              App inside the host keeps its own - and carries no Godot type, so its tests run
 *              against the real bundle without Godot.
 *              THE CLASS STANDS APART FROM ITS VIEWS: the start configuration and each port view stand in a
 *              sub-header of their own (godot_host_start_config.hpp, godot_host_*_view.hpp), which the units
 *              that draw from them include directly; godot_host_resource_manager.hpp only collects them. This
 *              header holds the class and the survival body view, and only the units that name the class
 *              include it, so a new member or a new field of the body view compiles them and no other unit
 *              (wipe_guard.py ratchet, operator decision 2026-11-21; data/probes/b0680_class_reach.py counts
 *              them).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-11-21
 * @modified    2026-12-18
 * @version     00.00.07.00028 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   Godot node (OOP)             ResourceManager (NOT ECS!)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ uint32_t       │ ───────> │ map<uint32_t, VivariumPatchView>   │
 *   │ selected_id    │          │ unique_ptr<KernelEmbeddedHost>     │
 *   └────────────────┘          └────────────────────────────────────┘
 *                                          ▲
 *   Host log sink (any thread)             │
 *   ┌────────────────┐                     │
 *   │ queue_log_line │ ────────────────────┘
 *   │                │   written at once: logcat or the console
 *   └────────────────┘   .get_patch(selected_id)
 *
 * USAGE:
 *   // VivariumView::ready() (Godot's _ready) - play mode only, never in the editor
 *   GodotHostResourceManager resources;          // member of the view: no global, no singleton
 *   resources.boot(config);                      // factory: create, data root, load the set, start
 *
 *   // VivariumView::process (Godot's _process)
 *   resources.advance(elapsed_s);                // the real time since the last frame, never capped
 *   const VivariumPatchView* patch = resources.get_patch(selected_id);
 *
 *   // Reiniciar and VivariumView::exit_tree() (Godot's _exit_tree)
 *   resources.clear_all();                       // the binding teardown, idempotent
 *
 * THIS IS NOT A COMPONENT!
 * This class holds an external C++ object (the embedded host, its units, its logger). The node
 * stores ONLY uint32_t object ids, the manager owns everything behind them.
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

#include <ase/adp/godot/godot_cycle_measure.hpp>
#include <ase/adp/godot/godot_figure_step.hpp>  // FigureStepRing, FigureDrawClock: the fixed states and the draw clock of the figures (PLAN_ASE_TICK T.4, T.5)
#include <ase/adp/godot/godot_host_bundle_info.hpp>
#include <ase/adp/godot/godot_host_arc_view.hpp>
#include <ase/adp/godot/godot_host_clock_view.hpp>
#include <ase/adp/godot/godot_host_figure_view.hpp>
#include <ase/adp/godot/godot_host_fire_view.hpp>
#include <ase/adp/godot/godot_host_instance_view.hpp>
#include <ase/adp/godot/godot_host_organ_view_organ.hpp>
#include <ase/adp/godot/godot_host_patch_view.hpp>
#include <ase/adp/godot/godot_host_camp_view.hpp>
#include <ase/adp/godot/godot_host_rack_view.hpp>
#include <ase/adp/godot/godot_host_seed_view.hpp>
#include <ase/adp/godot/godot_host_self_test.hpp>
#include <ase/adp/godot/godot_host_unit_view.hpp>
#include <ase/adp/godot/godot_host_sky_view.hpp>
#include <ase/adp/godot/godot_host_start_record.hpp>
#include <ase/adp/godot/godot_host_stream_view.hpp>
#include <ase/adp/godot/godot_host_current_view.hpp>
#include <ase/adp/godot/godot_host_pit_view.hpp>
#include <ase/adp/godot/godot_host_groundwater_view.hpp>
#include <ase/adp/godot/godot_host_sap_view.hpp>
#include <ase/adp/godot/godot_host_matl_view.hpp>
#include <ase/adp/godot/godot_host_loose_view.hpp>
#include <ase/adp/godot/godot_host_template_view.hpp>
#include <ase/adp/godot/godot_host_terrain_view.hpp>
#include <ase/adp/godot/godot_host_weather_view.hpp>
#include <ase/adp/godot/godot_water_kinds_reader.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_reader.hpp>            // GodotGrndRstReader, GodotGrndRstBatch: the raster port of the ground skin (T.7b)
#include <ase/adp/godot/ground/godot_grnd_mic_reader.hpp>            // GodotGrndMicReader: the micro raster port of the ground skin (P.6 point 7)
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>  // GodotGrndRstResourceManager: its window store (T.7b)
#include <ase/adp/godot/port/clock/types.hpp>
#include <ase/adp/godot/port/ground/types.hpp>
#include <ase/adp/godot/port/organ/class/types.hpp>
#include <ase/adp/godot/lod/godot_host_lod_view.hpp>  // VivariumLodView, the level of a graded plant body (usecase:101657)
#include <ase/adp/godot/jump/godot_host_picture_view.hpp>  // VivariumPictureView, the picture points of a patch the height jump reads (F1958)
#include <ase/kernel/kernel_embedded_host.hpp>
#include <ase/kernel/kernel_host_port.hpp>
#include <ase/kernel/kernel_types.hpp>

#include <atomic>
#include <cstdint>
#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace ase::adp::godot {

/**
 * The body of one figure as the last snapshot of the survival body port showed it - a copy (PLAN_ASE_VIVARIUM_PHASE_06_HUD
 * U01, U03 and U05, N0530). ase-metabolism writes the MTB_* values per figure, its felt temperature from the ase-gis
 * layer GIS_LOCAL_TEMP; the port lays them per figure. A key the record does not carry stands as NaN, and the rail
 * does not show that row. The view computes none of the values.
 */
struct VivariumSurvivalBodyView {
    uint32_t object_id = 0;        // the figure the body belongs to
    double   effective_temp = 0.0; // MTB_EFFECTIVE_TEMP: the felt temperature in degrees
    double   temp_stress = 0.0;    // MTB_TEMP_STRESS: 0 to 1
    double   hunger = 0.0;         // MTB_HUNGER: 0 to 100
    double   thirst = 0.0;         // MTB_THIRST: 0 to 100
    double   energy = 0.0;         // MTB_ENERGY: 0 to 100
    double   fatigue = 0.0;        // MTB_FATIGUE: 0 to 1
    double   health = 0.0;         // MTB_HEALTH: 0 to 100
    double   poisoned = 0.0;       // TAG_MTB_POISONED: 1 or 0 by its rule in hub_thresholds.json (U02)
    double   bleeding = 0.0;       // TAG_MTB_BLEEDING: 1 or 0
    double   emaciated = 0.0;      // TAG_MTB_EMACIATED: 1 or 0
    double   well_rested = 0.0;    // TAG_MTB_WELL_RESTED: 1 or 0
    double   breath = 0.0;         // GIS_LOCAL_BREATH: the air at the figure, 0 normal or better to 1 none (N0532)
};

/**
 * The rest of one figure as the last snapshot of the survival rest port showed it - a copy (PLAN_ASE_VIVARIUM_PHASE_06_HUD
 * U05, N0555). ase-metabolism derives both values from the action ase-bdi chose (BDI_CONST_ACTION_WAIT and
 * BDI_CONST_ACTION_SLEEP); a port of its own, because the body record is full at the width of the host. A key the
 * record does not carry stands as NaN, and the rest card keeps the mockup's pose for it.
 */
struct VivariumSurvivalRestView {
    uint32_t object_id = 0;        // the figure the rest belongs to
    double   is_resting = 0.0;     // MTB_IS_RESTING (MetabolismRstSystem, 2 Hz): 1 while the figure rests, else 0 (U05, T0307)
    double   sleeping = 0.0;       // MTB_IS_SLEEPING (MetabolismRstSystem): 1 while the resting figure sleeps, else 0 (U05, N0555)
    double   rest_quality = 0.0;   // MTB_REST_QUALITY (MetabolismHubDrvPubSystem): 0 to 1, the side of the sleep (FIRECAMP T.11, N0578)
    double   rest_target = 0.0;    // MTB_CONST_REST_QUALITY_TARGET on GLOBAL: the rest quality of good rest (T.11, N0578)
};

/**
 * One learning entry of a figure as the last snapshot of the skill port showed it - a copy (usecase:101305,
 * MIG_ASE_SKILL_RSM B3). ase-skill measures every value; ase-pl-avatar lays one record per entry (avatar.skill.v1) and
 * replaces the whole set in every Regulation pass (2 Hz). The adapter counts nothing. A key the record does not carry
 * stands as NaN.
 */
struct VivariumSkillView {
    uint32_t object_id = 0;        // the entry entity of the learning entry
    double   bearer = 0.0;         // the figure entity id the entry belongs to
    double   action = 0.0;         // BDI_CONST_ACTION_*: the acted action code the entry learns (its skill_id)
    double   phase = 0.0;          // 0 active, 1 after-run, 2 relearn, 3 locked, 4 dormant
    double   ses = 0.0;            // session seconds
    double   dcd = 0.0;            // remaining grace seconds
    double   dcd_max = 0.0;        // grace length, seconds: no key, rsm_grace_length(dcd, dcd_shr)
    double   dcd_shr = 0.0;        // the share of the grace left, 0 to 1, as the server computed it (grace_remaining / grace)
    double   acd = 0.0;            // fluctuation_current
    double   acd_max = 0.0;        // fluctuation_max
    double   tuc = 0.0;            // seconds
    double   tuc_max = 0.0;        // seconds
    double   tul = 0.0;            // seconds
    double   qnt = 0.0;            // seconds the running time slice has run
    double   qnt_max = 0.0;        // length of the running time slice, seconds: no key, rsm_slice_length(qnt, qnt_left)
    double   qnt_left = 0.0;       // seconds until the running time slice ends: the QNT cell (avatar.skill.qnt.v1)
    double   qnt_shr = 0.0;        // the share of the running time slice that has run, 0 to 1 (avatar.skill.qnt.v1)
    double   slc_len = 0.0;        // time slices in the ring so far, the places 0 to slc_len - 1 are booked (avatar.skill.qnt.v1)
    double   slc_head = 0.0;       // the ring place of the running time slice
    double   slc_max = 0.0;        // ring places of the time slices: no key, the slc_len the server has booked
    double   que_fill = 0.0;       // fill of the queue, 0 to 1
    double   lck = 0.0;            // lock seconds
    double   dgexp = 0.0;          // dgEXP
    double   prg = 0.0;            // progress toward the next plateau, 0 to 100 (avatar.skill.prg.v1)
    double   vel = 0.0;            // smoothed rate of experience (avatar.skill.prg.v1)
    double   msr = 0.0;            // seconds the entry has been measured (avatar.skill.prg.v1)
    double   vol = 0.0;            // units of work booked while the session runs (avatar.skill.prg.v1)
    double   tuc_left = 0.0;       // seconds of practice until the post-learning is full, never below 0 (avatar.skill.prg.v1, EXT.4)
    double   tul_gain = 0.0;       // seconds the post-learning grew since ase-skill last filed the entry (avatar.skill.prg.v1, EXT.3)
    double   slc_gain = 0.0;       // units of work the running slice gained since ase-skill last filed the entry (avatar.skill.prg.v1, EXT.2)
    double   slc_best = 0.0;       // the fullest slice of the ring (avatar.skill.prg.v1, EXT.2)
    double   strk = 0.0;           // world days in a row the activity entered its post-learning, NaN without a streak row (avatar.skill.prg.v1, CAUSA_ASE_SKILL L11)
    double   fire = 0.0;           // 1 where the entry learns a fire skill, 0 where not, NaN without a record (avatar.skill.prg.v1, PLAN_ASE_VIVARIUM_RSM_HUD_EXT Z8)
    double   lvl = 0.0;            // level of the activity the entry practises, NaN without one (avatar.skill.lvl.v1, HUB_SKL_RSM_LVL)
    double   next_lvl = 0.0;       // level the next plateau of that activity reaches, NaN without one (avatar.skill.lvl.v1, HUB_SKL_RSM_NEXT_LVL)
    double   l01 = 0.0;            // 1 while the learning rule L01 holds for the bearer, NaN without a record (avatar.skill.lvl.v1, HUB_SKL_RSM_L01)
    double   ssp_next = 0.0;       // 1 while the bearer holds a savepoint to take, NaN without a record (avatar.skill.lvl.v1, HUB_SKL_RSM_SSP_NEXT)
    double   acvt = 0.0;           // SKILL_ACT_* the entry practises, NaN without one (avatar.skill.lvl.v1, HUB_SKL_RSM_ACVT): the sessions it owns
};

/**
 * One skill event of a figure as the last snapshot of the skill event port showed it - a copy (usecase:101305,
 * PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.3). ase-skill files the row when one of its owners marks the event and keeps it to
 * its next pass; the object id is the event row, so a new id is a new event and the notice lane shows each one once.
 */
struct VivariumSkillEventView {
    uint32_t object_id = 0;        // the event row
    double   entry = 0.0;          // the object id of the learning entry, InvalidEntityId for a level or savepoint event
    double   bearer = 0.0;         // the figure entity id the event belongs to
    double   action = 0.0;         // the action of the entry, the activity of a level row, 0 for a savepoint
    double   kind = 0.0;           // SKL_RSM_EVENT_* of ase-skill: 0 post-learning begins, 1 practice full, 2 new record of the slice, 3 level reached, 4 level secured
    double   value = 0.0;          // the number the notice fills in, named per kind
};

/** The perception stage of one figure as the last snapshot of the flora skill port showed it - a copy (usecase:101440, Z1). */
struct VivariumSkillLevelView {
    uint32_t object_id = 0;        // the figure entity
    double   level = 0.0;          // SKL_PERCEPTION_STAGE of ase-skill: 1 words, 2 measure, 3 number (flora.skill.v1)
};

/** One time slice of a figure as the last snapshot of the skill bar port showed it - a copy (usecase:101305, B3). */
struct VivariumSkillBarView {
    uint32_t object_id = 0;        // the slice entity
    double   entry = 0.0;          // the object id of the learning entry the slice belongs to
    double   bearer = 0.0;         // the figure entity id the slice belongs to
    double   action = 0.0;         // BDI_CONST_ACTION_*: the action of the slice, the skill_id of its entry
    double   slot = 0.0;           // the ring place of the slice in its entry, 0 to slc_max - 1
    double   back = 0.0;           // places behind the running slice of its entry, 0 the newest: (slc_head - slot + slc_len) % slc_len; NaN without the entry
    double   slice = 0.0;          // the order of the slice, 0 the oldest booked: slc_len - 1 - back; NaN without the entry
    double   qnt = 0.0;            // the quantity of the slice
    double   age = 0.0;            // seconds since the slice began: rsm_slice_age(qnt of its entry, back, qnt_max), NaN without the entry
};

/**
 * One booked session of one activity of one figure as the skill session port showed it - a copy (usecase:101305,
 * PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.5, N0662). ase-skill books the session ring (SkillChtSessSystem) and files it as
 * HUB_SKL_RSM_SESS; the port carries no age and no order, so back is computed from the ring the record names.
 */
struct VivariumSkillSessView {
    uint32_t object_id = 0;        // the session row
    double   bearer = 0.0;         // the figure entity id the session belongs to
    double   acvt = 0.0;           // the activity id, the same value as the level row's activity_id
    double   slot = 0.0;           // the raw ring place of the session
    double   head = 0.0;           // the ring place the next session goes to
    double   len = 0.0;            // sessions booked, at most SKL_SESS_HIS_LIMIT
    double   tuc = 0.0;            // seconds of time under control the session reached
    double   back = 0.0;           // places behind the newest session, 0 the newest: (head - 1 - slot + len) % len; NaN without a ring
};

/**
 * The spoil of the food one figure carries as the last snapshot of the survival food port showed it - a copy
 * (PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP T.8, the ring ESTRAGO U07, N0530). ase-entropy rots every piece of the bag by
 * its temperature and lays the mass-weighted share of the figure as ENT_FOOD_ROT_CARRIED; a figure without food has
 * no record. A key the record does not carry stands as NaN, and the ring then keeps the mockup's share.
 */
struct VivariumSurvivalFoodView {
    uint32_t object_id = 0;  // the figure whose bag the food lies in
    double   spoil = 0.0;    // ENT_FOOD_ROT_CARRIED (EntropyFoodDcySystem): 0 fresh to 1 rotten, weighted by mass
};

/**
 * The comfort zone of every body value of one figure as the last snapshot of the survival comfort port showed it - a
 * copy (PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 11, T0449, N0643). ase-metabolism derives MTB_RANGE_*_GOOD_LOW and
 * _GOOD_HIGH per figure and widens them by the conditioning skill (MetabolismDervRngSystem), SurvivalHostCmftExptSystem
 * files them; each bound stands on the scale of its value on the body port. A bound the record does not carry stands
 * as NaN, and the rail then keeps the bridge's band for that end.
 */
struct VivariumSurvivalComfortView {
    uint32_t object_id = 0;           // the figure the zone belongs to
    double   temp_good_low = 0.0;     // MTB_RANGE_TEMP_GOOD_LOW, degrees C
    double   temp_good_high = 0.0;    // MTB_RANGE_TEMP_GOOD_HIGH, degrees C
    double   hunger_good_low = 0.0;   // MTB_RANGE_HUNGER_GOOD_LOW, 0 to 100
    double   hunger_good_high = 0.0;  // MTB_RANGE_HUNGER_GOOD_HIGH, 0 to 100
    double   thirst_good_low = 0.0;   // MTB_RANGE_THIRST_GOOD_LOW, 0 to 100
    double   thirst_good_high = 0.0;  // MTB_RANGE_THIRST_GOOD_HIGH, 0 to 100
    double   energy_good_low = 0.0;   // MTB_RANGE_ENERGY_GOOD_LOW, energy points
    double   energy_good_high = 0.0;  // MTB_RANGE_ENERGY_GOOD_HIGH, energy points
    double   fatigue_good_low = 0.0;  // MTB_RANGE_FATIGUE_GOOD_LOW, share
    double   fatigue_good_high = 0.0; // MTB_RANGE_FATIGUE_GOOD_HIGH, share
    double   health_good_low = 0.0;   // MTB_RANGE_HEALTH_GOOD_LOW, share
    double   health_good_high = 0.0;  // MTB_RANGE_HEALTH_GOOD_HIGH, share
};

/**
 * The bad ends of every body value of one figure as the last snapshot of the survival danger port showed it - a copy
 * (PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 row 11, T0449, N0644). ase-metabolism derives MTB_RANGE_*_BAD_LOW and _BAD_HIGH
 * per figure, SurvivalHostDngrExptSystem files them on the scale of the body port. A bound the record does not carry
 * stands as NaN, and the rail then keeps the bridge's band for that end.
 */
struct VivariumSurvivalDangerView {
    uint32_t object_id = 0;           // the figure the bad ends belong to
    double   temp_bad_low = 0.0;      // MTB_RANGE_TEMP_BAD_LOW: at or below, the body freezes
    double   temp_bad_high = 0.0;     // MTB_RANGE_TEMP_BAD_HIGH: at or above, the body overheats
    double   hunger_bad_low = 0.0;    // MTB_RANGE_HUNGER_BAD_LOW: at or below, overfed
    double   hunger_bad_high = 0.0;   // MTB_RANGE_HUNGER_BAD_HIGH: at or above, starving
    double   thirst_bad_low = 0.0;    // MTB_RANGE_THIRST_BAD_LOW: at or below, overfull
    double   thirst_bad_high = 0.0;   // MTB_RANGE_THIRST_BAD_HIGH: at or above, drying out
    double   energy_bad_low = 0.0;    // MTB_RANGE_ENERGY_BAD_LOW: at or below, exhausted
    double   energy_bad_high = 0.0;   // MTB_RANGE_ENERGY_BAD_HIGH: at or above, hyperactive
    double   fatigue_bad_low = 0.0;   // MTB_RANGE_FATIGUE_BAD_LOW: at or below, restless
    double   fatigue_bad_high = 0.0;  // MTB_RANGE_FATIGUE_BAD_HIGH: at or above, overtired
    double   health_bad_low = 0.0;    // MTB_RANGE_HEALTH_BAD_LOW: at or below, the health alert
    double   health_bad_high = 0.0;   // MTB_RANGE_HEALTH_BAD_HIGH: the top of the share
};

/**
 * The soot in the air of the cell one figure stands in, as the last snapshot of the survival smoke port showed it - a
 * copy (PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP T.8, the smoke plume of the air mark U06, D2500). ase-fire lays the soot of
 * every fire cell on the raster cell of its fuel body (FireSmokCellCalcSystem), ase-gis sums it per cell under each
 * figure as GIS_LOCAL_SOOT (GisLyrNthrSmokCellSystem); a key the record does not carry stands as NaN.
 */
struct VivariumSurvivalSmokeView {
    uint32_t object_id = 0;  // the figure whose cell the soot hangs in
    double   soot = 0.0;     // GIS_LOCAL_SOOT: kg of soot the fires gave to the air of the figure's cell, 0 where none smoked
    double   smell = 0.0;    // PER_SMELL_SMOKE: share of smoke the figure's nose caught in the sphere around it (wind-carried, B3)
};

class GodotKnotResourceManager;  // tube/godot_knot_resource_manager.hpp: the knots and feet of the bark tubes (N0543)
struct GodotConsoleWriter;       // godot_host_resource_manager.cpp: the thread that writes the host's lines to the console (P0866)
struct GodotHostWorker;          // godot_host_resource_manager.cpp: the thread of the host and the hand it hands over by
struct GodotHostHandover;        // godot_host_resource_manager.cpp: one finished tick - the views, the answers, the status
struct GodotHostRequest;         // godot_host_resource_manager.cpp: one submit or one log line a front queued for the thread
struct GodotHostMeasureJob;      // godot_host_resource_manager.cpp: one measure begin or cycle a front queued for the thread

/**
 * What the main thread asks of the host and the host's own thread answers between its ticks (P0749, host clock in the
 * picture): the host refuses every call from a thread other than its creator's, so while the host ticks on a thread of
 * its own the main thread never touches it - it reads these answers, which the host's thread reads after every tick
 * and hands over with the views.
 */
struct GodotHostAnswers {
    bool                  present = false;       // a host stands, running or kept stopped for its log
    bool                  running = false;       // KernelEmbeddedHost::state() == HostStateRunning
    uint32_t              system_count = 0;      // KernelEmbeddedHost::system_count
    uint32_t              unit_count = 0;        // KernelEmbeddedHost::unit_count
    bool                  ticked_known = false;  // ticked_seconds answered Ok
    double                ticked_s = 0.0;        // KernelEmbeddedHost::ticked_seconds
    std::vector<uint64_t> schedule_runs;         // runs of every schedule, index = KernelEmbeddedHost::schedule_name
    std::vector<uint8_t>  schedule_known;        // 1 where schedule_runs answered Ok for that index
    std::unordered_map<std::string, bool> ports; // has_port of every port the main thread may ask for, by name
};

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

/**
 * @brief External resource manager for the embedded ASE host of one Vivarium view (NOT ECS!)
 *
 * This class lives OUTSIDE every registry. Its owner is the VivariumView of one AseVivariumView
 * object; the App inside the host is reached only through the host facade.
 *
 * Thread-safe where a second thread exists: the host's sink may run on a logging worker, writes
 * under the stdio lock of stdout and counts its cost into atomics. Every other method runs on the thread that
 * booted the host - the host itself refuses calls from any other.
 *
 * NOTE: Implementations are in godot_host_resource_manager.cpp to avoid
 * triggering mass rebuilds when methods change.
 */
class GodotHostResourceManager {
public:
    GodotHostResourceManager();
    ~GodotHostResourceManager();

    GodotHostResourceManager(const GodotHostResourceManager&) = delete;
    GodotHostResourceManager& operator=(const GodotHostResourceManager&) = delete;
    GodotHostResourceManager(GodotHostResourceManager&&) = delete;
    GodotHostResourceManager& operator=(GodotHostResourceManager&&) = delete;

    /**
     * The bundle index text, parsed: one `data_root`, one `unit` line per unit with six fields, a
     * `data` line per data file, '#' lines as comments. false - and `out` emptied - for an index
     * without data root or unit, a unit line of another shape, or a line of an unknown key: an
     * index this adapter does not understand is never half read.
     */
    [[nodiscard]] static bool parse_index(const std::string& text, VivariumBundleInfo& out);

    /**
     * The ground code a word of the start configuration names (GODOT_SOIL_WORD_*);
     * GODOT_CODE_UNKNOWN for any other word. The one mapping of word to code - the node reads the
     * configuration with it, the self-test its table.
     */
    [[nodiscard]] static uint8_t soil_code(const std::string& word);
    /**
     * The word of an organ class (GODOT_ORGAN_*): the key of its port in the start configuration and
     * its record in the self-test table; "" for a number that is no class.
     */
    [[nodiscard]] static const char* organ_word(uint32_t organ_class);

    /**
     * FACTORY - one host per boot
     *
     * Tears down a previous host first (Reiniciar), then: create the host with this manager's
     * log sink, read the bundle index and every staged manifest, name the data root, load the
     * whole set in the order of its manifests, check both ports, start, read the first snapshots.
     * The plugin creates its patches itself; the view finds them by their place.
     *
     * @return HostStatusOk, or the status of the first step that failed. failure_step() names
     *         that step. A host that failed after create() is KEPT, stopped, so its log still
     *         carries the cause until clear_all().
     */
    ase::kernel::HostStatus boot(const VivariumStartConfig& config);

    /**
     * SELF-TEST (PLAN_ASE_VIVARIUM_PHASE_02_ANDROID 02.3) - the runs of the composition test
     * (config/vivarium_selftest.toml) through the real host facade and the real set of the
     * stage, BEFORE any game host: ONE test host is created and started once, every scenario
     * runs on it in the table's order, each a check of one step within a few frames, and it is
     * stopped and destroyed before the game host exists - never a second simulation beside
     * another, never a second start for the next scenario. The test host writes no log file -
     * opening one would rotate the game host's file - and hands its lines to this manager's sink
     * like the game host does.
     *
     * Refused (one error, nothing run) while this manager holds a host: the game host boots
     * after the self-test, never beside it.
     *
     * @param config  the start configuration boot() takes: stage reader, directories, ports
     * @param table   the text of the self-test table
     * @param report  receives one line per comparison ("selftest check=pour place=0 key=soil_mm
     *                actual=... expected=gt ... result=ok") and one closing line with the counts
     */
    VivariumSelfTestResult self_test(const VivariumStartConfig& config, const std::string& table,
                                     std::vector<std::string>& report);

    /**
     * RUNNING
     */
    /**
     * File the absolute real position (all frames so far plus `elapsed_s`, never capped, never
     * dropped - the world has no pause) on the real port, run the host for its one tick
     * (KernelEmbeddedHost::advance) and read both snapshots. A long frame is a return from the
     * background: ase-time sets its clock forward to the filed position in one write and reports
     * the position it laid (TIM_REAL_LAID_S); until then the span stands as pending.
     *
     * The host gets the frame's own seconds and nothing more. A jump is one write into ase-time's
     * clock through the seek or date port; every module computes the span up to the new time in
     * its own pass, so no time is handed in beyond the frame.
     */
    ase::kernel::HostStatus advance(double elapsed_s);
    /**
     * Pour `amount_mm` on one patch; the plugin takes it in its next Reception run. Its one caller is the
     * button Regar (VivariumView::water), which pours irrigate_amount_mm (usecase:100367). The HUD's can never
     * comes here: it lets its litres go through the drain port of the figure (VivariumView::water_from_can,
     * drain_figure), and ase-equipment lays their column on the soil (EquipmentReqWatrSystem, N0517).
     */
    ase::kernel::HostStatus irrigate(uint32_t object_id, double amount_mm);
    /**
     * Cut the branch the internode `object_id` sits on (03.10 step 9): a prune request on the segment
     * port; the plugin files it in its next Reception run, ase-phytomer fells the branch. `figure` is the
     * figure of the seat that made the cut, InvalidEntityId while none is led; ase-phytomer books a cut
     * that fell on its count of work (MIG_ASE_SKILL_RSM B2, Schritt 12).
     */
    ase::kernel::HostStatus prune(uint32_t object_id, uint32_t figure);
    /**
     * Level the ground of the patch `object_id` (03.8 point 2, PLAN_..._PHASE_11_TERR T.29): a level request on the
     * level port that names the figure whose stabs level it (bearer); the plugin refuses a request without one.
     */
    ase::kernel::HostStatus level(uint32_t object_id, uint32_t figure);
    /**
     * Lay one more brook bed while the host runs (03.8, the bed the player draws): the lay request of the
     * start configuration's brooks on the brook port, the same form; ase-pl-flora files it in its next
     * Reception run, ase-terrain carves the bed and ase-hydro lets its water run.
     */
    ase::kernel::HostStatus lay_brook(const VivariumBrookSpec& brook);
    /**
     * Lay the tool rack of the patch `patch` at `x`, `z`, metres east and north of its stem foot
     * (usecase:101625): a lay request on the toolrack scene port; ase-pl-toolrack files it in its next
     * Reception run as one prop body to ase-physics, which drops it onto the ground. A patch holds one rack;
     * a second request on it is refused by the plugin. HostStatusNotFound while the host offers no rack port.
     */
    ase::kernel::HostStatus lay_rack(uint32_t patch, double x, double z);
    /**
     * Stab one corner of the levelling raster where the player tapped (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.29
     * point 1, usecase:5939 - adapt area terrain): a vertex request on the flatten port with the ground point
     * `x`, `z`, world metres, and the direction under the key sign (`raises` false lowers, true raises).
     * ase-pl-ptg files it as one stab row HUB_TERN_MUT_VTX (PtgHostVtxSystem); ase-terrain snaps the point to the
     * nearest corner of the 0.5 m raster, moves it by TER_CONST_DIG_STEP_M and lays the four tiles at it flat
     * between their corners (TerrainMutVtxSystem). No radius and no depth ride along: the step is the kernel's,
     * the area the four tiles. `figure` is the figure that stabs, carried under kFigureKeyBearer as prune carries
     * it; its bag gives or takes the earth, so the plugin refuses a stab of GODOT_NO_OBJECT.
     */
    ase::kernel::HostStatus stroke_vertex(double x, double z, bool raises, uint32_t figure);
    /**
     * Loosen the soil where the player tapped with the hoe or the digging stick (soltar, furar; B0649): a loosen
     * request on the loosen port with the centre `x`, `z`, the half side `half_m` and the tilth depth `depth_m`,
     * metres; ase-pl-ptg files it as a cultivation order to ase-terrain (PtgHostCultSystem), whose compaction
     * the patch reads back through the soil layer of ase-gis (CAUSA_ASE_TERRAIN, loosened soil). A host that does
     * not hold the port answers HostStatusNotFound, and the view keeps its bridge under N0456. `figure` as for
     * flatten: the cause of the mutation.
     */
    ase::kernel::HostStatus loosen(double x, double z, double half_m, double depth_m, uint32_t figure);
    /**
     * Run the host's own game clock at a multiple of ase-time's base pace - the time lapse of the debug
     * mode: a pace request on the pace port with `factor` (1, 2, 4, 10, 100 ...), GODOT_PACE_NONE for the
     * default pace back. ase-pl-flora multiplies it with the base pace it reads from the star and writes
     * the product as TIM_REQ_TIME_SCALE, ase-time runs this host's clock at it; no server clock is touched.
     */
    ase::kernel::HostStatus pace(double factor);
    /**
     * Move the host's own game clock: a seek request on the seek port numbered `seq` with ONE of three
     * forms, the others GODOT_SEEK_FORM_NONE - `game_hour` an absolute game hour, `ahead_h` game hours
     * ahead of the clock, `day_hour` the next occurrence of an hour of the game day. ase-pl-flora writes
     * them as TIM_REQ_TIME_SEEK_*, ase-time lays the target from its own clock and judges it: ahead, at,
     * behind or refused, filed with `seq` on the clock record (VivariumClockView::seek_*). The view
     * computes no game time and compares no clock part: the verdict is ase-time's.
     */
    ase::kernel::HostStatus seek(double seq, double game_hour, double ahead_h, double day_hour);
    /**
     * Set the host's own game clock to a SURA date: a date request on the date port numbered `seq` with
     * VECTUM `year`, LUNBREX `month`, TUMBRAE `month_day` and HORAX `hour`. ase-pl-flora writes them as
     * CAL_REQ_DATE_SEEK_*, ase-calendar turns the date with its own constants into a game hour, and
     * ase-time moves this host's clock there, keeping its pace, and files its verdict with `seq`. The
     * view computes no date: what a year, a month or a day is stands in ase-calendar, never here.
     */
    ase::kernel::HostStatus seek_date(double seq, double year, double month, double month_day, double hour);
    /**
     * Move the host's own game clock to the next occurrence of an event kind: an event request on the
     * event port numbered `seq` with the code `kind` (CAL_CONST_EVNT_<KIND>_CODE, read from config, or
     * next_kind of the arc record for "Ereignis ▸"). ase-pl-flora writes them as CAL_REQ_EVNT_SEEK_KIND
     * and CAL_REQ_EVNT_SEEK_SEQ, ase-calendar lays the occurrence minus its lead on the date seek, and
     * ase-time moves the clock there and files its verdict with `seq`. The view names the kind only: it
     * computes no target and compares no hour.
     */
    ase::kernel::HostStatus seek_event(double seq, double kind);
    /**
     * Have ase-atmosphere hold the air of a weather case: a hold request on the weather port numbered `seq`
     * with the code `kind` (one code of the code record sky.weather.code.v1, ATM_CONST_WEATHER_KIND_*).
     * SkyHostWthrSeekSystem of ase-pl-sky files it as ATM_REQ_WTH_HOLD_KIND and ATM_REQ_WTH_HOLD_SEQ, and
     * ase-atmosphere computes the weather of that case (B2155). The view sets no humidity, cover or rain.
     */
    ase::kernel::HostStatus seek_weather(double seq, double kind);
    /**
     * Shape the relief of the whole ground - a shape request on the elevation port with the height
     * amplitude `height_scale_m` and the ground level `base_height_m`, metres. ase-pl-ptg writes them
     * as TER_GEN_HGT_SCL and TER_GEN_BAS_HGT (PtgHostElevSystem), ase-terrain derives every height from them; the seed keeps
     * the shape of the landscape. The request carries the material bands of the start configuration with them
     * (ground.sand_max_m, grass_max_m, dirt_max_m as TER_GEN_SND_MAX, _GRS_MAX, _DRT_MAX, B1052). Which values
     * are valid is the plugin's to check.
     */
    ase::kernel::HostStatus shape(double height_scale_m, double base_height_m);
    /**
     * Tell the engine where the view's camera stands (`x`, `y`, `z`) and the point it looks at (`aim_x`,
     * `aim_y`, `aim_z`), world metres east, up and north - a view request on the view port. ase-pl-flora
     * files it for ase-camera, whose camera the level of detail of ase-render-data measures from
     * (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.11 point 7) and whose heading the stick of the figure steers
     * along in the fixed view (PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.4). Which points are valid is the
     * plugin's to check.
     */
    ase::kernel::HostStatus view(double x, double y, double z, double aim_x, double aim_y, double aim_z);
    /**
     * Ask for the figure of this view's seat (PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.8): a spawn request on the
     * spawn port, object id the seat, with the place `x` east and `z` north, metres. ase-pl-avatar files it as
     * HUB_PLR_SPWN_REQ and ase-player spawns the figure there; boot() asks once for the configured seat.
     * HostStatusNotFound while the host offers no figure port (ase-pl-avatar not in the unit set).
     */
    ase::kernel::HostStatus spawn_figure(uint32_t seat, double x, double z);
    /**
     * Lead the figure with the stick of the left half (07.4): a steer request on the stick port, object id the
     * figure, with the forward and sideways axis and the levels of the sprint, jump and rush wish (rush: the share
     * of the way from run to rush, PLAN_ASE_VIVARIUM_LANDSCAPE step 3). The course the
     * stick points along is no value of the request: it is the course of the active camera, which ase-camera
     * owns and ase-pl-avatar reads. Which values are valid is the plugin's to check.
     */
    ase::kernel::HostStatus steer_figure(uint32_t figure, double forward, double strafe, double sprint, double jump,
                                         double rush = 0.0);
    /** Turn the player camera of the figure by a drag of the right half (07.5): radians around and up. */
    ase::kernel::HostStatus turn_figure_camera(uint32_t figure, double yaw_delta, double pitch_delta);
    /**
     * cam.zoom (07.4, 07.6): move the player camera of the figure along its zoom rail by `zoom_delta` metres,
     * negative towards the figure. The same turn request on the orbit port as the drag, course unchanged;
     * ase-camera clamps the distance to the rail HUB_CAM_ORBT_DIST_MIN..MAX, down to the face band.
     */
    ase::kernel::HostStatus zoom_figure_camera(uint32_t figure, double zoom_delta);
    /** cam.mode (07.5): move the active mark between the fixed view and the camera following the figure. */
    ase::kernel::HostStatus switch_figure_camera(uint32_t figure);
    /** soul.mode (07.11) on a figure the player leads: the AI leads it on, the same figure keeps place and pose. */
    ase::kernel::HostStatus release_figure(uint32_t figure);
    /** soul.mode (07.11) on a figure the AI leads: its player takes it back. */
    ase::kernel::HostStatus seize_figure(uint32_t figure);
    /**
     * The hand of Phase 06 took a thing (07.10): a hold request on the hold port, object id the figure, with the
     * item as its catalog id (KernelEmbeddedHost::name_id of the item key). ase-pl-avatar files it as
     * HUB_EQP_SLOT_REQ at socket_hand_r; which item is valid is the plugin's to check.
     */
    ase::kernel::HostStatus hold_figure(uint32_t figure, uint32_t item);
    /** The hand of Phase 06 let its thing go (07.10): a drop request on the drop port, object id the figure. */
    ase::kernel::HostStatus drop_figure(uint32_t figure);
    /**
     * The pack of the seat goes on the back (N0590, usecase:101332 - wear equipment in slots): a don request on the
     * don port, object id the figure, with the item as its catalog id (KernelEmbeddedHost::name_id of the item key,
     * never of its asset name). ase-pl-avatar files it as HUB_EQP_SLOT_REQ at socket_back; which item is valid is
     * the plugin's to check, and the gear port shows the result.
     */
    ase::kernel::HostStatus don_figure(uint32_t figure, uint32_t item);
    /**
     * brookTap under SS/PC (07.14, usecase:100399 carry brook water): a fill request on the fill port, object id the
     * figure, no value. ase-pl-avatar files it as HUB_EQP_WATR_REQ under HUB_EQP_WATR_DRAW, ase-equipment fills the
     * vessel in the hand to its room; the level comes back on the gear port as water_l.
     */
    ase::kernel::HostStatus fill_figure(uint32_t figure);
    /**
     * The release of the can under SS/PC (07.14): a drain request on the drain port, object id the figure, with the
     * litres the pour let go and the patch object the water falls on. ase-pl-avatar files it under HUB_EQP_WATR_POUR,
     * ase-equipment lets go no more than the vessel holds and lays its column on that soil (N0517); which litres and
     * which patch are valid is the plugin's to check.
     */
    ase::kernel::HostStatus drain_figure(uint32_t figure, double litres, uint32_t patch);
    /**
     * Report the skeleton of a figure as the scene built it (07.6): a measure request on the rig port, object id
     * the figure, with the eye height and the height of its body above the soles and the radius of the capsule
     * around its whole body, metres. ase-pl-avatar files them for ase-camera, whose face landing lifts its aim to
     * that eye height, and for ase-physics, which collides the walking body as that capsule. Which values are valid
     * is the plugin's.
     */
    ase::kernel::HostStatus measure_figure(uint32_t figure, double eye_height, double height, double radius);
    /**
     * fig.turn (07.7): turn the figure itself on the spot by `yaw_delta` radians, a turn request on the turn port.
     * ase-pl-avatar lays it down as NET_INP_TURN; ase-player turns the figure and shows the gait of turning.
     */
    ase::kernel::HostStatus turn_figure(uint32_t figure, double yaw_delta);
    /**
     * Bind the figure to the area plate it stands on (07.7, usecase:101612 keep figure in loaded area): a bind
     * request on the area port, object id the figure, with the plate - the patch whose anchor ase-terrain filed
     * (TRN_FLAT_HGT, TRN_FLAT_X, TRN_FLAT_Z). ase-pl-avatar files it as HUB_PLR_AREA_PLATE; ase-player bounds the
     * figure to the chunk borders of the loaded ase-gis raster (HUB_GIS_GRND) and marks the rim when it reaches one.
     */
    ase::kernel::HostStatus bind_figure_area(uint32_t figure, uint32_t plate);
    /** One line of the view itself (boot line, action, measurement) through the host's logger. */
    ase::kernel::HostStatus note(const char* text);

    /**
     * VIEWS - the records of the last snapshots
     *
     * The pointers are valid until the next advance(), boot() or clear_all(): every snapshot
     * rebuilds the views. Hold the id or the place, never the pointer, across frames.
     */
    [[nodiscard]] const VivariumPatchView* get_patch(uint32_t object_id) const;
    [[nodiscard]] const VivariumPatchView* get_patch_at(uint32_t place) const;
    // The game hour ase-plant forecasts the patch to reach the stage at a position of the stage record
    // (usecase:101635, D2455): the grow position takes grow_at_h, the mature position mtur_at_h, by the key
    // the position is read under; every other position and an unknown one have no forecast (GODOT_HOUR_NONE).
    [[nodiscard]] double stage_due_h(const VivariumPatchView& patch, uint8_t position) const;
    // The growing days ase-plant reports the patch lacks to the stage at a position of the stage record when its
    // growth time ends first (PLT_GROW_SHRT_D, register D2676): the stage is unreachable for this individual. Only
    // the grow position carries one; a reachable stage, every other position and an unknown one give NaN.
    [[nodiscard]] double stage_short_d(const VivariumPatchView& patch, uint8_t position) const;
    // The picture points of the patch (register F1958): the shoot height ase-phytomer measured and the game hours
    // it answered for the two picture heights of ase-plant, as the last patch and forecast snapshots carried them.
    // nullptr for a patch neither record has named yet; a value its record did not carry is NaN.
    [[nodiscard]] const VivariumPictureView* get_picture(uint32_t object_id) const;
    [[nodiscard]] bool has_patch(uint32_t object_id) const;
    /**
     * The cap radius of the fruit body of every patch whose species carries one, in metres, keyed by the patch's
     * object id (flora.cap.v1, PHY_CAP_RADIUS, usecase:101362 scale the organ templates). Read with every snapshot;
     * a patch without a record of the cap port has no entry and shows no fruit body.
     */
    [[nodiscard]] const std::unordered_map<uint32_t, double>& get_caps() const;
    /**
     * The graded level of the plant body of every graded patch, keyed by the patch's object id (flora.lod.v1,
     * RND_LOD_LEVEL and RND_LOD_FADE of ase-render-data, usecase:101657 grade plants by picture height). Read with
     * every snapshot; a patch without a record of the level port has no entry and draws its body whole.
     */
    [[nodiscard]] const std::unordered_map<uint32_t, VivariumLodView>& get_lods() const;
    /**
     * The canopy of the raster cell under every patch whose cell reports one, keyed by the patch's object id
     * (flora.cnpy.v1, GIS_CANOPY_LAI, GIS_CANOPY_HEIGHT and PLT_CONST_CNPY_LIGHT_EXT, LOD 5, usecase:100387 view the
     * plant). Read with every snapshot; a patch without a record draws no canopy dome.
     */
    [[nodiscard]] const std::unordered_map<uint32_t, VivariumCnpyView>& get_cnpys() const;
    [[nodiscard]] uint32_t patch_count() const;
    [[nodiscard]] const VivariumClockView& get_clock() const;
    /**
     * The weather of the sky as sky.weather.v1 and sky.weather.code.v1 showed it (usecase:5606 observe the sky,
     * N0449): the current kind, temperature and wind, the forecast of each coming period and ase-atmosphere's codes.
     * Read with every snapshot; `known` and `forecast_known` stay false while a port is not offered or its records
     * are not complete, and the HUD's bridge then draws the weather of SHA.
     */
    [[nodiscard]] const VivariumWeatherView& get_weather() const;
    /**
     * The sky arc as its three ports showed it (N0448, PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT): the shares of now of
     * flora.arc.v1, read in EVERY frame and never held to hud_refresh_ms; the occurrences of flora.almanac.v1, read
     * again only when the arc's number differs from the set held, so anchor and occurrences never come from two states;
     * and the codes of flora.event_code.v1 that name their kinds and rings. `known` stays false while a port is not
     * offered or files no record, and the HUD's bridge then draws the mockup's arc of SHA.
     */
    [[nodiscard]] const VivariumArcView& get_arc() const;
    [[nodiscard]] const VivariumAlmanacView& get_almanac() const;
    [[nodiscard]] const VivariumEventCodeView& get_event_codes() const;
    /**
     * The tap in the birch and its bark vessel as flora.sap.v1 showed them (N0457): running, the litres held now and
     * the litres held when full. Read with every snapshot; `known` stays false while the port is not offered or files
     * no record, and the HUD's bridge then draws the tap of SHA.
     */
    [[nodiscard]] const VivariumSapView& get_sap() const;
    /**
     * The material state of the ground as ptg.ground.matl.v1 showed it (PLAN_ASE_AMAS UC-AMAS-29, AC-AVT-ADP-GODOT-0043):
     * one square per owner on the ground with its rust share, humus tint and ore tint, read with every snapshot.
     * known stays false while the port is not offered; the ground then paints no material state.
     */
    [[nodiscard]] const VivariumMatlView& get_matl() const;
    /**
     * The looseness raster of the soil as flora.loose.v1 showed it (N0456): one cell per cell of the owner's ase-gis
     * layer, row by row from the south-west cell. Read with every snapshot; `known` stays false while the port is not
     * offered or files no cell, and the HUD's loose bridge then draws the mockup's grid.
     */
    [[nodiscard]] const VivariumLooseView& get_loose() const;
    /**
     * The looseness 0..1 of the cell that holds the world point `x`, `z` (N0456): the reader asks its cell, it never
     * computes one. NaN while the raster is not known or the point lies outside it.
     */
    [[nodiscard]] double loose_at(double x, double z) const;
    /**
     * The organs of one class (GODOT_ORGAN_*) as their port showed them. The organ ports are read
     * when a Dissemination run passed since the last read - the only schedule in which the modules
     * change the organ rows - so a frame without one reuses the views. An unknown class answers
     * an empty set.
     */
    [[nodiscard]] const std::vector<VivariumOrganView>& get_organs(uint32_t organ_class) const;
    /**
     * The instances of one drawn class (GODOT_ORGAN_* before the root) as their instance port showed
     * them, read together with the organs. A class the view does not draw answers an empty set.
     */
    [[nodiscard]] const std::vector<VivariumInstanceView>& get_instances(uint32_t organ_class) const;
    /** Grows by one every time the organ views were read anew; the view rebuilds its geometry then. */
    [[nodiscard]] uint64_t organ_generation() const;
    /** The knots and feet of the bark tubes as the knot and foot ports showed them, read after the organs (N0543). */
    [[nodiscard]] const GodotKnotResourceManager& knots() const;
    /**
     * The terrain samples of the ground as the terrain port showed them. Read like the organs: when a
     * GODOT_TERRAIN_SCHEDULE run passed since the last read, that frame and the next.
     */
    [[nodiscard]] const std::vector<VivariumTerrainView>& get_terrain() const;
    /**
     * The cells of the ground as the ground cell port showed them, read together with the terrain
     * samples their corners name.
     */
    [[nodiscard]] const std::vector<VivariumGroundCellView>& get_ground_cells() const;
    /** Grows by one every time the terrain views were read anew; the view rebuilds the ground then. */
    [[nodiscard]] uint64_t terrain_generation() const;
    /** The brooks with water as the stream port showed them, read with every snapshot. */
    [[nodiscard]] const std::vector<VivariumStreamView>& get_streams() const;
    /** Grows by one every time the water of a brook differs from the last read; the view lays it anew then. */
    [[nodiscard]] uint64_t stream_generation() const;
    /**
     * The river cells with flowing water as the current port of ase-pl-water showed them, read with every snapshot
     * once the plugin offers the port; empty before.
     */
    [[nodiscard]] const std::vector<VivariumCurrentView>& get_currents() const;
    /** Grows by one every time the current of a cell differs from the last read; the view lays it anew then. */
    [[nodiscard]] uint64_t current_generation() const;
    /**
     * The dug pits with their water as the pit port of ase-pl-hydrogeology showed them, read with every snapshot
     * once the plugin offers the port; empty before.
     */
    [[nodiscard]] const std::vector<VivariumPitView>& get_pits() const;
    /** Grows by one every time the water of a pit differs from the last read; the view lays it anew then. */
    [[nodiscard]] uint64_t pit_generation() const;
    /** Grows by one every time the caps (get_caps) differ from the last read or are cleared; the view fills the fruit
     *  bodies anew then (B1754), never once per frame. */
    [[nodiscard]] uint64_t cap_generation() const;
    /**
     * The groundwater of every chunk as the groundwater port of ase-pl-hydrogeology showed it, read with every
     * snapshot once the plugin offers the port; empty before.
     */
    [[nodiscard]] const std::vector<VivariumGroundwaterView>& get_groundwater() const;
    /** Grows by one every time the groundwater of a chunk differs from the last read. */
    [[nodiscard]] uint64_t groundwater_generation() const;
    /**
     * The salt of every chunk as the salt port of ase-pl-hydrogeology showed it (H.9, I-4): water half, soil half
     * and sum, read with every snapshot once the plugin offers the port; empty before.
     */
    [[nodiscard]] const std::vector<VivariumSaltView>& get_salt() const;
    /** Grows by one every time the salt of a chunk differs from the last read. */
    [[nodiscard]] uint64_t salt_generation() const;
    /**
     * The lake and pond bodies as the lake port of ase-pl-water showed them (H.13): one box per standing body with its
     * depth and kind code, read with every snapshot once the plugin offers the port; empty before.
     */
    [[nodiscard]] const std::vector<VivariumLakeView>& get_lakes() const;
    /** Grows by one every time a lake or pond body differs from the last read. */
    [[nodiscard]] uint64_t lake_generation() const;
    /** The salt chunks of the sea as the sea port of ase-pl-water showed them (H.13); empty before the port stands. */
    [[nodiscard]] const std::vector<VivariumSeaView>& get_seas() const;
    /** Grows by one every time a sea chunk differs from the last read. */
    [[nodiscard]] uint64_t sea_generation() const;
    /** The chunks with glacier ice as the glacier port of ase-pl-water showed them (H.13); empty before the port stands. */
    [[nodiscard]] const std::vector<VivariumGlacierView>& get_glaciers() const;
    /** Grows by one every time a glacier chunk differs from the last read. */
    [[nodiscard]] uint64_t glacier_generation() const;
    /**
     * The window store of the ground skin raster (usecase:101339 show the ground around plant, PLAN_ASE_VIVARIUM_PHASE_11_TERR
     * T.7b): the tiles of the raster port per drawing level around the chunk of the figure. The view lays its windows,
     * sets their centre and takes the changed layers here; the tiles a tick read are laid down before it is handed out
     * (with a host thread when the front adopts the tick, without one here, from the batch this manager read).
     */
    GodotGrndRstResourceManager& ground_raster();
    /**
     * The window store of the ground skin raster as the last ground_raster of the frame laid it down, for the queries
     * of the view that read the ground height (picking, PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 5). It takes no batch.
     */
    [[nodiscard]] const GodotGrndRstResourceManager& get_ground_raster() const;
    /**
     * The window store of the levelling classes of the finest skin level (usecase:101339 show the ground around plant,
     * PLAN_ASE_VIVARIUM_PHASE_11_TERR T.25 point 2): one class per node as the height of a tile of the flat port, laid
     * down from the batch the ticks read, in the same windows as the skin so draw_ground_flat lays them under its tiles.
     */
    GodotGrndRstResourceManager& ground_flat();
    /**
     * The corners of the organ templates as the template corner port showed them, every code together
     * (usecase:101011 tessellate the organ templates). ase-render-data builds the templates once when the host
     * starts, so the ports are read with every snapshot until both carry a set, and not again until a
     * new host boots.
     */
    [[nodiscard]] const std::vector<VivariumTemplateCornerView>& get_template_corners() const;
    /** The triangles of the organ templates as the template triangle port showed them, read with the corners. */
    [[nodiscard]] const std::vector<VivariumTemplateTriangleView>& get_template_triangles() const;
    /** Grows by one every time the template views were read; the view rebuilds its plants then. */
    [[nodiscard]] uint64_t template_generation() const;
    /**
     * The sky and the light of the scene as the sky port showed them, read with every snapshot: four
     * records, a few numbers, and ase-pl-sky lays them anew every frame. known stays false until the
     * plugin's light pipeline has written its state and the port carries all four records.
     */
    [[nodiscard]] const VivariumSkyView& get_sky() const;
    /**
     * The seed bodies as the seed port showed them, read with every snapshot: ase-physics moves them in
     * every kinetic step, and a seed that came down keeps its place. Empty while no fruit stand shattered.
     */
    [[nodiscard]] const std::vector<VivariumSeedView>& get_seeds() const;
    /**
     * The tool rack bodies as the rack port showed them, read with every snapshot: ase-physics drops a laid
     * rack in its kinetic steps and keeps its rest place. Empty while no rack is laid or the host offers no
     * rack port.
     */
    [[nodiscard]] const std::vector<VivariumRackView>& get_racks() const;
    /**
     * The first load of every unit of the bundle, one view per unit in the order of the bundle index, as the unit port
     * showed it; read until every one is ready. Empty before the first read and without the port.
     */
    [[nodiscard]] const std::vector<VivariumUnitView>& get_units() const;
    /** true once every unit of the bundle has ended its first load and its warm-up. */
    [[nodiscard]] bool units_ready() const;
    /** The share of the units' first load that is over, 0 to 1: each unit counts its phase over the ready one. */
    [[nodiscard]] double units_share() const;
    /** true when the running host offers both rack ports of the start configuration. */
    [[nodiscard]] bool rack_offered() const;
    /** The body of every figure as the survival body port showed it, read with every snapshot; empty without the port. */
    [[nodiscard]] const std::vector<VivariumSurvivalBodyView>& get_survival_bodies() const;
    /** true when the running host offers the survival body port of the start configuration. */
    [[nodiscard]] bool survival_body_offered() const;
    /** The rest of every figure as the survival rest port showed it, read with every snapshot; empty without the port. */
    [[nodiscard]] const std::vector<VivariumSurvivalRestView>& get_survival_rests() const;
    /** true when the running host offers the survival rest port of the start configuration. */
    [[nodiscard]] bool survival_rest_offered() const;
    /** Every learning entry of every figure as the skill port showed it, read with every snapshot; empty without the port. */
    [[nodiscard]] const std::vector<VivariumSkillView>& get_skills() const;
    /** true when the running host offers the skill port of the start configuration. */
    [[nodiscard]] bool skill_offered() const;
    /** true when the running host offers the skill qnt port of the start configuration (its values join the skill entries). */
    [[nodiscard]] bool skill_qnt_offered() const;
    /** true when the running host offers the skill progress port of the start configuration (its values join the skill entries). */
    [[nodiscard]] bool skill_prg_offered() const;
    /** Every time slice of every figure as the skill bar port showed it, read with every snapshot; empty without the port. */
    [[nodiscard]] const std::vector<VivariumSkillBarView>& get_skill_bars() const;
    /** true when the running host offers the skill bar port of the start configuration. */
    [[nodiscard]] bool skill_bar_offered() const;
    /** Every booked session of every figure as the skill session port showed it, read with every snapshot; empty without the port. */
    [[nodiscard]] const std::vector<VivariumSkillSessView>& get_skill_sess() const;
    /** true when the running host offers the skill session port of the start configuration (the curve on hold, EXT.5). */
    [[nodiscard]] bool skill_sess_offered() const;
    /** true when the running host offers the skill level port of the start configuration (its values join the skill entries). */
    [[nodiscard]] bool skill_lvl_offered() const;
    /** Every skill event of every figure as the skill event port showed it, read with every snapshot; empty without the port. */
    [[nodiscard]] const std::vector<VivariumSkillEventView>& get_skill_events() const;
    /** true when the running host offers the skill event port of the start configuration (the notice lane, EXT.3). */
    [[nodiscard]] bool skill_evt_offered() const;
    /** The perception stage of every figure ase-skill filed one for, as the flora skill port showed it; empty without the port. */
    [[nodiscard]] const std::vector<VivariumSkillLevelView>& get_skill_levels() const;
    /** true when the running host offers the flora skill port of the start configuration (the perception stage, Z1). */
    [[nodiscard]] bool skill_level_offered() const;
    /** The spoil of the food of every figure that carries food, read with every snapshot; empty without the port. */
    [[nodiscard]] const std::vector<VivariumSurvivalFoodView>& get_survival_foods() const;
    /** true when the running host offers the survival food port of the start configuration. */
    [[nodiscard]] bool survival_food_offered() const;
    /** The comfort zone of the body values of every figure, read with every snapshot; empty without the port. */
    [[nodiscard]] const std::vector<VivariumSurvivalComfortView>& get_survival_comforts() const;
    /** true when the running host offers the survival comfort port of the start configuration. */
    [[nodiscard]] bool survival_comfort_offered() const;
    /** The bad ends of the body values of every figure, read with every snapshot; empty without the port. */
    [[nodiscard]] const std::vector<VivariumSurvivalDangerView>& get_survival_dangers() const;
    /** true when the running host offers the survival danger port of the start configuration. */
    [[nodiscard]] bool survival_danger_offered() const;
    /** The soot in the air of the cell of every figure ase-gis tracks, read with every snapshot; empty without the port. */
    [[nodiscard]] const std::vector<VivariumSurvivalSmokeView>& get_survival_smokes() const;
    /** true when the running host offers the survival smoke port of the start configuration. */
    [[nodiscard]] bool survival_smoke_offered() const;
    /**
     * Lays one piece of the start stock into the bag of a figure (T.8): the item travels as the hash of its
     * item_art.json key, the mass in kg, and `piece` as the identity the host gives that piece (never 0, one per piece
     * of figure.stock); ase-pl-survival files it as HUB_EQP_FOOD_REQ with HUB_EQP_FOOD_REQ_PIECE, and ase-equipment
     * names it back as HUB_EQP_ITEM_HOST, so the host pairs two pieces of one kind (N0669).
     */
    ase::kernel::HostStatus stock_figure(uint32_t figure, uint32_t item, double kg, uint32_t piece);
    /**
     * Lays the camp place `place` (the index of the entry camp) at `east`, `north` world metres on ingle.camp.v1
     * (T.0, T.3); IngleHostCampSystem lays one camp entity per request. HostStatusNotFound without the camp ports.
     */
    ase::kernel::HostStatus lay_camp(uint32_t place, double east, double north);
    /**
     * Files one corner `corner` of the convex hull of the make `make` on ingle.hull.v1 (T.1): metres east, up and
     * north of its centre of mass, as the node extras of its export carry them. Once per corner of every make.
     */
    ase::kernel::HostStatus file_hull(uint32_t corner, uint32_t make, double hx, double hy, double hz);
    /**
     * Lays one part of the camp as a rigid body on ingle.part.v1 (T.3): in the frame of the patch `patch`,
     * `east`, `north` of its stem foot, its centre of mass at `drop` above it, in the turn `turn_x`, `turn_y`,
     * `turn_z` (rotation vector, radians) the pyramid of the camp lays it in, with fall speed, mass, make and the
     * roughness `rough` of its export; `fuel` gives it a fire cell of ase-fire. The plugin files it to
     * ase-physics, which lets it settle on the ground and on the parts laid before it.
     */
    ase::kernel::HostStatus file_part(uint32_t patch, double east, double north, double drop, double fall,
                                      double mass, uint32_t make, double rough, double turn_x, double turn_y,
                                      double turn_z, bool fuel);
    /** true when the running host offers the camp place, hull and part ports of the start configuration. */
    [[nodiscard]] bool camp_offered() const;
    /** Every camp part body as ingle.body.v1 showed it, read with every snapshot; empty without the port. */
    [[nodiscard]] const std::vector<VivariumCampBodyView>& get_camp_bodies() const;
    /** true when the running host offers the camp body port of the start configuration. */
    [[nodiscard]] bool camp_body_offered() const;
    /** Every keeper laying wood as ingle.refuel.v1 showed it, read with every snapshot; empty without the port. */
    [[nodiscard]] const std::vector<VivariumCampRefuelView>& get_camp_refuels() const;
    /** true when the running host offers the camp refuel port of the start configuration. */
    [[nodiscard]] bool camp_refuel_offered() const;
    /** Every fire cell as the fire port showed it, read with every snapshot; empty without the port or a fire. */
    [[nodiscard]] const std::vector<VivariumSurvivalFireView>& get_survival_fires() const;
    /** true when the running host offers the fire port of the start configuration. */
    [[nodiscard]] bool survival_fire_offered() const;
    /** true when the running host offers the port of the ash and the burn time of the start configuration. */
    [[nodiscard]] bool survival_left_offered() const;
    /**
     * The figures as the body port showed them, read with every snapshot: ase-player moves them in every
     * frame. Empty while the host offers no body port or no figure stands.
     */
    [[nodiscard]] const std::vector<VivariumFigureView>& get_figures() const;
    /**
     * The three last fixed states of the figure `object_id`, each with the simulated time of the state it came from
     * (PLAN_ASE_TICK T.4 point 3); nullptr for a figure the host never handed with a Kinetic time.
     */
    [[nodiscard]] const FigureStepRing* get_figure_ring(uint32_t object_id) const;
    /**
     * The draw time of this frame: two fixed steps behind the simulated time of the wall clock, advanced by exactly
     * the frame time in every advance() (PLAN_ASE_TICK T.5 point 1).
     */
    [[nodiscard]] double get_draw_time_s() const;
    /** The player camera as the camera port showed it, read with every snapshot; known false in the fixed view. */
    [[nodiscard]] const VivariumFigureCameraView& get_figure_camera() const;
    /**
     * The pieces the figures carry as the gear port showed them, read with every snapshot (07.10): the plugin
     * closes the set every Production run, so a figure without a piece holds nothing. Empty without figures.
     */
    [[nodiscard]] const std::vector<VivariumFigureGearView>& get_figure_gear() const;
    /**
     * The codes of the body record as the code port showed them, read with every snapshot (usecase:101611): the
     * plugin files the one code record every Production run. known false without figures.
     */
    [[nodiscard]] const VivariumFigureCodeView& get_figure_code() const;
    /**
     * The bumps of the walking bodies against the chunk edge as the boundary port showed them, read with every
     * snapshot (07.13, usecase:101612): the plugin closes the set every Production run, so a body without a
     * record has never bumped. Empty without figures.
     */
    [[nodiscard]] const std::vector<VivariumFigureBumpView>& get_figure_bumps() const;
    /**
     * Whether ase-physics holds each figure on its ground as the stand port showed it, read with every snapshot
     * (usecase:101588): the plugin closes the set every Production run, one record per figure. Empty without figures.
     */
    [[nodiscard]] const std::vector<VivariumFigureStandView>& get_figure_stands() const;
    /**
     * true once every figure of the body port has a stand record with ground 1, and on a host that offers no figure
     * ports; false while the figure of this seat has no body record yet. The step physics of the start screen.
     */
    [[nodiscard]] bool figures_standing() const;
    /** true when the running host offers every figure port of the start configuration. */
    [[nodiscard]] bool figure_offered() const;

    /**
     * LOG LINES - written at once by the thread that logged them
     *
     * On Android the line goes straight to logcat (__android_log_write, tag GODOT_LOG_SOURCE),
     * elsewhere to stdout under its stdio lock, both from the thread that wrote it and never
     * queued: a line held for the next frame would be lost with a process that never reaches it,
     * and a queue printed by the node put every burst onto the main thread. What the write cost
     * is counted: the microseconds from asking for the stdout lock to releasing it (the wait for
     * Godot's own print included) and the lines, summed until take_sink_cost reads them.
     */
    void store_log_line(const char* line, uint32_t len, int level);
    /**
     * The sink's cost since the last call, this manager's and the host thread's (back_) summed,
     * and both counters back to zero: `usec` the time at and under the stdout lock, `lines` the
     * lines written. The long frame watch reads it once per _process (P0762).
     */
    void take_sink_cost(uint64_t& usec, uint32_t& lines);
    /**
     * The main thread's wait for the host thread's lock (worker_->mutex) since the last call, and
     * the counter back to zero: `usec` the microseconds from asking for the lock to holding it, summed
     * over note, submit_request and advance_handover, `waits` how many times it was asked for. The
     * host thread holds the same lock while it hands a finished tick over (append_grnd_rst_batch of a
     * set the front has not taken), so a long frame whose HUD wall time runs past its CPU time names
     * here whether the main thread waited on that lock (B1754). The long frame watch reads it once
     * per _process.
     */
    void take_lock_wait(uint64_t& usec, uint32_t& waits);

    /**
     * STATE AND MEASUREMENT
     */
    [[nodiscard]] bool running() const;
    [[nodiscard]] bool has_host() const;
    [[nodiscard]] const char* failure_step() const;
    [[nodiscard]] ase::kernel::HostStatus failure_status() const;
    [[nodiscard]] const VivariumBundleInfo& get_bundle() const;
    /** Real seconds the host has simulated: filed, less the span of a return ase-time has not laid yet. */
    [[nodiscard]] double simulation_seconds() const;
    /**
     * Simulated seconds the host's App has ticked, each tick clamped to the scheduler's frame
     * (KernelEmbeddedHost::ticked_seconds) - the time a slow tier counts its interval in. 0 without
     * a running host. The landing note of a jump waits debug.settle_s of this time.
     */
    [[nodiscard]] double stage_seconds() const;
    /** Ticks the host ran since boot, all calls together. */
    [[nodiscard]] uint64_t tick_count() const;
    /**
     * Ticks of the last advance(), and the real seconds of a return from the background the clock
     * has not been set forward over yet: the filed real position less TIM_REAL_LAID_S, 0 once laid.
     */
    [[nodiscard]] uint32_t last_steps() const;
    [[nodiscard]] double pending_seconds() const;
    [[nodiscard]] uint32_t system_count() const;
    [[nodiscard]] uint32_t unit_count() const;

    /**
     * The proportional set size of this process in KiB, read from /proc/self/smaps_rollup - the
     * memory figure of acceptance A10 and of the reset check (PLAN 02.3). false, and out 0, when
     * the kernel offers no rollup: a missing measurement is never reported as a small one.
     */
    [[nodiscard]] bool read_pss_kib(uint64_t& out) const;

    /**
     * The measurement line of 03.6 on this manager's host (godot_cycle_measure.hpp): begin sets the
     * cursors of every (unit, schedule) to the host's totals now, cycle writes the line of the cycle
     * that just ended. Both answer false without a host; cycle then writes "refused=no_host".
     */
    [[nodiscard]] bool measure_begin(CycleMeasure& measure) const;
    bool measure_cycle(CycleMeasure& measure, std::string& line);

    /**
     * How often the host's App ran the named schedule - counted by its tick scheduler, never
     * derived here from simulated time. Answers like KernelEmbeddedHost::schedule_runs;
     * HostStatusInvalidState without a running host, which is then not asked at all. runs is 0
     * on every answer but HostStatusOk.
     */
    [[nodiscard]] ase::kernel::HostStatus schedule_runs(const char* schedule, uint64_t* runs) const;

    /**
     * THE HOST'S OWN THREAD (P0749, host clock in the picture). true while the host ticks on a thread of its own
     * (VivariumStartConfig::host_thread, set by boot()): advance() then files the frame's seconds and returns at once
     * with the views of the last finished tick, and every other call that would reach the host is answered from what
     * that thread handed over or is queued for it. false in every other case: advance() ticks on the caller's thread.
     */
    [[nodiscard]] bool threaded() const;
    /** Ticks the host has run since boot (one per advance that reached it; on its own thread, per finished tick). */
    [[nodiscard]] uint64_t tick_serial() const;
    /** Wall time of the last tick in microseconds: advance + snapshots, measured on the thread that ran them. */
    [[nodiscard]] uint64_t last_tick_usec() const;
    /**
     * The line of the cycle that just ended (godot_cycle_measure.hpp) written to the host's log as `prefix` + line,
     * and the cursors moved on. Without a thread of its own the line is written now; with one the request is queued
     * and the host's thread writes it between two ticks, from the cursors it set when measure_begin() was handed over
     * for this very `measure` - the caller's struct is not touched. true when the line went to the host's log, now or
     * by its thread; false when no host stands, and `line` then holds the refusal for the caller to print.
     */
    bool measure_cycle_note(CycleMeasure& measure, const std::string& prefix, std::string& line);
    /**
     * measure_cycle_note for a run that writes a line per step: the line names no memory of the process, whose read
     * lengthens the tick beside it (godot_cycle_measure_step.hpp).
     */
    bool measure_step_note(CycleMeasure& measure, const std::string& prefix, std::string& line);
    /**
     * The census line of the run (B1076, cycle_measure_pools) written to the host's log as `prefix` + line: the storages
     * that grew since measure_begin() took the census, and the live entities at both points. The census reads the
     * registry, so it runs where the registry lives: with a thread of its own the request is queued to it, like
     * measure_cycle_note, and never read from the caller's thread. Same answer as measure_cycle_note.
     */
    bool measure_pools_note(CycleMeasure& measure, const std::string& prefix, std::string& line);

    /** Readable name of a HostStatus for the error panel and the log. */
    [[nodiscard]] static const char* status_name(ase::kernel::HostStatus status);

    /**
     * BULK CLEANUP - stop and destroy the host, drop every view and the bundle info.
     * Idempotent; the destructor calls it.
     */
    void clear_all();

private:
    ase::kernel::HostStatus fail(const char* step, ase::kernel::HostStatus status);
    ase::kernel::HostStatus read_bundle();
    ase::kernel::HostStatus read_manifests();
    ase::kernel::HostStatus load_set(ase::kernel::KernelEmbeddedHost& host);
    ase::kernel::HostStatus read_snapshot();
    ase::kernel::HostStatus read_organs();
    ase::kernel::HostStatus read_knots();
    ase::kernel::HostStatus read_terrain();
    ase::kernel::HostStatus read_streams();
    ase::kernel::HostStatus read_currents();
    ase::kernel::HostStatus read_pits();
    ase::kernel::HostStatus read_groundwater();
    ase::kernel::HostStatus read_salt();
    ase::kernel::HostStatus read_templates();
    ase::kernel::HostStatus read_sky();
    ase::kernel::HostStatus read_stars();
    ase::kernel::HostStatus read_seeds();
    ase::kernel::HostStatus read_racks();
    ase::kernel::HostStatus read_units();
    ase::kernel::HostStatus read_survival_bodies();
    ase::kernel::HostStatus read_survival_rests();
    ase::kernel::HostStatus read_skills();
    ase::kernel::HostStatus read_skill_qnts();
    ase::kernel::HostStatus read_skill_prgs();
    ase::kernel::HostStatus read_skill_lvls();
    ase::kernel::HostStatus read_skill_bars();
    ase::kernel::HostStatus read_skill_sess();
    ase::kernel::HostStatus read_skill_evts();
    ase::kernel::HostStatus read_skill_levels();
    ase::kernel::HostStatus read_survival_foods();
    ase::kernel::HostStatus read_survival_comforts();
    ase::kernel::HostStatus read_survival_dangers();
    ase::kernel::HostStatus read_survival_smokes();
    ase::kernel::HostStatus read_survival_fires();
    ase::kernel::HostStatus read_survival_left();
    ase::kernel::HostStatus read_weather();
    ase::kernel::HostStatus read_arc();
    ase::kernel::HostStatus read_sap();
    ase::kernel::HostStatus read_matl();
    ase::kernel::HostStatus read_loose();
    ase::kernel::HostStatus read_camp_bodies();
    ase::kernel::HostStatus read_camp_refuels();
    ase::kernel::HostStatus read_kinetic();  // the Kinetic time, account and dropped seconds of host.kinetic
    ase::kernel::HostStatus read_figures();
    ase::kernel::HostStatus lay_patches();
    ase::kernel::HostStatus lay_ground();
    ase::kernel::HostStatus lay_brooks();
    ase::kernel::HostStatus lay_animals();  // the animals of the start configuration on the spawn port of ase-pl-fauna

    // THE HOST'S OWN THREAD (P0749). The front manager (worker_ set) never calls the host: it hands the frame's
    // seconds, its requests and its measure jobs to the back manager (worker_->back), which boots, ticks and reads
    // on the thread that created the host, and takes the finished views, the bundle, the knots and the answers
    // from it by a move. The back is a manager that runs as it always did (worker_ null, host_thread false).
    ase::kernel::HostStatus boot_host();       // the boot of a manager that holds the host itself
    ase::kernel::HostStatus boot_threaded();   // the boot of a front: starts the thread, waits for its boot
    ase::kernel::HostStatus advance_span(double elapsed_s, double longest_s);  // the tick of the host's holder, timed
    ase::kernel::HostStatus tick_host(double elapsed_s, double longest_s);     // the tick itself: advance, real position, snapshots
    ase::kernel::HostStatus advance_handover(double elapsed_s);                // the frame of a front
    ase::kernel::HostStatus submit_request(const char* port, const char* operation, const ase::kernel::KernelHostInput* input);
    [[nodiscard]] bool port_offered(const char* name) const;  // has_port of the host, or its answer handed over
    void host_main();                          // the thread: boot, then tick between requests until stopped
    bool serve_hand(GodotHostWorker& hand);    // one turn of the thread: requests, measure jobs, the tick, the hand-over; false once stopped
    void deliver_requests(std::vector<GodotHostRequest>& requests);                    // the requests a front queued, in order
    void run_measures(GodotHostWorker& hand, std::vector<GodotHostMeasureJob>& jobs);  // the measure jobs a front queued, in order
    void stop_host_thread();                   // stop, join and drop the thread of a front
    void count_lock_wait(int64_t asked_ns);    // front: the wait for worker_->mutex since asked_ns, into the counter
    // back: what a finished tick hands over, filled into `reuse` (a set the front gave back, B3587) or a new set
    [[nodiscard]] std::unique_ptr<GodotHostHandover> hand_over(ase::kernel::HostStatus status,
                                                               std::unique_ptr<GodotHostHandover> reuse);
    [[nodiscard]] GodotHostAnswers read_answers() const;   // back: what the main thread may ask of the host
    template <typename Visit>
    void visit_views(GodotHostViews& views, Visit&& visit);  // every view of this manager beside the same view of `views`
    /** The string load_units takes for one library: its path under library_dir, or its bare name. */
    [[nodiscard]] std::string library_path(const std::string& library) const;

    // The sink's cost counters are declared BEFORE the host: members die in reverse order, so the
    // host - and the logger it owns, whose sink counts into them - is gone before they are. The
    // logging worker writes them, the main thread takes them: atomics, no lock of their own.
    std::atomic<uint64_t>                            sink_usec_{0u};
    std::atomic<uint32_t>                            sink_lines_{0u};
    // THE CONSOLE WRITER (register P0866), declared before the host for the same reason: the host's logger hands
    // its lines to it until the host is gone. Started where this manager creates a host, stopped by clear_all once
    // the host is gone; null before the first host and on a manager that never created one.
    std::unique_ptr<GodotConsoleWriter>              console_;
    // The main thread's wait for worker_->mutex (count_lock_wait, take_lock_wait): written and taken
    // on the main thread, atomics like the sink's so a writer on another thread stays correct.
    std::atomic<uint64_t>                            lock_wait_usec_{0u};
    std::atomic<uint32_t>                            lock_waits_{0u};

    VivariumStartConfig                              config_;
    VivariumBundleInfo                               bundle_;
    std::vector<std::string>                         manifests_;   // text of each unit's manifest, index order
    std::vector<ase::kernel::KernelHostRecord>       records_;
    uint64_t                                         soil_seen_ = UINT64_MAX;  // soil records read << 32 | of them on a patch, last noted (B3845)
    uint32_t                                         held_parts_ = 0u;  // part records of the last snapshot whose patch the patch port's last close does not hold yet (B1371 pages each port on its own); a line is noted only when the count changes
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
    std::vector<ase::kernel::KernelHostRecord>       organ_records_;  // snapshot buffer of the organ ports
    uint64_t                                         organ_generation_ = 0;
    uint64_t                                         organ_runs_ = 0;  // GODOT_ORGAN_SCHEDULE runs at the last organ read
    uint32_t                                         organ_reads_due_ = 0;  // reads still owed for the last new run
    std::unique_ptr<GodotKnotResourceManager>        knots_;    // the knots and feet of the bark tubes, last set read (N0543)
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
    // THE STAMP OF THE STATE AND THE FIXED STATES OF THE FIGURES (PLAN_ASE_TICK T.4 point 3). They stand beside the
    // views, not among them: the ring keeps states across reads, and GodotHostHandover carries them by name.
    bool                                             kinetic_known_ = false;  // host.kinetic answered a record at the last read
    double                                           kinetic_sim_s_ = 0.0;    // simulated time of the state the views hold: the Kinetic time after its last fixed step
    double                                           kinetic_wall_s_ = 0.0;   // simulated time of the wall clock at that read: the Kinetic time plus its account
    double                                           kinetic_dropped_s_ = 0.0;  // seconds the Kinetic account did not hold since the start (the net, 0 in operation)
    std::unordered_map<uint32_t, FigureStepRing>     figure_rings_;  // figure object id → its three last fixed states with their simulated time
    FigureDrawClock                                  draw_clock_;    // a front, or a manager without a thread: the draw clock of the frames
    const char*                                     failure_step_;
    ase::kernel::HostStatus                          failure_status_;
    double                                           elapsed_in_s_ = 0.0;
    double                                           pending_s_ = 0.0;   // filed real seconds of a return not laid yet
    double                                           return_real_s_ = 0.0;  // real position a long frame filed, 0 while no return is open
    uint64_t                                         tick_count_ = 0;
    uint32_t                                         last_steps_ = 0;
    uint64_t                                         tick_serial_ = 0;   // host ticks run since boot, one per advance that reached the host (P0749)
    uint64_t                                         tick_usec_ = 0;     // wall time of the last of them: advance + snapshots, on the thread that ran them
    size_t                                           patches_laid_ = 0;  // start patches the scene port took so far; the rest is filed as the port drains, one queue per tick (B1298)
    std::unique_ptr<ase::kernel::KernelEmbeddedHost> host_;
    std::unique_ptr<GodotHostResourceManager>        back_;     // a front: the manager that boots and ticks the host on the host's thread; lives as long as the front, so every generation counter only grows across boots
    std::unique_ptr<GodotHostWorker>                 worker_;   // a front with a host: the thread and the hand it hands over by; null on a back, without a thread and between hosts
    // a back: the worker whose thread runs it, for the thread-only rings and counters it lays into every set (camp
    // turns, figure courses, camera eyes and aims, cap hits; B4053); laid by the front's boot_threaded, null on a front
    GodotHostWorker*                                 hand_ = nullptr;
    // The ground skin raster (usecase:101339 show the ground around plant, T.7b) is no member of GodotHostViews: the
    // store is never copied with a tick, only the batch of the tiles it changed travels in GodotHostHandover.
    GodotGrndRstReader                               grnd_rst_reader_;  // the revision of the raster port, held where the host ticks
    GodotGrndMicReader                               grnd_mic_reader_;  // the revision of the micro raster port and the tile its parts lay per chunk, held where the host ticks
    GodotGrndRstBatch                                grnd_rst_batch_;   // the tiles read since the last hand-over (or, without a thread, since the last ground_raster)
    GodotGrndRstResourceManager                      grnd_rst_;         // the window store the view draws, laid down from the batches
    GodotGrndMicReader                               grnd_flat_reader_; // the revision of the flat port and the tile its class parts lay per chunk (T.25 point 2)
    GodotGrndRstBatch                                grnd_flat_batch_;  // the class tiles read since the last hand-over (or, without a thread, since the last ground_flat)
    GodotGrndRstResourceManager                      grnd_flat_;        // the window store of the levelling classes draw_ground_flat lays out
    GodotHostAnswers                                 answers_;  // a front: what the thread handed over of the host's own state
};

}  // namespace ase::adp::godot
