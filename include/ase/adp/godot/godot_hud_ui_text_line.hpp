#pragma once

/**
 * ASE GODOT ADAPTER - HUD UI TEXT LINE
 *
 * @file        godot_hud_ui_text_line.hpp
 * @brief       One line of HUD text as the mockup's T draws it: face, tracking, case, anchor, shadow, fade
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.3, primitive UiTextBlock. Cut from
 *              godot_hud_ui_text_class.hpp by purpose (header ratchet, WRFL_ASE_TIER_WIPE rule 1), as that one was
 *              cut from godot_hud_ui_text_block.hpp: a block that holds a line includes this header; the place it
 *              lays every frame stands in godot_hud_ui_text_place.hpp, the records of its glyphs and its readying in
 *              godot_hud_ui_text_glyph.hpp, its icons in godot_hud_ui_text_icon.hpp. The pen is named through
 *              godot_hud_ui_pen_decl.hpp: the line is drawn onto a pen it is handed, so a change to the pen's class
 *              compiles no holder of a line.
 *
 *              The mockup's T(x, y, s, o) is an SVG text of one of three classes, always with the class sh:
 *                t   the display face in its medium weight, letter spacing hud_tracking_label, upper case
 *                tb  the display face in its semibold weight, letter spacing hud_tracking_title, upper case
 *                d   the data face (Fira Code, the Nerd Font that also carries every icon), no spacing, as written
 *                sh  paint-order stroke: an outline of OVERLAY_SHADOW at hud_text_shadow_width under the fill
 *              One text of the HUD is written past T, a bare <text class="d"> without sh: the stack count of
 *              itemsIn (m.html 756), dark ink on the pouch's linen. UiTextPlace::bare draws it without the outline;
 *              with it the count was a black smudge (run 20261113-box80-bag, likeness_bag_pouch).
 *              font-size o.z (hud_text_size when the caller gives none - the caller reads it through size()),
 *              text-anchor o.a (start, middle, end), the fill o.col (OVERLAY_INK when it gives none), the
 *              opacity o.op, the fade-in (.fade, hud_anim_fade_ms and hud_anim_fade_ease) after the delay o.d,
 *              and the one rotation the mockup uses, rotate(a px py).
 *
 *              SHAPED, NOT SPELLED. The line is shaped by Godot's TextServer, so the font's kerning and its
 *              glyph substitutions stand as a browser draws them; the letter spacing is added after every
 *              cluster in floating point, as CSS letter-spacing does, never rounded to whole pixels.
 *
 *              RASTERED AT THE SCREEN'S PIXELS. The HUD draws in the mockup's units under a frame transform,
 *              and the project stretches its canvas onto the window (canvas_items), so neither a mockup unit nor
 *              a canvas unit is a screen pixel. A glyph rastered at either and carried onto the screen is
 *              resampled, and that resampling is the blur of a letter that is a vector. So the line takes the
 *              device transform, the pen's screen() times the frame, rasters at the nearest whole screen pixel
 *              size it gives (hud_raster) and draws its glyphs 1:1 with oversampling 1, NEVER scaled: the start of
 *              its baseline lands on a whole screen pixel, and the width it reports is the pixel advance over the
 *              device scale. Godot's font sizes are whole numbers while the mockup's are not (7.2, 8.6); the
 *              nearest whole pixel size is the one a browser would pick. A rotated line turns in screen pixels.
 *
 *              RUNS. A line is a sequence of HudRun: text in the block's face, or an ICON_* drawn through
 *              UiIcon on the line's baseline as the inline glyph it is. Port values ({name}) are filled in by
 *              the caller through fill_words (godot_hud_ui_word_fill.hpp) before set; this unit draws what it
 *              is handed.
 *
 *              READIED BEFORE IT SHOWS (P0777). A line's glyphs are shaped and rastered a budget of SHA's
 *              --ase-hud-text-warm-glyphs a frame before the line first draws (warm, ready), never a whole sample
 *              in one frame, and a size the text server opens with a unit stands alone in its frame (warm_take).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    P0777
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_motion.hpp>
#include <ase/adp/godot/godot_hud_ui_text_glyph.hpp>
#include <ase/adp/godot/godot_hud_ui_text_icon.hpp>
#include <ase/adp/godot/godot_hud_ui_text_place.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/classes/font_file.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** One line of HUD text of one of the mockup's classes t, tb and d. */
class UiTextBlock {
public:
    /** Binds the class t: display medium, its spacing, upper case. False with the missing name in `failed`. */
    bool bind_label(const UiTheme& theme, std::string& failed);

    /** Binds the class tb: display semibold, its spacing, upper case. */
    bool bind_title(const UiTheme& theme, std::string& failed);

    /** Binds the class d: the data face, no spacing, as written. */
    bool bind_data(const UiTheme& theme, std::string& failed);

    /** The mockup's default font size (hud_text_size), for a caller whose T gives no o.z. */
    double size() const { return size_; }

    /** The mockup's default fill (OVERLAY_INK, var(--hud)), for a caller whose T gives no o.col. */
    const ::godot::Color& ink() const { return ink_; }

    /** The text of the line as one run. False when an icon of it cannot be bound, with its name in `failed`. */
    bool set(const std::string& text, std::string& failed);

    /** The runs of the line. False when an icon of them cannot be bound, with its name in `failed`. */
    bool set(const std::vector<HudRun>& runs, std::string& failed);

    /**
     * The advance of the whole line at `size` under `frame` on `canvas`, in the mockup's units (spacing included):
     * the line is shaped at the screen pixels the pen's screen() times the frame gives it, as draw shapes it.
     */
    double width(const UiPen& canvas, const ::godot::Transform2D& frame, double size);

    /** Draws the line under `frame`, the transform from the mockup's units to the canvas the HUD draws on. */
    void draw(UiPen& canvas, const ::godot::Transform2D& frame, const UiTextPlace& place);

    /** The CPU time of the drawing thread the last draw spent shaping the line anew, 0 when it kept its glyphs. */
    uint64_t shape_usec() const { return shape_usec_; }

    /**
     * Readies the face at the raster `size` under `frame` on `canvas` gives, before the line first shows (P0692):
     * the text server builds a raster size of a face on the first line shaped and drawn at it, 71.3 ms for the
     * reading's value in the hand at the first act (run p0692-split), and rasters a glyph on its first draw, 40.1 ms
     * for the letters of the reading's label and value while only the digits were readied (run p0692-warm).
     * warm() shapes WARM_NUMBERS and the theme's alphabet() at that raster, then rasters the glyphs the shaper named
     * for the fill and the outline draw() uses. THE SHAPING IS SLICED TOO (P0777): one sample shaped whole cost
     * 21518 usec on hephaistos and 37526 usec on VM100 in one frame; each call shapes and rasters at most `budget`
     * characters and glyphs and takes one from `budget` for each, and a size the text server holds no cache of
     * (the raster, or the outline at it) is opened by one unit alone, which spends the whole budget (warm_take).
     * The budget a holder starts a frame with is SHA's --ase-hud-text-warm-glyphs (hud_text_warm_glyphs).
     */
    void warm(const UiPen& canvas, const ::godot::Transform2D& frame, double size, int64_t& budget);

    /**
     * Readies the line's own runs, as set, at the raster draw() gives them under `frame` on `canvas`, a slice a call
     * by the same budget as warm(); true once every glyph of them is shaped and rastered for fill and outline, so a
     * draw of the line rasters nothing (P0777). A holder whose lines wait on their fade readies them with one budget
     * a frame and shows none before all are ready (TrailView). New runs begin the pass again; the same runs set
     * again keep it, as a held line is set every frame and is never shaped while it waits.
     */
    bool ready(const UiPen& canvas, const ::godot::Transform2D& frame, double size, int64_t& budget);

private:
    static constexpr const char32_t* WARM_NUMBERS = U"+-.0123456789";  // what String::num and a sign write

    /** The outline radius draw() strokes the shadow with, in the text server's units, at `pixel` per unit. */
    int64_t outline(double pixel) const;

    /** The raster size draw() gives a line of `size` under `frame` on `canvas`, 0 where it would draw nothing. */
    int64_t raster_of(const UiPen& canvas, const ::godot::Transform2D& frame, double size, double& pixel) const;

    /** Begins `pass` at `raster` over the characters of `text`, each once, in the case the class writes. */
    void begin(UiTextWarm& pass, const ::godot::String& text, int64_t raster, double pixel) const;

    /** Shapes and rasters the next slice of `pass` within `budget` (warm_take); marks it done at its end. */
    void step(UiTextWarm& pass, int64_t& budget) const;

    bool bind_face(const UiTheme& theme, const ::godot::Ref<::godot::FontFile>& face, const char* face_name,
                   double spacing_em, bool upper, std::string& failed);
    void shape(int64_t raster);

    const UiTheme* theme_ = nullptr;           // the theme the icons of a run bind against
    ::godot::Ref<::godot::FontFile> face_;     // the face of the class
    ::godot::Ref<::godot::FontFile> icon_face_;  // the data face, whose metrics place an icon on the baseline
    double spacing_em_ = 0.0;                  // the letter spacing of the class, in em
    bool upper_ = false;                       // text-transform uppercase of the class
    double size_ = 0.0;                        // hud_text_size
    double shadow_width_ = 0.0;                // hud_text_shadow_width
    double warm_budget_ = 0.0;                 // hud_text_warm_glyphs: the glyphs a frame readies (at 8 at most 1.2 ms, p0692-budget)
    ::godot::Color ink_;                       // OVERLAY_INK
    ::godot::Color shadow_;                    // OVERLAY_SHADOW
    UiMotion fade_;                            // hud_anim_fade
    std::vector<HudRun> runs_;                 // the runs as set
    std::vector<UiTextGlyph> glyphs_;          // the shaped glyphs of the text runs
    std::vector<UiTextIcon> icons_;            // the icons of the icon runs
    int64_t shaped_raster_ = 0;                // the raster size glyphs_ were shaped at; 0 = not shaped
    double advance_ = 0.0;                     // the advance of the whole line, in raster pixels
    uint64_t shape_usec_ = 0;                  // the CPU time of the last draw's shape(), 0 when it kept glyphs_
    UiTextWarm alphabet_warm_;                 // warm(): the numbers and the alphabet
    UiTextWarm line_warm_;                     // ready(): the line's own runs
};

}  // namespace ase::adp::godot
