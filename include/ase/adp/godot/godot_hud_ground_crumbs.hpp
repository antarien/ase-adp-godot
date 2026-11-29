#pragma once

/**
 * ASE GODOT ADAPTER - HUD GROUND CRUMBS
 *
 * @file        godot_hud_ground_crumbs.hpp
 * @brief       The broken-up soil where a loosen verb or the weather loosened the ground, as a layer of the ground
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD row N08, the mockup's drawGround after the rows (m.html 441 to
 *              444): "broken-up soil: dark crumbs where the hoe or the stick went in". They lie on the ground in
 *              every mode, so TerrainKit hands them over with the rows of its ground layer (ground_rows, in the mode
 *              terrain ground_terrain).
 *
 *              A LAYER OF THE GROUND, NEVER A DRAWING OVER IT (row N08, BAUFORM 2026-11-29). The loosened soil is
 *              painted by the ground material itself (plant_ground.gdshader, THE LOOSENED SOIL PAINTS): drawn as flat
 *              ellipses on the HUD canvas it took neither the light nor the grain nor the soil water of the ground
 *              under it and stood as cut-out spots with hard rims. GroundCrumbs::paint hands the frame's looseness
 *              raster to the ground shader as the global texture GODOT_GROUND_LOOSE over the world rectangle the
 *              raster's points span, and the measures of the layer as the other GODOT_GROUND_LOOSE_* globals; the
 *              shader filters the raster, breaks it into patches by its noise and blends the crumbly soil colour in.
 *
 *              THE LOOSE GRID. The loosened share of each point is the frame's: its columns and rows from the
 *              south-west point at the step east and north, one share 0..1 per point (row * columns + column). The
 *              owner's raster terrain.loose.v1 fills it once it stands (N0456), the bridge VivariumLooseBridge from
 *              the taps of the loosen verbs before; the layer paints whatever the frame carries.
 *
 *              THE MEASURES. hud_crumb_floor is the looseness under which the ground stays as it is, hud_crumb_edge
 *              the looseness over which a patch fades in above it, hud_crumb_patch_m the metres of the noise that
 *              breaks a loosened area into patches, hud_crumb_warp_m the metres of the noise that moves the place
 *              the raster is read at, hud_crumb_fine_m the metres of the crumb grain. The soil colour is
 *              hud_crumb_lit_* plus hud_crumb_dark_* per channel over 255, the colour at full light, since the
 *              scene's sun and sky light the ground as in row N06; the layer takes hud_crumb_alpha plus
 *              hud_crumb_alpha_loose times the share of the ground.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    render/pipeline/stage
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @register    N0456 (flora.patch.v1 loose: the bridge lays the grid), carrier N0448
 * @created     2026-11-12
 * @modified    2026-11-29
 * @version     00.02.33.00133 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_theme.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

// The global shader parameters of the loosened soil; project.godot declares each under [shader_globals], since a
// shader that reads a global the project does not declare does not compile.
constexpr const char* GODOT_GROUND_LOOSE = "ground_loose";                // global: the looseness raster, one float 0..1 per point
constexpr const char* GODOT_GROUND_LOOSE_RECT = "ground_loose_rect";      // global: west, south, width, depth of the raster in world metres
constexpr const char* GODOT_GROUND_LOOSE_SOIL = "ground_loose_soil";      // global: the crumbly soil colour, alpha 1 while a raster stands
constexpr const char* GODOT_GROUND_LOOSE_SHAPE = "ground_loose_shape";    // global: floor, edge, base share, share per looseness
constexpr const char* GODOT_GROUND_LOOSE_GRAIN = "ground_loose_grain";    // global: metres of the patch noise, of the warp, of the crumb grain
constexpr const char* GODOT_GROUND_LOOSE_BYTES_META = "ase_ground_loose_bytes";      // meta of the RenderingServer: the raster the texture holds
constexpr const char* GODOT_GROUND_LOOSE_TEXTURE_META = "ase_ground_loose_texture";  // meta of the RenderingServer: the texture handed over

/** The loosened soil this frame. */
struct GroundCrumbsFrame {
    const std::vector<double>* loose = nullptr;  // the share 0..1 per point of the loose grid, row * columns + column
    int64_t columns = 0;                         // points of the loose grid east
    int64_t rows = 0;                            // points of the loose grid north
    double west_x = 0.0;                         // the south-west point, world metres east
    double south_z = 0.0;                        // the south-west point, world metres north
    double step_x_m = 0.0;                       // the distance of two points east, metres
    double step_z_m = 0.0;                       // the distance of two points north, metres
};

/** The loosened soil as a layer of the ground material. */
class GroundCrumbs {
public:
    /** Binds the measures; false with the missing name in `failed`. */
    bool bind(const UiTheme& theme, std::string& failed);

    /**
     * Hands the looseness raster of `now` and the measures of the layer to every soil material at once (the
     * GODOT_GROUND_LOOSE_* globals); the texture is written anew only when a share of the raster or its size moved.
     * A frame without a raster hands alpha 0, so the ground stays as its soils paint it.
     */
    void paint(const GroundCrumbsFrame& now) const;

private:
    double floor_ = 0.0;        // hud_crumb_floor
    double edge_ = 0.0;         // hud_crumb_edge
    double patch_m_ = 0.0;      // hud_crumb_patch_m
    double warp_m_ = 0.0;       // hud_crumb_warp_m
    double fine_m_ = 0.0;       // hud_crumb_fine_m
    double lit_r_ = 0.0, lit_g_ = 0.0, lit_b_ = 0.0;     // hud_crumb_lit_*
    double dark_r_ = 0.0, dark_g_ = 0.0, dark_b_ = 0.0;  // hud_crumb_dark_*
    double alpha_ = 0.0;        // hud_crumb_alpha
    double alpha_loose_ = 0.0;  // hud_crumb_alpha_loose
};

}  // namespace ase::adp::godot
