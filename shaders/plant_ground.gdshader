/**
 * ASE GODOT ADAPTER - PLANT GROUND
 *
 * @file        plant_ground.gdshader
 * @brief       The ground mesh of samples and cells with its cover, bare soil, banks, brook beds, grid and contours
 * @description The ground of the care view (usecase:100387 view the plant) where it is a mesh of samples and cells: the
 *              floor, ceiling and wall of the galleries (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b point 4). One
 *              ShaderMaterial per soil over the whole mesh, its cover the material of the soil's role
 *              (godot_plant_look.cpp). The paint is the one of every ground the Godot clients draw and lives in SHA
 *              (ground_paint_uniforms.gdshaderinc and ground_paint.gdshaderinc, staged to res://shaders/sha/), so the
 *              skin of the ground (ground_clip.gdshader) and this mesh meet in one colour. This shader hands the paint
 *              what its mesh carries per vertex:
 *              - THE GROUND STATE: the vertex colour mark_ground lays (godot_plant_geometry.hpp) - red where ase-terrain
 *                levelled the disc of a patch, which turns to bare soil, green where a brook's bed runs, which turns to
 *                wet gravel.
 *              - THE GROUND MIX: CUSTOM0 carries per vertex the shares of sand, grass and dirt the ground mix port
 *                ptg.ground.mix.v1 named (mix_ground) and 1 in alpha; alpha 0 keeps the cover.
 *              - THE COVER: UV carries the world place of the sample (ase-render-data, RenderDataGrndVtxCalcSystem).
 *
 * @module     ase-adp-godot
 * @layer      5 (Adapter)
 * @design     DSGN_018
 * @category   render/pipeline/stage
 * @usecase    usecase:100387 - view the plant
 * @actor      Plant Keeper (PLNTKEEPER)
 * @created     2026-11-11
 * @modified    2026-11-29
 * @version     00.00.01.00003
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */
shader_type spatial;
render_mode cull_back;
varying vec3 world_pos;
varying vec3 world_normal;
varying vec4 ground_mix;
#include "res://shaders/sha/ground_paint_uniforms.gdshaderinc"
void vertex() {
    world_pos = (MODEL_MATRIX * vec4(VERTEX, 1.0)).xyz;
    world_normal = (MODEL_MATRIX * vec4(NORMAL, 0.0)).xyz;
    ground_mix = CUSTOM0;
}
void fragment() {
#define GROUND_PAINT_SOIL COLOR.r
#define GROUND_PAINT_BED COLOR.g
#define GROUND_PAINT_MIX ground_mix
#define GROUND_PAINT_UV UV
#include "res://shaders/sha/ground_paint.gdshaderinc"
}
