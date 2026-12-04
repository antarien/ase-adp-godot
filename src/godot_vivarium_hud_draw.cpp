/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD DRAWING
 *
 * @file        godot_vivarium_hud_draw.cpp
 * @brief       VivariumView::draw_hud - the HUD over the scene each frame, the debug layer's frame and the error panel
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD 06.5: draw_hud lays the HUD's frame on the placed layout (place_hud),
 *              lets fill_hud (godot_vivarium_hud.cpp) fill every block's frame from the ports, lets the HUD resolve
 *              its mode and draws it with the pen at the screen's pixels. After each drawn frame it logs the edge of
 *              the carry bridge for the containers, lays the cloud banks into the sky of the 3D scene, logs the
 *              places a tap reaches the HUD through (note_hud_places, godot_vivarium_hud_place.cpp) and, behind
 *              them, the edge of a mode the HUD opened. In the frames a ground act watches it writes the CPU shares
 *              of each step. fill_hud_debug fills the debug layer's frame: the identity of the build, the clock, the
 *              patch in focus and the date entry. A HUD that cannot draw names why on the error panel (fail_hud).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-20
 * @modified    2026-12-04
 * @version     00.00.26.00033 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_config_read.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_patch_focus.hpp>
#include <ase/adp/godot/godot_plant_clouds.hpp>
#include <ase/adp/godot/arc/types.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/adp/godot/hud/gap/types.hpp>
#include <ase/adp/godot/patch/types.hpp>

#include <godot_cpp/variant/utility_functions.hpp>

#include <cstdint>
#include <limits>
#include <string>
#include <vector>

namespace ase::adp::godot {

void VivariumView::fill_hud_debug(const VivariumPatchView* patch) {
    // The debug layer: the identity of the build, the clock, the chosen patch and the date the entry shows.
    DebugLayerFrame& debug = hud_state_.hud_now_.debug;
    // The clock record of the last sample, as the band reads it: every group the ports leave empty is the bridge's
    // (N0460).
    VivariumClockView clock = hud_state_.hud_shown_.clock;
    bridge_clock(clock);
    debug.stage = patch != nullptr ? patch->stage : GODOT_STAGE_NONE;
    // The TEMPO chip of the factor the clock runs at, the one the hourglass fills: bridge_pace wrote it above
    // (N0459). The RELEVO chip of the relief that stands: the boot's or the one granted last (ask_shape).
    debug.factor = hud_state_.hud_now_.sheet.glass.factor;
    debug.height_scale_m = debug_.height_scale_m;
    // The adapter's version as the stage wrote it into build.identity (stage_native.py identity_text): a version
    // passed as a compile define would stand on the command line of every unit of the adapter.
    ::godot::String adapter;
    if (read_text(identity_, "adapter_version", adapter)) {
        debug.adapter = adapter.utf8().get_data();
    }
    ::godot::String client;
    if (read_text(identity_, "client_commit", client)) {
        debug.client = client.utf8().get_data();
    }
    debug.units = static_cast<uint64_t>(resources_.get_bundle().units.size());
    debug.day = clock.year_day;
    debug.hour = clock.hour;
    debug.simulation_s = hud_state_.hud_shown_.simulation_s;
    debug.steps = hud_state_.hud_shown_.steps;
    debug.patch = patch != nullptr;
    if (patch != nullptr) {
        debug.cover = patch->coverage;
        debug.soil_mm = patch->soil_mm;
        debug.soil_rel = patch->soil_rel;
    }
    // The salt of every chunk as the salt port laid it (H.9, I-4): every value is ase-hydro's, ase-pedosphere's and
    // ase-gis's; read every frame, so the line follows the port. THE SUM OVER THE CHUNKS IS A BRIDGE GAP (register
    // D2666): the world total belongs as a GLOBAL value of ase-gis next to GIS_SLNT_CHK_KG, exported on
    // hydrogeology.salt.v1; until that record stands this loop adds the chunk rows the port carries and nothing else,
    // and the bridge names the gap once on its edge with the field the record will carry (open_gap).
    open_gap(GODOT_HUD_GAP_SALT, "hydrogeology.salt.v1.world_kg");
    const std::vector<VivariumSaltView>& salt = resources_.get_salt();
    debug.salt_chunks = static_cast<uint64_t>(salt.size());
    debug.salt_hyd_kg = 0.0;
    debug.salt_soil_kg = 0.0;
    debug.salt_kg = 0.0;
    for (const VivariumSaltView& chunk : salt) {
        debug.salt_hyd_kg += chunk.hyd_kg;
        debug.salt_soil_kg += chunk.soil_kg;
        debug.salt_kg += chunk.sum_kg;
    }
    // The RSM table (usecase:101305, MIG_ASE_SKILL_RSM B4): every learning entry of the figure of this seat as the skill
    // port laid it, copied as it stands; while the seat's figure is not known every entry of the port shows. The adapter
    // counts nothing: the values are ase-skill's, replaced by the host in every Regulation pass.
    debug.rsm.clear();
    for (const VivariumSkillView& skill : resources_.get_skills()) {
        if (figure_state_.figure_controls_.led_known &&
            skill.bearer != static_cast<double>(figure_state_.figure_controls_.led)) {
            continue;
        }
        DebugRsmEntry entry;
        entry.id = skill.object_id;
        entry.action = skill.action;
        entry.phase = skill.phase;
        entry.ses = skill.ses;
        entry.acd = skill.acd;
        entry.acd_max = skill.acd_max;
        entry.tuc = skill.tuc;
        entry.dcd = skill.dcd;
        entry.dcd_max = skill.dcd_max;
        entry.tuc_max = skill.tuc_max;
        entry.dcd_shr = skill.dcd_shr;
        entry.qnt = skill.qnt;
        entry.qnt_left = skill.qnt_left;
        entry.qnt_shr = skill.qnt_shr;
        entry.tul = skill.tul;
        entry.que_fill = skill.que_fill;
        entry.lck = skill.lck;
        entry.dgexp = skill.dgexp;
        entry.prg = skill.prg;
        entry.vel = skill.vel;
        entry.msr = skill.msr;
        entry.vol = skill.vol;
        entry.tuc_left = skill.tuc_left;
        entry.tul_gain = skill.tul_gain;
        entry.slc_gain = skill.slc_gain;
        entry.slc_best = skill.slc_best;
        // EVT (Z4): the kind of the newest event row of HUB_SKL_RSM_EVT that names this entry, as the port laid it;
        // the newest row is the one of the highest object id, and an entry no row names prints "-"
        entry.evt = std::numeric_limits<double>::quiet_NaN();
        uint32_t newest_event = 0u;
        for (const VivariumSkillEventView& event : resources_.get_skill_events()) {
            if (event.entry == static_cast<double>(skill.object_id) && event.object_id >= newest_event) {
                newest_event = event.object_id;
                entry.evt = event.kind;
            }
        }
        debug.rsm.push_back(entry);
    }
    static_cast<void>(shown_date(debug.date));
    debug.typing = debug_.date.typing;
    debug.elapsed = hud_state_.hud_clock_;
}

void VivariumView::draw_hud() {
    std::string failed;
    // THE SHARES OF THE DRAWING (P0692): the frame line of the ground watch names the canvas time as one number
    // (hud_draw_cpu_usec, about 35 ms of CPU in every frame in run 20261113-033131-p0690-cpu). The main thread's CPU
    // time at each step boundary says which step carries it; the watched frames after a ground act write the shares.
    const uint64_t cpu_begin = thread_cpu_usec();
    place_hud();
    const uint64_t cpu_placed = thread_cpu_usec();
    // The HUD lays its shapes in mockup units under hud_state_.hud_frame_; the pen renders each at the screen's pixels.
    // Its circles take their kept meshes from hud_discs_ and its opaque polygons their rims from hud_rims_; each
    // lets go once a draw what stood idle too long (B1754).
    hud_state_.hud_discs_.sweep();
    hud_state_.hud_rims_.sweep();
    UiPen pen(*node_, hud_state_.hud_discs_, hud_state_.hud_rims_);
    if (!fill_hud(failed)) {
        fail_hud(failed);
        return;
    }
    const uint64_t cpu_filled = thread_cpu_usec();
    if (!hud_state_.hud_.resolve(hud_state_.hud_now_, failed)) {
        fail_hud(failed);
        return;
    }
    const uint64_t cpu_resolved = thread_cpu_usec();
    // The shaded bars and rings lay their triangles on the view's shades (RSM step 5); VivariumView::draw empties them.
    hud_state_.hud_now_.bars.shade = &hud_state_.bar_shade_;
    hud_state_.hud_now_.skill.shade = &hud_state_.ring_shade_;
    if (!hud_state_.hud_.draw(pen, hud_state_.hud_frame_, hud_state_.hud_now_, failed)) {
        fail_hud(failed);
        return;
    }
    const uint64_t cpu_hud_drawn = thread_cpu_usec();
    // The figure's controls draw after the HUD on the same pen; while debug is on their rectangles join the layers'
    // as `figure`, since cam.zoom stands in two pairs of the overlap list R6 (EXT_2 U.0, T02).
    if (hud_state_.hud_.debug_on()) {
        pen.tally_open();
    }
    draw_figure_hud(pen);  // the phone's stick, the arc and cam.zoom over the HUD (07.9)
    HudDrawnLayer figure_drawn{"figure", ::godot::Rect2(), {}, {}, {}, {}, {}};
    if (hud_state_.hud_.debug_on() && pen.tally_close(figure_drawn.whole, figure_drawn.marks, figure_drawn.frames,
                                                      figure_drawn.sizes, figure_drawn.numerals, figure_drawn.outlines)) {
        hud_state_.hud_.note_drawn(std::move(figure_drawn));
    }
    const uint64_t cpu_figure_drawn = thread_cpu_usec();
    // cam.mode is a part of the group top right (EXT_2 row 8b), never of cam.zoom: its own tally, so its square
    // meets the other layers' marks (drawn_overlaps) but never stands as the rail in R6 292 and 297
    if (hud_state_.hud_.debug_on()) {
        pen.tally_open();
    }
    draw_cam_mode(pen);
    HudDrawnLayer switch_drawn{"cam_mode", ::godot::Rect2(), {}, {}, {}, {}, {}};
    if (hud_state_.hud_.debug_on() && pen.tally_close(switch_drawn.whole, switch_drawn.marks, switch_drawn.frames,
                                                      switch_drawn.sizes, switch_drawn.numerals, switch_drawn.outlines)) {
        hud_state_.hud_.note_drawn(std::move(switch_drawn));
    }
    const uint64_t cpu_mode_drawn = thread_cpu_usec();
    // THE LEARNING NOTICES (RSM EXT.3 step 6): the event rows of avatar.skill.evt.v1 that belong to the figure of this
    // seat, as ase-skill filed them; the window of a record is the length of the slice of its entry as the skill port
    // carries it. The adapter counts nothing: the lane takes a row it has not seen, merges and shows one at a time.
    // The counts of both port sets stand on the long frame line beside the compose parts (B1754): the pairing below
    // walks the skills once per event row, so its cost grows with the product of the two.
    long_frame_.last_skill_event_rows = resources_.get_skill_events().size();
    long_frame_.last_skill_rows = resources_.get_skills().size();
    std::vector<RsmNoticeEvent> events;
    for (const VivariumSkillEventView& row : resources_.get_skill_events()) {
        if (figure_state_.figure_controls_.led_known &&
            row.bearer != static_cast<double>(figure_state_.figure_controls_.led)) {
            continue;
        }
        RsmNoticeEvent event;
        event.row = row.object_id;
        event.kind = static_cast<uint32_t>(row.kind);
        event.action = static_cast<uint32_t>(row.action);
        event.value = row.value;
        for (const VivariumSkillView& skill : resources_.get_skills()) {
            event.window = static_cast<double>(skill.object_id) == row.entry ? skill.qnt_max : event.window;
        }
        events.push_back(event);
    }
    hud_state_.rsm_notice_.feed(events);
    // no notice starts while the player works a menu: the system ring, a window grip or a lifted thing is held
    const RsmNoticeFrame notice_now{hud_state_.hud_clock_,
                                    hud_state_.hud_.holding_system() || hud_state_.hud_.holding_window() ||
                                        hud_state_.hud_.dragging(),
                                    hud_state_.hud_still_};
    if (hud_state_.hud_.debug_on()) {
        pen.tally_open();
    }
    std::string notice_began;
    if (!hud_state_.rsm_notice_.draw(pen, hud_state_.hud_frame_, notice_now, notice_began, failed)) {
        fail_hud(failed);
        return;
    }
    if (!notice_began.empty()) {
        note(::godot::String::utf8(notice_began.c_str()));
    }
    HudDrawnLayer notice_drawn{"rsm_notice", ::godot::Rect2(), {}, {}, {}, {}, {}};
    if (hud_state_.hud_.debug_on() && pen.tally_close(notice_drawn.whole, notice_drawn.marks, notice_drawn.frames,
                                                      notice_drawn.sizes, notice_drawn.numerals, notice_drawn.outlines)) {
        hud_state_.hud_.note_drawn(std::move(notice_drawn));
    }
    const uint64_t cpu_drawn = thread_cpu_usec();
    // THE EDGE OF THE CARRY BRIDGE FOR THE CONTAINERS (N0451): BagWindow::take took this frame's container records
    // from VivariumCarryBridge in every mode. A container left without one (ContainerDef::backend_open) is a fault of
    // the bridge and keeps its last record in the picture; the bridge names its register id (ContainerDef::gap) once
    // on its edge with the fields of the record flora.carry.v1 will carry. The windows themselves never ask.
    const BagWindow& carried = hud_state_.hud_.window();
    for (const ContainerDef* container : {&carried.pack_def(), &carried.pouch_def()}) {
        if (container->backend_open()) {
            open_gap(container->gap(), "flora.carry.v1.containers(opening_cm,room_l,carry_kg,asset)");
        }
    }
    // The cloud banks of the mockup's drawSky stand behind the hills and the tree, so CloudBank lays them in
    // frame units and the sky of the 3D scene shows them (godot_plant_clouds.cpp, N04); the kind is the veil's.
    std::vector<CloudBankEllipse> banks;
    hud_state_.hud_.clouds().lay(CloudBankFrame{hud_state_.hud_now_.veil.kind, hud_state_.hud_cloud_run_}, banks);
    light_plant_clouds(scene_state_.scene_, banks, hud_state_.hud_.clouds().veil(), hud_state_.hud_frame_);
    const uint64_t cpu_clouded = thread_cpu_usec();
    // A PLACE IS NAMED ONLY WHILE A TAP CAN REACH IT. Under the start screen unhandled_input
    // (godot_vivarium_input.cpp) drops every tap but the start choice until follow_initialisation sets
    // initialised_ with the line "start_screen lifted", so a place named before names a target no tap reaches:
    // the window suite of 2026-12-03 09:25 pressed the play chip of the trail 401 ms before the lift and the
    // arrival screen never left (register B1536).
    if (initialised_) {
        note_hud_places();
    }
    // The flank of the sky arc (EXT.6): the shares of now of this frame, the signs laid on a new set and the reading
    // under the needle on a change, taken out of the arc so that the list does not grow while the log is read.
    // The now lines are windows of frames (B1432): SkyArc::draw folds every frame and its own CPU time of the frame
    // (row E11 of PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT, draw_cpu_usec_p50, _p95, _max) and writes a line on a window's
    // entry, after GODOT_ARC_NOW_WINDOW_USEC and on its end, so the view notes them as they come.
    for (const std::string& line : hud_state_.hud_.take_arc_flank()) {
        note(::godot::String(line.c_str()));
    }
    const uint64_t cpu_noted = thread_cpu_usec();
    // the parts of every frame for the long frame line (follow_long_frame), not only in the frames a ground act watches
    long_frame_.last_hud_place_usec = cpu_placed - cpu_begin;
    long_frame_.last_hud_fill_usec = cpu_filled - cpu_placed;
    long_frame_.last_hud_resolve_usec = cpu_resolved - cpu_filled;
    long_frame_.last_hud_compose_usec = cpu_drawn - cpu_resolved;
    long_frame_.last_hud_compose_hud_usec = cpu_hud_drawn - cpu_resolved;
    long_frame_.last_hud_compose_figure_usec = cpu_figure_drawn - cpu_hud_drawn;
    long_frame_.last_hud_compose_mode_usec = cpu_mode_drawn - cpu_figure_drawn;
    long_frame_.last_hud_compose_notice_usec = cpu_drawn - cpu_mode_drawn;
    long_frame_.last_hud_clouds_usec = cpu_clouded - cpu_drawn;
    long_frame_.last_hud_places_usec = cpu_noted - cpu_clouded;
    if (!ground_watch_.op.empty()) {
        // only in the GODOT_GROUND_WATCH_FRAMES frames a ground act watches, beside its ground_frame lines; the draw
        // share is followed by the share of each step of VivariumHud::draw (HudDrawShare), so the line names the step
        // that carries the drawing's cost and not only its sum.
        std::string split = "hud_draw_split op=" + ground_watch_.op + " frame=" +
                            std::to_string(ground_watch_.frames) +
                            " place_cpu_usec=" + std::to_string(cpu_placed - cpu_begin) +
                            " fill_cpu_usec=" + std::to_string(cpu_filled - cpu_placed) +
                            " resolve_cpu_usec=" + std::to_string(cpu_resolved - cpu_filled) +
                            " draw_cpu_usec=" + std::to_string(cpu_drawn - cpu_resolved) +
                            " clouds_cpu_usec=" + std::to_string(cpu_clouded - cpu_drawn) +
                            " places_cpu_usec=" + std::to_string(cpu_noted - cpu_clouded);
        for (const HudDrawShare& share : hud_state_.hud_.shares()) {
            split += " draw_" + share.step + "_cpu_usec=" + std::to_string(share.cpu_usec);
        }
        note(::godot::String(split.c_str()));
    }
    // THE EDGE OF A MODE COMES AFTER ITS PLACES. One line names the mode the HUD opened and measures the patch in
    // focus, the place a tap on the birch (ACT_TREE) or a care step acts on, with the same fields the plain view's
    // select line carries (measure: place, object, game_s, soil); the window acceptance reads it where the plain view
    // writes its select line. It stands behind the place set of the same frame: the acceptance looks a place up the
    // moment it reads the edge, and in run 20261112-places-210911 the edge "hud mode=rest" stood 37 ms before the
    // rest frame's places, so the lookup found the sky mode's set and missed the system glyph (H06).
    if (hud_state_.hud_.mode() != hud_state_.hud_mode_) {
        hud_state_.hud_mode_ = hud_state_.hud_.mode();
        const uint32_t focus = start_.patches.empty() ? GODOT_NO_PLACE
                                                      : patch_focus_place(selected_place_, start_.patches.front().place);
        note("hud mode=" + ::godot::String::utf8(hud_state_.hud_mode_.c_str()) + " " + measure(focus));
    }
}

void VivariumView::fail_hud(const std::string& failed) {
    failure_text_ = texts_.error + ": hud " + ::godot::String::utf8(failed.c_str());
    ::godot::UtilityFunctions::push_error(failure_text_);
    note("hud result=failed reason=" + ::godot::String::utf8(failed.c_str()));
    node_->queue_redraw();
}

}  // namespace ase::adp::godot
