#pragma once

/**
 * ASE ADAPTER TESTS - THE TARGET PLACE OF EVERY HUD ELEMENT E1 TO E62 AND K1 TO K10 OF THE LANDSCAPE PLAN
 *
 * @file        test_godot_acceptance_uxd_rows.hpp
 * @design      DSGN_067
 * @brief       The parts of each element with their exact target on the Pixel 8, their edge and their drawing block
 * @description ONE ELEMENT, ONE CRITERION: the param element of the scenario hud_element_place is the number of the
 *              criterion AC-AVT-ADP-GODOT-UXD-NNNN and picks the rows here by their code. E n is n, K n is 100 + n, the
 *              belt slot n (keys 1 to 9 and 0, from the left) is 330 + n. The targets are the Pixel 8 column (800 x 360
 *              units) of PLAN_ASE_VIVARIUM_LANDSCAPE, element table and K1 to K10, in the figures of its evidence table
 *              landscape_token_rows.tsv; they stand here beside the judged tokens and never in them. A target height
 *              names the anchor area too: the head band ends at 168, the hand band's rule stands at 272 of 360. The
 *              lines of the held thing (E35, E36, E39, E59) keep their portrait distance to that rule, as the plan's
 *              hint line does: squeezed, the plan lays them on each other. The codes 1, 14, 17, 29, 44, 104 and the
 *              slots carry a computed part (test_godot_acceptance_uxd.hpp). The plan has no row E6, E12, E38 and E45.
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

/** What a part keeps on every screen: its distance to the left edge, the middle or the right edge, or a plain size. */
enum class UxdSide { Left, Centre, Right, Size };

/** Where a part is drawn: the composer's call up to the frame it hands over (nullptr: the block lays its own frame). */
struct UxdDraw {
    const char* call;
    const char* file;  // the block's drawing file under adapter/ase-adp-godot/src
};

/** One part of an element: its tokens (nullptr: the plan gives it no such place) and its target on the Pixel 8. */
struct UxdRow {
    int element;
    const char* x_token;
    const char* y_token;
    double x;
    double y;
    UxdSide side;
    const UxdDraw& draw;
};

inline constexpr UxdDraw kArcRing{"arc_.draw(canvas, ", "godot_hud_arc_ring.cpp"};
inline constexpr UxdDraw kArcSign{"arc_.draw(canvas, ", "godot_hud_arc_sign.cpp"};
inline constexpr UxdDraw kArcHit{"arc_.draw(canvas, ", "godot_hud_sky_arc.cpp"};
inline constexpr UxdDraw kArcNeedle{"arc_.draw(canvas, ", "godot_hud_arc_needle.cpp"};
inline constexpr UxdDraw kArcRead{"arc_.draw(canvas, ", "godot_hud_arc_readout.cpp"};
inline constexpr UxdDraw kBand{"band_.draw(canvas, ", "godot_hud_sky_band.cpp"};
inline constexpr UxdDraw kRate{"band_.draw(canvas, ", "godot_hud_ui_frame_rate.cpp"};
inline constexpr UxdDraw kRings{"rings_.draw(canvas, ", "godot_hud_skill_rings_draw.cpp"};
inline constexpr UxdDraw kRail{"rail_.draw(canvas, ", "godot_hud_ui_edge_rail.cpp"};
inline constexpr UxdDraw kStates{"survival_.draw_states(canvas, ", "godot_hud_survival_rail_states.cpp"};
inline constexpr UxdDraw kBody{"survival_.draw_body(canvas, ", "godot_hud_survival_body_rail_draw.cpp"};
inline constexpr UxdDraw kWarmth{"survival_.draw_context(canvas, ", "godot_hud_survival_warmth_scale.cpp"};
inline constexpr UxdDraw kWater{"survival_.draw_context(canvas, ", "godot_hud_survival_water_mark.cpp"};
inline constexpr UxdDraw kAir{"survival_.draw_context(canvas, ", "godot_hud_survival_air_mark.cpp"};
inline constexpr UxdDraw kSpoil{"survival_.draw_context(canvas, ", "godot_hud_survival_spoil_ring.cpp"};
inline constexpr UxdDraw kFire{"survival_.draw_context(canvas, ", "godot_hud_survival_fire_card_draw.cpp"};
inline constexpr UxdDraw kRest{"survival_.draw_context(canvas, ", "godot_hud_survival_rest_card.cpp"};
inline constexpr UxdDraw kHand{"hand_.draw(canvas, ", "godot_hud_hand_slot.cpp"};
inline constexpr UxdDraw kMode{"hand_.draw(canvas, ", "godot_hud_hand_mode.cpp"};
inline constexpr UxdDraw kBelt{"belt_.draw(canvas, ", "godot_hud_belt_holster.cpp"};
inline constexpr UxdDraw kBag{"bag_icon_.draw(canvas, ", "godot_hud_bag_icon.cpp"};
inline constexpr UxdDraw kBars{"bars_.draw(canvas, ", "godot_hud_activity_bars_draw.cpp"};
inline constexpr UxdDraw kToast{"toast_.draw(canvas, ", "godot_hud_toast.cpp"};
inline constexpr UxdDraw kDebug{"debug_.draw(canvas, ", "godot_hud_debug_layer.cpp"};
inline constexpr UxdDraw kYear{"sheet_.draw(canvas, ", "godot_hud_year_ring.cpp"};
inline constexpr UxdDraw kDay{"sheet_.draw(canvas, ", "godot_hud_day_ring.cpp"};
inline constexpr UxdDraw kSheet{"sheet_.draw(canvas, ", "godot_hud_calendar_sheet.cpp"};
inline constexpr UxdDraw kGlass{"sheet_.draw(canvas, ", "godot_hud_hourglass.cpp"};
inline constexpr UxdDraw kForecast{"sheet_.draw(canvas, ", "godot_hud_forecast_strip.cpp"};
inline constexpr UxdDraw kSystem{"system_.draw(canvas, ", "godot_hud_system_ring.cpp"};
inline constexpr UxdDraw kFocus{"focus_.draw(canvas, ", "godot_hud_focus_cluster.cpp"};
inline constexpr UxdDraw kRack{"rack_.draw_list(canvas, ", "godot_hud_tool_rack.cpp"};
inline constexpr UxdDraw kWindow{"window_.draw(canvas, ", "godot_hud_bag_window.cpp"};
inline constexpr UxdDraw kSigns{"signs_.draw(canvas, ", "godot_hud_sign_marker.cpp"};
inline constexpr UxdDraw kReading{"signs_.draw(canvas, ", "godot_hud_sign_reading.cpp"};
inline constexpr UxdDraw kSelect{"select_.draw(canvas, ", "godot_hud_select_label.cpp"};
inline constexpr UxdDraw kVeil{"veil_.draw(canvas, ", "godot_hud_weather_veil.cpp"};
inline constexpr UxdDraw kSwitch{nullptr, "godot_hud_figure_switch.cpp"};
inline constexpr UxdDraw kZoom{nullptr, "godot_hud_figure_zoom.cpp"};
inline constexpr UxdDraw kNotice{nullptr, "godot_hud_rsm_notice_draw.cpp"};
inline constexpr UxdDraw kThumb{nullptr, "godot_vivarium_figure_controls.cpp"};
inline constexpr UxdDraw kWorld{nullptr, "godot_hud_compose.cpp"};

inline constexpr UxdSide kL = UxdSide::Left;
inline constexpr UxdSide kC = UxdSide::Centre;
inline constexpr UxdSide kR = UxdSide::Right;
inline constexpr UxdSide kS = UxdSide::Size;

inline constexpr UxdRow kUxdRows[] = {
    {1, "hud_frame_width", "hud_frame_height", 360, 640, kS, kWorld},
    {2, "hud_arc_cx", "hud_arc_cy", 400, -268, kC, kArcRing},
    {3, "hud_arc_hit_x", "hud_arc_hit_y", 256, 18, kC, kArcHit},
    {3, "hud_arc_hit_w", "hud_arc_hit_h", 276, 82, kS, kArcHit},
    {4, "hud_arc_needle_x", "hud_arc_needle_top", 400, 20, kC, kArcNeedle},
    {5, "hud_arc_readout_x", "hud_arc_date_y", 405, 91, kC, kArcRead},
    {5, "hud_arc_readout_x", "hud_arc_next_y", 405, 100, kC, kArcRead},
    {7, "hud_band_rate_x", "hud_band_rate_y", 738, 12, kR, kRate},
    {7, "hud_band_rate_right", "hud_band_rate_y", 764, 12, kR, kRate},
    {8, "hud_band_sun_x", "hud_band_sun_y", 20, 119, kL, kBand},
    {8, "hud_band_sun_step", "hud_band_sun_size", 5.2, 8.5, kS, kBand},
    {9, "hud_band_hit_x", "hud_band_hit_y", 8, 110, kL, kBand},
    {9, "hud_band_hit_w", nullptr, 740, 0, kR, kBand},
    {10, "hud_band_debug_x", "hud_band_debug_y", 780, 12, kR, kBand},
    {11, "hud_skill_ring_x", "hud_skill_ring_dcd_y", 780, 42.083, kR, kRings},
    {11, "hud_skill_ring_x", "hud_skill_ring_acd_y", 780, 73.167, kR, kRings},
    {13, "hud_rail_label_x", "hud_rail_label_y", 6.8, 92.25, kL, kRail},
    {13, "hud_rail_x", "hud_rail_top", 10, 104.85, kL, kRail},
    {13, "hud_rail_x", "hud_rail_dot_y", 10, 112.669, kL, kRail},
    {13, "hud_rail_x", "hud_rail_bottom", 10, 250.875, kL, kRail},
    {13, "hud_rail_x", "hud_rail_system_y", 10, 259.875, kL, kRail},
    {15, "hud_survival_rail_label_x", "hud_survival_rail_label_y", 793.2, 92.25, kR, kBody},
    {15, "hud_survival_rail_x", "hud_survival_rail_top", 790, 104.85, kR, kBody},
    {15, "hud_survival_rail_x", "hud_survival_rail_bottom", 790, 250.875, kR, kBody},
    {16, "hud_survival_comfort_left", nullptr, 717, 0, kR, kWarmth},
    {16, "hud_survival_comfort_right", nullptr, 754.5, 0, kR, kWarmth},
    // E17: on CORPO's axis; its plus stands half a sign under CORPO's pulse (K2), its foot at 314 (computed)
    {17, "hud_figure_zoom_x", "hud_figure_zoom_top", 790, 282.075, kR, kZoom},
    {18, "hud_world_hit_x", "hud_world_hit_y", 24, 168, kL, kWorld},
    {18, "hud_world_hit_w", nullptr, 776, 0, kR, kWorld},
    {18, nullptr, "hud_world_hit_h", 0, 100, kS, kWorld},
    {19, "hud_figure_stick_zone_x", "hud_figure_stick_zone_y", 0, 158.7, kL, kThumb},
    {19, "hud_figure_stick_rest_x", "hud_figure_stick_rest_y", 90, 265.1, kL, kThumb},
    {20, "hud_figure_orbit_zone_x", "hud_figure_orbit_zone_y", 620, 158.7, kR, kThumb},
    {20, "hud_figure_orbit_rest_x", "hud_figure_orbit_rest_y", 710, 265.1, kR, kThumb},
    {21, "hud_year_x", "hud_year_y", 400, 149.1, kC, kYear},
    {21, "hud_year_radius", nullptr, 96, 0, kS, kYear},
    {22, "hud_year_x", "hud_year_y", 400, 149.1, kC, kDay},
    {22, "hud_day_radius", nullptr, 56, 0, kS, kDay},
    {23, "hud_sys_x", "hud_sys_y", 400, 219.6, kC, kSystem},
    {24, "hud_rsm_notice_x", "hud_rsm_notice_y", 9, 15.2, kL, kNotice},
    {25, nullptr, "hud_focus_title_y", 0, 189.943, kL, kFocus},
    {25, "hud_focus_row_value_x", "hud_focus_row_y", 790, 197.277, kR, kFocus},
    {26, "hud_rack_spine_x", "hud_rack_spine_top", 44, 194.434, kL, kRack},
    {26, "hud_rack_title_x", "hud_rack_title_y", 58, 189.627, kL, kRack},
    {26, nullptr, "hud_rack_row_y", 0, 198.135, kL, kRack},
    {27, "hud_pouch_x", "hud_pouch_y", 564, 100, kR, kWindow},
    {28, "hud_bag_x", "hud_bag_y", 564, 100, kR, kWindow},
    {29, "hud_band_bars_x", "hud_band_bars_base", 131, 348, kL, kBars},  // between the fixed stick ring and the cross
    {29, "hud_band_bars_text_x", "hud_band_bars_text_y", 27, 283, kL, kBars},
    {29, "hud_band_bars_w", "hud_band_bars_h", 4.8, 60, kS, kBars},
    {30, "hud_hand_divider_left_from", "hud_hand_divider_y", 24, 272, kL, kHand},
    {30, "hud_hand_divider_left_to", "hud_hand_divider_y", 366, 272, kC, kHand},
    {30, "hud_hand_divider_right_from", "hud_hand_divider_y", 434, 272, kC, kHand},
    {30, "hud_hand_divider_right_to", "hud_hand_divider_y", 776, 272, kR, kHand},
    {31, "hud_band_switch_x", "hud_band_switch_y", 378, 264.842, kC, kBars},
    {31, "hud_band_switch_w", "hud_band_switch_h", 44, 14, kS, kBars},
    {32, "hud_hand_x", "hud_hand_y", 400, 312, kC, kHand},
    {32, "hud_hand_radius", nullptr, 16.1, 0, kS, kHand},
    {33, "hud_belt_1_x", "hud_belt_1_y", 355.2, 319, kC, kBelt},
    {33, "hud_belt_2_x", "hud_belt_2_y", 444.8, 319, kC, kBelt},
    {34, "hud_bag_icon_x", "hud_bag_icon_y", 46, 317.5, kL, kBag},  // clear of the fixed stick ring
    {34, "hud_bag_icon_radius", "hud_bag_icon_load_dy", 21, 31, kS, kBag},
    {35, "hud_hand_title_x", "hud_hand_title_y", 24, 246, kL, kHand},
    {36, "hud_hand_reading_x", "hud_hand_reading_label_y", 776, 246, kR, kHand},
    {36, "hud_hand_reading_x", "hud_hand_reading_value_y", 776, 260, kR, kHand},
    {37, "hud_hand_put_away_x", "hud_hand_put_away_y", 758, 312, kR, kHand},
    {37, "hud_hand_put_away_x", "hud_hand_put_away_label_y", 758, 328, kR, kHand},
    {39, "hud_hand_root_text_x", "hud_hand_root_text_y", 776, 223, kR, kMode},
    {40, "hud_hand_x", "hud_hand_toast_y", 400, 264.316, kC, kToast},
    {40, "hud_hand_x", "hud_hand_toast_busy_y", 400, 254.316, kC, kToast},
    {41, "hud_debug_x", "hud_debug_y", 20, 241.158, kL, kDebug},
    {41, "hud_debug_fold_x", "hud_debug_drawer_y", 786, 228, kR, kDebug},
    {41, "hud_debug_handle_x", "hud_debug_handle_y", 3, 349, kL, kDebug},
    {42, nullptr, "hud_survival_fire_anchor_y", 0, 232.474, kL, kFire},
    {42, nullptr, "hud_survival_fire_elbow_y", 0, 240.368, kL, kFire},
    {43, nullptr, "hud_window_max_bottom", 0, 240, kL, kWindow},
    {46, "hud_arc_cx", "hud_arc_cy", 400, -268, kC, kArcSign},
    {47, "hud_band_sun_x", "hud_band_sun_y", 20, 119, kL, kBand},
    {48, "hud_rail_x", "hud_rail_state_y", 10, 142.031, kL, kStates},
    {49, "hud_survival_rail_x", nullptr, 790, 0, kR, kWater},
    {49, "hud_survival_water_word_dx", "hud_survival_water_word_dy", 10, -4, kS, kWater},
    {50, nullptr, "hud_survival_rest_anchor_y", 0, 239.579, kL, kRest},
    {50, nullptr, "hud_survival_rest_elbow_y", 0, 228.526, kL, kRest},
    {51, "hud_flag_room_left", "hud_flag_room_top", 28, 168, kL, kSigns},
    {51, "hud_flag_room_right", "hud_flag_room_bottom", 776, 268, kR, kSigns},
    {52, "hud_sign_offer_label_dx", nullptr, 21, 0, kS, kReading},
    {53, "hud_figure_switch_x", "hud_figure_switch_y", 20, 42.083, kL, kSwitch},
    {54, "hud_bars_x", "hud_bars_base", 451, 292, kC, kBars},
    {54, "hud_bars_text_x", "hud_bars_text_y", 451, 269, kC, kBars},
    {55, "hud_hand_x", "hud_hand_hint_y", 400, 257.842, kC, kHand},
    {56, nullptr, "hud_select_min_y", 0, 171.421, kL, kSelect},
    {57, "hud_forecast_x", "hud_forecast_glyph_y", 40, 239.921, kL, kForecast},
    {57, "hud_forecast_source_x", nullptr, 776, 0, kR, kForecast},
    {58, "hud_sheet_x", "hud_sheet_title_y", 24, 172.316, kL, kSheet},
    {58, "hud_sheet_close_x", "hud_sheet_close_y", 778, 182.7, kR, kSheet},
    {58, "hud_glass_x", "hud_glass_y", 36, 260.579, kL, kGlass},
    {59, "hud_hand_rain_glyph_x", "hud_hand_rain_glyph_y", 28, 227, kL, kMode},
    {59, "hud_hand_rain_text_x", "hud_hand_rain_text_y", 38, 230, kL, kMode},
    {60, "hud_survival_air_glyph_x", nullptr, 716, 0, kR, kAir},
    {60, "hud_survival_air_word_x", "hud_survival_air_row_y", 726, 128, kR, kAir},
    {61, "hud_survival_food_centre_x", "hud_survival_food_centre_y", 46, 316, kL, kSpoil},
    {61, "hud_survival_food_word_x", "hud_survival_food_word_y", 46, 288, kL, kSpoil},
    {62, "hud_weather_spawn_x", "hud_weather_spawn_y", -20, -10, kL, kVeil},
    {62, "hud_weather_wrap_x", nullptr, 820, 0, kR, kVeil},
    // the corrections K1 to K10
    {101, "hud_survival_rail_x", "hud_survival_rail_row_y", 790, 112.669, kR, kBody},
    {101, "hud_survival_rail_x", "hud_rail_system_y", 790, 259.875, kR, kBody},
    {102, "hud_rail_dot_step", "hud_rail_state_step", 12.375, 12.375, kS, kRail},
    {102, nullptr, "hud_survival_rail_row_step", 0, 24.534, kS, kBody},
    {103, "hud_survival_rail_name_x", nullptr, 778, 0, kR, kBody},
    {103, "hud_survival_rail_number_x", nullptr, 736, 0, kR, kBody},
    {103, "hud_survival_rail_track_left", nullptr, 736, 0, kR, kBody},
    {103, "hud_survival_rail_track_right", nullptr, 780, 0, kR, kBody},
    {105, "hud_figure_edge_x", "hud_figure_edge_y", 728, 18, kR, kThumb},
    {106, "hud_hand_title_x", "hud_hand_hint_line_y", 24, 258.042, kL, kHand},
    {107, "hud_rsm_notice_anchor", "hud_rsm_notice_size", 0, 6.4, kS, kNotice},
    {108, "hud_belt_count", "hud_belt_slot_gap", 10, 5.333, kS, kBelt},
    {108, "hud_belt_holster_half", "hud_belt_arc_reach", 10.5, 21.7, kS, kBelt},
    {108, "hud_belt_arc_sag", nullptr, 10, 0, kS, kBelt},
    {108, "hud_hand_x", "hud_belt_arc_y", 400, 341, kC, kBelt},
    {109, "hud_pouch_w", "hud_pouch_h", 140, 140, kS, kWindow},
    {109, "hud_bag_w", "hud_bag_h", 140, 140, kS, kWindow},
    {110, nullptr, "hud_sign_elbow_dy", 0, -26, kS, kReading},
    {110, nullptr, "hud_select_rise", 0, 18, kS, kSelect},
};

/** The middles of the ten belt slots on the Pixel 8, from the left, and their height (K8). */
inline constexpr double kUxdSlots[] = {249.867, 276.2, 302.533, 328.867, 355.2,
                                       444.8, 471.133, 497.467, 523.8, 550.133};
inline constexpr double kUxdSlotY = 319.0;

/** The rectangles of vivarium_start.json, layout.zones (E14), in logical pixels of the 720 x 1280 frame. */
struct UxdZone {
    const char* name;
    double box[4];
};

inline constexpr UxdZone kUxdZones[] = {{"band", {0, 0, 720, 336}},
                                        {"rail", {0, 336, 56, 612}},
                                        {"world", {56, 336, 664, 760}},
                                        {"hand", {0, 1096, 720, 184}}};

inline constexpr double kUxdSurface[2] = {2400.0, 1080.0};  // E44: the logical surface is the Pixel 8 held across

// The files that answer a finger on the lower band: the tap, the told places, the areas no world sign covers, the
// put-away swipe, the frame's drag, and the drop places of the bridge.
inline constexpr const char* kUxdTapFiles[] = {
    "godot_hud_compose_hit.cpp", "godot_hud_compose_place.cpp", "godot_hud_compose_place_taken.cpp",
    "godot_hud_compose_gesture.cpp", "godot_hud_compose.cpp", "godot_hud_drag_layer.cpp",
    "godot_vivarium_hud_place.cpp"};

/** The place an element answers a tap at: the composer's question to its block, its tokens and its target. */
struct UxdTap {
    int element;
    const char* call;
    const char* file;  // the block's file that answers the question
    const char* x_token;
    const char* y_token;
    double x;
    double y;
    UxdSide side;
};

inline constexpr const char* kUxdBeltTap = "belt_.hit(";
inline constexpr const char* kUxdBeltTapFile = "godot_hud_belt_holster.cpp";

inline constexpr UxdTap kUxdTaps[] = {
    {29, "bars_.hit(", "godot_hud_activity_bars_draw.cpp", "hud_band_bars_x", "hud_band_bars_base", 131, 348, kL},
    {31, "bars_.switch_hit(", "godot_hud_activity_bars_draw.cpp", "hud_band_switch_x", "hud_band_switch_y", 378,
     264.842, kC},
    {32, "hand_.hit(", "godot_hud_hand_slot.cpp", "hud_hand_x", "hud_hand_y", 400, 312, kC},
    {34, "bag_icon_.hit(", "godot_hud_bag_icon.cpp", "hud_bag_icon_x", "hud_bag_icon_y", 46, 317.5, kL},
    {37, "hand_.hit(", "godot_hud_hand_slot.cpp", "hud_hand_put_away_hit_x", "hud_hand_put_away_hit_y", 740, 294, kR},
};

}  // namespace ase::adp::godot::test
