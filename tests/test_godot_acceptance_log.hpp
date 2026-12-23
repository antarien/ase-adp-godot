#pragma once

/**
 * ASE ADAPTER TESTS - WHAT THE ENGINE LOG SAYS ABOUT A LATE STEP
 *
 * @file        test_godot_acceptance_log.hpp
 * @design      DSGN_066
 * @brief       tick_mark, late_units and late_causes: the lines of the host log that name what carried a late step
 * @description host_tick_budget (test_godot_acceptance_host.hpp) marks the measure line of every frame in the log of
 *              the run and reads the lines back after it. This header reads them:
 *                tick_mark    the mark of the measure line of one frame
 *                late_units   the detail of the last late step: the systems of the step and the units of its frame
 *                             and of the two before it (register T0715, F1987)
 *                late_causes  the causes of every late step of the judged window: the pass systems line of the engine
 *                             each late frame hands over, summed per system into the LateSystem rows and LateSteps of
 *                             the trace (operator 2026-12-17), which the verdict row carries to the judge
 *
 *              THE PASS SYSTEMS LINE. The engine writes "pass systems: <us> us over <n> system runs; costliest" and
 *              one entry per costly system, "<system>@<schedule>=<us>", with the wait reading "(window W cpu C
 *              off_core O blocked B preempted P faults F major_faults M)" where its thread was read
 *              (core/ase-ecs/src/app.cpp, every pass over PASS_SYSTEMS_NAMED_US, in Conclusion). The step a frame
 *              hands over is the last one the host's thread finished before the mark of the frame, so its line is the
 *              nearest pass systems line before the mark, past any mark of an earlier frame: the main thread writes
 *              its marks in a burst while the host's thread is still in a long step (budget run 2026-12-12 07:06, log
 *              ase-adp-godot-acceptance-test-1797069961.log: the marks of frames 56 to 60 in lines 22085 to 22089
 *              within 2 ms, 8 pass systems lines in the whole measured second, none between two marks). A line two
 *              frames share is one step and is summed once, at the first of them.
 *
 *              It holds no number of its own: every value comes from the log the run wrote. ONE TARGET, ONE SOURCE
 *              (cmake/adp_godot_acceptance.cmake): test_godot_acceptance.cpp includes the scenario header, and the
 *              scenario header includes this one.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-17
 * @modified    2026-12-17
 * @version     00.00.01.00001 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/tests/acceptance_measure.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

namespace host_acc = ase::tests::acceptance;

/**
 * `line` without the colour sequences of the host's logger (ESC [ ... m): the logger colours every number, so the
 * mark "frame=5 " never stands in the file as written (run of 2026-12-10 00:06, register T0715).
 */
inline std::string plain_line(const std::string& line) {
    std::string plain;
    plain.reserve(line.size());
    for (std::string::size_type i = 0u; i < line.size(); ++i) {
        if (line[i] == '\x1b' && i + 1u < line.size() && line[i + 1u] == '[') {
            const std::string::size_type end = line.find('m', i + 2u);
            if (end != std::string::npos) {
                i = end;
                continue;
            }
        }
        plain.push_back(line[i]);
    }
    return plain;
}

/** The mark of the measure line host_tick_budget has written for `frame`. */
inline std::string tick_mark(uint32_t frame) {
    return "acceptance tick frame=" + std::to_string(frame) + " ";
}

/**
 * The detail of a late step: advance() of frame i hands over the step finished before it, and the host ticks in steps
 * of 1/30 s while the frames come each frame_s, so a frame between two ticks writes a line without unit times (run of
 * 2026-12-10 00:06: frames 4 and 6 empty, frame 5 carried the tick). The lines of the late frame and of the two
 * before it stand in the detail.
 *
 * THE SYSTEMS OF THE STEP STAND BESIDE ITS UNITS. A unit time names the module, not the system that spent it: the budget
 * run of 2026-12-12 06:52 named ase-gis@Integration with 7417 us and ase-spatial@Reception with 5574 us in frame 59 and
 * no system, and the budget scope keeps no host log of the adapter, so the costly system of the late step could not be
 * named. Its line is found by the rule of THE PASS SYSTEMS LINE above.
 *
 * THE SYSTEMS STAND BEFORE THE UNITS. The verdict the hook shows cuts the detail after some hundred characters, and a
 * units line carries every storage of the registry: the budget run of 2026-12-16 06:26 wrote a detail of 7981
 * characters, and the cut fell inside the storages of frame 62, so "systems of the step" never reached the verdict
 * (register F1987). The systems of every frame are gathered first and the units after them.
 */
inline std::string late_units(const std::vector<std::string>& lines, uint32_t late_over) {
    static const std::string kPassSystems = "pass systems: ";
    std::string diag = "last step beyond the budget at frame " + std::to_string(late_over);
    std::string units;
    std::size_t named_line = lines.size();
    for (uint32_t f = late_over > 1u ? late_over - 2u : 0u; f <= late_over; ++f) {
        const std::string mark = tick_mark(f);
        for (std::size_t i = 0u; i < lines.size(); ++i) {
            const std::string plain = plain_line(lines[i]);
            const std::string::size_type at = plain.find(mark);
            if (at == std::string::npos) {
                continue;
            }
            units += " · units of frame " + std::to_string(f) + ": " + plain.substr(at + mark.size());
            for (std::size_t back = i; back-- > 0u;) {
                const std::string earlier = plain_line(lines[back]);
                const std::string::size_type pass = earlier.find(kPassSystems);
                if (pass == std::string::npos) {
                    continue;
                }
                if (back != named_line) {
                    diag += " · systems of the step frame " + std::to_string(f) + " handed over: " +
                            earlier.substr(pass + kPassSystems.size());
                    named_line = back;
                }
                break;
            }
        }
    }
    return diag + units;
}

/** The number at the start of `text` from `at` on, and `at` moved past it; 0 when no digit stands there. */
inline uint64_t number_at(const std::string& text, std::string::size_type& at) {
    uint64_t value = 0u;
    while (at < text.size() && text[at] >= '0' && text[at] <= '9') {
        value = value * 10u + static_cast<uint64_t>(text[at] - '0');
        ++at;
    }
    return value;
}

/**
 * Adds the wait reading of one system entry, the words "window W cpu C off_core O blocked B preempted P faults F
 * major_faults M" between its brackets, to `late`.
 */
inline void add_wait_reading(const std::string& reading, host_acc::LateSystem& late) {
    ++late.read;
    std::string::size_type word = 0u;
    while (word < reading.size()) {
        const std::string::size_type gap = reading.find(' ', word);
        if (gap == std::string::npos) {
            break;
        }
        const std::string key = reading.substr(word, gap - word);
        std::string::size_type digits = gap + 1u;
        const uint64_t value = number_at(reading, digits);
        late.window_us += key == "window" ? value : 0u;
        late.cpu_us += key == "cpu" ? value : 0u;
        late.off_core_us += key == "off_core" ? value : 0u;
        late.blocked += key == "blocked" ? value : 0u;
        late.preempted += key == "preempted" ? value : 0u;
        late.faults += key == "faults" ? value : 0u;
        if (key == "major_faults") {
            const int64_t before = late.major_faults == host_acc::MAJOR_FAULTS_UNREAD ? 0 : late.major_faults;
            late.major_faults = before + static_cast<int64_t>(value);
        }
        word = digits + 1u;
    }
}

/**
 * Adds the systems of one pass systems line to `systems` (key "system@schedule"): each entry after "costliest" by the
 * form of THE PASS SYSTEMS LINE above. Returns the time the entries name in all.
 */
inline uint64_t add_pass_systems(const std::string& line, std::map<std::string, host_acc::LateSystem>& systems) {
    static const std::string kCostliest = "costliest";
    std::string::size_type at = line.find(kCostliest);
    if (at == std::string::npos) {
        return 0u;
    }
    at += kCostliest.size();
    uint64_t named_us = 0u;
    while (at < line.size()) {
        while (at < line.size() && line[at] == ' ') {
            ++at;
        }
        const std::string::size_type sign = line.find('@', at);
        const std::string::size_type equals = sign == std::string::npos ? sign : line.find('=', sign);
        if (sign == std::string::npos || equals == std::string::npos || line.find(' ', at) < sign) {
            break;
        }
        const std::string system = line.substr(at, sign - at);
        const std::string schedule = line.substr(sign + 1u, equals - sign - 1u);
        at = equals + 1u;
        const uint64_t us = number_at(line, at);
        host_acc::LateSystem& late = systems[system + "@" + schedule];
        late.system = system;
        late.schedule = schedule;
        ++late.steps;
        late.sum_us += us;
        late.max_us = late.max_us > us ? late.max_us : us;
        named_us += us;
        if (at < line.size() && line[at] == '(') {
            const std::string::size_type close = line.find(')', at);
            const std::string::size_type length = close == std::string::npos ? std::string::npos : close - at - 1u;
            add_wait_reading(line.substr(at + 1u, length), late);
            at = close == std::string::npos ? line.size() : close + 1u;
        }
    }
    return named_us;
}

/**
 * The causes of the late steps `late` (frame indices, judged window only) laid into `trace`: for each late frame the
 * pass systems line its mark finds by the rule above; a line two late frames share is summed once and both count as
 * named. A frame whose mark or line the log does not hold counts as unnamed.
 */
inline void late_causes(const std::vector<std::string>& lines, const std::vector<uint32_t>& late, host_acc::Trace& trace) {
    static const std::string kPassSystems = "pass systems: ";
    static const std::string kMark = "acceptance tick frame=";
    std::vector<std::string> plain;
    plain.reserve(lines.size());
    std::map<uint32_t, std::size_t> marks;
    for (const std::string& line : lines) {
        plain.push_back(plain_line(line));
        const std::string::size_type at = plain.back().find(kMark);
        if (at != std::string::npos) {
            std::string::size_type digits = at + kMark.size();
            marks.emplace(static_cast<uint32_t>(number_at(plain.back(), digits)), plain.size() - 1u);
        }
    }
    std::map<std::string, host_acc::LateSystem> systems;
    std::size_t summed_line = plain.size();
    for (const uint32_t frame : late) {
        const auto mark = marks.find(frame);
        std::size_t found = plain.size();
        for (std::size_t back = mark == marks.end() ? 0u : mark->second; back-- > 0u;) {
            if (plain[back].find(kPassSystems) != std::string::npos) {
                found = back;
                break;
            }
        }
        if (found == plain.size()) {
            ++trace.late_steps.unnamed;
            continue;
        }
        ++trace.late_steps.named;
        if (found == summed_line) {
            continue;
        }
        summed_line = found;
        std::string::size_type at = plain[found].find(kPassSystems) + kPassSystems.size();
        trace.late_steps.pass_us += number_at(plain[found], at);
        trace.late_steps.named_us += add_pass_systems(plain[found], systems);
    }
    for (const auto& entry : systems) {
        trace.late_systems.push_back(entry.second);
    }
}

}  // namespace ase::adp::godot::test
