#pragma once

/**
 * ASE GODOT ADAPTER - HUD SKILL RINGS
 *
 * @file        godot_hud_skill_rings_draw.hpp
 * @brief       The two skill rings of the game HUD: DCD above, ACD below, the remaining time of the learning entries
 * @description MIG_ASE_SKILL_RSM step B5, usecase:101305 show skill progress. The prototype draws two wheels on the
 *              right of its screen (PercentageWheel at 1340,180 for DCD and at 1340,300 for ACD,
 *              PLAN_ASE_VIVARIUM_RSM_REF "zwei Kreisanzeigen rechts"): the general remaining time of what the figure
 *              learns, as important as the bars at the foot (operator order 2026-11-25). They stand in the game HUD,
 *              never in the debug drawer, drawn on the layer skill that every mode of hud.modes names after its band:
 *
 *                track    the full ring of radius r about (x, <ring>_y), OVERLAY_INK_FAINT at line
 *                arc      from the top clockwise over the share of a turn, DOMAIN_TIME at line: the ring closes as
 *                         the time of its row fills
 *                per cent texts.hud.skill_ring.percent at (x, <ring>_y + pct_dy), data face pct_size, middle,
 *                         OVERLAY_INK
 *                word     texts.hud.skill_ring.<ring> at (x + word_dx, <ring>_y + word_dy), label face word_size,
 *                         anchored at its end, OVERLAY_INK
 *
 *              Every name above stands for hud_skill_ring_<name>; the ring DCD is GODOT_RSM_RING_DCD, ACD is
 *              GODOT_RSM_RING_ACD.
 *
 *              THE PLACE IS MEASURED, never taken from a neighbour (theme.css, THE SKILL RINGS): on the frame of the
 *              top band the corner x 304 to 356, y 42 to 104 is free of the arc's rings, its hit and its readout, the
 *              battery, the figure's mark and the body rail CORPO; the two rings fill it at x 340.
 *
 *              THE SHARES ARE THE OWNER'S: DCD is the largest dcd_shr, ACD the largest acd / acd_max over the learning
 *              entries of the seat's figure that avatar.skill.v1 laid this frame (debug_rsm_shares); the rings count
 *              nothing. A frame whose port names no entry keeps the shares drawn last, as the timer table keeps its
 *              last set; before the first learning order both rings stand at 0 %.
 *              THE LOOK OF A RING (PLAN_ASE_VIVARIUM_RSM_HUD_EXT step 5): track and arc are strips of quads along the
 *              circle (hud_rsm_ring_segments per turn) on the UiShade the view hands in (SkillRingsFrame::shade), drawn
 *              with the block's material of hud_rsm_ring.gdshader: a conical gradient from the tail to the head of the
 *              arc, a glowing head and a shaded inner edge. Radius, width, place and share stay those of the tokens
 *              hud_skill_ring_* (U.3, T13). While a part that comes and goes stands over the rings
 *              (SkillRingsFrame::flat), without a shade and while the shader did not load, track and arc are drawn
 *              flat through UiRing as before.
 *
 *              BUILT ONLY ANEW WHAT CHANGED (PLAN_ASE_TICK T.7 point 5, AC-AVT-ADP-GODOT-0011 and 0012). The per cent
 *              of a ring is filled and set only when the text it writes changes; the strips of track and arc are laid
 *              anew only when a share or the transform onto the screen changes, and a frame that keeps both lays the
 *              strips laid last onto the shade again. ready() readies the glyphs of the rings, a slice of the frame's
 *              one budget, before the rings first show and while they show: the data face at the raster of the per
 *              cent, the per cents as set and the two words; it builds only while the key of the per cents and the
 *              rasters differs from the key it last readied whole (hud_build_open, godot_hud_build_pure.hpp). The
 *              window run 1130ze measured the first build of the rings at 35.8 ms in one frame.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_074
 * @category    ecs/module
 * @usecase     usecase:101305 - show skill progress
 * @actor       Skill Measurement Tracker (SKILMEATRA)
 * @created     2026-11-25
 * @modified    2026-12-07
 * @version     00.00.02.00004 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_build_pure.hpp>
#include <ase/adp/godot/godot_hud_ui_ring.hpp>
#include <ase/adp/godot/godot_hud_ui_shade.hpp>
#include <ase/adp/godot/godot_hud_ui_text_class.hpp>
#include <ase/adp/godot/godot_hud_ui_text_place.hpp>
#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <ase/adp/godot/godot_hud_ui_pen_decl.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

/** The shares of the two rings for this frame, written by the view from the learning entries of the seat's figure. */
struct SkillRingsFrame {
    bool known = false;  // the port named at least one learning entry of the seat's figure this frame
    double dcd = 0.0;    // DebugRsmShares::dcd: the largest share of the grace left, 0 to 1
    double acd = 0.0;    // DebugRsmShares::acd: the largest share of the fluctuation, 0 to 1
    double tuc = 0.0;    // DebugRsmShares::tuc: the largest share of the time under condition, 0 to 1 (EXT_2 row 19)
    bool flat = false;   // a layer drawn after the rings stands over them (window, drag, debug, toast), set by the HUD: flat through UiRing
    UiShade* shade = nullptr;  // the view's shade of hud_rsm_ring.gdshader, set by the view; nullptr: flat through UiRing
};

/** The two skill rings of the game HUD. */
class SkillRings {
public:
    /** Binds every hud_skill_ring_* token, the ring drawer, the tones and the words; false with the missing name. */
    bool bind(const UiTheme& theme, std::string& failed);

    /** Draws both rings under `frame`, `elapsed` seconds after the view appeared; false with the reason. */
    bool draw(UiPen& canvas, const ::godot::Transform2D& frame, const SkillRingsFrame& now, double elapsed, bool still,
              std::string& failed);

    /**
     * Readies the glyphs of both rings under `frame`, a slice of the frame's one `budget` taken from it: the data face
     * at the raster of the per cent (UiTextBlock::warm), the per cents as set and the words (UiTextBlock::ready).
     * Nothing while the per cents and rasters keep the key last readied whole (hud_build_open); VivariumHud calls it
     * in every frame, before the rings first show and while they show.
     */
    void ready(const UiPen& canvas, const ::godot::Transform2D& frame, int64_t& budget);

    /** The share ring `which` (GODOT_RSM_RING_*) shows now: the frame's while its port names an entry, else the last. */
    double shown(uint32_t which) const;

    /** Appends each ring's square with its word as last drawn, under the frame of the top band: static parts a world
     *  sign never covers (EXT_2 row 511); nothing before the first draw. */
    void places(std::vector<::godot::Rect2>& out) const;

    /** True with `which` (GODOT_RSM_RING_*) when `point`, in the frame of the top band, lies on a ring's square or its
     *  word as last drawn: the touch that shows the ring's hint (PLAN_ASE_VIVARIUM_RSM_HUD_EXT EXT.2). */
    bool hit(const ::godot::Vector2& point, uint32_t& which) const;

private:
    /** Appends to the arrays the strip of quads from 0 over `sweep` degrees of the ring at `centre`, in screen pixels,
     *  each corner in `tone`; `along` false gives every corner UV.x 2, the track's mark (hud_rsm_ring.gdshader). */
    void lay_strip(const ::godot::Transform2D& place, const ::godot::Vector2& centre, double sweep,
                   const ::godot::Color& tone, bool along, ::godot::PackedVector2Array& points,
                   ::godot::PackedColorArray& colors, ::godot::PackedVector2Array& uvs,
                   ::godot::PackedInt32Array& indices) const;

    /** Ring `which` at its centre with its share, its per cent and its word; on the shade its strips are laid only
     *  where `lay` (the shares or the screen changed), else the strips laid last stand. False with the reason. */
    bool ring(UiPen& canvas, const ::godot::Transform2D& frame, uint32_t which, const UiTextPlace& text, bool lay,
              std::string& failed);

    const UiTheme* theme_ = nullptr;
    UiRing ring_;                       // the arc drawer of the HUD's rings
    double x_ = 0.0;                    // hud_skill_ring_x: the centre of both rings
    double dcd_y_ = 0.0;                // hud_skill_ring_dcd_y: the centre of the upper ring
    double acd_y_ = 0.0;                // hud_skill_ring_acd_y: the centre of the lower ring
    double r_ = 0.0;                    // hud_skill_ring_r
    double line_ = 0.0;                 // hud_skill_ring_line
    double word_dx_ = 0.0;              // hud_skill_ring_word_dx: the end of the word left of the centre
    double word_dy_ = 0.0;              // hud_skill_ring_word_dy
    double word_size_ = 0.0;            // hud_skill_ring_word_size
    double pct_dy_ = 0.0;               // hud_skill_ring_pct_dy
    double pct_size_ = 0.0;             // hud_skill_ring_pct_size
    ::godot::Color track_;              // OVERLAY_INK_FAINT: the full ring under the arc
    ::godot::Color time_;               // DOMAIN_TIME: the arc of the share
    ::godot::Color ink_;                // OVERLAY_INK: word and per cent
    std::vector<HudRun> percent_;       // texts.hud.skill_ring.percent: "{value} %"
    std::vector<UiTextBlock> words_;    // the word of each ring, by GODOT_RSM_RING_*
    std::vector<UiTextBlock> values_;   // the per cent of each ring, by GODOT_RSM_RING_*
    std::vector<double> held_;          // the share of each ring drawn last, by GODOT_RSM_RING_*
    std::vector<::godot::Rect2> drawn_; // each ring's square joined with its word as last drawn, by GODOT_RSM_RING_*
    ::godot::Ref<::godot::ShaderMaterial> material_;  // hud_rsm_ring.gdshader with its uniforms; null while it did not load
    double segments_ = 0.0;             // hud_rsm_ring_segments: quads per full turn of a strip
    bool shaded_ = false;               // this frame lays its track and arc on shade_
    ::godot::PackedVector2Array points_;  // the strips of this frame in screen pixels
    ::godot::PackedColorArray colors_;    // the tone of every corner
    ::godot::PackedVector2Array uvs_;     // along and across of every corner
    ::godot::PackedInt32Array indices_;   // two triangles per quad
    uint64_t strip_key_ = 0;              // the shares and the screen transform the strips were laid for (T.7)
    bool strip_laid_ = false;             // the strips stand laid for strip_key_ on the shade
    std::vector<std::string> percent_set_;  // the per cent of each ring as written when it was set last, by GODOT_RSM_RING_*
    HudBuild build_;                      // the readying of the rings' glyphs, keyed by the per cents and their rasters (T.7)
};

}  // namespace ase::adp::godot
