/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_selftest_resource_manager.cpp
 * @brief       GodotHostResourceManager selftest - the self test of the host before the game host boots
 * @description GodotHostResourceManager::self_test and the label of a scenario: one test host for the whole table,
 *              every scenario in the table's order on it, every action through run_action, and the runs the table
 *              claims checked against the checks its actions made. They stood in godot_host_resource_manager.cpp;
 *              the split of that source by purpose (register D3291) lays them here, their bodies and comments
 *              unchanged.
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
 *   self_test()                  one test host for the whole table
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ table, config  │ ───────> │ create, load, start the test host  │
 *   │ every scenario │ ───────> │ run_action per action, then stop   │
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

#include "godot_host_check_resource_manager.hpp"    // report_broken, ports_named, run_action
#include "godot_host_console_resource_manager.hpp"  // start_console, queue_host_line

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/host/types.hpp>  // GODOT_SELFTEST_*, GODOT_STEP_*
#include <ase/kernel/kernel_embedded_host.hpp>

#include <toml++/toml.hpp>

#include <cmath>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelEmbeddedHost;

namespace {

/** A scenario's label in the report: the runs its actions check, each once. */
std::string scenario_label(const toml::table& scenario) {
    std::vector<std::string> checks;
    const toml::array* actions = scenario[GODOT_SELFTEST_KEY_DO].as_array();
    if (actions != nullptr) {
        for (const toml::node& action : *actions) {
            const toml::table* entry = action.as_table();
            const std::string check =
                entry == nullptr ? std::string() : (*entry)[GODOT_SELFTEST_KEY_CHECK].value_or(std::string());
            bool known = check.empty();
            for (const std::string& seen : checks) {
                known = known || seen == check;
            }
            if (!known) {
                checks.push_back(check);
            }
        }
    }
    std::string label;
    for (const std::string& check : checks) {
        label += label.empty() ? check : " " + check;
    }
    return label.empty() ? std::string("?") : label;
}

}  // anonymous namespace

// SELF-TEST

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
VivariumSelfTestResult GodotHostResourceManager::self_test(const VivariumStartConfig& config,
                                                           const std::string& table,
                                                           std::vector<std::string>& report) {
    VivariumSelfTestResult result;
    // The game host boots after the self-test, never beside it: two Apps at once would be a
    // second simulation in the process (PLAN 02.3).
    if (has_host()) {
        report_broken("-", GODOT_STEP_CREATE, "a game host exists, the self-test runs before it", result, report);
        return result;
    }
    config_ = config;
    // The table lays its own patches (action lay): the self-test needs the ports and operations of a
    // game host, never its configured patches.
    if (config_.read_stage == nullptr || config_.files_dir.empty() || !ports_named(config_)) {
        report_broken("-", GODOT_STEP_CONFIG, "no stage reader, files directory, port or operation", result, report);
        return result;
    }
    if (read_bundle() != ase::kernel::HostStatusOk || read_manifests() != ase::kernel::HostStatusOk) {
        report_broken("-", GODOT_STEP_BUNDLE, "bundle index or a manifest not readable", result, report);
        bundle_ = VivariumBundleInfo{};
        manifests_.clear();
        return result;
    }

    toml::table root;
    try {
        root = toml::parse(table);
    } catch (const toml::parse_error& error) {
        report_broken("-", GODOT_SELFTEST_KEY_CASE,
                      "table not readable at line " + std::to_string(error.source().begin.line) + ": " +
                          std::string(error.description()),
                      result, report);
        bundle_ = VivariumBundleInfo{};
        manifests_.clear();
        return result;
    }
    const double tolerance = root[GODOT_SELFTEST_KEY_TOLERANCE].value_or(std::nan(""));
    const double frame_s = root[GODOT_SELFTEST_KEY_FRAME].value_or(std::nan(""));
    const toml::array* runs = root[GODOT_SELFTEST_KEY_RUNS].as_array();
    const toml::array* cases = root[GODOT_SELFTEST_KEY_CASE].as_array();
    if (!(tolerance >= 0.0) || !(frame_s > 0.0) || runs == nullptr || cases == nullptr || cases->empty()) {
        report_broken("-", GODOT_SELFTEST_KEY_CASE, "table needs tolerance, frame_seconds, runs and cases", result,
                      report);
        bundle_ = VivariumBundleInfo{};
        manifests_.clear();
        return result;
    }

    // ONE TEST HOST FOR THE WHOLE TABLE: created, loaded and started once, every scenario in the
    // table's order on it, stopped and destroyed after the last one - before the game host exists.
    // No log file - the game host's file must not rotate - and this manager's sink. A host that
    // cannot start is one error of its own; the runs it would have checked are reported below.
    std::vector<std::string> checked;
    std::unique_ptr<KernelEmbeddedHost> host;
#if !defined(__ANDROID__)
    start_console(console_, sink_usec_);  // the test host's lines leave its thread through the writer (P0866)
#endif
    HostStatus status = KernelEmbeddedHost::create(host, &queue_host_line, this, nullptr);
    bool ready = status == ase::kernel::HostStatusOk;
    if (!ready) {
        report_broken("-", GODOT_STEP_CREATE, status_name(status), result, report);
    }
    if (ready) {
        failure_step_ = GODOT_STEP_NONE;
        status = load_set(*host);
        ready = status == ase::kernel::HostStatusOk;
        if (!ready) {
            // A failed load has torn the host down already; its lines name the cause.
            report_broken("-", failure_step_, status_name(status), result, report);
            failure_step_ = GODOT_STEP_NONE;
        }
    }
    if (ready) {
        status = host->start();
        ready = status == ase::kernel::HostStatusOk;
        if (!ready) {
            report_broken("-", GODOT_STEP_START, status_name(status), result, report);
            (void)host->stop();
        }
    }

    if (ready) {
        // The one host has one real clock: the real position runs on from scenario to scenario, as
        // it runs on from frame to frame of the game host, and never steps back.
        double real_s = 0.0;
        for (const toml::node& entry : *cases) {
            const toml::table* scenario = entry.as_table();
            if (scenario == nullptr) {
                report_broken("?", GODOT_SELFTEST_KEY_CASE, "a case is no table", result, report);
                continue;
            }
            const std::string label = scenario_label(*scenario);
            const toml::array* actions = (*scenario)[GODOT_SELFTEST_KEY_DO].as_array();
            if (actions == nullptr) {
                report_broken(label, GODOT_SELFTEST_KEY_DO, "no actions", result, report);
                continue;
            }
            VivariumSelfTestState state;
            state.tolerance = tolerance;
            state.frame_s = frame_s;
            state.real_s = real_s;
            bool complete = true;
            for (const toml::node& node : *actions) {
                const toml::table* action = node.as_table();
                if (action == nullptr) {
                    report_broken(label, GODOT_SELFTEST_KEY_DO, "an action is no table", result, report);
                    complete = false;
                    break;
                }
                if (!run_action(*host, *action, config_, label, state, result, report)) {
                    complete = false;
                    break;
                }
            }
            real_s = state.real_s;
            checked.insert(checked.end(), state.checked.begin(), state.checked.end());
            if (complete) {
                result.cases += 1u;
            }
        }
        status = host->stop();
        if (status != ase::kernel::HostStatusOk) {
            report_broken("-", GODOT_STEP_STOP, status_name(status), result, report);
        }
    }
    host.reset();

    // Every run the table claims must be checked by one of its actions - a run nobody checked is
    // an error, never a run that passed.
    for (const toml::node& node : *runs) {
        const std::string run = node.value_or(std::string());
        bool found = false;
        for (const std::string& check : checked) {
            found = found || check == run;
        }
        if (!found) {
            result.errors += 1u;
            report.push_back("selftest run=" + run + " result=FAILED cause=no action checks it");
        }
    }
    std::string set;
    for (const VivariumBundleUnit& unit : bundle_.units) {
        set += (set.empty() ? "" : ",") + unit.unit + "@" + unit.version;
    }
    report.push_back("selftest end cases=" + std::to_string(result.cases) + " checks=" +
                     std::to_string(result.checks) + " errors=" + std::to_string(result.errors) + " set=" + set);
    // The manager leaves as it came: no host, no bundle - boot() reads its own.
    bundle_ = VivariumBundleInfo{};
    manifests_.clear();
    return result;
}

}  // namespace ase::adp::godot
