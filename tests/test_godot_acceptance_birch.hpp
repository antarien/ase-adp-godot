#pragma once

/**
 * ASE ADAPTER TESTS - THE BIRCH OF THE START WORLD, LOADED, POURED AND JUMPED THROUGH ITS FIVE PICTURES
 *
 * @file        test_godot_acceptance_birch.hpp
 * @design      DSGN_066
 * @brief       birch_stage_windows: the start world loaded, then the five birch pictures
 * @description AC-AVT-ADP-GODOT-0015. birch_world_loaded (test_godot_acceptance_world.hpp, the loading of the start
 *              world) holds the run as the start screen holds the window: the start
 *              screen hides the world until every unit is ready, so nobody acts under it, and neither does the
 *              scenario. The bound of the loading judges nothing: a world that still loads at its end leaves the trace
 *              of the scenario empty, and the verdict names the units it waited for.
 *
 *                birch_stage_windows  the five picture points of the birch on place 0 (debug_stage 0 to 3): seedling,
 *                                  young, half grown, grown in summer and in winter, each landed on by ONE jump of
 *                                  the clock to the time the growth chain or the calendar names for it, the workshop
 *                                  growing and baking the birch in that jump, never a day by day search and never
 *                                  paced to wall time; the picture of each baked phase lies beside the verdict
 *                                  (test_godot_acceptance_picture.hpp). Every point prints what its jump met, the
 *                                  soil water of the patch included, so a miss names the link of the chain it lacked
 *                                  (birch_point_lines, test_godot_acceptance_birch_line.hpp).
 *
 *              The run boots as the window boots (window_boot of test_godot_acceptance_world.hpp). Every number comes
 *              from the criterion; a parameter it does not name stops the scenario with an empty trace.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101635 - show the plant stage
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-12-11
 * @modified    2026-12-24
 * @version     00.00.01.00012 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_acceptance_birch_line.hpp"
#include "test_godot_acceptance_birch_pour.hpp"
#include "test_godot_acceptance_picture.hpp"
#include "test_godot_acceptance_world.hpp"
#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_host_organ_view_organ.hpp>
#include <ase/adp/godot/godot_patch_focus.hpp>
#include <ase/adp/godot/godot_plant_geometry.hpp>
#include <ase/adp/godot/jump/godot_vivarium_jump_grow_pure.hpp>
#include <ase/adp/godot/jump/types.hpp>
#include <ase/adp/godot/scene/types.hpp>
#include <ase/adp/godot/port/clock/types.hpp>
#include <ase/adp/godot/port/organ/class/types.hpp>

#include <ase/tests/acceptance_criterion.hpp>
#include <ase/tests/acceptance_measure.hpp>

#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

/** The names birch_stage_windows reads, every one required of the criterion. */
inline const std::vector<std::string>& window_params() {
    static const std::vector<std::string> names = {
        "seedling_max_m", "young_m", "young_low_m", "young_high_m", "half_m", "half_low_m", "half_high_m",
        "grown_min_m",    "years_min", "load_s",  "wall_s",      "water_mm",   "skip_point", "frame_s",
        "stage_hops",
        "camera_distance_m", "camera_height_m", "camera_look_m", "camera_fov_deg", "camera_heading_deg"};
    return names;
}

/**
 * The five picture points of the birch on place 0 over the start world (AC-AVT-ADP-GODOT-0015): ONE JUMP of the
 * clock lands on each point, at the time the growth chain or the calendar names for it (an event jump of
 * ase-calendar or a seek to a forecast hour), followed only until ase-time judged it and the host laid it, never
 * found by stepping and never paced to wall time; the summer and the winter take the season jumps of the calendar
 * that lie between. The height is the highest internode of the patch above its stem base, the leaves
 * the leaf organs of the patch, the seasons ase-calendar's own codes on the date record. window_miss is 0 for a
 * point that stands in its window and 1 otherwise (a point the run never reaches before wall_s too), and one
 * sample more is 1 when the five points lie less than years_min years apart or the run took longer than wall_s.
 * skip_point names a point the run leaves out (1 the seedling to 5 the winter birch, 0 none): the run does not stop
 * there but goes on to the next point and judges the left out window against the birch it finds there.
 * An empty trace when the host does not boot or the patch never stands.
 */
inline world_acc::Trace birch_stage_windows(const std::vector<world_acc::Param>& params) {
    world_acc::Trace trace;
    // EVERY STOP BEFORE THE FIRST PICTURE POINT NAMES ITS CAUSE: such a stop records no window_miss, and the verdict
    // reads only "the scenario recorded no signal" (run of 2026-12-12 18:16: no birch point line, the cause unseen)
    auto stop = [&](const char* cause) {
        std::printf("birch stop before the first point: %s\n", cause);
        start_diag()["birch_stage_windows" + std::to_string(world_acc::param_of(params, "skip_point"))] =
            std::string("birch stop before the first point: ") + cause;
        return trace;
    };
    for (const std::string& name : window_params()) {
        if (std::isnan(world_acc::param_of(params, name))) {
            return stop(name.c_str());
        }
    }
    auto value = [&](const char* name) { return static_cast<double>(world_acc::param_of(params, name)); };
    const double wall_s = value("wall_s");
    const double frame_s = value("frame_s");
    if (!(wall_s > 0.0) || !(frame_s > 0.0)) {
        return stop("wall_s or frame_s not above 0");
    }
    AdapterEnvironment& env = environment(window_boot);
    if (env.booted != ase::kernel::HostStatusOk) {
        return stop("the host did not boot");
    }
    GodotHostResourceManager& host = env.resources;
    std::string load_fault;
    if (!birch_world_loaded(host, frame_s, value("load_s"), load_fault)) {
        return stop(("the start world did not load: " + load_fault).c_str());
    }
    // wall_s runs from the end of the loading
    const auto deadline = std::chrono::steady_clock::now() +
                          std::chrono::duration_cast<std::chrono::steady_clock::duration>(
                              std::chrono::duration<double>(wall_s));
    auto in_time = [&]() { return std::chrono::steady_clock::now() < deadline; };
    // Wall seconds since the end of the loading, named on the start line per wait (run of 2026-12-15 00:49: the
    // start line read in_time=0, so the waits for the patch, the pour and the clock had spent all of wall_s before
    // the first point; the line says which of them took it)
    const auto loaded_at = std::chrono::steady_clock::now();
    auto since_load_s = [&]() {
        return std::chrono::duration<double>(std::chrono::steady_clock::now() - loaded_at).count();
    };
    // Frames of one physics step each, never paced to wall time, until the host laid what was filed
    uint64_t frames = 0u;
    auto frame = [&]() { return birch_frame(host, frame_s, frames); };
    auto settle = [&]() {
        bool ok = frame();
        while (ok && host.pending_seconds() > 0.0 && in_time()) {
            ok = frame();
        }
        return ok;
    };
    auto frames_run = [&]() { return frames; };
    while (host.get_patch_at(0u) == nullptr && in_time()) {
        if (!settle()) {
            return stop("a frame failed while the first patch was awaited");
        }
    }
    const VivariumPatchView* first = host.get_patch_at(0u);
    if (first == nullptr) {
        return stop("no patch stood within wall_s");
    }
    const uint32_t patch_id = first->object_id;
    const double patch_s = since_load_s();
    // THE OBSERVER OF THE START WORLD: the start screen aims the near view at the stem base of the first place and
    // hands the host the eye and the point it looks at (godot_vivarium_scene.cpp, resources_.view). Organs resolve
    // only where an observer stands (PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN S0), so the run hands the same view before
    // the pour, at the start zoom and widening, from the camera numbers of vivarium_start.json.
    ase::adp::godot::PlantSceneCamera camera;
    camera.distance_m = static_cast<float>(value("camera_distance_m"));
    camera.height_m = static_cast<float>(value("camera_height_m"));
    camera.look_m = static_cast<float>(value("camera_look_m"));
    camera.fov_deg = static_cast<float>(value("camera_fov_deg"));
    camera.heading_deg = static_cast<float>(value("camera_heading_deg"));
    if (!std::isfinite(first->x) || !std::isfinite(first->y) || !std::isfinite(first->z)) {
        return stop("the place of the first patch is not finite");
    }
    const ase::adp::godot::PlantOrigin origin{static_cast<float>(first->x), static_cast<float>(first->y + first->base_y),
                                              static_cast<float>(first->z)};
    const ase::adp::godot::PatchFocusAim aim = ase::adp::godot::patch_focus_aim(
        ase::adp::godot::patch_focus_widened(
            ase::adp::godot::patch_focus_zoomed(camera, ase::adp::godot::GODOT_ZOOM_START),
            ase::adp::godot::GODOT_VIEW_ANGLE_START),
        origin);
    if (host.view(aim.eye_x, aim.eye_y, aim.eye_z, aim.target_x, aim.target_y, aim.target_z) !=
            ase::kernel::HostStatusOk ||
        !settle()) {
        return stop("the host refused the view of the start screen");
    }
    // THE POUR (test_godot_acceptance_birch_pour.hpp): the soil record of the patch, the pour on it and the rise;
    // the seek bounds, the event codes and the stage occurrences of other patches can stand already
    const BirchPour pour = birch_pour(host, patch_id, value("water_mm"), settle, in_time, since_load_s, frames_run);
    if (pour.refused != nullptr) {
        // the soil wait names what stood at place 0 beside its cause (register B3845, 0015)
        if (!pour.stood.empty()) {
            std::printf("birch soil wait: %s\n", pour.stood.c_str());
        }
        return stop(pour.refused);
    }
    auto poured = [&]() { return birch_poured(host, patch_id, pour); };
    // The seek bounds of ase-time and the event codes of ase-calendar stand before the first jump, and so does the
    // occurrence the first jump goes to: ase-plant files the germination of the poured seed only once ase-hydro's
    // soil step carries its path (PlantStgeOcurCalcSystem), some frames after the pour; a jump before it finds no
    // occurrence of the kind stage on the calendar and is refused (CalendarEvntSeekCalcSystem, RESOURCE_UNAVAIL).
    auto stage_on_arc = [&]() {
        const VivariumAlmanacView& almanac = host.get_almanac();
        if (!almanac.known || !host.get_event_codes().known) {
            return false;
        }
        for (const VivariumOccurrenceView& occurrence : almanac.occurrences) {
            if (occurrence.kind == host.get_event_codes().stage) {
                return true;
            }
        }
        return false;
    };
    while ((!poured() || !host.get_clock().seek_bounds_known || !host.get_event_codes().known || !stage_on_arc()) &&
           in_time()) {
        if (!settle()) {
            return stop("a frame failed while the pour, the seek bounds, the event codes or the stage occurrence "
                        "were awaited");
        }
    }
    // The run names what stood before its first jump, so a run with no jump says which record never came
    std::printf("birch start patch=%u seek_bounds_known=%d seek_seq_min=%.0f seek_seq_max=%.0f event_codes_known=%d "
                "stage_code=%.0f season_code=%.0f date_known=%d pending_s=%.3f in_time=%d patch_s=%.2f soil_s=%.2f "
                "soil_before_mm=%.3f capacity_mm=%.3f fits_mm=%.3f pour_s=%.2f ready_s=%.2f stage_on_arc=%d\n",
                patch_id, host.get_clock().seek_bounds_known ? 1 : 0, host.get_clock().seek_seq_min,
                host.get_clock().seek_seq_max, host.get_event_codes().known ? 1 : 0, host.get_event_codes().stage,
                host.get_event_codes().season, host.get_clock().date_known ? 1 : 0, host.pending_seconds(),
                in_time() ? 1 : 0, patch_s, pour.soil_s, pour.soil_before_mm, pour.capacity_mm, pour.fits_mm,
                pour.pour_s, since_load_s(), stage_on_arc() ? 1 : 0);
    // the same waits for the verdict line of a missed point: the seconds since the load each wait ended at, and
    // which of the last wait's records stood when it ended (B4896: point 1 missed with wall_left_s -0.0028)
    const std::string waits = " waits_s patch=" + std::to_string(patch_s) + " soil=" + std::to_string(pour.soil_s) +
                              " pour=" + std::to_string(pour.pour_s) +
                              " pour_calls=" + std::to_string(pour.pour_calls) +
                              " pour_game_s=" + std::to_string(pour.pour_game_s) +
                              " ready=" + std::to_string(since_load_s()) +
                              " poured=" + (poured() ? "1" : "0") +
                              " seek_bounds=" + (host.get_clock().seek_bounds_known ? "1" : "0") +
                              " event_codes=" + (host.get_event_codes().known ? "1" : "0") +
                              " stage_on_arc=" + (stage_on_arc() ? "1" : "0");
    trace.dt = 1.0f;
    double seq = 0.0;
    // A jump goes out under the next request number and is followed until ase-time judged that number
    auto land = [&](ase::kernel::HostStatus sent) {
        if (sent != ase::kernel::HostStatusOk) {
            return false;
        }
        bool ok = true;
        while (ok && in_time() && !(host.get_clock().seek_known && host.get_clock().seek_seq >= seq)) {
            ok = frame();
        }
        // landed only on ase-time's own verdict for this number: a wait the wall time ended is no landing
        const bool judged = host.get_clock().seek_known && host.get_clock().seek_seq >= seq;
        return ok && judged && settle() && host.get_clock().seek_order != host.get_clock().seek_order_refused;
    };
    auto next_seq = [&]() {
        const VivariumClockView& clock = host.get_clock();
        seq = std::fmax(std::fmax(seq + 1.0, clock.seek_seq_min), clock.seek_known ? clock.seek_seq + 1.0 : 0.0);
        return seq <= clock.seek_seq_max;
    };
    // ONE JUMP to the next occurrence of a kind of ase-calendar's event register
    auto jump_event = [&](double kind) { return next_seq() && land(host.seek_event(seq, kind)); };
    // ONE JUMP to a game hour a forecast of the growth chain named
    auto jump_hour = [&](double game_hour) {
        return game_hour >= 0.0 && next_seq() &&
               land(host.seek(seq, game_hour, GODOT_SEEK_FORM_NONE, GODOT_SEEK_FORM_NONE));
    };
    // ONE JUMP ONE GAME DAY ON: the search on of a stage or height jump the forecast does not answer yet (B2372,
    // VivariumView::follow_height hops the same way): the clock is written hours_per_day ahead, so the growth cycle
    // of the new day files what the stem still lacked, and the answer is read again on the landing
    auto jump_day_on = [&]() {
        const double hours_per_day = host.get_clock().hours_per_day;
        return hours_per_day > 0.0 && next_seq() &&
               land(host.seek(seq, GODOT_SEEK_FORM_NONE, hours_per_day, GODOT_SEEK_FORM_NONE));
    };
    // THE HEIGHT JUMP as the debug button takes it (VivariumView::ask_height and follow_height, register F1958, the
    // pure decision height_jump_step): the clock is written to the hour ase-phytomer answered on the forecast record
    // for the key (young_at_h, half_at_h); a stem at the height already (answer 0) needs no jump; an answer not
    // filed yet is searched on one game day at a time, up to stage_hops hops, because the growth chain answers a
    // picture height only from the cycle on in which the shoot has its water (PhytomerMeasFcstSystem: a shoot
    // without a water row or law has no rate and no answer yet); a dead stand, an answer of growing days lacked or
    // no answer after the hops is no jump and misses
    auto jump_height = [&](const char* key) {
        const auto max_hops = static_cast<uint32_t>(std::lround(value("stage_hops")));
        for (uint32_t hops = 0u;; ++hops) {
            const VivariumPatchView* stand = host.get_patch_at(0u);
            if (stand == nullptr) {
                return false;
            }
            VivariumPictureView picture;
            picture.young_at_h = std::nan("");
            picture.half_at_h = std::nan("");
            if (const VivariumPictureView* answered = host.get_picture(stand->object_id); answered != nullptr) {
                picture = *answered;
            }
            const HeightJumpStep step = height_jump_step(picture, key, stand->dead, false, hops, max_hops);
            if (step.reached) {
                return true;
            }
            if (step.seek) {
                return jump_hour(step.due_h);
            }
            if (!step.hop || !jump_day_on()) {
                return false;
            }
        }
    };
    // THE DATE FOLLOWS THE CLOCK: ase-time's verdict (seek_seq) and the clock record are laid in the frame of the
    // landing, the date record of ase-calendar (year, month, day, season) one pass later (run of 2026-12-11 22:56:
    // seek 3 of the summer leg was computed from the date of year 0 after the mature jump to year 25 and judged
    // BEHIND, target day 1999 under the clock at day 102233). A date leg therefore waits, frame by frame and never
    // paced to wall time, until the date record differs from the one the jump left, as soon as the clock moved by a
    // game day; wall_s ends the wait
    auto date_follows = [&](double day_before, double year_before, double month_before, double month_day_before) {
        while (host.get_clock().day != day_before && host.get_clock().year == year_before &&
               host.get_clock().month == month_before && host.get_clock().month_day == month_day_before &&
               in_time()) {
            if (!frame()) {
                return false;
            }
        }
        return true;
    };
    auto height_m = [&]() {
        double top = 0.0;
        for (const VivariumOrganView& organ : host.get_organs(GODOT_ORGAN_SEGMENT)) {
            if (organ.body == patch_id) {
                // THE TOP OF THE HIGHEST INTERNODE: y is where the internode starts, so a seedling of one internode
                // stood at height 0 (run of 2026-12-11 22:45: shoot 2190144 with a first internode of 0.386 m read
                // 0.000). The internode ends its length on along its own frame, local y being the tangent: the
                // upward share of that axis is 1 - 2 (qx^2 + qz^2) of the unit quaternion.
                const double up = 1.0 - 2.0 * (organ.qx * organ.qx + organ.qz * organ.qz);
                top = std::fmax(top, organ.y + organ.length * std::fmax(up, 0.0));
            }
        }
        return top;
    };
    auto leaves = [&]() {
        uint32_t count = 0u;
        for (const VivariumOrganView& organ : host.get_organs(GODOT_ORGAN_LEAF)) {
            count += organ.body == patch_id ? 1u : 0u;
        }
        return count;
    };
    auto patch = [&]() { return host.get_patch_at(0u); };
    auto season_is = [&](double code) {
        const VivariumClockView& clock = host.get_clock();
        return clock.date_known && clock.season_codes_known && clock.season == code;
    };
    // A SEASON IS ONE JUMP OF THE DATE, as the winter leg of the debug button takes it (VivariumView::ask_winter,
    // winter_leg_step): to the first TUMBRAE of the first LUNBREX of the season, in this VECTUM or the next, the
    // hour of the clock kept. ase-calendar computes its game hour and ase-time sets the clock there. The season
    // events of the calendar cannot carry it: CalendarEvntSsnCalcSystem lays the season starts only within
    // CAL_CONST_ARC_REACH half windows of now, so the next start lies out of reach and a season event jump is
    // refused (run of 2026-12-11 21:21: kind 9 jump 2 refused, the one start laid 48 h behind the clock). A season
    // the clock stands in already takes no jump.
    auto jump_season = [&](double code) {
        if (season_is(code)) {
            return true;
        }
        const VivariumClockView& clock = host.get_clock();
        const bool whole = code >= 0.0 && std::floor(code) == code &&
                           static_cast<std::size_t>(code) < clock.season_start_lun.size();
        if (!whole || !clock.date_known || !clock.season_codes_known || !clock.seasons_known) {
            return false;
        }
        const double first_lun = clock.season_start_lun[static_cast<std::size_t>(code)];
        const double year = first_lun > clock.month ? clock.year : clock.year + 1.0;
        const double hour = clock.hour;
        const double day_before = clock.day;
        const double year_before = clock.year;
        const double month_before = clock.month;
        const double month_day_before = clock.month_day;
        return next_seq() && land(host.seek_date(seq, year, first_lun, GODOT_DATE_FIRST, hour)) &&
               date_follows(day_before, year_before, month_before, month_day_before) && season_is(code);
    };
    auto mark = [&](bool in_window) { world_acc::record(trace, "window_miss", in_window ? 0.0f : 1.0f); };
    const double year_start = host.get_clock().date_known ? host.get_clock().year : 0.0;
    const auto skip_point = static_cast<long>(std::lround(value("skip_point")));

    // The five picture points in their order (debug_stage 0, 1, 2, 3 and 3 again): the jump that lands on each, its
    // time named by the growth chain or the calendar, never found by stepping, and the window the birch must stand
    // in there. The seedling is the next stage event after the pour (ase-calendar from ase-plant's forecasts), the
    // grown birch the mature hour of ase-plant (PLT_MTUR_AT_H) and then the summer, the winter the season after.
    // The heights young_m and half_m jump to the hour of the forecast record (young_at_h, half_at_h) the growth chain
    // answers, searched on one game day at a time while it stands unanswered (jump_height); a seed whose record names
    // none within stage_hops hops is no jump and misses.
    const std::vector<std::function<bool()>> jump_to = {
        [&]() { return jump_event(host.get_event_codes().stage); },
        [&]() { return patch() != nullptr && jump_height(GODOT_KEY_YOUNG_AT_H); },
        [&]() { return patch() != nullptr && jump_height(GODOT_KEY_HALF_AT_H); },
        [&]() {
            if (patch() == nullptr) {
                return false;
            }
            // the date record is read after the mature jump has landed, the summer leg starts from the date it names
            const double day_before = host.get_clock().day;
            const double year_before = host.get_clock().year;
            const double month_before = host.get_clock().month;
            const double month_day_before = host.get_clock().month_day;
            return jump_hour(host.stage_due_h(*patch(), GODOT_STAGE_COUNT - 1u)) &&
                   date_follows(day_before, year_before, month_before, month_day_before) &&
                   jump_season(host.get_clock().season_ignix);
        },
        [&]() { return jump_season(host.get_clock().season_glacix); }};
    const std::vector<std::function<bool()>> in_window = {
        [&]() { return patch()->sprout && height_m() > 0.0 && height_m() < value("seedling_max_m"); },
        [&]() { return height_m() >= value("young_low_m") && height_m() <= value("young_high_m"); },
        [&]() { return height_m() >= value("half_low_m") && height_m() <= value("half_high_m"); },
        [&]() { return patch()->mature && height_m() >= value("grown_min_m") && leaves() > 0u; },
        [&]() { return patch()->mature && leaves() == 0u; }};
    // The picture of each point lies beside the verdict of the unit, named by its debug stage
    const std::vector<std::string> picture = {"birch_stage_0", "birch_stage_1", "birch_stage_2",
                                              "birch_stage_3_summer", "birch_stage_3_winter"};
    for (std::size_t point = 0u; point < jump_to.size(); ++point) {
        // A left out point is not landed on: the run jumps to the next one and judges this window there
        const bool left_out = static_cast<long>(point) + 1 == skip_point && point + 1u < jump_to.size();
        const std::size_t landed = left_out ? point + 1u : point;
        // the wall seconds of the jump and of the bake after it, named on the point line (run of 2026-12-14 20:11: each
        // day hop of ase-time took about 1 s, its verdict waits for the next Dissemination pass of a host in step time)
        const auto jump_from = std::chrono::steady_clock::now();
        // the stem height the jump starts from: a height point is baked only once the stem left it (below)
        const double height_from_m = height_m();
        const bool at = jump_to[landed]() && patch() != nullptr;
        const auto bake_from = std::chrono::steady_clock::now();
        // THE WORKSHOP BAKES THE PHASE OVER THE FRAMES AFTER THE LANDING: ase-time judged the jump and the host laid it,
        // but the organs of the landed phase come from the workshop of ase-phytomer some frames later (run of
        // 2026-12-11 21:35: the seedling stood as stage sprout after the jump with height 0 and no leaf, the organs not
        // baked yet). Frames run, never paced to wall time, until the stem of the patch stands (and, for the grown
        // birch in summer, its leaves), or wall_s ends the run; the window is judged on the baked phase only.
        // the host ticks the bake ran, named on the point line: a bake that ends on wall_s after few ticks was starved
        // of wall time by the machine, one that ends after many ticks with a stem of height 0 lacks a link of the chain
        // (run of 2026-12-14 21:03: point 1 baked 6.97 s with no stem while the run of 20:38 stood a seedling of 0.386 m).
        // The host ticks on a thread of its own, so the calls of settle count frames filed, not ticks run (run of
        // 2026-12-14 21:53: 49192391 calls in 2.54 s); tick_count of the host is the count of ticks it ran.
        // A HEIGHT POINT WAITS FOR THE STEM OF ITS HOUR (B3776): the young and the half-grown birch land on a stand
        // whose stem already stood from the point before, so a height above 0 says nothing about the landed hour
        // (run of 2026-12-15 23:17: point 2 landed on hour 91185, which ase-phytomer answered for 0.8 m, and was
        // judged after 0 bake ticks on the stem of point 1, height_m 0.386 with shoot_m 0.386). These two points bake
        // until the stem left the height the jump started from, or wall_s ends the run.
        const bool height_point = landed == 1u || landed == 2u;
        const uint64_t bake_tick_from = host.tick_count();
        // the wall seconds until the stand first shows a stem (stem_s, register B3781): the germination wait of the
        // point apart from the growth after it; a stem standing before the bake reads 0, none at all -1
        double stem_s = height_m() > 0.0 ? 0.0 : -1.0;
        if (at) {
            while ((height_m() <= 0.0 || (height_point && height_m() == height_from_m) ||
                    (point == 3u && leaves() == 0u)) &&
                   in_time()) {
                if (!settle()) {
                    break;
                }
                if (stem_s < 0.0 && height_m() > 0.0) {
                    stem_s = std::chrono::duration<double>(std::chrono::steady_clock::now() - bake_from).count();
                }
            }
        }
        const uint64_t bake_ticks = host.tick_count() - bake_tick_from;
        const bool inside = at && in_window[point]();
        mark(inside);
        BirchPointTimes times;
        times.wall_left_s = std::chrono::duration<double>(deadline - std::chrono::steady_clock::now()).count();
        times.jump_s = std::chrono::duration<double>(bake_from - jump_from).count();
        times.bake_s = std::chrono::duration<double>(std::chrono::steady_clock::now() - bake_from).count();
        times.stem_s = stem_s;
        times.bake_ticks = bake_ticks;
        times.height_from_m = height_from_m;
        birch_point_lines(host, point, patch_id, patch(), at, inside, height_m(), leaves(), times);
        // THE FIRST MISSED POINT STANDS IN THE VERDICT (B4896): the printed lines go with the log of the run, so the
        // record of a red draft read "window_miss 1 at sample 1" and named neither the point nor the birch it found
        std::string& diag = start_diag()["birch_stage_windows" + std::to_string(world_acc::param_of(params, "skip_point"))];
        if (point == 0u) {
            diag.clear();
        }
        if (!inside && diag.empty()) {
            diag = "birch point=" + std::to_string(point + 1u) + " of " + std::to_string(jump_to.size()) + " (" +
                   picture[landed] + ") missed: landed=" + (at ? "1" : "0") + " height_m=" + std::to_string(height_m()) +
                   " leaves=" + std::to_string(at ? leaves() : 0u) + " year=" + std::to_string(host.get_clock().year) +
                   " season=" + std::to_string(host.get_clock().season) + " jump_s=" + std::to_string(times.jump_s) +
                   " bake_s=" + std::to_string(times.bake_s) + " bake_ticks=" + std::to_string(times.bake_ticks) +
                   " wall_left_s=" + std::to_string(times.wall_left_s) + waits;
        }
#ifdef ASE_ADP_GODOT_ACCEPTANCE_DIR
        if (at && skip_point == 0) {
            const std::string path =
                std::string(ASE_ADP_GODOT_ACCEPTANCE_DIR) + "/verdict/" + picture[landed] + ".png";
            double metres = 0.0;
            const bool written = write_birch_picture(host, patch_id, path, metres);
            std::printf("birch picture point=%zu path=%s written=%d height_m=%.3f leaves=%u frame_m=%.3f "
                        "in_window=%d year=%.0f season=%.0f\n",
                        point + 1u, path.c_str(), written ? 1 : 0, height_m(), leaves(), metres, inside ? 1 : 0,
                        host.get_clock().year, host.get_clock().season);
        }
#endif
    }

    const double years = host.get_clock().date_known ? host.get_clock().year - year_start : 0.0;
    world_acc::record(trace, "window_miss", (years >= value("years_min") && in_time()) ? 0.0f : 1.0f);
    return trace;
}

}  // namespace ase::adp::godot::test
