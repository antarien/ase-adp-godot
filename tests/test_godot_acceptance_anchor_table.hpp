#pragma once

/**
 * ASE ADAPTER TESTS - THE TARGET PLACE OF EVERY HUD ELEMENT E1 TO E62 AND K1 TO K10 OF THE LANDSCAPE PLAN
 *
 * @file        test_godot_acceptance_anchor_table.hpp
 * @design      DSGN_067
 * @brief       One row per element: its exact target on the Pixel 8, the edge it hangs on and the block drawing it
 * @description The targets are the Pixel 8 column (800 x 360 units) of PLAN_ASE_VIVARIUM_LANDSCAPE, element table and
 *              K1 to K10, in the figures of its evidence table landscape_token_rows.tsv. They stand here beside the
 *              judged tokens and never in them. A row names the tokens of a point; a row marked "size" names two sizes
 *              or steps, which are the same on every screen. The plan carries no row E6, E12, E38 and E45. A height
 *              left out (nullptr) belongs to a line of the held thing whose plan height lies on a neighbour: the
 *              overlap criterion judges it (test_godot_acceptance_overlap.hpp). E17 is judged by rule 4.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-28
 * @modified    2026-12-28
 * @version     00.00.00.00001 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

namespace ase::adp::godot::test {

/** The edge an element keeps its distance to on every screen: the left, the middle or the right. */
enum class AnchorSide { Left, Centre, Right };

/** The group of elements one criterion judges; the value is the rule of the scenario hud_anchor_place. */
enum class AnchorGroup { Hand = 1, Head = 2, Rails = 5, Middle = 6 };

/** One target: the element, its tokens, its place on the Pixel 8, its edge and where it is drawn. */
struct AnchorElement {
    AnchorGroup group;
    const char* element;
    const char* x_token;  // nullptr: the plan gives this element no x of its own
    const char* y_token;  // nullptr: no height judged here
    double x;
    double y;
    AnchorSide side;
    const char* call;  // the composer's draw call up to the frame it hands over; nullptr: the block lays its own frame
    const char* file;  // the block's drawing file under adapter/ase-adp-godot/src
};

inline constexpr const char* kCallArc = "arc_.draw(canvas, ";
inline constexpr const char* kCallBand = "band_.draw(canvas, ";
inline constexpr const char* kCallRings = "rings_.draw(canvas, ";
inline constexpr const char* kCallRail = "rail_.draw(canvas, ";
inline constexpr const char* kCallStates = "survival_.draw_states(canvas, ";
inline constexpr const char* kCallBody = "survival_.draw_body(canvas, ";
inline constexpr const char* kCallContext = "survival_.draw_context(canvas, ";
inline constexpr const char* kCallHand = "hand_.draw(canvas, ";
inline constexpr const char* kCallBelt = "belt_.draw(canvas, ";
inline constexpr const char* kCallBag = "bag_icon_.draw(canvas, ";
inline constexpr const char* kCallBars = "bars_.draw(canvas, ";
inline constexpr const char* kCallToast = "toast_.draw(canvas, ";
inline constexpr const char* kCallDebug = "debug_.draw(canvas, ";
inline constexpr const char* kCallSheet = "sheet_.draw(canvas, ";
inline constexpr const char* kCallWindow = "window_.draw(canvas, ";
inline constexpr const char* kCallSigns = "signs_.draw(canvas, ";

inline constexpr AnchorGroup kHand = AnchorGroup::Hand;
inline constexpr AnchorGroup kHead = AnchorGroup::Head;
inline constexpr AnchorGroup kRails = AnchorGroup::Rails;
inline constexpr AnchorGroup kMiddle = AnchorGroup::Middle;
inline constexpr AnchorSide kL = AnchorSide::Left;
inline constexpr AnchorSide kC = AnchorSide::Centre;
inline constexpr AnchorSide kR = AnchorSide::Right;

inline constexpr AnchorElement kAnchors[] = {
    // the hand band
    {kHand, "E29", "hud_band_bars_x", "hud_band_bars_base", 27, 348, kL, kCallBars, "godot_hud_activity_bars_draw.cpp"},
    {kHand, "E29 size", "hud_band_bars_w", "hud_band_bars_h", 4.8, 60, kL, kCallBars, "godot_hud_activity_bars_draw.cpp"},
    {kHand, "E29 sum", "hud_band_bars_text_x", "hud_band_bars_text_y", 27, 283, kL, kCallBars,
     "godot_hud_activity_bars_draw.cpp"},
    {kHand, "E30 left", "hud_hand_divider_left_from", "hud_hand_divider_y", 24, 272, kL, kCallHand,
     "godot_hud_hand_slot.cpp"},
    {kHand, "E30 left end", "hud_hand_divider_left_to", "hud_hand_divider_y", 366, 272, kC, kCallHand,
     "godot_hud_hand_slot.cpp"},
    {kHand, "E30 right", "hud_hand_divider_right_from", "hud_hand_divider_y", 434, 272, kC, kCallHand,
     "godot_hud_hand_slot.cpp"},
    {kHand, "E30 right end", "hud_hand_divider_right_to", "hud_hand_divider_y", 776, 272, kR, kCallHand,
     "godot_hud_hand_slot.cpp"},
    {kHand, "E31", "hud_band_switch_x", "hud_band_switch_y", 378, 264.842, kC, kCallBars,
     "godot_hud_activity_bars_draw.cpp"},
    {kHand, "E31 size", "hud_band_switch_w", "hud_band_switch_h", 44, 14, kL, kCallBars,
     "godot_hud_activity_bars_draw.cpp"},
    {kHand, "E32 K8", "hud_hand_x", "hud_hand_y", 400, 312, kC, kCallHand, "godot_hud_hand_slot.cpp"},
    {kHand, "E33 K8 left", "hud_belt_1_x", "hud_belt_1_y", 355.2, 319, kC, kCallBelt, "godot_hud_belt_holster.cpp"},
    {kHand, "E33 K8 right", "hud_belt_2_x", "hud_belt_2_y", 444.8, 319, kC, kCallBelt, "godot_hud_belt_holster.cpp"},
    {kHand, "K8 size: slots, gap", "hud_belt_count", "hud_belt_slot_gap", 10, 5.333, kL, kCallBelt,
     "godot_hud_belt_holster.cpp"},
    {kHand, "K8 size: half slot, sag", "hud_belt_holster_half", "hud_belt_arc_sag", 10.5, 10, kL, kCallBelt,
     "godot_hud_belt_holster.cpp"},
    {kHand, "K8 arc", "hud_hand_x", "hud_belt_arc_y", 400, 341, kC, kCallBelt, "godot_hud_belt_holster.cpp"},
    {kHand, "E34", "hud_bag_icon_x", "hud_bag_icon_y", 46, 316, kL, kCallBag, "godot_hud_bag_icon.cpp"},
    {kHand, "E35", "hud_hand_title_x", nullptr, 24, 0, kL, kCallHand, "godot_hud_hand_slot.cpp"},
    {kHand, "E36", "hud_hand_reading_x", "hud_hand_reading_label_y", 776, 262.211, kR, kCallHand,
     "godot_hud_hand_slot.cpp"},
    {kHand, "E37", "hud_hand_put_away_x", "hud_hand_put_away_y", 758, 312, kR, kCallHand, "godot_hud_hand_slot.cpp"},
    {kHand, "E37 word", "hud_hand_put_away_x", "hud_hand_put_away_label_y", 758, 328, kR, kCallHand,
     "godot_hud_hand_slot.cpp"},
    {kHand, "E39", "hud_hand_root_text_x", "hud_hand_root_text_y", 776, 303.377, kR, kCallHand,
     "godot_hud_hand_mode.cpp"},
    {kHand, "E40", "hud_hand_x", "hud_hand_toast_y", 400, 264.316, kC, kCallToast, "godot_hud_toast.cpp"},
    {kHand, "E40 busy", "hud_hand_x", "hud_hand_toast_busy_y", 400, 254.316, kC, kCallToast, "godot_hud_toast.cpp"},
    {kHand, "E41 handle", "hud_debug_handle_x", "hud_debug_handle_y", 3, 349, kL, kCallDebug,
     "godot_hud_debug_layer.cpp"},
    {kHand, "E54", "hud_bars_x", "hud_bars_base", 451, 292, kC, kCallBars, "godot_hud_activity_bars_draw.cpp"},
    {kHand, "E54 sum", "hud_bars_text_x", "hud_bars_text_y", 451, 269, kC, kCallBars, "godot_hud_activity_bars_draw.cpp"},
    {kHand, "E55 K6", "hud_hand_x", "hud_hand_hint_y", 400, 257.842, kC, kCallHand, "godot_hud_hand_slot.cpp"},
    {kHand, "E59", "hud_hand_rain_glyph_x", "hud_hand_rain_glyph_y", 28, 257.211, kL, kCallHand,
     "godot_hud_hand_mode.cpp"},
    {kHand, "E59 text", "hud_hand_rain_text_x", "hud_hand_rain_text_y", 38, 258, kL, kCallHand, "godot_hud_hand_mode.cpp"},
    {kHand, "E61", "hud_survival_food_centre_x", "hud_survival_food_centre_y", 46, 316, kL, kCallContext,
     "godot_hud_survival_spoil_ring.cpp"},
    {kHand, "E61 word", "hud_survival_food_word_x", "hud_survival_food_word_y", 46, 288, kL, kCallContext,
     "godot_hud_survival_spoil_ring.cpp"},
    // the head band
    {kHead, "E2", "hud_arc_cx", "hud_arc_cy", 400, -268, kC, kCallArc, "godot_hud_arc_ring.cpp"},
    {kHead, "E46", "hud_arc_cx", "hud_arc_cy", 400, -268, kC, kCallArc, "godot_hud_arc_sign.cpp"},
    {kHead, "E3", "hud_arc_hit_x", "hud_arc_hit_y", 256, 18, kC, kCallArc, "godot_hud_sky_arc.cpp"},
    {kHead, "E4", "hud_arc_needle_x", "hud_arc_needle_top", 400, 20, kC, kCallArc, "godot_hud_arc_needle.cpp"},
    {kHead, "E5 date", "hud_arc_readout_x", "hud_arc_date_y", 405, 91, kC, kCallArc, "godot_hud_arc_readout.cpp"},
    {kHead, "E5 next", "hud_arc_readout_x", "hud_arc_next_y", 405, 100, kC, kCallArc, "godot_hud_arc_readout.cpp"},
    {kHead, "E7 K5", "hud_band_rate_x", "hud_band_rate_y", 738, 12, kR, kCallBand, "godot_hud_ui_frame_rate.cpp"},
    {kHead, "E7 end", "hud_band_rate_right", "hud_band_rate_y", 764, 12, kR, kCallBand, "godot_hud_ui_frame_rate.cpp"},
    {kHead, "E8 E47", "hud_band_sun_x", "hud_band_sun_y", 20, 119, kL, kCallBand, "godot_hud_sky_band.cpp"},
    {kHead, "E8 size", "hud_band_sun_step", "hud_band_sun_size", 5.2, 8.5, kL, kCallBand, "godot_hud_sky_band.cpp"},
    {kHead, "E9", "hud_band_hit_x", "hud_band_hit_y", 8, 110, kL, kCallBand, "godot_hud_sky_band.cpp"},
    {kHead, "E9 width", "hud_band_hit_w", "hud_band_hit_h", 740, 54, kR, kCallBand, "godot_hud_sky_band.cpp"},
    {kHead, "E10 K5", "hud_band_debug_x", "hud_band_debug_y", 780, 12, kR, kCallBand, "godot_hud_sky_band.cpp"},
    {kHead, "E11 K4 DCD", "hud_skill_ring_x", "hud_skill_ring_dcd_y", 780, 42.083, kR, kCallRings,
     "godot_hud_skill_rings_draw.cpp"},
    {kHead, "E11 K4 ACD", "hud_skill_ring_x", "hud_skill_ring_acd_y", 780, 73.167, kR, kCallRings,
     "godot_hud_skill_rings_draw.cpp"},
    {kHead, "E24 K7", "hud_rsm_notice_x", "hud_rsm_notice_y", 9, 15.2, kL, nullptr, "godot_hud_rsm_notice_draw.cpp"},
    {kHead, "E53 K5", "hud_figure_switch_x", "hud_figure_switch_y", 20, 42.083, kL, nullptr,
     "godot_hud_figure_switch.cpp"},
    {kHead, "K5 edge word", "hud_figure_edge_x", "hud_figure_edge_y", 728, 18, kR, nullptr,
     "godot_vivarium_figure_controls.cpp"},
    {kHead, "E62", "hud_weather_spawn_x", "hud_weather_spawn_y", -20, -10, kL, "veil_.draw(canvas, ",
     "godot_hud_weather_veil.cpp"},
    {kHead, "E62 wrap", "hud_weather_wrap_x", nullptr, 820, 0, kR, "veil_.draw(canvas, ", "godot_hud_weather_veil.cpp"},
    // the rails: SINAIS on the left, CORPO on the right on the same heights
    {kRails, "E13 word", "hud_rail_label_x", "hud_rail_label_y", 6.8, 92.25, kL, kCallRail, "godot_hud_ui_edge_rail.cpp"},
    {kRails, "E13 top", "hud_rail_x", "hud_rail_top", 10, 104.85, kL, kCallRail, "godot_hud_ui_edge_rail.cpp"},
    {kRails, "E13 first sign", "hud_rail_x", "hud_rail_dot_y", 10, 112.669, kL, kCallRail, "godot_hud_ui_edge_rail.cpp"},
    {kRails, "E48", "hud_rail_x", "hud_rail_state_y", 10, 142.031, kL, kCallStates, "godot_hud_survival_rail_states.cpp"},
    {kRails, "E13 foot", "hud_rail_x", "hud_rail_bottom", 10, 250.875, kL, kCallRail, "godot_hud_ui_edge_rail.cpp"},
    {kRails, "E13 history", "hud_rail_x", "hud_rail_system_y", 10, 259.875, kL, kCallRail, "godot_hud_ui_edge_rail.cpp"},
    {kRails, "E15 word", "hud_survival_rail_label_x", "hud_survival_rail_label_y", 793.2, 92.25, kR, kCallBody,
     "godot_hud_survival_body_rail_draw.cpp"},
    {kRails, "E15 K1 top", "hud_survival_rail_x", "hud_survival_rail_top", 790, 104.85, kR, kCallBody,
     "godot_hud_survival_body_rail_draw.cpp"},
    {kRails, "E15 E49 K2 first row", "hud_survival_rail_x", "hud_survival_rail_row_y", 790, 112.669, kR, kCallBody,
     "godot_hud_survival_body_rail_draw.cpp"},
    {kRails, "K2 size: glyph, row step", "hud_survival_rail_glyph_size", "hud_survival_rail_row_step", 5.5, 24.534, kL,
     kCallBody, "godot_hud_survival_body_rail_draw.cpp"},
    {kRails, "E15 foot", "hud_survival_rail_x", "hud_survival_rail_bottom", 790, 250.875, kR, kCallBody,
     "godot_hud_survival_body_rail_draw.cpp"},
    {kRails, "K3 name", "hud_survival_rail_name_x", nullptr, 778, 0, kR, kCallBody,
     "godot_hud_survival_body_rail_draw.cpp"},
    {kRails, "K3 number", "hud_survival_rail_number_x", nullptr, 736, 0, kR, kCallBody,
     "godot_hud_survival_body_rail_draw.cpp"},
    {kRails, "K3 track", "hud_survival_rail_track_left", "hud_survival_rail_track_dy", 736, 9, kR, kCallBody,
     "godot_hud_survival_body_rail_draw.cpp"},
    {kRails, "K3 track end", "hud_survival_rail_track_right", nullptr, 780, 0, kR, kCallBody,
     "godot_hud_survival_body_rail_draw.cpp"},
    {kRails, "E16", "hud_survival_comfort_left", nullptr, 717, 0, kR, kCallContext, "godot_hud_survival_warmth_scale.cpp"},
    {kRails, "E16 end", "hud_survival_comfort_right", nullptr, 754.5, 0, kR, kCallContext,
     "godot_hud_survival_warmth_scale.cpp"},
    {kRails, "E49 size: word offsets", "hud_survival_water_word_dx", "hud_survival_water_word_dy", 10, -4, kL,
     kCallContext, "godot_hud_survival_water_mark.cpp"},
    {kRails, "E60", "hud_survival_air_glyph_x", "hud_survival_air_glyph_dy", 716, 20, kR, kCallContext,
     "godot_hud_survival_air_mark.cpp"},
    {kRails, "E60 word", "hud_survival_air_word_x", "hud_survival_air_word_dy", 726, 23, kR, kCallContext,
     "godot_hud_survival_air_mark.cpp"},
    // the frame, the free middle with its rings, windows and cards, and the thumb zones in the lower corners
    {kMiddle, "E1 size: frame", "hud_frame_width", "hud_frame_height", 360, 640, kL, nullptr, "godot_vivarium_hud.cpp"},
    {kMiddle, "E18", "hud_world_hit_x", "hud_world_hit_y", 24, 168, kL, nullptr, "godot_hud_compose.cpp"},
    {kMiddle, "E18 width", "hud_world_hit_w", "hud_world_hit_h", 776, 100, kR, nullptr, "godot_hud_compose.cpp"},
    {kMiddle, "E19 zone", "hud_figure_stick_zone_x", "hud_figure_stick_zone_y", 0, 158.7, kL, nullptr,
     "godot_vivarium_figure_controls.cpp"},
    {kMiddle, "E19 ring", "hud_figure_stick_rest_x", "hud_figure_stick_rest_y", 90, 265.1, kL, nullptr,
     "godot_vivarium_figure_controls.cpp"},
    {kMiddle, "E20 zone", "hud_figure_orbit_zone_x", "hud_figure_orbit_zone_y", 620, 158.7, kR, nullptr,
     "godot_vivarium_figure_controls.cpp"},
    {kMiddle, "E20 cross", "hud_figure_orbit_rest_x", "hud_figure_orbit_rest_y", 710, 265.1, kR, nullptr,
     "godot_vivarium_figure_controls.cpp"},
    {kMiddle, "E21", "hud_year_x", "hud_year_y", 400, 149.1, kC, kCallSheet, "godot_hud_year_ring.cpp"},
    {kMiddle, "E22", "hud_year_x", "hud_year_y", 400, 149.1, kC, kCallSheet, "godot_hud_day_ring.cpp"},
    {kMiddle, "E22 size: ring", "hud_day_radius", "hud_year_radius", 56, 96, kL, kCallSheet, "godot_hud_day_ring.cpp"},
    {kMiddle, "E23", "hud_sys_x", "hud_sys_y", 400, 219.6, kC, "system_.draw(canvas, ", "godot_hud_system_ring.cpp"},
    {kMiddle, "E25 title", nullptr, "hud_focus_title_y", 0, 189.943, kL, "focus_.draw(canvas, ",
     "godot_hud_focus_cluster.cpp"},
    {kMiddle, "E25 rows", "hud_focus_row_value_x", "hud_focus_row_y", 790, 197.277, kR, "focus_.draw(canvas, ",
     "godot_hud_focus_cluster.cpp"},
    {kMiddle, "E26 spine", "hud_rack_spine_x", "hud_rack_spine_top", 44, 194.434, kL, "rack_.draw_list(canvas, ",
     "godot_hud_tool_rack.cpp"},
    {kMiddle, "E26 title", "hud_rack_title_x", "hud_rack_title_y", 58, 189.627, kL, "rack_.draw_list(canvas, ",
     "godot_hud_tool_rack.cpp"},
    {kMiddle, "E26 rows", nullptr, "hud_rack_row_y", 0, 198.135, kL, "rack_.draw_list(canvas, ",
     "godot_hud_tool_rack.cpp"},
    {kMiddle, "E27 K9", "hud_pouch_x", "hud_pouch_y", 564, 100, kR, kCallWindow, "godot_hud_bag_window.cpp"},
    {kMiddle, "E27 K9 size", "hud_pouch_w", "hud_pouch_h", 140, 140, kL, kCallWindow, "godot_hud_bag_window.cpp"},
    {kMiddle, "E28 K9", "hud_bag_x", "hud_bag_y", 564, 100, kR, kCallWindow, "godot_hud_bag_window.cpp"},
    {kMiddle, "E28 K9 size", "hud_bag_w", "hud_bag_h", 140, 140, kL, kCallWindow, "godot_hud_bag_window.cpp"},
    {kMiddle, "E43", nullptr, "hud_window_max_bottom", 0, 240, kL, kCallWindow, "godot_hud_bag_window_look.cpp"},
    {kMiddle, "E41 row", "hud_debug_x", "hud_debug_y", 20, 241.158, kL, kCallDebug, "godot_hud_debug_layer.cpp"},
    {kMiddle, "E41 fold", "hud_debug_fold_x", "hud_debug_drawer_y", 786, 228, kR, kCallDebug, "godot_hud_debug_layer.cpp"},
    {kMiddle, "E42", nullptr, "hud_survival_fire_anchor_y", 0, 232.474, kL, kCallContext,
     "godot_hud_survival_fire_card_draw.cpp"},
    {kMiddle, "E42 K10", nullptr, "hud_survival_fire_elbow_y", 0, 240.368, kL, kCallContext,
     "godot_hud_survival_fire_card_draw.cpp"},
    {kMiddle, "E50", nullptr, "hud_survival_rest_anchor_y", 0, 239.579, kL, kCallContext,
     "godot_hud_survival_rest_card.cpp"},
    {kMiddle, "E50 elbow", nullptr, "hud_survival_rest_elbow_y", 0, 228.526, kL, kCallContext,
     "godot_hud_survival_rest_card.cpp"},
    {kMiddle, "E51 K10 room", "hud_flag_room_left", "hud_flag_room_top", 28, 168, kL, kCallSigns,
     "godot_hud_sign_marker.cpp"},
    {kMiddle, "E51 K10 room end", "hud_flag_room_right", "hud_flag_room_bottom", 776, 268, kR, kCallSigns,
     "godot_hud_sign_marker.cpp"},
    {kMiddle, "E52 K10 size: offsets", "hud_sign_offer_label_dx", "hud_sign_elbow_dy", 21, -26, kL, kCallSigns,
     "godot_hud_sign_reading.cpp"},
    {kMiddle, "E56 K10", nullptr, "hud_select_min_y", 0, 171.421, kL, "select_.draw(canvas, ",
     "godot_hud_select_label.cpp"},
    {kMiddle, "E56 K10 size: rise", nullptr, "hud_select_rise", 0, 18, kL, "select_.draw(canvas, ",
     "godot_hud_select_label.cpp"},
    {kMiddle, "E57", "hud_forecast_x", "hud_forecast_glyph_y", 40, 239.921, kL, kCallSheet, "godot_hud_forecast_strip.cpp"},
    {kMiddle, "E57 source", "hud_forecast_source_x", nullptr, 776, 0, kR, kCallSheet, "godot_hud_forecast_strip.cpp"},
    {kMiddle, "E58", "hud_sheet_x", "hud_sheet_title_y", 24, 172.316, kL, kCallSheet, "godot_hud_calendar_sheet.cpp"},
    {kMiddle, "E58 close", "hud_sheet_close_x", "hud_sheet_close_y", 778, 182.7, kR, kCallSheet,
     "godot_hud_calendar_sheet.cpp"},
    {kMiddle, "E58 glass", "hud_glass_x", "hud_glass_y", 36, 260.579, kL, kCallSheet, "godot_hud_hourglass.cpp"},
};

/** One rectangle of vivarium_start.json, layout.zones (E14), in logical pixels of the 720 x 1280 frame. */
struct AnchorZone {
    const char* name;
    double box[4];
};

inline constexpr AnchorZone kAnchorZones[] = {{"band", {0, 0, 720, 336}},
                                              {"rail", {0, 336, 56, 612}},
                                              {"world", {56, 336, 664, 760}},
                                              {"hand", {0, 1096, 720, 184}}};

inline constexpr double kAnchorSurface[2] = {2400.0, 1080.0};  // E44: the logical surface is the Pixel 8 held across

}  // namespace ase::adp::godot::test
