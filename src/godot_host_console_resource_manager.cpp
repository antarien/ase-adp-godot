/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_console_resource_manager.cpp
 * @brief       GodotHostResourceManager console - the writer thread of the host's lines and the host's log sink
 * @description The loop of the console writer, its start and stop, and the log sink of every host of the manager
 *              (register P0866). They stood in godot_host_resource_manager.cpp; the split of that source by purpose
 *              (register D3291) lays them here, their bodies and comments unchanged.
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
 *   store_log_line()             the console writer
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ host's line    │ ───────> │ write_console: one flush per batch │
 *   │ host gone      │ ───────> │ stop_console: queue written first  │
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

#include "godot_host_console_resource_manager.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager::store_log_line
#include <ase/adp/godot/host/types.hpp>                         // GODOT_LOG_LEVEL_MAX, _ERROR, GODOT_LOG_SOURCE
#include <ase/utils/boot_clock.hpp>                             // boot_nanos: the clock of the write cost
#include <ase/utils/clock.hpp>                                  // NANOS_PER_MICRO, the divisor of boot_nanos()

#include <atomic>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#if defined(__ANDROID__)
#include <android/log.h>
#endif

namespace ase::adp::godot {

namespace {

#if !defined(__ANDROID__)
/** The loop of the console writer: every queued batch out under one lock of stdout; ends once stopped and empty. */
void write_console(GodotConsoleWriter& writer, std::atomic<uint64_t>& usec) {
    std::vector<std::string> batch;
    std::unique_lock<std::mutex> lock(writer.mutex);
    bool open = true;
    while (open) {
        writer.wake.wait(lock, [&writer] { return writer.stopping || !writer.queued.empty(); });
        open = !writer.queued.empty();
        if (open) {
            batch.swap(writer.queued);
            const uint64_t through = writer.asked;
            lock.unlock();
            /* THE COST OF THE WRITE IS COUNTED (P0762): from asking for the lock of stdout to releasing it, so a wait
             * behind Godot's own print on the main thread, which takes the same lock, is part of it; the long frame
             * watch prints the sum beside rest_usec. It is the writer's time now, never the host's. */
            const int64_t lock_asked_ns = ase::utils::boot_nanos();
            flockfile(stdout);
            for (const std::string& line : batch) {
                std::fwrite(line.data(), 1u, line.size(), stdout);
                std::fputc('\n', stdout);
            }
            std::fflush(stdout);
            funlockfile(stdout);
            const int64_t held_ns = ase::utils::boot_nanos() - lock_asked_ns;
            usec.fetch_add(static_cast<uint64_t>((held_ns > 0 ? held_ns : 0) / ase::utils::NANOS_PER_MICRO),
                           std::memory_order_relaxed);
            batch.clear();
            lock.lock();
            writer.done = through;
            writer.written.notify_all();
        }
    }
}
#endif  // Android writes logcat at once from the thread that logs (store_log_line), so it starts no writer

}  // anonymous namespace

#if !defined(__ANDROID__)
/** Start the console writer of a manager before its first host; a running one is kept. */
void start_console(std::unique_ptr<GodotConsoleWriter>& console, std::atomic<uint64_t>& usec) {
    if (console) {
        return;
    }
    console = std::make_unique<GodotConsoleWriter>();
    GodotConsoleWriter& writer = *console;
    writer.thread = std::thread([&writer, &usec] { write_console(writer, usec); });
}
#endif  // Android writes logcat at once from the thread that logs (store_log_line), so it starts no writer

/** Stop the console writer once its host is gone: every queued line is written before the thread ends. */
void stop_console(std::unique_ptr<GodotConsoleWriter>& console) {
    if (!console) {
        return;
    }
    {
        const std::lock_guard<std::mutex> lock(console->mutex);
        console->stopping = true;
    }
    console->wake.notify_one();
    if (console->thread.joinable()) {
        console->thread.join();
    }
    console.reset();
}

/**
 * The host's log sink. It may run on the logging worker, so it only hands the line to the
 * manager that booted the host (KernelHostLogFn contract: enqueue, never touch the scene).
 */
void queue_host_line(const char* line, uint32_t len, int level, void* user) {
    static_cast<GodotHostResourceManager*>(user)->store_log_line(line, len, level);
}

// LOG LINES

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
void GodotHostResourceManager::store_log_line(const char* line, uint32_t len, int level) {
    if (line == nullptr) {
        return;
    }
    // The node prints line by line; the trailing line break of the formatter would double it.
    while (len > 0u && (line[len - 1u] == '\n' || line[len - 1u] == '\r')) {
        len -= 1u;
    }
#if defined(__ANDROID__)
    // PLAN 02.1: the native logcat sink. Written now, from the thread that wrote the line - a line
    // queued for the next frame dies with a process that never reaches that frame. The spdlog
    // levels 0..5 (trace .. critical) map onto the contiguous logcat priorities VERBOSE .. FATAL
    // of the NDK ABI. Nothing here touches a Godot object.
    const std::string text(line, len);
    const int clamped = level < 0 ? 0 : (level > GODOT_LOG_LEVEL_MAX ? GODOT_LOG_LEVEL_MAX : level);
    __android_log_write(ANDROID_LOG_VERBOSE + clamped, GODOT_LOG_SOURCE, text.c_str());
#else
    /* THE CONSOLE SINK, WRITTEN LIKE logcat: now, from the thread that wrote the line, never queued for the main
     * thread. A queue the node prints line by line with UtilityFunctions::print puts every burst of the log onto the
     * main thread before the frame clock, so a flood costs frames instead of host time. The stream stays whole and in
     * order: one locked write of the line and its break, flushed at once, so the console the acceptance reads
     * (`<label>_godot.log`) holds every line, and the last lines before a crash are not lost in a buffer, the reason
     * the Android branch writes at once too. The level tag is part of the line already. */
    /* A MANAGER WITH A HOST HANDS THE LINE TO ITS CONSOLE WRITER (P0866): the thread that logs only queues it and goes
     * on; a line from GODOT_LOG_LEVEL_ERROR up waits until the writer has it in the console. */
    if (console_) {
        std::unique_lock<std::mutex> lock(console_->mutex);
        console_->queued.emplace_back(line, static_cast<std::size_t>(len));
        console_->asked += 1u;
        const uint64_t ticket = console_->asked;
        console_->wake.notify_one();
        if (level >= GODOT_LOG_LEVEL_ERROR) {
            GodotConsoleWriter& writer = *console_;
            writer.written.wait(lock, [&writer, ticket] { return writer.done >= ticket; });
        }
        sink_lines_.fetch_add(1u, std::memory_order_relaxed);
        return;
    }
    /* WITHOUT A WRITER (before the first host, after clear_all): the line is written here and now, so none is lost.
     * THE COST OF THE WRITE IS COUNTED (P0762): from asking for the lock to releasing it, so a wait behind Godot's own
     * print on the main thread, which takes the same stdout lock, is part of it. The long frame watch reads the sum
     * once per _process and prints it beside rest_usec: a long frame whose sink time is small did not wait here. */
    const int64_t lock_asked_ns = ase::utils::boot_nanos();
    flockfile(stdout);
    std::fwrite(line, 1u, len, stdout);
    std::fputc('\n', stdout);
    std::fflush(stdout);
    funlockfile(stdout);
    const int64_t held_ns = ase::utils::boot_nanos() - lock_asked_ns;
    sink_usec_.fetch_add(static_cast<uint64_t>((held_ns > 0 ? held_ns : 0) / ase::utils::NANOS_PER_MICRO),
                         std::memory_order_relaxed);
#endif
    sink_lines_.fetch_add(1u, std::memory_order_relaxed);
}

/**
 * The sink's cost since the last call, this manager's and the host thread's (back_) summed,
 * and both counters back to zero: `usec` the time at and under the stdout lock, `lines` the
 * lines written. The long frame watch reads it once per _process (P0762).
 */
void GodotHostResourceManager::take_sink_cost(uint64_t& usec, uint32_t& lines) {
    usec = 0u;
    lines = 0u;
    if (back_) {
        back_->take_sink_cost(usec, lines);  // the lines the host's own thread wrote
    }
    usec += sink_usec_.exchange(0u, std::memory_order_relaxed);
    lines += sink_lines_.exchange(0u, std::memory_order_relaxed);
}

void GodotHostResourceManager::count_lock_wait(int64_t asked_ns) {
    // THE MAIN THREAD'S WAIT FOR THE HOST THREAD'S LOCK (B1754): from asking for worker_->mutex to holding it. The
    // host thread holds it only while it takes requests and measure jobs (serve_hand); the frame call never asks for
    // it (the mailboxes of GodotHostWorker), so a HUD whose wall time runs past its CPU time shows here whether its notes
    // waited on that lock; the long frame watch prints the sum beside sink_usec.
    const int64_t waited_ns = ase::utils::boot_nanos() - asked_ns;
    lock_wait_usec_.fetch_add(static_cast<uint64_t>((waited_ns > 0 ? waited_ns : 0) / ase::utils::NANOS_PER_MICRO),
                              std::memory_order_relaxed);
    lock_waits_.fetch_add(1u, std::memory_order_relaxed);
}

/**
 * The main thread's wait for the host thread's lock (worker_->mutex) since the last call, and
 * the counter back to zero: `usec` the microseconds from asking for the lock to holding it, summed
 * over note, submit_request and advance_handover, `waits` how many times it was asked for. The
 * host thread holds the same lock while it hands a finished tick over (append_grnd_rst_batch of a
 * set the front has not taken), so a long frame whose HUD wall time runs past its CPU time names
 * here whether the main thread waited on that lock (B1754). The long frame watch reads it once
 * per _process.
 */
void GodotHostResourceManager::take_lock_wait(uint64_t& usec, uint32_t& waits) {
    usec = lock_wait_usec_.exchange(0u, std::memory_order_relaxed);
    waits = lock_waits_.exchange(0u, std::memory_order_relaxed);
}

}  // namespace ase::adp::godot
