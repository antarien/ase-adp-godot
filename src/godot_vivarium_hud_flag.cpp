/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD FLAG
 *
 * @file        godot_vivarium_hud_flag.cpp
 * @brief       VivariumView - the one open flag of the HUD: opened by a tap on its pictogram, closed beside, by a swipe or untouched
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 Anhang A R1 point 2: at rest the HUD shows its pictograms alone, and a
 *              flag with words and numbers opens only on a tap on its pictogram. Five pictograms carry a flag: the
 *              rows of the rail CORPO, the rest pictogram over the figure, the fire in the world, the air glyph in
 *              the sky band and the water drops at the brook. At most one flag is open; a tap on another pictogram
 *              opens its flag and closes the old one, a second tap on the same pictogram closes it. Every open flag
 *              closes on a tap beside it in the world, on a swipe down longer than hud_gesture_put_away_swipe from
 *              the press (the HUD's own swipe down, a value of SHA read in the bridge of the body) and after
 *              hud_flag_hold_s untouched, the last measured in godot_vivarium_hud_bridge_survival.cpp every frame.
 *
 *              WHY A FILE OF ITS OWN: the flag is one responsibility beside the touch routing of
 *              godot_vivarium_hud_input.cpp - it opens and closes five flags from two views and changes with the
 *              rules of Anhang A, not with the routing of a touch. hud_input and figure_input call it.
 *
 *              Every change writes one line "hud flag ..." with the state of the five flags and the way it came, so
 *              the window acceptance reads which flag is up.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    F1308 (words only in the flag)
 * @created     2026-11-29
 * @modified    2026-11-29
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/hud/hand/types.hpp>
#include <ase/adp/godot/hud/touch/types.hpp>

#include <godot_cpp/classes/viewport.hpp>

#include <string>

namespace ase::adp::godot {

namespace {

/** True when the hit `act` names the act `name`. */
bool acted(const char* act, const char* name) {
    return act != nullptr && std::string(act) == name;
}

/** True when the HUD answers a tap on the ground itself, as VivariumHud::act does under ACT_GROUND
 *  (godot_hud_compose_act.cpp): a choice to drop, the planter's ASK_SOW, the can's ASK_BROOK at the brook. */
bool answers_ground(const VivariumHud& hud) {
    return !hud.selected().empty() || hud.mode() == GODOT_HUD_MODE_SOW || hud.mode() == GODOT_HUD_MODE_WATER;
}

/** "1" for an open flag, "0" for a closed one, the form of the "hud flag" lines. */
const char* bit(bool open) {
    return open ? "1" : "0";
}

}  // namespace

bool VivariumView::hud_flagged() const {
    return hud_state_.hud_rest_open_ || hud_state_.hud_body_open_ || hud_state_.hud_fire_open_ ||
           hud_state_.hud_air_open_ || hud_state_.hud_water_open_;
}

void VivariumView::hud_flag_toggle(bool rest, bool body, bool air, bool water, bool fire, uint32_t body_row) {
    // A tap on a pictogram opens its flag unless it stands open already; every other flag closes with it, and the
    // flag that opens starts the clock that closes it untouched. Every row of CORPO is a flag of its own (operator
    // order 2026-11-30: one tap shows the one tapped, never all): a tap on another row moves the flag there, a second
    // tap on the same row closes it.
    const bool now_rest = rest && !hud_state_.hud_rest_open_;
    const bool now_body = body && !(hud_state_.hud_body_open_ && hud_state_.hud_body_row_ == body_row);
    hud_state_.hud_body_row_ = now_body ? body_row : UINT32_MAX;
    const bool now_air = air && !hud_state_.hud_air_open_;
    const bool now_water = water && !hud_state_.hud_water_open_;
    const bool now_fire = fire && !hud_state_.hud_fire_open_;
    hud_state_.hud_rest_open_ = now_rest;
    hud_state_.hud_body_open_ = now_body;
    hud_state_.hud_air_open_ = now_air;
    hud_state_.hud_water_open_ = now_water;
    hud_state_.hud_fire_open_ = now_fire;
    hud_state_.hud_flag_since_ = hud_state_.hud_clock_;
    note(::godot::String("hud flag open rest=") + bit(now_rest) + " body=" + bit(now_body) + " air=" + bit(now_air) +
         " water=" + bit(now_water) + " fire=" + bit(now_fire) + " row=" +
         (now_body ? ::godot::String::num_int64(body_row) : ::godot::String("none")));
}

void VivariumView::hud_flags_close(const char* why) {
    hud_state_.hud_rest_open_ = false;
    hud_state_.hud_body_open_ = false;
    hud_state_.hud_body_row_ = UINT32_MAX;
    hud_state_.hud_air_open_ = false;
    hud_state_.hud_water_open_ = false;
    hud_state_.hud_fire_open_ = false;
    note(::godot::String("hud flag closed ") + why);
}

void VivariumView::hud_flag_press(const VivariumHudHit& hit, const ::godot::Vector2& at, const ::godot::Vector2& point) {
    // The press keeps its point in mockup units: the swipe down of its release is measured from it.
    hud_state_.hud_press_point_ = point;
    // EXT_2 ROW 16: a press the HUD answers with nothing of its own (no element, or only the ground) and whose camera
    // ray meets a camp body or flame is a tap on the fire; any element of the HUD over the fire keeps the touch.
    // cam.mode is a block the HUD draws above the world in every camera (FigureSwitch), but its tap belongs to
    // figure_input, so the HUD's own hit names nothing there: a press on it is never beside a flag, and the open card
    // stays across the change of camera and follows its thing into the other view (row 16a, run 20261129-204717)
    const VivariumFigureControls& figure = figure_state_.figure_controls_;
    const bool on_switch = figure.led_known && figure.cam_switch.hit(point);
    // a ground tap the HUD answers itself (the can's draw at the brook, the planter, a dropped choice) is its own act,
    // never also a tap on the fire behind it (B1147: one tap asked the brook and opened the fire card)
    const bool on_ground = hit.act != nullptr && std::string(hit.act) == VivariumHud::ACT_GROUND;
    const bool on_world = !on_switch && (hit.act == nullptr || (on_ground && !answers_ground(hud_state_.hud_)));
    const bool on_rest = acted(hit.act, GODOT_HUD_ACT_REST_CARD);
    const bool on_body = acted(hit.act, GODOT_HUD_ACT_BODY_ROW);
    const bool on_air = acted(hit.act, GODOT_HUD_ACT_AIR_MARK);
    const bool on_water = acted(hit.act, GODOT_HUD_ACT_WATER_MARK);
    const bool on_fire = on_world && camp_struck(camp_.root, node_->get_viewport()->get_camera_3d(), at);
    if (on_rest || on_body || on_air || on_water || on_fire) {
        hud_flag_toggle(on_rest, on_body, on_air, on_water, on_fire, on_body ? hit.index : UINT32_MAX);
        return;
    }
    // EXT_2 R1.2 and R1.6 (row 142): the bag is a flag of its own, opened by a tap on its pictogram; the new flag
    // closes the old, so a tap on the bag closes every survival flag that stands open beside it
    if (acted(hit.act, GODOT_HUD_ACT_PACK_CLOSE) && hud_flagged()) {
        hud_flags_close("by the bag window");
        return;
    }
    if (on_world && hud_flagged()) {
        hud_flags_close("by a tap beside");
    }
}

void VivariumView::hud_flag_release(const ::godot::Vector2& point) {
    // Screen y grows downwards: a release lower than its press by more than the swipe of SHA is a swipe down.
    if (hud_flagged() && point.y - hud_state_.hud_press_point_.y > hud_state_.hud_flag_swipe_) {
        hud_flags_close("by a swipe down");
    }
}

}  // namespace ase::adp::godot
