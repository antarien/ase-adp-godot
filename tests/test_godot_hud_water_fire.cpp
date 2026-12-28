/**
 * ASE ADAPTER TESTS - THE WATER MARKS AND THE FIRE CARD STAND IN THE WORLD, WITHOUT GODOT
 *
 * @file        test_godot_hud_water_fire.cpp
 * @design      DSGN_067
 * @brief       Pins that the water marks stand along every brook about every 3 to 4 m and at every vessel that holds
 *              water, never on a fixed point of the screen, and that the fire card FOGUEIRA hangs on the fire in the
 *              world, opens only on a tap on the fire or while the figure works it, its leader running from the fire,
 *              as PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 13f, 133, 16 and 16a order them
 * @description Host test ase-adp-godot-waterfire-test. brook_spots and vessel_spots are the places of the marks
 *              (godot_vivarium_hud_water_places_pure.cpp); the test calls them with beds and gear of its own. The
 *              projection through the HUD's anchor and the card's drawing need Godot, so the test reads their sources
 *              in the tree and SHA's theme.css: a guard that falls away fails here and never only in the window.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-29
 * @modified    2026-12-28
 * @version     00.00.01.00005 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_flag_pure.hpp>
#include <ase/adp/godot/godot_vivarium_hud_water_places_pure.hpp>
#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>

#include <cstddef>
#include <string>
#include <vector>

namespace {

// a file of the tree, from the adapter's folder
std::string tree_text(const char* relative) {
    const std::string adapter = std::string(ASE_ADP_GODOT_DIR);
    return ase::fileio::read_text(ase::fileio::path_join(adapter, relative));
}

// true when `source` holds `needle`
bool holds(const std::string& source, const char* needle) {
    return source.find(needle) != std::string::npos;
}

// the fire card's record and its drawing: SurvivalFireCard is cut into godot_hud_survival_fire_card.cpp and
// godot_hud_survival_fire_card_draw.cpp (its measure stands apart), so what it does stands only in the union;
// empty when either part is missing, so a part lost never passes as a card without the line
std::string fire_card_text() {
    const std::string record = tree_text("src/godot_hud_survival_fire_card.cpp");
    const std::string drawing = tree_text("src/godot_hud_survival_fire_card_draw.cpp");
    return record.empty() || drawing.empty() ? std::string() : record + drawing;
}

}  // namespace

TEST_CASE("EXT_2 rows 13f and 133: along a brook a mark about every 3 to 4 m, spread evenly about the bed's middle") {
    using ase::adp::godot::WaterSpot;
    using ase::adp::godot::brook_spots;
    std::vector<WaterSpot> spots;

    // a bed of 10 m at 3.5 m: two whole spacings and one mark more, the rest of 3 m halved before and after
    CHECK(brook_spots(0.0, 0.0, 10.0, 0.0, 3.5, spots) == 3u);
    REQUIRE(spots.size() == 3u);
    CHECK(spots[0].x == doctest::Approx(1.5));
    CHECK(spots[1].x == doctest::Approx(5.0));
    CHECK(spots[2].x == doctest::Approx(8.5));
    for (const WaterSpot& spot : spots) {
        CHECK(spot.z == doctest::Approx(0.0));
    }

    // a short brook still carries one mark, at its middle; a bed running north spaces along z
    spots.clear();
    CHECK(brook_spots(4.0, 2.0, 4.0, 4.0, 3.5, spots) == 1u);
    CHECK(spots[0].x == doctest::Approx(4.0));
    CHECK(spots[0].z == doctest::Approx(3.0));

    // the spacing between two neighbours is the spacing of SHA, whatever the bed's direction
    spots.clear();
    CHECK(brook_spots(0.0, 0.0, 30.0, 40.0, 3.5, spots) == 15u);
    for (std::size_t index = 1; index < spots.size(); ++index) {
        const double dx = spots[index].x - spots[index - 1].x;
        const double dz = spots[index].z - spots[index - 1].z;
        CHECK(dx * dx + dz * dz == doctest::Approx(3.5 * 3.5));
    }

    // a bed without length or a spacing not above 0 carries none
    spots.clear();
    CHECK(brook_spots(1.0, 1.0, 1.0, 1.0, 3.5, spots) == 0u);
    CHECK(brook_spots(0.0, 0.0, 10.0, 0.0, 0.0, spots) == 0u);
    CHECK(spots.empty());

    // the spacing stands in SHA, 3 to 4 m
    const std::string theme = tree_text("../../clients/sha-client-web/sha-web-styles/src/theme.css");
    REQUIRE(!theme.empty());
    CHECK(holds(theme, "--ase-hud-survival-water-spacing-m: 3.5;"));
    CHECK(holds(theme, "--ase-hud-survival-water-vessel-lift-m:"));
}

TEST_CASE("EXT_2 row 133: a mark at every vessel that holds water, at the body of the figure that bears it") {
    using ase::adp::godot::VivariumFigureGearView;
    using ase::adp::godot::VivariumFigureView;
    using ase::adp::godot::WaterSpot;
    using ase::adp::godot::vessel_spots;

    std::vector<VivariumFigureView> figures(2);
    figures[0].object_id = 7u;
    figures[0].x = 2.0;
    figures[0].y = 1.0;
    figures[0].z = -3.0;
    figures[1].object_id = 9u;
    figures[1].x = -5.0;
    figures[1].y = 0.5;
    figures[1].z = 4.0;

    std::vector<VivariumFigureGearView> gear(4);
    gear[0].bearer = 7u;  // a can with water
    gear[0].vessel = true;
    gear[0].water_l = 1.5;
    gear[1].bearer = 9u;  // an empty can: no water, no mark
    gear[1].vessel = true;
    gear[1].water_l = 0.0;
    gear[2].bearer = 9u;  // a knife holds no water
    gear[3].bearer = 11u; // a can whose bearer has no body record has no place
    gear[3].vessel = true;
    gear[3].water_l = 2.0;

    std::vector<WaterSpot> spots;
    CHECK(vessel_spots(gear, figures, 0.9, spots) == 1u);
    REQUIRE(spots.size() == 1u);
    CHECK(spots[0].x == doctest::Approx(2.0));
    CHECK(spots[0].y == doctest::Approx(1.9));
    CHECK(spots[0].z == doctest::Approx(-3.0));

    // the bridge lays both kinds of places and projects them; the drawer takes only projected places
    const std::string bridge = tree_text("src/godot_vivarium_hud_bridge_camp.cpp");
    REQUIRE_MESSAGE(!bridge.empty(), "src/godot_vivarium_hud_bridge_camp.cpp");
    CHECK(holds(bridge, "brook_spots(stream.x, stream.z, stream.end_x, stream.end_z, hud_state_.hud_water_spacing_m_"));
    CHECK(holds(bridge, "vessel_spots(resources_.get_figure_gear(), resources_.get_figures(), "
                        "hud_state_.hud_water_vessel_lift_m_, spots);"));
    CHECK(holds(bridge, "if (hud_state_.hud_anchor_.place(at, place.centre) && drawn.has_point(place.centre)) {"));
    // a vessel that lies with water: its mark at the place the carry bridge draws it, the body gap N0487 marked
    CHECK(holds(bridge, "hud_state_.hud_carry_.ground_water();"));
    CHECK(holds(bridge, "open_gap(VivariumCarryBridge::GAP_BODY, \"ase-physics body place of a lying vessel"));
    const std::string carry = tree_text("src/godot_vivarium_hud_carry_frame.cpp");
    REQUIRE(!carry.empty());
    CHECK(holds(carry, "if (!thing.rack && facts.cap_l > 0.0 && thing.fill_l > 0.0) {\n                "
                       "ground_water_.push_back(place);"));
    CHECK(holds(carry, "ground_water_.clear();"));
    const std::string mark = tree_text("src/godot_hud_survival_water_mark.cpp");
    REQUIRE(!mark.empty());
    CHECK(holds(mark, "places_ = water.places;"));
    CHECK(holds(mark, "for (const SurvivalWaterPlace& place : places_) {"));
    // the skill decides how much of the grade shows: empty, half or full, never filled by the view
    CHECK(holds(mark, "fill_share(canvas, drop_, centre, drop_size_, place.known, calm);"));
}

TEST_CASE("F1710: a water mark stands only where the camera sees it, in front of it and inside the drawn surface") {
    const std::string bridge = tree_text("src/godot_vivarium_hud_bridge_camp.cpp");
    REQUIRE_MESSAGE(!bridge.empty(), "src/godot_vivarium_hud_bridge_camp.cpp");
    const std::size_t begin = bridge.find("void VivariumView::bridge_water(SurvivalWaterFrame& water) {");
    REQUIRE(begin != std::string::npos);
    const std::string body = bridge.substr(begin);
    const auto count = [&body](const char* needle) {
        std::size_t found = 0;
        for (std::size_t at = body.find(needle); at != std::string::npos; at = body.find(needle, at + 1)) {
            ++found;
        }
        return found;
    };
    // entry: the drawn surface is the HUD's cover surface of this frame, read once before the first projection
    const std::size_t drawn = body.find("const ::godot::Rect2 drawn = hud_state_.hud_now_.cover.surface;");
    REQUIRE(drawn != std::string::npos);
    CHECK(drawn < body.find("hud_state_.hud_ground_.surface(hud_state_.hud_anchor_"));
    // repetition: each kind of place (the brook's bed, a borne vessel, a lying vessel) asks the surface after its
    // projection, so no projection lays a mark beside the frame
    const std::size_t projected = count("hud_state_.hud_ground_.surface(hud_state_.hud_anchor_") +
                                  count("hud_state_.hud_anchor_.place(at, place.centre)");
    CHECK(projected == 3u);
    CHECK(count("drawn.has_point(place.centre)") == projected);
    CHECK(holds(body, "stream.depth_m, place.centre) ||\n                !drawn.has_point(place.centre)) {\n"
                      "                continue;"));
    // end: the drawer takes the places as the bridge laid them, so a mark it skipped draws no square and logs no
    // `watermark` place line (godot_vivarium_hud_place.cpp reads the drawn squares)
    const std::string mark = tree_text("src/godot_hud_survival_water_mark.cpp");
    REQUIRE(!mark.empty());
    CHECK(holds(mark, "places_ = water.places;"));
    CHECK(holds(mark, "void SurvivalWaterMark::places(std::vector<::godot::Rect2>& out) const {\n"
                      "    for (const ::godot::Rect2& part : drawn_) {"));
}

TEST_CASE("RSM EXT Z8: the drop's fill is the row of the perception stage ase-skill files, read from SHA") {
    using ase::adp::godot::water_known_share;

    const std::vector<double> shares = {0.0, 0.5, 1.0};
    // stage 0 (no stage filed) and no rows fill nothing
    CHECK(water_known_share(shares, 0u) == doctest::Approx(0.0));
    CHECK(water_known_share({}, 2u) == doctest::Approx(0.0));
    // stage I empty, II half, III full
    CHECK(water_known_share(shares, 1u) == doctest::Approx(0.0));
    CHECK(water_known_share(shares, 2u) == doctest::Approx(0.5));
    CHECK(water_known_share(shares, 3u) == doctest::Approx(1.0));
    // a stage above the last takes the last row; a row outside 0 to 1 is held inside
    CHECK(water_known_share(shares, 4u) == doctest::Approx(1.0));
    CHECK(water_known_share({1.5}, 1u) == doctest::Approx(1.0));

    // the rows stand in SHA, one per stage of hud.perception.levels
    const std::string theme = tree_text("../../clients/sha-client-web/sha-web-styles/src/theme.css");
    REQUIRE(!theme.empty());
    CHECK(holds(theme, "--ase-hud-survival-water-known-1: 0;"));
    CHECK(holds(theme, "--ase-hud-survival-water-known-2: 0.5;"));
    CHECK(holds(theme, "--ase-hud-survival-water-known-3: 1;"));
    // the stage the HUD resolved from flora.skill.v1 reaches the mark, which picks its row for every place
    const std::string compose = tree_text("src/godot_hud_compose_draw.cpp");
    const std::string view = tree_text("src/godot_hud_survival_view.cpp");
    const std::string mark = tree_text("src/godot_hud_survival_water_mark.cpp");
    REQUIRE(!compose.empty());
    REQUIRE(!view.empty());
    REQUIRE(!mark.empty());
    CHECK(holds(compose, "view.level = shown_.level;"));
    CHECK(holds(view, "water.level = now.level;"));
    CHECK(holds(mark, "const double known = water_known_share(known_, water.level);"));
    CHECK(holds(mark, "place.known = known;"));
}

TEST_CASE("EXT_2 rule R2.2 and R2.6: a flag's bar runs as far as its widest line plus the margin, between the bounds") {
    using ase::adp::godot::flag_run;
    // widest line 60 plus 4 on both sides
    CHECK(flag_run(60.0, 4.0, 48.0, 162.0) == doctest::Approx(68.0));
    // a short or empty flag still carries the least bar
    CHECK(flag_run(10.0, 4.0, 48.0, 162.0) == doctest::Approx(48.0));
    CHECK(flag_run(-5.0, 4.0, 48.0, 162.0) == doctest::Approx(48.0));
    // a wide line stops at the greatest bar, 45 % of the picture
    CHECK(flag_run(400.0, 4.0, 48.0, 162.0) == doctest::Approx(162.0));

    // content wider than the greatest bar breaks into lines below each other (R2.2)
    using ase::adp::godot::flag_breaks;
    using ase::adp::godot::flag_text_max;
    // R2.3: the text box is the bar inset by the pad on both sides, on whichever side the flag opens
    double left = 0.0;
    double right = 0.0;
    ase::adp::godot::flag_box(100.0, 1.0, 60.0, 4.0, left, right);
    CHECK(left == doctest::Approx(104.0));
    CHECK(right == doctest::Approx(156.0));
    ase::adp::godot::flag_box(100.0, -1.0, 60.0, 4.0, left, right);
    CHECK(left == doctest::Approx(44.0));
    CHECK(right == doctest::Approx(96.0));
    ase::adp::godot::flag_box(100.0, 1.0, 6.0, 4.0, left, right);
    CHECK(right == doctest::Approx(left));
    // R2.5: the side with more room inside the world region [24, 336], and never over its edge
    CHECK(ase::adp::godot::flag_side(100.0, 24.0, 336.0) == doctest::Approx(1.0));
    CHECK(ase::adp::godot::flag_side(300.0, 24.0, 336.0) == doctest::Approx(-1.0));
    CHECK(ase::adp::godot::flag_side(180.0, 24.0, 336.0) == doctest::Approx(1.0));
    CHECK(ase::adp::godot::flag_fit(200.0, 1.0, 100.0, 24.0, 336.0) == doctest::Approx(200.0));
    CHECK(ase::adp::godot::flag_fit(250.0, 1.0, 100.0, 24.0, 336.0) == doctest::Approx(236.0));
    CHECK(ase::adp::godot::flag_fit(100.0, -1.0, 100.0, 24.0, 336.0) == doctest::Approx(124.0));
    CHECK(ase::adp::godot::flag_fit(30.0, 1.0, 400.0, 24.0, 336.0) == doctest::Approx(24.0));
    CHECK(ase::adp::godot::flag_fit(300.0, -1.0, 400.0, 24.0, 336.0) == doctest::Approx(336.0));
    // K10 vertically: the free top edge 168; a flag over it is squeezed down, a flag under it stays, nothing lifts
    CHECK(ase::adp::godot::flag_squeeze(200.0, 168.0) == doctest::Approx(0.0));
    CHECK(ase::adp::godot::flag_squeeze(150.0, 168.0) == doctest::Approx(18.0));
    CHECK(ase::adp::godot::flag_squeeze(500.0, 168.0) == doctest::Approx(0.0));
    // R2.5 vertically: the world region [168, 548]; a flag over the top moves down, under the bottom moves up
    CHECK(ase::adp::godot::flag_lift(200.0, 300.0, 168.0, 548.0) == doctest::Approx(0.0));
    CHECK(ase::adp::godot::flag_lift(150.0, 250.0, 168.0, 548.0) == doctest::Approx(18.0));
    CHECK(ase::adp::godot::flag_lift(500.0, 580.0, 168.0, 548.0) == doctest::Approx(-32.0));
    CHECK(ase::adp::godot::flag_lift(180.0, 600.0, 168.0, 548.0) == doctest::Approx(-12.0));
    // R2.1: the leader bends at 45°, as far to the side as the bar lies above or below the anchor
    CHECK(ase::adp::godot::flag_bend(100.0, 200.0, 170.0, 1.0) == doctest::Approx(130.0));
    CHECK(ase::adp::godot::flag_bend(100.0, 200.0, 240.0, -1.0) == doctest::Approx(60.0));
    CHECK(ase::adp::godot::flag_bend(100.0, 200.0, 200.0, 1.0) == doctest::Approx(100.0));
    CHECK(ase::adp::godot::flag_squeeze(168.0, 168.0) == doctest::Approx(0.0));
    CHECK(flag_text_max(4.0, 162.0) == doctest::Approx(154.0));
    CHECK(flag_text_max(100.0, 162.0) == doctest::Approx(0.0));
    CHECK(flag_breaks({}, 3.0, 154.0).empty());
    // everything fits: one line
    CHECK(flag_breaks({40.0, 50.0, 30.0}, 3.0, 154.0) == std::vector<std::size_t>{0});
    // 60 + 3 + 70 = 133 fits, + 3 + 40 = 176 does not: the third word opens the second line
    CHECK(flag_breaks({60.0, 70.0, 40.0, 50.0}, 3.0, 154.0) == std::vector<std::size_t>{0, 2});
    // a word wider than the max stands alone, the next opens a line of its own
    CHECK(flag_breaks({20.0, 200.0, 20.0}, 3.0, 154.0) == std::vector<std::size_t>{0, 1, 2});
    // a line that fills the max exactly still holds its last word
    CHECK(flag_breaks({75.0, 76.0}, 3.0, 154.0) == std::vector<std::size_t>{0});

    // the bounds stand in SHA, in theme units (half of lg): 8 lg, 96 lg, 324 lg
    const std::string theme = tree_text("../../clients/sha-client-web/sha-web-styles/src/theme.css");
    REQUIRE(!theme.empty());
    CHECK(holds(theme, "--ase-hud-flag-pad: 4;"));
    CHECK(holds(theme, "--ase-hud-flag-run-min: 48;"));
    CHECK(holds(theme, "--ase-hud-flag-run-max: 162;"));
    CHECK(!holds(theme, "--ase-hud-sign-run:"));

    // UiFlag (R2.6) binds the three bounds from SHA and breaks a line wider than text_max by flag_breaks
    const std::string flag = tree_text("src/godot_hud_ui_flag.cpp");
    REQUIRE(!flag.empty());
    CHECK(holds(flag, "{\"hud_flag_pad\", &pad_},"));
    CHECK(holds(flag, "{\"hud_flag_run_min\", &run_min_},"));
    CHECK(holds(flag, "{\"hud_flag_run_max\", &run_max_},"));
    CHECK(holds(flag, "{\"hud_flag_room_left\", &room_left_},"));
    CHECK(holds(flag, "{\"hud_flag_room_right\", &room_right_},"));
    CHECK(holds(flag, "{\"hud_flag_room_top\", &room_top_},"));
    CHECK(holds(flag, "if (whole <= limit) {"));
    CHECK(holds(flag, "const std::vector<std::size_t> starts = flag_breaks(word_w, space_w, limit);"));

    // the sign flag measures title and sentence and runs its leader that far, never a fixed run
    const std::string sign = tree_text("src/godot_hud_sign_reading.cpp");
    REQUIRE(!sign.empty());
    CHECK(holds(sign, "if (!measure(canvas, frame, now, sign, widest, failed)) {"));
    CHECK(holds(sign, "const double run = flag_.run(widest);"));
    CHECK(holds(sign, "return flag_.bind(theme, failed) &&"));
    // a broken title grows upwards, every other broken line pushes the lines below it down (R2.2)
    CHECK(holds(sign, "draw_rows(canvas, frame, now, title_rows_, column, ey + title_dy_ - title_up, title_size_,"));
    CHECK(holds(sign, "yy += line_step_ * static_cast<double>(sentence_rows_.size());"));
    // every line, the bar and the offer chip of the sign flag enter its reach before the leader is drawn
    const std::string measure = tree_text("src/godot_hud_sign_reading_measure.cpp");
    REQUIRE(!measure.empty());
    // a line beside the chip breaks within what the bar leaves beside it and reaches from its start (R2.2)
    CHECK(holds(flag, "if (!wrap(canvas, frame, face, runs, size, from, lines, wide, failed)) {"));
    CHECK(holds(flag, "const double limit = ::ase::math::max(text_max() - from, 0.0);"));
    CHECK(holds(flag, "widest = ::ase::math::max(widest, from + wide);"));
    for (const char* reach : {"flag_.rows(canvas, frame, title_, full ? sign.title_full : sign.title, title_size_, 0.0,",
                              "flag_.rows(canvas, frame, sentence_, full ? sign.line_full : sign.line, sentence_size_, 0.0,",
                              "widest = ::ase::math::max(widest, bar_w_);",
                              "flag_.rows(canvas, frame, reading_, runs, numbers_size_, 0.0, reading_rows_, widest, failed)",
                              "flag_.rows(canvas, frame, case_, sign.case_words, case_size_, 0.0, case_rows_, widest, failed)",
                              "offer_dx_ + (offer.thing ? offer_thing_radius_ : offer_glyph_radius_)",
                              "flag_.rows(canvas, frame, offer_label_, runs, offer_label_size_, word_from, offer_rows_,",
                              "flag_.rows(canvas, frame, where_, where, offer_where_size_, word_from, where_rows_,"}) {
        CHECK_MESSAGE(holds(measure, reach), reach);
    }
    // the drawing sets no line anew: draw_numbers and draw_offer draw what measure set
    CHECK(!holds(sign, "reading_.set("));
    CHECK(!holds(sign, "offer_label_.set("));
    CHECK(!holds(sign, "where_.set("));
    CHECK(!holds(sign, "case_.set("));
    CHECK(holds(sign, "flag_.leader(anchor, ey, dir, bx + dir * run)"));
    CHECK(!holds(sign, "hud_sign_run"));

    // the select flag measures name, hint and reading the same way
    const std::string select = tree_text("src/godot_hud_select_label.cpp");
    REQUIRE(!select.empty());
    CHECK(holds(select, "const double run = flag_.run(widest);"));
    CHECK(holds(select, "if (!flag_.bind(theme, failed) ||"));
    // name, hint and reading break into rows through UiFlag; a broken name grows upwards (R2.2)
    CHECK(holds(select, "!flag_.rows(canvas, frame, title_text_, item->name(), title_size_, 0.0, title_rows_, widest, failed)"));
    CHECK(holds(select, "!flag_.rows(canvas, frame, label_text_, hint, hint_size_, 0.0, hint_rows_, widest, failed)"));
    CHECK(holds(select, "flag_.rows(canvas, frame, data_text_, facts, facts_size_, 0.0, facts_rows_, widest, failed)"));
    // the offer word draws in rows, and a broken word pushes the place line down (R2.2)
    CHECK(holds(sign, "draw_rows(canvas, frame, now, offer_rows_, label, hy + offer_label_dy_, offer_label_size_,"));
    CHECK(holds(sign, "draw_rows(canvas, frame, now, where_rows_, label, hy + offer_where_dy_ + added, offer_where_size_,"));
    CHECK(holds(select, "line_at(text_x, ey + title_dy_ - facts_step_ * added(title_rows_), title_size_,"));
    // R2.3: every line of both flags starts at the left of the text box, the sign bar ends at its flush edge
    CHECK(holds(select, "flag_.box(column_x, side, run, text_x, edge);"));
    // R2.5: both flags choose their side and their column through UiFlag, no fixed split stands in either
    CHECK(holds(select, "const double side = flag_.side(ax);"));
    CHECK(holds(select, "const double column_x = flag_.fit(lx, side, run);"));
    CHECK(holds(select, "const ::godot::PackedVector2Array leader = flag_.leader(from, ey, side, column_x + side * run);"));
    CHECK(holds(select, "const double ex = flag_.bend(ax, ay + anchor_dy_, ey, side);"));
    CHECK(holds(sign, "const ::godot::PackedVector2Array leader = flag_.leader(anchor, ey, dir, bx + dir * run);"));
    CHECK(holds(sign, "const double ex = flag_.bend(static_cast<double>(anchor.x), static_cast<double>(anchor.y), ey, dir);"));
    // R2.1: no flag keeps a horizontal elbow token, every leader bends at 45° through UiFlag::bend
    CHECK(!holds(select, "elbow_dx_"));
    CHECK(!holds(sign, "elbow_dx_"));
    CHECK(!holds(theme, "--ase-hud-select-elbow-dx:"));
    CHECK(!holds(theme, "--ase-hud-sign-elbow-dx:"));
    CHECK(holds(sign, "const double dir = flag_.side(x);"));
    CHECK(holds(sign, "const double bx = flag_.fit(lx, dir, run);"));
    CHECK(!holds(select, "split_x_"));
    CHECK(holds(select, "elbow_y + flag_.squeeze(elbow_y + title_dy_ - facts_step_ * added(title_rows_) - title_size_);"));
    CHECK(holds(sign, "elbow_y + flag_.squeeze(elbow_y + title_dy_ - title_up - title_size_);"));
    CHECK(holds(flag, "{\"hud_flag_room_bottom\", &room_bottom_}}"));
    CHECK(!holds(sign, "split_x_"));
    CHECK(!holds(select, "GODOT_TEXT_ANCHOR_END"));
    CHECK(holds(sign, "flag_.box(bx, dir, run, left, edge);"));
    CHECK(holds(sign, "const Column column{left, 1.0, GODOT_TEXT_ANCHOR_START, edge - left};"));
    CHECK(holds(sign, "const double wide = ::ase::math::max(column.width, bar_w_);"));
    // the asset line of the debug view is part of the flag and enters its reach
    CHECK(holds(select, "flag_.rows(canvas, frame, data_text_, drawn_from, asset_size_, 0.0, asset_rows_, widest, failed)"));
    CHECK(!holds(select, "hud_select_run"));
    CHECK(!holds(theme, "--ase-hud-select-run:"));
}

TEST_CASE("EXT_2 rows 16 and 16a: the fire card hangs on the fire, opens on a tap or a fire skill, its leader from it") {
    const std::string card = fire_card_text();
    REQUIRE_MESSAGE(!card.empty(), "src/godot_hud_survival_fire_card.cpp and src/godot_hud_survival_fire_card_draw.cpp");
    // nothing shows unless the fire is projected and the card opened
    CHECK(holds(card, "if (theme_ == nullptr || !shown_ || !placed_ || !opened_) {"));
    // the bar keeps the mockup's height below the projected fire, turned to the side with more room (R2.5); the
    // leader starts at the fire, bends at 45° (R2.1) and its bar runs over the widest member of the card (R2.2, R2.4)
    CHECK(holds(card, "double dir = 0.0;"));
    CHECK(holds(card, "const double elbow_y = fy + elbow_y_ - anchor_y_;"));
    CHECK(holds(card, "const double run = flag_.run(widest(canvas, frame));"));
    CHECK(holds(card, "place(fx, fy, run, elbow_y, dir, ey, column);"));
    // SurvivalFireCard::place lifts the bar into the region, bends at 45° and fits it, then keeps it off the stick
    const std::string measure = tree_text("src/godot_hud_survival_fire_card_measure.cpp");
    REQUIRE_MESSAGE(!measure.empty(), "src/godot_hud_survival_fire_card_measure.cpp");
    CHECK(holds(measure, "ey = elbow_y + flag_.squeeze(elbow_y + title_dy_ - title_size_);"));
    CHECK(holds(measure, "column = flag_.fit(flag_.bend(fx, fy, ey, dir), dir, run);"));
    CHECK(holds(measure, "dir = flag_.side(fx);"));
    CHECK(holds(card, "const ::godot::PackedVector2Array leader = flag_.leader(fire_, ey, dir, column + dir * run);"));
    CHECK(!holds(card, "column_x_"));
    CHECK(!holds(card, "elbow_x_"));
    CHECK(!holds(card, "anchor_x_"));
    // every line of the card is one group: the widest member sets the run of all (R2.4)
    CHECK(holds(measure, "double wide = title_.width(canvas, frame, title_size_);"));
    CHECK(holds(measure, "return ::ase::math::max(wide, ash_kg_dx_ + ash_kg_.width(canvas, frame, row_word_size_));"));
    CHECK(!holds(tree_text("../../clients/sha-client-web/sha-web-styles/src/theme.css"), "--ase-hud-survival-fire-column-x:"));
    // the rest card opens as the same flag: side, widest member, fit and lift (R2.2 to R2.5)
    const std::string rest = tree_text("src/godot_hud_survival_rest_card.cpp");
    REQUIRE_MESSAGE(!rest.empty(), "src/godot_hud_survival_rest_card.cpp");
    CHECK(holds(rest, "const double dir = flag_.side(px_pin);"));
    CHECK(holds(rest, "const double run = flag_.run(widest);"));
    CHECK(holds(rest, "const double ey = elbow_y + flag_.squeeze(elbow_y + height);"));
    CHECK(holds(rest, "const double ex = flag_.bend(px_pin, py_pin, ey, dir);"));
    CHECK(holds(rest, "const ::godot::PackedVector2Array leader = flag_.leader(pin, ey, dir, column + dir * run);"));
    CHECK(!holds(rest, "column_x_"));
    CHECK(!holds(rest, "elbow_x_"));
    CHECK(!holds(rest, "anchor_x_"));
    CHECK(!holds(tree_text("../../clients/sha-client-web/sha-web-styles/src/theme.css"), "--ase-hud-survival-rest-column-x:"));
    // the warmth scale opens as the same flag: its scale spans the text box, the leader ends at the scale's near end
    const std::string warmth = tree_text("src/godot_hud_survival_warmth_scale.cpp");
    REQUIRE_MESSAGE(!warmth.empty(), "src/godot_hud_survival_warmth_scale.cpp");
    CHECK(holds(warmth, "const double dir = flag_.side(leader_x_);"));
    CHECK(holds(warmth, "const double run = flag_.run(widest);"));
    CHECK(holds(warmth, "const double scale_y = elbow_y + flag_.squeeze(elbow_y - above);"));
    CHECK(holds(warmth, "const ::godot::PackedVector2Array leader = flag_.leader(at(leader_x_, y), scale_y, dir, near);"));
    CHECK(holds(warmth, "const double ex = flag_.bend(leader_x_, y, scale_y, dir);"));
    CHECK(holds(warmth, "scale.push_back(at(x1, scale_y));"));
    CHECK(!holds(warmth, "leader_bend_"));
    CHECK(!holds(warmth, "place_of(felt_), left_, right_"));

    const std::string bridge = tree_text("src/godot_vivarium_hud_bridge_camp.cpp");
    REQUIRE(!bridge.empty());
    // the place is the burning cell's fuel body, projected in every frame through the HUD's anchor
    CHECK(holds(bridge, "fire.placed = hud_state_.hud_anchor_.place(place, fire.fire);"));
    // open after a tap on the fire, and while the led figure lays wood on it
    CHECK(holds(bridge, "fire.opened = hud_state_.hud_fire_open_;"));
    CHECK(holds(bridge, "fire.opened = fire.opened || refuel.keeper == figure_state_.figure_controls_.led;"));
    // and while the led figure learns a fire skill, as the skill port marks it (RSM EXT Z8): no action code here
    CHECK(holds(bridge, "rsm_fire_learns(skill.fire, skill.phase));"));
    CHECK(!holds(bridge, "166"));
    CHECK(!holds(bridge, "167"));
    // the press of the HUD hands its hit to the one open flag (godot_vivarium_hud_flag.cpp)
    const std::string input = tree_text("src/godot_vivarium_hud_input.cpp");
    const std::string flag = tree_text("src/godot_vivarium_hud_flag.cpp");
    REQUIRE(!input.empty());
    REQUIRE(!flag.empty());
    CHECK(holds(input, "hud_flag_press(hit, at, point);"));
    CHECK(holds(flag, "const bool on_fire = on_world && camp_struck(camp_.root, node_->get_viewport()->get_camera_3d(), at);"));
    // a tap on the fire opens its card and the next closes it; opening it closes every other flag (Anhang A R1 point 2)
    CHECK(holds(flag, "const bool now_fire = fire && !hud_state_.hud_fire_open_;"));
    CHECK(holds(flag, "hud_state_.hud_fire_open_ = now_fire;"));
}

TEST_CASE("N0646: a fire record without oxygen or breath grade draws no air stream and no smoke mark, never SHA's") {
    const std::string bridge = tree_text("src/godot_vivarium_hud_bridge_camp.cpp");
    REQUIRE_MESSAGE(!bridge.empty(), "src/godot_vivarium_hud_bridge_camp.cpp");
    // the record decides: oxygen and the grade come from ingle.fire.v1 or stay unmeasured
    CHECK(holds(bridge, "fire.aired = !std::isnan(cell->oxygen);"));
    CHECK(holds(bridge, "fire.graded = graded_toxic(*cell, toxic);"));
    CHECK(holds(bridge, "fire.toxic = fire.graded && toxic;"));
    // counter-check: no stand-in of SHA fills a key the record misses
    CHECK(!holds(bridge, "hud_bridge_fire_.oxygen"));
    CHECK(!holds(bridge, "hud_bridge_fire_.toxic"));

    const std::string card = fire_card_text();
    REQUIRE_MESSAGE(!card.empty(), "src/godot_hud_survival_fire_card.cpp and src/godot_hud_survival_fire_card_draw.cpp");
    CHECK(holds(card, "if (aired_) {"));
    CHECK(holds(card, "if (graded_) {"));
    CHECK(holds(card, "aired_ = fire.aired;"));
    CHECK(holds(card, "graded_ = fire.graded;"));

    // the mockup's whole fire, used while no record exists (B0657), keeps both marks
    const std::string survival = tree_text("src/godot_vivarium_hud_bridge_survival.cpp");
    REQUIRE(!survival.empty());
    CHECK(holds(survival, "hud_state_.hud_bridge_fire_.graded = true;"));
    CHECK(holds(survival, "hud_state_.hud_bridge_fire_.aired = true;"));
}

// EXT_2 row 15, the whole fire flag off the resting stick, is pinned in test_godot_hud_flag_keep.cpp
// (ase-adp-godot-flagkeep-test): leader, bend, bar and card, by its own sampling of the drawn flag.
