#pragma once

/**
 * ASE ADAPTER TESTS - WHAT LANDS ON THE CORE OF THE MAIN THREAD
 *
 * @file        test_godot_acceptance_core.hpp
 * @design      DSGN_066
 * @brief       core_reading and core_landed_line: the faults, switches and interrupts of the main thread's core over a run
 * @description AC-AVT-ADP-GODOT-0010 bounds the wall time of every frame call of the host manager at a microsecond.
 *              The budget run of 2026-12-17 00:23 broke at sample 247 with 5019 ns, a call that otherwise takes some
 *              hundred nanoseconds, and the stage line of the frame call had risen during the boot already, so no line
 *              named what took the call (register B3587). The cores of the budget fence are not isolated and tick at
 *              1000 Hz; a timer tick, a rescheduling or function call interrupt, a TLB shootdown of a thread of the
 *              same process or a page fault landing inside one call takes microseconds.
 *
 *              core_reading takes, outside the measured calls, the core the calling thread runs on, its faults and
 *              context switches (getrusage RUSAGE_THREAD) and the interrupts that core took so far, by the name
 *              /proc/interrupts gives them (LOC, RES, CAL, TLB, ...; every numbered device line adds to "dev").
 *              core_landed_line takes the second reading and gives one line with the difference, so a run that
 *              breaks names what landed on its core while it ran. A measurement only: it changes no call it measures.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-17
 * @modified    2026-12-23
 * @version     00.00.01.00002 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cctype>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>

#if defined(__linux__)
#include <sched.h>         // sched_getcpu: the core the thread runs on
#include <sys/resource.h>  // getrusage RUSAGE_THREAD: faults and switches of the calling thread
#include <time.h>          // clock_gettime CLOCK_THREAD_CPUTIME_ID: the time of the calling thread on its core
#endif

namespace ase::adp::godot::test {

/** One reading of the calling thread and its core: the core, faults, switches and interrupts by name. */
using CoreReading = std::map<std::string, int64_t>;

/**
 * What one call cost the calling thread: its time on the core, its switches and its page faults. Read outside the timed
 * call and without an allocation. cpu_ns holds the reading itself (some hundred nanoseconds); the kernel books interrupt
 * and stolen time outside it, so a long call with a short cpu_ns and no switch was taken by the machine, a voluntary
 * switch is a wait of the call, and a long cpu_ns is the work of the call or the page fault beside it.
 */
struct CallReading {
    int64_t cpu_ns = 0;
    int64_t minflt = 0;
    int64_t nvcsw = 0;
    int64_t nivcsw = 0;
};

/** The time on the core, the switches and the page faults of the calling thread so far. */
inline CallReading call_reading() {
    CallReading reading;
#if defined(__linux__)
    rusage usage{};
    if (getrusage(RUSAGE_THREAD, &usage) == 0) {
        reading.minflt = usage.ru_minflt;
        reading.nvcsw = usage.ru_nvcsw;
        reading.nivcsw = usage.ru_nivcsw;
    }
    timespec spent{};
    if (clock_gettime(CLOCK_THREAD_CPUTIME_ID, &spent) == 0) {
        reading.cpu_ns = static_cast<int64_t>(spent.tv_sec) * 1000000000 + spent.tv_nsec;
    }
#endif
    return reading;
}

/** The interrupts one core took so far, by name; empty when the file or the core column is missing. */
inline void core_interrupts(int cpu, CoreReading& reading) {
    if (cpu < 0) {
        return;
    }
    std::FILE* file = std::fopen("/proc/interrupts", "r");
    if (file == nullptr) {
        return;
    }
    char line[16384];
    int column = -1;
    if (std::fgets(line, sizeof line, file) != nullptr) {
        char* save = nullptr;
        int index = 0;
        for (char* token = strtok_r(line, " \t\n", &save); token != nullptr;
             token = strtok_r(nullptr, " \t\n", &save), ++index) {
            if (std::strncmp(token, "CPU", 3) == 0 && std::atoi(token + 3) == cpu) {
                column = index;
            }
        }
    }
    while (column >= 0 && std::fgets(line, sizeof line, file) != nullptr) {
        char* save = nullptr;
        const char* name = strtok_r(line, " \t\n", &save);
        if (name == nullptr) {
            continue;
        }
        int64_t value = 0;
        bool found = false;
        for (int index = 0; index <= column; ++index) {
            const char* token = strtok_r(nullptr, " \t\n", &save);
            if (token == nullptr || std::isdigit(static_cast<unsigned char>(token[0])) == 0) {
                break;  // a line with one value for all cores (ERR, MIS) has no column of its own
            }
            if (index == column) {
                value = static_cast<int64_t>(std::strtoull(token, nullptr, 10));
                found = true;
            }
        }
        if (!found) {
            continue;
        }
        const size_t length = std::strlen(name);
        const std::string key = std::isdigit(static_cast<unsigned char>(name[0])) != 0
                                    ? std::string("irq.dev")
                                    : "irq." + std::string(name, length > 0u && name[length - 1u] == ':' ? length - 1u
                                                                                                           : length);
        reading[key] += value;
    }
    std::fclose(file);
}

/** The core the calling thread runs on, its faults and switches so far and the interrupts of that core. */
inline CoreReading core_reading() {
    CoreReading reading;
#if defined(__linux__)
    const int cpu = sched_getcpu();
    reading["cpu"] = cpu;
    rusage usage{};
    if (getrusage(RUSAGE_THREAD, &usage) == 0) {
        reading["minflt"] = usage.ru_minflt;
        reading["majflt"] = usage.ru_majflt;
        reading["nvcsw"] = usage.ru_nvcsw;
        reading["nivcsw"] = usage.ru_nivcsw;
    }
    core_interrupts(cpu, reading);
#endif
    return reading;
}

/**
 * One line `<label> cpu_from=.. cpu_to=.. minflt=.. majflt=.. nvcsw=.. nivcsw=.. irqs: <name>=<count> ...`: the
 * difference between `from` and a reading taken now. The interrupts stand only when the thread stayed on its core,
 * otherwise the line says moved; "none" when nothing landed.
 */
inline std::string core_landed_line(const char* label, const CoreReading& from) {
    const CoreReading to = core_reading();
    auto value = [](const CoreReading& reading, const char* name) -> int64_t {
        const auto found = reading.find(name);
        return found != reading.end() ? found->second : -1;
    };
    const int64_t cpu_from = value(from, "cpu");
    const int64_t cpu_to = value(to, "cpu");
    std::string line = std::string(label) + " cpu_from=" + std::to_string(cpu_from) + " cpu_to=" + std::to_string(cpu_to);
    for (const char* name : {"minflt", "majflt", "nvcsw", "nivcsw"}) {
        line += std::string(" ") + name + "=" + std::to_string(value(to, name) - value(from, name));
    }
    std::string landed;
    for (const auto& [name, count] : to) {
        if (name.rfind("irq.", 0) != 0) {
            continue;
        }
        const auto before = from.find(name);
        const int64_t was = before != from.end() ? before->second : 0;
        if (count > was) {
            landed += " " + name.substr(4) + "=" + std::to_string(count - was);
        }
    }
    line += " irqs:";
    line += cpu_from != cpu_to ? " moved" : (landed.empty() ? " none" : landed);
    return line;
}

}  // namespace ase::adp::godot::test
