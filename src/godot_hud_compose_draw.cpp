/**
 * ASE GODOT ADAPTER - HUD COMPOSE DRAW
 *
 * @file        godot_hud_compose_draw.cpp
 * @brief       VivariumHud: draws the weather, the world's things and the layers of the mode, the toast inside the inventory
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.5, see godot_hud_compose.hpp. In every mode, as the
 *              mockup's drawScene, the things on the ground and the tool place in the world come first; the WeatherVeil and the
 *              ScreenShade lie over the scene; then each layer of HudShown::layers in the order hud.modes names
 *              them. The Toast belongs to the inventory layer as the mockup's hand() closes with it (m.html 749):
 *              after the hand, the belt and the bag icon, under the windows, the reading, the debug layer and the
 *              ghost, and gone wherever the inventory is (arrive, sky, sys, the open debug drawer); it moves up while
 *              the terrain or a thing in the hand occupies the foot (the mockup's busy). The sky band draws on the
 *              top band's frame; the hand, the belt, the bag icon, the bars and the toast draw on the frame itself,
 *              because their place tokens already stand on the bottom edge (PLAN_ASE_VIVARIUM_LANDSCAPE, anchor U:
 *              the row of each token in vivarium_hud_place.json carries cover.hand, UiTheme::measure applies it once).
 *              This unit also answers where a thing was last drawn, in the frame's units, where a drag takes it up.
 *
 *              THE TOP BAND BUILDS ONLY WHAT CHANGED (PLAN_ASE_TICK T.7 point 5, AC-AVT-ADP-GODOT-0011 and 0012): the
 *              arc readout, the band and the skill rings ready their glyphs in every frame, under the start screen,
 *              in the arrival and while they show, from the frame's one budget and before the inventory's holders
 *              take what they left; each builds only while its data differ from what it last built whole
 *              (hud_build_open, godot_hud_build_pure.hpp), so the frame a part first shows finds its glyphs rastered.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067, DSGN_080
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-11-10
 * @modified    2026-12-28
 * @version     00.00.27.00035 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_compose.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_vivarium_watch.hpp>
#include <ase/adp/godot/hud/drag/types.hpp>
#include <ase/adp/godot/hud/hand/types.hpp>
#include <ase/adp/godot/rsm/types.hpp>

namespace ase::adp::godot {

bool VivariumHud::draw(UiPen& canvas, const ::godot::Transform2D& frame, VivariumHudFrame& now,
                       std::string& failed) {
    // THE SHARES OF THE DRAWING (P0692): the view's hud_draw_split line named this call as one number, about 28 ms
    // of the main thread's CPU per frame (mean 28470 us, max 97116 us in goal-3's run of 2026-11-13). Each step below
    // writes its CPU time into shares_, so the line names the step that carries the cost.
    shares_.clear();
    drawn_.clear();
    uint64_t cpu_step = thread_cpu_usec();
    const auto share = [this, &cpu_step](const std::string& step) { share_step(step.c_str(), cpu_step); };
    // The mockup's order: the things in the world, the weather over them, the shade over the scene, the layers; the
    // toast is part of the inventory layer (draw_inventory). The container records are taken first and in every mode: the inventory layer may stand hidden,
    // the pack and the pouch still hold this frame's record (BagWindow::take).
    window_.take(now.window);
    // drawTree lays the shade under the birch, or the seed mound, before drawWorld and outside its brightness
    // (m.html 488 to 490).
    shade_tree_.draw(canvas, frame, now.shade);
    share(HudDrawStep::TREE_SHADE);
    // drawScene calls drawWorld in every mode (m.html 507): the world group stands in the picture whatever the mode
    // lets the finger reach, and only the hit side (VivariumHud::hit) asks for HITS_WORLD.
    if (!world_.draw(canvas, frame, now.world, failed)) {
        return false;
    }
    share(HudDrawStep::WORLD);
    if (!rack_.draw_world(canvas, frame, now.rack_world, failed)) {
        return false;
    }
    share(HudDrawStep::RACK_WORLD);
    // drawWorld closes with the tap hole and the sow hole (m.html 472 to 477), under the same brightness.
    tap_.draw(canvas, frame, now.tap);
    sow_.draw(canvas, frame, now.sow);
    share(HudDrawStep::HOLES);
    // The world group ends here, and with it its brightness: the weather, the shade and the layers draw as given.
    canvas.set_tint(::godot::Color(1.0f, 1.0f, 1.0f, 1.0f));
    if (!veil_.draw(canvas, frame, now.veil, failed)) {
        return false;
    }
    share(HudDrawStep::VEIL);
    if (!shade_.draw(canvas, frame, now.cover, failed)) {
        return false;
    }
    share(HudDrawStep::SHADE);
    for (const std::string& layer : shown_.layers) {
        // While debug is on the pen tallies what each layer draws (EXT_2 U.0): the overlap verdict of T02 judges the
        // drawn rectangles, never the touch targets (godot_vivarium_hud_place.cpp writes them as `debug drawn`).
        if (debug_on_) {
            canvas.tally_open();
        }
        // The body layer closes the tally of CORPO itself (draw_layer) and leaves the tally of its context parts open.
        HudDrawnLayer drawn{
            layer == LAYER_BODY ? HudDrawnPart::BODY_CONTEXT : layer, ::godot::Rect2(), {}, {}, {}, {}, {}};
        if (!draw_layer(canvas, frame, layer, now, failed)) {
            // a failed layer leaves no tally open on the pen
            canvas.tally_close(drawn.whole, drawn.marks, drawn.frames, drawn.sizes, drawn.numerals, drawn.outlines);
            return false;
        }
        if (debug_on_ &&
            canvas.tally_close(drawn.whole, drawn.marks, drawn.frames, drawn.sizes, drawn.numerals, drawn.outlines)) {
            drawn_.push_back(std::move(drawn));
        }
        share(layer);
    }
    // THE HAND READIES BEFORE IT SHOWS (P0777): in a frame without the inventory layer, under the start screen and in
    // the arrival, the hand readies its lines a budget of glyphs a frame (HandSlot::ready), so the first frame of a
    // mode that draws it finds them rastered; its share is the hand's warm step, as when the layer draws it.
    // ONE BUDGET A FRAME: while the arrival draws, the trail readies its lines first and the hand takes what it left
    // (TrailView::spare), so the two never ready more than one budget in one frame.
    // THE REST OF THE LAYER READIES BEHIND THE HAND (P0777): the bag icon, the bars, the toast and the windows take
    // what the hand left of the same budget, in the order the layer shows them; the bag icon, the bars and the toast
    // on the bottom band's frame as draw_inventory draws them, the windows on the middle band's. The step's share is
    // the readying of the whole layer.
    // THE TOP BAND READIES FIRST, IN EVERY FRAME (PLAN_ASE_TICK T.7 point 5): the window run 1130ze built the arc in
    // 186.3 ms, the band in 67.2 ms and the skill rings in 35.8 ms in the frame each first showed, and the window
    // run of 2026-12-05 carried 239.6 ms of HUD in the second of fps=45, all of it in these three. Each part readies
    // its glyphs on the top band's frame, where its layer draws it, a slice of the frame's one budget, and only while
    // its data differ from what it last readied whole (hud_build_open); the inventory's holders take what the three
    // left. While the inventory layer draws, the hand readies inside its own draw (HandSlot::draw) and the three take
    // the frame's budget alone. Each readying writes its own share.
    int64_t budget = shows(LAYER_ARRIVE) ? trail_.spare() : hand_.warm_glyphs();
    const ::godot::Transform2D head = head_frame(frame);
    arc_.ready(canvas, head, budget);
    share(HudDrawStep::ARC_WARM);
    band_.ready(canvas, head, budget);
    share(HudDrawStep::BAND_WARM);
    rings_.ready(canvas, head, budget);
    share(HudDrawStep::SKILL_WARM);
    if (!shows(LAYER_INVENTORY)) {
        hand_.ready(canvas, frame, budget);
        bag_icon_.ready(canvas, frame, budget);
        bars_.ready(canvas, frame, budget);
        toast_.ready(canvas, frame, budget);
        window_.ready(canvas, frame, budget);
        if (shows(LAYER_ARRIVE)) {
            trail_.ready_cases(canvas, frame, budget);  // the case lines the trail hides take what the layer left
        }
        share(HudDrawStep::INV_HAND_WARM);
    }
    return true;
}

::godot::Transform2D VivariumHud::head_frame(const ::godot::Transform2D& frame) const {
    return frame.translated_local(::godot::Vector2(0.0f, static_cast<float>(cover_.head)));
}

SurvivalViewFrame VivariumHud::survival(const VivariumHudFrame& now) const {
    // The records the bridges wrote; the marks fade in on the wall clock since the view appeared, as the rail does.
    SurvivalViewFrame view;
    view.body = &now.body;
    view.fire = &now.fire;
    view.rest = &now.rest;
    view.air = &now.air;
    view.food = &now.food;
    view.water = &now.water;
    view.elapsed = wall_ - replay_.since();
    view.still = now.still;
    view.all = mode_ == MODE_ALL;
    view.bag_open = window_.pack_open();
    view.level = shown_.level;  // PLAN_ASE_VIVARIUM_RSM_HUD_EXT Z8: the stage of flora.skill.v1, the water marks' fill
    view.thumbs = hand_.thumbs();  // the ring's word yields to a resting thumb (hand_lane_clear)
    return view;
}

bool VivariumHud::draw_layer(UiPen& canvas, const ::godot::Transform2D& frame, const std::string& layer,
                             VivariumHudFrame& now, std::string& failed) {
    if (layer == LAYER_TAP_PULSE) {
        // render lays the pulse at the hole first in sap and plug (m.html 909), over the world's brightness.
        tap_.draw_pulse(canvas, frame, now.tap, wall_ - replay_.since(), now.still);
        return true;
    }
    if (layer == LAYER_ARC) {
        // Layer 3a: the sky arc stands on the top band like the band and in front of it (EXT.6). The finger is
        // handed over in the units of the head frame, so the readout tests it against the date where it is drawn.
        // A press released before this frame still reaches the arc once, at the point it came down (arc_unseen, T06).
        const ::godot::Vector2 finger = press_.down ? press_.finger : press_.arc_at;
        now.arc.finger_down = press_.down || press_.arc_unseen;
        now.arc.finger_x = finger.x;
        now.arc.finger_y = finger.y - cover_.head;
        press_.arc_unseen = false;
        // THE FADES OF THE ARC COUNT REAL SECONDS (T06): the fan's hold and fade and the rings' end fades run on the
        // wall clock, as the skill rings do; the HUD's clock grows at most hud_frame_dt_max a frame and at a frame a
        // second stretched every hold twentyfold (run 20261202-082552)
        now.arc.elapsed = wall_;
        if (!arc_.draw(canvas, head_frame(frame), now.arc, failed)) {
            return false;
        }
        // THE PARTS OF THE LAYER (P0788): the arc cost 1943 usec on average in each long frame on VM100 (run
        // avt_window_walk_20261204-014143) with no part named; each part stands before the layer's own share.
        const SkyArcCost& arc_cost = arc_.cost();
        for (const std::pair<const char*, uint64_t>& part : std::initializer_list<std::pair<const char*, uint64_t>>{
                 {HudDrawStep::ARC_LAY, arc_cost.lay_usec},
                 {HudDrawStep::ARC_STROKES, arc_cost.strokes_usec},
                 {HudDrawStep::ARC_SIGNS, arc_cost.signs_usec},
                 {HudDrawStep::ARC_NEEDLE, arc_cost.needle_usec},
                 {HudDrawStep::ARC_READOUT, arc_cost.readout_usec}}) {
            shares_.push_back(HudDrawShare{part.first, part.second});
        }
        return true;
    }
    if (layer == LAYER_BAND) {
        // THE WEATHER GROUP FADES IN REAL SECONDS (T07): rise, hold and fade run on the wall clock; on the HUD's clock,
        // at most hud_frame_dt_max a frame, the group of run 20261202-082552 stood lit 13.2 s after a fade of 5.2 s
        now.band.elapsed = wall_;
        return band_.draw(canvas, head_frame(frame), now.band, failed);
    }
    if (layer == LAYER_SKILL) {
        // The two wheels of the prototype (PercentageWheel DCD above, ACD below) stand on the top band in the corner
        // the theme measured free right of the arc, on the wall clock of the fades (usecase:101305, B5).
        return rings_.draw(canvas, head_frame(frame), now.skill, wall_ - replay_.since(), now.still, failed);
    }
    if (layer == LAYER_RAIL) {
        // THE MARK STANDS ON THE WALL CLOCK (replay, godot_hud_compose.cpp): the elapsed time of a fade is taken on
        // that same clock. On the capped HUD clock it ran negative, the rail's line drew a share of 0 and stood
        // nowhere while its dots and its word showed (run 20261113-230745 debug_stage_3.png)
        // THE LINE IS A PEARL CHAIN (EXT_2 row 10): the signs and the states of the body under them are laid first,
        // in every frame, so the line keeps clear of each point wherever it came, went or shifted to
        const SurvivalViewFrame body = survival(now);
        std::vector<UiEdgeRailPearl> pearls;
        rail_.pearls(pearls);
        if (!survival_.place_states(body, rail_, pearls, failed)) {
            return false;
        }
        rail_.draw(canvas, frame, wall_ - replay_.since(), now.still, pearls);
        return survival_.draw_states(canvas, frame, body, failed);
    }
    if (layer == LAYER_BODY) {
        const SurvivalViewFrame body = survival(now);
        // CORPO's bounds stand on the left rail's first pearl and system glyph, its rows evenly between (Jan 16:55)
        if (!survival_.align_body(body, rail_, failed) || !survival_.draw_body(canvas, frame, body, failed)) {
            return false;
        }
        // THE TALLY OF CORPO IS CORPO (EXT_2 T02): R6 judges the rail CORPO by its own drawn rectangle. The water
        // marks stand at the brook's projected places across and beyond the screen (run 20261130-054849: x -858 to
        // 1577), so one tally of the whole layer would make CORPO span the screen.
        if (debug_on_) {
            HudDrawnLayer rail{LAYER_BODY, ::godot::Rect2(), {}, {}, {}, {}, {}};
            if (canvas.tally_close(rail.whole, rail.marks, rail.frames, rail.sizes, rail.numerals, rail.outlines)) {
                drawn_.push_back(std::move(rail));
            }
            canvas.tally_open();
        }
        survival_.draw_context(canvas, frame, body);
        return true;
    }
    if (layer == LAYER_MARKERS) {
        return signs_.draw(canvas, frame, now.signs, failed);
    }
    if (layer == LAYER_SIGN_OPEN) {
        // SignMarker draws the open reading together with the markers; without them it draws it here.
        return shows(LAYER_MARKERS) || signs_.draw(canvas, frame, now.signs, failed);
    }
    if (layer == LAYER_FOCUS) {
        // B0937: the body rail draws before the card in the same view, so the card's rows yield its content.
        now.focus.rail = shows(LAYER_BODY);
        if (!focus_.draw(canvas, frame, now.focus, failed)) {
            return false;
        }
        now.fan.centre = focus_.ring().centre();
        return fan_.draw(canvas, frame, now.fan, failed);
    }
    if (layer == LAYER_PRUNE) {
        return prune_.draw(canvas, frame, now.prune, failed);
    }
    if (layer == LAYER_ROOT_CUT) {
        return root_cut_.draw(canvas, frame, now.root_cut, failed);
    }
    if (layer == LAYER_RETICLE) {
        return terrain_.draw(canvas, frame, now.terrain, failed);
    }
    if (layer == TerrainKit::LAYER_GROUND) {
        return terrain_.draw_rows(canvas, frame, now.terrain, failed);
    }
    if (layer == TerrainKit::LAYER_GROUND_TERRAIN) {
        return terrain_.draw_mesh(canvas, frame, now.terrain, failed);
    }
    if (layer == LAYER_ARRIVE) {
        return trail_.draw(canvas, frame, now.trail, failed);
    }
    if (layer == LAYER_SKY) {
        return sheet_.draw(canvas, frame, now.sheet, failed);
    }
    if (layer == LAYER_SYSTEM) {
        SystemRingFrame ring;
        ring.held = press_.system_held;  // the seconds tick measures ASK_RESET on: the arc closes as it fires
        ring.elapsed = wall_ - replay_.since();
        ring.still = now.still;
        ring.cover = now.cover;
        return system_.draw(canvas, frame, ring, failed);
    }
    if (layer == LAYER_RACK) {
        return rack_.draw_list(canvas, frame, now.rack, failed);
    }
    if (layer == LAYER_INVENTORY) {
        return draw_inventory(canvas, frame, now, failed);
    }
    if (layer == LAYER_DEBUG) {
        if (now.debug_data == nullptr) {
            failed = "VivariumHudFrame.debug_data";
            return false;
        }
        return debug_.draw(canvas, frame, *now.debug_data, now.debug, failed);
    }
    if (layer == LAYER_DRAG) {
        return drag_.draw(canvas, frame, failed);
    }
    failed = "hud.modes: the layer " + layer + " names no block";
    return false;
}

bool VivariumHud::draw_inventory(UiPen& canvas, const ::godot::Transform2D& frame,
                                 VivariumHudFrame& now, std::string& failed) {
    // The hand, the belt and the bag icon stand on the bottom band; the windows open over the middle one. Their
    // tokens carry the band's place, so all draw on `frame` (anchor U of PLAN_ASE_VIVARIUM_LANDSCAPE).
    // The reading of a single tap stands over both windows (hand, bagWin, pouchWin, selLabel). hand() closes with
    // the toast (m.html 749), so it lies over the bag icon and under the windows.
    const ::godot::Transform2D& hand = frame;
    ToastFrame toast;
    toast.now = wall_;  // the toast's until is a performance.now() in the mockup (m.html 931): the wall clock
    toast.busy = mode_ == GODOT_HUD_MODE_TERRAIN || hand_thing(now) != nullptr;
    // THE PARTS OF THE LAYER (P0695): the layer cost 77.6 ms in the first frame after an act and about 5 ms in each
    // frame after it (run 20261113-p0692-split); each part writes its own share, the layer's share names their sum.
    uint64_t cpu_step = thread_cpu_usec();
    // THE BAND SHOWS THE SLOTS OR THE BARS (operator order 2026-11-25): while the bars hold the whole band, the hand,
    // the belt and the bag icon stand hidden; hit() and the places ask the same, so no hidden slot takes a tap.
    const bool slots = bars_.band() != GODOT_RSM_BAND_BARS;
    toast_.box(canvas, hand, toast, now.hand.toast);  // the toast's box first: a line the lane moves yields to it
    if (slots && !hand_.draw(canvas, hand, now.hand, failed)) {
        return false;
    }
    // The parts of the hand (P0692): the first frame after an act cost 68.9 ms in the hand alone while look() and
    // sprite() were already filled (run 20261113-p0695-dig); each part stands before the hand's own share.
    const HandSlotCost hand_cost = slots ? hand_.cost() : HandSlotCost{};  // a hidden hand cost nothing this frame
    for (const std::pair<const char*, uint64_t>& part : std::initializer_list<std::pair<const char*, uint64_t>>{
             {HudDrawStep::INV_HAND_LOOK, hand_cost.look_usec},
             {HudDrawStep::INV_HAND_ART, hand_cost.art_usec},
             {HudDrawStep::INV_HAND_STOW, hand_cost.stow_usec},
             {HudDrawStep::INV_HAND_MODE, hand_cost.mode_usec},
             {HudDrawStep::INV_HAND_TEXT, hand_cost.text_usec},
             {HudDrawStep::INV_HAND_TITLE, hand_cost.title_usec},
             {HudDrawStep::INV_HAND_HINT, hand_cost.hint_usec},
             {HudDrawStep::INV_HAND_CASE, hand_cost.case_usec},
             {HudDrawStep::INV_HAND_READING, hand_cost.reading_usec},
             {HudDrawStep::INV_HAND_VALUE, hand_cost.value_usec},
             {HudDrawStep::INV_HAND_SHAPE, hand_cost.shape_usec},
             {HudDrawStep::INV_HAND_WARM, hand_cost.warm_usec}}) {
        shares_.push_back(HudDrawShare{part.first, part.second});
    }
    share_step(HudDrawStep::INV_HAND, cpu_step);
    now.belt.thumbs = hand_.thumbs();  // a slot in a thumb's disc sinks clear of it (hand_lane_drop)
    if (slots && !belt_.draw(canvas, hand, now.belt, failed)) {
        return false;
    }
    share_step(HudDrawStep::INV_BELT, cpu_step);
    if (slots && !bag_icon_.draw(canvas, hand, now.bag_icon, failed)) {
        return false;
    }
    share_step(HudDrawStep::INV_BAG, cpu_step);
    // The activity bars after row 13 (usecase:101305, MIG_ASE_SKILL_RSM B5): lit by the bar a finger holds, else by
    // the tool in the hand, hidden or not; a thing lifted by a drag has left the hand. They draw the band switch too.
    now.bars.held = press_.down && same(press_.hit.act, GODOT_RSM_ACT_BARS) ? press_.hit.index : GODOT_RSM_ACTION_NONE;
    now.bars.hand = now.hand.thing != nullptr && !now.hand.dragged ? now.hand.thing->id : std::string();
    now.bars.now = wall_;  // the record line's gold of step 7 runs on the HUD's wall seconds
    // The verb chips the hand drew this frame (B1020): the band switch yields where one overlaps it, so the tap on
    // the top chip of the verb arc chooses the verb; a hidden hand drew no chip.
    now.bars.covers.clear();
    if (slots) {
        for (const std::pair<std::string, ::godot::Rect2>& chip : hand_.place().verbs) {
            now.bars.covers.push_back(ActivityRect{chip.second.position.x, chip.second.position.y, chip.second.size.x,
                                                   chip.second.size.y});
        }
    }
    now.bars.thumbs = hand_.thumbs();  // the row moves clear of a resting thumb or hides (hand_lane_x)
    if (!bars_.draw(canvas, hand, now.bars, failed)) {
        return false;
    }
    share_step(HudDrawStep::INV_BARS, cpu_step);
    if (!toast_.draw(canvas, hand, toast, failed)) {
        return false;
    }
    share_step(HudDrawStep::INV_TOAST, cpu_step);
    if (!window_.draw(canvas, frame, now.window, failed)) {
        return false;
    }
    share_step(HudDrawStep::INV_WINDOW, cpu_step);
    if (!draw_select(canvas, frame, now, failed)) {
        return false;
    }
    share_step(HudDrawStep::INV_SELECT, cpu_step);
    return true;
}

void VivariumHud::share_step(const char* step, uint64_t& cpu_step) {
    const uint64_t cpu_now = thread_cpu_usec();
    shares_.push_back(HudDrawShare{step, cpu_now - cpu_step});
    cpu_step = cpu_now;
}

bool VivariumHud::draw_select(UiPen& canvas, const ::godot::Transform2D& frame, const VivariumHudFrame& now,
                              std::string& failed) {
    // selLabel: nothing while no thing is chosen or the chosen one was drawn nowhere this frame (POS[o.key]).
    select_.forget();
    if (selected_.empty()) {
        return true;
    }
    const VivariumHudThing* chosen = thing(selected_, now);
    ::godot::Rect2 box;
    double k = 0.0;
    if (chosen == nullptr || !box_of(selected_, box, k)) {
        return true;
    }
    SelectLabelFrame label;
    label.id = chosen->id;
    label.length_cm = chosen->length_cm;
    label.kg = chosen->kg;
    label.weight_kg = chosen->weight_kg;
    label.litres = chosen->litres;
    label.count = chosen->count;
    label.stack = chosen->stack;
    label.opens = chosen->id == pouch_.item().id();
    label.held = same(chosen->from, GODOT_HUD_PLACE_HAND);
    label.box = box;
    label.level = shown_.level;
    label.debug_on = debug_on_;
    label.elapsed = wall_ - replay_.since();  // S.sel is no part of lastKey: the leader plays with the frame
    label.still = now.still;
    return select_.draw(canvas, frame, label, failed);
}

const VivariumHudThing* VivariumHud::thing(const std::string& key, const VivariumHudFrame& now) const {
    for (const VivariumHudThing& candidate : now.things) {
        if (candidate.key == key) {
            return &candidate;
        }
    }
    return nullptr;
}

const VivariumHudThing* VivariumHud::hand_thing(const VivariumHudFrame& now) const {
    for (const VivariumHudThing& candidate : now.things) {
        if (same(candidate.from, GODOT_HUD_PLACE_HAND)) {
            return &candidate;
        }
    }
    return nullptr;
}

bool VivariumHud::box_of(const std::string& key, ::godot::Rect2& box, double& k) const {
    for (const std::vector<BagThingPlace>* list : {&window_.pouch_places(), &window_.pack_places()}) {
        for (const BagThingPlace& place : *list) {
            if (place.key == key) {
                box = place.box;
                k = place.k;
                return true;
            }
        }
    }
    for (const BagThingPlace& place : belt_.places()) {
        if (place.key == key) {
            box = place.box;  // the belt's tokens carry the bottom band's place (anchor U)
            k = place.k;
            return true;
        }
    }
    if (hand_.place().key == key) {
        box = hand_.place().box;  // the hand's tokens carry the bottom band's place (anchor U)
        k = hand_.place().k;
        return true;
    }
    for (const GroundThingPlace& place : world_.places()) {
        if (place.key == key) {
            box = place.box;
            k = place.k;
            return true;
        }
    }
    for (const RackToolPlace& place : rack_.places()) {
        if (place.key == key) {
            box = place.box;
            k = place.k;
            return true;
        }
    }
    return false;
}

}  // namespace ase::adp::godot
