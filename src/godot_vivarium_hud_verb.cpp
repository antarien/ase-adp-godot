/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD VERBS
 *
 * @file        godot_vivarium_hud_verb.cpp
 * @brief       VivariumView::send_hud_verb - a terrain verb of the hand tool through its port, toasted once it acted
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD 06.5, the mockup's applyTerr (m.html 979 to 991): a verb of
 *              hud.verbs (bed, flatten, level, lower, raise, loosen, measure) reads the ground under the tap with its
 *              own brush, goes through the port that carries it, and toasts only once it acted; over the root zone
 *              the toast turns into the verb's warning.
 *
 *              THE PLANTING HOLE (operator 2026-11-13, before the mockup's one-tap dibber, Q02 and Q04 of the TASK):
 *              the spade's cavar at the stem place opens the planting hole and amontoar over its seed fills it
 *              (VivariumCarryBridge::dig and cover, godot_vivarium_hud_carry_plant.cpp); the sow tool lays the seed
 *              in between. flora.seed.v1 carries no hole yet (register N0485, carrier N0448), so the bridge holds it
 *              and its gap is logged once on the edge (open_gap), never shown.
 *
 *              BACKEND GAPS OF THE VERBS: N0456 loosen, N0464 measure, N0485 the planting hole.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100388 - sow a new seed
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-13
 * @modified    2026-12-09
 * @version     00.00.21.00025 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/godot_patch_focus.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_mark.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/adp/godot/hud/drag/types.hpp>
#include <ase/adp/godot/hud/gap/types.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/string.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

/**
 * The block a loosen verb turns, laid on whole levelling tiles of edge `tile_m` (PLAN_ASE_VIVARIUM_PHASE_11_TERR
 * T.29 point 1, W-78): its side is twice the verb's breadth `half_m`, rounded up to whole tiles; an odd count of
 * tiles centres the block on the tile under the finger at `x`, `z`, an even count on the tile corner nearest it, so
 * every edge of the block runs on the raster and no tile is loosened in part. Before the ground skin record brought
 * the tile edge (tile_m 0) the block stays as the verb gave it. Writes the centre and the half side.
 */
void tile_block(double x, double z, double half_m, double tile_m, double& centre_x, double& centre_z, double& half) {
    centre_x = x;
    centre_z = z;
    half = half_m;
    if (!(tile_m > 0.0) || !(half_m > 0.0)) {
        return;
    }
    const auto tiles = static_cast<int64_t>(::godot::Math::ceil(2.0 * half_m / tile_m));
    half = static_cast<double>(tiles) * tile_m / 2.0;
    if (tiles % 2 == 1) {
        centre_x = (::godot::Math::floor(x / tile_m) * 2.0 + 1.0) * tile_m / 2.0;
        centre_z = (::godot::Math::floor(z / tile_m) * 2.0 + 1.0) * tile_m / 2.0;
    } else {
        centre_x = ::godot::Math::round(x / tile_m) * tile_m;
        centre_z = ::godot::Math::round(z / tile_m) * tile_m;
    }
}

}  // namespace

void VivariumView::send_hud_verb(const VivariumHudRequest& request) {
    const auto found = hud_state_.hud_verbs_.find(request.key);
    if (found == hud_state_.hud_verbs_.end()) {
        fail_hud("hud.verbs." + request.key);
        return;
    }
    const VivariumHudVerb& verb = found->second;
    const std::string& op = verb.op;
    settle_bed_choice();  // a verb or mode chosen earlier in this frame drops an old start before this tap lays one
    // The brush lies in mockup units; the ports read the ground under it on the canvas.
    const ::godot::Vector2 at = hud_state_.hud_frame_.xform(request.point);
    // THE READINGS AT THE TAP. hud_state_.hud_now_ was laid in the frame before the finger set down, its brush still where the
    // last tap left it (run v13-enxada-014635: soltar beside the ring toasted plain while the panel named the zone,
    // amontoar at the same spot warned from the stem tap before). applyTerr asks inRoot, hAt and slopeAt where the
    // finger set down (m.html 979), so the hand's ground is read again at this tap with the verb's own brush.
    HandSlotFrame hand = hud_state_.hud_now_.hand;
    hand.brush_m = verb.brush_m;
    GroundReticleFrame reticle = hud_state_.hud_now_.terrain.reticle;
    float tap_x = 0.0f;
    float tap_z = 0.0f;
    float nearest_px = -1.0f;
    reticle.brush_on = pick_ground(at, tap_x, tap_z, nearest_px);
    // ONE FINGER POINT, ONE GROUND: the same canvas point under the same camera names the ground the last lower or
    // raise acted on (VivariumHandBridge::stab, toUZ of m.html 383).
    const ::godot::Camera3D* eye = node_->get_viewport()->get_camera_3d();
    if (reticle.brush_on && eye != nullptr) {
        hud_state_.hud_hand_.stab(op == VivariumHud::OP_LOWER || op == VivariumHud::OP_RAISE, at, eye->get_global_transform(),
                       tap_x, tap_z);
    }
    reticle.brush_x = static_cast<double>(tap_x);
    reticle.brush_z = static_cast<double>(tap_z);
    hud_state_.hud_hand_.ground(hand, reticle);
    // A STAB OVER A GREY TILE SENDS NOTHING (T.25 point 5): the reticle draws its arrow in DOMAIN_ALERT there, the
    // class store names the tile grey (rock under thin earth, a mouth, a stem, roots or a building), and the tap is
    // refused here with its reason, before any port or bridge is asked
    const bool stab = op == VivariumHud::OP_FLATTEN || op == VivariumHud::OP_LOWER || op == VivariumHud::OP_RAISE;
    if (stab && reticle.brush_on && ground_flat_grey(resources_.ground_flat(), reticle.brush_x, reticle.brush_z)) {
        note("hud verb " + ::godot::String(request.key.c_str()) + " refused: grey levelling tile at " +
             ::godot::String::num(reticle.brush_x, 2) + "," + ::godot::String::num(reticle.brush_z, 2));
        return;
    }
    // applyTerr (m.html 979 to 991): a verb toasts only once it acted. The ports that carry an act answer whether
    // they took it (bed, flatten, level, lower, raise; the bed's first tap lays nothing); the acts no port carries yet act in the
    // bridge's frame, their gap logged once on the edge.
    bool acted = false;
    std::vector<HudPortValue> values;
    if (op == VivariumHud::OP_BED) {
        acted = bed(at);
    } else if (op == VivariumHud::OP_FLATTEN) {
        // aplanar stabs the corner of the levelling raster nearest the ground under the finger and lowers it (T.29
        // point 1): no disc, no brush; the ground point is the one picked above for the reticle
        if (reticle.brush_on) {
            acted = stroke_vertex(tap_x, tap_z, false);
        } else {
            note("hud verb " + ::godot::String(request.key.c_str()) + " at " + ::godot::String::num(at.x, 0) + "," +
                 ::godot::String::num(at.y, 0) + " result=none nearest_px=" + ::godot::String::num(nearest_px, 1));
        }
    } else if (op == VivariumHud::OP_LEVEL) {
        if (selected_place_ == GODOT_NO_PLACE && !start_.patches.empty()) {
            select(patch_focus_place(selected_place_, start_.patches.front().place));
        }
        acted = level();
    } else if (op == VivariumHud::OP_LOWER || op == VivariumHud::OP_RAISE) {
        const bool lowers = op == VivariumHud::OP_LOWER;
        // THE PLANTING HOLE (usecase:100388, Q02 and Q04): cavar at the stem place opens it, amontoar over its seed
        // fills it. flora.seed.v1 carries no hole yet (N0485): the bridge holds it and the gap is marked once. The
        // bridge answers first, so a hole is dug and filled on its own ground and never on the two taps within the
        // reach (B0297, run 20261113-133247: lower at z 15.88, raise at z 15.62, the heap rose beside the hole).
        std::string planted;
        const ::godot::Vector3 ground(tap_x, 0.0f, tap_z);
        ::godot::Vector3 hole = ground;
        const bool holed = lowers ? hud_state_.hud_carry_.dig(reticle.brush_on, ground, hole, planted)
                                  : hud_state_.hud_carry_.cover(reticle.brush_on, ground, hole, planted);
        if (holed) {
            open_gap(VivariumCarryBridge::GAP_PLANT, request.kind);
        }
        note(::godot::String(("hud plant " + std::string(lowers ? "dig " : "cover ") +
                              (holed ? "done: " : "refused: ") + planted).c_str()));
        if (!reticle.brush_on) {
            note("hud verb " + ::godot::String(request.key.c_str()) + " at " + ::godot::String::num(at.x, 0) + "," +
                 ::godot::String::num(at.y, 0) + " result=none nearest_px=" + ::godot::String::num(nearest_px, 1));
        } else {
            // cavar lowers and amontoar raises the corner of the levelling raster nearest the hole (T.29 point 1):
            // one stab of the kernel's step, no brush and no depth of the verb
            acted = stroke_vertex(hole.x, hole.z, !lowers);
        }
    } else if (op == VivariumHud::OP_LOOSEN) {
        // applyTerr soltar (m.html 980): the stroke goes to the owner on ptg.loosen.v1 (B0649), ase-pl-ptg files
        // it as a cultivation order to ase-terrain. The bridge still loosens the points under the brush while
        // flora.patch.v1 carries no loose soil back (N0456); the crumbs and the patch's share read it from there.
        open_gap(GODOT_HUD_GAP_LOOSE, request.kind);
        // The block goes on whole levelling tiles (T.29 point 1): the owner and the bridge loosen the same tiles.
        if (reticle.brush_on) {
            double centre_x = 0.0;
            double centre_z = 0.0;
            double half = 0.0;
            tile_block(reticle.brush_x, reticle.brush_z, verb.brush_m, reticle.tile_m, centre_x, centre_z, half);
            (void)loosen(static_cast<float>(centre_x), static_cast<float>(centre_z), static_cast<float>(half),
                         static_cast<float>(verb.depth_m));
            hud_state_.hud_loose_.loosen(centre_x, centre_z, half);
        }
        acted = true;
    } else if (op == VivariumHud::OP_MEASURE) {
        // ALT f1(hAt) M · DECLIVE round(slopeAt)°: the ground under the brush as the bridge reads it (N0464).
        open_gap(VivariumHud::GAP_MEASURE, request.kind);
        values.push_back(HudPortValue{"m", hud_decimals(hand.height_m, 1)});
        values.push_back(HudPortValue{"deg", hud_decimals(hand.slope_deg, 0)});
        acted = true;
    } else {
        fail_hud("hud.verbs." + request.key + ".op");
        return;
    }
    if (!acted) {
        return;
    }
    // THE ROOT ZONE. A brush over the roots turns the toast into the verb's warning in DOMAIN_ALERT: loosening hurts
    // only living roots (inRoot && !S.dead), shaping warns of the zone whatever the birch's state; a verb whose
    // roots word is empty warns of nothing (the bed, the level of the whole patch, the measure).
    const bool warn = !verb.roots.empty() && hand.in_roots && (op != VivariumHud::OP_LOOSEN || !hand.dead);
    if (warn && op == VivariumHud::OP_LOOSEN) {
        // RAÍZES FERIDAS costs the bridge's growth (S.grow - 4 of 100, m.html 980), N0454 and N0456
        hud_state_.hud_bridge_growth_ = ase::math::max(0.0, hud_state_.hud_bridge_growth_ - hud_state_.hud_loose_.root_cost());
    }
    const std::vector<HudPortValue> none;
    const std::string colour =
        warn ? std::string(GODOT_HUD_COLOUR_REFUSED)
             : std::string("DOMAIN_") + ::godot::String(verb.tone.c_str()).to_upper().utf8().get_data();
    note(::godot::String(("hud verb " + request.key + " toast=" + (warn ? verb.roots : verb.toast)).c_str()));
    std::string failed;
    if (!hud_state_.hud_.toast(warn ? verb.roots : verb.toast, warn ? none : values, colour, failed)) {
        fail_hud(failed);
    }
}

}  // namespace ase::adp::godot
