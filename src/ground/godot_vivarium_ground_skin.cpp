/**
 * ASE GODOT ADAPTER - THE GROUND SKIN OF THE VIEW, FRAME BY FRAME AROUND THE FIGURE IT LEADS
 *
 * @file        godot_vivarium_ground_skin.cpp
 * @brief       VivariumView::follow_ground_skin, VivariumView::clear_ground_skin - the raster store drawn around the led figure
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.7b points 1 to 3. Every frame the view takes the window store of the
 *              ground skin from the host manager (the batch of the host's thread is laid down on that take), finds
 *              the figure this seat leads and draws the skin with the chunk of that figure as the centre of every
 *              window. The chunk edge comes with the ground skin port of ase-pl-ptg (TER_CONST_CHUNK_SIZE, which the
 *              knot lattice of ase-gis spans exactly); the paint is the ground material of the focused patch, the
 *              same the old ground mesh takes. Before the first chunk edge came, without a scene or while no figure
 *              of this seat stands, nothing is drawn and the store keeps every tile it took. A new host or the end
 *              of the view removes every node and array of the skin, so the next host lays it anew.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    render/pipeline/stage
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-11-29
 * @modified    2026-12-09
 * @version     00.00.01.00005 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ground_reticle.hpp>
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/ground/godot_grnd_clip_view.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_mark.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>
#include <ase/math/math.hpp>

#include <cstdint>

namespace ase::adp::godot {

void VivariumView::follow_ground_skin() {
    GodotGrndRstResourceManager& store = resources_.ground_raster();
    const auto chunk_m = static_cast<double>(store.get_chunk_m());
    const VivariumFigureControls& controls = figure_state_.figure_controls_;
    // A FRAME THAT DOES NOT DRAW THE SKIN LETS GO OF IT (AC-AVT-ADP-GODOT-0010): the host thread swaps the store for a
    // buffer it laid up to the front's and takes the marks of the front's buffer as drawn (lay_back_store in
    // godot_host_resource_manager.cpp), so a skin left standing over undrawn marks would keep stale tiles; cleared,
    // the next drawn frame lays every level whole (make_level).
    const bool drawn_before = scene_state_.scene_ != nullptr && !scene_state_.ground_clip_.levels.empty();
    if (scene_state_.scene_ == nullptr || !(chunk_m > 0.0) || !controls.led_known) {
        if (drawn_before) {
            clear_ground_skin();
        }
        return;
    }
    const VivariumFigureView* led = nullptr;
    for (const VivariumFigureView& figure : resources_.get_figures()) {
        if (figure.object_id == controls.led) {
            led = &figure;
            break;
        }
    }
    if (led == nullptr) {
        if (drawn_before) {
            clear_ground_skin();
        }
        return;
    }
    // The chunk of the figure by whole chunk edges: node 0 of a chunk stands at chunk x chunk_m (get_height).
    const auto chunk_x = static_cast<int32_t>(ase::math::floor(static_cast<float>(led->x / chunk_m)));
    const auto chunk_z = static_cast<int32_t>(ase::math::floor(static_cast<float>(led->z / chunk_m)));
    // the marks of the ground state on the heights the store holds this frame: a disc ase-terrain levelled after the
    // last fill turns to soil as soon as its tile lands (mark_raster)
    (void)mark_raster(store, scene_state_.ground_discs_, scene_state_.ground_beds_, scene_state_.ground_marks_);
    (void)draw_ground_clip(scene_state_.scene_, store, chunk_x, chunk_z, chunk_m, ground_material(),
                           scene_state_.ground_marks_, scene_state_.ground_clip_);
    // the material state of the ground (rust, humus, ore per owner, UC-AMAS-29) as the last snapshot of ptg.ground.matl.v1
    paint_ground_material(scene_state_.ground_clip_, resources_.get_matl());
    // the levelling classes as next pass of the finest level, shown while the flatten mode is on (T.25 point 2) or
    // while the live HUD holds a verb that stabs a corner of the levelling raster (aplanar, cavar, amontoar; T.25
    // point 6, the tool of the ground mode): the live HUD takes every tap (VivariumView::input, hud_input), so the
    // old flatten button is never reached there and the flatten mode alone would never show the tiles in the game
    const auto chosen = hud_state_.hud_verbs_.find(hud_state_.hud_verb_seen_);
    const bool stab_chosen = chosen != hud_state_.hud_verbs_.end() && GroundReticle::stabs(chosen->second.op);
    (void)draw_ground_flat(resources_.ground_flat(), chunk_x, chunk_z, scene_state_.flattening_ || stab_chosen,
                           scene_state_.ground_clip_, scene_state_.ground_flat_);
    // the levelling raster is a shader of SHA the package stages to res://shaders/sha/ (T.25a point 4); missing
    // there, the ground shows without it and the error panel names the file (T.25a point 5), once
    const ::godot::Ref<::godot::ShaderMaterial>& flat = scene_state_.ground_flat_.material;
    if (flat.is_valid() && flat->get_shader().is_null() && failure_text_.is_empty()) {
        fail_hud(std::string("levelling raster shader missing ") + GODOT_GROUND_FLAT_SHADER_FILE);
    }
}

void VivariumView::clear_ground_skin() {
    clear_ground_flat(scene_state_.ground_clip_, scene_state_.ground_flat_);
    clear_ground_clip(scene_state_.scene_, scene_state_.ground_clip_);
}

}  // namespace ase::adp::godot
