/**
 * ASE ADAPTER TESTS - VIEW LAYOUT PLACEMENT
 *
 * @file        test_godot_view_layout.cpp
 * @design      DSGN_021
 * @usecase     usecase:101019 - start the client window
 * @brief       Pins place_view, band_offset and in_one_band on the landscape surfaces of the Vivarium
 * @description PLAN_ASE_VIVARIUM_LANDSCAPE decisions 4, 7 and 8: the Vivarium is landscape only, its logical
 *              layout is 2400 x 1080 (the Pixel 8 held across, the Linux window of the same size), the top band
 *              up to 328, the bottom band from 1040 (vivarium_start.json). Only the short side is fixed: the
 *              scale is the short side of the safe part over the short side of the layout, reduced and
 *              magnified alike, the long side takes what it is long. The surfaces are those Godot's expand
 *              aspect hands the view: the Pixel 8 and the window 2400 x 1080, the Linux full screen 3840 x 2160
 *              as 1920 x 1080 logical, and the same screen with the stretch off as 3840 x 2160. Each expectation
 *              is computed by hand from that rule.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @created     2026-10-06
 * @modified    2026-12-09
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_view_layout.hpp>

namespace ase::adp::godot {

namespace {

// The layout before decision 7, 720 x 1280 with its two band edges: place_view holds for any band layout, so the
// cases below that use it keep the rule on a layout whose short side is its width; the client lays out landscape_bands.
ViewBands vivarium_bands() {
    ViewBands bands;
    bands.width = 720.0f;
    bands.height = 1280.0f;
    bands.top_end = 160.0f;
    bands.bottom_start = 1090.0f;
    return bands;
}

ViewSurface surface_of(float width, float height) {
    ViewSurface surface;
    surface.width = width;
    surface.height = height;
    return surface;
}

// The client's landscape layout (PLAN_ASE_VIVARIUM_LANDSCAPE decisions 4, 7 and 8): 2400 x 1080, the top band up to
// 328, the bottom band from 1040 (vivarium_start.json).
ViewBands landscape_bands() {
    ViewBands bands;
    bands.width = 2400.0f;
    bands.height = 1080.0f;
    bands.top_end = 328.0f;
    bands.bottom_start = 1040.0f;
    return bands;
}

}  // namespace

TEST_CASE("the Pixel 8 and the Linux window of 2400 x 1080 place the layout unchanged") {
    const ViewPlacement placement = place_view(landscape_bands(), surface_of(2400.0f, 1080.0f));
    CHECK(placement.scale == doctest::Approx(1.0f));
    CHECK(placement.offset_x == doctest::Approx(0.0f));
    CHECK(placement.top_y == doctest::Approx(0.0f));
    CHECK(placement.middle_y == doctest::Approx(0.0f));
    CHECK(placement.bottom_y == doctest::Approx(0.0f));
}

TEST_CASE("the full screen 3840 x 2160 keeps the short side and centres the long one") {
    // canvas_items with the expand aspect: the short side stays 1080 logical, the long side 1920.
    const ViewPlacement placement = place_view(landscape_bands(), surface_of(1920.0f, 1080.0f));
    CHECK(placement.scale == doctest::Approx(1.0f));
    CHECK(placement.offset_x == doctest::Approx((1920.0f - 2400.0f) * 0.5f));
    CHECK(placement.top_y == doctest::Approx(0.0f));
    CHECK(placement.bottom_y == doctest::Approx(0.0f));
}

TEST_CASE("a larger short side magnifies the layout: no cap") {
    const ViewPlacement placement = place_view(landscape_bands(), surface_of(3840.0f, 2160.0f));
    CHECK(placement.scale == doctest::Approx(2.0f));
    CHECK(placement.offset_x == doctest::Approx((3840.0f - 4800.0f) * 0.5f));
    CHECK(placement.middle_y == doctest::Approx(0.0f));
}

TEST_CASE("camera cut-out and gesture bar shorten the short side and scale everything evenly") {
    ViewSurface surface = surface_of(2400.0f, 1080.0f);
    surface.inset_left = 80.0f;
    surface.inset_bottom = 40.0f;
    const ViewPlacement placement = place_view(landscape_bands(), surface);
    CHECK(placement.scale == doctest::Approx(1040.0f / 1080.0f));
    CHECK(placement.offset_x == doctest::Approx(80.0f + (2320.0f - 2400.0f * 1040.0f / 1080.0f) * 0.5f));
    CHECK(placement.top_y == doctest::Approx(0.0f));
    CHECK(placement.middle_y == doctest::Approx(0.0f));
    CHECK(placement.bottom_y == doctest::Approx(0.0f));
}

TEST_CASE("a desktop window taller than wide keeps the header at the top and the buttons at the bottom") {
    // The Linux window is resizable (step 2 point 1): dragged to 1080 x 1600 its short side is the width, 1080 over
    // the layout's 1080; the long layout side overhangs and is centred, the spare height goes to the bands.
    const ViewBands bands = landscape_bands();
    const ViewPlacement placement = place_view(bands, surface_of(1080.0f, 1600.0f));
    CHECK(placement.scale == doctest::Approx(1.0f));
    CHECK(placement.offset_x == doctest::Approx((1080.0f - 2400.0f) * 0.5f));
    CHECK(placement.top_y == doctest::Approx(0.0f));
    CHECK(placement.middle_y == doctest::Approx(260.0f));
    CHECK(placement.bottom_y == doctest::Approx(520.0f));
    // The bottom band ends where the surface ends: no bar below the note.
    CHECK(placement.bottom_y + bands.height * placement.scale == doctest::Approx(1600.0f));
}

TEST_CASE("camera cut-out and gesture bar stay free in a window taller than wide") {
    const ViewBands bands = landscape_bands();
    ViewSurface surface = surface_of(1080.0f, 1600.0f);
    surface.inset_top = 60.0f;
    surface.inset_bottom = 32.0f;
    // Safe part 1080 x 1508: the scale stays 1, the spare height 428 goes half to the middle band.
    const ViewPlacement placement = place_view(bands, surface);
    CHECK(placement.scale == doctest::Approx(1.0f));
    CHECK(placement.top_y == doctest::Approx(60.0f));
    CHECK(placement.middle_y == doctest::Approx(274.0f));
    CHECK(placement.bottom_y == doctest::Approx(488.0f));
    CHECK(placement.bottom_y + bands.height == doctest::Approx(1600.0f - 32.0f));
}

TEST_CASE("a tablet held across scales by its short side and centres the long one") {
    // A 4:3 tablet across without stretch, 2048 x 1536: decision 8, only the short side counts, 1536 over 1080.
    const float scale = 1536.0f / 1080.0f;
    const ViewPlacement placement = place_view(landscape_bands(), surface_of(2048.0f, 1536.0f));
    CHECK(placement.scale == doctest::Approx(scale));
    CHECK(placement.offset_x == doctest::Approx((2048.0f - 2400.0f * scale) * 0.5f));
    CHECK(placement.top_y == doctest::Approx(0.0f));
    CHECK(placement.bottom_y == doctest::Approx(0.0f));
}

TEST_CASE("status and gesture bars shorten the short side and scale everything down evenly") {
    ViewSurface surface = surface_of(2400.0f, 1080.0f);
    surface.inset_top = 64.0f;
    surface.inset_bottom = 32.0f;
    // Safe part 2400 x 984: the short side 984 over 1080; the long side spares what the reduced layout leaves.
    const float scale = 984.0f / 1080.0f;
    const ViewPlacement placement = place_view(landscape_bands(), surface);
    CHECK(placement.scale == doctest::Approx(scale));
    CHECK(placement.offset_x == doctest::Approx((2400.0f - 2400.0f * scale) * 0.5f));
    CHECK(placement.top_y == doctest::Approx(64.0f));
    CHECK(placement.middle_y == doctest::Approx(64.0f));
    CHECK(placement.bottom_y == doctest::Approx(64.0f));
}

TEST_CASE("a landscape surface or layout without area places nothing") {
    CHECK(place_view(landscape_bands(), surface_of(0.0f, 0.0f)).scale == doctest::Approx(0.0f));
    ViewSurface swallowed = surface_of(2400.0f, 1080.0f);
    swallowed.inset_left = 1300.0f;
    swallowed.inset_right = 1300.0f;
    CHECK(place_view(landscape_bands(), swallowed).scale == doctest::Approx(0.0f));
    ViewBands empty = landscape_bands();
    empty.width = 0.0f;
    CHECK(place_view(empty, surface_of(2400.0f, 1080.0f)).scale == doctest::Approx(0.0f));
}

TEST_CASE("band_offset gives every landscape layout y the offset of its band") {
    // Title 96, info 900 and note 1062 are the anchors of vivarium_start.json layout.
    const ViewBands bands = landscape_bands();
    const ViewPlacement placement = place_view(bands, surface_of(1080.0f, 1600.0f));
    CHECK(band_offset(bands, placement, 96.0f) == doctest::Approx(placement.top_y));       // title
    CHECK(band_offset(bands, placement, 328.0f) == doctest::Approx(placement.middle_y));   // edge: middle
    CHECK(band_offset(bands, placement, 900.0f) == doctest::Approx(placement.middle_y));   // info
    CHECK(band_offset(bands, placement, 1040.0f) == doctest::Approx(placement.bottom_y));  // edge: bottom
    CHECK(band_offset(bands, placement, 1062.0f) == doctest::Approx(placement.bottom_y));  // note
}

TEST_CASE("in_one_band holds a landscape span inside one band and refuses one across an edge") {
    const ViewBands bands = landscape_bands();
    CHECK(in_one_band(bands, 0.0f, 328.0f));           // header band
    CHECK(in_one_band(bands, 434.0f, 820.0f));         // place 0 of vivarium_start.json
    CHECK(in_one_band(bands, 1044.0f, 1076.0f));       // the note line
    CHECK_FALSE(in_one_band(bands, 300.0f, 360.0f));   // across the top edge
    CHECK_FALSE(in_one_band(bands, 1000.0f, 1060.0f)); // across the bottom edge
    CHECK_FALSE(in_one_band(bands, 1050.0f, 1100.0f)); // below the layout
    CHECK_FALSE(in_one_band(bands, 500.0f, 400.0f));   // upside down
}

TEST_CASE("a surface of the logical size places the layout unchanged") {
    const ViewPlacement placement = place_view(vivarium_bands(), surface_of(720.0f, 1280.0f));
    CHECK(placement.scale == doctest::Approx(1.0f));
    CHECK(placement.offset_x == doctest::Approx(0.0f));
    CHECK(placement.top_y == doctest::Approx(0.0f));
    CHECK(placement.middle_y == doctest::Approx(0.0f));
    CHECK(placement.bottom_y == doctest::Approx(0.0f));
}

TEST_CASE("a 9:20 handset keeps the header at the top and the buttons at the bottom") {
    // A 9:20 surface held upright, 720 x 1600 logical, under the upright layout above: the Vivarium itself lays out
    // landscape only (decision 4), the case keeps the rule on a surface whose short side is its width.
    const ViewBands bands = vivarium_bands();
    const ViewPlacement placement = place_view(bands, surface_of(720.0f, 1600.0f));
    CHECK(placement.scale == doctest::Approx(1.0f));
    CHECK(placement.offset_x == doctest::Approx(0.0f));
    CHECK(placement.top_y == doctest::Approx(0.0f));
    CHECK(placement.middle_y == doctest::Approx(160.0f));
    CHECK(placement.bottom_y == doctest::Approx(320.0f));
    // The bottom band ends where the surface ends: no bar below the note.
    CHECK(placement.bottom_y + bands.height * placement.scale == doctest::Approx(1600.0f));
}

TEST_CASE("camera cut-out and gesture bar stay free") {
    const ViewBands bands = vivarium_bands();
    ViewSurface surface = surface_of(720.0f, 1600.0f);
    surface.inset_top = 60.0f;
    surface.inset_bottom = 32.0f;
    const ViewPlacement placement = place_view(bands, surface);
    CHECK(placement.scale == doctest::Approx(1.0f));
    CHECK(placement.top_y == doctest::Approx(60.0f));
    CHECK(placement.middle_y == doctest::Approx(174.0f));
    CHECK(placement.bottom_y == doctest::Approx(288.0f));
    CHECK(placement.bottom_y + bands.height == doctest::Approx(1600.0f - 32.0f));
}

TEST_CASE("a wider surface centres the column") {
    // A 3:4 tablet in portrait: 960 x 1280 logical. Decision 8: only the short side counts, the width 960 over the
    // layout's 720; the column fills the width and the spare height turns negative on the long side.
    const ViewPlacement placement = place_view(vivarium_bands(), surface_of(960.0f, 1280.0f));
    CHECK(placement.scale == doctest::Approx(960.0f / 720.0f));
    CHECK(placement.offset_x == doctest::Approx(0.0f));
    CHECK(placement.top_y == doctest::Approx(0.0f));
    CHECK(placement.bottom_y == doctest::Approx(1280.0f - 1280.0f * 960.0f / 720.0f));
}

TEST_CASE("a safe part smaller than the logical size scales everything down evenly") {
    ViewSurface surface = surface_of(720.0f, 1280.0f);
    surface.inset_top = 64.0f;
    surface.inset_bottom = 32.0f;
    // Decision 8: the safe part keeps the short side 720 whole, so nothing is reduced; the long side lacks 96, shared
    // out over the bands as the spare space is (the middle band half of it).
    const ViewPlacement placement = place_view(vivarium_bands(), surface);
    CHECK(placement.scale == doctest::Approx(1.0f));
    CHECK(placement.offset_x == doctest::Approx(0.0f));
    CHECK(placement.top_y == doctest::Approx(64.0f));
    CHECK(placement.middle_y == doctest::Approx(64.0f - 48.0f));
    CHECK(placement.bottom_y == doctest::Approx(64.0f - 96.0f));
}

TEST_CASE("a surface or a layout without area places nothing") {
    CHECK(place_view(vivarium_bands(), surface_of(0.0f, 0.0f)).scale == doctest::Approx(0.0f));
    ViewSurface swallowed = surface_of(720.0f, 1600.0f);
    swallowed.inset_top = 900.0f;
    swallowed.inset_bottom = 900.0f;
    CHECK(place_view(vivarium_bands(), swallowed).scale == doctest::Approx(0.0f));
    ViewBands empty = vivarium_bands();
    empty.width = 0.0f;
    CHECK(place_view(empty, surface_of(720.0f, 1600.0f)).scale == doctest::Approx(0.0f));
}

TEST_CASE("band_offset gives every layout y the offset of its band") {
    const ViewBands bands = vivarium_bands();
    const ViewPlacement placement = place_view(bands, surface_of(720.0f, 1600.0f));
    CHECK(band_offset(bands, placement, 96.0f) == doctest::Approx(placement.top_y));       // title
    CHECK(band_offset(bands, placement, 160.0f) == doctest::Approx(placement.middle_y));   // edge: middle
    CHECK(band_offset(bands, placement, 900.0f) == doctest::Approx(placement.middle_y));   // info
    CHECK(band_offset(bands, placement, 1090.0f) == doctest::Approx(placement.bottom_y));  // edge: bottom
    CHECK(band_offset(bands, placement, 1262.0f) == doctest::Approx(placement.bottom_y));  // note
}

TEST_CASE("in_one_band holds a span inside one band and refuses one across an edge") {
    const ViewBands bands = vivarium_bands();
    CHECK(in_one_band(bands, 0.0f, 160.0f));         // header band
    CHECK(in_one_band(bands, 180.0f, 480.0f));       // a patch
    CHECK(in_one_band(bands, 1110.0f, 1220.0f));     // the buttons
    CHECK_FALSE(in_one_band(bands, 150.0f, 200.0f)); // across the top edge
    CHECK_FALSE(in_one_band(bands, 1000.0f, 1100.0f)); // across the bottom edge
    CHECK_FALSE(in_one_band(bands, 1100.0f, 1300.0f)); // below the layout
    CHECK_FALSE(in_one_band(bands, 500.0f, 400.0f)); // upside down
}

}  // namespace ase::adp::godot
