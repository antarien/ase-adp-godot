#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_thread_resource_manager.hpp
 * @brief       GodotHostWorker - the types the host thread of GodotHostResourceManager and its front share
 * @description The request, measure job, handover set, ground buffer pair and worker of the host's own thread,
 *              private to the parts of GodotHostResourceManager under src. They stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291) lays them
 *              here, every name, field and comment unchanged, so each part that serves the thread or the frame
 *              call reads the same definitions. No public header includes this one, so a change here compiles
 *              only the parts of the manager.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-26
 * @modified    2026-12-26
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   Main thread (front)          Host thread (back_)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ advance()      │ <─────── │ GodotHostHandover via ready        │
 *   │ front set      │ ───────> │ spent sets, filed frames, requests │
 *   └────────────────┘          └────────────────────────────────────┘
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

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_host_camp_view.hpp>  // VivariumCampBodyView, VivariumCampRefuelView: the views of every set hold them by value
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>  // GodotGrndRstResourceManager: the two buffers of a ground store
#include <ase/adp/godot/tube/godot_knot_resource_manager.hpp>        // GodotKnotResourceManager: the knots of a set
#include <ase/adp/godot/ground_raster/types.hpp>  // GODOT_GRND_RST_REACH_NONE: the reach of a level no record named
#include <ase/adp/godot/host/types.hpp>           // GODOT_HOST_MARK_DRAIN_CAPACITY: layers one take_changed hands back
#include <ase/kernel/kernel_host_raster_tile.hpp> // HostRasterLevelsMax: the drawing levels one port carries

#include <atomic>
#include <condition_variable>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#include <sys/resource.h>  // rusage: faults and switches of the last tick (B3174)

namespace ase::adp::godot {

// the kernel names the types below use, as the parts of the manager spell them
using ase::kernel::HostStatus;
using ase::kernel::KernelHostInput;

// THE HOST'S OWN THREAD (P0749, host clock in the picture)
//
// WHY A BACK MANAGER: the host refuses every call from a thread other than the one that created it, so the thread
// that ticks must create the host and make every call on it. That thread owns a second manager of this class (back_),
// which boots, ticks and reads the snapshots exactly as a manager without a thread does; the manager the main
// thread holds (the front, worker_ set) never calls the host. What passes between them:
//   front to thread  the seconds of every frame since the last tick, the requests (submit, log lines) and the
//                    measure jobs, under hand.mutex; the thread takes them between two ticks
//   thread to front  GodotHostHandover - views, bundle, knots, answers, status, the simulated time of its state and
//                    the three last fixed states of every figure - made after every tick OUTSIDE the lock and passed
//                    by one pointer swap under it; the front takes it with moves in advance()
// The main thread therefore waits only for the lock, never for a running tick, and draws between the fixed states it
// holds by its own draw clock (PLAN_ASE_TICK T.4 point 3, T.5).

struct GodotHostRequest {
    std::string port;        // submit: the port
    std::string operation;   // submit: the operation
    KernelHostInput input{}; // submit: the input
    bool        note = false;  // a line of the view for the host's log instead of a submit
    std::string text;        // note: the line
};

struct GodotHostMeasureJob {
    const CycleMeasure* key = nullptr;  // the caller's struct names the cursors the thread holds for it
    bool                begin = false;  // begin: set the cursors; otherwise: write the line of the cycle
    bool                pools = false;  // not begin: write the census line of the run instead of the line of the cycle (B1076)
    std::string         pss_read;       // cycle: the memory the asking thread read itself; empty for a line per step
    CycleMeasure        measure;        // begin: the laid lists of units, schedules and organ ports
    std::string         prefix;         // cycle: written before the line
};

struct alignas(64) GodotHostHandover {
    // THE LINE THE FRAME CALL READS (AC-AVT-ADP-GODOT-0010): advance_handover touches only these fields, from status to
    // older, 56 bytes on one cache line of their own (alignas): a set comes out of the host thread's cache, and every
    // further line would be a miss on the main thread.
    HostStatus                                status = ase::kernel::HostStatusOk;  // the status of the tick(s) this set ends
    bool                                      kinetic_known = false;  // host.kinetic answered a record: the stamp below holds
    bool                                      running = false;  // answers.running beside it: the frame call asks it of every set (running())
    double                                    sim_s = 0.0;      // simulated time of the state this set ends: the Kinetic time after its last fixed step
    double                                    wall_s = 0.0;     // simulated time of the wall clock when the state was read: the Kinetic time plus its account
    double                                    dropped_s = 0.0;  // seconds the Kinetic account did not hold since the start (the net, 0 in operation)
    double                                    cap_hits = 0.0;   // ticks in which the net KINETIC_STEPS_MAX held whole steps back (PLAN_ASE_TICK T.4 point 4)
    // THE GROUND STORES ARE DOUBLE BUFFERED (AC-AVT-ADP-GODOT-0010, PLAN_ASE_TICK T.4 point 3): the back store the
    // host thread laid up to this tick. The front owns the store it draws (GodotHostWorker::front_raster); a set that
    // brings one swaps it in by pointer and the set the front gives up carries the store it drew back to the thread.
    // Empty while both stores were out or nothing new was laid: the front keeps drawing its own.
    std::unique_ptr<GodotGrndRstResourceManager> raster_store;
    std::unique_ptr<GodotGrndRstResourceManager> flat_store;
    std::unique_ptr<GodotHostHandover> older;  // a set the front gave up before this one that the thread had not taken
    std::unique_ptr<GodotKnotResourceManager> knots;  // the knots of the set; the front reads them as they came (knots())
    GodotHostViews                            views;
    VivariumBundleInfo                        bundle;
    GodotGrndRstBatch                         raster;  // the ground skin tiles read in this tick; the host thread lays them into its back store (lay_back_store)
    GodotGrndRstBatch                         flat;    // the levelling class tiles read in this tick, laid the same way (T.25 point 2)
    // THE REVISION A READER HOLDS NEVER COMES BACK (B2598): each buffer counts its own get_revision, and the listings
    // of the drawing land only on the front's. Both readers of a revision follow the store with it (UiGround::follow
    // store_, the water ground scene_raster_store_), so a swap hides no change from them. These fields carry the
    // revision order between the two buffers for a reader of the revision alone: a buffer whose bytes changed (fresh
    // above 0) goes to the front only above the revision of the front's buffer (front_rev); else it stays out
    // (refused) and the thread raises it before it hands it again (raise_revision, a call of the ground store).
    uint64_t raster_fresh = 0u;
    uint64_t flat_fresh = 0u;
    bool     raster_refused = false;
    bool     flat_refused = false;
    uint64_t raster_front_rev = 0u;
    uint64_t flat_front_rev = 0u;
    GodotHostAnswers                          answers;
    std::unordered_map<uint32_t, FigureStepRing> rings;  // figure object id → its three last fixed states, each with its simulated time
    std::unordered_map<uint32_t, FigureStepRing> turns;  // camp body id → its three last fixed turns (rotation vector in x, y, z), the times of rings
    mutable std::vector<VivariumCampBodyView>    camp_drawn;  // main thread only: the camp bodies of views turned at camp_drawn_s (get_camp_bodies)
    mutable double                               camp_drawn_s = 0.0;
    mutable bool                                 camp_drawn_known = false;  // camp_drawn holds the turns of camp_drawn_s
    std::unordered_map<uint32_t, FigureStepRing> courses;  // figure object id → its three last fixed courses (in x), the times of rings
    mutable std::vector<VivariumFigureView>      figures_drawn;  // main thread only: the figures of views at the course of figures_drawn_s (get_figures)
    mutable double                               figures_drawn_s = 0.0;
    mutable bool                                 figures_drawn_known = false;  // figures_drawn holds the courses of figures_drawn_s
    FigureStepRing                               camera_eyes;  // the three last fixed eyes of the player camera, the times of rings
    FigureStepRing                               camera_aims;  // the three last fixed aims of the player camera, the same times
    mutable VivariumFigureCameraView             camera_drawn;  // main thread only: the camera of views at camera_drawn_s (get_figure_camera)
    mutable double                               camera_drawn_s = 0.0;
    mutable bool                                 camera_drawn_known = false;  // camera_drawn holds eye and aim of camera_drawn_s
};

/**
 * The two buffers of one ground store and the batches between them (AC-AVT-ADP-GODOT-0010, PLAN_ASE_TICK T.4 point 3),
 * touched by the host thread only, its one writer. One buffer is the front's, which only reads it; the other lies
 * here or travels in a set. Every batch of a tick gets the next number and stays in the log until both buffers hold
 * it, so the buffer that comes back is laid up to the newest batch on this thread and the frame call only swaps it in
 * (probe b2456_store_cost_1120: laying one finest tile down costs 95670 ns, an empty batch 20 ns).
 */
struct GodotGrndBuffers {
    std::unique_ptr<GodotGrndRstResourceManager> spare;  // the buffer on this thread, none while both buffers are out
    bool     started = false;   // spare was made; at the first set both buffers are empty, as the front's is at boot
    uint64_t spare_seq = 0u;    // the newest batch spare holds
    uint64_t front_seq = 0u;    // the newest batch the front's buffer holds
    uint64_t handed_seq = 0u;   // the newest batch the buffer of the newest set holds
    uint64_t latest_seq = 0u;   // the number of the newest batch
    uint64_t fresh = 0u;        // listings spare took from batches the front's buffer lacks (get_revision steps)
    uint64_t raise_above = 0u;  // the front refused spare at this revision of its own: spare goes above it first
    std::vector<std::pair<uint64_t, GodotGrndRstBatch>> log;  // every batch one of the buffers lacks, oldest first
};

// THE FRAME CALL TAKES NO LOCK (AC-AVT-ADP-GODOT-0010, register B2456). Taking hand.mutex in every frame cost a
// compare and swap and a release on a line the host thread wrote, the frame fields beside it and, whenever the thread
// had asked for the lock meanwhile, a wake by system call: the stage lines of the adapter run measured the lock stage
// at 771 to 1813 ns after the thread stopped sleeping on it. The frame call and the thread meet in three mailboxes of
// one slot each, one producer and one consumer per slot, so a frame touches a line the thread wrote only after the
// thread laid something there. The mutex still guards the boot, the stop, the requests and the measure jobs.
struct alignas(64) GodotHostWorker {
    // host thread → front: the last finished tick, until the front takes it. Only the thread lays a set here and
    // only into a slot the front emptied (serve_hand); only the front empties it, with one load and one store and no
    // locked instruction (advance_handover, register B2456).
    std::atomic<GodotHostHandover*>  ready{nullptr};
    // thread: the set it laid into ready last, kept by this thread alone and only ever prefetched, never read; once
    // the front swapped it in, its head line is the line the frame call reads first (B3156, AC-AVT-ADP-GODOT-0010).
    // A prefetch of a set the thread freed since asks a line and touches nothing.
    const GodotHostHandover*         laid = nullptr;
    // THE SPENT SET IS FREED ON THE THREAD (AC-AVT-ADP-GODOT-0010): after the frame call swapped a set in, the set it
    // gave up holds the views, knots and the store the front drew before. front → host thread: the front lays its chain of given-up sets
    // here only while the slot is empty, the thread empties it at its next pass and frees the chain outside the frame
    // call. The frame call frees nothing.
    std::atomic<GodotHostHandover*>  spent{nullptr};
    // THE SPENT SETS ARE FILLED AGAIN, NEVER FREED (B3587, AC-AVT-ADP-GODOT-0010): freeing a set gave its large view
    // buffers back to the system, and the unmap sent a TLB shootdown to every core the process ran on; the budget run
    // ase-adp-godot-acceptance-test-1797614508 read irqs TLB=1 and CAL=1 on the main thread's core inside the 68 us of
    // the main_wait scenario, beside a frame call of 5731 ns. The thread chains the sets it took back here (by
    // `older`), and hand_over fills one of them, so their vectors and maps keep their capacity. Host thread only.
    std::unique_ptr<GodotHostHandover> reuse_sets;
    // THE SET THAT WAITS FOR AN EMPTY SLOT (register B2456, AC-AVT-ADP-GODOT-0010): a pass that finds the front has
    // not taken the last set keeps its own here instead of taking that one back, so the slot has one emptier and the
    // frame call needs no exchange. The next pass replaces it with a newer one, or the next turn lays it once the
    // front emptied the slot. Host thread only.
    std::unique_ptr<GodotHostHandover> waiting_set;
    // front → host thread: the frames filed since the thread's last drain, on a line of their own. `filed` is the
    // gate: the front writes the three fields only while it is false and then sets it with release; the thread reads
    // them only while it is true and clears it with release. A frame that finds it set keeps its seconds in front_*
    // and files them with a later frame, never capped and never dropped.
    alignas(64) std::atomic<bool>    filed{false};
    double                           elapsed_s = 0.0;  // seconds of the frames filed since the thread's last drain
    double                           longest_s = 0.0;  // the longest of those frames
    uint32_t                         frames = 0;
    // THE LONGEST WHOLE CALL GOES THROUGH THE MAILBOX (register B2456, AC-AVT-ADP-GODOT-0010): the stage ticks of the
    // longest frame call since the filing before, laid by the front under the same gate as the frames. It stood on the
    // stage line, and the thread took it there with an exchange in every pass, so the thread owned that line and the
    // next frame call's first store waited for it to come back from the thread's core.
    uint32_t                         call_top_ticks = 0u;
    // THE THREAD WAKES ITSELF (AC-AVT-ADP-GODOT-0010, PLAN_ASE_TICK T.4 point 2): the front files its frame with its
    // time and never signals; the thread sleeps until its next fixed step time (serve_hand, host_wake_due), and the
    // filed time only sets where its first pass span begins. Relaxed atomic: read by the thread while the front may
    // lay the next one.
    std::atomic<uint64_t>            filed_tick{0u};  // stage_tick of the last filed frame, boot time by boot_of_tick
    std::atomic<int64_t>             frame_ns{0};  // the length of that frame in nanoseconds, 0 before the first
    // the front's own slot of given-up sets (only the main thread touches it), laid into `spent` when that is empty
    std::unique_ptr<GodotHostHandover> front_spent;
    // main thread only: the set the front draws, swapped in as one pointer by the frame call (AC-AVT-ADP-GODOT-0010);
    // every getter reads its views from here (front_view), none before the boot handed its first set. THESE FIELDS
    // START A CACHE LINE OF THEIR OWN: beside ready and spent, which the host thread writes, every frame call that
    // filed its seconds here found the line in the thread's cache.
    alignas(64) std::unique_ptr<GodotHostHandover> front;
    // main thread only: the ground stores the front draws (ground_raster, ground_flat). A set that brings a store swaps
    // it in here by pointer in the frame call and takes the one it replaces back to the thread (advance_handover).
    std::unique_ptr<GodotGrndRstResourceManager> front_raster;
    std::unique_ptr<GodotGrndRstResourceManager> front_flat;
    // main thread only: the frames whose call found the lock held (advance_handover); they go in with the next frame
    double                           front_elapsed_s = 0.0;
    double                           front_longest_s = 0.0;
    uint32_t                         front_frames = 0u;
    // THE LONGEST CALL BETWEEN TWO FILINGS (register B2456): the six stage stamps hold the last call only, and a pass
    // that drains several frames never sees the calls before it, so the one call that ran over AC-AVT-ADP-GODOT-0010
    // (7 us at sample 66 in the adapter run of 2026-12-08 02:22, while no line named a sum over 200 ns) was lost. Main
    // thread only: raised to the ticks of every whole call, head to tail, that took longer, laid into call_top_ticks
    // with the next filing and started anew there; the thread names it when it rises above the longest it named.
    uint32_t                         front_call_top_ticks = 0u;
    // main thread only: the stamps the head and the tail stage share with advance_handover, read off the cycle counter
    // (stage_tick) once per stage border: seven CLOCK_BOOTTIME reads after a pause of one frame ran over 1000 ticks in
    // 399 of 400 rounds, seven counter reads in 4 of 400 (probe b2456_stamp_counter_1652, register B2456)
    uint64_t                         front_head_tick = 0u;  // entry of advance()
    uint64_t                         front_last_tick = 0u;  // the last stamp advance_handover read
    // THE FRAME CALL TIMES ITS OWN STAGES (AC-AVT-ADP-GODOT-0010, register B2456): the criterion sees only the sum of
    // one call, and a call that runs over it names no stage. The main thread lays the counter ticks of its last call
    // here (stage_tick); the host thread reads them at its next pass, turns them into nanoseconds (ticks_to_ns) and
    // writes a line whenever their sum rises above the longest it named (serve_hand). Relaxed atomics on a line of
    // their own, so neither side waits.
    alignas(64) std::atomic<uint32_t> stage_entry_ticks{0u};  // from entering the call to the mailboxes
    std::atomic<uint32_t>            stage_lock_ticks{0u};    // filing the frames and emptying the ready slot
    std::atomic<uint32_t>            stage_adopt_ticks{0u};   // adopt of a ready set, 0 in a call without one
    std::atomic<uint32_t>            stage_swap_ticks{0u};    // the pointer swap after adopt, 0 in a call without one
    std::atomic<uint32_t>            stage_head_ticks{0u};    // advance() before advance_handover: the draw clock (B2456)
    std::atomic<uint32_t>            stage_tail_ticks{0u};    // advance() after advance_handover: the clock's drop (B2456)
    // THE COUNTER'S ORIGIN (register B2456): laid by the main thread before the host thread starts and never written
    // after, so the thread turns ticks into nanoseconds and a filed tick into boot time (ticks_per_ns, boot_of_tick)
    uint64_t                         tick_origin = 0u;        // stage_tick at the start of the worker
    int64_t                          tick_origin_ns = 0;      // boot_nanos read beside it
    alignas(64) std::thread          thread;  // the rest on lines of its own, off the front's line
    std::mutex                       mutex;   // boot, stop, requests and measure jobs; never taken by the frame call
    std::condition_variable          done;    // the thread finished its boot
    bool                             stop = false;
    bool                             booted = false;
    HostStatus                       boot_status = ase::kernel::HostStatusOk;
    std::vector<GodotHostRequest>    requests;
    std::vector<GodotHostRequest>    held;     // thread only: what a full port could not take, first after the next tick
    std::vector<GodotHostMeasureJob> measures;
    std::unordered_map<const CycleMeasure*, CycleMeasure> cycles;  // thread only: the cursors, by the caller's struct
    GodotGrndBuffers                 raster_buffers;  // thread only: the buffers of the ground skin store (lay_back_store)
    GodotGrndBuffers                 flat_buffers;    // thread only: the buffers of the levelling class store
    // NOTHING THE THREAD WRITES SHARES THE LINE OF THE STAGE STAMPS (AC-AVT-ADP-GODOT-0010): the main thread writes
    // that line in every frame call, and the fields below stood on it until the thread wrote them at its first drain
    // and the first frame call waited for the line (red at sample 1, adapter run of 2026-12-08 03:12:50). They lie
    // here, behind the thread, on the thread's own lines.
    uint32_t                         stage_top_ns = 0u;       // thread only: the longest sum of the six a line named
    uint32_t                         call_top_ns = 0u;        // thread only: the longest whole call a line named
    // THE STAND OF THE FIGURES THE START SCREEN WAITS FOR (AC-AVT-ADP-GODOT-0013): the start world run of 2026-12-08
    // 02:32 never lifted in 30 s and no line named which part held it; serve_hand names the stands with ground and
    // the figures of the body port each time either count changes (grounded << 16 | figures), never per pass
    uint32_t                         stands_noted = UINT32_MAX;  // thread only: the counts the last stand line named
    // THE READINGS OF THE START SCREEN (AC-AVT-ADP-GODOT-0013): the figure stood on its ground from 03:17:17 in the
    // adapter run of 2026-12-08 and the screen still never lifted, so serve_hand names the other readings the start
    // hold asks (announced patches, brooks, ground, scene, sky and clock) each time one of them changes
    uint64_t                         start_noted = UINT64_MAX;  // thread only: the readings the last start line named
    // THE LONGEST TICK OF EACH SECOND (AC-AVT-ADP-GODOT-0004): the criterion reads only tick_usec_ per frame and named
    // a step over the frame budget at sample 71 with no line saying what the step did. Each second of this thread the
    // longest tick, its fixed steps and the frame span it served are kept; a second whose longest tick outran its own
    // span (the host fell behind the frames) gets one line at its end, a second that kept up gets none
    // THE STEP CLOCK OF THE THREAD (PLAN_ASE_TICK T.4 point 2): the thread wakes at every fixed step time of the boot
    // clock and runs one pass with the boot time since its last pass, never with the summed frame time of the front
    int64_t                          step_due_ns = 0;             // thread only: boot_nanos of the next fixed step
    int64_t                          step_last_ns = 0;            // thread only: boot_nanos of the last pass
    double                           kinetic_cap_hits = 0.0;      // thread only: cap_hits of host.kinetic last read (T.4 point 4)
    int64_t                          tick_window_ns = 0;          // thread only: boot_nanos at the start of the second
    uint64_t                         tick_window_top_us = 0u;     // thread only: the longest tick of the second
    uint64_t                         tick_cpu_us = 0u;            // thread only: CPU time of the host's thread in the last tick
    rusage                           tick_usage{};                // thread only: faults and switches of the last tick (B3174)
    uint64_t                         tick_window_cpu_us = 0u;     // thread only: CPU time of the longest tick of the second
    uint64_t                         tick_window_span_us = 0u;    // thread only: the frame span that tick served
    uint32_t                         tick_window_steps = 0u;      // thread only: the fixed steps of that tick
    uint32_t                         tick_window_ticks = 0u;      // thread only: the ticks of the second
    // the slow tiers that ran inside that tick, one bit per probe schedule of tick_window_probes (Adaptive,
    // Cyclic, Progressive): about 55 ticks of a second stay in the frame and only the longest leaves it, so the
    // tier of a slow interval that ran in it names the stretch that outran the frame (draft log 2026-12-08 04:15)
    uint32_t                         tick_window_tiers = 0u;      // thread only: the tiers of the longest tick
    // THE COSTLIEST UNITS OF THE LONGEST TICK (AC-AVT-ADP-GODOT-0004, register B3121): the kernel names a unit only
    // when it sets a new peak of its own, so the pass that breaks the frame budget had no reading of its own; the
    // cursors are the running unit times of the App (unit_time), read after every tick for the schedules it ran
    CycleMeasure                     pass_units;                  // thread only: units, schedules and seen_us per pair
    std::vector<uint64_t>            pass_pair_runs;              // thread only: run count per pair at the last read
    std::vector<std::vector<std::size_t>> pass_schedule_members;  // thread only: the units seen running per schedule
    std::string                      tick_window_units;           // thread only: the costliest units of the longest tick
    // THE TICK OVER ONE FRAME (AC-AVT-ADP-GODOT-0004, B3121): the line above names a tick only over the span it served
    // (33 ms), the step that broke 0004 took 27.5 ms; a tick over one frame of view.frame_budget_ms names its units
    // at the edge it crosses, with the ticks over the frame since the last such line
    bool                             tick_over_frame = false;     // thread only: the last tick ran over one frame
    uint32_t                         tick_over_frame_count = 0u;  // thread only: ticks over one frame since the last edge
    // the run of 11:07 aborted inside a stretch of ticks over the frame, so its edge was an earlier, shorter tick: a
    // tick longer than every tick of the stretch so far names its units as well
    uint64_t                         tick_over_frame_top_us = 0u; // thread only: the longest tick of the stretch
    // THE FIRST FRAME CALL WHOLE (register B2456): every red run of AC-AVT-ADP-GODOT-0010 broke at its first sample,
    // also after host_main had mapped every code page of the program. The frame call lays only its stage stamps; the
    // thread takes them at its first drain of filed frames as the first call's (serve_hand) and names them once, so
    // the frame call carries no timing of its own (operator 2026-12-07 15:39).
    std::atomic<uint32_t>            first_call_ns{0u};    // thread: the first drained call from entry to its last stage, 0 before
    std::atomic<uint32_t>            first_stages_ns{0u};  // thread: the four stages of that same call, summed
    bool                             first_named = false;  // thread only: the line of the first call is written
    // thread only: the fixed turns of every camp body, each the rotation vector of its state in x, y and z with the
    // simulated time of the place ring of the same state (PLAN_ASE_TICK T.5 point 2); every set carries a copy
    std::unordered_map<uint32_t, FigureStepRing> camp_turns;
    // thread only: the fixed courses of every figure, the course of each state in x with the simulated time of its
    // place ring (PLAN_ASE_TICK T.5 point 2); every set carries a copy
    std::unordered_map<uint32_t, FigureStepRing> figure_courses;
    // thread only: the fixed eyes and aims of the player camera with the simulated time of the place rings
    // (PLAN_ASE_TICK T.5 point 2); emptied when no camera follows a figure; every set carries a copy
    FigureStepRing camera_eyes;
    FigureStepRing camera_aims;
    uint32_t       camera_figure = 0u;  // the figure the rings followed, so a camera of another figure starts fresh
    // the sets still in a mailbox when the worker goes (after the thread joined) are freed with it
    ~GodotHostWorker() {
        const std::unique_ptr<GodotHostHandover> left_ready(ready.exchange(nullptr, std::memory_order_acquire));
        const std::unique_ptr<GodotHostHandover> left_spent(spent.exchange(nullptr, std::memory_order_acquire));
    }
};

// THE GROUND BUFFERS OF THE HOST THREAD: the helpers serve_hand calls on each tick's batch, shared by the parts

/** Whether a batch of a tick changes a ground store: tiles, a reset, a reach of a window or an edge of the skin. */
inline bool batch_carries(const GodotGrndRstBatch& batch) {
    if (batch.reset || !batch.heads.empty() || batch.morph_m > 0.0f || batch.chunk_m > 0.0f || batch.tile_m > 0.0f) {
        return true;
    }
    for (const uint32_t reach : batch.reaches) {
        if (reach != GODOT_GRND_RST_REACH_NONE) {
            return true;
        }
    }
    return false;
}

/** Take every layer `store` lists as changed, on the host thread: the front drew those layers from its own buffer. */
inline void drop_marks(GodotGrndRstResourceManager& store) {
    uint32_t taken[GODOT_HOST_MARK_DRAIN_CAPACITY];
    for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax; ++level) {
        while (store.take_changed(level, taken, GODOT_HOST_MARK_DRAIN_CAPACITY) > 0u) {
        }
    }
}

/**
 * A buffer comes back to the host thread: from the spent set after the front swapped it out (`adopted`, the front now
 * draws the buffer of the newest set), or out of a set the front never took (the front still draws its own).
 */
inline void take_buffer_back(GodotGrndBuffers& buffers, std::unique_ptr<GodotGrndRstResourceManager>& store,
                             bool adopted) {
    if (!store) {
        return;
    }
    buffers.spare = std::move(store);
    if (adopted) {
        buffers.spare_seq = buffers.front_seq;
        buffers.front_seq = buffers.handed_seq;
    } else {
        buffers.spare_seq = buffers.handed_seq;
        buffers.handed_seq = buffers.front_seq;
    }
}

/**
 * THE HOST THREAD LAYS THE TILES, THE FRAME ONLY SWAPS (AC-AVT-ADP-GODOT-0010, PLAN_ASE_TICK T.4 point 3). The batch
 * of this tick is numbered into the log; the buffer on this thread is laid up to the front's buffer first, without
 * marks, since the front drew those layers already, then up to the newest batch with its marks, and goes into the set
 * in `out`. Without a buffer here, or with nothing new for the front, the batches wait in the log.
 */
inline void lay_back_store(GodotGrndBuffers& buffers, GodotGrndRstBatch& batch,
                           std::unique_ptr<GodotGrndRstResourceManager>& out) {
    if (!buffers.started) {
        buffers.spare = std::make_unique<GodotGrndRstResourceManager>();
        buffers.started = true;
    }
    if (batch_carries(batch)) {
        buffers.latest_seq += 1u;
        buffers.log.emplace_back(buffers.latest_seq, std::move(batch));
    }
    batch = GodotGrndRstBatch{};
    if (!buffers.spare || buffers.latest_seq == buffers.front_seq) {
        return;
    }
    GodotGrndRstResourceManager& store = *buffers.spare;
    const bool behind = buffers.spare_seq <= buffers.front_seq;
    for (const auto& entry : buffers.log) {
        if (entry.first > buffers.spare_seq && entry.first <= buffers.front_seq) {
            (void)store.store_batch(entry.second);
        }
    }
    if (behind) {
        drop_marks(store);  // the views take every mark of the frame they draw, so the front drew these layers
    }
    const uint64_t from = behind ? buffers.front_seq : buffers.spare_seq;
    for (const auto& entry : buffers.log) {
        if (entry.first > from) {
            (void)store.store_batch(entry.second);
        }
    }
    buffers.spare_seq = buffers.latest_seq;
    buffers.handed_seq = buffers.latest_seq;
    size_t held = 0u;  // the batches both buffers hold now leave the log in one piece, oldest first
    while (held < buffers.log.size() && buffers.log[held].first <= buffers.front_seq) {
        ++held;
    }
    buffers.log.erase(buffers.log.begin(), buffers.log.begin() + static_cast<std::ptrdiff_t>(held));
    out = std::move(buffers.spare);
}

/**
 * THE FRONT DRAWS THE SET IT TOOK (AC-AVT-ADP-GODOT-0010, PLAN_ASE_TICK T.4 point 3). Swapping some seventy views
 * member by member in the frame call costs microseconds once the set comes out of another core's cache: every hash
 * map rewrites the bucket of its first node (probe b2456_store_cost_1120: 1593 ns cold for the view set alone). So
 * the frame call swaps one pointer, and a getter reads the set the front holds; without a host thread, or before the
 * boot handed its first set, the manager's own members answer, which its own tick fills.
 */
/** The set the front holds, or none without a host thread or before the first swap (the frame call and the getters). */
inline const GodotHostHandover* front_set(const std::unique_ptr<GodotHostWorker>& hand) {
    return hand ? hand->front.get() : nullptr;
}

/** The view `member` of the set the front holds, or the manager's own `own` before the first swap (every getter). */
template <typename T>
const T& front_view(const std::unique_ptr<GodotHostWorker>& hand, const T& own, T GodotHostViews::*member) {
    const GodotHostHandover* set = front_set(hand);
    return set != nullptr ? set->views.*member : own;
}

/** The host's own state as the thread read it with the set the front holds, or the manager's own before the first. */
inline const GodotHostAnswers& front_answers(const std::unique_ptr<GodotHostWorker>& hand, const GodotHostAnswers& own) {
    const GodotHostHandover* set = front_set(hand);
    return set != nullptr ? set->answers : own;
}

}  // namespace ase::adp::godot
