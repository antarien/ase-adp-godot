/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW FIGURE CONTROLS
 *
 * @file        godot_vivarium_figure_controls.cpp
 * @brief       VivariumView - the measures and the drawing of the phone's stick, turn arc, zoom rail, focus and cam.mode
 * @description PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.6, 07.7, 07.9 and 07.11 (VIVARIUM_PHASE_07_FIGURE_V1, drawHud): the
 *              phone is held upright. While the player camera stands, the stick rests as a dashed ring on the left
 *              half under the world and stands under the thumb that holds it, the arc fig.turn lies on the ground
 *              before the feet, and the rail cam.zoom at the right edge carries its knob at the camera's distance. The
 *              focus fig.focus with the comb soul.mode stands about the figure in every camera while a tap opened it,
 *              and the square cam.mode under the debug switch is drawn in both.
 *
 *              Every measure, colour and word is SHA's (hud_figure_*, hud_gesture_*, FIGURE_*, figure.*), read once
 *              with the HUD (load_figure_hud) in the mockup's units of a 360 wide frame; hud_state_.hud_frame_ carries them onto
 *              the canvas. draw_figure_hud lays the frame's figure from the body port and the scene's height of its
 *              node, and keeps the camera's distance the rail drew in the record, where the touch reads it.
 *
 *              It stands apart from godot_vivarium_figure.cpp because its reason to change is the phone's surface:
 *              a new zone or a new unit of the controls, never the figure's configuration or its body; and apart from
 *              godot_vivarium_figure_input.cpp, which turns the fingers into the ports of ase-pl-avatar. Nothing
 *              about the figure is computed here; ase-player moves and turns it, ase-camera places its camera.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_021
 * @category    ecs/module
 * @usecase     usecase:101554 - receive player input
 * @actor       Player Input Warden (PLAYINPWAR)
 * @created     2026-11-13
 * @modified    2026-12-09
 * @version     00.00.21.00023 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_figure_scene.hpp>
#include <ase/adp/godot/godot_hud_compose_place.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_paint.hpp>
#include <ase/adp/godot/godot_hud_ui_svg_path.hpp>
#include <ase/adp/godot/hud/ring/types.hpp>
#include <ase/adp/godot/scene/types.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/classes/display_server.hpp>

#include <cmath>
#include <cstdint>
#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

namespace ase::adp::godot {

namespace {

/** The circle of `radius` about `centre`, closed into `outline` at the ring's point count of a full turn. */
void append_circle(UiSvgOutline& outline, const ::godot::Vector2& centre, double radius) {
    const int32_t count = static_cast<int32_t>(GODOT_RING_POINTS_PER_TURN);
    for (int32_t index = 0; index < count; ++index) {
        const float angle = 2.0f * ase::math::PI * static_cast<float>(index) / static_cast<float>(count);
        svg_append(outline, centre + ::godot::Vector2(ase::math::cos(angle), ase::math::sin(angle)) *
                                         static_cast<float>(radius));
    }
    outline.closed = true;
}

/** The distance in metres from the eye of the player camera to its aim, as its record carries them. */
double camera_distance(const VivariumFigureCameraView& camera) {
    const ::godot::Vector3 eye(static_cast<float>(camera.eye_x), static_cast<float>(camera.eye_y),
                               static_cast<float>(camera.eye_z));
    const ::godot::Vector3 aim(static_cast<float>(camera.aim_x), static_cast<float>(camera.aim_y),
                               static_cast<float>(camera.aim_z));
    return static_cast<double>(eye.distance_to(aim));
}

}  // namespace

bool VivariumView::load_figure_hud(const UiTheme& theme) {
    // THE PHONE'S CONTROLS (07.9): every measure of the stick, the orbit and the tap is a hud_* token of SHA in the
    // mockup's units; a missing one stands on the error panel like every other HUD token.
    VivariumFigureControls& controls = figure_state_.figure_controls_;
    double zone[8] = {};
    double rest[2] = {};
    double tap_ms = 0.0;
    double edge[2] = {};
    double orbit_rest[2] = {};
    double word_ms[2] = {};
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_figure_edge_x", &edge[0]},                {"hud_figure_edge_y", &edge[1]},
             {"hud_figure_edge_size", &controls.edge_size},
             {"hud_figure_stick_zone_x", &zone[0]},          {"hud_figure_stick_zone_y", &zone[1]},
             {"hud_figure_stick_zone_w", &zone[2]},          {"hud_figure_stick_zone_h", &zone[3]},
             {"hud_figure_orbit_zone_x", &zone[4]},          {"hud_figure_orbit_zone_y", &zone[5]},
             {"hud_figure_orbit_zone_w", &zone[6]},          {"hud_figure_orbit_zone_h", &zone[7]},
             {"hud_figure_stick_rest_x", &rest[0]},          {"hud_figure_stick_rest_y", &rest[1]},
             {"hud_figure_stick_radius", &controls.stick_radius},
             {"hud_figure_stick_knob_radius", &controls.knob_radius},
             {"hud_figure_stick_line", &controls.stick_line},
             {"hud_figure_stick_rest_alpha", &controls.rest_alpha},
             {"hud_figure_stick_rest_dash", &controls.rest_dash},
             {"hud_figure_stick_rest_gap", &controls.rest_gap},
             {"hud_figure_stick_rest_label_dy", &controls.rest_label_dy},
             {"hud_figure_stick_rest_label_size", &controls.rest_label_size},
             {"hud_figure_rest_word_hold_ms", &word_ms[0]},  {"hud_figure_rest_word_fade_ms", &word_ms[1]},
             {"hud_figure_orbit_rest_x", &orbit_rest[0]},    {"hud_figure_orbit_rest_y", &orbit_rest[1]},
             {"hud_figure_orbit_cross_gap", &controls.cross_gap},
             {"hud_figure_orbit_cross_reach", &controls.cross_reach},
             {"hud_figure_flag_keep", &controls.flag_keep},
             {"hud_figure_orbit_yaw_per_unit", &controls.orbit_yaw_per_unit},
             {"hud_figure_keys_walk_share", &controls.walk_share},
             {"hud_figure_keys_run_share", &controls.run_share},
             {"hud_figure_keys_turn_rate", &controls.key_turn_rate},
             {"hud_figure_keys_pitch_rate", &controls.key_pitch_rate},
             {"hud_figure_keys_spin_rate", &controls.key_spin_rate},
             {"hud_figure_keys_zoom_rate", &controls.key_zoom_rate},
             {"hud_gesture_press_slop", &controls.tap_slop},
             {"hud_gesture_tap_ms", &tap_ms},
             {"hud_figure_body_turn_rate", &figure_state_.figure_look_.motion.turn_rate},
             {"hud_figure_body_turn_full", &figure_state_.figure_look_.motion.turn_full},
             {"hud_figure_body_look_lift", &figure_state_.figure_look_.motion.look_lift}}) {
        if (!theme.measure(slot.first, *slot.second) || !std::isfinite(*slot.second)) {
            return fail_config(slot.first);
        }
    }
    if (!(controls.stick_radius > 0.0) || !(controls.walk_share > 0.0)) {
        return fail_config("hud_figure_stick_radius");  // a stick without reach or pace leads no figure
    }
    if (!(figure_state_.figure_look_.motion.turn_rate > 0.0) || !(figure_state_.figure_look_.motion.turn_full > 0.0)) {
        return fail_config("hud_figure_body_turn_rate");  // a body without a turn never follows the course of its port
    }
    if (!(figure_state_.figure_look_.motion.look_lift > 0.0)) {
        return fail_config("hud_figure_body_look_lift");  // the distance to the feet would pick the detail level too fine
    }
    if (!(controls.key_turn_rate > 0.0) || !(controls.key_pitch_rate > 0.0) || !(controls.key_spin_rate > 0.0) ||
        !(controls.key_zoom_rate > 0.0)) {
        return fail_config("hud_figure_keys_turn_rate");  // a key without a rate moves nothing on the desktop
    }
    if (!(tap_ms > 0.0)) {
        return fail_config("hud_gesture_tap_ms");  // a tap without time is never a tap
    }
    controls.tap_s = tap_ms / GODOT_MS_PER_SECOND;
    if (!(word_ms[0] >= 0.0) || !(word_ms[1] > 0.0)) {
        return fail_config("hud_figure_rest_word_fade_ms");  // a word without a fade would vanish in one frame
    }
    controls.rest_word_hold_s = word_ms[0] / GODOT_MS_PER_SECOND;
    controls.rest_word_fade_s = word_ms[1] / GODOT_MS_PER_SECOND;
    if (!(controls.cross_gap >= 0.0) || !(controls.cross_reach > controls.cross_gap)) {
        return fail_config("hud_figure_orbit_cross_reach");  // a cross whose strokes end before they begin draws nothing
    }
    if (!(controls.flag_keep > 0.0)) {
        return fail_config("hud_figure_flag_keep");  // a flag without a distance could touch the stick
    }
    controls.orbit_rest = ::godot::Vector2(static_cast<float>(orbit_rest[0]), static_cast<float>(orbit_rest[1]));
    controls.stick_zone = ::godot::Rect2(static_cast<float>(zone[0]), static_cast<float>(zone[1]),
                                         static_cast<float>(zone[2]), static_cast<float>(zone[3]));
    controls.orbit_zone = ::godot::Rect2(static_cast<float>(zone[4]), static_cast<float>(zone[5]),
                                         static_cast<float>(zone[6]), static_cast<float>(zone[7]));
    controls.stick_rest = ::godot::Vector2(static_cast<float>(rest[0]), static_cast<float>(rest[1]));
    if (!(controls.edge_size > 0.0)) {
        return fail_config("hud_figure_edge_size");  // a warning without a size is never read
    }
    controls.edge_at = ::godot::Vector2(static_cast<float>(edge[0]), static_cast<float>(edge[1]));

    for (const std::pair<const char*, ::godot::Color*>& slot :
         std::initializer_list<std::pair<const char*, ::godot::Color*>>{
             {"FIGURE_STICK_GROUND", &controls.stick_ground},
             {"FIGURE_STICK_RING", &controls.stick_ring},
             {"FIGURE_STICK_KNOB", &controls.stick_knob},
             {"FIGURE_STICK_REST", &controls.stick_rest_ring},
             {"FIGURE_STICK_REST_LABEL", &controls.stick_rest_word},
             {"FIGURE_AREA_EDGE", &controls.edge_ink}}) {
        if (!theme.color(slot.first, *slot.second)) {
            return fail_config(slot.first);
        }
    }

    // THE GLASS OF THE CHUNK EDGE (07.13, usecase:101612 keep figure in loaded area): the red pane where a walking
    // body bumps the edge of the first own chunk; a measure not above 0 would never show the flash
    double glass[5] = {};
    for (const std::pair<const char*, double*>& slot : std::initializer_list<std::pair<const char*, double*>>{
             {"hud_figure_edge_glass_width", &glass[0]}, {"hud_figure_edge_glass_height", &glass[1]},
             {"hud_figure_edge_glass_hold", &glass[2]},  {"hud_figure_edge_glass_fade", &glass[3]},
             {"hud_figure_edge_glass_rim", &glass[4]}}) {
        if (!theme.measure(slot.first, *slot.second) || !std::isfinite(*slot.second) || !(*slot.second > 0.0)) {
            return fail_config(slot.first);
        }
    }
    ::godot::Color glass_ink;
    if (!theme.color("FIGURE_EDGE_GLASS", glass_ink)) {
        return fail_config("FIGURE_EDGE_GLASS");
    }
    figure_state_.figure_glass_ = bind_figure_glass(glass[0], glass[1], glass[2], glass[3], glass[4], glass_ink);

    // the resting stick's word in the label face; the arc, the rail, the focus and the switch bind their own
    std::string failed;
    std::vector<HudRun> runs;
    if (!controls.stick_word.bind_label(theme, failed)) {
        return fail_config(("hud " + failed).c_str());
    }
    if (!theme.words("figure.stick_rest", runs) || !controls.stick_word.set(runs, failed)) {
        return fail_config(failed.empty() ? "figure.stick_rest" : failed.c_str());
    }
    // the resting cross's word on the orbit half in the same face (EXT_2 row 15)
    runs.clear();
    if (!controls.orbit_word.bind_label(theme, failed)) {
        return fail_config(("hud " + failed).c_str());
    }
    if (!theme.words("figure.orbit_rest", runs) || !controls.orbit_word.set(runs, failed)) {
        return fail_config(failed.empty() ? "figure.orbit_rest" : failed.c_str());
    }
    // the rim warning of the head bar in the same face (07-G, RAND DES AREALS)
    runs.clear();
    if (!controls.edge_word.bind_label(theme, failed)) {
        return fail_config(("hud " + failed).c_str());
    }
    if (!theme.words("figure.edge", runs) || !controls.edge_word.set(runs, failed)) {
        return fail_config(failed.empty() ? "figure.edge" : failed.c_str());
    }
    if (!controls.cam_switch.bind(theme, failed) || !controls.focus.bind(theme, failed) ||
        !controls.turn.bind(theme, failed) || !controls.zoom.bind(theme, failed)) {
        return fail_config(("hud " + failed).c_str());
    }
    return true;
}

void VivariumView::draw_figure_hud(UiPen& pen) {
    VivariumFigureControls& controls = figure_state_.figure_controls_;
    controls.camera_drawn = false;  // until the rail stands again in this frame
    if (!controls.led_known) {
        // no figure of this seat: nothing to press, nothing open, no finger holds anything
        controls.focus_open = false;
        controls.focus.close();
        controls.turn.clear();
        for (int64_t* held : {&controls.stick_finger, &controls.orbit_finger, &controls.turn_finger,
                              &controls.zoom_finger, &controls.pinch_finger, &controls.tap_finger}) {
            *held = VivariumFigureControls::NO_FINGER;
        }
        return;
    }
    if (!figure_state_.figure_view_shown_) {
        // the fixed view stands: the arc and the orbit half of the player camera hold no finger; the rail keeps its
        // own, since it sets the fixed view's distance too (EXT_2 row 17)
        for (int64_t* held : {&controls.orbit_finger, &controls.turn_finger, &controls.pinch_finger}) {
            *held = VivariumFigureControls::NO_FINGER;
        }
    }
    UiTextPlace text;
    text.anchor = GODOT_TEXT_ANCHOR_MIDDLE;
    text.still = hud_state_.hud_still_;
    if (!figure_state_.figure_view_shown_) {
        controls.rest_since = hud_state_.hud_clock_;  // both resting words count from the moment the view opens
    }
    // EXT_2 row 15 (Jan 27.11. 20:30): the words of the resting stick and cross stand rest_word_hold_s after the view
    // opened, then fade out over rest_word_fade_s; afterwards the dashed ring and the cross rest without words
    const double word_share =
        1.0 - ase::math::min(1.0, ase::math::max(0.0, (hud_state_.hud_clock_ - controls.rest_since -
                                                        controls.rest_word_hold_s) / controls.rest_word_fade_s));
    controls.rest_word_width = 0.0;
    controls.orbit_word_width = 0.0;
    // PLAN_ASE_VIVARIUM_LANDSCAPE decision 9: the thumb sticks stand in the lower corners of a touch surface only; on
    // the PC mouse and keyboard lead the figure and no stick is drawn (DisplayServer answers the touch surface, also
    // where input_devices/pointing/emulate_touch_from_mouse makes the mouse a thumb)
    const ::godot::DisplayServer* display = ::godot::DisplayServer::get_singleton();
    const bool thumbs = display != nullptr && display->is_touchscreen_available();
    if (figure_state_.figure_view_shown_ && thumbs) {
        pen.draw_set_transform_matrix(hud_state_.hud_frame_);
        if (controls.stick_finger != VivariumFigureControls::NO_FINGER) {
            // the stick under the thumb: its ring where the thumb came down, the knob where it is
            UiSvgOutline ring;
            append_circle(ring, controls.stick_origin, controls.stick_radius);
            svg_fill(pen, ring, controls.stick_ground);
            svg_stroke(pen, ring, controls.stick_ring, controls.stick_line);
            pen.draw_circle(controls.stick_at, static_cast<float>(controls.knob_radius), controls.stick_knob, true);
            pen.draw_set_transform_matrix(::godot::Transform2D());
        } else {
            // the resting stick: a dashed ring with its word, the group at rest_alpha
            UiSvgOutline ring;
            append_circle(ring, controls.stick_rest, controls.stick_radius);
            ::godot::Color dashed = controls.stick_rest_ring;
            dashed.a *= static_cast<float>(controls.rest_alpha);
            svg_stroke_dashed(pen, ring, dashed, controls.stick_line, controls.rest_dash, controls.rest_gap);
            pen.draw_set_transform_matrix(::godot::Transform2D());
            if (word_share > 0.0) {
                text.at = controls.stick_rest + ::godot::Vector2(0.0f, static_cast<float>(controls.rest_label_dy));
                text.size = controls.rest_label_size;
                text.color = controls.stick_rest_word;
                text.opacity = controls.rest_alpha * word_share;
                controls.stick_word.draw(pen, hud_state_.hud_frame_, text);
                controls.rest_word_width =
                    controls.stick_word.width(pen, hud_state_.hud_frame_, controls.rest_label_size);
            }
        }
        pen.draw_set_transform_matrix(hud_state_.hud_frame_);
        if (controls.orbit_finger != VivariumFigureControls::NO_FINGER) {
            // the right thumb (EXT_2 row 15): cross and word go, its ring stands where it came down and the knob
            // follows it at most stick_radius off, as the stick's ring and knob do on the left
            UiSvgOutline ring;
            append_circle(ring, controls.orbit_origin, controls.stick_radius);
            svg_fill(pen, ring, controls.stick_ground);
            svg_stroke(pen, ring, controls.stick_ring, controls.stick_line);
            const ::godot::Vector2 knob =
                controls.orbit_origin + (controls.orbit_at - controls.orbit_origin)
                                            .limit_length(static_cast<float>(controls.stick_radius));
            pen.draw_circle(knob, static_cast<float>(controls.knob_radius), controls.stick_knob, true);
            pen.draw_set_transform_matrix(::godot::Transform2D());
        } else {
            // the resting cross of cam.orbit: four filigree strokes up, down, left and right of its centre, in the
            // resting stick's tone and stroke; its word stands in the free middle until it fades
            ::godot::Color crossed = controls.stick_rest_ring;
            crossed.a *= static_cast<float>(controls.rest_alpha);
            for (const ::godot::Vector2& arm : {::godot::Vector2(0.0f, -1.0f), ::godot::Vector2(0.0f, 1.0f),
                                                ::godot::Vector2(-1.0f, 0.0f), ::godot::Vector2(1.0f, 0.0f)}) {
                pen.draw_line(controls.orbit_rest + arm * static_cast<float>(controls.cross_gap),
                              controls.orbit_rest + arm * static_cast<float>(controls.cross_reach), crossed,
                              static_cast<float>(controls.stick_line), true);
            }
            pen.draw_set_transform_matrix(::godot::Transform2D());
            if (word_share > 0.0) {
                text.at = controls.orbit_rest + ::godot::Vector2(0.0f, static_cast<float>(controls.rest_label_dy));
                text.size = controls.rest_label_size;
                text.color = controls.stick_rest_word;
                text.opacity = controls.rest_alpha * word_share;
                controls.orbit_word.draw(pen, hud_state_.hud_frame_, text);
                controls.orbit_word_width =
                    controls.orbit_word.width(pen, hud_state_.hud_frame_, controls.rest_label_size);
            }
        }
    }

    // RAND DES AREALS (07-G, cam.bound) at the right end of the head bar while ase-physics holds the followed figure at
    // a chunk border of the loaded ground or ase-camera holds the player camera on the rim of the loaded area; the
    // camera record carries both marks and follow_figure keeps them, the fixed view stands on no rim. The touch
    // itself flashes the glass pane where the body met the border (flash_figure_edges, 07.13).
    if (figure_state_.figure_edge_shown_ || figure_state_.figure_bound_shown_) {
        UiTextPlace rim;
        rim.at = controls.edge_at;
        rim.size = controls.edge_size;
        rim.anchor = GODOT_TEXT_ANCHOR_END;
        rim.color = controls.edge_ink;
        rim.opacity = 1.0;
        rim.still = hud_state_.hud_still_;
        controls.edge_word.draw(pen, hud_state_.hud_frame_, rim);
        controls.edge_word_width = controls.edge_word.width(pen, hud_state_.hud_frame_, controls.edge_size);
    }

    // THE FIGURE OF THIS FRAME: its place as the body port reported it, its height as the scene measured its node
    bool placed = false;
    for (const VivariumFigureView& seen : resources_.get_figures()) {
        if (seen.object_id == controls.led) {
            controls.led_at = ::godot::Vector3(static_cast<float>(seen.x), static_cast<float>(seen.y),
                                               static_cast<float>(seen.z));
            placed = true;
            break;
        }
    }
    double height = 0.0;
    controls.led_height = placed && figure_height(scene_state_.scene_, controls.led, height) ? height : 0.0;
    ::godot::Vector3 eye;
    ::godot::Vector2 foot;
    ::godot::Vector2 head;
    const bool shown = placed && hud_state_.hud_anchor_.eye(eye) && hud_state_.hud_anchor_.place(controls.led_at, foot) &&
                       hud_state_.hud_anchor_.place(controls.led_at + ::godot::Vector3(0.0f, static_cast<float>(controls.led_height),
                                                                            0.0f),
                                         head);
    if (shown) {
        // fig.turn under the player camera, laid toward the eye; fig.focus about the figure in every camera
        if (figure_state_.figure_view_shown_ && controls.turn.lay(hud_state_.hud_anchor_, controls.led_at, eye)) {
            controls.turn.draw(pen, hud_state_.hud_frame_, controls.focus_open,
                               controls.turn_finger != VivariumFigureControls::NO_FINGER);
        } else {
            controls.turn.clear();
        }
        FigureFocusFrame now;
        now.foot = foot;
        now.head = head;
        now.led_self = controls.led_self;
        now.elapsed = hud_state_.hud_clock_ - controls.focus_since;
        now.still = hud_state_.hud_still_;
        // the context parts of this frame (the plant card, the fan, the cards at the fire): the soul keeps off them
        VivariumHudPlaces::context_places(hud_state_.hud_, now.taken);
        controls.focus.lay(now);
        if (controls.focus_open) {
            std::string failed;
            if (!controls.focus.draw(pen, hud_state_.hud_frame_, now, failed)) {
                fail_hud(failed);
                return;
            }
        }
    } else {
        // the figure stands behind the camera or not yet in the scene: nothing about it to draw or to hit, and the
        // reach laid under the camera before goes with it (run 20261204-045329: the square of the player camera,
        // x -49 y 138 w 826, stood on after the switch to the fixed view and covered the tap on the birch)
        controls.turn.clear();
        controls.focus.clear();
        controls.focus_open = false;
    }

    // cam.zoom while the player camera stands and its record carries the eye and the aim; the touch reads the
    // distance it drew, so the rail's jump and the pinch start where the knob stands
    const VivariumFigureCameraView& camera = resources_.get_figure_camera();
    if (figure_state_.figure_view_shown_ && camera.known) {
        controls.camera_metres = camera_distance(camera);
        controls.camera_drawn = true;
        std::string failed;
        const bool held = controls.zoom_finger != VivariumFigureControls::NO_FINGER ||
                          controls.pinch_finger != VivariumFigureControls::NO_FINGER;
        if (!controls.zoom.draw(pen, hud_state_.hud_frame_, controls.camera_metres, held, hud_state_.hud_.debug_on(),
                                hud_state_.hud_clock_, failed)) {
            fail_hud(failed);
            return;
        }
    } else if (!figure_state_.figure_view_shown_) {
        // THE RAIL ALSO STANDS IN THE FIXED VIEW (EXT_2 row 17, Jan 27.11. 18:04): the same slider sets the field of
        // view of the fixed camera, on the same rail way and in the same metres: the knob stands at the metres from
        // which the configured field shows the frame, the camera's distance times its widening (zoom_fixed)
        controls.camera_metres = static_cast<double>(scene_state_.scene_camera_.distance_m * scene_state_.zoom_ *
                                                     scene_state_.view_angle_);
        controls.camera_drawn = true;
        std::string failed;
        const bool held = controls.zoom_finger != VivariumFigureControls::NO_FINGER;
        if (!controls.zoom.draw(pen, hud_state_.hud_frame_, controls.camera_metres, held, hud_state_.hud_.debug_on(),
                                hud_state_.hud_clock_, failed)) {
            fail_hud(failed);
            return;
        }
    } else {
        controls.zoom.rest();
    }
}

void VivariumView::draw_cam_mode(UiPen& pen) {
    // cam.mode under the debug button, in every camera of a led figure. It belongs to the group top right under the
    // weather (EXT_2 row 8b), not to cam.zoom: drawn after draw_figure_hud, the view tallies it apart from the rail
    // (R6 292 judges CORPO against cam.zoom; run 20261130-094140 judged this square as the rail)
    VivariumFigureControls& controls = figure_state_.figure_controls_;
    if (!controls.led_known) {
        return;
    }
    controls.cam_switch.draw(pen, hud_state_.hud_frame_, figure_state_.figure_view_shown_);
}

}  // namespace ase::adp::godot
