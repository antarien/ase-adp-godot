/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_action_resource_manager.cpp
 * @brief       GodotHostResourceManager action - one action of a started self-test scenario
 * @description run_action, the runner of one action of the started self test: frames, remember, irrigate, wait,
 *              away, expect, records, lay, view, ground and figure, and the hand-on of noise and camp actions to
 *              godot_host_trial_resource_manager.cpp. It stood in the anonymous namespace of
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291) lays it here,
 *              its body and comments unchanged.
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
 *   self_test()                  the action of a scenario
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ one action     │ ───────> │ run_action: frames .. figure       │
 *   │ of the table   │          │ noise, camp: the trial part        │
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

#include "godot_host_check_resource_manager.hpp"   // the helpers of a check and the trial actions
#include "godot_host_figure_resource_manager.hpp"  // kFigureKeyCharacter: the spawn request of the figure
#include "godot_host_read_resource_manager.hpp"    // snapshot_all

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_host_start_ops.hpp>  // VivariumStartOps: op_lay, op_view, op_shape, op_spawn
#include <ase/adp/godot/host/types.hpp>            // GODOT_SELFTEST_*, GODOT_STEP_*
#include <ase/adp/godot/patch/types.hpp>           // GODOT_NO_OBJECT, GODOT_SOIL_COUNT
#include <ase/adp/godot/port/ground/types.hpp>     // GODOT_KEY_HEIGHT_SCALE, GODOT_KEY_BASE_HEIGHT
#include <ase/adp/godot/shape/types.hpp>           // GODOT_KEY_SAND_MAX, GODOT_KEY_GRASS_MAX, GODOT_KEY_DIRT_MAX
#include <ase/adp/godot/port/record/types.hpp>     // GODOT_KEY_X, GODOT_KEY_AIM_X and the record keys
#include <ase/kernel/kernel_embedded_host.hpp>

#include <toml++/toml.hpp>

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelEmbeddedHost;
using ase::kernel::KernelHostInput;

/**
 * Runs one action of a started scenario. Answers false (reported) when the action cannot run -
 * then the scenario ends there; a comparison that FAILS is counted and the scenario goes on, so
 * one wrong value never hides the next.
 */
bool run_action(KernelEmbeddedHost& host, const toml::table& action, const VivariumStartConfig& config,
                const std::string& label, VivariumSelfTestState& state, VivariumSelfTestResult& result,
                std::vector<std::string>& report) {
    const std::string check = action[GODOT_SELFTEST_KEY_CHECK].value_or(std::string());
    if (!check.empty()) {
        state.checked.push_back(check);
    }

    if (const toml::node* frames = action.get(GODOT_SELFTEST_KEY_FRAMES)) {
        const int64_t count = frames->value_or(int64_t{-1});
        if (count <= 0) {
            report_broken(label, GODOT_SELFTEST_KEY_FRAMES, "needs a positive count", result, report);
            return false;
        }
        for (int64_t i = 0; i < count; ++i) {
            if (!frame(host, config, state)) {
                report_broken(label, GODOT_STEP_ADVANCE, "a frame was refused", result, report);
                return false;
            }
        }
        return true;
    }

    if (const toml::table* keep = action[GODOT_SELFTEST_KEY_REMEMBER].as_table()) {
        const std::string as = (*keep)[GODOT_SELFTEST_KEY_AS].value_or(std::string());
        // remember = { as, records = "<record>" } keeps the NUMBER of records on that port, so a later
        // records check compares with what stood before instead of with a count fixed in the table:
        // the plants a chunk sows join the patch port while the run goes on (FloraHubChnkPlntSyncSystem)
        const std::string counted = (*keep)[GODOT_SELFTEST_KEY_RECORDS].value_or(std::string());
        uint32_t counted_n = 0u;
        const bool count_ok =
            !counted.empty() &&
            snapshot_all(host, record_port(config, counted), state.records, counted_n) == ase::kernel::HostStatusOk;
        const double value = counted.empty() ? read_value(host, config, *keep, state)
                                             : (count_ok ? static_cast<double>(counted_n) : std::nan(""));
        if (as.empty() || !std::isfinite(value)) {
            report_broken(label, GODOT_SELFTEST_KEY_REMEMBER, "needs `as` and a value the snapshot carries", result,
                          report);
            return false;
        }
        state.remembered[as] = value;
        return true;
    }

    if (const toml::table* water = action[GODOT_SELFTEST_KEY_IRRIGATE].as_table()) {
        const toml::node* amount = water->get(GODOT_SELFTEST_KEY_AMOUNT);
        const std::string expected = (*water)[GODOT_SELFTEST_KEY_STATUS].value_or(std::string());
        uint32_t object_id = GODOT_NO_OBJECT;
        std::string target;
        if (const toml::node* place = water->get(GODOT_SELFTEST_KEY_PLACE)) {
            const int64_t at = place->value_or(int64_t{-1});
            object_id = object_at(host, config, at, state);
            target = "place=" + std::to_string(at);
        } else {
            const int64_t named = (*water)[GODOT_SELFTEST_KEY_OBJECT].value_or(int64_t{-1});
            object_id = named < 0 || named > static_cast<int64_t>(UINT32_MAX) ? GODOT_NO_OBJECT
                                                                              : static_cast<uint32_t>(named);
            target = "object=" + std::to_string(named);
        }
        if (amount == nullptr || !amount->is_number() || expected.empty() ||
            (object_id == GODOT_NO_OBJECT && water->get(GODOT_SELFTEST_KEY_OBJECT) == nullptr)) {
            report_broken(label, GODOT_SELFTEST_KEY_IRRIGATE, "needs a patch or object, amount_mm and status", result,
                          report);
            return false;
        }
        const double amount_mm = amount->value_or(std::nan(""));
        const std::string actual = GodotHostResourceManager::status_name(pour(host, config, object_id, amount_mm));
        report_check(check, target + " action=irrigate amount_mm=" + decimal(amount_mm), actual, expected,
                     actual == expected, result, report);
        return true;
    }

    if (const toml::table* wait = action[GODOT_SELFTEST_KEY_WAIT].as_table()) {
        const int64_t bound = (*wait)[GODOT_SELFTEST_KEY_MAX_FRAMES].value_or(int64_t{0});
        const std::string op = (*wait)[GODOT_SELFTEST_KEY_OP].value_or(std::string());
        const std::string key = (*wait)[GODOT_SELFTEST_KEY_KEY].value_or(std::string());
        const double value = target_of(*wait, state);
        bool known = true;
        bool reached = holds(read_value(host, config, *wait, state), op, value, state.tolerance, known);
        if (bound <= 0 || !known || !std::isfinite(value)) {
            report_broken(label, GODOT_SELFTEST_KEY_WAIT, "needs max_frames, a known op and a value", result, report);
            return false;
        }
        int64_t frames = 0;
        for (; frames < bound && !reached; ++frames) {
            if (!frame(host, config, state)) {
                report_broken(label, GODOT_STEP_ADVANCE, "a frame was refused", result, report);
                return false;
            }
            reached = holds(read_value(host, config, *wait, state), op, value, state.tolerance, known);
        }
        report_check(check, "wait key=" + key + " frames=" + std::to_string(frames),
                     reached ? "reached" : "not reached", op + " " + decimal(value) + " within " +
                     std::to_string(bound) + " frames", reached, result, report);
        return true;
    }

    if (const toml::table* away = action[GODOT_SELFTEST_KEY_AWAY].as_table()) {
        const double seconds = (*away)[GODOT_SELFTEST_KEY_SECONDS].value_or(std::nan(""));
        const int64_t bound = (*away)[GODOT_SELFTEST_KEY_MAX_FRAMES].value_or(int64_t{0});
        if (!(seconds > 0.0) || !std::isfinite(seconds) || bound <= 0) {
            report_broken(label, GODOT_SELFTEST_KEY_AWAY, "needs seconds and max_frames", result, report);
            return false;
        }
        // One long frame, as the game host meets a return from the background: one tick, then the
        // real position moved on by the whole span is filed at once.
        uint32_t steps = 0u;
        if (host.advance(seconds, &steps) != ase::kernel::HostStatusOk) {
            report_broken(label, GODOT_STEP_ADVANCE, "the return was refused", result, report);
            return false;
        }
        state.real_s += seconds;
        const double filed = state.real_s;
        const double real_day_s = real_day_length(host, config, state);
        if (file_real(host, config, filed, real_day_s) != ase::kernel::HostStatusOk) {
            report_broken(label, GODOT_SELFTEST_KEY_AWAY, "the real position was refused", result, report);
            return false;
        }
        // ase-time lays the clock forward to it in one write in its next Dissemination run and reports
        // the position it laid; the bound is a few frames to see that run, never a target. The filed
        // position and the laid one meet as whole real days and the float seconds of that day, and float
        // rounding of the seconds is monotone.
        const double filed_f = carried_real(filed, real_day_s);
        bool laid = false;
        int64_t frames = 0;
        for (; frames < bound && !laid; ++frames) {
            if (!frame(host, config, state)) {
                report_broken(label, GODOT_STEP_ADVANCE, "a frame was refused", result, report);
                return false;
            }
            laid = laid_real(host, config, state) >= filed_f;
        }
        report_check(check, "away seconds=" + decimal(seconds) + " frames=" + std::to_string(frames),
                     laid ? "laid" : "not laid",
                     "real_laid_s >= " + decimal(filed_f) + " within " + std::to_string(bound) + " frames", laid,
                     result, report);
        return true;
    }

    if (const toml::table* expect = action[GODOT_SELFTEST_KEY_EXPECT].as_table()) {
        const std::string op = (*expect)[GODOT_SELFTEST_KEY_OP].value_or(std::string());
        const std::string key = (*expect)[GODOT_SELFTEST_KEY_KEY].value_or(std::string());
        const double actual = read_value(host, config, *expect, state);
        const double value = target_of(*expect, state);
        bool known = true;
        const bool ok = holds(actual, op, value, state.tolerance, known);
        if (!known) {
            report_broken(label, GODOT_SELFTEST_KEY_EXPECT, "unknown op " + op, result, report);
            return false;
        }
        const std::string subject =
            (*expect)[GODOT_SELFTEST_KEY_RECORD].value_or(std::string()) == GODOT_SELFTEST_RECORD_CLOCK
                ? std::string("clock")
                : ((*expect)[GODOT_SELFTEST_KEY_RECORD].value_or(std::string()) == GODOT_SELFTEST_RECORD_SOIL
                       ? std::string("soil ")
                       : std::string()) +
                      "place=" + std::to_string((*expect)[GODOT_SELFTEST_KEY_PLACE].value_or(int64_t{-1}));
        report_check(check, subject + " key=" + key, decimal(actual), op + " " + decimal(value), ok, result, report);
        return true;
    }

    if (const toml::table* count = action[GODOT_SELFTEST_KEY_RECORDS].as_table()) {
        // A count of the clock, the patch or an organ port, compared with op (eq when none is named).
        // With max_frames the comparison is awaited frame by frame - the organs of a sprout reach
        // their port a few frames after the stage that lets it sprout.
        const std::string record = (*count)[GODOT_SELFTEST_KEY_RECORD].value_or(std::string());
        const int64_t counted = (*count)[GODOT_SELFTEST_KEY_COUNT].value_or(int64_t{-1});
        const std::string op = (*count)[GODOT_SELFTEST_KEY_OP].value_or(std::string(GODOT_SELFTEST_OP_EQ));
        const int64_t bound = (*count)[GODOT_SELFTEST_KEY_MAX_FRAMES].value_or(int64_t{0});
        // `plus` adds a count kept by remember = { as, records } to count
        const std::string plus = (*count)[GODOT_SELFTEST_KEY_PLUS].value_or(std::string());
        const auto kept = plus.empty() ? state.remembered.end() : state.remembered.find(plus);
        const bool plus_ok = plus.empty() || kept != state.remembered.end();
        const int64_t expected =
            counted + (plus.empty() || !plus_ok ? int64_t{0} : static_cast<int64_t>(kept->second));
        const std::string& port = record_port(config, record);
        bool known = true;
        (void)holds(0.0, op, 0.0, 0.0, known);
        if (counted < 0 || !plus_ok || !known || bound < 0) {
            report_broken(label, GODOT_SELFTEST_KEY_RECORDS,
                          "records needs a count, a remembered plus, a known op and no negative bound", result, report);
            return false;
        }
        uint32_t written = 0u;
        HostStatus status = snapshot_all(host, port, state.records, written);
        bool reached = status == ase::kernel::HostStatusOk &&
                       holds(static_cast<double>(written), op, static_cast<double>(expected), 0.0, known);
        int64_t frames = 0;
        for (; frames < bound && !reached && status == ase::kernel::HostStatusOk; ++frames) {
            if (!frame(host, config, state)) {
                report_broken(label, GODOT_STEP_ADVANCE, "a frame was refused", result, report);
                return false;
            }
            status = snapshot_all(host, port, state.records, written);
            reached = status == ase::kernel::HostStatusOk &&
                      holds(static_cast<double>(written), op, static_cast<double>(expected), 0.0, known);
        }
        if (status != ase::kernel::HostStatusOk) {
            report_broken(label, GODOT_STEP_SNAPSHOT, GodotHostResourceManager::status_name(status), result, report);
            return false;
        }
        report_check(check, "records=" + record + (bound > 0 ? " frames=" + std::to_string(frames) : std::string()),
                     std::to_string(written), op + " " + std::to_string(expected), reached, result, report);
        return true;
    }

    if (const toml::table* lay = action[GODOT_SELFTEST_KEY_LAY].as_table()) {
        // One patch through the scene port, as the game host lays the patches of its configuration.
        VivariumPatchSpec patch;
        const int64_t place = (*lay)[GODOT_SELFTEST_KEY_PLACE].value_or(int64_t{-1});
        const int64_t seed = (*lay)[GODOT_SELFTEST_KEY_SEED].value_or(int64_t{-1});
        patch.species = (*lay)[GODOT_SELFTEST_KEY_SPECIES].value_or(std::string());
        patch.soil = GodotHostResourceManager::soil_code((*lay)[GODOT_SELFTEST_KEY_SOIL].value_or(std::string()));
        patch.x = (*lay)[GODOT_SELFTEST_KEY_X].value_or(std::nan(""));
        patch.z = (*lay)[GODOT_SELFTEST_KEY_Z].value_or(std::nan(""));
        patch.half_m = (*lay)[GODOT_SELFTEST_KEY_HALF].value_or(std::nan(""));
        patch.capacity_mm = (*lay)[GODOT_SELFTEST_KEY_CAPACITY].value_or(std::nan(""));
        patch.gravity_rel = (*lay)[GODOT_SELFTEST_KEY_GRAVITY].value_or(std::nan(""));
        patch.age_days = (*lay)[GODOT_KEY_AGE_DAYS].value_or(std::nan(""));
        const std::string expected = (*lay)[GODOT_SELFTEST_KEY_STATUS].value_or(std::string());
        // The adapter only sees that every number is there and finite; the bounds of capacity and gravity
        // are ase-pl-flora's (FLORA_WATER_MIN_MM..MAX_MM, GRV_CONST_AREA_REL_MIN..MAX), and a case that
        // expects a refusal sends a value outside them on purpose.
        if (place < 0 || place > static_cast<int64_t>(UINT32_MAX) || seed < 0 ||
            seed > static_cast<int64_t>(UINT32_MAX) || patch.species.empty() || patch.soil >= GODOT_SOIL_COUNT ||
            !std::isfinite(patch.x) || !std::isfinite(patch.z) || !(patch.half_m > 0.0) ||
            !std::isfinite(patch.capacity_mm) || !std::isfinite(patch.gravity_rel) ||
            !std::isfinite(patch.age_days) || expected.empty()) {
            report_broken(label, GODOT_SELFTEST_KEY_LAY,
                          "needs place, species, seed, a known soil, x, z, a positive half_m, capacity_mm, "
                          "gravity_rel, age_days and status",
                          result, report);
            return false;
        }
        patch.place = static_cast<uint32_t>(place);
        patch.seed = static_cast<uint32_t>(seed);
        const KernelHostInput input = lay_input(patch);
        const std::string actual = GodotHostResourceManager::status_name(
            host.submit(config.scene_port.c_str(), config.ops->op_lay.c_str(), &input));
        report_check(check, "place=" + std::to_string(place) + " action=lay species=" + patch.species, actual,
                     expected, actual == expected, result, report);
        return true;
    }

    if (const toml::table* view = action[GODOT_SELFTEST_KEY_VIEW].as_table()) {
        // The eye through the view port, as the scene places it at its aim site: the level of detail bands
        // the bodies around it, and an organ of a body without a band reaches no organ port (03.11 point 7).
        const double at_x = (*view)[GODOT_SELFTEST_KEY_X].value_or(std::nan(""));
        const double at_y = (*view)[GODOT_SELFTEST_KEY_Y].value_or(std::nan(""));
        const double at_z = (*view)[GODOT_SELFTEST_KEY_Z].value_or(std::nan(""));
        const double aim_x = (*view)[GODOT_SELFTEST_KEY_AIM_X].value_or(std::nan(""));
        const double aim_y = (*view)[GODOT_SELFTEST_KEY_AIM_Y].value_or(std::nan(""));
        const double aim_z = (*view)[GODOT_SELFTEST_KEY_AIM_Z].value_or(std::nan(""));
        const std::string expected = (*view)[GODOT_SELFTEST_KEY_STATUS].value_or(std::string());
        if (!std::isfinite(at_x) || !std::isfinite(at_y) || !std::isfinite(at_z) || !std::isfinite(aim_x) ||
            !std::isfinite(aim_y) || !std::isfinite(aim_z) || expected.empty()) {
            report_broken(label, GODOT_SELFTEST_KEY_VIEW, "needs a finite x, y, z, aim_x, aim_y, aim_z and status",
                          result, report);
            return false;
        }
        KernelHostInput input{};
        (void)put_value(input, GODOT_KEY_X, at_x);
        (void)put_value(input, GODOT_KEY_Y, at_y);
        (void)put_value(input, GODOT_KEY_Z, at_z);
        (void)put_value(input, GODOT_KEY_AIM_X, aim_x);
        (void)put_value(input, GODOT_KEY_AIM_Y, aim_y);
        (void)put_value(input, GODOT_KEY_AIM_Z, aim_z);
        const std::string actual = GodotHostResourceManager::status_name(
            host.submit(config.view_port.c_str(), config.ops->op_view.c_str(), &input));
        report_check(check,
                     "action=view x=" + decimal(at_x) + " y=" + decimal(at_y) + " z=" + decimal(at_z) +
                         " aim_x=" + decimal(aim_x) + " aim_y=" + decimal(aim_y) + " aim_z=" + decimal(aim_z),
                     actual, expected, actual == expected, result, report);
        return true;
    }

    if (const toml::table* ground = action[GODOT_SELFTEST_KEY_GROUND].as_table()) {
        // THE GROUND OF THE START CONFIGURATION, as boot() sends it (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.3 point 2:
        // the start order of C42 stays the first): the shape request of the relief on the elevation port, then
        // the ground square on the ground port, whose sample order ase-terrain loads its chunks for. Without it
        // the test host generates no chunk, ase-gis loads no raster and no patch gets its ground.
        const std::string expected = (*ground)[GODOT_SELFTEST_KEY_STATUS].value_or(std::string());
        if (expected.empty() || config.elevation_port.empty() || config.ground_port.empty() ||
            config.ops->op_shape.empty() || !(config.ground.half_m > 0.0) || !(config.ground.step_m > 0.0)) {
            report_broken(label, GODOT_SELFTEST_KEY_GROUND,
                          "needs status, the elevation and ground ports, op_shape and a ground square in the start "
                          "configuration",
                          result, report);
            return false;
        }
        KernelHostInput relief{};
        (void)put_value(relief, GODOT_KEY_HEIGHT_SCALE, config.ground.height_scale_m);
        (void)put_value(relief, GODOT_KEY_BASE_HEIGHT, config.ground.base_height_m);
        (void)put_value(relief, GODOT_KEY_SAND_MAX, config.ground.sand_max_m);
        (void)put_value(relief, GODOT_KEY_GRASS_MAX, config.ground.grass_max_m);
        (void)put_value(relief, GODOT_KEY_DIRT_MAX, config.ground.dirt_max_m);
        const std::string shaped = GodotHostResourceManager::status_name(
            host.submit(config.elevation_port.c_str(), config.ops->op_shape.c_str(), &relief));
        report_check(check, "action=ground shape height_scale_m=" + decimal(config.ground.height_scale_m), shaped,
                     expected, shaped == expected, result, report);
        const KernelHostInput square = ground_input(config.ground);
        const std::string laid = GodotHostResourceManager::status_name(
            host.submit(config.ground_port.c_str(), config.ops->op_lay.c_str(), &square));
        report_check(check,
                     "action=ground square x=" + decimal(config.ground.x) + " z=" + decimal(config.ground.z) +
                         " half_m=" + decimal(config.ground.half_m),
                     laid, expected, laid == expected, result, report);
        return true;
    }

    if (const toml::table* figure = action[GODOT_SELFTEST_KEY_FIGURE].as_table()) {
        // THE FIGURE OF THE SEAT, as boot() spawns it: ase-terrain streams the ground around every observer with a
        // place (TerrainStrmObsSyncSystem, T.4), and the figure is the one this view leads. Seat, place and character
        // come from the start configuration, the plugin's second horizontal axis is north (spawn_figure).
        const std::string expected = (*figure)[GODOT_SELFTEST_KEY_STATUS].value_or(std::string());
        if (expected.empty() || config.figure_spawn_port.empty() || config.ops->op_spawn.empty() ||
            !std::isfinite(config.figure_x) || !std::isfinite(config.figure_z)) {
            report_broken(label, GODOT_SELFTEST_KEY_FIGURE,
                          "needs status, the figure spawn port, op_spawn and a finite figure place in the start "
                          "configuration",
                          result, report);
            return false;
        }
        KernelHostInput input{};
        input.object_id = config.figure_seat;
        (void)put_value(input, GODOT_KEY_X, config.figure_x);
        (void)put_value(input, GODOT_KEY_Y, config.figure_z);
        (void)put_value(input, kFigureKeyCharacter,
                        static_cast<double>(KernelEmbeddedHost::name_id(config.figure_character.c_str())));
        const std::string actual = GodotHostResourceManager::status_name(
            host.submit(config.figure_spawn_port.c_str(), config.ops->op_spawn.c_str(), &input));
        report_check(check,
                     "action=figure seat=" + std::to_string(config.figure_seat) + " x=" + decimal(config.figure_x) +
                         " z=" + decimal(config.figure_z),
                     actual, expected, actual == expected, result, report);
        return true;
    }

    bool handled = false;
    const bool noised = run_noise_action(action, label, result, report, handled);
    if (handled) {
        return noised;
    }
    const bool ran = run_camp_action(host, action, config, label, state, result, report, handled);
    if (handled) {
        return ran;
    }
    report_broken(label, GODOT_SELFTEST_KEY_DO,
                  "an action names none of frames, remember, irrigate, wait, away, expect, records, lay, view, "
                  "ground, figure, camp, hull, part, digest, noise",
                  result, report);
    return false;
}

}  // namespace ase::adp::godot
