#pragma once

/**
 * ASE ADAPTER TESTS - GODOT HOST SUPPORT
 *
 * @file        test_godot_host_support.hpp
 * @design      DSGN_021
 * @brief       The game host and the log matching the host test executables use
 * @description The manager is tested against the SAME bundle Godot loads (clients/avt-client-android,
 *              AvtRuntime.cmake) in three executables: test_godot_host_refusal.cpp starts no game host - the
 *              refusals and the self-test on its own test host - while test_godot_host.cpp (boot, pour,
 *              organs, return, teardown) and test_godot_host_scene.cpp (templates, sky, ground, stem
 *              base) each start the one game host of their run. All boot with the client's start configuration
 *              of test_godot_host_config.hpp and match the host's lines in the form ase-log displays them; these
 *              functions are that one shared part: the game host of a run, its teardown, the frames, the patches
 *              found by place and the lines read where they land. Each executable takes its doctest entry point
 *              from its own target (tests/CMakeLists.txt), never from this header.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Component System (ECS)
 * @created     2026-10-18
 * @modified    2026-12-07
 * @version     00.00.28.00036 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include "test_godot_host_config.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>
#include <ase/fileio/text_writer.hpp>
#include <ase/log/log_display.hpp>
#include <ase/utils/fs.hpp>

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

// A host line without its colour sequences. ase-log colours words of a certain shape inside the
// message body (log_display.cpp, colorize_log_line), so a phrase can stand split by them. A CSI
// sequence runs from ESC '[' to the first byte in '@'..'~', as ansi_len reads it there.
inline std::string without_colour(const std::string& line) {
    std::string plain;
    plain.reserve(line.size());
    for (std::string::size_type i = 0; i < line.size(); ++i) {
        if (line[i] == '\x1b' && i + 1 < line.size() && line[i + 1] == '[') {
            std::string::size_type end = i + 2;
            while (end < line.size() && !(line[end] >= '@' && line[end] <= '~')) {
                ++end;
            }
            i = end;  // the loop steps over the final byte
            continue;
        }
        plain.push_back(line[i]);
    }
    return plain;
}

// `text` as ase-log displays it INSIDE a line: shorten_display_line puts every known word in its
// short form and drops fillers - but keeps a filler at the very start of a line. So the text is
// walked behind a bracket group, which the walk passes unchanged, and cut off again. The function
// is the runtime's own, exported by libase_kernel_embedded.so; these tests link it from there only.
inline std::string displayed(const std::string& text) {
    const std::string shown = ase::log::shorten_display_line("[] " + text);
    return shown.substr(shown.compare(0, 3, "[] ") == 0 ? 3u : 2u);
}

// Whether one of the host's lines carries `text`, compared in the form the lines arrive in.
inline bool any_line_carries(const std::vector<std::string>& lines, const std::string& text) {
    const std::string marker = displayed(text);
    for (const std::string& line : lines) {
        if (without_colour(line).find(marker) != std::string::npos) {
            return true;
        }
    }
    return false;
}

// THE HOST'S LINES, READ WHERE THEY LAND: the log file of the target (ASE_ADP_GODOT_TEST_LOG). The sink of
// the adapter writes each line at once to the console (logcat on Android) and keeps no queue a case could
// take from; the file sink of the same process logger carries every line in the same message form (%~ in
// both formatters, log_capture.cpp) and is flushed per line (install_logger, flush_on trace). `out` takes
// the complete lines written since the last call of this process, without their break; the cursor starts
// over when the file is gone or shorter than it (a case removed it before its host opened it, or the
// rotating sink turned it). Returns the number of lines taken.
inline uint32_t take_log_lines(std::vector<std::string>& out) {
    static std::string::size_type cursor = 0u;
    const std::string path = ASE_ADP_GODOT_TEST_LOG;
    if (!ase::fileio::file_exists(path)) {
        cursor = 0u;
        return 0u;
    }
    const std::string text = ase::fileio::read_text(path);
    cursor = text.size() < cursor ? 0u : cursor;
    uint32_t taken = 0u;
    std::string::size_type start = cursor;
    for (std::string::size_type nl = text.find('\n', start); nl != std::string::npos;
         nl = text.find('\n', start)) {
        out.push_back(text.substr(start, nl - start));
        ++taken;
        start = nl + 1u;
    }
    cursor = start;
    return taken;
}

// THE GAME HOST OF A RUN: one manager, booted on the first call of environment() with the log file of
// the executable (ASE_ADP_GODOT_TEST_LOG, one per target), torn down by the last case about it or with
// the process. Its boot lines are taken from the log file right after the boot (take_log_lines), so a case
// about the boot lines does not depend on what the cases before it took. What the boot returned is kept and reported by
// every case - a failed boot is never retried, because a second boot would be a second test environment.
struct AdapterEnvironment {
    bool attempted = false;
    std::string bundle;
    GodotHostResourceManager resources;
    ase::kernel::HostStatus booted = ase::kernel::HostStatusInvalidState;
    std::vector<std::string> boot_lines;
};

// The one environment of the run, never booted here: the boot belongs to environment(), the teardown
// below reaches it without starting a host only to stop it.
inline AdapterEnvironment& environment_storage() {
    static AdapterEnvironment env;
    return env;
}

// The one boot of the run.
// The ports a target names beyond the shared configuration (the figure ports of ase-pl-avatar); only the
// first call of environment() boots, so a target passes its extension on every call or on none.
using ConfigExtension = void (*)(VivariumStartConfig&);

inline AdapterEnvironment& environment(ConfigExtension extend = nullptr) {
    AdapterEnvironment& env = environment_storage();
    if (env.attempted) {
        return env;
    }
    env.attempted = true;
    env.bundle = ASE_ADP_GODOT_TEST_BUNDLE;
    const std::string path = ASE_ADP_GODOT_TEST_LOG;
    (void)ase::utils::fs::remove(path);
    VivariumStartConfig config = vivarium_config(env.bundle);
    if (extend != nullptr) {
        extend(config);
    }
    config.log_file = path;
    env.booted = env.resources.boot(config);
    (void)take_log_lines(env.boot_lines);
    return env;
}

// THE HOST LEAVES WHEN THE RUN ENDS, NOT WHEN THE PROCESS DOES. The environment is a function-local
// static built before the host exists; boot() builds the log resources of ase-log (its filter cache among
// them), further function-local statics, after it. Statics end in reverse order of construction, so at
// exit those end FIRST, and the manager's destructor - whose clear_all() stops the host, and the App logs
// its shutdown sequence - would reach a cache that is gone (measured 2026-10-21: SIGSEGV in should_log_loc
// from print_shutdown_sequence under ~AdapterEnvironment, after every case passed). doctest tells its
// listeners when the last case is done, inside main and before any static ends; there the host is
// stopped, and the destructor later finds nothing left to stop.
struct AdapterEnvironmentTeardown : doctest::IReporter {
    explicit AdapterEnvironmentTeardown(const doctest::ContextOptions& /*options*/) {}
    void report_query(const doctest::QueryData& /*query*/) override {}
    void test_run_start() override {}
    void test_run_end(const doctest::TestRunStats& /*stats*/) override {
        AdapterEnvironment& env = environment_storage();
        if (env.attempted) {
            env.resources.clear_all();
        }
    }
    void test_case_start(const doctest::TestCaseData& /*test*/) override {}
    void test_case_reenter(const doctest::TestCaseData& /*test*/) override {}
    void test_case_end(const doctest::CurrentTestCaseStats& /*stats*/) override {}
    void test_case_exception(const doctest::TestCaseException& /*exception*/) override {}
    void subcase_start(const doctest::SubcaseSignature& /*signature*/) override {}
    void subcase_end() override {}
    void log_assert(const doctest::AssertData& /*data*/) override {}
    void log_message(const doctest::MessageData& /*data*/) override {}
    void test_case_skipped(const doctest::TestCaseData& /*test*/) override {}
};

DOCTEST_REGISTER_LISTENER("adapter_environment_teardown", 1, AdapterEnvironmentTeardown);

/** The game time of one test frame, seconds: a test that counts its frames from a time reads it here. */
constexpr double kTestFrameSeconds = 0.25;

// n frames of a quarter second each - one tick each and one filed real position each.
inline void advance_frames(GodotHostResourceManager& resources, uint32_t frames) {
    for (uint32_t frame = 0u; frame < frames; ++frame) {
        REQUIRE(resources.advance(kTestFrameSeconds) == ase::kernel::HostStatusOk);
    }
}

inline const VivariumPatchView& patch_at(const GodotHostResourceManager& resources, uint32_t place) {
    const VivariumPatchView* patch = resources.get_patch_at(place);
    REQUIRE(patch != nullptr);
    return *patch;
}

/** Frames a case runs at most until the record of a bed reaches the patch port, as the levelling of a place is
 *  bounded in the tree case (kLevelBoundFrames there). */
constexpr uint32_t kPatchBoundFrames = 32u;

// THE RECORD OF A BED COMES WITH THE SPACE OF ITS PORT (T0596): ase-pl-flora grows the record cap of each page from
// the space the hub hands it (FloraHostSpcCalcSystem, "record cap per page 0 → 1" at 19:59:22.254 of the red run),
// so the patch of place 0 is not on the port after the first eight frames, and five host cases met a null patch
// there (tree, prune, cap, lod, short). A case that can still advance the host runs frames, bounded, until the
// record stands; the const form above judges a port that must carry it already.
inline const VivariumPatchView& patch_at(GodotHostResourceManager& resources, uint32_t place) {
    for (uint32_t frame = 0u; frame < kPatchBoundFrames && resources.get_patch_at(place) == nullptr; ++frame) {
        advance_frames(resources, 1u);
    }
    const VivariumPatchView* patch = resources.get_patch_at(place);
    REQUIRE(patch != nullptr);
    return *patch;
}

// THE STAGE OF A PATCH IS PRINTED WITH ITS FOUR FLAGS (D2620): the red tree run of 2026-12-06 14:50 printed
// seed=false after its first pour and no segment came within the time bound, and the line could not say whether the
// record carried no stage code (GODOT_CODE_UNKNOWN) or one of the other three. The stage position and the four flags
// name that, together with the condition the patch record carried.
inline std::string patch_stage(const VivariumPatchView& patch) {
    return "object=" + std::to_string(patch.object_id) + " stage=" + std::to_string(static_cast<uint32_t>(patch.stage)) +
           " seed=" + std::to_string(patch.seed ? 1 : 0) + " sprout=" + std::to_string(patch.sprout ? 1 : 0) +
           " grow=" + std::to_string(patch.grow ? 1 : 0) + " mature=" + std::to_string(patch.mature ? 1 : 0) +
           " condition=" + std::to_string(patch.condition) + " cond_known=" + std::to_string(patch.cond_known ? 1 : 0);
}

// THE FOUR BEDS OF THE BUNDLE ARE FOUND BY THEIR PLACE (usecase:100364): ase-pl-flora also sows the chunks around
// them (FloraChnkSeedCalcSystem, usecase:100388), each drawn plant a patch of its own on a place above the places of
// the beds, so the host carries more patches than the four beds and the count of all patches says nothing about
// them. Counts the places 0 to 3 that resolve to a patch of exactly that place; a drawn plant on the place of a
// bed takes the bed out of the place index (GodotHostResourceManager::read_snapshot) and the bed out of this count.
inline uint32_t laid_patch_count(const GodotHostResourceManager& resources) {
    uint32_t laid = 0u;
    for (uint32_t place = 0u; place < 4u; ++place) {
        const VivariumPatchView* bed = resources.get_patch_at(place);
        if (bed != nullptr && bed->place == place) {
            ++laid;
        }
    }
    return laid;
}

// THE FOUR BEDS COME WITH THE SPACE OF THEIR PORT (B0932): FloraHostSpcCalcSystem grows the record cap of a page by
// ask from 0 (STEP 3b, B1945), so a count after a fixed number of frames reads a port still too small for the four
// bed records. Advances one frame at a time up to `bound_frames`; true once places 0 to 3 resolve to their beds.
inline bool await_laid_patches(GodotHostResourceManager& resources, uint32_t bound_frames) {
    for (uint32_t frame = 0u; frame < bound_frames && laid_patch_count(resources) < 4u; ++frame) {
        advance_frames(resources, 1u);
    }
    return laid_patch_count(resources) == 4u;
}

// THE CAPACITY OF THE SOIL CLASS COMES SOME FRAMES AFTER THE PATCH (usecase:100364): the soil record of a patch
// stands on its port one Dissemination run per link after the patch record (HYD_SOIL_WATER_REL →
// GisHydSoilSynSystem → GIS_SOIL_WATER → FloraInpSoilComponent → flora.soil.v1), and until HydroSoilCapCalcSystem
// replaced it, the port carries NaN and then the lay capacity kPatchCapacityMm. A case that reads the capacity as
// a bound - how much to pour until a seed sprouts - reads it only after this wait: a NaN bound ends every loop
// before its first pass. Bounded by `bound_frames`; true once every one of the four patches carries its class.
inline bool await_soil_class(GodotHostResourceManager& resources, uint32_t bound_frames) {
    for (uint32_t frame = 0u; frame <= bound_frames; ++frame) {
        bool all = laid_patch_count(resources) == 4u;
        for (uint32_t place = 0u; all && place < 4u; ++place) {
            const VivariumPatchView* waiting = resources.get_patch_at(place);
            all = waiting != nullptr && !std::isnan(waiting->capacity_mm) &&
                  waiting->capacity_mm != kPatchCapacityMm;
        }
        if (all) {
            return true;
        }
        if (frame < bound_frames) {
            advance_frames(resources, 1u);
        }
    }
    return false;
}

}  // namespace ase::adp::godot::test
