#pragma once

/**
 * ASE GODOT ADAPTER - THE LINE OF ONE MEASURED CYCLE
 *
 * @file        godot_cycle_measure.hpp
 * @brief       One line per cycle: organs per class and branching order, compute time per unit and schedule, PSS
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.6 point 1: a run lets the birch grow and writes one
 *              line per cycle - the organ entities per class and per branching order, the compute time
 *              of every unit per schedule, the memory of the process. The run goes headless on Linux
 *              (avt-headless) and inside the app under --avt-measure on the emulator; both build the line
 *              here, so the two runs cannot measure two different things.
 *
 *              EVERYTHING COMES THROUGH THE FACADE: the organs from the snapshots of the organ ports
 *              (every record carries its branching order), the compute time from
 *              KernelEmbeddedHost::unit_time as running totals this measure differences against its
 *              own cursor, the memory from /proc/self/smaps_rollup. No EnTT, no unit header, no Godot
 *              type - the host tests drive it against the real bundle.
 *
 *              WHAT THE PORTS DO NOT SAY: the organ ports of ase-pl-flora publish internodes and axes
 *              (segment), leaves, male and female catkins, infructescences and root segments; a bud and
 *              a root tip are no port of their own. The line counts the classes the ports carry and
 *              names each by the word of its port, so a class the ports add later shows up without a
 *              change here.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_016
 * @category    process/validation/check
 * @usecase     usecase:101256 - run the vivarium self-test
 * @actor       Vivarium Steward (VIVARIUSTE)
 * @created     2026-10-10
 * @modified    2026-11-13
 * @version     00.00.21.00021 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/kernel/kernel_embedded_host.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** What one measurement run reads, and the cursors it differences against. */
struct CycleMeasure {
    std::vector<std::string> units;        // unit names as the units name themselves (the bundle index)
    std::vector<std::string> schedules;    // schedule names as ase-ecs prints them
    std::vector<std::string> organ_words;  // the word of each organ port (segment, leaf, ...)
    std::vector<std::string> organ_ports;  // the port of each word, same order
    std::vector<uint64_t>    seen_us;      // cursor per (unit, schedule): row by unit, units x schedules
    std::vector<uint64_t>    seen_runs;    // cursor of the schedule passes per (unit, schedule), same layout
    std::vector<uint64_t>    seen_born;    // cursor of the live entities the unit's systems added per (unit, schedule), same layout
    std::vector<uint64_t>    seen_gone;    // cursor of the live entities the unit's systems removed per (unit, schedule), same layout
    uint64_t                 cycle = 0;    // lines written so far
    std::vector<std::string> pool_names;   // census at the begin (B1076): the type name of every component storage
    std::vector<uint64_t>    pool_sizes;   // census at the begin: the entities each of those storages held, same order
    uint64_t                 alive_begin = 0;  // census at the begin: the live entities of the registry
    uint64_t                 slots_begin = 0;  // census at the begin: the laid-out slots of the entity storage
    bool                     pools_read = false; // the census at the begin was readable
    std::vector<std::string> tier_words;     // the word of each resolution tier the line counts (S0, S1, S2), V9
    std::vector<std::string> tier_storages;  // the type of the mark of each tier as the registry prints it, same order
    uint64_t                 seen_workshop_us = 0;     // cursor of the busy microseconds of the host's workshop threads (kernel_host_workshop.hpp), V9
    uint64_t                 seen_workshop_tasks = 0;  // cursor of the tasks those threads finished
    bool                     workshop_read = false;    // the workshop port was readable at the begin, so the cursors hold its totals
};

/**
 * true when the measure can run: at least one unit, schedule and organ port, a port for every word,
 * and no name empty.
 */
[[nodiscard]] bool cycle_measure_valid(const CycleMeasure& measure);

/**
 * Set every cursor to the total the host holds now, so the first line counts its own cycle only.
 * Answers false when the host refused a read (an unknown unit or schedule, a stopped host); the
 * cursors are then all 0.
 */
bool cycle_measure_begin(CycleMeasure& measure, ase::kernel::KernelEmbeddedHost& host);

/**
 * The line of the cycle that just ended, written into `line`, and the cursors moved on:
 *
 *   cycle=<n> organs <word>=<count>... orders <order>=<count>... nodes <order>=<count>...
 *   time_us <unit>@<schedule>=<us>/<runs>... time_us_cycle=<us>
 *   ent_born <unit>@<schedule>=<n>... ent_gone <unit>@<schedule>=<n>... pss_kib=<kib|unknown>
 *   entities alive=<n> slots=<n> ceiling=<n> storages <type>=<n>... workshop_us=<us> workshop_tasks=<n>
 *   tiers <word>=<n|absent|beyond>...
 *
 * workshop_us is the time the workshop threads of the host (the pool T.9 grows the workshop Apps on) spent inside their
 * tasks in this cycle, workshop_tasks the tasks they finished in it: the difference of the totals the host publishes on
 * HOST_WORKSHOP_PORT (kernel_host_workshop.hpp) against the cursor. The threads run beside the schedules, so no
 * time_us entry names them (V9: compute time per schedule and workshop thread per game day). `workshop refused` says
 * the port was not readable at the begin or now; the cursors then stay as they were.
 *
 * tiers counts the individuals per resolution tier of PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN (V9: S0, S1 and S2 per game
 * day): each tier is the size of the storage of its mark (tier_storages). absent says the registry holds no storage of
 * that mark, no entity has carried it yet; beyond says the census had more storages than the facade names and the mark
 * was not among the named ones, so its count is not readable. A measure without tier words writes no tiers.
 * nodes counts the internodes per branching order: the organ records that carry the bark value
 * (GODOT_KEY_BARK), which only a segment record carries. The height of the shoot and its diameter at
 * breast height are no part of this line; ase-phytomer measures them and the patch record carries
 * them (shoot_m, dbh_m), beside which the measurement run prints the line.
 * Only a (unit, schedule) pair that took time in this cycle is named; time_us_cycle sums them all.
 * <runs> is how many passes of the schedule ran the unit in this cycle, so <us> over <runs> is the cost
 * of one pass: a schedule of 1 Hz that spent 70000 us in two passes stalls a frame, one of 30 Hz that
 * spent the same in thirty does not.
 * ent_born and ent_gone name the (unit, schedule) pairs whose systems left more, or fewer, live entities
 * than they found in this cycle (KernelEmbeddedHost::unit_entities), one entry per pair that changed:
 * the producer that fills the 20-bit entity space stands there by name (PLAN_ASE_VIVARIUM_PHASE_12_PERF,
 * P1); entities alive= is the live count itself, once per line.
 * Answers false when the host refused a snapshot or a time read - the line then ends with
 * "refused=<what>" and the cursors stand where they stood.
 */
bool cycle_measure_line(CycleMeasure& measure, ase::kernel::KernelEmbeddedHost& host, std::string& line);

/**
 * THE CENSUS OF THE REGISTRY AT THE END OF A RUN (B1076): the line that names the kind of entity that grows. The
 * begin of the measure (cycle_measure_begin) took the census of every component storage; this takes it again and
 * writes the 25 storages with the largest growth, end minus begin, largest first:
 *
 *   pools alive_begin=<n> alive_end=<n> slots_begin=<n> slots_end=<n> ceiling=<n> storages_begin=<n> storages_end=<n>
 *   grown=<n> top <type>=<growth>/<begin>/<end>...
 *
 * <type> is the name of the storage's type as the registry prints it, a storage that did not exist at the begin holds
 * 0 there. grown counts the storages that grew; only the 25 largest growths are named. Must run on the thread that owns
 * the registry. Answers false when the host refused a read or the begin held no census - the line then ends with
 * "refused=<what>".
 */
bool cycle_measure_pools(const CycleMeasure& measure, ase::kernel::KernelEmbeddedHost& host, std::string& line);

/**
 * The proportional set size of this process in KiB (/proc/self/smaps_rollup, its "Pss:" line).
 * Answers false where the file cannot be read or carries no such line; out is then 0.
 */
[[nodiscard]] bool read_pss_kib(uint64_t& out);

}  // namespace ase::adp::godot
