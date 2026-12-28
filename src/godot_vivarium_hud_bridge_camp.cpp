/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD CAMP BRIDGE
 *
 * @file        godot_vivarium_hud_bridge_camp.cpp
 * @brief       VivariumView - the camp fire, the air and the water marks the survival HUD draws at the places of the
 *              world they belong to
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD survival rows U04, U06, U08 and PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2
 *              package U.7 (rows 13f, 16, 16a, 133): the card FOGUEIRA, the air mark and the water marks draw from
 *              their frame and never ask whether a port delivered. What ties these three bridges together is the
 *              place: the card hangs on the projected fuel body of its fire cell, the air is the air at the seat's
 *              figure and the smoke of the fire at its cell, the water marks stand along the brooks. The body, the
 *              rest and the food of the seat's figure, which have no place of their own in the world, stay in
 *              godot_vivarium_hud_bridge_survival.cpp, together with the loading of every mockup value.
 *
 *              The readers take the owners' records: ingle.fire.v1 of ase-pl-ingle
 *              (GodotHostResourceManager::read_survival_fires), the bodies of ingle.body.v1 ase-physics holds
 *              (get_camp_bodies), survival.body.v1 and survival.smoke.v1 of ase-pl-survival and the stream port of
 *              the brooks (get_streams). Where a record or a key is missing, the bridge writes the value of the
 *              accepted mockup (hud_bridge_survival_* of SHA, loaded by load_hud_bridge_survival) and logs the gap
 *              once on its edge (open_gap) with the keys it waits for. Nothing of this stands in the picture.
 *
 *              BRIDGE GAPS (register carrier N0448): B0657 the fire cells of ingle.fire.v1. B0662 the smoke of the
 *              card: the owner's grade breath_state weighed against breath_normal (ATM_CONST_BREATHABILITY_NORMAL),
 *              both laid per record by IngleHostFireExptSystem of ase-pl-ingle; the gap opens only while a record
 *              misses one of them. E0257 ash and burn time of ingle.left.v1. N0532 the air at the seat's figure,
 *              breath in survival.body.v1. D2500 the soot of survival.smoke.v1. N0639 the grade of brook water.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0532, B0657, B0662, E0257, D2500, N0639, F1710, carrier N0448
 * @created     2026-11-28
 * @modified    2026-12-03
 * @version     00.00.21.00024 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_vivarium_hud_bridge_read.hpp>
#include <ase/adp/godot/godot_hud_debug_rsm.hpp>
#include <ase/adp/godot/godot_plant_brook.hpp>
#include <ase/adp/godot/godot_host_camp_view.hpp>  // VivariumCampBodyView, VivariumCampRefuelView: the camp bodies and keepers the HUD reads
#include <ase/adp/godot/godot_host_current_view.hpp>
#include <ase/adp/godot/godot_vivarium_hud_water_places_pure.hpp>
#include <ase/adp/godot/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/math/math.hpp>

#include <cmath>
#include <cstdint>
#include <vector>

namespace ase::adp::godot {

namespace {

/**
 * Whether the owner grades the air of `cell` worse than normal, into `toxic`; false while the record lacks one of
 * the two grades. Both are ase-atmosphere's: ATM_GAS_BTH_STATE and the grade it names normal air with
 * (ATM_CONST_BREATHABILITY_NORMAL), so the comparison takes no threshold of the adapter.
 */
bool graded_toxic(const VivariumSurvivalFireView& cell, bool& toxic) {
    if (std::isnan(cell.breath_state) || std::isnan(cell.breath_normal)) {
        return false;
    }
    toxic = cell.breath_state > cell.breath_normal;
    return true;
}

}  // namespace

void VivariumView::bridge_fire(SurvivalFireFrame& fire) {
    // THE EDGE OF THE BRIDGE FOR B0657: ingle.fire.v1 of ase-pl-ingle (IngleHostFireExptSystem, Production) lays one
    // record per fire cell of ase-fire, its object the entity of the HUB_FIRE_CELL row, its keys the marks FLAM, CHAR,
    // EMBR and ASH, the fuel left and laid, the heat, the fuel body and the air of ase-atmosphere with its grade
    // ATM_GAS_BTH_STATE (GodotHostResourceManager::read_survival_fires). The card shows the fire of the camp: the
    // cell that burns (a flame, a bed of charcoal or an ember, not yet ash) laid with the most fuel, and only while no
    // cell burns the cell laid with the most fuel, the log of the camp. A camp is kindled at one of its sticks
    // (FireHubActSyncSystem lays the spark on the one fuel body the keeper acts on), so the log with the most fuel is
    // a resting one while its neighbour flames, and a card that read it showed a camp unlit beside its own flame
    // (run camp_figure_1124t: FireCmbsSystem ignited 1 cell at 13:12:25 while the card stood on burning=0). Its
    // marks name the stage and its fuel the share LENHA. Without the port or a cell the card stands on the mockup's
    // camp fire (hud_bridge_survival_fire_*, load_hud_bridge_survival) and the gap stays logged, its line naming
    // every key of the record in the record's order.
    const char* act =
        "ingle.fire.v1(flame,charcoal,ember,ash,fuel,fuel_laid,heat,body,oxygen,toxicity,breath_state)";
    // A mark the record lacks is a mark not set.
    const auto mark = [](double value) { return !std::isnan(value) && value != 0.0; };
    const auto lit = [&mark](const VivariumSurvivalFireView& view) {
        return !mark(view.ash) && (mark(view.flame) || mark(view.charcoal) || mark(view.ember));
    };
    const VivariumSurvivalFireView* cell = nullptr;
    for (const VivariumSurvivalFireView& candidate : resources_.get_survival_fires()) {
        const bool first = cell == nullptr;
        const bool kindled_over_resting = !first && lit(candidate) && !lit(*cell);
        const bool heavier_alike = !first && lit(candidate) == lit(*cell) && candidate.fuel_laid > cell->fuel_laid;
        if (first || kindled_over_resting || heavier_alike) {
            cell = &candidate;
        }
    }
    if (cell == nullptr) {
        open_gap(SurvivalFireFrame::GAP_FIRE, act);
        fire = hud_state_.hud_bridge_fire_;
        return;
    }
    close_gap(SurvivalFireFrame::GAP_FIRE, act);
    // THE CARD HANGS ON THE FIRE IN THE WORLD (EXT_2 rows 16, 16a, Jan 27.11. 19:26): the cell burns the fuel body
    // HUB_FIRE_CELL_BODY, and ase-physics holds that body's place on ingle.body.v1 in the frame of its patch, the
    // place the scene draws the log at (follow_camp). Its place is projected in every frame through the HUD's
    // anchor, so the card moves with the fire when the fire is moved and with the camera; a body the port does not
    // carry, or one the camera does not see, leaves the card without a place and so without a card.
    fire.placed = false;
    // THE CARD OPENS ON A TAP ON THE FIRE (EXT_2 row 16): the view toggles it when the camera ray of a press meets
    // the camp's bodies or flames (camp_struck, VivariumView::hud_input); the frame only carries it to the card.
    fire.opened = hud_state_.hud_fire_open_;
    // AND WHILE THE SEAT'S FIGURE WORKS THE FIRE (EXT_2 row 16, "beim Ausfuehren einer Feuer-Fertigkeit"): ase-bdi
    // names a keeper on ingle.refuel.v1 while his action lays wood on a fuel body (IngleHostFuelExptSystem); the
    // seat's own figure among them opens the card for as long as the record stands, read again in every frame.
    // The tool for it on the hexagons has no request port at ase-pl-ingle yet (N0640).
    if (figure_state_.figure_controls_.led_known) {
        for (const VivariumCampRefuelView& refuel : resources_.get_camp_refuels()) {
            fire.opened = fire.opened || refuel.keeper == figure_state_.figure_controls_.led;
        }
        // AND WHILE THE SEAT'S FIGURE LEARNS A FIRE SKILL (PLAN_ASE_VIVARIUM_RSM_HUD_EXT Z8): ase-skill files every
        // learning entry with its phase on avatar.skill.v1, and ase-pl-avatar marks an entry of kindling or laying
        // wood with fire 1 on avatar.skill.prg.v1 (AvatarHostSklPrgExptSystem); the bridge holds no action code.
        for (const VivariumSkillView& skill : resources_.get_skills()) {
            fire.opened = fire.opened || (skill.bearer == static_cast<double>(figure_state_.figure_controls_.led) &&
                                          rsm_fire_learns(skill.fire, skill.phase));
        }
    }
    const uint32_t burnt = static_cast<uint32_t>(cell->body);
    for (const VivariumCampBodyView& body : resources_.get_camp_bodies()) {
        if (body.object_id != burnt) {
            continue;
        }
        const VivariumPatchView* bed = resources_.get_patch(body.patch);
        if (bed != nullptr) {
            const ::godot::Vector3 place(static_cast<float>(bed->x + body.x), static_cast<float>(bed->y + body.y),
                                         static_cast<float>(bed->z + body.z));
            fire.placed = hud_state_.hud_anchor_.place(place, fire.fire);
        }
        break;
    }
    // ase-fire keeps a cell in one stage at a time; the latest mark the cell carries names it.
    fire.shown = true;
    fire.stage = mark(cell->ash)        ? SurvivalFireFrame::STAGE_LAST
                 : mark(cell->ember)    ? SurvivalFireFrame::STAGE_EMBER
                 : mark(cell->charcoal) ? SurvivalFireFrame::STAGE_CHARCOAL
                 : mark(cell->flame)    ? SurvivalFireFrame::STAGE_FLAME
                                        : SurvivalFireFrame::STAGE_IGNITE;
    // THE FUEL OF THE CARD (N0536): the remaining fuel is state of the burning body, kept by ase-fire on its fire
    // cell (HUB_FIRE_CELL_FUEL and HUB_FIRE_CELL_FUEL_LAID, one row per fuel body, PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP
    // "Wärme am Ort des gelandeten Brennstoffs" point 1) and laid per cell on ingle.fire.v1. What the fire does to the
    // place is its heat, which ase-fire writes into the ase-gis raster cell by cell; the card reads the body, not a cell.
    const bool weighed = !std::isnan(cell->fuel) && !std::isnan(cell->fuel_laid) && cell->fuel_laid > 0.0;
    fire.fuel = weighed ? cell->fuel / cell->fuel_laid : 0.0;
    // WHAT THE FIRE LEAVES AND HOW LONG IT LASTS (E0257): ingle.left.v1 of ase-pl-ingle (IngleHostLeftExptSystem)
    // lays the kg of ash ase-fire files for the cell (HUB_ENT_ASH_REQ_ASH) and the seconds its fuel lasts at the burn
    // rate of this tick (HUB_FIRE_CELL_BURN_LEFT), joined onto the cell by GodotHostResourceManager::read_survival_left.
    // While the host offers the port, a missing ash_kg is a cell ase-fire has booked no ash for yet, and a missing
    // burn_left a cell that heats or is ash; without the port both stand on the mockup's fire and the gap stays logged.
    const char* left = "ingle.left.v1(ash_kg,burn_left)";
    if (resources_.survival_left_offered()) {
        close_gap(SurvivalFireFrame::GAP_LEFT, left);
        fire.ash_kg = std::isnan(cell->ash_kg) ? 0.0 : cell->ash_kg;
        fire.burning = !std::isnan(cell->burn_left);
        fire.burn_left = fire.burning ? cell->burn_left : 0.0;
    } else {
        open_gap(SurvivalFireFrame::GAP_LEFT, left);
        fire.ash_kg = hud_state_.hud_bridge_fire_.ash_kg;
        fire.burning = hud_state_.hud_bridge_fire_.burning;
        fire.burn_left = hud_state_.hud_bridge_fire_.burn_left;
    }
    // THE SMOKE OF THE CARD (B0662): the owner's grade breath_state over the grade it gives normal air; ase-atmosphere
    // grades the air in AtmoSimGasBthSystem and publishes ATM_GAS_BTH_STATE in AtmoHubBctSystem.
    // THE AIR STREAM: the oxygen of the air the fire draws, ATM_OXYGEN_FACTOR as ase-atmosphere publishes it and
    // IngleHostFireExptSystem lays it with each fire cell; the card fades its air stream with it. The plugin leaves
    // a key out while the owner has not published it, so the three share one gap. A record that lacks a key carries
    // no value for it: the mark stays undrawn (graded, aired) and the gap stays logged, never a stand-in of SHA in its
    // place (N0646).
    const char* graded = "ingle.fire.v1(breath_state,breath_normal,oxygen)";
    fire.aired = !std::isnan(cell->oxygen);
    fire.oxygen = fire.aired ? cell->oxygen : 0.0;
    bool toxic = false;
    fire.graded = graded_toxic(*cell, toxic);
    fire.toxic = fire.graded && toxic;
    if (!fire.graded || !fire.aired) {
        open_gap(SurvivalFireFrame::GAP_MARKS, graded);
        return;
    }
    close_gap(SurvivalFireFrame::GAP_MARKS, graded);
}

void VivariumView::bridge_air(SurvivalAirFrame& air) {
    // THE EDGE OF THE BRIDGE FOR N0532: the air the seat's figure breathes at its own place. ase-atmosphere grades the
    // air (ATM_GAS_BTH_STATE), GisLyrAtmoBthRstSystem of ase-gis lays it into the breathability layer GIS_CAT_ATMO_BTH
    // as its share of the way from normal air to no air, GisRstrEnrcSystem samples the cell under the figure as
    // GIS_LOCAL_BREATH, and survival.body.v1 lays it as breath (SurvivalHostBodyExptSystem,
    // GodotHostResourceManager::read_survival_bodies). The share is 0 at normal or better air, so the mark shows
    // poison exactly while the share stands above 0: the boundary is the writer's zero, never a threshold of the
    // adapter. Without the record of the seat's figure or its key (no breath raster in the figure's chunk) the mark
    // stands on the mockup's state poison (hud_bridge_survival_air_toxic, load_hud_bridge_survival) under its gap.
    const char* act = "survival.body.v1(breath from GIS_LOCAL_BREATH)";
    const VivariumSurvivalBodyView* seat = nullptr;
    if (figure_state_.figure_controls_.led_known) {
        for (const VivariumSurvivalBodyView& candidate : resources_.get_survival_bodies()) {
            if (candidate.object_id == figure_state_.figure_controls_.led) {
                seat = &candidate;
                break;
            }
        }
    }
    if (seat == nullptr || std::isnan(seat->breath)) {
        open_gap(SurvivalAirFrame::GAP_AIR, act);
        air = hud_state_.hud_bridge_air_;
    } else {
        close_gap(SurvivalAirFrame::GAP_AIR, act);
        air.toxic = seat->breath > 0.0;
    }
    // EXT_2 ANHANG A R1: the word AR TÓXICO stands only in the mark's flag, which a tap on its glyph opened; set after
    // the gap branch, which takes the whole mockup frame and would close the flag again
    air.opened = hud_state_.hud_air_open_;
    // THE EDGE OF THE BRIDGE FOR D2500: the soot in the air of the seat's own cell, the facet Rauch of
    // PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP. ase-fire lays the soot of every fire cell on the raster cell of its fuel
    // body (FireSmokCellCalcSystem), ase-gis sums it per cell under each figure as GIS_LOCAL_SOOT
    // (GisLyrNthrSmokCellSystem), survival.smoke.v1 lays it as soot (SurvivalHostSmokExptSystem,
    // GodotHostResourceManager::read_survival_smokes). The plume stands while the value stands above 0, the writer's
    // zero. Without the port, the record of the seat's figure or its key the frame carries 0 soot under its gap, so
    // the mark stays on the grade of the air alone; the mockup draws no soot of its own.
    const char* smoked = "survival.smoke.v1(soot from GIS_LOCAL_SOOT)";
    const VivariumSurvivalSmokeView* cell = nullptr;
    if (resources_.survival_smoke_offered() && figure_state_.figure_controls_.led_known) {
        for (const VivariumSurvivalSmokeView& candidate : resources_.get_survival_smokes()) {
            if (candidate.object_id == figure_state_.figure_controls_.led) {
                cell = &candidate;
                break;
            }
        }
    }
    // The smell rides on the same record (PER_SMELL_SMOKE, B3): beside the fire the figure stands in the next raster
    // cell, so its soot is 0 while its nose catches the smoke the wind carried (ARCH_ASE_ECO_GIS "Scent: Particles
    // the Wind Carries"). A record without the key leaves the smell at 0; the gap stays the soot's alone.
    air.smell = (cell == nullptr || std::isnan(cell->smell)) ? 0.0 : cell->smell;
    if (cell == nullptr || std::isnan(cell->soot)) {
        open_gap(SurvivalAirFrame::GAP_SOOT, smoked);
        air.soot = 0.0;
        return;
    }
    close_gap(SurvivalAirFrame::GAP_SOOT, smoked);
    air.soot = cell->soot;
}

void VivariumView::bridge_water(SurvivalWaterFrame& water) {
    // THE WATER MARKS STAND IN THE WORLD AT THE BROOK (EXT_2 rows 13f and 133, Jan 27.11. 19:11): never on a fixed
    // point of the screen, but along every brook the stream port carries with water, about every
    // hud_survival_water_spacing_m metres of its bed, spread evenly about the bed's middle so a short brook still
    // carries one at its middle. Each place is the water's face (depth_m over the ground under it), projected in
    // this frame through the HUD's anchor like the tree's shade; a place the camera does not see has no mark. The
    // marks name where a figure fills or draws water.
    // THE WATER AT THE MARK: what the water carries is filed per current cell, algae, rot and salt by ase-hydro and
    // the hue the eye sees of it by ase-signature (curr_hue_deg, CAUSA_ASE_SIGNATURE "The hue of water per cell"),
    // laid on water.quality.v1 and joined onto each cell by GodotHostResourceManager::read_currents. Every mark
    // takes the hue of the nearest current cell that answered one, nearest and never blended, the rule the brook's
    // own water draws by (hue_of_water, godot_plant_brook.cpp); a mark no cell answered for stands unhued.
    // THE GRADE OF THE WATER (N0639): whether that water is fit to drink follows from the effect of rot in drunk
    // water on the body, which ase-metabolism does not compute (CAUSA_ASE_SIGNATURE, same section), so the fill
    // after the figure's skill has no grade to show and the gap stays logged with the key it waits for.
    // THE SHARE THE FIGURE RECOGNIZES (EXT_2 13f, PLAN_ASE_VIVARIUM_RSM_HUD_EXT Z8): how much of the water the seat's
    // figure sees follows its skill and is never shown by itself. The mark takes it from the perception stage ase-skill
    // files on flora.skill.v1 (SurvivalWaterFrame::level, water_known_share), so the bridge lays no share per place.
    open_gap(SurvivalWaterFrame::GAP_GRADE, "metabolism grade of drunk water (rot, bloom, salt of water.quality.v1)");
    std::vector<const VivariumCurrentView*> answered;
    for (const VivariumCurrentView& cell : resources_.get_currents()) {
        if (std::isfinite(cell.hue_deg) && std::isfinite(cell.x) && std::isfinite(cell.z)) {
            answered.push_back(&cell);
        }
    }
    // EXT_2 ANHANG A R1: the word ÁGUA TURVA stands only in the marks' flag, which a tap on a drop opened
    water.opened = hud_state_.hud_water_open_;
    water.places.clear();
    // SEEN IS IN FRONT OF THE CAMERA AND INSIDE THE DRAWN SURFACE (register F1710): anchor.place answers every point
    // ahead of the near plane, so marks far beside the frame (x -3933 to 4031 on the VM100 walk log of 2026-12-03)
    // drew nothing, yet moved with every turn of the camera and wrote 2411 place lines and as many gone lines.
    const ::godot::Rect2 drawn = hud_state_.hud_now_.cover.surface;
    std::vector<WaterSpot> spots;
    for (const VivariumStreamView& stream : resources_.get_streams()) {
        spots.clear();
        brook_spots(stream.x, stream.z, stream.end_x, stream.end_z, hud_state_.hud_water_spacing_m_, spots);
        for (const WaterSpot& spot : spots) {
            const double at_x = spot.x;
            const double at_z = spot.z;
            SurvivalWaterPlace place;
            if (!hud_state_.hud_ground_.surface(hud_state_.hud_anchor_, at_x, at_z, stream.depth_m, place.centre) ||
                !drawn.has_point(place.centre)) {
                continue;
            }
            const VivariumCurrentView* nearest = nullptr;
            double nearest_d2 = 0.0;
            for (const VivariumCurrentView* cell : answered) {
                const double dx = cell->x - at_x;
                const double dz = cell->z - at_z;
                const double d2 = dx * dx + dz * dz;
                if (nearest == nullptr || d2 < nearest_d2) {
                    nearest = cell;
                    nearest_d2 = d2;
                }
            }
            place.hued = nearest != nullptr;
            place.turn = place.hued ? nearest->hue_deg / static_cast<double>(GODOT_WATER_HUE_TURN_DEG) : 0.0;
            water.places.push_back(place);
        }
    }
    // THE MARK AT THE VESSEL (EXT_2 row 133): every vessel of ase-equipment that holds water (HUB_EQP_ITEM_WATER_L on
    // avatar.gear.v1) carries a mark where it is, at the body of the figure that bears it (avatar.body.v1), lifted
    // to the height a carried vessel hangs at (hud_survival_water_vessel_lift_m), projected like the brook's places.
    // Its water came from no current cell the port names, so the mark stands unhued, under the same grade gap.
    spots.clear();
    vessel_spots(resources_.get_figure_gear(), resources_.get_figures(), hud_state_.hud_water_vessel_lift_m_, spots);
    for (const WaterSpot& spot : spots) {
        SurvivalWaterPlace place;
        const ::godot::Vector3 at(static_cast<float>(spot.x), static_cast<float>(spot.y), static_cast<float>(spot.z));
        if (hud_state_.hud_anchor_.place(at, place.centre) && drawn.has_point(place.centre)) {
            water.places.push_back(place);
        }
    }
    // A VESSEL THAT LIES WITH WATER (EXT_2 row 133): avatar.gear.v1 carries only the pieces a figure bears, so a vessel
    // on the ground has no engine record. Its mark stands where the carry bridge lays and draws it
    // (VivariumCarryBridge::ground_water, filled with the ground things); that place lies on the ground as it is now
    // and not on the vessel's ase-physics body, so the gap of the body stays open with the key it waits for.
    const std::vector<::godot::Vector3>& lying = hud_state_.hud_carry_.ground_water();
    if (!lying.empty()) {
        open_gap(VivariumCarryBridge::GAP_BODY, "ase-physics body place of a lying vessel (HUB_PHYS_BODY_Y)");
    }
    for (const ::godot::Vector3& at : lying) {
        SurvivalWaterPlace place;
        if (hud_state_.hud_anchor_.place(at, place.centre) && drawn.has_point(place.centre)) {
            water.places.push_back(place);
        }
    }
}

}  // namespace ase::adp::godot
