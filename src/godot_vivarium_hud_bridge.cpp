/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD BRIDGE
 *
 * @file        godot_vivarium_hud_bridge.cpp
 * @brief       VivariumView - the values the bridge writes into the HUD's frame while a port carries no record yet
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD 06.5, design decision 2026-11-10: the HUD draws every element from
 *              its frame and never asks whether a port delivered. Where a port leaves a group of the frame empty,
 *              the bridge writes the value the accepted mockup shows (the hud_bridge_* tokens of SHA, theme.css
 *              --ase-hud-bridge-*, staged as res://config/design_tokens.json and read through UiTheme) and logs
 *              the gap once on its edge (open_gap) with the port field it reads first. Nothing of this
 *              stands in the picture; the reader on the port field stays, so the port's record takes over the
 *              moment it arrives.
 *
 *              BRIDGE GAPS (register carrier N0448): the clock bridge (godot_vivarium_hud_bridge_clock.cpp) carries
 *              N0460 the clock groups and N0459 the factor the clock runs at; their tokens are loaded here. The
 *              weather bridge (godot_vivarium_hud_bridge_weather.cpp, load_hud_bridge_weather and bridge_weather)
 *              carries N0449 the weather of sky.weather.v1 (ase-atmosphere, ase-pl-sky): the sky band's
 *              glyph, temperature and wind, the forecast strip's coming phases and the weather veil's kind and wind.
 *              N0454 the growth toward the next stage of flora.patch.v1 (growth_share) and, where the forecast port
 *              carries no due hour, the days to that stage, and the share of the year of the day the next stage is
 *              reached (the year ring's mark, flora.patch.v1 next_share). N0456 the loosened share of the soil
 *              (flora.patch.v1 loose). N0457 the tap and its vessel (flora.sap.v1). All three in hud_bridge_patch_*.
 *              N0452 the verdict on a move of a carried thing (flora.stow.v1 code), judged by the mockup's fits().
 *              N0461 the signs' thresholds and values (hud_bridge_sign_*, read by
 *              VivariumSignRules). N0450 the past events and their span (hud_bridge_trail_*, read by
 *              VivariumTrailBridge, godot_vivarium_hud_trail.cpp). The survival bridge
 *              (godot_vivarium_hud_bridge_survival.cpp, load_hud_bridge_survival) carries N0530 the body, the rest
 *              and the air of the figure, B0657 the fire cells and B0662 the smoke of the card. The hand bridge
 *              (godot_vivarium_hud_hand.cpp) carries N0454's preview after the pour, N0462 the internodes that may
 *              be cut (flora.scene.v1 cuttable) and N0463 the root zone and the roots in the cut (the patch
 *              record's root_m, the segments of flora.organ.root.v1 and the mockup's tree while that port is
 *              silent); the carry bridge (godot_vivarium_hud_carry.cpp) carries N0451 the carried
 *              things (flora.carry.v1).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-10
 * @modified    2026-12-03
 * @version     00.00.24.00026 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_config_read.hpp>
#include <ase/adp/godot/godot_vivarium_hud_bridge_read.hpp>
#include <ase/adp/godot/hud/gap/types.hpp>
#include <ase/adp/godot/hud/log/types.hpp>
#include <ase/adp/godot/patch/types.hpp>
#include <ase/adp/godot/port/clock/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/packed_string_array.hpp>

#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

/** The token `prefix<n>suffix` (n counted from 1) into `out`; false with the token's name in `failed`. */
bool read_nth(const UiTheme& theme, const std::string& prefix, uint32_t index, const char* suffix, double& out,
              std::string& failed) {
    const std::string token = prefix + std::to_string(index + 1) + suffix;
    if (!theme.measure(token, out)) {
        failed = token;
        return false;
    }
    return true;
}

/** `count` tokens `prefix<n>suffix` in their order; false with the missing token's name in `failed`. */
bool read_list(const UiTheme& theme, const char* prefix, const char* suffix, uint32_t count, std::vector<double>& out,
               std::string& failed) {
    out.clear();
    for (uint32_t index = 0; index < count; ++index) {
        double number = 0.0;
        if (!read_nth(theme, prefix, index, suffix, number, failed)) {
            return false;
        }
        out.push_back(number);
    }
    return true;
}

}  // namespace

bool VivariumView::load_hud_bridge(const UiTheme& theme) {
    // hud_bridge_clock_* of SHA (N0460): the date, the day, the phases and the seasons the mockup shows. No share
    // stands there; bridge_clock computes each by the mockup's rules from the hours and the date it ends up with.
    std::string failed;
    VivariumClockView& out = hud_state_.hud_bridge_clock_;
    out = VivariumClockView{};
    const char* const keys[] = {"hud_bridge_clock_year",           "hud_bridge_clock_month",
                                "hud_bridge_clock_month_day",      "hud_bridge_clock_year_day",
                                "hud_bridge_clock_hour",           "hud_bridge_clock_period",
                                "hud_bridge_clock_hours_per_day",  "hud_bridge_clock_days_per_month",
                                "hud_bridge_clock_months_per_year", "hud_bridge_clock_lun_share",
                                "hud_bridge_clock_sunrise_h",      "hud_bridge_clock_sunset_h",
                                "hud_bridge_clock_daylight_h",     "hud_bridge_clock_season"};
    double* const values[] = {&out.year,          &out.month,           &out.month_day, &out.year_day,
                              &out.hour,          &out.period,          &out.hours_per_day,
                              &out.days_per_month, &out.months_per_year, &out.lun_share, &out.sunrise_h,
                              &out.sunset_h,      &out.daylight_h,      &out.season};
    for (uint32_t index = 0; index < sizeof(keys) / sizeof(keys[0]); ++index) {
        if (!theme.measure(keys[index], *values[index])) {
            return fail_config(keys[index]);
        }
    }
    if (!(out.hours_per_day > 0.0) || !(out.days_per_month > 0.0) || !(out.months_per_year > 0.0)) {
        return fail_config("hud_bridge_clock_hours_per_day, _days_per_month, _months_per_year: above 0");
    }
    if (!(out.lun_share > 0.0) || out.lun_share > 1.0) {
        return fail_config("hud_bridge_clock_lun_share: a share of the year above 0, at most 1");
    }
    if (out.period < static_cast<double>(GODOT_PERIOD_FIRST) || out.period > static_cast<double>(GODOT_PERIOD_LAST)) {
        return fail_config("hud_bridge_clock_period: a GODOT_PERIOD_*");
    }
    if (!read_list(theme, "hud_bridge_clock_phase_", "_start_h", GODOT_DAY_PHASES, out.phase_start_h, failed) ||
        !read_list(theme, "hud_bridge_clock_season_", "_start_lun", GODOT_YEAR_SEASONS, out.season_start_lun,
                   failed) ||
        !read_list(theme, "hud_bridge_clock_season_", "_light_h", GODOT_YEAR_SEASONS, out.season_light_h, failed)) {
        return fail_config(failed.c_str());
    }
    if (out.season < 0.0 || out.season >= static_cast<double>(GODOT_YEAR_SEASONS)) {
        return fail_config("hud_bridge_clock_season: a season 0 .. GODOT_YEAR_SEASONS - 1");
    }
    // The readings name the season by its word (bridge_signs): every season of the year carries one.
    std::vector<HudRun> season_runs;
    for (uint32_t season = 0; season < GODOT_YEAR_SEASONS; ++season) {
        if (!theme.words("seasons." + std::to_string(season), season_runs)) {
            return fail_config("texts.hud.seasons.<season>: a word for every season");
        }
    }

    // hud_bridge_weather_* and hud_bridge_forecast_<n>_* of SHA (N0449), read by the weather bridge.
    if (!load_hud_bridge_weather(theme)) {
        return false;
    }
    // THE PERCEPTION OF THE STAGE (modes.perception, usecase:101440 grow the interface with skills): the mockup
    // switches its depth from the same panel (rPerc I, II, III); the number after the argument stands in for
    // hud.perception.start until flora.skill.v1 files a level, and one outside hud.perception.levels refuses the
    // configuration.
    const ::godot::PackedStringArray launch = ::godot::OS::get_singleton()->get_cmdline_user_args();
    hud_state_.hud_bridge_level_ = hud_state_.hud_.level_start();
    const int64_t leveled = modes_.perception_argument.is_empty() ? -1 : launch.find(modes_.perception_argument);
    if (leveled >= 0) {
        const bool given = leveled + 1 < launch.size() && launch[leveled + 1].is_valid_int();
        const int64_t asked = given ? launch[leveled + 1].to_int() : 0;
        bool known = false;
        for (const uint32_t level : theme.spec().levels) {
            known = known || static_cast<int64_t>(level) == asked;
        }
        if (!known) {
            return fail_config("modes.perception: one of hud.perception.levels after the argument");
        }
        hud_state_.hud_bridge_level_ = static_cast<uint32_t>(asked);
        note("stage perception " + launch[leveled + 1]);
    }

    // hud_bridge_patch_* of SHA (N0454, N0456, N0457): the growth, the loose soil and the tap the mockup shows.
    double running = 0.0;
    if (!read_bridge_in(theme, "hud_bridge_patch_growth_share", 0.0, 1.0, hud_state_.hud_bridge_growth_, failed) ||
        !read_bridge_in(theme, "hud_bridge_patch_loose_share", 0.0, 1.0, hud_state_.hud_bridge_loose_, failed) ||
        !read_bridge_in(theme, "hud_bridge_patch_sap_running", 0.0, 1.0, running, failed)) {
        return fail_config((failed + ": a share 0..1").c_str());
    }
    if (!(running == 0.0 || running == 1.0)) {
        return fail_config("hud_bridge_patch_sap_running: 0 or 1");
    }
    hud_state_.hud_bridge_sap_running_ = running == 1.0;
    if (!theme.measure("hud_bridge_patch_grow_per_hour", hud_state_.hud_bridge_grow_per_hour_) ||
        !(hud_state_.hud_bridge_grow_per_hour_ > 0.0)) {
        return fail_config("hud_bridge_patch_grow_per_hour: above 0");
    }
    if (!theme.measure("hud_bridge_patch_sap_l", hud_state_.hud_bridge_sap_l_) || hud_state_.hud_bridge_sap_l_ < 0.0) {
        return fail_config("hud_bridge_patch_sap_l: from 0");
    }
    if (!theme.measure("hud_bridge_patch_sap_cap_l", hud_state_.hud_bridge_sap_cap_l_) || !(hud_state_.hud_bridge_sap_cap_l_ > 0.0)) {
        return fail_config("hud_bridge_patch_sap_cap_l: above 0");
    }
    if (!read_bridge_in(theme, "hud_bridge_patch_next_share", 0.0, 1.0, hud_state_.hud_bridge_next_share_, failed)) {
        return fail_config("hud_bridge_patch_next_share: a share 0..1");
    }

    // hud_bridge_pace_factor of SHA (N0459): the factor the mockup's clock runs at before any is asked.
    if (!theme.measure("hud_bridge_pace_factor", hud_state_.hud_bridge_pace_factor_) || !(hud_state_.hud_bridge_pace_factor_ > 0.0)) {
        return fail_config("hud_bridge_pace_factor: above 0");
    }

    // hud_bridge_sign_* of SHA (N0461): the thresholds and values of the mockup's signs() (VivariumSignRules).
    if (!hud_state_.hud_sign_rules_.load(theme, failed)) {
        return fail_config(failed.c_str());
    }

    // hud_bridge_trail_* of SHA (N0450): the span and the events of the mockup's S.log (VivariumTrailBridge).
    if (!hud_state_.hud_trail_.load(theme, failed)) {
        return fail_config(failed.c_str());
    }

    // hud_bridge_arc_* of SHA (N0448): the mockup's shares of now and next event while the arc ports are silent.
    if (!hud_state_.hud_arc_.load(theme, failed)) {
        return fail_config(failed.c_str());
    }

    // hud_bridge_survival_* of SHA (N0530, B0657), read by the survival bridge.
    if (!load_hud_bridge_survival(theme)) {
        return false;
    }

    // hud_bridge_mark_* of SHA: the threshold and the state of the mockup's TOOLS[].ok().
    double uncut = 0.0;
    if (!read_bridge_in(theme, "hud_bridge_mark_soil_full_rel", 0.0, 1.0, hud_state_.hud_bridge_soil_full_, failed) ||
        !read_bridge_in(theme, "hud_bridge_mark_branch_uncut", 0.0, 1.0, uncut, failed) ||
        !(uncut == 0.0 || uncut == 1.0)) {
        return fail_config("hud_bridge_mark_soil_full_rel: a share 0..1, hud_bridge_mark_branch_uncut: 0 or 1");
    }
    hud_state_.hud_bridge_branch_uncut_ = uncut == 1.0;
    return true;
}

void VivariumView::bridge_patch(FocusClusterFrame& focus, const VivariumPatchView* patch,
                                const VivariumClockView& clock, YearRingFrame& year) {
    // THE EDGE OF THE BRIDGE FOR N0454: flora.patch.v1 carries no growth toward the next stage yet, so the ring's
    // arc and number stand on the mockup's share (hud_bridge_patch_growth_share), the gap logged once with the
    // port field named.
    open_gap(GODOT_HUD_GAP_PATCH, "flora.patch.v1.growth_share");
    focus.growth_share = hud_state_.hud_bridge_growth_;

    // EXT_2 row 12: the stage dot takes the shade the scene paints the leaves from, by the same season
    // (LeafSeason::frame_of): the clock's where its day is known, else the bridge's stand-in (N0460)
    std::string leaf_failed;
    if (!hud_state_.hud_leaf_season_.shade(LeafSeason::frame_of(clock, hud_state_.hud_bridge_clock_), focus.leaf,
                                           leaf_failed)) {
        fail_hud("leaf season " + leaf_failed);
    }

    // The days to the next stage stand on ase-plant's forecast where the forecast port carries one (grow_at_h for
    // CRESCENDO, mtur_at_h for MADURA, an absolute game hour, NaN unmeasured); otherwise they are the mockup's
    // daysToNext(): the way left over the growth of a day.
    const uint32_t stage = patch != nullptr && patch->stage != GODOT_CODE_UNKNOWN ? patch->stage : 0u;
    const uint32_t next = stage + 1u;
    focus.next_due = next < GODOT_STAGE_COUNT && !(patch != nullptr && patch->dead);
    const double hours =
        clock.known && clock.hours_per_day > 0.0 ? clock.hours_per_day : hud_state_.hud_bridge_clock_.hours_per_day;
    // The forecast of the next position, by the key of the stage record it is read under (usecase:101635, D2455).
    const double due_h = patch != nullptr ? resources_.stage_due_h(*patch, static_cast<uint8_t>(next)) : GODOT_HOUR_NONE;
    // A stage the growth time of this individual ends before (PLT_GROW_SHRT_D, register D2676) has no hour; ase-plant
    // reports it unreachable with the growing days it lacks, and that is an answer of the port, never a gap.
    const double short_d = patch != nullptr ? resources_.stage_short_d(*patch, static_cast<uint8_t>(next)) : std::nan("");
    focus.next_unreachable = false;
    if (due_h >= 0.0 && clock.known && hours > 0.0) {
        const double now_h = clock.day * hours + clock.hour;
        focus.next_days = ase::math::max(0.0, (due_h - now_h) / hours);
        close_gap(GODOT_HUD_GAP_PATCH, "forecast.due_h");
        close_gap(GODOT_HUD_GAP_PATCH, "forecast.unreachable");
    } else if (std::isfinite(short_d) && short_d > 0.0) {
        focus.next_unreachable = true;
        focus.next_days = short_d;
        close_gap(GODOT_HUD_GAP_PATCH, "forecast.due_h");
        // The edge of an unreachable stage is logged once, as a gap of its own the reachable forecast closes again.
        open_gap(GODOT_HUD_GAP_PATCH, "forecast.unreachable");
    } else {
        // ase-plant: PLT_GROW_AT_H and PLT_MTUR_AT_H of the forecast port; Broto carries none.
        open_gap(GODOT_HUD_GAP_PATCH, "forecast.due_h");
        focus.next_days = (1.0 - focus.growth_share) / (hud_state_.hud_bridge_grow_per_hour_ * hours);
    }
    // THE HOUR OF EVERY STAGE A JUMP LANDS ON (register B1177): a stage jump reads stage_due_h(patch, jump.stage)
    // (godot_vivarium_jump.cpp), the gap above names only stage + 1. A seedling before its shoot carries only the
    // mature hour (FloraHubStndSyncSystem STEP 5), so run 20261130-052349 held forecast.due_h open at stage=1 while
    // the Madura hour stood. Each later stage names its own edge, forecast.stage<N>.due_h, read by the same
    // stage_due_h the jump reads, so the log says when the hour of the stage a jump lands on stands.
    if (patch != nullptr && !patch->dead) {
        for (uint32_t position = next; position < GODOT_STAGE_COUNT; ++position) {
            const std::string act = "forecast.stage" + std::to_string(position) + ".due_h";
            if (resources_.stage_due_h(*patch, static_cast<uint8_t>(position)) >= 0.0) {
                close_gap(GODOT_HUD_GAP_PATCH, act.c_str());
            } else {
                open_gap(GODOT_HUD_GAP_PATCH, act.c_str());
            }
        }
    }
    // The next stage's mark on the year ring: the stage after this one and the share of the year of the day it is
    // reached, as ase-calendar places it; flora.patch.v1 files no such share yet, so it is the mockup's
    // (hud_bridge_patch_next_share), the gap logged once with the port field named.
    year.next_due = focus.next_due;
    year.next_stage = next;
    open_gap(GODOT_HUD_GAP_PATCH, "flora.patch.v1.next_share");
    year.next_share = hud_state_.hud_bridge_next_share_;

    // N0456: the loosened share of the soil comes from terrain.loose.v1, the looseness raster ase-terrain keeps per
    // cell of its soil layer, how far CAUSA_ASE_GIS LYR_LITHO_COMPACTION lies below the share of undisturbed
    // topsoil, (start - share) / start, 0 on untouched ground and never the complement 1 - share, once it is offered
    // (GodotHostResourceManager::read_loose); the patch asks the cell under its centre (loose_at), never a mean of its
    // own. Before the raster stands, the loose bridge keeps it point by point: rain settles it over the game hours
    // (m.html 1030), the patch reads the mean within its reach (patchLoose, m.html 372); before the patch's centre is
    // known the start share stands, and the gap is logged once on its edge.
    const double owner_loose = patch != nullptr ? resources_.loose_at(patch->x, patch->z) : std::nan("");
    if (std::isfinite(owner_loose)) {
        close_gap(GODOT_HUD_GAP_LOOSE, "terrain.loose.v1(loose_share)");
        focus.loose_share = owner_loose;
    } else {
        open_gap(GODOT_HUD_GAP_LOOSE, "terrain.loose.v1(loose_share)");
        if (clock.known && hours > 0.0) {
            hud_state_.hud_loose_.settle(clock.day * hours + clock.hour, hud_state_.hud_bridge_weather_);
        }
        focus.loose_share = patch != nullptr ? hud_state_.hud_loose_.share(patch->x, patch->z) : hud_state_.hud_bridge_loose_;
    }

    // N0457: the tap and its vessel come from flora.sap.v1 (running, held_l, cap_l) once ase-pl-flora files its record
    // (GodotHostResourceManager::read_sap); the port's state then replaces the bridge's every frame, so the tap hole,
    // the signs and the hand read the owner's vessel. Before it stands, the tap of SHA (hud_bridge_patch_sap_*) is the
    // state and the gap is logged once on its edge.
    const VivariumSapView& sap = resources_.get_sap();
    if (sap.known) {
        close_gap(GODOT_HUD_GAP_SAP, "flora.sap.v1(running,held_l,cap_l)");
        // THE FULL VESSEL IS AN EDGE of the owner's litres: the first snapshot at or over the capacity of a running
        // tap toasts 'COCHO CHEIO' once, as the bridge's flow does before the port stands.
        const bool filled = sap.running && hud_state_.hud_bridge_sap_l_ < sap.cap_l && sap.held_l >= sap.cap_l;
        if (filled) {
            note("hud sap full: l=" + ::godot::String::num(sap.held_l, GODOT_LOG_DECIMALS) + " port=flora.sap.v1");
            std::string failed;
            if (!hud_state_.hud_.toast(VivariumHud::TOAST_VESSEL_FULL, {}, VivariumHud::COLOUR_SAP, failed)) {
                fail_hud(failed);
            }
        }
        hud_state_.hud_bridge_sap_running_ = sap.running;
        hud_state_.hud_bridge_sap_l_ = sap.held_l;
        hud_state_.hud_bridge_sap_cap_l_ = sap.cap_l;
    } else {
        open_gap(GODOT_HUD_GAP_SAP, "flora.sap.v1(running,held_l,cap_l)");
    }
    focus.sap_running = hud_state_.hud_bridge_sap_running_;
    focus.sap_l = hud_state_.hud_bridge_sap_l_;
    focus.sap_cap_l = hud_state_.hud_bridge_sap_cap_l_;
}

void VivariumView::bridge_stow(DragLayerFrame& drag) {
    // THE EDGE OF THE BRIDGE FOR N0452: flora.stow.v1 files no verdict on a move yet, so the bridge judges the dragged
    // thing at the place the drag stands over by the mockup's fits() (VivariumCarryBridge::answer) and the layer takes
    // it as the port's last word (field stow.code). The layer matches key, place and rack itself, so a verdict for a
    // place the finger already left is never applied.
    drag.answer = nullptr;
    const DragLayer& dragging = hud_state_.hud_.drag();
    if (!dragging.moved() || dragging.target().place == nullptr) {
        return;
    }
    open_gap(GODOT_HUD_GAP_STOW, "flora.stow.v1.code");
    if (hud_state_.hud_carry_.answer(dragging.thing().key, dragging.target().place, dragging.target().rack, hud_state_.hud_stow_)) {
        drag.answer = &hud_state_.hud_stow_;
    }
}

void VivariumView::bridge_skill(HudGameState& game) {
    // THE PERCEPTION STAGE OF THE LED FIGURE (N0453, PLAN_ASE_VIVARIUM_RSM_HUD_EXT Z1): ase-skill computes the stage
    // from the plateau of the figure's agriculture row and ase-pl-flora lays it on flora.skill.v1, one record per
    // figure; the resolver opens the skills by the level of the figure this seat leads and computes nothing. Until
    // that figure has a record (no figure led, no host, or no agriculture row yet), the level is the start level SHA
    // states (hud.perception.start, VivariumHud::level_start) or the level the launch names (modes.perception,
    // load_hud_bridge), and the gap stays open.
    const VivariumSkillLevelView* seen = nullptr;
    if (figure_state_.figure_controls_.led_known) {
        for (const VivariumSkillLevelView& candidate : resources_.get_skill_levels()) {
            if (candidate.object_id == figure_state_.figure_controls_.led) {
                seen = &candidate;
                break;
            }
        }
    }
    if (seen == nullptr) {
        open_gap(VivariumHud::GAP_SKILL, "flora.skill.v1.level");
        game.level = hud_state_.hud_bridge_level_;
        return;
    }
    close_gap(VivariumHud::GAP_SKILL, "flora.skill.v1.level");
    game.level = static_cast<uint32_t>(seen->level);
}

void VivariumView::bridge_trail(TrailViewFrame& trail, YearRingFrame& year) {
    // THE EDGE OF THE BRIDGE FOR N0450: flora.trail.v1 files no past event yet, so the trail on arrival and the ring's
    // dots are the mockup's S.log, each at the share of the year SHA states for it (hud_bridge_trail_*, read by
    // VivariumTrailBridge). The log lines name every field of the record the reader takes, per event and for the span.
    open_gap(GODOT_HUD_GAP_TRAIL, "flora.trail.v1.events(kind,tone,lun,tum,year_share,values,case_id,sign,alert)");
    open_gap(GODOT_HUD_GAP_TRAIL, "flora.trail.v1.span(days,lun,from,to)");
    hud_state_.hud_trail_.trail(trail);
    hud_state_.hud_trail_.ring(year);
}

}  // namespace ase::adp::godot
