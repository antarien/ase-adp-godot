/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_trial_resource_manager.cpp
 * @brief       GodotHostResourceManager trial - the frame, the real clock and the camp and noise actions of the self test
 * @description The actions of the started self test that run_action hands on: one frame of real time with the real
 *              position filed after it, the real position and day length the clock record carries, the camp action
 *              (camp, hull, part, digest of the camp walk) and the noise action (perlin3 and noise3_corner bit for
 *              bit). They stood in the anonymous namespace of godot_host_resource_manager.cpp; the split of that
 *              source by purpose (register D3291) lays them here, their bodies and comments unchanged.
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
 *   run_action()                 the actions of this part
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ camp, hull,    │ ───────> │ run_camp_action: the camp ports    │
 *   │ part, digest   │          │ fold_snapshot: the camp walk       │
 *   │ noise          │ ───────> │ run_noise_action: perlin3 bits     │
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

#include "godot_host_camp_resource_manager.hpp"   // kCampKey*: the keys of the camp ports
#include "godot_host_check_resource_manager.hpp"  // put_value, report_check, report_broken, object_at, file_real
#include "godot_host_read_resource_manager.hpp"   // snapshot_all, record_of

#include <ase/adp/godot/godot_host_record.hpp>  // record_value
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_host_start_ops.hpp>  // VivariumStartOps: op_lay of the camp ports
#include <ase/adp/godot/host/types.hpp>        // GODOT_SELFTEST_*, GODOT_WALK_DIGEST_*, GODOT_STEP_*
#include <ase/adp/godot/noise/types.hpp>        // GODOT_NOISE_ROW_FIELDS, GODOT_NOISE_FIELD_*
#include <ase/adp/godot/patch/types.hpp>        // GODOT_NO_OBJECT
#include <ase/adp/godot/port/real/types.hpp>    // GODOT_CLOCK_REAL_ID, GODOT_KEY_REAL_*
#include <ase/kernel/kernel_embedded_host.hpp>
#include <ase/math/math.hpp>
#include <ase/math/perlin.hpp>  // perlin3 and noise3_corner of the noise action (T.1)

#include <toml++/toml.hpp>

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelEmbeddedHost;
using ase::kernel::KernelHostInput;
using ase::kernel::KernelHostRecord;

namespace {

/**
 * The length of the real day and the real position laid as the clock record carries them, the position
 * composed from its whole real days and the seconds of that day; false while the record carries none.
 */
bool clock_real(KernelEmbeddedHost& host, const VivariumStartConfig& config, VivariumSelfTestState& state,
                double& real_day_s, double& laid_s) {
    uint32_t written = 0u;
    if (snapshot_all(host, config.clock_port, state.records, written) != ase::kernel::HostStatusOk) {
        return false;
    }
    const KernelHostRecord* real_at = record_of(state.records, written, GODOT_CLOCK_REAL_ID);
    if (real_at == nullptr) {
        return false;
    }
    real_day_s = record_value(*real_at, GODOT_KEY_REAL_DAY_S);
    laid_s = record_value(*real_at, GODOT_KEY_REAL_LAID_DAY) * real_day_s + record_value(*real_at, GODOT_KEY_REAL_LAID);
    return real_day_s > 0.0 && std::isfinite(real_day_s) && std::isfinite(laid_s);
}

/** The host port of the start file's port name `name` the digest of the camp walk folds; empty for another name. */
std::string camp_walk_port(const VivariumStartConfig& config, const std::string& name) {
    return name == GODOT_SELFTEST_PORT_FIRE        ? config.survival_fire_port
           : name == GODOT_SELFTEST_PORT_CAMP_BODY ? config.camp_body_port
                                                   : std::string();
}

/** The FNV-1a digest `digest` with `bytes` bytes at `data` folded in, byte by byte. */
uint64_t fold_bytes(uint64_t digest, const void* data, size_t bytes) {
    const unsigned char* at = static_cast<const unsigned char*>(data);
    for (size_t i = 0u; i < bytes; ++i) {
        digest ^= static_cast<uint64_t>(at[i]);
        digest *= GODOT_WALK_DIGEST_PRIME;
    }
    return digest;
}

/** The state of one record the walk folds: every key up to its end with the bits of its value, in the record's
 *  order, without the keys `ids` names. The object id and those keys carry an entity id of the host registry,
 *  which follows the order the run made entities and means nothing on another host. */
std::vector<std::pair<std::string, uint64_t>> walk_state(const KernelHostRecord& record,
                                                         const std::vector<std::string>& ids) {
    std::vector<std::pair<std::string, uint64_t>> state;
    for (uint32_t i = 0u; i < record.value_count; ++i) {
        size_t length = 0u;
        while (length < ase::kernel::HostKeyBytes && record.values[i].key[length] != '\0') {
            ++length;
        }
        std::string key(record.values[i].key, length);
        if (std::find(ids.begin(), ids.end(), key) == ids.end()) {
            state.emplace_back(std::move(key), std::bit_cast<uint64_t>(record.values[i].value));
        }
    }
    return state;
}

/** The digest with the first `written` records folded in, each as its walk_state, the records in the order of
 *  those states - the fold of the Linux reader (avt_headless_camp.cpp, fold_records), so the two lines "camp walk
 *  digest" carry the same bits when the two hosts reported the same state, whatever ids their registries gave. */
uint64_t fold_snapshot(uint64_t digest, const std::vector<KernelHostRecord>& snapshot, uint32_t written,
                       const std::vector<std::string>& ids) {
    std::vector<KernelHostRecord> records(snapshot.begin(), snapshot.begin() + written);
    std::vector<std::vector<std::pair<std::string, uint64_t>>> states;
    states.reserve(records.size());
    for (const KernelHostRecord& record : records) {
        states.push_back(walk_state(record, ids));
    }
    std::sort(states.begin(), states.end());
    for (const std::vector<std::pair<std::string, uint64_t>>& state : states) {
        for (const std::pair<std::string, uint64_t>& value : state) {
            digest = fold_bytes(digest, value.first.data(), value.first.size());
            digest = fold_bytes(digest, &value.second, sizeof(value.second));
        }
    }
    return digest;
}

/** `value` in lower-case hexadecimal without leading zeros, as std::hex prints it on the Linux reader. */
std::string hex_of(uint64_t value) {
    constexpr const char* digits = "0123456789abcdef";
    std::string text;
    do {
        text.insert(text.begin(), digits[value & 0xfull]);
        value >>= 4u;
    } while (value != 0u);
    return text;
}

}  // anonymous namespace

/** The real position the clock record says ase-time laid its clock to; NaN while the record carries none. */
double laid_real(KernelEmbeddedHost& host, const VivariumStartConfig& config, VivariumSelfTestState& state) {
    double real_day_s = 0.0;
    double laid_s = 0.0;
    return clock_real(host, config, state, real_day_s, laid_s) ? laid_s : std::nan("");
}

/** The length of the real day the clock record carries; NaN while the record carries none. */
double real_day_length(KernelEmbeddedHost& host, const VivariumStartConfig& config, VivariumSelfTestState& state) {
    double real_day_s = 0.0;
    double laid_s = 0.0;
    return clock_real(host, config, state, real_day_s, laid_s) ? real_day_s : std::nan("");
}

/**
 * One frame of real time - exactly one ordinary tick, after which the real position moved on by
 * the frame is filed, as the game host files it. false when the host refuses the frame.
 */
bool frame(KernelEmbeddedHost& host, const VivariumStartConfig& config, VivariumSelfTestState& state) {
    uint32_t steps = 0u;
    if (host.advance(state.frame_s, &steps) != ase::kernel::HostStatusOk || steps != 1u) {
        return false;
    }
    state.real_s += state.frame_s;
    // Before the first clock record no length of the real day stands and no position is filed, as on the game
    // path (GodotHostResourceManager::advance): the position is absolute, so the first frame after that record
    // files it whole. A port that holds records but no valid real record is refused below by file_real.
    uint32_t written = 0u;
    if (snapshot_all(host, config.clock_port, state.records, written) != ase::kernel::HostStatusOk) {
        return false;
    }
    if (written == 0u) {
        return true;
    }
    return file_real(host, config, state.real_s, real_day_length(host, config, state)) == ase::kernel::HostStatusOk;
}

/**
 * One camp action of the table (PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP T.10): camp, hull, part or digest, through
 * the same ports and with the same values as the Linux reader (clients/avt-client-android/tests/avt_headless_camp.cpp)
 * and as the game host lays its camp (lay_camp, file_hull, file_part). `handled` false when the action names none
 * of them; the answer is that of run_action.
 */
bool run_camp_action(KernelEmbeddedHost& host, const toml::table& action, const VivariumStartConfig& config,
                     const std::string& label, VivariumSelfTestState& state, VivariumSelfTestResult& result,
                     std::vector<std::string>& report, bool& handled) {
    handled = true;
    const std::string check = action[GODOT_SELFTEST_KEY_CHECK].value_or(std::string());
    if (const toml::table* camp = action[GODOT_SELFTEST_KEY_CAMP].as_table()) {
        const int64_t place = (*camp)[GODOT_SELFTEST_KEY_PLACE].value_or(int64_t{-1});
        const double east = (*camp)[GODOT_SELFTEST_KEY_X].value_or(std::nan(""));
        const double north = (*camp)[GODOT_SELFTEST_KEY_Z].value_or(std::nan(""));
        const std::string expected = (*camp)[GODOT_SELFTEST_KEY_STATUS].value_or(std::string());
        if (place < 0 || place > static_cast<int64_t>(UINT32_MAX) || !std::isfinite(east) || !std::isfinite(north) ||
            expected.empty() || config.camp_place_port.empty()) {
            report_broken(label, GODOT_SELFTEST_KEY_CAMP, "needs place, a finite x and z, status and the camp_place port",
                          result, report);
            return false;
        }
        KernelHostInput input{};
        input.object_id = static_cast<uint32_t>(place);
        (void)put_value(input, kCampKeyEast, east);
        (void)put_value(input, kCampKeyNorth, north);
        const std::string actual = GodotHostResourceManager::status_name(
            host.submit(config.camp_place_port.c_str(), config.ops->op_lay.c_str(), &input));
        report_check(check, "place=" + std::to_string(place) + " action=camp", actual, expected, actual == expected,
                     result, report);
        return true;
    }
    if (const toml::table* hull = action[GODOT_SELFTEST_KEY_HULL].as_table()) {
        const std::string make = (*hull)[GODOT_SELFTEST_KEY_MAKE].value_or(std::string());
        const toml::array* corners = (*hull)[GODOT_SELFTEST_KEY_CORNERS].as_array();
        const std::string expected = (*hull)[GODOT_SELFTEST_KEY_STATUS].value_or(std::string());
        if (make.empty() || corners == nullptr || corners->empty() || expected.empty() ||
            config.camp_hull_port.empty()) {
            report_broken(label, GODOT_SELFTEST_KEY_HULL, "needs make, corners, status and the camp_hull port", result,
                          report);
            return false;
        }
        const double make_id = static_cast<double>(KernelEmbeddedHost::name_id(make.c_str()));
        const char* const axes[GODOT_SELFTEST_HULL_AXES] = {kCampKeyHullX, kCampKeyHullY, kCampKeyHullZ};
        for (size_t corner = 0u; corner < corners->size(); ++corner) {
            const toml::array* at = (*corners)[corner].as_array();
            if (at == nullptr || at->size() != GODOT_SELFTEST_HULL_AXES) {
                report_broken(label, GODOT_SELFTEST_KEY_HULL, "a corner is no [hx, hy, hz]", result, report);
                return false;
            }
            KernelHostInput input{};
            input.object_id = static_cast<uint32_t>(corner);
            (void)put_value(input, kCampKeyMake, make_id);
            for (uint32_t axis = 0u; axis < GODOT_SELFTEST_HULL_AXES; ++axis) {
                const double value = (*at)[axis].value_or(std::nan(""));
                if (!std::isfinite(value)) {
                    report_broken(label, GODOT_SELFTEST_KEY_HULL, "a corner carries no finite number", result, report);
                    return false;
                }
                (void)put_value(input, axes[axis], value);
            }
            const std::string actual = GodotHostResourceManager::status_name(
                host.submit(config.camp_hull_port.c_str(), config.ops->op_lay.c_str(), &input));
            report_check(check, "corner=" + std::to_string(corner) + " action=hull make=" + make, actual, expected,
                         actual == expected, result, report);
        }
        return true;
    }
    if (const toml::table* part = action[GODOT_SELFTEST_KEY_PART].as_table()) {
        const std::string make = (*part)[GODOT_SELFTEST_KEY_MAKE].value_or(std::string());
        const int64_t place = (*part)[GODOT_SELFTEST_KEY_PLACE].value_or(int64_t{-1});
        const double east = (*part)[GODOT_SELFTEST_KEY_X].value_or(std::nan(""));
        const double north = (*part)[GODOT_SELFTEST_KEY_Z].value_or(std::nan(""));
        const double drop = (*part)[GODOT_SELFTEST_KEY_DROP].value_or(std::nan(""));
        const double fall = (*part)[GODOT_SELFTEST_KEY_FALL].value_or(std::nan(""));
        const double mass = (*part)[GODOT_SELFTEST_KEY_MASS].value_or(std::nan(""));
        const double rough = (*part)[GODOT_SELFTEST_KEY_ROUGH].value_or(std::nan(""));
        const double turn_x = (*part)[GODOT_SELFTEST_KEY_TURN_X].value_or(std::nan(""));
        const double turn_y = (*part)[GODOT_SELFTEST_KEY_TURN_Y].value_or(std::nan(""));
        const double turn_z = (*part)[GODOT_SELFTEST_KEY_TURN_Z].value_or(std::nan(""));
        const bool fuel = (*part)[GODOT_SELFTEST_KEY_FUEL].value_or(false);
        const std::string expected = (*part)[GODOT_SELFTEST_KEY_STATUS].value_or(std::string());
        const uint32_t patch = object_at(host, config, place, state);
        if (make.empty() || patch == GODOT_NO_OBJECT || !std::isfinite(east) || !std::isfinite(north) ||
            !std::isfinite(drop) || !std::isfinite(fall) || !(mass > 0.0) || !(rough >= 0.0) ||
            !std::isfinite(turn_x) || !std::isfinite(turn_y) || !std::isfinite(turn_z) || expected.empty() ||
            config.camp_part_port.empty()) {
            report_broken(label, GODOT_SELFTEST_KEY_PART,
                          "needs make, the place of a laid patch, finite x, z, drop, fall, tx, ty and tz, a positive "
                          "mass, a roughness of at least 0, status and the camp_part port",
                          result, report);
            return false;
        }
        KernelHostInput input{};
        input.object_id = patch;
        (void)put_value(input, kCampKeyEast, east);
        (void)put_value(input, kCampKeyNorth, north);
        (void)put_value(input, kCampKeyDrop, drop);
        (void)put_value(input, kCampKeyFall, fall);
        (void)put_value(input, kCampKeyMass, mass);
        (void)put_value(input, kCampKeyMake, static_cast<double>(KernelEmbeddedHost::name_id(make.c_str())));
        (void)put_value(input, kCampKeyRough, rough);
        (void)put_value(input, kCampKeyTurnX, turn_x);
        (void)put_value(input, kCampKeyTurnY, turn_y);
        (void)put_value(input, kCampKeyTurnZ, turn_z);
        if (fuel) {
            (void)put_value(input, kCampKeyFuel, kCampFuelMark);
        }
        const std::string actual = GodotHostResourceManager::status_name(
            host.submit(config.camp_part_port.c_str(), config.ops->op_lay.c_str(), &input));
        report_check(check, "place=" + std::to_string(place) + " action=part make=" + make, actual, expected,
                     actual == expected, result, report);
        return true;
    }
    if (const toml::table* digest = action[GODOT_SELFTEST_KEY_DIGEST].as_table()) {
        // The walk of the camp: after every frame each record of each named port folded into one digest, the
        // line set beside the line of the Linux reader by data/probes/t10_fire_digest_compare.py.
        const toml::array* names = (*digest)[GODOT_SELFTEST_KEY_RECORDS].as_array();
        const int64_t frames = (*digest)[GODOT_SELFTEST_KEY_FRAMES].value_or(int64_t{0});
        const toml::array* id_keys = (*digest)[GODOT_SELFTEST_KEY_IDS].as_array();
        std::vector<std::string> ports;
        for (size_t i = 0u; names != nullptr && i < names->size(); ++i) {
            const std::string port = camp_walk_port(config, (*names)[i].value_or(std::string()));
            if (!port.empty()) {
                ports.push_back(port);
            }
        }
        std::vector<std::string> ids;
        for (size_t i = 0u; id_keys != nullptr && i < id_keys->size(); ++i) {
            const std::string key = (*id_keys)[i].value_or(std::string());
            if (!key.empty()) {
                ids.push_back(key);
            }
        }
        if (names == nullptr || names->empty() || ports.size() != names->size() || id_keys == nullptr ||
            ids.size() != id_keys->size() || frames <= 0) {
            report_broken(label, GODOT_SELFTEST_KEY_DIGEST,
                          "needs records naming survival_fire or camp_body ports of the start file, ids naming the "
                          "keys that carry an entity id, and frames",
                          result, report);
            return false;
        }
        uint64_t walk = GODOT_WALK_DIGEST_BASIS;
        uint64_t folded = 0u;
        for (int64_t i = 0; i < frames; ++i) {
            if (!frame(host, config, state)) {
                report_broken(label, GODOT_STEP_ADVANCE, "a frame was refused", result, report);
                return false;
            }
            for (const std::string& port : ports) {
                uint32_t written = 0u;
                const HostStatus status = snapshot_all(host, port, state.records, written);
                if (status != ase::kernel::HostStatusOk) {
                    report_broken(label, GODOT_STEP_SNAPSHOT, GodotHostResourceManager::status_name(status), result,
                                  report);
                    return false;
                }
                folded += written;
                walk = fold_snapshot(walk, state.records, written, ids);
            }
        }
        report_check(check, "action=digest frames=" + std::to_string(frames), std::to_string(folded) + " records",
                     "more than 0 records", folded > 0u, result, report);
        report.push_back("camp walk digest 0x" + hex_of(walk) + " over " + std::to_string(frames) + " frames, " +
                         std::to_string(folded) + " records");
        return true;
    }
    handled = false;
    return false;
}

/**
 * The noise action of the table (PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN T.1): perlin3 at every point and noise3_corner
 * at every corner of `noise`, each compared bit for bit with the pattern its row names, as the Linux reader
 * (clients/avt-client-android/tests/avt_headless_table.cpp) and the case "perlin3 - the same bits on every device"
 * of foundation/ase-math/tests/growth_math_test.cpp compare them. It needs no host: it proves that this build
 * computes the noise of every growing body with the bits of the Linux build. `handled` false when the action names
 * no noise; the answer is that of run_action.
 */
bool run_noise_action(const toml::table& action, const std::string& label, VivariumSelfTestResult& result,
                      std::vector<std::string>& report, bool& handled) {
    const toml::table* noise = action[GODOT_SELFTEST_KEY_NOISE].as_table();
    handled = noise != nullptr;
    if (noise == nullptr) {
        return false;
    }
    const std::string check = action[GODOT_SELFTEST_KEY_CHECK].value_or(std::string());
    const toml::array* points = (*noise)[GODOT_SELFTEST_KEY_POINTS].as_array();
    const toml::array* corners = (*noise)[GODOT_SELFTEST_KEY_CORNERS].as_array();
    if (points == nullptr || corners == nullptr || points->empty() || corners->empty()) {
        report_broken(label, GODOT_SELFTEST_KEY_NOISE, "needs points and corners, neither empty", result, report);
        return false;
    }
    for (const toml::node& node : *points) {
        const toml::array* row = node.as_array();
        if (row == nullptr || row->size() != GODOT_NOISE_ROW_FIELDS) {
            report_broken(label, GODOT_SELFTEST_KEY_POINTS, "a point is no row [x, y, z, bits]", result, report);
            return false;
        }
        const double x = (*row)[GODOT_NOISE_FIELD_X].value_or(std::nan(""));
        const double y = (*row)[GODOT_NOISE_FIELD_Y].value_or(std::nan(""));
        const double z = (*row)[GODOT_NOISE_FIELD_Z].value_or(std::nan(""));
        const int64_t expected = (*row)[GODOT_NOISE_FIELD_EXPECT].value_or(int64_t{-1});
        if (!std::isfinite(x) || !std::isfinite(y) || !std::isfinite(z) || expected < 0 ||
            expected > static_cast<int64_t>(UINT32_MAX)) {
            report_broken(label, GODOT_SELFTEST_KEY_POINTS, "a point needs finite x, y, z and bits within 32 bit",
                          result, report);
            return false;
        }
        const ase::math::Vec3 at{static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)};
        const uint32_t actual = std::bit_cast<uint32_t>(ase::math::perlin3(at));
        report_check(check, "action=noise point x=" + decimal(x) + " y=" + decimal(y) + " z=" + decimal(z),
                     "0x" + hex_of(actual), "0x" + hex_of(static_cast<uint64_t>(expected)),
                     actual == static_cast<uint32_t>(expected), result, report);
    }
    for (const toml::node& node : *corners) {
        const toml::array* row = node.as_array();
        if (row == nullptr || row->size() != GODOT_NOISE_ROW_FIELDS) {
            report_broken(label, GODOT_SELFTEST_KEY_CORNERS, "a corner is no row [ix, iy, iz, hash]", result, report);
            return false;
        }
        const int64_t ix = (*row)[GODOT_NOISE_FIELD_X].value_or(int64_t{INT64_MIN});
        const int64_t iy = (*row)[GODOT_NOISE_FIELD_Y].value_or(int64_t{INT64_MIN});
        const int64_t iz = (*row)[GODOT_NOISE_FIELD_Z].value_or(int64_t{INT64_MIN});
        const int64_t expected = (*row)[GODOT_NOISE_FIELD_EXPECT].value_or(int64_t{-1});
        if (ix < INT32_MIN || ix > INT32_MAX || iy < INT32_MIN || iy > INT32_MAX || iz < INT32_MIN || iz > INT32_MAX ||
            expected < 0 || expected > static_cast<int64_t>(UINT32_MAX)) {
            report_broken(label, GODOT_SELFTEST_KEY_CORNERS, "a corner needs ix, iy, iz within 32 bit and a hash",
                          result, report);
            return false;
        }
        const uint32_t actual = ase::math::detail::noise3_corner(static_cast<int32_t>(ix), static_cast<int32_t>(iy),
                                                                 static_cast<int32_t>(iz));
        report_check(check,
                     "action=noise corner ix=" + std::to_string(ix) + " iy=" + std::to_string(iy) +
                         " iz=" + std::to_string(iz),
                     "0x" + hex_of(actual), "0x" + hex_of(static_cast<uint64_t>(expected)),
                     actual == static_cast<uint32_t>(expected), result, report);
    }
    return true;
}

}  // namespace ase::adp::godot
