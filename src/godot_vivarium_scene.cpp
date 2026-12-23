/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW SCENE
 *
 * @file        godot_vivarium_scene.cpp
 * @brief       VivariumView - which part of the 3D scene a frame fills from the ports
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.1 points 3 and 5: the scene stands once
 *              (build_plant_scene, godot_plant_scene.hpp) and follow_scene fills it frame by frame from
 *              what the ports carry. The ground is rebuilt when the terrain port changed; the plant when
 *              the organ ports or the template ports changed (usecase:101011 tessellate the organ templates), the
 *              frame time moved the line between fine and coarse cylinder (03.6, V8) or the stem base moved;
 *              the light and the seeds every frame. Nothing grows here, no matrix and no template is computed:
 *              the instance ports carry the matrices, the template ports the meshes, the patch records the place
 *              of the stem base. Its height is the ground's (B0304): the terrain port's height at the stem base,
 *              read on the lattice of the start square (UiGround), so a hole dug under a plant takes the plant
 *              down with the ground. A seed stands at the stem base plus the place the seed port carries, all three
 *              axes as ase-physics holds them; its height is the physics' ground contact, never a ground height
 *              read here (D2312); that contact measures a hole dug into the levelled disc too (D2315). The line that counts
 *              what the scene draws stands in godot_vivarium_scene_counts.cpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @register    N0487 (the stem base as a body its owner reports through its port), carrier N0448
 * @created     2026-10-18
 * @modified    2026-12-09
 * @version     00.00.38.00051 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_patch_focus.hpp>
#include <ase/adp/godot/godot_plant_geometry.hpp>
#include <ase/adp/godot/godot_plant_scene.hpp>
#include <ase/adp/godot/godot_plant_brook.hpp>
#include <ase/adp/godot/godot_plant_brook_reflection.hpp>
#include <ase/adp/godot/godot_plant_water_kinds.hpp>
#include <ase/adp/godot/godot_plant_ground_season.hpp>
#include <ase/adp/godot/godot_plant_horizon_ridge.hpp>
#include <ase/adp/godot/godot_plant_leaf_season.hpp>
#include <ase/adp/godot/godot_vivarium_scene_counts.hpp>
#include <ase/adp/godot/cap/godot_plant_cap.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_lay.hpp>
#include <ase/adp/godot/ground_block/godot_ground_block_scene.hpp>
#include <ase/adp/godot/lod/godot_plant_level_scene.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/adp/godot/hud/log/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/adp/godot/patch/types.hpp>
#include <ase/adp/godot/scene/types.hpp>
#include <ase/adp/godot/tube/godot_knot_resource_manager.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <utility>
#include <vector>

namespace ase::adp::godot {

namespace {

/**
 * The stem bases stand where they stood: the same patches with the same three numbers. Exact equality,
 * not a tolerance - both sides are read from the same port values, the last placed and this frame's.
 */
bool same_origins(const std::unordered_map<uint32_t, PlantOrigin>& now,
                  const std::unordered_map<uint32_t, PlantOrigin>& before) {
    if (now.size() != before.size()) {
        return false;
    }
    for (const auto& [body, origin] : now) {
        const auto was = before.find(body);
        if (was == before.end() || was->second.x != origin.x || was->second.y != origin.y ||
            was->second.z != origin.z) {
            return false;
        }
    }
    return true;
}

/**
 * The levelled area of half side `half` about `x`, `z` on whole levelling tiles of edge `tile_m`
 * (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.24 point 8, T.29 point 1): every tile the area touches, never a disc. The block
 * of those tiles is laid as squares of the shorter side, from its west or south end on and the last flush with the
 * other end, so the readers (mark_of on the mesh, the ground_clip shader) test a square each and their union is the
 * block exactly. Nothing before the edge came (tile_m 0): the skin record carries it.
 */
void push_tile_blocks(float x, float z, float half, float height, float tile_m, std::vector<PlantGroundBlock>& out) {
    if (!(tile_m > 0.0f) || !(half > 0.0f)) {
        return;
    }
    const float west = ase::math::floor((x - half) / tile_m) * tile_m;
    const float east = ase::math::ceil((x + half) / tile_m) * tile_m;
    const float south = ase::math::floor((z - half) / tile_m) * tile_m;
    const float north = ase::math::ceil((z + half) / tile_m) * tile_m;
    const float side = ase::math::min(east - west, north - south);
    const bool along_x = east - west >= north - south;
    const float low = along_x ? west : south;
    const float high = along_x ? east : north;
    for (float start = low; start < high; start += side) {
        const float from = ase::math::min(start, high - side);
        const float centre = from + side * GODOT_HALF;
        out.push_back(PlantGroundBlock{along_x ? centre : (west + east) * GODOT_HALF,
                                       along_x ? (south + north) * GODOT_HALF : centre, side * GODOT_HALF, height});
    }
}

}  // namespace

void VivariumView::follow_scene(double elapsed_s) {
    if (scene_state_.scene_ == nullptr || start_.patches.empty()) {
        return;
    }
    const bool orders_moved = order_budget_sample(scene_state_.order_budget_, elapsed_s * GODOT_MS_PER_SECOND);
    const uint64_t terrain = resources_.terrain_generation();
    const bool ground_moved = terrain != scene_state_.scene_terrain_;
    // the main thread's time for laying ground and water, in the line of the event: the frame after a dig holds
    // it (P0690, GODOT_GROUND_WATCH_BUDGET_USEC)
    ::godot::Time* ticks = ::godot::Time::get_singleton();
    if (ground_moved) {
        scene_state_.scene_terrain_ = terrain;
        const uint64_t fill_start_usec = ticks->get_ticks_usec();
        fill_ground();
        const uint64_t fill_usec = ticks->get_ticks_usec() - fill_start_usec;
        // an event: the terrain port changed (a levelling, a carved bed), never once per frame
        // T.28 point 7: the blocks built, dropped and written in place, their cells and vertices and the time of the
        // write inside fill_usec
        note("scene ground " + scene_counts(resources_, scene_state_.scene_) + " fill_usec=" + ::godot::String::num_uint64(fill_usec) +
             " " + ::godot::String(ground_block_line(scene_state_.ground_write_, scene_state_.ground_write_usec_).c_str()) +
             " revision=" + ::godot::String::num_uint64(scene_state_.ground_blocks_.revision) + " " +
             measure(GODOT_NO_PLACE));
    }
    // the waters of the brooks, the pits, the lakes, the sea and the ice, each laid anew only when its port or the
    // ground under it moved (godot_vivarium_scene_water.cpp)
    fill_scene_water();
    // the stem base of every configured patch, as its record carries it (plant_origins reads it)
    std::vector<VivariumPatchView> patches;
    for (const VivariumPatchSpec& spec : start_.patches) {
        const VivariumPatchView* patch = resources_.get_patch_at(spec.place);
        if (patch != nullptr) {
            patches.push_back(*patch);
        }
    }
    std::unordered_map<uint32_t, PlantOrigin> origins = plant_origins(patches);
    // BRIDGE GAP (register N0487, carrier N0448): the view sets the stem base onto the terrain height at the stem (B0304), so a
    // hole dug under the birch takes it down. That is the plant's own place computed here, which the owner of the
    // plant has to report through its port as the body ase-physics holds; the seed port already does so (D2312).
    // The owner reports it: ase-physics holds the stem foot as a standing body (usecase:100708), ase-pl-flora
    // files its height on the stem port (flora.stem.v1, base_y), read_snapshot merges it into the patch and
    // plant_origins places the plant at level plus base_y. The terrain at the stem stands in on the lattice over
    // that height as long as the migration proof of R015 for this block is not accepted (register N0487); both
    // heights agree while the foot follows the ground. This is a bridge, never evidence that the plant stands on
    // the ground; its edge is logged once
    hud_state_.hud_ground_.follow(resources_.get_ground_raster(), start_.ground);
    if (!origins.empty()) {
        open_gap(VivariumCarryBridge::GAP_BODY, "flora.stem.v1.base_y");  // stem base as the owner's body (N0487)
    }
    for (auto& origin : origins) {
        double ground = 0.0;
        if (hud_state_.hud_ground_.height(origin.second.x, origin.second.z, ground)) {
            origin.second.y = static_cast<float>(ground);
        }
    }
    const bool stood_moved = !same_origins(origins, scene_state_.scene_origins_);
    const uint64_t organs = resources_.organ_generation();
    // the templates arrive with the plugin's first Production run and stay; their generation changes then
    // and with every new host (usecase:101011 tessellate the organ templates)
    const uint64_t templates = resources_.template_generation();
    // the bark tubes are laid anew only when the knot store took a new set of knots, feet and cut faces, which
    // ase-render-data builds only when a body ticked (register B0295 point 4, B0677, usecase:101613)
    const uint64_t bark = resources_.knots().get_generation();
    if (organs != scene_state_.scene_organs_ || templates != scene_state_.scene_templates_ || bark != scene_state_.scene_bark_ || orders_moved ||
        stood_moved) {
        // the organ views are read anew with every Dissemination run, so only the first fill after a boot gets a
        // line; later counts stand in `scene ground`. First fill: nothing laid before (F1454, organs stay 0 loading)
        if (scene_state_.scene_organs_ == 0u && scene_state_.scene_templates_ == 0u && scene_state_.scene_bark_ == 0u &&
            scene_state_.scene_origins_.empty()) {
            note("scene organs " + scene_counts(resources_, scene_state_.scene_) + " " + measure(GODOT_NO_PLACE));
        }
        // the edge of the grounded stem base (B0304): the plant moved because the ground under it moved, told
        // once per placement with the moved count and the last one whole (F1461), never once per stem base; the
        // return of stem bases after a placement without any is told the same way, so a stem base that lost its
        // height (y of the patch record, AC-AVT-CLIENT-ANDROID-0005) shows when it stands again
        if (stood_moved && (!scene_state_.scene_origins_.empty() || scene_state_.scene_stem_moves_ > 0u)) {
            scene_state_.scene_stem_moves_ += 1u;
            note(scene_stem_line(origin_moves(origins, scene_state_.scene_origins_), origins.size(),
                                 scene_state_.scene_stem_moves_));
        }
        scene_state_.scene_organs_ = organs;
        scene_state_.scene_templates_ = templates;
        scene_state_.scene_bark_ = bark;
        scene_state_.scene_origins_ = std::move(origins);
        fill_plant_organs(scene_state_.scene_, resources_, scene_state_.scene_origins_, scene_state_.order_budget_.shown, scene_state_.scene_look_);
        // aim again only where a stem base moved; a refill of standing stems keeps the aim (B1379)
        scene_state_.scene_focus_ = patch_focus_after_fill(scene_state_.scene_focus_, stood_moved);
    }
    // select a patch (03.1 point 2): the camera moves to the plant on the selected place, without a
    // selection to the first place of the configuration (godot_patch_focus.hpp).
    const uint32_t focus = patch_focus_place(selected_place_, start_.patches.front().place);
    const VivariumPatchView* focused = resources_.get_patch_at(focus);
    // THE WALK OF V9 OWNS THE CAMERA while the measure run walks the stand (VivariumView::measure_frame): a new focus
    // would aim it back at the start patch and file that eye as the observer. It owns it only once the start screen
    // lifted: the focus is the fifth part of the scene (scene_parts_built), so a walk holding it before held the screen
    // for good (VM100 v00.96.26.04826 --avt-measure 2026-12-02: held_by=scene parts=4/5 until the abort).
    const bool walking = initialised_ && measurement_.active && modes_.measure_stand_count > 0u;
    if (!walking && focus != scene_state_.scene_focus_ && focused != nullptr) {
        const auto origin = scene_state_.scene_origins_.find(focused->object_id);
        if (origin != scene_state_.scene_origins_.end()) {
            const PlantSceneCamera zoomed = patch_focus_widened(
                patch_focus_zoomed(scene_state_.scene_camera_, scene_state_.zoom_), scene_state_.view_angle_);
            aim_plant_camera(scene_state_.scene_, zoomed, origin->second);
            // the engine learns where the camera stands and where it looks (03.11 point 7, 07.4): the level
            // of detail of ase-render-data measures from the eye, the stick of the figure steers along the
            // heading from eye to target; aiming happens on a new focus or zoom only
            const PatchFocusAim aim = patch_focus_aim(zoomed, origin->second);
            const ase::kernel::HostStatus viewed =
                resources_.view(aim.eye_x, aim.eye_y, aim.eye_z, aim.target_x, aim.target_y, aim.target_z);
            note("view eye " + ::godot::String::num(aim.eye_x, 2) + " " + ::godot::String::num(aim.eye_y, 2) + " " +
                 ::godot::String::num(aim.eye_z, 2) + " target " + ::godot::String::num(aim.target_x, 2) + " " +
                 ::godot::String::num(aim.target_y, 2) + " " + ::godot::String::num(aim.target_z, 2) + " status " +
                 ::godot::String::num_int64(viewed));
            // a new focus shows the soil of its patch: the material changes, no vertex does (operator order
            // 2026-11-25); a ground whose places change comes through the terrain generation above
            shade_plant_ground(scene_state_.scene_, static_cast<float>(start_.ground.step_m), ground_material());
            scene_state_.scene_focus_ = focus;
        }
    }
    // soil water and condition to the materials (03.2), every frame as the records carry them: the
    // ground takes the focused patch's soil water, each plant's leaves the condition of its patch
    const std::unordered_map<uint32_t, PlantStand> stands = plant_stands(patches);
    const auto ground = focused == nullptr ? stands.end() : stands.find(focused->object_id);
    mark_plant_stands(scene_state_.scene_, stands, ground == stands.end() ? PlantStand{} : ground->second);
    // body or view card by the level ase-render-data graded each plant to, every frame (flora.lod.v1,
    // PLAN_ASE_VIVARIUM_PHASE_09_TREEGEN T.10, usecase:101657 grade plants by picture height)
    show_plant_levels(scene_state_.scene_, resources_.get_lods(), resources_.get_cnpys());
    // an overcast sky turns the sky grey and dims the light (PLAN_ASE_VIVARIUM_PHASE_06_HUD row N01): SkyOvercast
    // derives the shade from the sky frame's kind of weather and the sun's height. The frame carries a kind only
    // while the sky port's colours carry no tint of it (the bridge's weather, N0449); the weather of
    // sky.weather.v1 is already in them through ase-pl-sky, so the sky is tinted exactly once (D2280). The sky's
    // own colours stand from the first frame the configuration is loaded in (SkyOvercast is bound by load_hud),
    // not only once the HUD stands: before that the frame carries no kind, so the sky shows the mockup's colours
    // by the sun's height under an open sky, never the depth fog's grey of the sky port as its horizon
    //
    // the mockup's HOR, where its ridges stand and its ground rows begin (m.html 358): in the 3D scene the ground
    // ends at the far edge of the start square, so the ridges stand on that edge and the ground's rows count from it.
    // It is found first, since the fog's reach there decides how much of the fog colour the sky's horizon takes
    ::godot::Vector3 ground_edge;
    const bool edged = plant_ground_far_edge(scene_state_.scene_, start_.ground.x, start_.ground.z, 2.0 * start_.ground.half_m,
                                             ground_edge);
    SkyOvercastShade overcast;
    if (configured_) {
        const VivariumSkyView& sky = resources_.get_sky();
        hud_state_.hud_now_.sky.sun_y = sky.sun_y;
        // the fog record is the colour of the depth fog over the ground: the sky's horizon takes it only by the
        // share the fog reaches at the square's far edge, so the sky is grey in a fog phase and nowhere else
        hud_state_.hud_now_.sky.fog = ::godot::Color(static_cast<float>(sky.fog_r), static_cast<float>(sky.fog_g),
                                          static_cast<float>(sky.fog_b));
        hud_state_.hud_now_.sky.fog_share = edged ? plant_fog_reach(scene_state_.scene_, sky, ground_edge) : 0.0;
        // the halo around the sun is measured in mockup units (row N03): the frame's pixels per unit size it
        hud_state_.hud_now_.sky.frame_pixels = hud_state_.hud_frame_.get_scale().y;
        hud_state_.hud_.overcast().shade(hud_state_.hud_now_.sky, overcast);
    }
    light_plant_scene(scene_state_.scene_, resources_.get_sky(), overcast, edged ? &ground_edge : nullptr);
    // the two ridges of hills on the horizon (row N05, m.html drawSky 422 to 424): the horizon's colour as the sky
    // shader draws it, the land's light (SkyOvercast::land_light over the sun's height and the overcast dimming) and
    // the start relief of the landscape (the start file's ground height scale), in the HUD frame's units. The ridges are the far scenery: the RELEVO debug chip
    // reshapes the square under the camera and never the horizon. Before the HUD stands the shade shows no ridges
    HorizonRidgeShade ridge;
    if (hud_live()) {
        HorizonRidgeFrame horizon;
        horizon.horizon = overcast.sky_horizon.lerp(overcast.horizon, overcast.mix);
        horizon.land_light = hud_state_.hud_.overcast().land_light(resources_.get_sky().sun_y, overcast.light);
        horizon.relief = start_.ground.height_scale_m;
        horizon.frame_pixels = hud_state_.hud_frame_.get_scale().y;
        horizon.frame_origin_x = hud_state_.hud_frame_.get_origin().x;
        hud_state_.hud_ridge_.shade(horizon, ridge);
    }
    light_plant_horizon_ridge(scene_state_.scene_, ridge, edged ? &ground_edge : nullptr);
    // the ground in the colour of its season (row N06, m.html groundCol): the clock's season where flora.day.v1
    // names it, else the mockup's (hud_bridge_clock_season, N0460), the frame's kind of weather for the snow and the
    // same horizon colour the ridges take. Before the HUD stands the shade leaves the cover as its soils paint it
    GroundSeasonShade ground_shade;
    if (hud_live()) {
        const VivariumClockView& clock = resources_.get_clock();
        GroundSeasonFrame season;
        season.season = static_cast<int32_t>(ase::math::floor(
            static_cast<float>(clock.day_known ? clock.season : hud_state_.hud_bridge_clock_.season)));
        season.weather = hud_state_.hud_now_.sky.cover;
        season.horizon = overcast.sky_horizon.lerp(overcast.horizon, overcast.mix);
        season.frame_top = hud_state_.hud_frame_.get_origin().y;
        season.frame_pixels = hud_state_.hud_frame_.get_scale().y;
        std::string failed;
        if (!hud_state_.hud_ground_season_.shade(season, ground_shade, failed)) {
            fail_hud("ground season " + failed);
        }
    }
    light_plant_ground_season(scene_state_.scene_, ground_shade, edged ? &ground_edge : nullptr);
    // the leaf in the colour of its season (register B0278, m.html leafCol 486): the same season the ground takes, and
    // the olive a leaf turns toward while its stand wilts; the shader lays the olive only where the leaves' instance
    // uniform condition names a wilting stand. Before the HUD stands the shade leaves the leaf as its material paints it
    LeafSeasonShade leaf_shade;
    if (hud_live()) {
        const LeafSeasonFrame leaf = LeafSeason::frame_of(resources_.get_clock(), hud_state_.hud_bridge_clock_);
        std::string failed;
        if (!hud_state_.hud_leaf_season_.shade(leaf, leaf_shade, failed)) {
            fail_hud("leaf season " + failed);
        }
    }
    light_plant_leaf_season(leaf_shade);
    // the brook with the sky it reflects and the strokes of its current (row N07, m.html drawWater 429 to 433): the
    // horizon's and the sky's colours as the sky shader draws them under the overcast, the HUD frame's pixels per
    // mockup unit for the strokes' width and the first stream ase-hydro carries for their course. Before the HUD
    // stands, or while no stream is carried, the shade leaves the water as its own colours paint it
    BrookReflectionShade brook_shade;
    if (hud_live() && !resources_.get_streams().empty()) {
        BrookReflectionFrame brook;
        brook.horizon = overcast.sky_horizon.lerp(overcast.horizon, overcast.mix);
        brook.above = overcast.sky_zenith.lerp(overcast.zenith, overcast.mix);
        brook.frame_pixels = hud_state_.hud_frame_.get_scale().y;
        brook.stream = &resources_.get_streams().front();
        std::string failed;
        if (!hud_state_.hud_brook_reflection_.shade(brook, brook_shade, failed)) {
            fail_hud("brook reflection " + failed);
        }
    }
    light_plant_brook_reflection(brook_shade);
    // THE LINE DESCRIBES THE FRAME AS IT IS DRAWN (register B0165). It stands after the camera was aimed
    // and after light_plant_scene laid the starfield and the moons of this frame's sky port; written
    // before them, it counted the sky of the frame before.
    // An event of the clock: a new game hour of the day. The ground and organ lines come with a rebuild
    // only, so without this line the scene of noon and of the night stood in no line at all (run
    // 20261028-phase03-v52: `day`, `night picture` and `scene` found no line after the first second).
    const VivariumClockView& clock = resources_.get_clock();
    if (clock.known && std::isfinite(clock.hour)) {
        const int64_t hour = static_cast<int64_t>(ase::math::floor(static_cast<float>(clock.hour)));
        if (hour != scene_state_.scene_hour_) {
            scene_state_.scene_hour_ = hour;
            note("scene hour " + scene_counts(resources_, scene_state_.scene_) + " " + measure(GODOT_NO_PLACE));
        }
    }
    // An event of the sky port: a new star set. It arrives within an hour as often as at its start, and
    // a night whose stars came after the hour line otherwise stood in no line with its stars.
    const uint64_t stars = resources_.get_sky().star_generation;
    if (stars != scene_state_.scene_stars_) {
        scene_state_.scene_stars_ = stars;
        note("scene sky " + scene_counts(resources_, scene_state_.scene_) + " " + measure(GODOT_NO_PLACE));
    }
    // the seeds every frame (register N0173): ase-physics moves a flying seed in every kinetic step, the seed
    // port carries where it is in the frame of the stem foot, and the view places it at the stem base of its
    // plant plus that place without moving it. Its height is the one ase-physics holds (D2312): the body's ground
    // contact measures the terrain sample, over the levelled disc too, so a dug hole takes it down (D2315), and the
    // view never reads a ground height of its own for it
    fill_plant_seeds(scene_state_.scene_, resources_, scene_state_.scene_origins_, scene_state_.scene_look_);
    // the fruit body of every cap patch at its stem base, scaled to the cap radius of its individual (usecase:101362
    // scale the organ templates), each by the body of its species. LAID ANEW ONLY WHEN SOMETHING IT STANDS ON MOVED
    // (B1754, perf on VM100 v00.125.11.06261: laid in every frame, fill_plant_caps held 10.25 percent of the main
    // thread's samples, 36.2 percent of them in operator new): a new cap generation, a moved stem base or new templates
    const uint64_t caps = resources_.cap_generation();
    if (caps != scene_state_.scene_caps_ || stood_moved || templates != scene_state_.scene_cap_templates_) {
        scene_state_.scene_caps_ = caps;
        scene_state_.scene_cap_templates_ = templates;
        fill_plant_caps(scene_state_.scene_, resources_, scene_state_.scene_origins_, resources_.get_caps(), start_.patches);
    }
}

::godot::Ref<::godot::Material> VivariumView::ground_material() const {
    // The ground of the focused patch (03.2): the material of the role its soil code names, bound once
    // (bind_plant_look); a place without a record, or with a soil code the view does not know, shows
    // bare soil - it names no role to bind. The focus is the camera's (godot_patch_focus.hpp).
    const uint32_t focus = patch_focus_place(selected_place_, start_.patches.front().place);
    const VivariumPatchView* patch = resources_.get_patch_at(focus);
    if (patch == nullptr || patch->soil >= GODOT_SOIL_COUNT) {
        return scene_state_.scene_look_.soil;
    }
    return scene_state_.scene_look_.ground[patch->soil];
}

void VivariumView::fill_ground() {
    // The state of the ground the shader paints (GODOT_GROUND_SHADER_FILE): the levelling tiles of every patch whose
    // record carries its levelled height - a patch not levelled yet marks nothing - and the bed of every
    // brook of the start configuration and of every bed the player laid (godot_vivarium_bed.cpp); the grid
    // at the distance of two height samples.
    // Every levelled area is laid on whole levelling tiles (push_tile_blocks, T.24 point 8): the tile edge comes with
    // the skin record of the window store; before it came nothing is marked.
    const GodotGrndRstResourceManager& skin = resources_.get_ground_raster();
    const float tile_m = skin.get_tile_m();
    std::vector<PlantGroundBlock> discs;
    for (const VivariumPatchSpec& spec : start_.patches) {
        const VivariumPatchView* patch = resources_.get_patch_at(spec.place);
        if (patch == nullptr || !std::isfinite(patch->x) || !std::isfinite(patch->y) || !std::isfinite(patch->z)) {
            continue;
        }
        push_tile_blocks(static_cast<float>(patch->x), static_cast<float>(patch->z), static_cast<float>(spec.half_m),
                         static_cast<float>(patch->y), tile_m, discs);
    }
    // an area the player levelled stands at the height of the ground at its centre, read from the window store of
    // the skin (T.7b point 5); no ground there yet marks nothing
    const auto chunk_m = static_cast<double>(skin.get_chunk_m());
    for (const PlantGroundBlock& flat : scene_state_.player_flats_) {
        double ground = 0.0;
        if (skin.get_height(static_cast<double>(flat.x), static_cast<double>(flat.z), chunk_m, ground)) {
            push_tile_blocks(flat.x, flat.z, flat.half,static_cast<float>(ground), tile_m, discs);
        }
    }
    std::vector<PlantGroundBed> beds;
    for (const std::vector<VivariumBrookSpec>* laid : {&start_.brooks, &scene_state_.player_beds_}) {
        for (const VivariumBrookSpec& brook : *laid) {
            beds.push_back(PlantGroundBed{static_cast<float>(brook.x), static_cast<float>(brook.z),
                                          static_cast<float>(brook.end_x), static_cast<float>(brook.end_z),
                                          static_cast<float>(brook.half_m)});
        }
    }
    // the ground per block (T.28 point 3): a change of shape lays anew only the blocks it reaches, a change of
    // height alone is written into the blocks in place (P0690)
    fill_plant_ground_blocks(scene_state_.scene_, resources_.get_terrain(), resources_.get_ground_cells(), discs, beds,
                             static_cast<float>(start_.ground.step_m), ground_material(), scene_state_.ground_blocks_,
                             scene_state_.ground_write_, scene_state_.ground_write_usec_);
    // the ground state the skin marks every frame on the heights of its window store (follow_ground_skin)
    scene_state_.ground_discs_ = discs;
    scene_state_.ground_beds_ = beds;
}

}  // namespace ase::adp::godot
