/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW WEATHER HOLD
 *
 * @file        godot_vivarium_weather_hold.cpp
 * @brief       VivariumView - the weather hold of the debug mode: the request of a case and the note of its answer
 * @description A WEATHER JUMP (debug.jumps[].weather, B2155) names a hold case by its word: clear, cloudy, overcast,
 *              rain_light, rain_heavy, snow, fog_thin, fog_dense, blizzard or ice. Its code is the value of
 *              ase-pl-sky's record of that name on the hold port (SkyHostWthrHoldExptSystem, VivariumWeatherView::holds);
 *              the view keeps no list of its own. The request goes through seek_weather with a request number of
 *              this run and the code only: what air holds the case and what weather it gives is ase-atmosphere's.
 *              The clock is not moved, so no jump runs and no jump screen rises.
 *
 *              THE ANSWER IS ase-atmosphere's: ase-pl-sky files the request number it took last and the code of that
 *              case on the current weather record (held_seq, held_kind of SkyHostWthrExptSystem). Once held_seq
 *              comes back with the number sent, the view notes "weather held case=<case>" once, the case named by
 *              the code on the hold port, and the number goes back to 0 - once per hold, never per frame, never on
 *              the write. The window test (weather_visible_test.gd, T0661) waits for that line before its pictures.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_071
 * @category    time/period/cycle
 * @usecase     usecase:5606 - observe the sky
 * @actor       Sky Watch Guide (SKYWATGUI)
 * @created     2026-12-06
 * @modified    2026-12-06
 * @version     00.00.22.00027 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/port/clock/types.hpp>
#include <ase/kernel/kernel_types_port.hpp>

#include <string>

namespace ase::adp::godot {

void VivariumView::ask_weather_hold(const VivariumDebugJump& jump) {
    const VivariumClockView& clock = resources_.get_clock();
    const VivariumWeatherView& weather = resources_.get_weather();
    const ::godot::CharString word = jump.weather.utf8();
    double code = GODOT_HOUR_NONE;
    bool named = false;
    for (const VivariumWeatherHoldView& hold : weather.holds) {
        if (hold.name == word.get_data()) {
            code = hold.code;
            named = true;
        }
    }
    const ::godot::String case_words = "case=" + jump.weather + " code=" + ::godot::String::num(code, 0);
    // A word the hold port does not name, or a port that filed no case yet, sends nothing and says which.
    if (!named) {
        note("debug weather hold " + case_words + " seq=0 result=" +
             (weather.holds.empty() ? "unmeasured" : "unnamed"));
        return;
    }
    VivariumJump hold_seq;
    if (!take_seq(hold_seq)) {
        note("debug weather hold " + case_words + " seq=0 result=" +
             (clock.seek_bounds_known ? "seq_spent" : "bounds_unknown"));
        return;
    }
    const ase::kernel::HostStatus status = resources_.seek_weather(hold_seq.seq, code);
    note("debug weather hold " + case_words + " seq=" + ::godot::String::num(hold_seq.seq, 0) +
         " result=" + GodotHostResourceManager::status_name(status));
    // The number waits for ase-atmosphere's answer (note_weather_held); a refused write waits for none.
    hud_state_.hud_weather_hold_seq_ = status == ase::kernel::HostStatusOk ? hold_seq.seq : 0.0;
}

void VivariumView::note_weather_held(const VivariumWeatherView& weather) {
    // Read every frame from bridge_weather: only the number of the hold last sent is answered, and only once.
    if (hud_state_.hud_weather_hold_seq_ <= 0.0 || weather.held_seq != hud_state_.hud_weather_hold_seq_) {
        return;
    }
    std::string held_case = "unnamed";
    for (const VivariumWeatherHoldView& hold : weather.holds) {
        if (hold.code == weather.held_kind) {
            held_case = hold.name;
        }
    }
    note(::godot::String("weather held case=") + held_case.c_str() + " seq=" +
         ::godot::String::num(weather.held_seq, 0) + " code=" + ::godot::String::num(weather.held_kind, 0));
    hud_state_.hud_weather_hold_seq_ = 0.0;
}

}  // namespace ase::adp::godot
