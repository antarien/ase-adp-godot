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
 *              header holds the class alone; the survival body view and the other port views stand in the
 *              _class.hpp parts it includes, and only the units that name the class include it, so a new member
 *              compiles them and no other unit (wipe_guard.py ratchet, operator decision 2026-11-21;
 *              data/probes/b0680_class_reach.py counts them).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-11-21
 * @modified    2026-12-27
 * @version     00.00.07.00029 [refine]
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

#include <ase/adp/godot/godot_host_views_class.hpp>
#include <ase/adp/godot/godot_cycle_measure.hpp>
#include <ase/adp/godot/godot_figure_step.hpp>  // FigureStepRing, FigureDrawClock: the fixed states and the draw clock of the figures (PLAN_ASE_TICK T.4, T.5)
#include <ase/adp/godot/godot_host_bundle_info.hpp>
#include <ase/adp/godot/godot_host_self_test.hpp>
#include <ase/adp/godot/godot_host_start_record.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_reader.hpp>            // GodotGrndRstReader, GodotGrndRstBatch: the raster port of the ground skin (T.7b)
#include <ase/adp/godot/ground/godot_grnd_mic_reader.hpp>            // GodotGrndMicReader: the micro raster port of the ground skin (P.6 point 7)
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>  // GodotGrndRstResourceManager: its window store (T.7b)
#include <ase/kernel/kernel_embedded_host.hpp>
#include <ase/kernel/kernel_host_port.hpp>
#include <ase/kernel/kernel_types.hpp>

#include <atomic>
#include <memory>

namespace ase::adp::godot {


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
 * NOTE: Implementations are in the godot_host_*_resource_manager.cpp parts of adp_godot_host_parts.cmake, each
 * definition with its doc, to avoid triggering mass rebuilds when methods change.
 */
class GodotHostResourceManager {
public:
    GodotHostResourceManager();
    ~GodotHostResourceManager();
    GodotHostResourceManager(const GodotHostResourceManager&) = delete;
    GodotHostResourceManager& operator=(const GodotHostResourceManager&) = delete;
    GodotHostResourceManager(GodotHostResourceManager&&) = delete;
    GodotHostResourceManager& operator=(GodotHostResourceManager&&) = delete;
    [[nodiscard]] static bool parse_index(const std::string& text, VivariumBundleInfo& out);
    [[nodiscard]] static uint8_t soil_code(const std::string& word);
    [[nodiscard]] static const char* organ_word(uint32_t organ_class);
    ase::kernel::HostStatus boot(const VivariumStartConfig& config);
    VivariumSelfTestResult self_test(const VivariumStartConfig& config, const std::string& table,
                                     std::vector<std::string>& report);
    ase::kernel::HostStatus advance(double elapsed_s);
    ase::kernel::HostStatus irrigate(uint32_t object_id, double amount_mm);
    ase::kernel::HostStatus prune(uint32_t object_id, uint32_t figure);
    ase::kernel::HostStatus level(uint32_t object_id, uint32_t figure);
    ase::kernel::HostStatus lay_brook(const VivariumBrookSpec& brook);
    ase::kernel::HostStatus lay_rack(uint32_t patch, double x, double z);
    ase::kernel::HostStatus stroke_vertex(double x, double z, bool raises, uint32_t figure);
    ase::kernel::HostStatus loosen(double x, double z, double half_m, double depth_m, uint32_t figure);
    ase::kernel::HostStatus pace(double factor);
    ase::kernel::HostStatus seek(double seq, double game_hour, double ahead_h, double day_hour);
    ase::kernel::HostStatus seek_date(double seq, double year, double month, double month_day, double hour);
    ase::kernel::HostStatus seek_event(double seq, double kind);
    ase::kernel::HostStatus seek_weather(double seq, double kind);
    ase::kernel::HostStatus shape(double height_scale_m, double base_height_m);
    ase::kernel::HostStatus view(double x, double y, double z, double aim_x, double aim_y, double aim_z);
    ase::kernel::HostStatus spawn_figure(uint32_t seat, double x, double z);
    ase::kernel::HostStatus steer_figure(uint32_t figure, double forward, double strafe, double sprint, double jump,
                                         double rush = 0.0);
    ase::kernel::HostStatus turn_figure_camera(uint32_t figure, double yaw_delta, double pitch_delta);
    ase::kernel::HostStatus zoom_figure_camera(uint32_t figure, double zoom_delta);
    ase::kernel::HostStatus switch_figure_camera(uint32_t figure);
    ase::kernel::HostStatus release_figure(uint32_t figure);
    ase::kernel::HostStatus seize_figure(uint32_t figure);
    ase::kernel::HostStatus hold_figure(uint32_t figure, uint32_t item);
    ase::kernel::HostStatus drop_figure(uint32_t figure);
    ase::kernel::HostStatus don_figure(uint32_t figure, uint32_t item);
    ase::kernel::HostStatus fill_figure(uint32_t figure);
    ase::kernel::HostStatus drain_figure(uint32_t figure, double litres, uint32_t patch);
    ase::kernel::HostStatus measure_figure(uint32_t figure, double eye_height, double height, double radius);
    ase::kernel::HostStatus turn_figure(uint32_t figure, double yaw_delta);
    ase::kernel::HostStatus bind_figure_area(uint32_t figure, uint32_t plate);
    ase::kernel::HostStatus note(const char* text);
    [[nodiscard]] const VivariumPatchView* get_patch(uint32_t object_id) const;
    [[nodiscard]] const VivariumPatchView* get_patch_at(uint32_t place) const;
    [[nodiscard]] double stage_due_h(const VivariumPatchView& patch, uint8_t position) const;
    [[nodiscard]] double stage_short_d(const VivariumPatchView& patch, uint8_t position) const;
    [[nodiscard]] const VivariumPictureView* get_picture(uint32_t object_id) const;
    [[nodiscard]] bool has_patch(uint32_t object_id) const;
    [[nodiscard]] const std::unordered_map<uint32_t, double>& get_caps() const;
    [[nodiscard]] const std::unordered_map<uint32_t, VivariumLodView>& get_lods() const;
    [[nodiscard]] const std::unordered_map<uint32_t, VivariumCnpyView>& get_cnpys() const;
    [[nodiscard]] uint32_t patch_count() const;
    [[nodiscard]] const VivariumClockView& get_clock() const;
    [[nodiscard]] const VivariumWeatherView& get_weather() const;
    [[nodiscard]] const VivariumArcView& get_arc() const;
    [[nodiscard]] const VivariumAlmanacView& get_almanac() const;
    [[nodiscard]] const VivariumEventCodeView& get_event_codes() const;
    [[nodiscard]] const VivariumSapView& get_sap() const;
    [[nodiscard]] const VivariumMatlView& get_matl() const;
    [[nodiscard]] const VivariumLooseView& get_loose() const;
    [[nodiscard]] double loose_at(double x, double z) const;
    [[nodiscard]] const std::vector<VivariumOrganView>& get_organs(uint32_t organ_class) const;
    [[nodiscard]] const std::vector<VivariumInstanceView>& get_instances(uint32_t organ_class) const;
    [[nodiscard]] uint64_t organ_generation() const;
    [[nodiscard]] const GodotKnotResourceManager& knots() const;
    [[nodiscard]] const std::vector<VivariumTerrainView>& get_terrain() const;
    [[nodiscard]] const std::vector<VivariumGroundCellView>& get_ground_cells() const;
    [[nodiscard]] uint64_t terrain_generation() const;
    [[nodiscard]] const std::vector<VivariumStreamView>& get_streams() const;
    [[nodiscard]] uint64_t stream_generation() const;
    [[nodiscard]] const std::vector<VivariumCurrentView>& get_currents() const;
    [[nodiscard]] uint64_t current_generation() const;
    [[nodiscard]] const std::vector<VivariumPitView>& get_pits() const;
    [[nodiscard]] uint64_t pit_generation() const;
    [[nodiscard]] uint64_t cap_generation() const;
    [[nodiscard]] const std::vector<VivariumGroundwaterView>& get_groundwater() const;
    [[nodiscard]] uint64_t groundwater_generation() const;
    [[nodiscard]] const std::vector<VivariumSaltView>& get_salt() const;
    [[nodiscard]] uint64_t salt_generation() const;
    [[nodiscard]] const std::vector<VivariumLakeView>& get_lakes() const;
    [[nodiscard]] uint64_t lake_generation() const;
    [[nodiscard]] const std::vector<VivariumSeaView>& get_seas() const;
    [[nodiscard]] uint64_t sea_generation() const;
    [[nodiscard]] const std::vector<VivariumGlacierView>& get_glaciers() const;
    [[nodiscard]] uint64_t glacier_generation() const;
    GodotGrndRstResourceManager& ground_raster();
    [[nodiscard]] const GodotGrndRstResourceManager& get_ground_raster() const;
    GodotGrndRstResourceManager& ground_flat();
    [[nodiscard]] const std::vector<VivariumTemplateCornerView>& get_template_corners() const;
    [[nodiscard]] const std::vector<VivariumTemplateTriangleView>& get_template_triangles() const;
    [[nodiscard]] uint64_t template_generation() const;
    [[nodiscard]] const VivariumSkyView& get_sky() const;
    [[nodiscard]] const std::vector<VivariumSeedView>& get_seeds() const;
    [[nodiscard]] const std::vector<VivariumRackView>& get_racks() const;
    [[nodiscard]] const std::vector<VivariumUnitView>& get_units() const;
    [[nodiscard]] bool units_ready() const;
    [[nodiscard]] double units_share() const;
    [[nodiscard]] bool rack_offered() const;
    [[nodiscard]] const std::vector<VivariumSurvivalBodyView>& get_survival_bodies() const;
    [[nodiscard]] bool survival_body_offered() const;
    [[nodiscard]] const std::vector<VivariumSurvivalRestView>& get_survival_rests() const;
    [[nodiscard]] bool survival_rest_offered() const;
    [[nodiscard]] const std::vector<VivariumSkillView>& get_skills() const;
    [[nodiscard]] bool skill_offered() const;
    [[nodiscard]] bool skill_qnt_offered() const;
    [[nodiscard]] bool skill_prg_offered() const;
    [[nodiscard]] const std::vector<VivariumSkillBarView>& get_skill_bars() const;
    [[nodiscard]] bool skill_bar_offered() const;
    [[nodiscard]] const std::vector<VivariumSkillSessView>& get_skill_sess() const;
    [[nodiscard]] bool skill_sess_offered() const;
    [[nodiscard]] bool skill_lvl_offered() const;
    [[nodiscard]] const std::vector<VivariumSkillEventView>& get_skill_events() const;
    [[nodiscard]] bool skill_evt_offered() const;
    [[nodiscard]] const std::vector<VivariumSkillLevelView>& get_skill_levels() const;
    [[nodiscard]] bool skill_level_offered() const;
    [[nodiscard]] const std::vector<VivariumSurvivalFoodView>& get_survival_foods() const;
    [[nodiscard]] bool survival_food_offered() const;
    [[nodiscard]] const std::vector<VivariumSurvivalComfortView>& get_survival_comforts() const;
    [[nodiscard]] bool survival_comfort_offered() const;
    [[nodiscard]] const std::vector<VivariumSurvivalDangerView>& get_survival_dangers() const;
    [[nodiscard]] bool survival_danger_offered() const;
    [[nodiscard]] const std::vector<VivariumSurvivalSmokeView>& get_survival_smokes() const;
    [[nodiscard]] bool survival_smoke_offered() const;
    ase::kernel::HostStatus stock_figure(uint32_t figure, uint32_t item, double kg, uint32_t piece);
    ase::kernel::HostStatus lay_camp(uint32_t place, double east, double north);
    ase::kernel::HostStatus file_hull(uint32_t corner, uint32_t make, double hx, double hy, double hz);
    ase::kernel::HostStatus file_part(uint32_t patch, double east, double north, double drop, double fall,
                                      double mass, uint32_t make, double rough, double turn_x, double turn_y,
                                      double turn_z, bool fuel);
    [[nodiscard]] bool camp_offered() const;
    [[nodiscard]] const std::vector<VivariumCampBodyView>& get_camp_bodies() const;
    [[nodiscard]] bool camp_body_offered() const;
    [[nodiscard]] const std::vector<VivariumCampRefuelView>& get_camp_refuels() const;
    [[nodiscard]] bool camp_refuel_offered() const;
    [[nodiscard]] const std::vector<VivariumSurvivalFireView>& get_survival_fires() const;
    [[nodiscard]] bool survival_fire_offered() const;
    [[nodiscard]] bool survival_left_offered() const;
    [[nodiscard]] const std::vector<VivariumFigureView>& get_figures() const;
    [[nodiscard]] const FigureStepRing* get_figure_ring(uint32_t object_id) const;
    [[nodiscard]] double get_draw_time_s() const;
    [[nodiscard]] const VivariumFigureCameraView& get_figure_camera() const;
    [[nodiscard]] const std::vector<VivariumFigureGearView>& get_figure_gear() const;
    [[nodiscard]] const VivariumFigureCodeView& get_figure_code() const;
    [[nodiscard]] const std::vector<VivariumFigureBumpView>& get_figure_bumps() const;
    [[nodiscard]] const std::vector<VivariumFigureStandView>& get_figure_stands() const;
    [[nodiscard]] bool figures_standing() const;
    [[nodiscard]] bool figure_offered() const;
    void store_log_line(const char* line, uint32_t len, int level);
    void take_sink_cost(uint64_t& usec, uint32_t& lines);
    void take_lock_wait(uint64_t& usec, uint32_t& waits);
    [[nodiscard]] bool running() const;
    [[nodiscard]] bool has_host() const;
    [[nodiscard]] const char* failure_step() const;
    [[nodiscard]] ase::kernel::HostStatus failure_status() const;
    [[nodiscard]] const VivariumBundleInfo& get_bundle() const;
    [[nodiscard]] double simulation_seconds() const;
    [[nodiscard]] double stage_seconds() const;
    [[nodiscard]] uint64_t tick_count() const;
    [[nodiscard]] uint32_t last_steps() const;
    [[nodiscard]] double pending_seconds() const;
    [[nodiscard]] uint32_t system_count() const;
    [[nodiscard]] uint32_t unit_count() const;
    [[nodiscard]] bool read_pss_kib(uint64_t& out) const;
    [[nodiscard]] bool measure_begin(CycleMeasure& measure) const;
    bool measure_cycle(CycleMeasure& measure, std::string& line);
    [[nodiscard]] ase::kernel::HostStatus schedule_runs(const char* schedule, uint64_t* runs) const;
    [[nodiscard]] bool threaded() const;
    [[nodiscard]] uint64_t tick_serial() const;
    [[nodiscard]] uint64_t last_tick_usec() const;
    [[nodiscard]] GodotHostCallStages last_call_stages() const;
    bool measure_cycle_note(CycleMeasure& measure, const std::string& prefix, std::string& line);
    bool measure_step_note(CycleMeasure& measure, const std::string& prefix, std::string& line);
    bool measure_pools_note(CycleMeasure& measure, const std::string& prefix, std::string& line);
    [[nodiscard]] static const char* status_name(ase::kernel::HostStatus status);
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
    [[nodiscard]] std::unique_ptr<GodotHostHandover> hand_over(ase::kernel::HostStatus status,
                                                               std::unique_ptr<GodotHostHandover> reuse);
    [[nodiscard]] GodotHostAnswers read_answers() const;   // back: what the main thread may ask of the host
    template <typename Visit>
    void visit_views(GodotHostViews& views, Visit&& visit);  // every view of this manager beside the same view of `views`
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
