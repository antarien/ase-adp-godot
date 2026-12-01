/**
 * ASE GODOT ADAPTER - HUD COMPOSE ACT
 *
 * @file        godot_hud_compose_act.cpp
 * @brief       VivariumHud: the acts a tap carries out on the view and toward the module, the tools and the items
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.5, see godot_hud_compose.hpp. A release that came down on an
 *              act carries it out here (the mockup's doAct, tapItem, useTool); the gestures that lead to it, press,
 *              move, release and tick, stand in godot_hud_compose_gesture.cpp. The view's own state changes here;
 *              every act on the world leaves as a VivariumHudRequest.
 *
 *              A TOOL WHOSE ITEM IS NOT IN POSSESSION. useTool finds the item among the frame's things; where it
 *              is missing the toast texts.hud.missing names it (the item's word items.<id>.name) in
 *              GODOT_HUD_COLOUR_REFUSED, as the mockup's toast('FALTA ' + item, 'alert').
 *
 *              THE FIRST VERB COMES WITH THE TOOL. The mockup's equip() sets S.terr = D.verbs[0] whenever an item
 *              with ground verbs comes into the hand, so the terrain reticle always has a verb whose op it draws
 *              (hud_verb_<v>_op); equip_verb does the same on every path that equips, before the mode changes.
 *
 *              SHOW EVERYTHING (PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 U.0). The debug tab TUDO turns the mode
 *              MODE_ALL on and off and folds the drawer, so the open drawer hides nothing below it; resolve fills the
 *              state of that mode from the rules (context_every). Turning the debug view off leaves the mode too.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067, DSGN_080
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-28
 * @modified    2026-11-29
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_compose.hpp>
#include <ase/adp/godot/godot_hud_ui_word_fill.hpp>
#include <ase/adp/godot/hud/debug/types.hpp>
#include <ase/adp/godot/hud/drag/types.hpp>
#include <ase/adp/godot/hud/hand/types.hpp>
#include <ase/adp/godot/hud/touch/types.hpp>
#include <ase/adp/godot/rsm/types.hpp>

namespace ase::adp::godot {

bool VivariumHud::use_tool(uint32_t index, const ::godot::Vector2& point, const VivariumHudFrame& now,
                           std::vector<VivariumHudRequest>& out, std::string& failed) {
    const HudContextSpec& spec = resolver_.spec();
    if (index >= spec.tools.size()) {
        failed = "hud.tools: the tapped tool";
        return false;
    }
    const HudToolSpec& tool = spec.tools[index];
    if (tool.has.empty()) {
        // A tool without an item opens the mode of its name (sky), else the tool place (ground).
        bool is_mode = false;
        for (const HudModeSpec& mode : spec.modes) {
            is_mode = is_mode || mode.name == tool.name;
        }
        set_mode(is_mode ? tool.name : std::string(MODE_RACK));
        return true;
    }
    for (const VivariumHudThing& candidate : now.things) {
        if (candidate.id == tool.has) {
            VivariumHudRequest take;
            take.kind = VivariumHudRequest::ASK_TAKE;
            take.key = candidate.key;
            take.point = point;
            out.push_back(take);
            // The mockup's equip(): the item into the hand with its first verb and the mode of its act (ITEMS[id].act).
            std::string item_mode;
            if (!theme_.item_mode(tool.has, item_mode)) {
                failed = "hud.items." + tool.has + ".mode";
                return false;
            }
            if (!equip_verb(tool.has, failed)) {
                return false;
            }
            set_mode(item_mode);
            return true;
        }
    }
    std::string name;
    if (!word_line(theme_, std::string(GODOT_HUD_WORD_ITEM_HEAD) + tool.has + GODOT_HUD_WORD_ITEM_TAIL, name,
                   failed)) {
        return false;
    }
    return toast_.post("missing", {HudPortValue{"item", name}}, GODOT_HUD_COLOUR_REFUSED, wall_, failed);
}

bool VivariumHud::act(const VivariumHudHit& hit, const ::godot::Vector2& point, const VivariumHudFrame& now,
                      std::vector<VivariumHudRequest>& out, std::string& failed) {
    const char* a = hit.act;
    VivariumHudRequest ask;
    ask.point = point;
    ask.key = hit.key;
    ask.index = hit.index;

    if (same(a, GODOT_HUD_ACT_SKY)) {
        set_mode(mode_ == MODE_SKY ? std::string(GODOT_HUD_MODE_REST) : std::string(MODE_SKY));
    } else if (same(a, GODOT_RSM_ACT_BAND)) {
        bars_.toggle();  // the band switch: the next frame turns the bottom band to the other content and holds it
    } else if (same(a, GODOT_RSM_ACT_RING)) {
        // EXT.2: the touched ring's hint stands over the hand as a toast, what the grace or the fluctuation means
        return toast_.post(hit.index == GODOT_RSM_RING_DCD ? GODOT_RSM_RING_HINT_DCD : GODOT_RSM_RING_HINT_ACD, {},
                           GODOT_RSM_RING_HINT_COLOUR, wall_, failed);
    } else if (same(a, GODOT_HUD_ACT_DEBUG)) {
        debug_on_ = !debug_on_;
        drawer_open_ = true;
        if (!debug_on_ && mode_ == MODE_ALL) {
            set_mode(GODOT_HUD_MODE_REST);  // "show everything" belongs to the debug view and ends with it
        }
    } else if (same(a, ACT_DEBUG_PART)) {
        if (hit.debug.handle) {
            drawer_open_ = true;
        } else if (hit.debug.fold) {
            drawer_open_ = false;
        } else if (hit.debug.tab == GODOT_HUD_DEBUG_TAB_TUDO) {
            // EXT_2 U.0: the tab TUDO turns "show everything" on and off; the drawer folds, so it hides nothing below
            set_mode(mode_ == MODE_ALL ? std::string(GODOT_HUD_MODE_REST) : std::string(MODE_ALL));
            drawer_open_ = false;
            // F1313: "show everything" lays the terrain reticle, which draws the op of the verb in hand; with no tool
            // equipped verb_ stood empty and the frame failed on hud_verb__op. The tools of hud.tools (regador,
            // podao, plantador, trado, cavilha) name no verb, only the ground tools of hud.items do
            // (data/probes/hud_tools_verbs_probe.py: 0 of them bring one), so the hand takes, through the same
            // equip_verb as useTool, the first ground tool the figure carries (flora.carry.v1) or the tool place
            // holds (the rack), until one brings a verb.
            for (const VivariumHudThing& carried : now.things) {
                if (mode_ != MODE_ALL || !verb_.empty()) {
                    break;
                }
                if (!equip_verb(carried.id, failed)) {
                    return false;
                }
            }
            if (mode_ == MODE_ALL && verb_.empty() && now.rack.tools != nullptr) {
                for (const RackTool& racked : *now.rack.tools) {
                    if (!racked.verbs.empty()) {
                        verb_ = racked.verbs.front();
                        break;
                    }
                }
            }
            if (mode_ == MODE_ALL && verb_.empty()) {
                failed = "show everything: no carried or racked tool brings a ground verb for the reticle";
                return false;
            }
        } else if (hit.debug.tab != GODOT_HUD_DEBUG_NONE) {
            debug_tab_ = hit.debug.tab;
        } else if (hit.debug.view != GODOT_HUD_DEBUG_NONE) {
            debug_view_ = debug_view_choose(debug_view_, hit.debug.view);  // a view chip in the title row of the open debug drawer (usecase:101305)
        } else {
            ask.kind = VivariumHudRequest::ASK_DEBUG;
            ask.debug = hit.debug;
            out.push_back(ask);
        }
    } else if (same(a, ACT_SIGN)) {
        const HudContextSpec& spec = resolver_.spec();
        if (hit.index >= spec.signs.size()) {
            failed = "hud.signs: the tapped sign";
            return false;
        }
        set_mode(MODE_SIGN);
        open_sign_ = spec.signs[hit.index].name;
        // EXT_2 row 142, R1.2: the sign's reading is the one open flag; the pack closes, the pouch with it
        if (window_.pack_open()) {
            window_.toggle_pack();
        }
        window_.close_pouch();
    } else if (same(a, ACT_TREE)) {
        set_mode(MODE_FOCUS);
        // EXT_2 row 142, R1.2: the plant card is the one open flag; the pack closes, the pouch with it
        if (window_.pack_open()) {
            window_.toggle_pack();
        }
        window_.close_pouch();
    } else if (same(a, GODOT_HUD_ACT_REST) || same(a, ACT_FOCUS)) {
        set_mode(GODOT_HUD_MODE_REST);
    } else if (same(a, ACT_GROUND)) {
        if (!selected_.empty()) {
            selected_.clear();
        } else if (mode_ == GODOT_HUD_MODE_SOW) {
            ask.kind = VivariumHudRequest::ASK_SOW;
            out.push_back(ask);
        } else if (mode_ == GODOT_HUD_MODE_WATER) {
            ask.kind = VivariumHudRequest::ASK_BROOK;
            out.push_back(ask);
        } else if (mode_ != GODOT_HUD_MODE_PRUNE && mode_ != GODOT_HUD_MODE_TERRAIN && mode_ != GODOT_HUD_MODE_SAP &&
                   mode_ != GODOT_HUD_MODE_PLUG) {
            set_mode(GODOT_HUD_MODE_REST);
        }
    } else if (same(a, ACT_TAKE)) {
        return use_tool(hit.index, point, now, out, failed);
    } else if (same(a, ACT_RACK)) {
        set_mode(MODE_RACK);
    } else if (same(a, GODOT_HUD_ACT_VERB)) {
        verb_ = hit.key;
    } else if (same(a, GODOT_HUD_ACT_STOW)) {
        ask.kind = VivariumHudRequest::ASK_STOW;
        out.push_back(ask);
        set_mode(MODE_FOCUS);
    } else if (same(a, GODOT_HUD_ACT_PACK_CLOSE)) {
        // The mockup's case 'bag': the pack opens or closes, the pouch with it, and the choice is dropped (S.sel=null).
        pack_.tap(window_);
        selected_.clear();
        // EXT_2 row 142, R1.2 and R1.6: the opened window is the one open flag, a sign's open reading, the plant
        // card with its fan, the tool place's list, the calendar sheet and the system ring close with it
        if (window_.pack_open() && (mode_ == MODE_SIGN || mode_ == MODE_FOCUS || mode_ == MODE_RACK ||
                                    mode_ == MODE_SKY || mode_ == MODE_SYS)) {
            set_mode(GODOT_HUD_MODE_REST);
        }
    } else if (same(a, GODOT_HUD_ACT_POUCH_CLOSE)) {
        window_.close_pouch();
    } else if (same(a, ACT_TRUNK)) {
        if (mode_ == GODOT_HUD_MODE_SAP) {
            ask.kind = VivariumHudRequest::ASK_TRUNK;
            out.push_back(ask);
        } else if (mode_ == GODOT_HUD_MODE_PLUG) {
            ask.kind = VivariumHudRequest::ASK_PLUG;
            out.push_back(ask);
        } else {
            set_mode(MODE_FOCUS);
        }
    } else if (same(a, ACT_CUT)) {
        ask.kind = VivariumHudRequest::ASK_CUT;
        out.push_back(ask);
    } else if (same(a, ACT_SHEET)) {
        if (hit.sheet.rest) {
            set_mode(GODOT_HUD_MODE_REST);
        }
    }
    // GODOT_HUD_ACT_WINDOW_BODY, GODOT_HUD_ACT_NOOP, ACT_SYSTEM_PRESS and ACT_SYSTEM_HOLD as a tap take the touch.
    return true;
}

bool VivariumHud::tap_item(const VivariumHudHit& hit, double clock, const VivariumHudFrame& now,
                           std::vector<VivariumHudRequest>& out, std::string& failed) {
    const VivariumHudThing* found = thing(hit.key, now);
    if (found == nullptr) {
        return true;  // the thing left the possession between press and release (the mockup's !o)
    }
    const bool twice = tapped_ && last_tap_key_ == found->key && clock - last_tap_clock_ < double_tap_s_;
    tapped_ = true;
    last_tap_key_ = found->key;
    last_tap_clock_ = clock;

    VivariumHudRequest equip;
    equip.kind = VivariumHudRequest::ASK_EQUIP;
    equip.key = found->key;

    // The mode of the item's act: the mockup's equip() sets it whenever the thing comes into the hand.
    std::string item_mode;
    if (!theme_.item_mode(found->id, item_mode)) {
        failed = "hud.items." + found->id + ".mode";
        return false;
    }
    if (same(found->from, GODOT_HUD_PLACE_HAND)) {
        if (mode_ != item_mode) {
            set_mode(item_mode);
        } else {
            selected_ = selected_ == found->key ? std::string() : found->key;
        }
        return true;
    }
    if (mode_ == MODE_RACK || same(found->from, GODOT_HUD_CONTAINER_BELT_FIRST) ||
        same(found->from, GODOT_HUD_CONTAINER_BELT_SECOND)) {
        out.push_back(equip);
        if (!equip_verb(found->id, failed)) {
            return false;
        }
        set_mode(item_mode);
        return true;
    }
    if (same(found->from, GODOT_HUD_PLACE_GROUND) && found->rack) {
        set_mode(MODE_RACK);
        return true;
    }
    if (twice) {
        if (found->id == pouch_.item().id()) {
            pouch_.double_tap(window_);
            // EXT_2 row 142, R1.2 and R1.6: the opened pouch is the one open flag, as the pack is
            if (window_.pouch_open() && (mode_ == MODE_SIGN || mode_ == MODE_FOCUS || mode_ == MODE_RACK ||
                                         mode_ == MODE_SKY || mode_ == MODE_SYS)) {
                set_mode(GODOT_HUD_MODE_REST);
            }
        } else {
            out.push_back(equip);
            if (!equip_verb(found->id, failed)) {
                return false;
            }
            set_mode(item_mode);
        }
        selected_.clear();
        return true;
    }
    selected_ = selected_ == found->key ? std::string() : found->key;
    return true;
}

bool VivariumHud::equip_verb(const std::string& id, std::string& failed) {
    std::string tone;
    std::string asset;
    std::vector<std::string> verbs;
    double view_w = 0.0;
    double view_h = 0.0;
    if (!theme_.item_thing(id, tone, asset, verbs, view_w, view_h)) {
        failed = "hud.items." + id;
        return false;
    }
    // if(D.verbs)S.terr=D.verbs[0]: the reticle and the hand's verb chips draw from the first verb on.
    if (!verbs.empty()) {
        verb_ = verbs.front();
    }
    return true;
}

}  // namespace ase::adp::godot
