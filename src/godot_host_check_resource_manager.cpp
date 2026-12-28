/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_check_resource_manager.cpp
 * @brief       GodotHostResourceManager check - the helpers of the self test the action runners share
 * @description The helpers godot_host_check_resource_manager.hpp declares for the self test (register D3291): first
 *              ports_named, the check that a start record names every port and operation the chain reads, and
 *              patches_layable; then the request values (put_value, lay_input, ground_input, animal_input,
 *              brook_input), the real position on the real port (carried_real, file_real) and the helpers of a
 *              check (decimal, report_check, report_broken, holds, read_value, record_port, object_at, target_of,
 *              pour). They stood in godot_host_resource_manager.cpp; the split of that source by purpose (register
 *              P2115, D3350) lays them here, their bodies and comments unchanged.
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
 *   self_test()                  the check of the start record
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ start record   │ ───────> │ ports_named: every port, every op  │
 *   │ organ, drawn   │ ───────> │ one port per class                 │
 *   │ action table   │ ───────> │ read_value, holds, report_check    │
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

#include "godot_host_check_resource_manager.hpp"
#include "godot_host_read_resource_manager.hpp"   // snapshot_all: every record of a port

#include <ase/adp/godot/godot_host_record.hpp>           // record_value: the value under a key of a record
#include <ase/adp/godot/godot_host_start_ops.hpp>      // VivariumStartOps: the operation names behind config.ops
#include <ase/adp/godot/host/types.hpp>                  // GODOT_SELFTEST_*, GODOT_NUMBER_BYTES, GODOT_NO_OBJECT
#include <ase/adp/godot/port/organ/class/types.hpp>    // GODOT_ORGAN_COUNT, GODOT_DRAWN_COUNT
#include <ase/adp/godot/port/organ/word/types.hpp>       // GODOT_ORGAN_WORD_*: the word of each organ class
#include <ase/adp/godot/patch/types.hpp>               // GODOT_SOIL_COUNT: the grounds the view has a material for
#include <ase/adp/godot/port/ground/types.hpp>           // GODOT_KEY_HALF, STEP, END_X, END_Z, DEPTH, BASE, CATCHMENT
#include <ase/adp/godot/port/plant/types.hpp>            // GODOT_KEY_PLACE, SPECIES, SEED, SOIL, CAPACITY_MM, AMOUNT_MM
// The keys of the real position, carried as whole real days and the seconds of that day (B1233)
#include <ase/adp/godot/port/real/types.hpp>
#include <ase/adp/godot/port/record/types.hpp>           // GODOT_KEY_X, GODOT_KEY_Z
#include <ase/utils/strops.hpp>                          // str_copy, str_append_f32

#include <toml++/toml.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelEmbeddedHost;
using ase::kernel::KernelHostInput;
using ase::kernel::KernelHostRecord;

namespace {

/** The organ class a word names; GODOT_ORGAN_COUNT for a word that names none. */
uint32_t organ_class_of(const std::string& word) {
    /**
     * THE ORGAN CLASSES, a fixed mapping of this file: the word of each class, index = GODOT_ORGAN_*.
     * The same words name the ports in the start configuration and the records in the self-test table.
     */
    constexpr const char* kOrganWords[GODOT_ORGAN_COUNT] = {
        GODOT_ORGAN_WORD_SEGMENT, GODOT_ORGAN_WORD_LEAF,  GODOT_ORGAN_WORD_MALE,
        GODOT_ORGAN_WORD_FEMALE,  GODOT_ORGAN_WORD_FRUIT, GODOT_ORGAN_WORD_ROOT};
    for (uint32_t c = 0u; c < GODOT_ORGAN_COUNT; ++c) {
        if (word == kOrganWords[c]) {
            return c;
        }
    }
    return GODOT_ORGAN_COUNT;
}

/** The record of the patch on `place` in the last patch snapshot; nullptr when no record carries it. */
const KernelHostRecord* record_at(const std::vector<KernelHostRecord>& records, uint32_t written, int64_t place) {
    for (uint32_t i = 0u; i < written; ++i) {
        if (record_value(records[i], GODOT_KEY_PLACE) == static_cast<double>(place)) {
            return &records[i];
        }
    }
    return nullptr;
}

/**
 * The whole real days of a non-negative real position by the length of the real day ase-time carries it
 * in, cut in whole numbers (ase::math::floor works in float, which loses the day past 2^24). One float
 * carries a second exactly only up to 2^24 s (B1233), so a position travels as these days and the seconds
 * of that day, as a seek target travels as day and hour.
 */
double real_days_of(double real_s, double real_day_s) {
    return static_cast<double>(static_cast<int64_t>(real_s / real_day_s));
}

}  // namespace

/**
 * The ports and operations every host of the Vivarium needs: patch, forecast, stem, autumn, cap, clock, date, scene, ground, brook,
 * terrain, ground cell, the six organ ports, the five instance ports, the sky port, the stars port, the seed port, the
 * tile port, the sway port, the stream port, the level, the flatten, the lower, the raise and the elevation port and the two
 * template ports, irrigate, prune, level, flatten, lower, raise, shape and lay - every port boot()
 * asks the set for. An
 * empty one would surface later as a NotFound of the first call, or as the port step of a boot that a
 * configuration check could have refused before a host existed.
 */
bool ports_named(const VivariumStartConfig& config) {
    // The operation names stand behind the pointer ops (godot_host_start_ops.hpp): a record without them names no
    // operation, and the chain below reads them only once the pointer stands.
    bool named = config.ops != nullptr &&
                 !config.patch_port.empty() && !config.forecast_port.empty() && !config.soil_port.empty() &&
                 !config.cond_port.empty() &&
                 !config.stage_port.empty() &&
                 !config.stem_port.empty() &&
                 !config.autumn_port.empty() &&
                 !config.cap_port.empty() &&
                 !config.lod_port.empty() &&
                 !config.cnpy_port.empty() &&
                 !config.clock_port.empty() &&
                 !config.date_port.empty() &&
                 !config.scene_port.empty() &&
                 !config.ground_port.empty() && !config.brook_port.empty() && !config.terrain_port.empty() &&
                 !config.ground_cell_port.empty() && !config.sky_port.empty() && !config.stars_port.empty() &&
                 !config.seed_port.empty() &&
                 !config.tile_port.empty() && !config.lineage_port.empty() &&
                 !config.sway_port.empty() && !config.bend_port.empty() &&
                 !config.tint_port.empty() && !config.atlas_port.empty() &&
                 !config.knot_port.empty() && !config.foot_port.empty() && !config.scar_port.empty() &&
                 !config.stream_port.empty() &&
                 !config.level_port.empty() &&
                 !config.flatten_port.empty() &&
                 !config.elevation_port.empty() && !config.ops->op_shape.empty() &&
                 !config.template_corner_port.empty() && !config.template_triangle_port.empty() &&
                 !config.template_tangent_port.empty() &&
                 !config.ops->op_irrigate.empty() &&
                 !config.ops->op_prune.empty() && !config.ops->op_level.empty() &&
                 !config.ops->op_vertex.empty() &&
                 !config.ops->op_lay.empty() && !config.real_port.empty() && !config.ops->op_real.empty();
    for (uint32_t c = 0u; c < GODOT_ORGAN_COUNT; ++c) {
        named = named && !config.organ_ports[c].empty();
    }
    for (uint32_t c = 0u; c < GODOT_DRAWN_COUNT; ++c) {
        named = named && !config.instance_ports[c].empty();
    }
    return named;
}

/**
 * The patches of a start configuration the game host can lay: at least one, each with a species and
 * a known ground, every place once. ase-pl-flora places what it is asked for; that a place names one
 * patch is a property of the configuration and is checked where it is read, here.
 */
bool patches_layable(const std::vector<VivariumPatchSpec>& patches) {
    if (patches.empty()) {
        return false;
    }
    for (size_t i = 0u; i < patches.size(); ++i) {
        if (patches[i].species.empty() || patches[i].soil >= GODOT_SOIL_COUNT) {
            return false;
        }
        for (size_t j = i + 1u; j < patches.size(); ++j) {
            if (patches[i].place == patches[j].place) {
                return false;
            }
        }
    }
    return true;
}

/** Append one named value; false when the input is already full. */
bool put_value(KernelHostInput& input, const char* key, double value) {
    if (input.value_count >= ase::kernel::HostValuesMax) {
        return false;
    }
    ase::utils::str_copy(input.values[input.value_count].key, ase::kernel::HostKeyBytes, key);
    input.values[input.value_count].value = value;
    input.value_count += 1u;
    return true;
}

/** The lay request of one patch: place, species id, seed, ground, where it lies in the world, the field
 * capacity of its soil, its gravity and the Startstand of its plant; ase-pl-flora places nothing without
 * all ten. */
KernelHostInput lay_input(const VivariumPatchSpec& patch) {
    KernelHostInput input{};
    (void)put_value(input, GODOT_KEY_PLACE, static_cast<double>(patch.place));
    (void)put_value(input, GODOT_KEY_SPECIES,
                    static_cast<double>(KernelEmbeddedHost::name_id(patch.species.c_str())));
    (void)put_value(input, GODOT_KEY_SEED, static_cast<double>(patch.seed));
    (void)put_value(input, GODOT_KEY_SOIL, static_cast<double>(patch.soil));
    (void)put_value(input, GODOT_KEY_X, patch.x);
    (void)put_value(input, GODOT_KEY_Z, patch.z);
    (void)put_value(input, GODOT_KEY_HALF, patch.half_m);
    (void)put_value(input, GODOT_KEY_CAPACITY_MM, patch.capacity_mm);
    (void)put_value(input, GODOT_KEY_GRAVITY_REL, patch.gravity_rel);
    (void)put_value(input, GODOT_KEY_AGE_DAYS, patch.age_days);
    return input;
}

/** The lay request of the ground square: its centre, half edge and sample step. */
KernelHostInput ground_input(const VivariumGroundSpec& ground) {
    KernelHostInput input{};
    (void)put_value(input, GODOT_KEY_X, ground.x);
    (void)put_value(input, GODOT_KEY_Z, ground.z);
    (void)put_value(input, GODOT_KEY_HALF, ground.half_m);
    (void)put_value(input, GODOT_KEY_STEP, ground.step_m);
    return input;
}

/** The spawn request of one animal (usecase:100932 - spawn a wild creature): the taxon id of its species, the seed
 * of its rolls and its place, east and north; ase-pl-fauna checks the record and files the spawn row, and the
 * ground under the place is asked from ase-gis by ase-creature, never named here. */
KernelHostInput animal_input(const VivariumAnimalSpec& animal) {
    KernelHostInput input{};
    (void)put_value(input, GODOT_KEY_SPECIES, static_cast<double>(animal.species));
    (void)put_value(input, GODOT_KEY_SEED, static_cast<double>(animal.seed));
    (void)put_value(input, GODOT_KEY_X, animal.x);
    (void)put_value(input, GODOT_KEY_Z, animal.z);
    return input;
}

/** The lay request of one brook: the two ends of its bed, its half width and depth, its water. */
KernelHostInput brook_input(const VivariumBrookSpec& brook) {
    KernelHostInput input{};
    (void)put_value(input, GODOT_KEY_X, brook.x);
    (void)put_value(input, GODOT_KEY_Z, brook.z);
    (void)put_value(input, GODOT_KEY_END_X, brook.end_x);
    (void)put_value(input, GODOT_KEY_END_Z, brook.end_z);
    (void)put_value(input, GODOT_KEY_HALF, brook.half_m);
    (void)put_value(input, GODOT_KEY_DEPTH, brook.depth_m);
    (void)put_value(input, GODOT_KEY_BASE, brook.base_m3_s);
    (void)put_value(input, GODOT_KEY_CATCHMENT, brook.catchment_m2);
    return input;
}

// THE SELF-TEST (PLAN_ASE_VIVARIUM_PHASE_02_ANDROID 02.3)

/** One number of a report line: fixed decimals; nan and inf stay words (ase-utils). */
std::string decimal(double value) {
    char text[GODOT_NUMBER_BYTES] = {};
    ase::utils::str_append_f32(text, GODOT_NUMBER_BYTES, static_cast<float>(value),
                               GODOT_SELFTEST_DECIMALS);
    return std::string(text);
}

/** One comparison of the self-test: counted, and written as one report line. */
void report_check(const std::string& check, const std::string& subject, const std::string& actual,
                  const std::string& expected, bool ok, VivariumSelfTestResult& result,
                  std::vector<std::string>& report) {
    result.checks += 1u;
    if (!ok) {
        result.errors += 1u;
    }
    report.push_back("selftest check=" + (check.empty() ? std::string("?") : check) + " " + subject +
                     " actual=" + actual + " expected=" + expected + " result=" + (ok ? "ok" : "FAILED"));
}

/** A scenario or a table that could not run to its end: one error, the step and its cause. */
void report_broken(const std::string& label, const char* step, const std::string& cause,
                   VivariumSelfTestResult& result, std::vector<std::string>& report) {
    result.errors += 1u;
    report.push_back("selftest scenario=\"" + label + "\" step=" + step + " cause=" + cause +
                     " result=FAILED");
}

/** op of the table applied; `known` false for an op the form does not have. */
bool holds(double actual, const std::string& op, double value, double tolerance, bool& known) {
    known = true;
    if (op == GODOT_SELFTEST_OP_EQ) {
        return std::fabs(actual - value) <= tolerance;
    }
    if (op == GODOT_SELFTEST_OP_NE) {
        return std::fabs(actual - value) > tolerance;
    }
    if (op == GODOT_SELFTEST_OP_LT) {
        return actual < value;
    }
    if (op == GODOT_SELFTEST_OP_LE) {
        return actual <= value;
    }
    if (op == GODOT_SELFTEST_OP_GT) {
        return actual > value;
    }
    if (op == GODOT_SELFTEST_OP_GE) {
        return actual >= value;
    }
    known = false;
    return false;
}

/**
 * The value an action names: a patch's (place) or the clock's (record = "clock"). NaN when the
 * snapshot fails or carries no such record or key - every comparison with NaN fails, so a value
 * that is not there is never a value that passes.
 */
double read_value(KernelEmbeddedHost& host, const VivariumStartConfig& config, const toml::table& spec,
                  VivariumSelfTestState& state) {
    const std::string key = spec[GODOT_SELFTEST_KEY_KEY].value_or(std::string());
    uint32_t written = 0u;
    if (spec[GODOT_SELFTEST_KEY_RECORD].value_or(std::string()) == GODOT_SELFTEST_RECORD_CLOCK) {
        if (snapshot_all(host, config.clock_port, state.records, written) != ase::kernel::HostStatusOk) {
            return std::nan("");
        }
        // The key stands on the clock record or on the real record beside it (B1233), each key on one of them.
        for (uint32_t i = 0u; i < written; ++i) {
            const double value = record_value(state.records[i], key.c_str());
            if (std::isfinite(value)) {
                return value;
            }
        }
        return std::nan("");
    }
    // the soil water stands on the soil port (usecase:101340), one record per patch that carries its place
    const std::string& port = spec[GODOT_SELFTEST_KEY_RECORD].value_or(std::string()) == GODOT_SELFTEST_RECORD_SOIL
                                  ? config.soil_port
                                  : config.patch_port;
    if (snapshot_all(host, port, state.records, written) != ase::kernel::HostStatusOk) {
        return std::nan("");
    }
    const KernelHostRecord* record =
        record_at(state.records, written, spec[GODOT_SELFTEST_KEY_PLACE].value_or(int64_t{-1}));
    return record == nullptr ? std::nan("") : record_value(*record, key.c_str());
}

/** The port a records count reads: the clock, the soil, an organ port by its word, else the patch port. */
const std::string& record_port(const VivariumStartConfig& config, const std::string& record) {
    const uint32_t organ_class = organ_class_of(record);
    return record == GODOT_SELFTEST_RECORD_CLOCK ? config.clock_port
           : record == GODOT_SELFTEST_RECORD_SOIL ? config.soil_port
           : organ_class < GODOT_ORGAN_COUNT      ? config.organ_ports[organ_class]
                                                  : config.patch_port;
}

/** The object id of the patch on `place`; GODOT_NO_OBJECT when the snapshot carries none. */
uint32_t object_at(KernelEmbeddedHost& host, const VivariumStartConfig& config, int64_t place,
                   VivariumSelfTestState& state) {
    uint32_t written = 0u;
    if (snapshot_all(host, config.patch_port, state.records, written) != ase::kernel::HostStatusOk) {
        return GODOT_NO_OBJECT;
    }
    const KernelHostRecord* record = record_at(state.records, written, place);
    return record == nullptr ? GODOT_NO_OBJECT : record->object_id;
}

/** value of an action plus the remembered value its `plus` refers to; NaN for an unknown one. */
double target_of(const toml::table& spec, const VivariumSelfTestState& state) {
    double value = spec[GODOT_SELFTEST_KEY_VALUE].value_or(std::nan(""));
    const std::string plus = spec[GODOT_SELFTEST_KEY_PLUS].value_or(std::string());
    if (!plus.empty()) {
        const auto found = state.remembered.find(plus);
        value = found == state.remembered.end() ? std::nan("") : value + found->second;
    }
    return value;
}

HostStatus pour(KernelEmbeddedHost& host, const VivariumStartConfig& config, uint32_t object_id, double amount_mm) {
    KernelHostInput input{};
    input.object_id = object_id;
    if (!put_value(input, GODOT_KEY_AMOUNT_MM, amount_mm)) {
        return ase::kernel::HostStatusCapacity;
    }
    return host.submit(config.patch_port.c_str(), config.ops->op_irrigate.c_str(), &input);
}

/** A real position as the star carries it: its whole real days and the float seconds of that day, composed. */
double carried_real(double real_s, double real_day_s) {
    const double days = real_days_of(real_s, real_day_s);
    return days * real_day_s + static_cast<double>(static_cast<float>(real_s - days * real_day_s));
}

/**
 * File the absolute real position on the real port as whole real days and the seconds of that day; the
 * plugin hands both to ase-time in its next Reception run. Refused without a positive length of the day
 * or for a negative position.
 */
HostStatus file_real(KernelEmbeddedHost& host, const VivariumStartConfig& config, double real_s, double real_day_s) {
    if (!(real_day_s > 0.0) || !std::isfinite(real_day_s) || !std::isfinite(real_s) || real_s < 0.0) {
        return ase::kernel::HostStatusInvalidArgument;
    }
    const double days = real_days_of(real_s, real_day_s);
    KernelHostInput input{};
    if (!put_value(input, GODOT_KEY_REAL_DAY, days) ||
        !put_value(input, GODOT_KEY_REAL_S, real_s - days * real_day_s)) {
        return ase::kernel::HostStatusInvalidArgument;
    }
    return host.submit(config.real_port.c_str(), config.ops->op_real.c_str(), &input);
}

}  // namespace ase::adp::godot
