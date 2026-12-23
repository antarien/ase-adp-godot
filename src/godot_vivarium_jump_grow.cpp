/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HEIGHT JUMP AND WINTER LEG
 *
 * @file        godot_vivarium_jump_grow.cpp
 * @brief       VivariumView - the debug jump to a picture height of the selected patch, and the winter leg of a stage
 *              jump
 * @description Operator order of 2026-12-09 14:16 (PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN section 12, row "Bilder",
 *              register F1958): the time lapse of the birch needs the picture points birch at about 0.8 m and birch at
 *              about 3 m, and the grown tree in winter.
 *
 *              THE HEIGHT JUMP (debug.jumps[].height, the word young or half) lands on the game hour ase-phytomer
 *              answered for the picture height of the selected patch: ase-pl-flora files the answer on the forecast
 *              record (young_at_h, half_at_h), and the jump sends it once through the seek port like a stage jump
 *              (VivariumView::seek_jump); ase-time judges whether it lies ahead. While no answer stands the jump
 *              searches on by one game day of ase-time, up to debug.stage_hops times, as the stage jump does (B2372).
 *              The view computes no growth and holds no metres: the heights are ase-plant's constants, the hours
 *              ase-phytomer's. THE LANDING (follow_height, called by follow_debug on ase-time's verdict) notes the shoot
 *              height ase-phytomer measured there (shoot_m of the patch record), so a picture point that misses its
 *              height stays visible as ase-phytomer's finding.
 *
 *              THE WINTER LEG (debug.jumps[].winter on a stage jump) goes on once the stage stands: one write through
 *              the date port (VivariumView::send_date) to the first TUMBRAE of the first LUNBREX of GLACIX that
 *              ase-calendar's season records carry, the hour of the clock kept; ase-calendar computes its game hour
 *              and ase-time sets its clock there. Its landing is the landing of a date jump (follow_debug).
 *
 *              The decisions are the pure functions height_jump_step and winter_leg_step
 *              (godot_vivarium_jump_grow_pure.cpp, host test ase-adp-godot-jumpgrow-test); this unit writes and notes.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066, DSGN_046
 * @category    time/period/cycle
 * @usecase     usecase:101120 - clock the growth cycle
 * @actor       Growth Clock Controller (GROWCLOCON)
 * @register    F1958
 * @created     2026-12-09
 * @modified    2026-12-09
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/adp/godot/hud/log/types.hpp>
#include <ase/adp/godot/jump/godot_vivarium_jump_grow_pure.hpp>
#include <ase/adp/godot/patch/types.hpp>
#include <ase/adp/godot/port/clock/types.hpp>
#include <ase/kernel/kernel_types_port.hpp>

#include <cmath>
#include <cstdint>

namespace ase::adp::godot {

using ase::kernel::HostStatus;

namespace {

/** The picture points as the jump reads them: the patch's copy, or every value unmeasured before its records stand. */
VivariumPictureView picture_or_unmeasured(const VivariumPictureView* picture) {
    if (picture != nullptr) {
        return *picture;
    }
    VivariumPictureView unmeasured;
    unmeasured.shoot_m = std::nan("");
    unmeasured.young_at_h = std::nan("");
    unmeasured.half_at_h = std::nan("");
    return unmeasured;
}

}  // namespace

void VivariumView::ask_height(const VivariumDebugJump& jump, VivariumJump& next) {
    const ::godot::String key_word = ::godot::String("height=") + jump.height_key;
    const VivariumPatchView* patch =
        selected_place_ == GODOT_NO_PLACE ? nullptr : resources_.get_patch_at(selected_place_);
    if (patch == nullptr) {
        note("debug jump " + key_word + " result=disabled");
        return;
    }
    const VivariumPictureView picture = picture_or_unmeasured(resources_.get_picture(patch->object_id));
    const HeightJumpStep step = height_jump_step(picture, jump.height_key, patch->dead, false, 0u, debug_.stage_hops);
    const ::godot::String words = key_word + ::godot::String(" due_h=") + ::godot::String::num(step.due_h, GODOT_LOG_DECIMALS) +
                                  " shoot_m=" + ::godot::String::num(picture.shoot_m, GODOT_LOG_DECIMALS) + " " +
                                  measure(selected_place_);
    next.height_key = jump.height_key;
    next.place = selected_place_;
    if (step.seek) {
        next.on_answer = true;
        (void)seek_jump(next, step.due_h, GODOT_SEEK_FORM_NONE, GODOT_SEEK_FORM_NONE, words);
        return;
    }
    const VivariumClockView& clock = resources_.get_clock();
    if (step.hop && clock.hours_per_day > 0.0) {
        // THE SEARCH ON (B2372): one game day of ase-time, and the answer made at the new time is read on the landing
        next.hops = 1u;
        (void)seek_jump(next, GODOT_SEEK_FORM_NONE, clock.hours_per_day, GODOT_SEEK_FORM_NONE,
                        words + ::godot::String(" searched_on hop=1"));
        return;
    }
    const char* result = step.reached ? "reached" : (step.dead ? "dead" : (step.short_of ? "short" : "unforecast"));
    note("debug jump " + words + " result=" + result);
}

bool VivariumView::follow_height(const ::godot::String& at_words) {
    VivariumJump& jump = debug_.jump;
    const VivariumPatchView* patch = resources_.get_patch_at(jump.place);
    if (patch == nullptr) {
        return true;  // the patch record follows in the next snapshot
    }
    const VivariumPictureView picture = picture_or_unmeasured(resources_.get_picture(patch->object_id));
    const HeightJumpStep step =
        height_jump_step(picture, jump.height_key, patch->dead, jump.on_answer, jump.hops, debug_.stage_hops);
    const ::godot::String words = ::godot::String("height=") + jump.height_key +
                                  " due_h=" + ::godot::String::num(step.due_h, GODOT_LOG_DECIMALS) +
                                  " shoot_m=" + ::godot::String::num(picture.shoot_m, GODOT_LOG_DECIMALS) +
                                  " hops=" + ::godot::String::num_uint64(jump.hops) + at_words + " " +
                                  measure(jump.place);
    const VivariumClockView& clock = resources_.get_clock();
    if (step.seek || (step.hop && clock.hours_per_day > 0.0)) {
        VivariumJump next;
        next.running = true;
        next.button = jump.button;
        next.asked_day = jump.asked_day;
        next.place = jump.place;
        next.height_key = jump.height_key;
        next.hops = step.hop ? jump.hops + 1u : jump.hops;
        next.on_answer = step.seek;
        const bool sought =
            step.seek ? seek_jump(next, step.due_h, GODOT_SEEK_FORM_NONE, GODOT_SEEK_FORM_NONE, words + ::godot::String(" searched_on"))
                      : seek_jump(next, GODOT_SEEK_FORM_NONE, clock.hours_per_day, GODOT_SEEK_FORM_NONE,
                                  words + ::godot::String(" searched_on hop=") + ::godot::String::num_uint64(next.hops));
        if (sought) {
            return true;
        }
    }
    const char* outcome = step.reached ? "reached"
                          : step.dead  ? "missed reason=dead"
                          : step.short_of ? "missed reason=short"
                                          : "missed";
    note(::godot::String("debug jump ") + outcome + " " + words);
    return false;
}

bool VivariumView::ask_winter(const ::godot::String& at_words) {
    VivariumJump& jump = debug_.jump;
    const VivariumClockView& clock = resources_.get_clock();
    const WinterLegStep leg = winter_leg_step(clock);
    const ::godot::String stage_word = "winter stage=" + ::godot::String::num_uint64(jump.stage);
    if (!leg.known || leg.standing) {
        // A clock that stands in GLACIX already keeps its landing; without the season records the leg cannot go
        note("debug jump " + stage_word + " result=" + (leg.known ? "standing" : "unmeasured") + at_words);
        return false;
    }
    jump.winter = false;
    jump.running = true;
    jump.entry = false;
    jump.ahead = true;
    jump.target_year = leg.year;
    jump.target_month = leg.month;
    jump.target_month_day = GODOT_DATE_FIRST;
    jump.target_hour = clock.hour;
    const HostStatus status = send_date(clock);
    note("debug jump " + stage_word + " target_year=" + ::godot::String::num(leg.year, 0) +
         " target_month=" + ::godot::String::num(leg.month, 0) +
         " result=" + GodotHostResourceManager::status_name(status) + at_words);
    if (status != ase::kernel::HostStatusOk) {
        return false;
    }
    raise_jump_screen();
    return true;
}

}  // namespace ase::adp::godot
