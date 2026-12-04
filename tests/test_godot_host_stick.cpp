/**
 * ASE ADAPTER TESTS - GODOT HOST THREAD DELIVERS THE NEWEST STICK STATE ONCE PER TICK
 *
 * @file        test_godot_host_stick.cpp
 * @design      DSGN_016
 * @brief       Pins that the host thread hands the stick port one steer per figure and tick, the newest
 * @description B1860, PLAN_ASE_VIVARIUM_PHASE_13_LOG: the view files one steer per frame while the stick is off its
 *              rest (godot_vivarium_figure.cpp, follow_figure), and the host thread delivered every steer filed
 *              since its last pass before one tick. With frames faster than ticks 33 steers met the queue of
 *              HostRequestsMax on avatar.stick.v1 and KernelHostPortRegistry refused one at every tick (471 full
 *              spells in the window run of 2026-12-03 12:22). The stick is a state: AvatarHostStikSystem writes
 *              the NET_INP_* of the figure from every steer it takes, so of the steers of one tick only the newest
 *              acts. GodotHostResourceManager::serve_hand keeps the newest steer of each figure and delivers it in
 *              the pass that ticks (keep_newest_steer).
 *
 *              The case files three queues and five more steers for an entity no figure carries before any frame,
 *              then ticks: AvatarHostStikSystem refuses the steer it takes with one INVALID_ENTITY line per steer,
 *              so the lines it writes are the steers the port delivered. Entry: the burst reaches the plugin as
 *              exactly one steer. Repetition: a second burst between two frames reaches it as exactly one more.
 *              End: further frames without a steer add none, and no full-queue warning and no refusal line of
 *              the adapter stand for the stick port. RED-WHEN the thread delivers the steers as filed: the plugin
 *              writes one line per steer and the kernel warns the full queue.
 *
 *              THE THREAD TICKS IN REAL TIME (register B1507): the case gives the thread a pause after every frame
 *              and reads the lines until the steer stands, bounded by kBoundFrames.
 *
 *              ONE GAME HOST PER RUN, in its own executable beside the others of the bundle.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @register    B1860
 * @created     2026-12-03
 * @modified    2026-12-03
 * @version     00.00.00.00001 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/kernel/kernel_types_port.hpp>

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

constexpr uint32_t kSteerCount = 3u * ase::kernel::HostRequestsMax + 5u;  // more steers than the stick port queues
constexpr uint32_t kNoFigure = 2147483632u;  // an entity id no figure of the bundle carries: every steer is refused
constexpr double kSteerForward = 0.5;        // half the walk ahead, inside the range the plugin takes
constexpr uint32_t kBoundFrames = 400u;      // frames filed at most while the thread delivers the steer
constexpr uint32_t kSettleFrames = 20u;      // frames filed after the steer stood, with no steer between them
constexpr uint32_t kFramePauseMs = 5u;       // real time after each frame, so the thread ticks beside them
constexpr const char* kStickPort = "avatar.stick.v1";
constexpr const char* kFullQueue = "request queue is full until it is taken from";
constexpr const char* kRefused = "request refused: port avatar.stick.v1";

// The host ticks on its own thread, as on the device.
void on_thread(VivariumStartConfig& config) {
    config.host_thread = true;
}

// The steers the plugin took: AvatarHostStikSystem refuses each with one line naming the entity.
uint32_t steers_taken(const std::vector<std::string>& lines) {
    const std::string system = "[AvatarHostStikSystem]";
    const std::string figure = std::to_string(kNoFigure);
    uint32_t taken = 0u;
    for (const std::string& line : lines) {
        const std::string plain = without_colour(line);
        taken += plain.find(system) != std::string::npos && plain.find(figure) != std::string::npos ? 1u : 0u;
    }
    return taken;
}

// The full-queue warnings of the kernel for the stick port.
uint32_t stick_queue_full(const std::vector<std::string>& lines) {
    const std::string marker = displayed(kFullQueue);
    uint32_t full = 0u;
    for (const std::string& line : lines) {
        const std::string plain = without_colour(line);
        full += plain.find(marker) != std::string::npos && plain.find(kStickPort) != std::string::npos ? 1u : 0u;
    }
    return full;
}

// A burst of steers between two frames, as the view files them while the thread ticks slower than the frames.
void steer_burst(GodotHostResourceManager& resources) {
    for (uint32_t steer = 0u; steer < kSteerCount; ++steer) {
        REQUIRE(resources.steer_figure(kNoFigure, kSteerForward, 0.0, 0.0, 0.0) == ase::kernel::HostStatusOk);
    }
}

// Frames with a pause each until the plugin took `wanted` steers, bounded by kBoundFrames.
void frames_until(GodotHostResourceManager& resources, std::vector<std::string>& lines, uint32_t wanted) {
    for (uint32_t frame = 0u; frame < kBoundFrames && steers_taken(lines) < wanted; ++frame) {
        advance_frames(resources, 1u);
        std::this_thread::sleep_for(std::chrono::milliseconds(kFramePauseMs));
        (void)take_log_lines(lines);
    }
}

// Frames with a pause each and no steer between them.
void settle(GodotHostResourceManager& resources, std::vector<std::string>& lines) {
    for (uint32_t frame = 0u; frame < kSettleFrames; ++frame) {
        advance_frames(resources, 1u);
        std::this_thread::sleep_for(std::chrono::milliseconds(kFramePauseMs));
        (void)take_log_lines(lines);
    }
}

void steer_past_the_queue() {
    AdapterEnvironment& env = environment(on_thread);
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    REQUIRE(resources.threaded());
    REQUIRE(resources.figure_offered());

    std::vector<std::string> lines;
    const uint64_t before = resources.tick_serial();

    // Entry: a burst before any frame reaches the plugin as one steer, the newest.
    steer_burst(resources);
    frames_until(resources, lines, 1u);
    settle(resources, lines);
    CHECK(steers_taken(lines) == 1u);

    // Repetition: a second burst between two frames reaches it as one more.
    steer_burst(resources);
    frames_until(resources, lines, 2u);
    settle(resources, lines);
    CHECK(steers_taken(lines) == 2u);

    // End: the thread ticked, the stick port never met its full queue, and the adapter refused no steer.
    CHECK(resources.tick_serial() > before);
    CHECK(stick_queue_full(lines) == 0u);
    CHECK_FALSE(any_line_carries(lines, kRefused));
}

}  // namespace

TEST_CASE("B1860: the host thread hands the stick port one steer per figure and tick, the newest") {
    steer_past_the_queue();
}

}  // namespace ase::adp::godot
