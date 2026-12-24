/**
 * ASE GODOT ADAPTER - THE LINE OF ONE MEASURED CYCLE
 *
 * @file        godot_cycle_measure.cpp
 * @brief       One line per cycle: organs per class and branching order, compute time per unit and schedule, PSS
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.6 point 1, see godot_cycle_measure.hpp. Reads only
 *              the kernel facade and /proc/self/smaps_rollup.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_016
 * @category    process/validation/check
 * @usecase     usecase:101256 - run the vivarium self-test
 * @actor       Vivarium Steward (VIVARIUSTE)
 * @created     2026-10-10
 * @modified    2026-12-11
 * @version     00.00.22.00026 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * WHY THE TIME IS A DIFFERENCE: KernelEmbeddedHost::unit_time answers running totals that only grow
 * (EcsAppStaModTimComponent). A measure that read them as they are would write the time since the
 * start into every line; the cursor per (unit, schedule) turns them into the time of one cycle, and
 * the totals themselves are never reset - another reader of the same host keeps its own cursor.
 */

#include <ase/adp/godot/godot_cycle_measure.hpp>
#include <ase/adp/godot/godot_cycle_measure_step.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/adp/godot/port/record/types.hpp>
#include <ase/adp/godot/port/view/bark/types.hpp>
#include <ase/kernel/kernel_host_census.hpp>
#include <ase/kernel/kernel_host_workshop.hpp>

#include <ase/fileio/text_reader.hpp>
#include <ase/utils/strops.hpp>

#include <algorithm>
#include <cmath>
#include <memory>
#include <unordered_map>

namespace ase::adp::godot {

namespace {

// The census of every component storage: type name and entities held, in the order the registry walks them. A
// storage the rows cannot hold (more than the facade offers) is counted in `total` and missing from the rows.
bool pool_census(const ase::kernel::KernelEmbeddedHost& host, std::vector<std::string>& names,
                 std::vector<uint64_t>& sizes, uint32_t& total) {
    const uint32_t rows = ase::kernel::HostStorageCensusMax;
    const std::unique_ptr<char[][ase::kernel::HostNameBytes]> text =
        std::make_unique<char[][ase::kernel::HostNameBytes]>(rows);
    std::vector<uint64_t> counts(rows, 0u);
    uint32_t filled = 0u;
    names.clear();
    sizes.clear();
    if (host.storage_census(rows, text.get(), counts.data(), &filled, &total) != ase::kernel::HostStatusOk) {
        return false;
    }
    for (uint32_t row = 0u; row < filled; ++row) {
        names.emplace_back(text[row]);
        sizes.push_back(counts[row]);
    }
    // ONE ROW PER STORAGE, ALSO PAST THE FACADE (B1227, run 1130zn: storages_begin=2048 against storages_end=6294 read
    // as growth, while the begin was the census capped at HostStorageCensusMax and the end the full total). A storage
    // the facade did not name stands as a row without name and count, so the rows of the begin count every storage the
    // registry held; pool_growth names no such row, its begin and end both read 0.
    names.resize(total);
    sizes.resize(total, 0u);
    return true;
}

// One storage that holds more entities at the end of the run than at its begin.
struct PoolGrowth {
    std::string name;
    uint64_t    begin = 0u;
    uint64_t    end = 0u;
};

// The storages that grew since the begin, the largest growth first; a storage the begin did not know holds 0 there.
std::vector<PoolGrowth> pool_growth(const CycleMeasure& measure, const std::vector<std::string>& names,
                                    const std::vector<uint64_t>& sizes) {
    std::unordered_map<std::string, uint64_t> before;
    for (std::size_t row = 0u; row < measure.pool_names.size(); ++row) {
        before[measure.pool_names[row]] = measure.pool_sizes[row];
    }
    std::vector<PoolGrowth> grown;
    for (std::size_t row = 0u; row < names.size(); ++row) {
        const auto found = before.find(names[row]);
        const uint64_t was = found == before.end() ? 0u : found->second;
        if (sizes[row] > was) {
            grown.push_back(PoolGrowth{names[row], was, sizes[row]});
        }
    }
    std::sort(grown.begin(), grown.end(), [](const PoolGrowth& a, const PoolGrowth& b) {
        return (a.end - a.begin) > (b.end - b.begin);
    });
    return grown;
}

// Every record a port holds now; false when the host refused the snapshot.
bool port_records(ase::kernel::KernelEmbeddedHost& host, const std::string& port,
                  std::vector<ase::kernel::KernelHostRecord>& records) {
    records.assign(ase::kernel::HostRecordsMax, ase::kernel::KernelHostRecord{});
    uint32_t written = 0u;
    uint32_t required = 0u;
    ase::kernel::HostStatus status = host.snapshot(port.c_str(), records.data(),
                                                   static_cast<uint32_t>(records.size()), &written, &required);
    if (status == ase::kernel::HostStatusCapacity) {
        records.assign(required, ase::kernel::KernelHostRecord{});
        status = host.snapshot(port.c_str(), records.data(), static_cast<uint32_t>(records.size()),
                               &written, &required);
    }
    if (status != ase::kernel::HostStatusOk) {
        records.clear();
        return false;
    }
    records.resize(written);
    return true;
}

// The running totals of the host's workshop threads from the one record of HOST_WORKSHOP_PORT; false when the port
// was refused or its record lacks a key. A readable port without a record is zero work: the host declares the port
// at birth and publishes the totals after every advance, so before the first advance nothing ran on its workshop and
// both totals stand at zero (snapshot answers Ok with required 0, KernelHostPortRegistry::snapshot). Read as refused,
// a cycle measure begun before that advance would print "workshop refused" on every day line.
bool workshop_totals(ase::kernel::KernelEmbeddedHost& host, uint64_t& busy_us, uint64_t& tasks) {
    std::vector<ase::kernel::KernelHostRecord> records;
    if (!port_records(host, ase::kernel::HOST_WORKSHOP_PORT, records)) {
        return false;
    }
    if (records.empty()) {
        busy_us = 0u;
        tasks = 0u;
        return true;
    }
    bool busy_found = false;
    bool tasks_found = false;
    const ase::kernel::KernelHostRecord& record = records.front();
    for (uint32_t i = 0u; i < record.value_count; ++i) {
        if (ase::utils::str_equal(record.values[i].key, ase::kernel::HOST_WORKSHOP_KEY_BUSY_US,
                                  ase::kernel::HostKeyBytes)) {
            busy_us = static_cast<uint64_t>(record.values[i].value);
            busy_found = true;
        } else if (ase::utils::str_equal(record.values[i].key, ase::kernel::HOST_WORKSHOP_KEY_TASKS,
                                         ase::kernel::HostKeyBytes)) {
            tasks = static_cast<uint64_t>(record.values[i].value);
            tasks_found = true;
        }
    }
    return busy_found && tasks_found;
}

// The branching order a record carries, or GODOT_MEASURE_ORDERS when it carries none.
uint32_t order_of(const ase::kernel::KernelHostRecord& record) {
    for (uint32_t i = 0u; i < record.value_count; ++i) {
        if (ase::utils::str_equal(record.values[i].key, GODOT_KEY_ORDER, ase::kernel::HostKeyBytes)) {
            const double order = record.values[i].value;
            if (!std::isfinite(order) || order < 0.0) {
                return GODOT_MEASURE_ORDERS;
            }
            const double last = static_cast<double>(GODOT_MEASURE_ORDERS - 1u);
            return static_cast<uint32_t>(order < last ? order : last);
        }
    }
    return GODOT_MEASURE_ORDERS;
}

// Whether a record carries a value under a key: the bark value stands on an internode record alone.
bool carries_key(const ase::kernel::KernelHostRecord& record, const char* key) {
    for (uint32_t i = 0u; i < record.value_count; ++i) {
        if (ase::utils::str_equal(record.values[i].key, key, ase::kernel::HostKeyBytes)) {
            return true;
        }
    }
    return false;
}

}  // namespace

bool cycle_measure_valid(const CycleMeasure& measure) {
    if (measure.units.empty() || measure.schedules.empty() || measure.organ_words.empty() ||
        measure.organ_words.size() != measure.organ_ports.size()) {
        return false;
    }
    for (const std::vector<std::string>* names : {&measure.units, &measure.schedules, &measure.organ_words,
                                                  &measure.organ_ports}) {
        for (const std::string& name : *names) {
            if (name.empty()) {
                return false;
            }
        }
    }
    return true;
}

bool cycle_measure_begin(CycleMeasure& measure, ase::kernel::KernelEmbeddedHost& host) {
    const std::size_t pairs = measure.units.size() * measure.schedules.size();
    measure.seen_us.assign(pairs, 0u);
    measure.seen_runs.assign(pairs, 0u);
    measure.seen_born.assign(pairs, 0u);
    measure.seen_gone.assign(pairs, 0u);
    measure.cycle = 0u;
    // THE WORKSHOP CURSORS (V9, B1291): the totals the host publishes now, so the first line counts its own cycle; a
    // refused port leaves workshop_read false and every line says `workshop refused`.
    measure.seen_workshop_us = 0u;
    measure.seen_workshop_tasks = 0u;
    measure.workshop_read = workshop_totals(host, measure.seen_workshop_us, measure.seen_workshop_tasks);
    // THE CENSUS AT THE BEGIN (B1076): every storage and the live entities; a refusal leaves pools_read false and the
    // line `measure pools` says so, the cursors of the cycle line stay unaffected.
    uint32_t pools_total = 0u;
    uint64_t ceiling = 0u;
    measure.pools_read = pool_census(host, measure.pool_names, measure.pool_sizes, pools_total) &&
                         host.entity_count(&measure.alive_begin, &measure.slots_begin, &ceiling) ==
                             ase::kernel::HostStatusOk;
    for (std::size_t u = 0u; u < measure.units.size(); ++u) {
        for (std::size_t s = 0u; s < measure.schedules.size(); ++s) {
            const std::size_t at = u * measure.schedules.size() + s;
            const char* unit = measure.units[u].c_str();
            const char* schedule = measure.schedules[s].c_str();
            if (host.unit_time(unit, schedule, &measure.seen_us[at], &measure.seen_runs[at]) !=
                    ase::kernel::HostStatusOk ||
                host.unit_entities(unit, schedule, &measure.seen_born[at], &measure.seen_gone[at]) !=
                    ase::kernel::HostStatusOk) {
                measure.seen_us.assign(pairs, 0u);
                measure.seen_runs.assign(pairs, 0u);
                measure.seen_born.assign(pairs, 0u);
                measure.seen_gone.assign(pairs, 0u);
                return false;
            }
        }
    }
    return true;
}

bool cycle_measure_line(CycleMeasure& measure, ase::kernel::KernelEmbeddedHost& host, std::string& line) {
    return cycle_measure_line(measure, host, line, true);
}

bool cycle_measure_line(CycleMeasure& measure, ase::kernel::KernelEmbeddedHost& host, std::string& line,
                        bool memory) {
    uint64_t pss_kib = 0u;
    const std::string pss_read =
        memory ? (read_pss_kib(pss_kib) ? std::to_string(pss_kib) : std::string("unknown")) : std::string();
    return cycle_measure_line_read(measure, host, line, pss_read);
}

bool cycle_measure_line_read(CycleMeasure& measure, ase::kernel::KernelEmbeddedHost& host, std::string& line,
                             const std::string& pss_read) {
    line = "cycle=" + std::to_string(measure.cycle + 1u);

    // ORGANS: the records of every organ port, per class and per branching order.
    std::vector<uint64_t> per_order(GODOT_MEASURE_ORDERS + 1u, 0u);
    // NODES: the internodes among them, per branching order - the records that carry the bark value.
    std::vector<uint64_t> nodes(GODOT_MEASURE_ORDERS + 1u, 0u);
    std::vector<ase::kernel::KernelHostRecord> records;
    line += " organs";
    for (std::size_t p = 0u; p < measure.organ_ports.size(); ++p) {
        if (!port_records(host, measure.organ_ports[p], records)) {
            line += " refused=snapshot:" + measure.organ_ports[p];
            return false;
        }
        line += " " + measure.organ_words[p] + "=" + std::to_string(records.size());
        for (const ase::kernel::KernelHostRecord& record : records) {
            per_order[order_of(record)] += 1u;
            if (carries_key(record, GODOT_KEY_BARK)) {
                nodes[order_of(record)] += 1u;
            }
        }
    }
    line += " orders";
    for (uint32_t order = 0u; order < GODOT_MEASURE_ORDERS; ++order) {
        if (per_order[order] == 0u) {
            continue;
        }
        line += " " + std::to_string(order) + (order + 1u == GODOT_MEASURE_ORDERS ? "+" : "") + "=" +
                std::to_string(per_order[order]);
    }
    if (per_order[GODOT_MEASURE_ORDERS] > 0u) {
        line += " none=" + std::to_string(per_order[GODOT_MEASURE_ORDERS]);
    }
    line += " nodes";
    for (uint32_t order = 0u; order < GODOT_MEASURE_ORDERS; ++order) {
        if (nodes[order] == 0u) {
            continue;
        }
        line += " " + std::to_string(order) + (order + 1u == GODOT_MEASURE_ORDERS ? "+" : "") + "=" +
                std::to_string(nodes[order]);
    }
    if (nodes[GODOT_MEASURE_ORDERS] > 0u) {
        line += " none=" + std::to_string(nodes[GODOT_MEASURE_ORDERS]);
    }

    // COMPUTE TIME: the difference of every running total against its cursor. The cursors move
    // only once every read succeeded, so a refused read leaves the next line its whole cycle.
    const std::size_t pairs = measure.units.size() * measure.schedules.size();
    if (measure.seen_us.size() != pairs || measure.seen_runs.size() != pairs ||
        measure.seen_born.size() != pairs || measure.seen_gone.size() != pairs) {
        line += " refused=begin";
        return false;
    }
    std::vector<uint64_t> now(pairs, 0u);
    std::vector<uint64_t> now_runs(pairs, 0u);
    std::vector<uint64_t> now_born(pairs, 0u);
    std::vector<uint64_t> now_gone(pairs, 0u);
    std::string times;
    std::string born;
    std::string gone;
    uint64_t cycle_us = 0u;
    for (std::size_t u = 0u; u < measure.units.size(); ++u) {
        for (std::size_t s = 0u; s < measure.schedules.size(); ++s) {
            const std::size_t at = u * measure.schedules.size() + s;
            if (host.unit_time(measure.units[u].c_str(), measure.schedules[s].c_str(), &now[at], &now_runs[at]) !=
                ase::kernel::HostStatusOk) {
                line += " refused=time:" + measure.units[u] + "@" + measure.schedules[s];
                return false;
            }
            if (host.unit_entities(measure.units[u].c_str(), measure.schedules[s].c_str(), &now_born[at],
                                   &now_gone[at]) != ase::kernel::HostStatusOk) {
                line += " refused=entities:" + measure.units[u] + "@" + measure.schedules[s];
                return false;
            }
            // ENTITY SPACE: one entry per pair that changed in this cycle, none for the quiet ones.
            const uint64_t added = now_born[at] >= measure.seen_born[at] ? now_born[at] - measure.seen_born[at] : 0u;
            const uint64_t removed = now_gone[at] >= measure.seen_gone[at] ? now_gone[at] - measure.seen_gone[at] : 0u;
            if (added > 0u) {
                born += " " + measure.units[u] + "@" + measure.schedules[s] + "=" + std::to_string(added);
            }
            if (removed > 0u) {
                gone += " " + measure.units[u] + "@" + measure.schedules[s] + "=" + std::to_string(removed);
            }
            const uint64_t spent = now[at] >= measure.seen_us[at] ? now[at] - measure.seen_us[at] : 0u;
            const uint64_t ran =
                now_runs[at] >= measure.seen_runs[at] ? now_runs[at] - measure.seen_runs[at] : 0u;
            if (spent > 0u) {
                times += " " + measure.units[u] + "@" + measure.schedules[s] + "=" + std::to_string(spent) + "/" +
                         std::to_string(ran);
                cycle_us += spent;
            }
        }
    }
    measure.seen_us = now;
    measure.seen_runs = now_runs;
    measure.seen_born = now_born;
    measure.seen_gone = now_gone;
    measure.cycle += 1u;
    line += " time_us" + times + " time_us_cycle=" + std::to_string(cycle_us);
    line += " ent_born" + born + " ent_gone" + gone;

    if (!pss_read.empty()) {
        line += " pss_kib=" + pss_read;
    }

    // ENTITIES: the live count, the laid-out slots and the ceiling of the registry, every cycle, so a
    // count that grows from line to line names its growth before the registry aborts at the ceiling
    // (PLAN_ASE_VIVARIUM_PHASE_12_PERF, P1).
    uint64_t alive = 0u;
    uint64_t slots = 0u;
    uint64_t ceiling = 0u;
    if (host.entity_count(&alive, &slots, &ceiling) == ase::kernel::HostStatusOk) {
        line += " entities alive=" + std::to_string(alive) + " slots=" + std::to_string(slots) +
                " ceiling=" + std::to_string(ceiling);
    } else {
        line += " entities refused";
    }
    // THE LARGEST STORAGES NAME WHO FILLS THE REGISTRY: type and entity count, largest first.
    char names[ase::kernel::KernelEmbeddedHost::HostStorageTopMax][ase::kernel::HostNameBytes] = {};
    uint64_t sizes[ase::kernel::KernelEmbeddedHost::HostStorageTopMax] = {};
    uint32_t filled = 0u;
    if (host.storage_top(ase::kernel::KernelEmbeddedHost::HostStorageTopMax, names, sizes, &filled) ==
        ase::kernel::HostStatusOk) {
        line += " storages";
        for (uint32_t row = 0u; row < filled; ++row) {
            line += " " + std::string(names[row]) + "=" + std::to_string(sizes[row]);
        }
    } else {
        line += " storages refused";
    }
    // THE WORKSHOP THREADS (V9, B1291): their busy time and finished tasks in this cycle, the difference of the totals of
    // HOST_WORKSHOP_PORT against the cursors; the cursors move only on a readable port.
    uint64_t workshop_us = 0u;
    uint64_t workshop_tasks = 0u;
    if (measure.workshop_read && workshop_totals(host, workshop_us, workshop_tasks)) {
        const uint64_t spent = workshop_us >= measure.seen_workshop_us ? workshop_us - measure.seen_workshop_us : 0u;
        const uint64_t done =
            workshop_tasks >= measure.seen_workshop_tasks ? workshop_tasks - measure.seen_workshop_tasks : 0u;
        line += " workshop_us=" + std::to_string(spent) + " workshop_tasks=" + std::to_string(done);
        measure.seen_workshop_us = workshop_us;
        measure.seen_workshop_tasks = workshop_tasks;
    } else {
        line += " workshop refused";
    }
    // TIERS (PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN V9): the individuals in S0, S1 and S2, each the entities the storage of
    // its mark holds now. The marks are kept by their owners (ase-observation, ase-phytomer, ase-plant); the line only
    // counts them and keeps no second count of its own.
    if (!measure.tier_words.empty()) {
        std::vector<std::string> pool_names;
        std::vector<uint64_t> pool_sizes;
        uint32_t pool_total = 0u;
        if (measure.tier_words.size() != measure.tier_storages.size() ||
            !pool_census(host, pool_names, pool_sizes, pool_total)) {
            line += " tiers refused";
        } else {
            const bool all_named = pool_total <= ase::kernel::HostStorageCensusMax;
            line += " tiers";
            for (std::size_t tier = 0u; tier < measure.tier_words.size(); ++tier) {
                const auto found = std::find(pool_names.begin(), pool_names.end(), measure.tier_storages[tier]);
                line += " " + measure.tier_words[tier] + "=" +
                        (found != pool_names.end()
                             ? std::to_string(pool_sizes[static_cast<std::size_t>(found - pool_names.begin())])
                             : std::string(all_named ? "absent" : "beyond"));
            }
        }
    }
    return true;
}

bool cycle_measure_pools(const CycleMeasure& measure, ase::kernel::KernelEmbeddedHost& host, std::string& line) {
    line = "pools";
    std::vector<std::string> names;
    std::vector<uint64_t> sizes;
    uint32_t total = 0u;
    uint64_t alive = 0u;
    uint64_t slots = 0u;
    uint64_t ceiling = 0u;
    if (!measure.pools_read) {
        line += " refused=begin";
        return false;
    }
    if (!pool_census(host, names, sizes, total) ||
        host.entity_count(&alive, &slots, &ceiling) != ase::kernel::HostStatusOk) {
        line += " refused=census";
        return false;
    }
    line += " alive_begin=" + std::to_string(measure.alive_begin) + " alive_end=" + std::to_string(alive) +
            " slots_begin=" + std::to_string(measure.slots_begin) + " slots_end=" + std::to_string(slots) +
            " ceiling=" + std::to_string(ceiling) + " storages_begin=" + std::to_string(measure.pool_names.size()) +
            " storages_end=" + std::to_string(total);
    std::vector<PoolGrowth> grown = pool_growth(measure, names, sizes);
    line += " grown=" + std::to_string(grown.size()) + " top";
    const std::size_t named = grown.size() < GODOT_MEASURE_POOLS_TOP ? grown.size() : GODOT_MEASURE_POOLS_TOP;
    for (std::size_t row = 0u; row < named; ++row) {
        line += " " + grown[row].name + "=" + std::to_string(grown[row].end - grown[row].begin) + "/" +
                std::to_string(grown[row].begin) + "/" + std::to_string(grown[row].end);
    }
    return true;
}

bool read_pss_kib(uint64_t& out) {
    out = 0u;
    // smaps_rollup: a header line, then "Key:   value kB" lines. The key is matched at a line
    // start - "SwapPss:" further down ends in the same four characters.
    const std::string text = ase::fileio::read_text(GODOT_PSS_SOURCE);
    const std::size_t at = text.find(std::string("\n") + GODOT_PSS_KEY);
    if (at == std::string::npos) {
        return false;
    }
    std::size_t digit = text.find_first_of("0123456789", at);
    const std::size_t line_end = text.find('\n', at + 1u);
    if (digit == std::string::npos || (line_end != std::string::npos && digit > line_end)) {
        return false;
    }
    uint64_t value = 0u;
    while (digit < text.size() && text[digit] >= '0' && text[digit] <= '9') {
        value = value * 10u + static_cast<uint64_t>(text[digit] - '0');
        digit += 1u;
    }
    out = value;
    return true;
}

}  // namespace ase::adp::godot
