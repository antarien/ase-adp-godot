/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_worker_resource_manager.cpp
 * @brief       GodotHostResourceManager worker - the manager's life, the boot of the host thread and its main loop
 * @description The constructor lays the knot store, the destructor clears the manager; boot_threaded maps the code
 *              of the frame call (map_frame_code), starts the host thread and takes the boot set as the first set
 *              of the front; host_main boots the host on that thread, hands the boot set over, sets the thread's
 *              nice value and serves the hand until the stop. They stood in godot_host_resource_manager.cpp; the
 *              split of that source by purpose (register D3291, P2115) lays them here, every body unchanged but the
 *              warning level, now a constant of boot_threaded, and the forward declaration of lay_back_store, which
 *              the private header of the host thread now defines.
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
 *   main thread                  host thread
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ boot_threaded  │ ───────> │ host_main: boot_host, hand_over    │
 *   │ first set      │ <─────── │ boot set, then serve_hand per wake │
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

#include "godot_host_clock_resource_manager.hpp"    // stage_tick, take_without_wait
#include "godot_host_console_resource_manager.hpp"  // GodotConsoleWriter: complete for the destructor
#include "godot_host_thread_resource_manager.hpp"  // GodotHostWorker, GodotHostHandover, lay_back_store

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>      // GodotHostResourceManager
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>  // GodotGrndRstResourceManager: a ground store
#include <ase/adp/godot/host/types.hpp>                             // GODOT_STEP_NONE, GODOT_HOST_THREAD_NICE, GODOT_LOG_SOURCE
// The knots, feet and cut faces of the bark tubes (N0543): knots_ is a unique_ptr to this type, so the
// constructor and the destructor need it complete here; its schedule and page size come with the tube types
#include <ase/adp/godot/tube/godot_knot_resource_manager.hpp>
#include <ase/kernel/kernel_embedded_host.hpp>                      // HostStatus
#include <ase/utils/boot_clock.hpp>                                 // boot_nanos: the origin of the stage stamps

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <utility>

#include <sys/resource.h>  // setpriority: the host thread yields to the frames (P0763)

#include <dlfcn.h>     // dladdr: the object that holds the frame call (register B2456, D2965)
#include <link.h>      // ElfW: the ELF header and program headers of that object
#include <sys/mman.h>  // madvise MADV_POPULATE_READ: its executable segments mapped at the boot
#include <unistd.h>    // sysconf: the page size

namespace ase::adp::godot {

using ase::kernel::HostStatus;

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
HostStatus GodotHostResourceManager::boot(const VivariumStartConfig& config) {
    // Reiniciar runs the same teardown as _exit_tree: the old host, its views and its bundle go
    // first, so no id, input or drawing value of the previous run survives into this one.
    clear_all();
    config_ = config;
    // THE HOST ON A THREAD OF ITS OWN (P0749): the frame never waits for a tick. The thread creates the host - the
    // host refuses every call from another thread - and boots it exactly as below; this manager then only hands
    // it the frames and reads what it hands back.
    if (config_.host_thread) {
        return boot_threaded();
    }
    return boot_host();
}

GodotHostResourceManager::GodotHostResourceManager()
    : failure_step_(GODOT_STEP_NONE), failure_status_(ase::kernel::HostStatusOk) {
    knots_ = std::make_unique<GodotKnotResourceManager>();  // the knot store lives as long as the host (N0543)
}

GodotHostResourceManager::~GodotHostResourceManager() {
    clear_all();
}

namespace {

/**
 * THE CODE OF THE FRAME CALL IS MAPPED AT THE BOOT (register B2456, D2965, AC-AVT-ADP-GODOT-0010). The first frame
 * call ran code pages no boot step had run before: the first touch of a page that stands in the page cache is a
 * minor fault of about 1.8 us (data/probes/runs/b2456_first_touch_1320.txt), and the first call of the adapter run
 * 2026-12-09 13:15:23.969 spent head_ns=5299 of sum_ns=5539 before its handover. The boot asks the kernel to map
 * every executable segment of the object that holds this manager, so the frame call finds its pages mapped; the
 * pages stand in the page cache already, so nothing is read from disk. The object is found by a string of its own
 * read-only data, its segments by its ELF header at the load base. A kernel without MADV_POPULATE_READ or one that
 * refuses it gets every page read once, which maps it the same way. Returns whether the kernel refused a segment.
 */
bool map_frame_code() {
    Dl_info where{};
    if (dladdr("ase-adp-godot frame code", &where) == 0 || where.dli_fbase == nullptr) {
        return true;
    }
    auto* base = static_cast<unsigned char*>(where.dli_fbase);
    const auto* head = static_cast<const ElfW(Ehdr)*>(where.dli_fbase);
    if (head->e_ident[EI_MAG0] != ELFMAG0 || head->e_ident[EI_MAG1] != ELFMAG1 || head->e_ident[EI_MAG2] != ELFMAG2 ||
        head->e_ident[EI_MAG3] != ELFMAG3) {
        return true;
    }
    const auto* segments = static_cast<const ElfW(Phdr)*>(static_cast<const void*>(base + head->e_phoff));
    const auto page = static_cast<ElfW(Addr)>(sysconf(_SC_PAGESIZE));
    // the load base stands at the first loaded segment, page aligned
    ElfW(Addr) low = 0;
    bool low_found = false;
    for (ElfW(Half) i = 0; i < head->e_phnum; ++i) {
        if (segments[i].p_type == PT_LOAD && (!low_found || segments[i].p_vaddr < low)) {
            low = segments[i].p_vaddr;
            low_found = true;
        }
    }
    low &= ~(page - 1);
    bool refused = false;
    for (ElfW(Half) i = 0; i < head->e_phnum; ++i) {
        const ElfW(Phdr)& segment = segments[i];
        if (segment.p_type != PT_LOAD || (segment.p_flags & PF_X) == 0) {
            continue;
        }
        const ElfW(Addr) from = segment.p_vaddr & ~(page - 1);
        const ElfW(Addr) span = segment.p_vaddr + segment.p_memsz - from;
        unsigned char* start = base + (from - low);
#if defined(MADV_POPULATE_READ)
        if (madvise(start, span, MADV_POPULATE_READ) == 0) {
            continue;
        }
        refused = true;
#endif
        for (ElfW(Addr) at = 0; at < span; at += page) {
            const volatile unsigned char* byte = start + at;
            (void)*byte;
        }
    }
    return refused;
}

}  // anonymous namespace

HostStatus GodotHostResourceManager::boot_threaded() {
    // Level of a host line the adapter writes as a warning: index 3 WRN of the ase-log level table (0 TRC .. 5 CRT)
    constexpr int kHostLineLevelWarn = 3;
    // the frame call's code is mapped before the first frame (map_frame_code, register D2965)
    if (map_frame_code()) {
        const char line[] = "[WRN] [ase-adp-godot] frame code mapped page by page: the kernel refused MADV_POPULATE_READ";
        store_log_line(line, static_cast<uint32_t>(sizeof(line) - 1u), kHostLineLevelWarn);
    }
    if (!back_) {
        back_ = std::make_unique<GodotHostResourceManager>();  // kept for the life of the front: the counters only grow
    }
    back_->config_ = config_;
    back_->config_.host_thread = false;
    worker_ = std::make_unique<GodotHostWorker>();
    // THE BACK LAYS THE THREAD'S RINGS THROUGH ITS HAND (B4053): its own worker_ stays null, so the rings of the camp
    // turns, figure courses and camera, and the cap hits, were never filled with a host thread
    back_->hand_ = worker_.get();
    worker_->tick_origin_ns = ase::utils::boot_nanos();  // the origin of the stage stamps, before the thread starts
    worker_->tick_origin = stage_tick();
    worker_->thread = std::thread(&GodotHostResourceManager::host_main, this);
    std::unique_ptr<GodotHostHandover> first;
    HostStatus status = ase::kernel::HostStatusOk;
    {
        std::unique_lock<std::mutex> lock(worker_->mutex);
        worker_->done.wait(lock, [this] { return worker_->booted; });
        first.reset(worker_->ready.exchange(nullptr, std::memory_order_acquire));
        status = worker_->boot_status;
    }
    if (first) {
        // The front draws a ground store from its first set on. The thread counts the front's buffer as empty at the
        // boot: a boot set without a buffer gets an empty one, and where the thread laid its buffer into the boot
        // set, an empty one goes back to it as the buffer the front gave up (lay_back_store, take_buffer_back).
        auto given = std::make_unique<GodotHostHandover>();
        if (first->raster_store) {
            given->raster_store = std::make_unique<GodotGrndRstResourceManager>();
        } else {
            first->raster_store = std::make_unique<GodotGrndRstResourceManager>();
        }
        if (first->flat_store) {
            given->flat_store = std::make_unique<GodotGrndRstResourceManager>();
        } else {
            first->flat_store = std::make_unique<GodotGrndRstResourceManager>();
        }
        worker_->front_raster = std::move(first->raster_store);
        worker_->front_flat = std::move(first->flat_store);
        worker_->front = std::move(first);
        worker_->front_spent = std::move(given);
    }
    return status;
}

void GodotHostResourceManager::host_main() {
    GodotHostWorker& hand = *worker_;
    const HostStatus status = back_->boot_host();
    std::unique_ptr<GodotHostHandover> first = back_->hand_over(status, nullptr);  // the boot set: no set came back yet
    lay_back_store(hand.raster_buffers, first->raster, first->raster_store);  // the tiles of the boot
    lay_back_store(hand.flat_buffers, first->flat, first->flat_store);
    {
        std::unique_lock<std::mutex> lock(hand.mutex, std::defer_lock);
        take_without_wait(lock);
        hand.boot_status = status;
        hand.laid = first.get();
        hand.ready.store(first.release(), std::memory_order_release);
        hand.booted = true;
    }
    hand.done.notify_one();
    // THE FRAME BEFORE THE TICK (P0763): the boot ran at the main thread's priority while the main thread waited for
    // it; from here the thread ticks beside the frames and yields to them where the cores are short. Under NPTL the
    // nice value is per thread, and PRIO_PROCESS with 0 names the calling thread only.
    const int niced = ::setpriority(PRIO_PROCESS, 0, GODOT_HOST_THREAD_NICE);
    if (back_->host_) {
        const std::string line = "host thread nice=" + std::to_string(GODOT_HOST_THREAD_NICE) +
                                 (niced == 0 ? " set" : " refused, the thread ticks at the main thread's priority");
        (void)back_->host_->note(GODOT_LOG_SOURCE, line.c_str());
    }
    while (back_->serve_hand(hand)) {
    }
    back_->clear_all();  // stop and destroy the host on the thread that made it
}

}  // namespace ase::adp::godot
