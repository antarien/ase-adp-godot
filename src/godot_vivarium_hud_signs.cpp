/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD SIGNS BRIDGE
 *
 * @file        godot_vivarium_hud_signs.cpp
 * @brief       VivariumView - the signs the bridge reports into the HUD's frame while no port reports a sign case
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD 06.10, design decision 2026-11-10: the HUD draws every element from
 *              its frame and never asks whether a port delivered. The patch set reports no state of a sign case yet
 *              (N0461) and sky.weather.v1 no weather signature (N0449), so the rail's dots, the markers at the
 *              birch and in the sky and the readings stand on the mockup's signs() applied to the values this
 *              frame already carries: the stage, condition and soil of the patch record, the season of the clock,
 *              the sky band's weather and night and the bridge's tap. Its thresholds and what hangs on the clock
 *              are hud_bridge_sign_* of SHA (theme.css --ase-hud-bridge-sign-*, VivariumSignRules): the
 *              adapter never judges the clock, the mockup's sky reports the evening red at its hour and its LUN is
 *              the LUN of rising sap. The values of the readings stand in full: the soil of the patch record, else
 *              the mockup's S.soil (hud_bridge_sign_soil_mm, _soil_rel), the clock's season, else the mockup's.
 *              Each gap is logged once on its edge with the port field named; nothing of it stands in the picture.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_024
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    N0461 (the state fields of each sign case), N0449 (the weather signatures), N0454, N0462, N0460,
 *              N0457 (the marks of the tools: soil_not_full, branch_uncut, season_saltatrix, tap_open), carrier N0448
 * @created     2026-11-10
 * @modified    2026-11-22
 * @version     00.00.21.00021 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_host_sky_view.hpp>
#include <ase/adp/godot/godot_hud_compose_place.hpp>
#include <ase/adp/godot/godot_hud_sign_marker.hpp>
#include <ase/adp/godot/hud/gap/types.hpp>
#include <ase/adp/godot/hud/weather/types.hpp>
#include <ase/adp/godot/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/classes/viewport.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

/** `value` with `decimals` places as the mockup prints it (f1() with one, Math.round with none). */
std::string number_text(double value, int decimals) {
    return std::string(::godot::String::num(value, decimals).utf8().get_data());
}

/** The word texts.hud.seasons.<season> into `out`, its text runs joined; false where the theme names none. */
bool season_word(const UiTheme& theme, uint32_t season, std::string& out) {
    std::vector<HudRun> runs;
    out.clear();
    if (!theme.words("seasons." + std::to_string(season), runs)) {
        return false;
    }
    for (const HudRun& run : runs) {
        out += run.text;
    }
    return true;
}

/**
 * The brightest star of the set the anchor frames on `surface` (EXT_2 SE30 at the twinkling stars): each star at its
 * place on the celestial sphere times GODOT_SKY_DISC_DISTANCE through the turn of the starfield node, as
 * godot_plant_stars.cpp lays its instance; a star below the dome's horizon or off the surface is passed over. Only a
 * star brighter than the best so far is projected, so a frame projects a handful of the set.
 */
bool brightest_star(const VivariumSkyView& sky, const ::godot::Node3D* field, const UiAnchor& anchor,
                    const ::godot::Rect2& surface, ::godot::Vector2& out) {
    if (field == nullptr) {
        return false;
    }
    const ::godot::Transform3D turn = field->get_global_transform();
    const uint32_t held = static_cast<uint32_t>(sky.star.size());
    const uint32_t shown = held < GODOT_SKY_STARS_MAX ? held : GODOT_SKY_STARS_MAX;
    double best = 0.0;
    bool found = false;
    for (uint32_t i = 0u; i < shown; ++i) {
        const VivariumStarView& star = sky.star[i];
        if (!(star.point > best)) {
            continue;
        }
        const ::godot::Vector3 place = ::godot::Vector3(static_cast<float>(star.x), static_cast<float>(star.y),
                                                        static_cast<float>(star.z)).normalized() * GODOT_SKY_DISC_DISTANCE;
        const ::godot::Vector3 world = turn.xform(place);
        ::godot::Vector2 seen;
        if (world.y > turn.origin.y && anchor.place(world, seen) && surface.has_point(seen)) {
            best = star.point;
            out = seen;
            found = true;
        }
    }
    return found;
}

/**
 * The middle of the fog swath (EXT_2 SE24 at the rising fog): the scene lays the fog of sky.weather.v1 from fog_near
 * to fog_far along every line of sight, so its swath lies halfway between them on the level line ahead of the camera,
 * where the fog colour meets the horizon (godot_hud_sky_overcast.cpp). No fog phase, no swath.
 */
bool fog_swath(const VivariumSkyView& sky, const ::godot::Camera3D* eye, const UiAnchor& anchor,
               const ::godot::Rect2& surface, ::godot::Vector2& out) {
    if (eye == nullptr || !(sky.fog_far > 0.0)) {
        return false;
    }
    const ::godot::Transform3D view = eye->get_global_transform();
    ::godot::Vector3 ahead = -view.basis.get_column(2);
    ahead.y = 0.0f;
    if (!(ahead.length_squared() > 0.0f)) {
        return false;
    }
    const float middle = static_cast<float>((sky.fog_near + sky.fog_far) * 0.5);
    return anchor.place(view.origin + ahead.normalized() * middle, out) && surface.has_point(out);
}

}  // namespace

void VivariumView::bridge_signs(HudGameState& game, SignMarkerFrame& signs, const VivariumPatchView* patch,
                                const VivariumClockView& clock, const SkyBandFrame& band,
                                const HandSlotFrame& hand) {
    // THE EDGE OF THE BRIDGE FOR N0461 AND N0449: the reader of a port's signs is the first to stand; while the
    // patch set and the weather port (ports.weather) report none, the mockup's signs() decides over this frame's
    // values.
    open_gap(GODOT_HUD_GAP_SIGN, "flora.patch.v1.signs");
    open_gap(GODOT_HUD_GAP_WEATHER, (start_.weather_port + ".signatures").c_str());
    game.signs.clear();
    signs.values.clear();

    // THE WEATHER SIGNS STAND AT WHAT THEY NAME (EXT_2, Jan 27.11. 19:51): the places of sun, stars and fog swath as
    // the camera of this frame sees them, read from ase-pl-sky's records every frame, and the static parts of the
    // HUD they must leave free (VivariumHudPlaces::static_places, judged in SignMarker::place).
    const VivariumSkyView& sky = resources_.get_sky();
    const ::godot::Rect2 surface = hud_state_.hud_now_.cover.surface;
    const ::godot::Node3D* field = scene_state_.scene_ != nullptr
        ? ::godot::Object::cast_to<::godot::Node3D>(scene_state_.scene_->get_node_or_null(::godot::NodePath(GODOT_PLANT_STARS)))
        : nullptr;
    const ::godot::Camera3D* eye = node_->get_viewport()->get_camera_3d();
    // the sun disc stands along the sun's direction from the middle of the sky dome, the starfield's place
    // (godot_plant_sky.cpp stand_sky_disc); above the horizon plane only, as the disc itself
    const ::godot::Vector3 dome = field != nullptr ? field->get_global_position()
                                                   : (eye != nullptr ? eye->get_global_position() : ::godot::Vector3());
    const ::godot::Vector3 toward_sun(static_cast<float>(sky.sun_x), static_cast<float>(sky.sun_y),
                                      static_cast<float>(sky.sun_z));
    signs.sun_placed = sky.known && sky.sun_y > 0.0 &&
                       hud_state_.hud_anchor_.place(dome + toward_sun.normalized() * GODOT_SKY_DISC_DISTANCE, signs.sun) &&
                       surface.has_point(signs.sun);
    signs.stars_placed = sky.known && brightest_star(sky, field, hud_state_.hud_anchor_, surface, signs.stars);
    signs.fog_placed = sky.known && fog_swath(sky, eye, hud_state_.hud_anchor_, surface, signs.fog);
    VivariumHudPlaces::static_places(hud_state_.hud_, signs.taken);
    // the figure's controls the view draws over the HUD (draw_figure_hud): cam.mode in every camera, the zoom rail
    // while the player camera shows and its distance was drawn
    const VivariumFigureControls& controls = figure_state_.figure_controls_;
    signs.taken.push_back(controls.cam_switch.place());
    if (figure_state_.figure_view_shown_ && controls.camera_drawn) {
        signs.taken.push_back(controls.zoom.place());
        // the rail's near and far sign, its metres and its capsule with the knob as drawn this frame
        controls.zoom.places(signs.taken);
    }
    // in the player camera the resting stick (its ring and the word under it) and the turn arc fig.turn, which stays
    // visible at rest (Jan); the arc's box as last laid about the figure
    if (figure_state_.figure_view_shown_ && controls.led_known) {
        const float reach = static_cast<float>(controls.stick_radius);
        const float half = static_cast<float>(controls.rest_word_width * 0.5);
        const float wide = reach > half ? reach : half;
        const float foot = static_cast<float>(controls.rest_label_dy);
        signs.taken.push_back(::godot::Rect2(controls.stick_rest.x - wide, controls.stick_rest.y - reach, wide * 2.0f,
                                             (foot > reach ? foot : reach) + reach));
        // the resting cross of cam.orbit on the right half, its strokes and the word in its middle (EXT_2 row 15)
        const float arm = static_cast<float>(controls.cross_reach);
        const float word = static_cast<float>(controls.orbit_word_width * 0.5);
        const float span = arm > word ? arm : word;
        signs.taken.push_back(::godot::Rect2(controls.orbit_rest.x - span, controls.orbit_rest.y - arm, span * 2.0f,
                                             arm * 2.0f));
        ::godot::Rect2 arc;
        if (controls.turn.place(arc)) {
            signs.taken.push_back(arc);
        }
    }
    // the context parts: what the mode shows besides the static ones, then the figure's own while they stand — its
    // focus with the comb soul.mode while open, and the rim warning at the head bar's end while the rim holds it
    VivariumHudPlaces::context_places(hud_state_.hud_, signs.taken);
    if (controls.led_known && controls.focus_open) {
        ::godot::Rect2 reach;
        if (controls.focus.reach_place(reach)) {
            signs.taken.push_back(reach);
        }
        ::godot::Rect2 comb;
        if (controls.focus.comb_place(comb)) {
            signs.taken.push_back(comb);
        }
    }
    if ((figure_state_.figure_edge_shown_ || figure_state_.figure_bound_shown_) && controls.edge_word_width > 0.0) {
        const float wide = static_cast<float>(controls.edge_word_width);
        const float tall = static_cast<float>(controls.edge_size);
        signs.taken.push_back(::godot::Rect2(controls.edge_at.x - wide, controls.edge_at.y - tall, wide, tall));
    }

    const bool dead = patch != nullptr && patch->dead;
    // The stage marks of the patch record against ase-plant's stage codes (usecase:101635, D2455): a stand stands
    // from the sprout on; without a patch in focus, or with a stage none of the codes names, nothing stands.
    const bool mature = patch != nullptr && patch->mature;
    const bool standing = !dead && patch != nullptr && (patch->sprout || patch->grow || patch->mature);
    // The soil of the patch record; without a record in focus the mockup's S.soil (hud_bridge_sign_soil_*), its
    // port field named.
    double soil_mm = hud_state_.hud_sign_rules_.soil_mm;
    double soil_rel = hud_state_.hud_sign_rules_.soil_rel;
    if (patch != nullptr) {
        soil_mm = patch->soil_mm;
        soil_rel = patch->soil_rel;
    } else {
        open_gap(GODOT_HUD_GAP_PATCH, "flora.patch.v1.soil_mm");
    }
    const auto season = static_cast<uint32_t>(ase::math::floor(static_cast<float>(clock.season)));
    // The season's signs compare against ase-calendar's codes as the date record carries them, never against a
    // number of the view; while the HUD's stand-in date stands, no code stands and no season's sign is shown.
    if (clock.season_codes_known) {
        close_gap(GODOT_HUD_GAP_CLOCK, "calendar.season_codes");
    } else {
        open_gap(GODOT_HUD_GAP_CLOCK, "calendar.season_codes");  // ase-calendar: CAL_CONST_SEASON_GLACIX .. HALITRIX
    }
    const bool glacix = clock.season_codes_known && season == static_cast<uint32_t>(clock.season_glacix);
    const bool saltatrix = clock.season_codes_known && season == static_cast<uint32_t>(clock.season_saltatrix);
    const bool halitrix = clock.season_codes_known && season == static_cast<uint32_t>(clock.season_halitrix);
    const std::string weather = band.weather_kind != nullptr ? band.weather_kind : "";
    const bool clear = weather == GODOT_HUD_WEATHER_CLEAR;
    const bool fog = weather == GODOT_HUD_WEATHER_FOG;

    // The mockup's signs() in its order: the death or the wilt, the season's sign of a standing birch, the catkins,
    // the tap or the rising sap, the brook in rain, and the three signatures of the sky.
    if (dead) {
        game.signs.emplace_back("dead");
    } else if (standing && soil_rel < hud_state_.hud_sign_rules_.wilt_soil) {
        game.signs.emplace_back("wilt");
    }
    if (standing && saltatrix) {
        game.signs.emplace_back("flush");
    }
    if (standing && halitrix) {
        game.signs.emplace_back("shed");
    }
    if (standing && glacix) {
        game.signs.emplace_back("rest");
    }
    if (!dead && saltatrix && mature) {
        game.signs.emplace_back("catkin");
    }
    if (hud_state_.hud_bridge_sap_running_) {
        game.signs.emplace_back("sap");
        if (hud_state_.hud_bridge_sap_l_ >= hud_state_.hud_bridge_sap_cap_l_) {
            game.marks.emplace_back(GODOT_HUD_MARK_VESSEL_FULL);
        }
    } else if (!dead && mature && hud_state_.hud_sign_rules_.sap_rise) {
        game.signs.emplace_back("sap_rise");
    }
    if (weather == GODOT_HUD_WEATHER_RAIN || weather == GODOT_HUD_WEATHER_DRIZZLE) {
        game.signs.emplace_back("brook");
    }
    if (clear && hud_state_.hud_sign_rules_.se02 && !band.night) {
        game.signs.emplace_back("se02");
    }
    if (clear && band.night) {
        game.signs.emplace_back("se30");
    }
    if (fog) {
        game.signs.emplace_back("se24");
    }

    // THE MARKS OF THE TOOLS: no port reckons the marks hud.tools requires beyond alive, dead and the stage, so
    // the mockup's TOOLS[].ok() decides over the same values: water while the soil has room (S.soil < 95),
    // prune while a candidate of the crown is uncut, the sap in SALTATRIX and while no tap runs, the plug while
    // one runs. Each gap is logged once on its edge with the port field named. The season's mark has no gap of its
    // own (N0460): it stands on clock.season, which flora.day.v1 carries, against CAL_CONST_SEASON_SALTATRIX as the
    // date record carries it (calendar.season_codes above); while no day record stands, VivariumView::bridge_clock
    // fills the season and logs flora.day.v1 itself.
    open_gap(GODOT_HUD_GAP_PATCH, "flora.patch.v1.soil_not_full");
    open_gap(GODOT_HUD_GAP_PRUNE, "flora.scene.v1.branch_uncut");
    // tap_open and tap_closed stand on hud_state_.hud_bridge_sap_running_, which VivariumView::bridge_patch takes from
    // flora.sap.v1 each frame once its record stands (GodotHostResourceManager::read_sap, N0457); the gap closes on
    // that edge and opens again when the record falls silent.
    if (resources_.get_sap().known) {
        close_gap(GODOT_HUD_GAP_SAP, "flora.sap.v1.running");
    } else {
        open_gap(GODOT_HUD_GAP_SAP, "flora.sap.v1.running");
    }
    if (soil_rel < hud_state_.hud_bridge_soil_full_) {
        game.marks.emplace_back("soil_not_full");
    }
    // Prune's mark branch_uncut is laid in fill_hud_world, right after VivariumHandBridge::cut counted the crown:
    // fill_hud lays hud_state_.hud_now_ anew before this bridge, so hand.prune_left reads 0 here in every frame.
    if (saltatrix) {
        game.marks.emplace_back("season_saltatrix");
    }
    game.marks.emplace_back(hud_state_.hud_bridge_sap_running_ ? "tap_open" : "tap_closed");

    // The values the readings and bars name, each as the mockup prints it: f1() for millimetres and litres, a
    // rounded per cent for a share, the season's word, and the phases of rainIn() where the forecast names rain.
    // Every value stands: the clock's season where it names one of the mockup's seasons, else the mockup's season
    // (hud_bridge_clock_season), its port field named. load_hud_bridge holds a word for every season.
    signs.values.push_back(SignValue{"soil_mm", number_text(soil_mm, 1), 0.0});
    signs.values.push_back(SignValue{"soil_rel", number_text(soil_rel * 100.0, 0), soil_rel});
    uint32_t named = season;
    std::string word;
    if (!season_word(hud_state_.hud_.theme(), named, word) || named >= clock.season_light_h.size()) {
        open_gap(GODOT_HUD_GAP_CLOCK, "flora.day.v1.season");
        named = static_cast<uint32_t>(ase::math::floor(static_cast<float>(hud_state_.hud_bridge_clock_.season)));
        season_word(hud_state_.hud_.theme(), named, word);
    } else {
        close_gap(GODOT_HUD_GAP_CLOCK, "flora.day.v1.season");
    }
    const std::vector<double>& light = named < clock.season_light_h.size() ? clock.season_light_h
                                                                            : hud_state_.hud_bridge_clock_.season_light_h;
    signs.values.push_back(SignValue{"season", word, 0.0});
    signs.values.push_back(SignValue{"light_h", number_text(light[named], 0), 0.0});
    signs.values.push_back(SignValue{"lun", number_text(clock.month, 0), 0.0});
    signs.values.push_back(SignValue{"vessel_l", number_text(hud_state_.hud_bridge_sap_l_, 1), 0.0});
    signs.values.push_back(SignValue{"vessel_cap_l", number_text(hud_state_.hud_bridge_sap_cap_l_, 1), 0.0});
    const double vessel_rel = ase::math::min(1.0, hud_state_.hud_bridge_sap_l_ / hud_state_.hud_bridge_sap_cap_l_);
    signs.values.push_back(SignValue{"vessel_rel", number_text(vessel_rel * 100.0, 0), vessel_rel});
    // The brook level is the mockup's S.brook (hud_bridge_sign_brook_level) until the patch set reports the brook
    // case's level (N0461): the gap names the field in every frame it stands in.
    signs.values.push_back(
        SignValue{"level_rel", number_text(hud_state_.hud_sign_rules_.brook_level * 100.0, 0), hud_state_.hud_sign_rules_.brook_level});
    open_gap(GODOT_HUD_GAP_SIGN, "flora.patch.v1.signs.brook.level_rel");
    // The phases come from the forecast only while rain is coming; in fog, at night and otherwise the mockup's
    // se24, se30 and se02 phases stand in until the weather port forecasts them (N0449), the gap naming the field.
    double phases = hud_state_.hud_sign_rules_.se02_phases;
    if (hand.rain_coming) {
        phases = static_cast<double>(hand.rain_phases);
    } else if (fog) {
        phases = hud_state_.hud_sign_rules_.se24_phases;
    } else if (band.night) {
        phases = hud_state_.hud_sign_rules_.se30_phases;
    }
    if (!hand.rain_coming) {
        open_gap(GODOT_HUD_GAP_WEATHER, (start_.weather_port + ".forecast.phases").c_str());
    }
    signs.values.push_back(SignValue{"phases", number_text(phases, 0), 0.0});

    // The place of each carried item in the offer line: VivariumCarryBridge::fill writes the mockup's where() of
    // its inventory into signs.places while flora.carry.v1 reports no place (N0451).
    open_gap(GODOT_HUD_GAP_CARRY, "flora.carry.v1.where");
}

}  // namespace ase::adp::godot
