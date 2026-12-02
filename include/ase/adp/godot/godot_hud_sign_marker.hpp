#pragma once

/**
 * ASE GODOT ADAPTER - HUD SIGN MARKER
 *
 * @file        godot_hud_sign_marker.hpp
 * @brief       The glyph of each sign at its place in the world; the open one hands its reading to SignReading
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.4, block SignMarker (the mockup's markers()). The
 *              reading of the open sign (the mockup's signOpen()) is SignReading, godot_hud_sign_reading.hpp.
 *
 *              THE PLACE. Each sign of hud.signs stands where its SHA tokens put it:
 *                hud_sign_<id>_at crown: the mockup's crownPt(x, y) with H the tree's height but no lower than
 *                  hud_sign_crown_min_h, at (trunk.x + x * H * hud_sign_crown_spread, trunk.y - H * y);
 *                trunk: (trunk.x + x, trunk.y + y);
 *                brook: the point at the share x along the brook's line, y above it;
 *                screen: (x, y) of the mockup's screen.
 *              A sign whose anchor the frame does not place this frame is not drawn and takes no tap.
 *
 *              THE MARKER. The sign i fades in with hud_anim_fade after i * hud_sign_stagger. A sign that alerts,
 *              or every sign at perception levels[0], pulses at hud_sign_pulse_radius in its tone at hud_line
 *              while it is not open. A disc of hud_sign_radius in OVERLAY_DISC carries a ring in its tone,
 *              hud_sign_on_line wide when open and hud_sign_line otherwise, and its glyph texts.hud.signs.<id>
 *              .glyph at hud_sign_glyph_size in its tone. The tap target is hud_sign_hit_radius around it.
 *              Over all markers the open sign's reading.
 *
 *              THE FRAME IS WHOLE. The markers draw from SignMarkerFrame alone and never ask whether a port
 *              delivered: while the state fields of each sign case (N0461) and the weather signatures SE02, SE24,
 *              SE30 (N0449) have no port, VivariumView::bridge_signs (godot_vivarium_hud_signs.cpp) writes the
 *              mockup's signs into the frame and marks both gaps on its edge. The values of the readings come
 *              from the same bridge, the place of each carried item from VivariumCarryBridge::fill (N0451).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0461 (the state fields of each sign case), N0449 (the weather signatures), carrier N0448
 * @created     2026-11-10
 * @modified    2026-12-02
 * @version     00.00.22.00024 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_stream_view.hpp>
#include <ase/adp/godot/godot_hud_context_resolver.hpp>
#include <ase/adp/godot/godot_hud_sign_brook_tell.hpp>
#include <ase/adp/godot/godot_hud_sign_reading.hpp>
#include <ase/adp/godot/godot_hud_ui_icon_class.hpp>
#include <ase/adp/godot/godot_hud_ui_motion.hpp>
#include <ase/adp/godot/godot_hud_ui_ring.hpp>
#include <ase/adp/godot/godot_hud_ui_text_class.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>
#include <ase/adp/godot/godot_hud_ui_anchor.hpp>
#include <ase/adp/godot/godot_hud_ui_ground.hpp>
#include <ase/adp/godot/godot_plant_geometry.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/vector2.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** The mark hud.signs.sap.alert names: the vessel under the tap is full. */
constexpr const char* GODOT_HUD_MARK_VESSEL_FULL = "vessel_full";

/** What the signs show this frame. */
struct SignMarkerFrame {
    HudShown shown;                       // the context's decision: the signs, the open one, the level
    bool trunk_placed = false;            // the tree stands on the screen this frame
    ::godot::Vector2 trunk;               // the mockup's (TX, TY()): the foot of the trunk, in mockup units
    double height = 0.0;                  // the mockup's treeH(): the height of the tree, in mockup units
    ::godot::PackedVector2Array brook;    // the brook's line in mockup units, its points at equal steps of the share
    bool sun_placed = false;              // the sun disc stands above the horizon in the camera this frame
    ::godot::Vector2 sun;                 // the sun disc projected, in mockup units (EXT_2 SE02 stands beside it)
    bool stars_placed = false;            // a star of the night stands in the camera this frame
    ::godot::Vector2 stars;               // the brightest framed star projected, in mockup units (EXT_2 SE30)
    bool fog_placed = false;              // a fog phase lays its swath in the camera this frame
    ::godot::Vector2 fog;                 // the middle of the fog swath projected, in mockup units (EXT_2 SE24)
    std::vector<::godot::Rect2> taken;    // the static parts of the HUD this frame: a sign anchored in the world never covers one
    std::vector<SignValue> values;        // the values the readings and bars name
    std::vector<SignPlace> places;        // where each item in possession lies (VivariumCarryBridge::fill, N0451)
    double elapsed = 0.0;                 // seconds since the signs appeared
    double opened = 0.0;                  // seconds since the open sign opened
    bool still = false;                   // every motion held
    bool debug_on = false;                // the debug switch is on: the reading shows its case line (EXT_2 R4)
};

/** What a tap on the signs hit. */
struct SignMarkerHit {
    uint32_t sign = UINT32_MAX;    // index into HudContextSpec::signs of the tapped marker
    uint32_t offer = UINT32_MAX;   // index into HudContextSpec::tools of the tapped offer chip
};

/** The square round one drawn marker's tap target, in mockup units, and the sign it opens. */
struct SignMarkerPlace {
    uint32_t sign = UINT32_MAX;    // index into HudContextSpec::signs
    ::godot::Rect2 rect;
};

/**
 * The brook's water as the eye last saw it (P0692): the world stations follow_brook took from build_water_line or
 * build_bed_line, and the sight's account, kept with the ground revision, the brook and the eye they were read at.
 * While all three stand as they stood, the stations hold and the march of UiGround::sees over every water vertex
 * is not run again; the camera still places the stations each frame.
 */
struct BrookSight {
    bool laid = false;                  // the stations below were read at least once
    uint64_t ground = 0;                // PlantGroundSurface::revision they were read at
    VivariumStreamView stream;          // the brook they were read of
    bool eyed = false;                  // the anchor had an eye
    ::godot::Vector3 eye;               // where it stood
    std::vector<float> water;           // the stations, x y z each, world metres
    uint32_t water_stations = 0;        // the stations with water seen
    std::vector<float> bed;             // the stations of the bed the eye sees, x y z each, world metres
    bool bed_laid = false;              // the bed was read for the stations above
    uint32_t bed_stations = 0;          // the stations of the bed, read where no seen water lies over the surface
    uint32_t hidden = 0;                // the water points the ground hid
    ::godot::Vector3 point;             // the last of them
    ::godot::Vector3 over;              // the ground that hid it
    double least = 0.0;                 // the least height a hiding ground stood over the line, metres
    BrookTold told;                     // the line's flank as the view last told it, by its cause key (B0285, Phase 13)
};

/** The signs of the care view. */
class SignMarker {
public:
    /** Hands the activity symbols on to the offer of the reading (SignReading::bind_activities); before bind(). */
    void bind_activities(const UiActivityArt& activities) { reading_.bind_activities(activities); }

    /** Binds measures, colours, glyphs, words and levels and the reading; false with the missing name. */
    bool bind(const UiTheme& theme, std::string& failed);

    /** Draws the markers and the open reading of `now` under `frame`; false with the reason. */
    bool draw(UiPen& canvas, const ::godot::Transform2D& frame, const SignMarkerFrame& now,
              std::string& failed);

    /** The tone of the sign `sign` (index into HudContextSpec::signs), for the edge rail. */
    bool tone(uint32_t sign, ::godot::Color& out) const;

    /** What `point` (in mockup units) hits: the offer chip of the open reading first, then the markers. */
    bool hit(const ::godot::Vector2& point, SignMarkerHit& out) const;

    /** The square round each marker drawn last, hud_sign_hit_radius from its centre: where hit() answers a sign. */
    void places(std::vector<SignMarkerPlace>& out) const;

    /** The text box of the open sign's reading as last drawn (SignReading::drawn), no area before its first draw. */
    const ::godot::Rect2& reading_box() const { return reading_.drawn(); }

    /**
     * Lays the brook's line into `out` as SignMarkerFrame::brook carries it (B0285): `seen` holds the points of
     * the brook's water in mockup units from its start to its end; the line is cut to its part over the drawn
     * surface from `left` to `right` (the whole line where all of it or none of it lies there), then laid again
     * at as many points as `seen` holds, at equal steps of its length, so the share a sign names is the share of
     * the drawn line. Fewer than two points lay nothing.
     */
    static void lay_brook(const std::vector<::godot::Vector2>& seen, float left, float right,
                          ::godot::PackedVector2Array& out);

    /**
     * Lays the line of `stream`'s water as the camera sees it into `out` through lay_brook (B0285): the stations
     * of build_water_line over `ground`, only the water `land` lets the eye of `anchor` see over the bank,
     * placed through `anchor` in mockup units. Where the bank hides all of the water, or the water it lets the
     * eye see lies wholly beside the columns from `left` to `right`, the line is that of the bed the eye sees
     * (build_bed_line), which is then what the picture shows of the brook. `flank` is the
     * line's account (stations, points seen, the columns, the points), `key` its cause key (the stations with water
     * seen, the bed's stations, the eye, the line the sign lies on, the columns): the caller tells the account when
     * the key changes (brook_tell), not with every frame the camera moves.
     * `kept` holds the stations between frames: they are read again only when `revision` (the ground's
     * PlantGroundSurface::revision), the brook or the eye differ from the read it holds (P0692).
     */
    static void follow_brook(const VivariumStreamView& stream, const PlantMeshArrays& ground, uint64_t revision,
                             const UiAnchor& anchor, const UiGround& land, float left, float right,
                             BrookSight& kept, ::godot::PackedVector2Array& out, std::string& flank,
                             std::string& key);

private:
    /** One sign as SHA places and marks it. */
    struct Sign {
        ::godot::Color tone;    // hud_sign_<id>_tone
        std::string at;         // hud_sign_<id>_at: crown, trunk, brook or screen
        double x = 0.0;         // hud_sign_<id>_x
        double y = 0.0;         // hud_sign_<id>_y
        UiIcon glyph;           // texts.hud.signs.<id>.glyph
    };

    /** One marker drawn last, for hit(). */
    struct Drawn {
        uint32_t sign = UINT32_MAX;
        ::godot::Vector2 centre;
    };

    /** Binds the sign `spec`; false with the missing name in `failed`. */
    bool bind_sign(const UiTheme& theme, const HudSignSpec& spec, Sign& out, std::string& failed) const;

    /** Where the sign stands this frame; false where the frame does not place its anchor. */
    bool place(const Sign& sign, const SignMarkerFrame& now, ::godot::Vector2& out) const;

    /** The marker of the shown sign at `centre`, the `order`-th to fade in. */
    void draw_marker(UiPen& canvas, const ::godot::Transform2D& frame, const SignMarkerFrame& now,
                     const HudSignShown& shown, size_t order, const ::godot::Vector2& centre);

    double radius_ = 0.0;               // hud_sign_radius
    double glyph_size_ = 0.0;           // hud_sign_glyph_size
    double line_w_ = 0.0;               // hud_sign_line
    double on_line_ = 0.0;              // hud_sign_on_line
    double pulse_radius_ = 0.0;         // hud_sign_pulse_radius
    double hit_radius_ = 0.0;           // hud_sign_hit_radius
    double stagger_ = 0.0;              // hud_sign_stagger
    double crown_min_h_ = 0.0;          // hud_sign_crown_min_h
    double crown_spread_ = 0.0;         // hud_sign_crown_spread
    double line_ = 0.0;                 // hud_line: the pulse
    uint32_t level_words_ = 0;          // hud.perception.levels[0]
    ::godot::Color disc_;               // OVERLAY_DISC
    std::vector<Sign> signs_;           // one per entry of hud.signs, in its order
    UiMotion fade_;                     // hud_anim_fade
    UiRing ring_;                       // the pulse, the disc and its ring
    SignReading reading_;               // the reading of the open sign
    std::vector<Drawn> drawn_;          // the markers drawn last
};

}  // namespace ase::adp::godot
