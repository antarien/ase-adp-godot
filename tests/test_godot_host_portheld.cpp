/**
 * ASE ADAPTER TESTS - GODOT HOST THREAD HOLDS WHAT A FULL PORT CANNOT TAKE
 *
 * @file        test_godot_host_portheld.cpp
 * @design      DSGN_016
 * @brief       Pins that the host thread files more requests on one port than it queues, without one full-port warning
 * @description B1340, PLAN_ASE_VIVARIUM_PHASE_13_LOG: a port queues HostRequestsMax requests until its plugin takes
 *              them on the next tick (KernelHostPortRegistry::submit), and the camp files more hull corners than
 *              that at once. On the host thread (host_thread) GodotHostResourceManager::serve_hand keeps what a full
 *              port refused in its order and offers it again at each delivery; only the kernel's answer says whether
 *              the port has room (deliver_requests submits until the port answers Capacity and holds the rest of
 *              that port from then on), and KernelHostPortRegistry writes the first refusal of a full spell whole and
 *              its count with the last refused request at the take that ends it. The case files three queues and five more corners on ingle.hull.v1
 *              before any frame, then ticks: the full-queue warning stands at least once and at most once per tick,
 *              no refusal line of the adapter stands, the thread still ticks, and every corner reaches the plugin
 *              exactly once and in its filing order, read from the line IngleHostHullSystem writes per corner it
 *              lays (ingle.hull.v1 publishes no record per corner). The number of corners, their
 *              spacing and the frames are numbers of the test, on purpose: more than one queue of the port, a line
 *              of distinct corners, enough ticks to take them - never a value of the adapter.
 *
 *              THE THREAD TICKS IN REAL TIME (register B1507). advance_handover files the seconds of a frame and
 *              adopts a tick that finished; the thread merges the frames filed meanwhile into one tick
 *              (serve_hand). Sixteen frames filed back to back adopted no tick, tick_serial stood at 0 and no
 *              corner line stood (the red run of 2026-12-01 20:56). The case therefore gives the thread a pause
 *              after every frame and reads the lines until every corner stands, bounded by kBoundFrames, and binds
 *              the full spells to the ticks the thread ran.
 *
 *              ONE GAME HOST PER RUN, in its own executable beside the others of the bundle.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-01
 * @modified    2026-12-02
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/kernel/kernel_types.hpp>

#include <chrono>
#include <cstdint>
#include <string>
#include <thread>
#include <vector>

namespace ase::adp::godot {

using test::AdapterEnvironment;
using test::advance_frames;
using test::any_line_carries;
using test::displayed;
using test::environment;
using test::take_log_lines;
using test::without_colour;

namespace {

constexpr uint32_t kCornerCount = 3u * ase::kernel::HostRequestsMax + 5u;  // more than the hull port queues at once
constexpr uint32_t kCornerMake = 1u;        // one make for every corner: the case pins the queue, not the form
constexpr double kCornerSpacingM = 0.05;    // the corners lie on a line of 5 cm steps
constexpr uint32_t kBoundFrames = 400u;     // frames filed at most while the thread takes every corner
constexpr uint32_t kFramePauseMs = 5u;      // real time after each frame, so the thread ticks beside them
constexpr const char* kHullPort = "ingle.hull.v1";
constexpr const char* kFullQueue = "request queue is full until it is taken from";
constexpr const char* kRefused = "request refused: port ingle.hull.v1";

// The host ticks on its own thread, as on the device.
void on_thread(VivariumStartConfig& config) {
    config.host_thread = true;
}

// The full-queue warnings of the kernel for the hull port: one per full spell, the first refusal whole.
uint32_t hull_queue_full(const std::vector<std::string>& lines) {
    const std::string marker = displayed(kFullQueue);
    uint32_t full = 0u;
    for (const std::string& line : lines) {
        const std::string plain = without_colour(line);
        if (plain.find(marker) != std::string::npos && plain.find(kHullPort) != std::string::npos) {
            ++full;
        }
    }
    return full;
}

// The corners IngleHostHullSystem laid, in the order of its lines "corner N of make M" (ingle_host_hull_sys.cpp),
// compared in the form the lines arrive in.
std::vector<uint32_t> corners_laid(const std::vector<std::string>& lines) {
    const std::string marker = "[IngleHostHullSystem] " + displayed("corner") + " ";
    std::vector<uint32_t> laid;
    for (const std::string& line : lines) {
        const std::string plain = without_colour(line);
        const std::string::size_type at = plain.find(marker);
        if (at == std::string::npos) {
            continue;
        }
        laid.push_back(static_cast<uint32_t>(std::stoul(plain.substr(at + marker.size()))));
    }
    return laid;
}

void file_corners_past_the_queue() {
    AdapterEnvironment& env = environment(on_thread);
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    REQUIRE(resources.threaded());
    REQUIRE(resources.camp_offered());

    // Entry: every corner is filed before the thread ticks once; the front answers Ok for each, as it queues them.
    for (uint32_t corner = 0u; corner < kCornerCount; ++corner) {
        const double x = kCornerSpacingM * static_cast<double>(corner);
        REQUIRE(resources.file_hull(corner, kCornerMake, x, 0.0, 0.0) == ase::kernel::HostStatusOk);
    }
    // Repeat and end: the thread wakes for the filings and for each frame; what the port cannot take waits for a tick.
    // The front adopts only a finished tick (advance_handover): a frame, a pause for the thread, the lines it wrote.
    const uint64_t before = resources.tick_serial();
    std::vector<std::string> lines;
    for (uint32_t frame = 0u; frame < kBoundFrames; ++frame) {
        advance_frames(resources, 1u);
        std::this_thread::sleep_for(std::chrono::milliseconds(kFramePauseMs));
        (void)take_log_lines(lines);
        if (corners_laid(lines).size() >= kCornerCount) {
            break;
        }
    }
    const uint64_t ticks = resources.tick_serial() - before;

    // RED-WHEN a full port warns once per refused corner (the camp run of 2026-12-01: 433 lines), or the adapter
    // drops a held corner with its refusal line: the corners past the first queue would write far more than one
    // line per tick. The port is full at least once, and each full spell ends in a take at a tick, so the spells
    // are at most the ticks of the case.
    const uint32_t full = hull_queue_full(lines);
    CHECK(full >= 1u);
    CHECK(full <= ticks + 1u);
    CHECK_FALSE(any_line_carries(lines, kRefused));
    CHECK(ticks > 0u);

    // RED-WHEN a held corner is dropped, delivered twice or overtaken by a later one of its port: every corner the
    // front filed reaches the plugin exactly once, in its filing order.
    const std::vector<uint32_t> laid = corners_laid(lines);
    REQUIRE(laid.size() == kCornerCount);
    for (uint32_t corner = 0u; corner < kCornerCount; ++corner) {
        CHECK(laid[corner] == corner);
    }
}

}  // namespace

TEST_CASE("B1340: the host thread files more hull corners than the port queues without meeting the full port") {
    file_corners_past_the_queue();
}

}  // namespace ase::adp::godot
