/**
 * ASE GODOT ADAPTER - HUD COMPOSE GESTURE
 *
 * @file        godot_hud_compose_gesture.cpp
 * @brief       VivariumHud: the gestures of the hand, from the press to the release, and the timers between them
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.5, see godot_hud_compose.hpp. press, move, release and
 *              tick are the mockup's pointerdown, pointermove, pointerup and its timers: a press on a thing takes it
 *              up for a drag, on a window's grip moves the window, on the can pours while held, on the system ring
 *              counts toward the reset, on the system glyph and on the ground below the tree's foot arms a long
 *              press; a release drops the drag or taps the thing, ends the pour, swipes the tool away, lays the
 *              terrain verb under the brush or hands the act it came down on to godot_hud_compose_act.cpp (the
 *              mockup's doAct, tapItem, useTool). The view's own state changes here; every act on the world leaves as
 *              a VivariumHudRequest.
 *
 *              THE EMPTY CAN. A press on the can while the held thing holds no water takes nothing up: the toast
 *              texts.hud.toast.pot_empty in COLOUR_WATER, as the mockup's toast('REGADOR VAZIO · ENCHA NO RIACHO',
 *              'water'); press returns false only when that toast could not be posted (`failed`).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067, DSGN_080
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-11-10
 * @modified    2026-12-02
 * @version     00.00.23.00025 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_compose.hpp>
#include <ase/adp/godot/hud/drag/types.hpp>
#include <ase/adp/godot/hud/hand/types.hpp>
#include <ase/adp/godot/hud/touch/types.hpp>
#include <ase/adp/godot/rsm/types.hpp>

#include <ase/math/math.hpp>

namespace ase::adp::godot {

bool VivariumHud::press(const ::godot::Vector2& point, const VivariumHudFrame& now, double clock, double since,
                        std::string& failed) {
    clock_ = clock;
    press_ = HudPress{};
    press_.down = true;
    press_.at = point;
    press_.finger = point;
    // THE ARC SEES EVERY PRESS (T06): at a frame a second the release can come in the same frame as the press, and
    // the press would end before the arc drew it; the arc takes this point at its next draw whether the finger is up
    press_.arc_unseen = true;
    press_.arc_at = point;
    press_.wall = wall_;
    press_.since = ase::math::max(since, 0.0);
    press_.hit = hit(point, now);
    const char* act = press_.hit.act;

    if (same(act, GODOT_HUD_ACT_ITEM)) {
        // item:<key>: the thing is taken up; it turns into a drag once it moves past the drag slop.
        const VivariumHudThing* found = thing(press_.hit.key, now);
        ::godot::Rect2 box;
        double k = 0.0;
        if (found != nullptr && box_of(found->key, box, k)) {
            DragThing taken;
            taken.key = found->key;
            taken.id = found->id;
            taken.art = found->art;
            taken.from = found->from;
            taken.length_cm = found->length_cm;
            taken.level = found->level;
            drag_.take(taken, point, box, k);
            press_.thing = true;
        }
        return true;
    }
    if (same(act, GODOT_HUD_ACT_PACK_GRIP) || same(act, GODOT_HUD_ACT_POUCH_GRIP)) {
        window_.grab(act, point);
        press_.window = true;
        return true;
    }
    if (same(act, GODOT_HUD_ACT_POUR)) {
        // An empty can holds nothing to pour (m.html 1001): REGADOR VAZIO · ENCHA NO RIACHO, and the press holds
        // no can, so neither a measure nor a release follows.
        if (now.hand.thing == nullptr || !(now.hand.thing->fill_l > 0.0)) {
            return toast_.post(TOAST_POT_EMPTY, {}, COLOUR_WATER, wall_, failed);
        }
        press_.pouring = true;
        return true;
    }
    if (same(act, ACT_SYSTEM_HOLD)) {
        press_.system = true;
        return true;
    }
    if (same(act, ACT_SYSTEM_PRESS)) {
        press_.long_after = rail_press_s_;
        return true;
    }
    const bool calm = mode_ == GODOT_HUD_MODE_REST || mode_ == MODE_FOCUS || mode_ == MODE_SIGN;
    if ((same(act, ACT_GROUND) || same(act, ACT_TREE)) && calm && now.tree_placed &&
        point.y > now.trunk.y - ground_press_rise_) {
        press_.long_after = ground_press_s_;
    }
    return true;
}

bool VivariumHud::move(const ::godot::Vector2& point, VivariumHudFrame& now, std::string& failed) {
    press_.finger = point;
    if (press_.down && press_.long_after > 0.0 && point.distance_to(press_.at) > press_slop_) {
        press_.long_after = 0.0;
    }
    if (drag_.holding()) {
        if (drag_.move(point)) {
            selected_.clear();
        }
        if (drag_.moved()) {
            fill(now);
            return drag_.aim(now.drag, failed);
        }
        return true;
    }
    if (press_.window) {
        window_.move(point);
        return true;
    }
    if (press_.down && mode_ == GODOT_HUD_MODE_TERRAIN && point.y < brush_max_y_) {
        brushing_ = true;
        brush_ = point;
    }
    return true;
}

bool VivariumHud::release(const ::godot::Vector2& point, VivariumHudFrame& now, double clock,
                          std::vector<VivariumHudRequest>& out, std::string& failed) {
    clock_ = clock;
    const HudPress was = press_;
    press_ = HudPress{};
    // the press the arc has not drawn yet outlives its release until the arc's next draw (T06)
    press_.arc_unseen = was.arc_unseen;
    press_.arc_at = was.arc_at;

    if (drag_.holding()) {
        const bool moved = drag_.moved();
        fill(now);
        DragRelease let_go;
        // THE TOAST OF A DROP STANDS ON wall_ (B1441): the composer covers the shaded bars and rings while
        // toast_.standing(wall_), and every other toast is posted on wall_. clock is the capped HUD clock, behind
        // wall_ after any stalled frame, so a drop toast posted on it stood shorter than hud_toast_ms.
        if (!drag_.release(now.drag, toast_, wall_, let_go, failed)) {
            return false;
        }
        if (!moved) {
            return tap_item(was.hit, clock, now, out, failed);
        }
        if (same(let_go.kind, GODOT_HUD_DRAG_SEND)) {
            VivariumHudRequest send;
            send.kind = VivariumHudRequest::ASK_SEND;
            send.key = let_go.key;
            send.point = point;
            send.target = let_go.target;
            out.push_back(send);
            // dropItem: a thing let go over the hand is equipped (equip(o.key)): its first verb and the mode of its
            // act (setMode(D.act)). A thing that left the hand for another place drops the mode back to the tool
            // place or to focus (if(wasHand)setMode(S.mode==='rack'?'rack':'focus')).
            const VivariumHudThing* sent = thing(let_go.key, now);
            if (sent == nullptr) {
                failed = "hud.drag.sent." + let_go.key;
                return false;
            }
            if (same(let_go.target.place, GODOT_HUD_PLACE_HAND)) {
                std::string item_mode;
                if (!theme_.item_mode(sent->id, item_mode)) {
                    failed = "hud.items." + sent->id + ".mode";
                    return false;
                }
                if (!equip_verb(sent->id, failed)) {
                    return false;
                }
                set_mode(item_mode);
            } else if (same(sent->from, GODOT_HUD_PLACE_HAND)) {
                set_mode(mode_ == MODE_RACK ? MODE_RACK : MODE_FOCUS);
            }
        }
        return true;  // GODOT_HUD_DRAG_REFUSED posted its toast through DragLayer
    }
    if (was.window) {
        window_.release();
        return true;
    }
    if (!was.down) {
        return true;
    }
    if (was.pouring) {
        VivariumHudRequest end;
        end.kind = VivariumHudRequest::ASK_POUR_END;
        end.point = point;
        out.push_back(end);
        return true;
    }
    if (was.system || was.long_fired) {
        return true;  // the ring let go before it filled, or the long press already opened its mode
    }
    if (same(was.hit.act, GODOT_RSM_ACT_BARS)) {
        return true;  // the finger left the activity bars: their action is no longer lit, no swipe and no act follows (B5)
    }
    const bool tool_mode = mode_ == GODOT_HUD_MODE_WATER || mode_ == GODOT_HUD_MODE_PRUNE ||
                           mode_ == GODOT_HUD_MODE_SOW || mode_ == GODOT_HUD_MODE_TERRAIN ||
                           mode_ == GODOT_HUD_MODE_SAP || mode_ == GODOT_HUD_MODE_PLUG || mode_ == MODE_HOLD;
    // The put-away zone is the foot over the hand band: it moves down with the bottom band (cover_.hand).
    if (tool_mode && point.y - was.at.y > put_away_swipe_ && was.at.y - cover_.hand > put_away_zone_) {
        VivariumHudRequest stow;
        stow.kind = VivariumHudRequest::ASK_STOW;
        out.push_back(stow);
        set_mode(MODE_FOCUS);
        return true;
    }
    if (mode_ == GODOT_HUD_MODE_TERRAIN && (was.hit.act == nullptr || same(was.hit.act, ACT_GROUND)) &&
        point.y < brush_max_y_) {
        brushing_ = true;
        brush_ = point;
        VivariumHudRequest verb;
        verb.kind = VivariumHudRequest::ASK_VERB;
        verb.key = verb_;
        verb.point = point;
        out.push_back(verb);
        return true;
    }
    if (was.hit.act == nullptr) {
        return true;
    }
    if (same(was.hit.act, GODOT_HUD_ACT_ITEM)) {
        return tap_item(was.hit, clock, now, out, failed);
    }
    return act(was.hit, point, now, out, failed);
}

bool VivariumHud::tick(double clock, double real, VivariumHudFrame& now, std::vector<VivariumHudRequest>& out,
                       std::string& failed) {
    (void)failed;
    clock_ = clock;
    // A PRESS WHOSE RELEASE ANOTHER OWNER TOOK ENDS WITHOUT AN ACT: the view marks it on the frame when figure_input
    // keeps the release of a press the HUD saw (VivariumView::unhandled_input); the press never stays down, so its long
    // press never opens the tool place on a finger that is gone (run 20261129-205415-hudrest, hud mode=rack 440 ms
    // after a tap on the fire in the player camera)
    if (now.press_taken) {
        press_ = HudPress{};
        now.press_taken = false;
    }
    // THE LONG PRESS COUNTS WALL SECONDS (m.html 1003, 1004: setTimeout 450 and 480): the HUD's clock grows at most
    // hud_frame_dt_max a frame, and at 11 frames a second a hold of 0.75 s reached 0.41 s on it and never opened sys
    // (run 20261113-v19-ring1, V0052).
    wall_ += ase::math::max(real, 0.0);
    if (press_.down && press_.long_after > 0.0 && !press_.long_fired && wall_ - press_.wall >= press_.long_after) {
        const bool rail = same(press_.hit.act, ACT_SYSTEM_PRESS);
        set_mode(rail ? MODE_SYS : MODE_RACK);
        press_.long_fired = true;
    }
    // THE CAN AND THE RING COUNT REAL SECONDS TOO: the ring's sentence promises SEGURE 1,5 S and the can a measure each
    // 0.8 s (m.html 1035), and at two frames a second a hold of 9 s reached 0.9 s on the clock capped at
    // hud_frame_dt_max: the ring never reset (run 1124-ui-hud-n, 18 frames in the hold) and the can let 1 L go after
    // 1.6 s, too little for a seed (run camp_hud_1124xb). The first frame after the press began before it and counts
    // only its part after the press (press_.since), so a hold shorter than the token neither resets nor adds a measure,
    // and the arc grows from the first frame on as the mockup's S.sys+=dt does: at two frames a second the whole first
    // frame left the ring empty in the picture 0.75 s into the hold (run 20261125-133410, V19).
    if (press_.pouring || press_.system) {
        const double inside = press_.ticked ? ase::math::max(real, 0.0) : ase::math::max(real - press_.since, 0.0);
        press_.poured_held += press_.pouring ? inside : 0.0;
        press_.system_held += press_.system ? inside : 0.0;
        press_.ticked = true;
    }
    // AT MOST ONE MEASURE PER FRAME (register B0967, as the tick scheduler's tiers): a frame longer than a step
    // lets one measure go and drops the time beyond it, so a slow frame never sends a burst of pours
    // into the next tick; the remainder below one step counts for the next frame.
    if (press_.pouring && pour_step_s_ > 0.0 && press_.poured_held - press_.poured_at >= pour_step_s_) {
        press_.poured_at += pour_step_s_;
        if (press_.poured_held - press_.poured_at >= pour_step_s_) {
            press_.poured_at = press_.poured_held;
        }
        VivariumHudRequest pour;
        pour.kind = VivariumHudRequest::ASK_POUR;
        pour.point = press_.at;
        out.push_back(pour);
    }
    if (press_.system && system_.full(press_.system_held)) {
        press_ = HudPress{};
        VivariumHudRequest reset;
        reset.kind = VivariumHudRequest::ASK_RESET;
        out.push_back(reset);
        set_mode(resolver_.spec().start);
    }
    return true;
}

}  // namespace ase::adp::godot
