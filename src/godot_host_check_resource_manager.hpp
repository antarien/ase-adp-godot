#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_check_resource_manager.hpp
 * @brief       GodotHostResourceManager check - the helpers of the self test the action runners share
 * @description The helpers of the started self test (register D3291): the value of a request, the report of a check
 *              and of a broken action, the patch at a place, the decimal of a number, the real position filed on the
 *              real port, and the camp and noise actions run_action hands an action to. They stood in the anonymous
 *              namespace of godot_host_resource_manager.cpp; the split of that source by purpose declares them here,
 *              so the action runners of godot_host_trial_resource_manager.cpp and the scenario runner reach them
 *              across the parts. Private to the adapter's sources, never installed.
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
 *   run_action()                 the action runners and the report
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ camp, noise    │ ───────> │ run_camp_action, run_noise_action  │
 *   │ every check    │ ───────> │ report_check, report_broken        │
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

#include <ase/adp/godot/godot_host_self_test.hpp>    // VivariumSelfTestState, VivariumSelfTestResult
#include <ase/adp/godot/godot_host_start_animal.hpp> // VivariumAnimalSpec: one animal of the start file
#include <ase/adp/godot/godot_host_start_brook.hpp>  // VivariumBrookSpec: one brook of the start file
#include <ase/adp/godot/godot_host_start_ground.hpp> // VivariumGroundSpec: the ground square of the start file
#include <ase/adp/godot/godot_host_start_patch.hpp>  // VivariumPatchSpec: one patch of the start file
#include <ase/adp/godot/godot_host_start_record.hpp> // VivariumStartConfig: the ports of the start file
#include <ase/kernel/kernel_embedded_host.hpp>       // KernelEmbeddedHost, HostStatus
#include <ase/kernel/kernel_host_port.hpp>           // KernelHostInput: one request of a port

#include <toml++/toml.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

// THE HELPERS OF A CHECK: defined in godot_host_check_resource_manager.cpp, called by every action runner

/** Append one named value; false when the input is already full. */
bool put_value(ase::kernel::KernelHostInput& input, const char* key, double value);
/** One comparison of the self-test: counted, and written as one report line. */
void report_check(const std::string& check, const std::string& subject, const std::string& actual,
                  const std::string& expected, bool ok, VivariumSelfTestResult& result,
                  std::vector<std::string>& report);
/** A scenario or a table that could not run to its end: one error, the step and its cause. */
void report_broken(const std::string& label, const char* step, const std::string& cause,
                   VivariumSelfTestResult& result, std::vector<std::string>& report);
/** The object id of the patch on `place`; GODOT_NO_OBJECT when the snapshot carries none. */
uint32_t object_at(ase::kernel::KernelEmbeddedHost& host, const VivariumStartConfig& config, int64_t place,
                   VivariumSelfTestState& state);
/** One number of a report line: fixed decimals; nan and inf stay words (ase-utils). */
std::string decimal(double value);
/** op of the table applied; `known` false for an op the form does not have. */
bool holds(double actual, const std::string& op, double value, double tolerance, bool& known);
/** The value an action names: a key of a record of the snapshot; NaN when the snapshot fails or carries no such
 *  record or key - every comparison with NaN fails, so a value that is not there is never a value that passes. */
double read_value(ase::kernel::KernelEmbeddedHost& host, const VivariumStartConfig& config, const toml::table& spec,
                  VivariumSelfTestState& state);
/** The port a records count reads: the clock, the soil, an organ port by its word, else the patch port. */
const std::string& record_port(const VivariumStartConfig& config, const std::string& record);
/** value of an action plus the remembered value its `plus` refers to; NaN for an unknown one. */
double target_of(const toml::table& spec, const VivariumSelfTestState& state);
/** `amount_mm` of water onto the object `object_id`: op_irrigate on the patch port. */
ase::kernel::HostStatus pour(ase::kernel::KernelEmbeddedHost& host, const VivariumStartConfig& config,
                             uint32_t object_id, double amount_mm);
/** The lay request of one patch: place, species id, seed, ground, where it lies in the world, the field
 *  capacity of its soil, its gravity and the Startstand of its plant; ase-pl-flora places nothing without all ten. */
ase::kernel::KernelHostInput lay_input(const VivariumPatchSpec& patch);
/** The lay request of the ground square: its centre, half edge and sample step. */
ase::kernel::KernelHostInput ground_input(const VivariumGroundSpec& ground);
/** The lay request of one brook: the two ends of its bed, its half width and depth, its water. Called by lay_brooks. */
ase::kernel::KernelHostInput brook_input(const VivariumBrookSpec& brook);
/** The spawn request of one animal: the taxon id of its species, the seed of its rolls and its place, east and north.
 *  Called by lay_animals. */
ase::kernel::KernelHostInput animal_input(const VivariumAnimalSpec& animal);
/** A real position as the star carries it: its whole real days and the float seconds of that day, composed. */
double carried_real(double real_s, double real_day_s);
/** File the absolute real position on the real port as whole real days and the seconds of that day; refused without
 *  a positive length of the day or for a negative position. */
ase::kernel::HostStatus file_real(ase::kernel::KernelEmbeddedHost& host, const VivariumStartConfig& config,
                                  double real_s, double real_day_s);

// THE ACTIONS OF THE TABLE: defined in godot_host_trial_resource_manager.cpp, called by run_action

/** One camp action of the table: camp, hull, part or digest; `handled` false when the action names none of them. */
bool run_camp_action(ase::kernel::KernelEmbeddedHost& host, const toml::table& action,
                     const VivariumStartConfig& config, const std::string& label, VivariumSelfTestState& state,
                     VivariumSelfTestResult& result, std::vector<std::string>& report, bool& handled);
/** The noise action of the table: perlin3 and noise3_corner bit for bit; `handled` false without a noise table. */
bool run_noise_action(const toml::table& action, const std::string& label, VivariumSelfTestResult& result,
                      std::vector<std::string>& report, bool& handled);
/** One frame of real time, one ordinary tick, after which the real position moved on by the frame is filed. */
bool frame(ase::kernel::KernelEmbeddedHost& host, const VivariumStartConfig& config, VivariumSelfTestState& state);
/** Every port and operation the start configuration must name before a host exists: true when none is empty.
 *  Defined in godot_host_resource_manager.cpp, called by boot_host and by self_test. */
bool ports_named(const VivariumStartConfig& config);
/** The patches of a start configuration the game host can lay: at least one, each with a species and a known
 *  ground, every place once. Defined in godot_host_check_resource_manager.cpp, called by boot_host. */
bool patches_layable(const std::vector<VivariumPatchSpec>& patches);
/** Runs one action of a started scenario; false (reported) when the action cannot run. Defined in
 *  godot_host_action_resource_manager.cpp, called by self_test for every action of a scenario. */
bool run_action(ase::kernel::KernelEmbeddedHost& host, const toml::table& action, const VivariumStartConfig& config,
                const std::string& label, VivariumSelfTestState& state, VivariumSelfTestResult& result,
                std::vector<std::string>& report);
/** The real position the clock record says ase-time laid its clock to; NaN while the record carries none. */
double laid_real(ase::kernel::KernelEmbeddedHost& host, const VivariumStartConfig& config,
                 VivariumSelfTestState& state);
/** The length of the real day the clock record carries; NaN while the record carries none. */
double real_day_length(ase::kernel::KernelEmbeddedHost& host, const VivariumStartConfig& config,
                       VivariumSelfTestState& state);

}  // namespace ase::adp::godot
