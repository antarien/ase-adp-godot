#pragma once

/**
 * ASE ADAPTER TESTS - WHERE A STEP OF THE EMBEDDED HOST SPENDS ITS TIME
 *
 * @file        test_godot_acceptance_sample.hpp
 * @design      DSGN_066
 * @brief       step_sample_begin and step_sample_end: the code places a run of steps was met at, one per millisecond
 * @description The lines of App::run_schedule name the sixteen costliest systems of a pass; a step beyond its bound
 *              spends more than half of its time in the some two thousand systems behind them, which no line names
 *              (AC-AVT-ADP-GODOT-0004, 2026-12-11 11:28: 13 of 38 ms named). The timer of the process's own CPU time
 *              interrupts whatever thread runs once per millisecond of it and notes the code address it stood at; at
 *              the end one line of the program's output carries the addresses, relative to the start of the program,
 *              with how often each was met. addr2line over the program file names them.
 *
 *              A measurement only: the handler writes one word into a table laid before it and takes no lock, so it
 *              changes no step it meets. On a platform whose register context it does not know it notes nothing.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00001 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <array>
#include <atomic>
#include <csignal>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <map>
#include <string>
#include <utility>

#if defined(__linux__) && defined(__x86_64__)
#include <dlfcn.h>
#include <execinfo.h>
#include <link.h>
#include <sys/time.h>
#include <ucontext.h>
#endif

namespace ase::adp::godot::test {

inline constexpr std::size_t SAMPLE_PLACES = 65536u;  // a minute of CPU time at one sample per millisecond
inline constexpr long SAMPLE_PERIOD_US = 1000;
inline constexpr std::uintptr_t SAMPLE_GRAIN = 16u;  // the bytes of code one named place covers
inline constexpr const char* SAMPLE_ENGINE = "ase_kernel_embedded";  // in the file name of the library that runs the systems
inline constexpr const char* SAMPLE_STAR = "libase_hub";  // in the file name of the hub, which every system asks

/** The table of the samples, laid before the first of them. */
inline std::array<std::atomic<std::uintptr_t>, SAMPLE_PLACES>& sample_table() {
    static std::array<std::atomic<std::uintptr_t>, SAMPLE_PLACES> table{};
    return table;
}

/**
 * The calls each sample stood in, the innermost first. A library as the hub is met in under every system that asks it:
 * only the calls name the system whose time it was.
 */
inline constexpr std::size_t SAMPLE_CALLS = 24u;  // calls noted of one sample, the two of the handler among them

using SampleCalls = std::array<void*, SAMPLE_CALLS>;

inline std::array<SampleCalls, SAMPLE_PLACES>& sample_calls() {
    static std::array<SampleCalls, SAMPLE_PLACES> calls{};
    return calls;
}

/** How many samples came since the last begin. */
inline std::atomic<std::size_t>& sample_count() {
    static std::atomic<std::size_t> count{0u};
    return count;
}

#if defined(__linux__) && defined(__x86_64__)

inline void step_sample_note(int /*signal*/, siginfo_t* /*info*/, void* context) {
    const auto* place = static_cast<const ucontext_t*>(context);
    const std::size_t at = sample_count().fetch_add(1u, std::memory_order_relaxed);
    if (at < SAMPLE_PLACES) {
        sample_table()[at].store(static_cast<std::uintptr_t>(place->uc_mcontext.gregs[REG_RIP]),
                                 std::memory_order_relaxed);
        SampleCalls& calls = sample_calls()[at];
        const int noted = backtrace(calls.data(), static_cast<int>(SAMPLE_CALLS));
        for (std::size_t rest = noted > 0 ? static_cast<std::size_t>(noted) : 0u; rest < SAMPLE_CALLS; ++rest) {
            calls[rest] = nullptr;
        }
    }
}

/** Where `at` lies: the file of its library and the place in it, cut to SAMPLE_GRAIN. */
inline std::pair<std::string, std::uintptr_t> sample_place(std::uintptr_t at, std::uintptr_t base) {
    Dl_info place{};
    const bool known = dladdr(reinterpret_cast<const void*>(at), &place) != 0 && place.dli_fname != nullptr;
    const std::uintptr_t start = known ? reinterpret_cast<std::uintptr_t>(place.dli_fbase) : base;
    return {known ? place.dli_fname : "program", at >= start ? (at - start) / SAMPLE_GRAIN * SAMPLE_GRAIN : 0u};
}

/**
 * The call of the system a sample stood in: the outermost one before the calls of the engine that runs the systems. The
 * sample itself when the engine is the first.
 */
inline std::uintptr_t sample_system(std::size_t sample, std::uintptr_t at) {
    std::uintptr_t system = at;
    bool inside = false;  // behind the calls of the handler
    for (void* const call : sample_calls()[sample]) {
        const auto place = reinterpret_cast<std::uintptr_t>(call);
        inside = inside || place == at;
        if (call == nullptr || !inside) {
            continue;
        }
        Dl_info library{};
        const bool known = dladdr(call, &library) != 0 && library.dli_fname != nullptr;
        if (known && std::string(library.dli_fname).find(SAMPLE_ENGINE) != std::string::npos) {
            break;
        }
        system = place;
    }
    return system;
}

/** The call by which a sample came into its own library: the outermost one before the first call of another library. */
inline std::uintptr_t sample_entry(std::size_t sample, std::uintptr_t at) {
    std::uintptr_t entry = at;
    bool inside = false;  // behind the calls of the handler
    const std::string home = sample_place(at, 0u).first;
    for (void* const call : sample_calls()[sample]) {
        const auto place = reinterpret_cast<std::uintptr_t>(call);
        inside = inside || place == at;
        if (call == nullptr || !inside) {
            continue;
        }
        if (sample_place(place, 0u).first != home) {
            break;
        }
        entry = place;
    }
    return entry;
}

/** One line per library of `met`: how often a place of it was met, "<word>: <times> in <library> at <place>:<times> ...". */
inline void sample_print(const char* word, const std::map<std::string, std::map<std::uintptr_t, std::size_t>>& met) {
    for (const auto& [file, places] : met) {
        std::size_t times_all = 0u;
        for (const auto& [at, times] : places) {
            times_all += times;
        }
        std::printf("%s: %zu in %s at", word, times_all, file.c_str());
        for (const auto& [at, times] : places) {
            std::printf(" %zx:%zu", static_cast<std::size_t>(at), times);
        }
        std::printf("\n");
    }
}

inline int step_sample_base(dl_phdr_info* object, std::size_t /*size*/, void* base) {
    *static_cast<std::uintptr_t*>(base) = object->dlpi_addr;
    return 1;  // the first object is the program itself
}

/** Starts the samples of a run. */
inline void step_sample_begin() {
    (void)sample_table();
    SampleCalls first{};
    (void)backtrace(first.data(), static_cast<int>(SAMPLE_CALLS));  // loads what it needs before the first signal
    (void)sample_calls();
    sample_count().store(0u);
    struct sigaction action {};
    action.sa_sigaction = step_sample_note;
    action.sa_flags = SA_SIGINFO | SA_RESTART;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGPROF, &action, nullptr) != 0) {
        std::printf("step sample: the signal was refused\n");
        return;
    }
    itimerval every{};
    every.it_interval.tv_usec = SAMPLE_PERIOD_US;
    every.it_value.tv_usec = SAMPLE_PERIOD_US;
    if (setitimer(ITIMER_PROF, &every, nullptr) != 0) {
        std::printf("step sample: the timer was refused\n");
    }
}

/** Ends the samples of a run and writes the places it was met at into the output of the program. */
inline void step_sample_end() {
    const itimerval none{};
    (void)setitimer(ITIMER_PROF, &none, nullptr);
    std::uintptr_t base = 0u;
    (void)dl_iterate_phdr(step_sample_base, &base);
    const std::size_t came = sample_count().load();
    const std::size_t held = came < SAMPLE_PLACES ? came : SAMPLE_PLACES;
    // a library is loaded at a place of its own: its samples stand relative to it, under its file name
    std::map<std::string, std::map<std::uintptr_t, std::size_t>> met;
    std::map<std::string, std::map<std::uintptr_t, std::size_t>> under;  // the same samples under their systems
    std::map<std::string, std::map<std::uintptr_t, std::size_t>> asked;  // those inside the hub, under their systems
    std::map<std::string, std::map<std::uintptr_t, std::size_t>> doors;  // and by the function of the hub called
    for (std::size_t i = 0u; i < held; ++i) {
        const std::uintptr_t at = sample_table()[i].load(std::memory_order_relaxed);
        const auto [file, place] = sample_place(at, base);
        ++met[file][place];
        const auto [owner, call] = sample_place(sample_system(i, at), base);
        ++under[owner][call];
        if (file.find(SAMPLE_STAR) != std::string::npos) {
            ++asked[owner][call];
            const auto [star, door] = sample_place(sample_entry(i, at), base);
            ++doors[star][door];
        }
    }
    std::printf("step sample: %zu samples\n", came);
    sample_print("step sample", met);
    sample_print("step system", under);
    sample_print("step star", asked);
    sample_print("step door", doors);
    std::fflush(stdout);
}

#else

inline void step_sample_begin() {}
inline void step_sample_end() {}

#endif

}  // namespace ase::adp::godot::test
