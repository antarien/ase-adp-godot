#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_console_resource_manager.hpp
 * @brief       GodotHostResourceManager console - the writer thread of the host's lines and the host's log sink
 * @description The console writer of the host's lines (register P0866) and the log sink every host of the manager
 *              gets (register D3291): the writer struct, its start before the first host, its stop after the last
 *              one, and the sink that hands a line to the manager that booted the host. They stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose declares them here, so the
 *              boot of the game host and the self test reach them across the parts. Private to the adapter's
 *              sources, never installed.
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
 *   │ host's line    │ ───────> │ queued, one flush per batch        │
 *   │ error line     │ ───────> │ waits until it stands in stdout    │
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

#include <atomic>
#include <condition_variable>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

namespace ase::adp::godot {

/**
 * THE CONSOLE WRITER (register P0866): the thread that writes the host's lines to stdout. The host's logger calls
 * store_log_line on the thread that logs, the host thread inside a pass; a write into a full stdout pipe held that
 * thread there in the adapter budget run of 2026-12-14 01:38 (BdiBelRoomLogSystem ran 416709 us, the gap between
 * its log line and the next one). store_log_line only queues the line; this thread writes the queue in its order,
 * one flush per batch. A line from GODOT_LOG_LEVEL_ERROR up waits until it stands in the console, so the lines that
 * explain a crash are out before the caller goes on.
 */
struct GodotConsoleWriter {
    std::mutex               mutex;
    std::condition_variable  wake;      // the writer: lines queued, or the stop asked
    std::condition_variable  written;   // the caller of an error line: its ticket is written
    std::vector<std::string> queued;    // the lines not yet handed to stdout, oldest first
    uint64_t                 asked = 0u;   // tickets handed out, one per queued line
    uint64_t                 done = 0u;    // tickets whose line stands in the console
    bool                     stopping = false;
    std::thread              thread;
};

#if !defined(__ANDROID__)
/** Start the console writer of a manager before its first host; a running one is kept. */
void start_console(std::unique_ptr<GodotConsoleWriter>& console, std::atomic<uint64_t>& usec);
#endif  // Android writes logcat at once from the thread that logs (store_log_line), so it starts no writer

/** Stop the console writer once its host is gone: every queued line is written before the thread ends. */
void stop_console(std::unique_ptr<GodotConsoleWriter>& console);

/**
 * The host's log sink. It may run on the logging worker, so it only hands the line to the
 * manager that booted the host (KernelHostLogFn contract: enqueue, never touch the scene).
 */
void queue_host_line(const char* line, uint32_t len, int level, void* user);

}  // namespace ase::adp::godot
