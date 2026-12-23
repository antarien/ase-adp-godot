#pragma once

/**
 * ASE GODOT ADAPTER - HUD BUILD, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_hud_build_pure.hpp
 * @brief       Whether a part of the HUD builds anew this frame, and how much of its build one frame's budget carries
 * @description PLAN_ASE_TICK T.7 point 5, AC-AVT-ADP-GODOT-0011 and 0012. The window run of 2026-12-05 carried
 *              hud_compose_cpu_usec 239600 in one second of the main thread, of it draw_arc_readout 67.7 ms,
 *              draw_band 66.6 ms and draw_skill 34.1 ms; the first builds of the window run 1130ze cost 186.3 ms,
 *              67.2 ms and 35.8 ms. A build is the shaping and rastering of a part's text (UiTextBlock::warm,
 *              UiTextBlock::ready): VivariumHud::draw walked every part in every frame, and a part shown first
 *              shaped and rastered all of it in that frame.
 *
 *              THE KEY. Each part keeps in a HudBuild the key of the data it last built whole. A frame builds a part
 *              only while the key of its data now differs from that key, or while a build of it is under way; a frame
 *              whose data equal what stands built does no work for the part. A key change during a build begins the
 *              build again for the new data; data that come back to what stands built end the build under way, as it
 *              built data no longer current.
 *
 *              THE BUDGET. One frame carries one budget of units for all parts together; a build spends at most what
 *              the parts before it left, and a build longer than a budget goes on over the frames after it. The unit
 *              is the caller's: the acceptance scenario hud_rebuild counts microseconds of the measured build costs,
 *              VivariumHud counts the glyphs of SHA's --ase-hud-text-warm-glyphs (hud_text_warm_glyphs), one per
 *              character shaped and one per glyph rastered. hud_build_slice is the build of a known cost; a part
 *              whose cost shows only by doing it opens the frame's step with hud_build_open, spends with
 *              hud_build_spend and closes with hud_build_close once its readying reports it whole.
 *
 *              THE KEY OF THE DATA. hud_build_text, hud_build_number and hud_build_real fold a text, a whole number
 *              or a real number into a key (FNV-1a over the bytes, the length after a text), so a part names the data
 *              it built by one number; a key of 0 starts a fold at GODOT_HUD_BUILD_FOLD_BASIS.
 *
 *              WHY THE CONSTANTS STAND HERE AND NOT IN types.hpp: types.hpp is the constant SSOT of the adapter and
 *              nearly every unit of the adapter includes it, so a line there compiles the whole adapter again (skill
 *              ase-tier-wipe, the way without a wipe). The two numbers of the fold belong to this one rule alone, as
 *              the numbers of the stick stand in godot_stick_wish.hpp beside their rule.
 *
 *              No Godot type stands here: the acceptance test runs the decision without a Godot process
 *              (tests/test_godot_acceptance_draw.hpp, hud_rebuild), and ArcReadout, SkyBand and SkillRings call the
 *              same functions in the window.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    PLAN_ASE_TICK T.7
 * @created     2026-12-07
 * @modified    2026-12-07
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <cstdint>
#include <string>

namespace ase::adp::godot {

constexpr uint64_t GODOT_HUD_BUILD_FOLD_BASIS = 14695981039346656037ull;  // FNV-1a 64-bit offset basis: the start of a fold
constexpr uint64_t GODOT_HUD_BUILD_FOLD_PRIME = 1099511628211ull;         // FNV-1a 64-bit prime: the step of a fold per byte

/** The build of one part of the HUD across its frames. */
struct HudBuild {
    uint64_t built = 0;      // the key of the data the part last built whole
    bool built_any = false;  // a build of the part ended whole at least once
    uint64_t building = 0;   // the key of the data the build under way builds
    bool open = false;       // a build is under way
    int64_t done = 0;        // the units the build under way has spent: 0 in the frame it begins
};

/**
 * Opens the frame's step of `build` for the data of `key`; true where the frame builds the part. False where the data
 * equal the data last built whole, and a build under way then ends unfinished. True where a build of the same key is
 * under way, its spent units kept; true with a build begun at no units spent otherwise, the first data, new data or
 * data that changed under a build.
 */
bool hud_build_open(HudBuild& build, uint64_t key);

/** Counts `units` spent by the build under way; nothing without one or for a count below 1. */
void hud_build_spend(HudBuild& build, int64_t units);

/** Ends the build under way as built whole where `finished`; it stays under way otherwise. */
void hud_build_close(HudBuild& build, bool finished);

/** True where the data of `key` equal the data `build` last built whole: a frame builds nothing of the part. */
bool hud_build_settled(const HudBuild& build, uint64_t key);

/**
 * The frame's step of a build of `cost` units for the data of `key`: opens it (hud_build_open), spends what is left of
 * the cost up to what `budget` still holds, takes it from `budget` and closes the build once the spent units reach
 * the cost. Returns the units spent in this frame, 0 for a part whose data stand built.
 */
int64_t hud_build_slice(HudBuild& build, uint64_t key, int64_t cost, int64_t& budget);

/** `key` with the bytes of `text` and its length folded in; a key of 0 starts a fold. */
uint64_t hud_build_text(uint64_t key, const std::string& text);

/** `key` with the eight bytes of `value` folded in; a key of 0 starts a fold. */
uint64_t hud_build_number(uint64_t key, int64_t value);

/** `key` with the bits of `value` folded in, 0.0 and -0.0 as one; a key of 0 starts a fold. */
uint64_t hud_build_real(uint64_t key, double value);

}  // namespace ase::adp::godot
