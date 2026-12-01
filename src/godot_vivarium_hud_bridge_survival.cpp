/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD SURVIVAL BRIDGE
 *
 * @file        godot_vivarium_hud_bridge_survival.cpp
 * @brief       VivariumView - the body, the rest and the food the survival HUD draws from its frame, and the loading of
 *              every mockup value of the survival bridges
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD 06.5 and the survival rows U01 to U08: the rail CORPO, the states on
 *              the rail SINAIS, the rest card and the spoil ring draw from their frame and never ask whether a port
 *              delivered. The bridges whose marks stand at a place of the world - the card FOGUEIRA on its fire, the
 *              air mark, the water marks at the brook - live in godot_vivarium_hud_bridge_camp.cpp (EXT_2 U.7); their
 *              mockup values are loaded here with the rest (load_hud_bridge_survival). The readers take the owners' records: survival.body.v1 of ase-pl-survival
 *              (GodotHostResourceManager::read_survival_bodies) and ingle.fire.v1 of ase-pl-ingle
 *              (GodotHostResourceManager::read_survival_fires). Where a record or a key is missing, the bridge
 *              writes the value of the accepted mockup (hud_bridge_survival_* of SHA, read through UiTheme) and logs
 *              the gap once on its edge (open_gap) with the keys it waits for. Nothing of this stands in the picture.
 *              The body, the camp fire and the air take the record over the moment it arrives; the air reads breath
 *              of survival.body.v1, the share of the breathability layer of ase-gis in the cell under the seat's
 *              figure (GIS_LOCAL_BREATH, N0532, the field breath of VivariumSurvivalBodyView), and the rest card reads
 *              is_resting and sleeping of survival.rest.v1, a port of its own because the body record is full at the
 *              width of the host (VivariumSurvivalRestView in godot_host_resource_manager_class.hpp; sleeping is
 *              MTB_IS_SLEEPING, the sleep action BDI_CONST_ACTION_SLEEP of ase-bdi, N0555). The spoil ring reads
 *              spoil of survival.food.v1, the mass-weighted rot of the food the seat's figure carries
 *              (ENT_FOOD_ROT_CARRIED of ase-entropy, SurvivalHostFoodExptSystem, point T.8 of
 *              PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP; GodotHostResourceManager::read_survival_foods).
 *
 *              BRIDGE GAPS (register carrier N0448): N0530 the body of the seat's figure in survival.body.v1, its
 *              rest and sleep in survival.rest.v1 and the spoil of its food in survival.food.v1. N0532 the air at
 *              the seat's figure, breath in survival.body.v1. B0657 the fire cells of ingle.fire.v1. B0662 the smoke of the card: the owner's grade
 *              breath_state weighed against breath_normal (ATM_CONST_BREATHABILITY_NORMAL), both laid per record by
 *              IngleHostFireExptSystem of ase-pl-ingle; the gap opens only while a record misses one of them.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0530, N0532, N0555, B0657, B0662, D2500 (the soot of survival.smoke.v1 for the smoke plume), carrier N0448
 * @created     2026-11-20
 * @modified    2026-11-29
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_hud_survival_band_pure.hpp>
#include <ase/adp/godot/godot_vivarium_hud_bridge_read.hpp>
#include <ase/adp/godot/types.hpp>

#include <cmath>
#include <cstdint>
#include <string>

namespace ase::adp::godot {

namespace {

/** The token `token`, which must be 0 or 1, into `out`; false with the token's name in `failed`. */
bool read_state(const UiTheme& theme, const char* token, bool& out, std::string& failed) {
    double state = 0.0;
    if (!read_bridge_in(theme, token, 0.0, 1.0, state, failed) || !(state == 0.0 || state == 1.0)) {
        failed = std::string(token) + ": 0 or 1";
        return false;
    }
    out = state == 1.0;
    return true;
}

/**
 * The ranges hud_bridge_survival_<quantity>_bad_low, _good_low, _good_high and _bad_high into `band`, each divided
 * by `unit`; false with the reason when one is missing or they leave the order bad_low <= good_low <= good_high <=
 * bad_high, which keeps the comfort zone and the bad ranges of the bar from lying over each other (N0637).
 */
bool read_band(const UiTheme& theme, const std::string& quantity, double unit, SurvivalBodyBand& band,
               std::string& failed) {
    const std::string head = "hud_bridge_survival_" + quantity;
    if (!theme.measure((head + "_bad_low").c_str(), band.bad_low) ||
        !theme.measure((head + "_good_low").c_str(), band.good_low) ||
        !theme.measure((head + "_good_high").c_str(), band.good_high) ||
        !theme.measure((head + "_bad_high").c_str(), band.bad_high) || !(band.bad_low <= band.good_low) ||
        !(band.good_low <= band.good_high) || !(band.good_high <= band.bad_high) || !(unit > 0.0)) {
        failed = head + "_bad_low, _good_low, _good_high, _bad_high: in this order";
        return false;
    }
    band.bad_low /= unit;
    band.good_low /= unit;
    band.good_high /= unit;
    band.bad_high /= unit;
    return true;
}

}  // namespace

bool VivariumView::load_hud_bridge_survival(const UiTheme& theme) {
    // hud_bridge_survival_* of SHA (N0530): the mockup's body of the figure for the rail CORPO; every row counts, the
    // levels lie within the rail's full level (hud_survival_rail_level_full), stress and fatigue are shares; health
    // stands on the full level like the mockup's 64 and is filed as the share its owner MTB_HEALTH carries.
    std::string failed;
    double level_full = 0.0;
    if (!theme.measure("hud_survival_rail_level_full", level_full) || !(level_full > 0.0) ||
        !theme.measure("hud_bridge_survival_temp", hud_state_.hud_bridge_body_.temp.value) ||
        !read_bridge_in(theme, "hud_bridge_survival_temp_stress", 0.0, 1.0, hud_state_.hud_bridge_body_.temp_stress, failed) ||
        !read_bridge_in(theme, "hud_bridge_survival_fatigue", 0.0, 1.0, hud_state_.hud_bridge_body_.fatigue.value, failed) ||
        !read_bridge_in(theme, "hud_bridge_survival_hunger", 0.0, level_full, hud_state_.hud_bridge_body_.hunger.value, failed) ||
        !read_bridge_in(theme, "hud_bridge_survival_thirst", 0.0, level_full, hud_state_.hud_bridge_body_.thirst.value, failed) ||
        !read_bridge_in(theme, "hud_bridge_survival_energy", 0.0, level_full, hud_state_.hud_bridge_body_.energy.value, failed) ||
        !read_bridge_in(theme, "hud_bridge_survival_health", 0.0, level_full, hud_state_.hud_bridge_body_.health.value, failed)) {
        return fail_config("hud_bridge_survival_*: temp, temp_stress and fatigue 0..1, the levels 0..level_full");
    }
    hud_state_.hud_bridge_body_.health.value /= level_full;
    // EXT_2 Anhang A R1 point 2: an untouched flag closes after hud_flag_hold_s (6 s), a value of SHA, never of the code
    if (!theme.measure("hud_flag_hold_s", hud_state_.hud_flag_hold_s_) || !(hud_state_.hud_flag_hold_s_ > 0.0)) {
        return fail_config("hud_flag_hold_s: seconds an untouched flag stays open, above 0");
    }
    // the swipe down that closes a flag is the HUD's own swipe down (hud_gesture_put_away_swipe), a value of SHA
    if (!theme.measure("hud_gesture_put_away_swipe", hud_state_.hud_flag_swipe_) || !(hud_state_.hud_flag_swipe_ > 0.0)) {
        return fail_config("hud_gesture_put_away_swipe: mockup units a swipe down closes the open flag, above 0");
    }
    SurvivalBodyFrame& mock = hud_state_.hud_bridge_body_;
    // EXT_2 row 11 (T0449): the bands of the mockup's body come from SHA's hud-bridge-survival-*-bad/good tokens, set
    // after Jan's examples (plan AW 5a); bridge_body replaces every end survival.comfort.v1 and survival.danger.v1
    // carry for the seat's figure.
    if (!read_band(theme, "temp", 1.0, mock.temp.band, failed) ||
        !read_band(theme, "hunger", 1.0, mock.hunger.band, failed) ||
        !read_band(theme, "thirst", 1.0, mock.thirst.band, failed) ||
        !read_band(theme, "energy", 1.0, mock.energy.band, failed) ||
        !read_band(theme, "fatigue", 1.0, mock.fatigue.band, failed) ||
        !read_band(theme, "health", level_full, mock.health.band, failed)) {
        return fail_config(failed.c_str());
    }
    hud_state_.hud_bridge_body_.temp.counts = true;
    hud_state_.hud_bridge_body_.hunger.counts = true;
    hud_state_.hud_bridge_body_.thirst.counts = true;
    hud_state_.hud_bridge_body_.energy.counts = true;
    hud_state_.hud_bridge_body_.fatigue.counts = true;
    hud_state_.hud_bridge_body_.health.counts = true;
    // The states on the rail SINAIS (U02): which of the four the mockup's body shows, each 0 or 1.
    if (!read_state(theme, "hud_bridge_survival_poisoned", hud_state_.hud_bridge_body_.poisoned, failed) ||
        !read_state(theme, "hud_bridge_survival_bleeding", hud_state_.hud_bridge_body_.bleeding, failed) ||
        !read_state(theme, "hud_bridge_survival_emaciated", hud_state_.hud_bridge_body_.emaciated, failed) ||
        !read_state(theme, "hud_bridge_survival_well_rested", hud_state_.hud_bridge_body_.well_rested, failed)) {
        return fail_config(failed.c_str());
    }
    // EXT_2 row 13f (Jan 27.11. 19:11): the metres between two water marks along a brook.
    if (!theme.measure("hud_survival_water_spacing_m", hud_state_.hud_water_spacing_m_) ||
        !(hud_state_.hud_water_spacing_m_ > 0.0)) {
        return fail_config("hud_survival_water_spacing_m: above 0");
    }
    // EXT_2 row 133: the height above its bearer's body at which the mark of a carried vessel stands.
    if (!theme.measure("hud_survival_water_vessel_lift_m", hud_state_.hud_water_vessel_lift_m_) ||
        !(hud_state_.hud_water_vessel_lift_m_ >= 0.0)) {
        return fail_config("hud_survival_water_vessel_lift_m: 0 or above");
    }

    // hud_bridge_survival_fire_* of SHA (B0657): the mockup's camp fire for the card FOGUEIRA (U04); shown and toxic
    // are 0 or 1, the stage one of the five stages, the fuel a share of the fuel the cell was laid with.
    double fire_stage = 0.0;
    if (!read_state(theme, "hud_bridge_survival_fire_shown", hud_state_.hud_bridge_fire_.shown, failed) ||
        !read_state(theme, "hud_bridge_survival_fire_toxic", hud_state_.hud_bridge_fire_.toxic, failed)) {
        return fail_config(failed.c_str());
    }
    if (!read_bridge_in(theme, "hud_bridge_survival_fire_stage", 0.0, SurvivalFireFrame::STAGE_LAST, fire_stage,
                        failed) ||
        !read_bridge_in(theme, "hud_bridge_survival_fire_fuel", 0.0, 1.0, hud_state_.hud_bridge_fire_.fuel, failed) ||
        !read_bridge_in(theme, "hud_bridge_survival_fire_oxygen", 0.0, 1.0, hud_state_.hud_bridge_fire_.oxygen, failed) ||
        fire_stage != static_cast<double>(static_cast<int32_t>(fire_stage))) {
        return fail_config("hud_bridge_survival_fire_*: stage a whole 0..4, fuel and oxygen 0..1");
    }
    hud_state_.hud_bridge_fire_.stage = static_cast<int32_t>(fire_stage);
    // the mockup's fire defines its smoke and its air, so both marks stand while no record exists at all (B0657)
    hud_state_.hud_bridge_fire_.graded = true;
    hud_state_.hud_bridge_fire_.aired = true;
    // hud_bridge_survival_fire_ash and _burn_left of SHA (E0257): the mockup's ash and burn time while the host
    // offers no ingle.left.v1; neither is negative, and a burn time of 0 is a cell that burns at no rate.
    if (!theme.measure("hud_bridge_survival_fire_ash", hud_state_.hud_bridge_fire_.ash_kg) || hud_state_.hud_bridge_fire_.ash_kg < 0.0 ||
        !theme.measure("hud_bridge_survival_fire_burn_left", hud_state_.hud_bridge_fire_.burn_left) ||
        hud_state_.hud_bridge_fire_.burn_left < 0.0) {
        return fail_config("hud_bridge_survival_fire_ash, _burn_left: 0 or above");
    }
    hud_state_.hud_bridge_fire_.burning = hud_state_.hud_bridge_fire_.burn_left > 0.0;

    // hud_bridge_survival_rest_* of SHA (N0530): the mockup's resting figure for the rest card (U05); both 0 or 1.
    // hud_bridge_survival_air_toxic of SHA (N0530): the mockup's state poison for the air mark (U06); 0 or 1.
    if (!read_state(theme, "hud_bridge_survival_rest_shown", hud_state_.hud_bridge_rest_.shown, failed) ||
        !read_state(theme, "hud_bridge_survival_rest_sleeping", hud_state_.hud_bridge_rest_.sleeping, failed) ||
        !read_state(theme, "hud_bridge_survival_air_toxic", hud_state_.hud_bridge_air_.toxic, failed)) {
        return fail_config(failed.c_str());
    }
    // hud_bridge_survival_food_* of SHA (N0530): the mockup's food of the bag for the spoil ring (U07); shown 0 or 1,
    // the spoil a share 0 to 1.
    if (!read_state(theme, "hud_bridge_survival_food_shown", hud_state_.hud_bridge_food_.shown, failed) ||
        !read_bridge_in(theme, "hud_bridge_survival_food_spoil", 0.0, 1.0, hud_state_.hud_bridge_food_.spoil, failed)) {
        return fail_config(failed.c_str());
    }
    return true;
}

void VivariumView::bridge_body(SurvivalBodyFrame& body) {
    // THE EDGE OF THE BRIDGE FOR N0530: survival.body.v1 of ase-pl-survival (SurvivalHostBodyExptSystem) lays per
    // figure the MTB_* values ase-metabolism writes and the four TAG_MTB_* states HubThrsValSystem writes as 1 or 0
    // (GodotHostResourceManager::read_survival_bodies). While a record of the seat's figure stands, the rail CORPO
    // and the states on the rail SINAIS draw it: a key the record carries counts, a key it lacks is a row the rail
    // does not show. Without the port or the record both stand on the mockup's body (hud_bridge_survival_*,
    // load_hud_bridge_survival) and the gap stays logged, its line naming every field of the record in its order.
    const char* act = "survival.body.v1(effective_temp,temp_stress,hunger,thirst,energy,fatigue,health,poisoned,"
                      "bleeding,emaciated,well_rested)";
    // THE RANGES OF THE FIGURE (N0637, N0643, N0644, EXT_2 row 11): ase-metabolism derives per figure and value the
    // comfort zone, widened by the conditioning skill, and the bad ends (MTB_RANGE_*), and ase-pl-survival lays them on
    // two ports of their own because the body record is full at the width of the host: the good bounds on
    // survival.comfort.v1, the bad ones on survival.danger.v1 (GodotHostResourceManager::read_survival_comforts and
    // read_survival_dangers), each on the scale of its value on survival.body.v1. A bound the records carry replaces
    // the mockup's (hud_bridge_survival_<quantity>_bad_low ... _bad_high of SHA); a bound they lack, or a set that
    // leaves the order bad_low <= good_low <= good_high <= bad_high, keeps the mockup's band of that value, and the
    // gap stays logged with the keys it waits for until all four ends of all six values come from the records.
    const char* band_act = "survival.comfort.v1(<quantity>_good_low,<quantity>_good_high) and survival.danger.v1("
                           "<quantity>_bad_low,<quantity>_bad_high) for temp,hunger,thirst,energy,fatigue,health";
    // EXT_2 ANHANG A R1 POINT 2: a flag nobody touched for hud_flag_hold_s closes by itself, whichever of the five
    // (rail CORPO, rest card, fire card, air mark, water marks) stands open; the bridge of the body runs in every frame.
    if ((hud_state_.hud_body_open_ || hud_state_.hud_rest_open_ || hud_state_.hud_fire_open_ ||
         hud_state_.hud_air_open_ || hud_state_.hud_water_open_) &&
        hud_state_.hud_clock_ - hud_state_.hud_flag_since_ >= hud_state_.hud_flag_hold_s_) {
        hud_state_.hud_body_open_ = false;
        hud_state_.hud_body_row_ = UINT32_MAX;
        hud_state_.hud_rest_open_ = false;
        hud_state_.hud_fire_open_ = false;
        hud_state_.hud_air_open_ = false;
        hud_state_.hud_water_open_ = false;
        note(::godot::String("hud flag closed after ") + ::godot::String::num(hud_state_.hud_flag_hold_s_) + " s untouched");
    }
    const VivariumSurvivalBodyView* seat = nullptr;
    if (figure_state_.figure_controls_.led_known) {
        for (const VivariumSurvivalBodyView& candidate : resources_.get_survival_bodies()) {
            if (candidate.object_id == figure_state_.figure_controls_.led) {
                seat = &candidate;
                break;
            }
        }
    }
    if (seat == nullptr) {
        open_gap(SurvivalBodyFrame::GAP_BODY, act);
        open_gap(SurvivalBodyFrame::GAP_BAND, band_act);
        body = hud_state_.hud_bridge_body_;
        body.opened = hud_state_.hud_body_open_;
        body.open_row = hud_state_.hud_body_row_;
        return;
    }
    body.opened = hud_state_.hud_body_open_;
    body.open_row = hud_state_.hud_body_row_;
    close_gap(SurvivalBodyFrame::GAP_BODY, act);
    const auto take = [](double value, SurvivalBodyValue& out) {
        out.counts = !std::isnan(value);
        out.value = out.counts ? value : 0.0;
    };
    take(seat->effective_temp, body.temp);
    take(seat->hunger, body.hunger);
    take(seat->thirst, body.thirst);
    take(seat->energy, body.energy);
    take(seat->fatigue, body.fatigue);
    take(seat->health, body.health);
    const SurvivalBodyFrame& mock = hud_state_.hud_bridge_body_;
    const VivariumSurvivalComfortView* comfort = nullptr;
    for (const VivariumSurvivalComfortView& candidate : resources_.get_survival_comforts()) {
        if (candidate.object_id == seat->object_id) {
            comfort = &candidate;
            break;
        }
    }
    const VivariumSurvivalDangerView* danger = nullptr;
    for (const VivariumSurvivalDangerView& candidate : resources_.get_survival_dangers()) {
        if (candidate.object_id == seat->object_id) {
            danger = &candidate;
            break;
        }
    }
    // every end the records carry replaces the mockup's (band_merge, godot_hud_survival_band_pure.cpp); `whole` stays
    // true only while all 24 ends came from them and every value's four ends keep their order
    bool whole = true;
    const double none = std::nan("");
    const auto ranged = [&whole](SurvivalBodyValue& value, const SurvivalBodyBand& mockup, double good_low,
                                 double good_high, double bad_low, double bad_high) {
        BandEnds fallback;
        fallback.bad_low = mockup.bad_low;
        fallback.good_low = mockup.good_low;
        fallback.good_high = mockup.good_high;
        fallback.bad_high = mockup.bad_high;
        BandEnds record;
        record.bad_low = bad_low;
        record.good_low = good_low;
        record.good_high = good_high;
        record.bad_high = bad_high;
        BandEnds merged;
        whole = band_merge(fallback, record, merged) && whole;
        value.band.bad_low = merged.bad_low;
        value.band.good_low = merged.good_low;
        value.band.good_high = merged.good_high;
        value.band.bad_high = merged.bad_high;
    };
    ranged(body.temp, mock.temp.band, comfort ? comfort->temp_good_low : none, comfort ? comfort->temp_good_high : none,
           danger ? danger->temp_bad_low : none, danger ? danger->temp_bad_high : none);
    ranged(body.hunger, mock.hunger.band, comfort ? comfort->hunger_good_low : none,
           comfort ? comfort->hunger_good_high : none, danger ? danger->hunger_bad_low : none,
           danger ? danger->hunger_bad_high : none);
    ranged(body.thirst, mock.thirst.band, comfort ? comfort->thirst_good_low : none,
           comfort ? comfort->thirst_good_high : none, danger ? danger->thirst_bad_low : none,
           danger ? danger->thirst_bad_high : none);
    ranged(body.energy, mock.energy.band, comfort ? comfort->energy_good_low : none,
           comfort ? comfort->energy_good_high : none, danger ? danger->energy_bad_low : none,
           danger ? danger->energy_bad_high : none);
    ranged(body.fatigue, mock.fatigue.band, comfort ? comfort->fatigue_good_low : none,
           comfort ? comfort->fatigue_good_high : none, danger ? danger->fatigue_bad_low : none,
           danger ? danger->fatigue_bad_high : none);
    ranged(body.health, mock.health.band, comfort ? comfort->health_good_low : none,
           comfort ? comfort->health_good_high : none, danger ? danger->health_bad_low : none,
           danger ? danger->health_bad_high : none);
    if (whole) {
        close_gap(SurvivalBodyFrame::GAP_BAND, band_act);
    } else {
        open_gap(SurvivalBodyFrame::GAP_BAND, band_act);
    }
    body.temp_stress = std::isnan(seat->temp_stress) ? 0.0 : seat->temp_stress;
    // A state key the record lacks is a state not judged (its source NOT_FOUND), and the rail shows it not.
    const auto mark = [](double value) { return !std::isnan(value) && value != 0.0; };
    body.poisoned = mark(seat->poisoned);
    body.bleeding = mark(seat->bleeding);
    body.emaciated = mark(seat->emaciated);
    body.well_rested = mark(seat->well_rested);
}

void VivariumView::bridge_food(SurvivalSpoilFrame& food) {
    // THE EDGE OF THE BRIDGE FOR N0530 (PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP T.8): ase-equipment lays every piece of
    // food into the bag of its bearer (EquipmentHubFoodSyncSystem from HUB_EQP_FOOD_REQ), ase-entropy rots it by the
    // temperature it lies at (EntropyFoodDcySystem) and lays the mass-weighted share of the bearer as
    // ENT_FOOD_ROT_CARRIED (EntropyFoodHubWrtSystem), and survival.food.v1 lays that share as spoil, one record per
    // figure that carries food (SurvivalHostFoodExptSystem, GodotHostResourceManager::read_survival_foods). While the
    // port stands, the ring shows the share of the seat's figure; a figure without a record carries no food, and the
    // ring is hidden as the mockup hides it for a bag without food (st.food null). Without the port, or with a record
    // that misses its key, the ring stands on the mockup's food (hud_bridge_survival_food_*, load_hud_bridge_survival)
    // under its gap.
    const char* act = "survival.food.v1(spoil from ENT_FOOD_ROT_CARRIED)";
    if (!resources_.survival_food_offered()) {
        open_gap(SurvivalSpoilFrame::GAP_SPOIL, act);
        food = hud_state_.hud_bridge_food_;
        return;
    }
    const VivariumSurvivalFoodView* seat = nullptr;
    if (figure_state_.figure_controls_.led_known) {
        for (const VivariumSurvivalFoodView& candidate : resources_.get_survival_foods()) {
            if (candidate.object_id == figure_state_.figure_controls_.led) {
                seat = &candidate;
                break;
            }
        }
    }
    if (seat != nullptr && std::isnan(seat->spoil)) {
        open_gap(SurvivalSpoilFrame::GAP_SPOIL, act);
        food = hud_state_.hud_bridge_food_;
        return;
    }
    close_gap(SurvivalSpoilFrame::GAP_SPOIL, act);
    food.shown = seat != nullptr;
    food.spoil = seat != nullptr ? seat->spoil : 0.0;
}

void VivariumView::bridge_rest(SurvivalRestFrame& rest) {
    // THE EDGE OF THE BRIDGE FOR N0530: ase-metabolism writes MTB_IS_RESTING per figure (MetabolismRstSystem derives
    // MetabolismRstgTag from BDI_CURRENT_ACTION in Regulation) and survival.rest.v1 lays it as is_resting
    // (SurvivalHostRstExptSystem, GodotHostResourceManager::read_survival_rests). While the record of the seat's
    // figure carries it, the card shows exactly while the owner says the figure rests; without the record or the key
    // it stands on the mockup's resting figure (hud_bridge_survival_rest_*, load_hud_bridge_survival) under its gap.
    //
    // Whether the resting figure sits or sleeps is the action ase-bdi writes as BDI_CURRENT_ACTION: its body plan
    // (BdiIniPlnBodySystem) lays the sleep under the star constant BDI_CONST_ACTION_SLEEP beside BDI_CONST_ACTION_WAIT,
    // MetabolismRstSystem counts both as rest and writes MTB_IS_SLEEPING, and survival.rest.v1 lays it as sleeping
    // (N0555). While the record carries it, the card shows DORMINDO exactly while the owner says the figure sleeps;
    // without the key the pose stays the mockup's, its gap logged on its own line.
    const char* act_rest = "survival.rest.v1(is_resting)";
    const char* act_sleep = "survival.rest.v1(sleeping from MTB_IS_SLEEPING)";
    rest = hud_state_.hud_bridge_rest_;
    const VivariumSurvivalRestView* seat = nullptr;
    if (figure_state_.figure_controls_.led_known) {
        for (const VivariumSurvivalRestView& candidate : resources_.get_survival_rests()) {
            if (candidate.object_id == figure_state_.figure_controls_.led) {
                seat = &candidate;
                break;
            }
        }
    }
    if (seat == nullptr || std::isnan(seat->is_resting)) {
        open_gap(SurvivalRestFrame::GAP_REST, act_rest);
    } else {
        close_gap(SurvivalRestFrame::GAP_REST, act_rest);
        rest.shown = seat->is_resting != 0.0;
    }
    if (seat == nullptr || std::isnan(seat->sleeping)) {
        open_gap(SurvivalRestFrame::GAP_REST, act_sleep);
    } else {
        close_gap(SurvivalRestFrame::GAP_REST, act_sleep);
        rest.sleeping = seat->sleeping != 0.0;
    }
    // THE MARK STANDS AT THE FIGURE (EXT_2 rest card, Jan 27.11. 19:46): the head of the seat's figure, its place as
    // the body port reports it and its height as the scene measured its node (draw_figure_hud keeps both each frame),
    // projected through the HUD's anchor in every frame; a figure not yet built or out of the camera leaves no mark.
    // The flag opens on a tap on the pictogram (GODOT_HUD_ACT_REST_CARD, toggled in the view's input).
    const VivariumFigureControls& controls = figure_state_.figure_controls_;
    rest.placed = controls.led_known && controls.led_height > 0.0 &&
                  hud_state_.hud_anchor_.place(controls.led_at + ::godot::Vector3(0.0f, static_cast<float>(controls.led_height), 0.0f),
                                               rest.figure);
    rest.opened = hud_state_.hud_rest_open_;
}

}  // namespace ase::adp::godot
