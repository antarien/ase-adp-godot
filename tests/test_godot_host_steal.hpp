#pragma once

/**
 * ASE ADAPTER TESTS - THE TIME THE HYPERVISOR TOOK FROM A PASS
 *
 * @file        test_godot_host_steal.hpp
 * @design      DSGN_021
 * @brief       stolen_sample and stolen_between: the steal of the cores of a budget run between two moments
 * @description A READING AND NEVER A DEDUCTION: every budget criterion judges the full wall time of its pass or step.
 *              The machine of the budget runs is a guest, and its host can give a core to another guest. That time
 *              stands beside the measured time in the trace and the note, so a late pass names it; no scenario
 *              takes it off. The kernel scenarios pass_budget and tier_share and the adapter scenario
 *              host_tick_budget read it here.
 *
 *              A sample holds the steal field of /proc/stat of every core the calling thread may run on, in clock
 *              ticks; stolen_between answers the largest rise of a single core in seconds. The kernel reports the
 *              field in whole clock ticks (10 ms at 100 Hz).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-23
 * @modified    2026-12-23
 * @version     00.00.01.00001 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <sched.h>
#include <unistd.h>

#include <cstdint>
#include <cstdio>
#include <fstream>
#include <map>
#include <string>

namespace ase::adp::godot::test {

/** The steal ticks of each allowed core since the machine started. */
struct StolenSample {
    std::map<int, uint64_t> ticks;
};

inline StolenSample stolen_sample() {
    StolenSample sample;
    cpu_set_t allowed;
    CPU_ZERO(&allowed);
    if (sched_getaffinity(0, sizeof(allowed), &allowed) != 0) {
        return sample;
    }
    std::ifstream stat("/proc/stat");
    for (std::string line; std::getline(stat, line);) {
        int core = 0;
        unsigned long long steal = 0u;
        if (std::sscanf(line.c_str(), "cpu%d %*u %*u %*u %*u %*u %*u %*u %llu", &core, &steal) == 2 && core >= 0 &&
            core < CPU_SETSIZE && CPU_ISSET(core, &allowed)) {
            sample.ticks[core] = steal;
        }
    }
    return sample;
}

/** The largest rise of a single core between two samples, in seconds. */
inline double stolen_between(const StolenSample& before, const StolenSample& after) {
    const long per_second = sysconf(_SC_CLK_TCK);
    uint64_t most = 0u;
    for (const auto& [core, ticks] : after.ticks) {
        const auto was = before.ticks.find(core);
        if (was != before.ticks.end() && ticks > was->second && ticks - was->second > most) {
            most = ticks - was->second;
        }
    }
    return per_second > 0 ? static_cast<double>(most) / static_cast<double>(per_second) : 0.0;
}

}  // namespace ase::adp::godot::test
