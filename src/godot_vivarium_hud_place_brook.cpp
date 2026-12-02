/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES: THE BROOK
 *
 * @file        godot_vivarium_hud_place_brook.cpp
 * @brief       The point of the first brook's bed a tap in the mode water lands in, for the place lines
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD 06.11: the search behind the place line `brook` of
 *              VivariumView::note_hud_places (godot_vivarium_hud_place.cpp), taken out of it as a unit of its own.
 *
 *              THE MIDDLE OF THE DRAWN LINE IS NO POINT OF THE BED. The line joins the ground under the brook's two
 *              ends, and the bed between them is cut below both; the camera's ray through that middle meets the
 *              ground beside the brook (run 20261113-v12-brook: "the tap lies 3.750000 m from brook", reach 1.6 m).
 *              So the middle is carried back to its share of the world's line - the screen share s over the ends'
 *              depths wa and wb is the world share s * wa / (wb * (1 - s) + s * wa) - and the ground there is
 *              placed again, the bed the brook runs in. A brook column without a landing pixel: no place line (the
 *              set's count names place lines only, and the acceptance takes exactly that many), but part of the
 *              set's change, so it is written once on its change.
 *
 *              THE SHARE IS THE FIRST CANDIDATE, NOT THE ONLY ONE. Where the near bank hides the water, the drawn
 *              line is a chord over the hidden stretch, and the point its middle carries back to can lie beside
 *              the window: run rsm_20261129-110448 placed the brook at x=-744 with no width, pick 26.25,22.25,
 *              and the tap of the pour landed nowhere (register B1048). So the stations of the bed at steps of its
 *              half width follow the share, the one nearest the middle of the line first, and only a station whose
 *              water face lies within the drawn span of the line is searched.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448, B1048, B1098, B1619
 * @created     2026-11-25
 * @modified    2026-12-02
 * @version     00.02.24.00125 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_hud_place_brook.hpp>
#include <ase/adp/godot/godot_figure_hand.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_pick.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/math/math.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

bool brook_place(const UiGround& ground, const UiAnchor& anchor, const ::godot::Transform2D& frame,
                 const ::godot::Transform3D& eye, const ::godot::PackedVector2Array& line, float surface_left,
                 float surface_right, const VivariumStreamView& stream, const GodotGrndRstResourceManager& skin,
                 const VivariumFigureControls& figure, ::godot::Node3D* scene, const ::godot::Camera3D* camera,
                 bool rack_bodied, ::godot::Rect2& tap, std::string& detail, std::string& unplaced) {
    detail.clear();
    unplaced.clear();
    // THE FIGURE ANSWERS ITS TAPS BEFORE THE HUD. VivariumView::figure_input keeps a release on the switch cam.mode,
    // on the comb while the focus is open, on the figure's reach and on its arc, in the same order, and the HUD's
    // release never comes: run rsm_20261130-005916 placed the brook at 245,717 inside the reach of the figure that
    // stood at the brook (121,507 w=255), the tap opened the figure's focus and no draw was asked (register B1098).
    // So a pixel the figure claims lands nowhere for the HUD and is never chosen.
    const auto claimed = [&figure](const ::godot::Vector2& point) {
        return figure.led_known &&
               (figure.cam_switch.hit(point) || (figure.focus_open && figure.focus.hit_comb(point)) ||
                figure.focus.hit_figure(point) || figure.turn.hit(point));
    };
    const ::godot::Vector2 middle = (line[0] + line[line.size() - 1]) * GODOT_HALF;
    double head_y = 0.0;
    double tail_y = 0.0;
    ::godot::Vector2 head;
    ::godot::Vector2 tail;
    if (!(ground.height(stream.x, stream.z, head_y) && ground.height(stream.end_x, stream.end_z, tail_y) &&
          ground.surface(anchor, stream.x, stream.z, 0.0, head) &&
          ground.surface(anchor, stream.end_x, stream.end_z, 0.0, tail) && head != tail)) {
        return false;
    }
    const float wa = -eye.xform_inv(::godot::Vector3(static_cast<float>(stream.x), static_cast<float>(head_y),
                                                     static_cast<float>(stream.z))).z;
    const float wb = -eye.xform_inv(::godot::Vector3(static_cast<float>(stream.end_x), static_cast<float>(tail_y),
                                                     static_cast<float>(stream.end_z))).z;
    const ::godot::Vector2 run = tail - head;
    const float seen = (middle - head).dot(run) / run.length_squared();
    const float share = seen * wa / (wb * (1.0f - seen) + seen * wa);
    const double at_x = stream.x + (stream.end_x - stream.x) * share;
    const double at_z = stream.z + (stream.end_z - stream.z) * share;
    // THE PLACE IS WHERE A TAP LANDS IN THE BED, NOT WHERE THE BED LIES. A tap is resolved by pick_ground,
    // the first place the ray of the finger meets the ground skin (T.7b point 5), and the floor of a bed cut
    // below the near bank can lie behind that bank on the same pixels: run 20261113-v12c-brook placed the floor at y=765, the
    // bank lay there, the tap found 16,18.125, 3.375 m short of the line. So the water's face (lift depth_m,
    // the surface terrain_kit draws the brook at, what the eye sees as water) is tried first and then the
    // floor, and a candidate stands only when pick_ground carries its own point back into the bed, within
    // half_m of the brook's line; the pick and its distance stand in the line, so a miss names itself.
    // A TAP LANDS ON A WHOLE PIXEL. At the float point of the floor pick_ground found the bed (run
    // 20261113-v12d-brook: pick=16,21.5 off=0), at the pixel the line names, 359,765, the bank (16,18.125):
    // under a grazing eye the floor and the near bank project less than a pixel apart. So the place is
    // chosen from the column of whole pixels through the water's face, from the ground half_m before the
    // line to the ground half_m behind it (the drawn width of the brook), each pixel resolved as a tap is
    // (the first place the ray through the middle of the pixel meets the ground skin), and it is the middle of
    // the longest run of pixels that land within half_m of the line, the pixel with the widest margin
    // either way. `run=` names the margin, and a column without a landing pixel names itself in the set
    // (`brook none`).
    const float run_x = static_cast<float>(stream.end_x - stream.x);
    const float run_z = static_cast<float>(stream.end_z - stream.z);
    const float span = run_x * run_x + run_z * run_z;
    if (!(span > 0.0f) || !(stream.half_m > 0.0)) {
        return false;
    }
    const float length = ase::math::sqrt(span);
    const double across = stream.half_m / static_cast<double>(length);

    // A pixel of the canvas back into mockup units, where UiAnchor::ray takes the point a tap lands at.
    const ::godot::Transform2D back = frame.affine_inverse();

    // The drawn span of the line in mockup units: follow_brook cuts the line to the columns of the drawn surface,
    // so its least and greatest x bound what the window shows of the brook.
    float span_left = line[0].x;
    float span_right = line[0].x;
    for (int64_t at = 1; at < line.size(); ++at) {
        span_left = ase::math::min(span_left, line[at].x);
        span_right = ase::math::max(span_right, line[at].x);
    }
    // THE LINE IS NO BOUND WHERE IT LIES BESIDE THE SURFACE. SignMarker::lay_brook keeps the whole line when none of
    // it lies over the surface, so its span can lie wholly outside the window: run rsm_20261129-121733 drew the
    // points -459..-280 beside the columns 0..360, and the share's face was tapped at x=-744, where no finger lands
    // and no draw is asked (register B1048). So the span is cut to the surface's columns as well.
    span_left = ase::math::max(span_left, surface_left);
    span_right = ase::math::min(span_right, surface_right);

    // The candidates: the point the share carried back first, then every station of the bed at steps of its half
    // width, from the head to the tail.
    const auto stations = static_cast<size_t>(ase::math::ceil(length / static_cast<float>(stream.half_m)));
    std::vector<double> candidate_x;
    std::vector<double> candidate_z;
    candidate_x.reserve(stations + 2);
    candidate_z.reserve(stations + 2);
    candidate_x.push_back(at_x);
    candidate_z.push_back(at_z);
    for (size_t station = 0; station <= stations; ++station) {
        const double along = static_cast<double>(station) / static_cast<double>(stations);
        candidate_x.push_back(stream.x + (stream.end_x - stream.x) * along);
        candidate_z.push_back(stream.z + (stream.end_z - stream.z) * along);
    }
    // The face of each candidate in mockup units and its distance to the middle of the line; a candidate whose face
    // is not placed or lies beside the drawn span is never searched (distance below zero).
    std::vector<float> distance(candidate_x.size(), -1.0f);
    for (size_t candidate = 0; candidate < candidate_x.size(); ++candidate) {
        ::godot::Vector2 face;
        if (ground.surface(anchor, candidate_x[candidate], candidate_z[candidate], stream.depth_m, face) &&
            face.x >= span_left && face.x <= span_right) {
            distance[candidate] = candidate == 0 ? 0.0f : ase::math::abs(face.x - middle.x);
        }
    }

    std::vector<bool> tried(candidate_x.size(), false);
    for (size_t round = 0; round < candidate_x.size(); ++round) {
        // the nearest candidate not yet tried; the share keeps distance 0 and goes first
        size_t chosen = candidate_x.size();
        for (size_t candidate = 0; candidate < candidate_x.size(); ++candidate) {
            if (!tried[candidate] && !(distance[candidate] < 0.0f) &&
                (chosen == candidate_x.size() || distance[candidate] < distance[chosen])) {
                chosen = candidate;
            }
        }
        if (chosen == candidate_x.size()) {
            break;
        }
        tried[chosen] = true;
        const double point_x = candidate_x[chosen];
        const double point_z = candidate_z[chosen];
        ::godot::Vector2 face;
        ::godot::Vector2 before;
        ::godot::Vector2 behind;
        if (!(ground.surface(anchor, point_x, point_z, stream.depth_m, face) &&
              ground.surface(anchor, point_x - run_z * across, point_z + run_x * across, 0.0, before) &&
              ground.surface(anchor, point_x + run_z * across, point_z - run_x * across, 0.0, behind))) {
            continue;
        }
        const ::godot::Vector2 seen_face = frame.xform(face);
        const float seen_before = frame.xform(before).y;
        const float seen_behind = frame.xform(behind).y;
        const float column_x = ase::math::floor(seen_face.x + GODOT_HALF);
        const float top = ase::math::floor(ase::math::min(seen_face.y, ase::math::min(seen_before, seen_behind)));
        const float foot = ase::math::ceil(ase::math::max(seen_face.y, ase::math::max(seen_before, seen_behind)));
        const size_t count = static_cast<size_t>(foot - top) + 1;
        std::vector<bool> picked(count, false);
        std::vector<float> best_x(count, 0.0f);
        std::vector<float> best_z(count, 0.0f);
        for (size_t k = 0; k < count; ++k) {
            // the middle of the pixel, where the tap rect below lands, through the camera onto the ground skin
            const ::godot::Vector2 pixel(column_x + GODOT_HALF, top + static_cast<float>(k) + GODOT_HALF);
            if (claimed(back.xform(pixel))) {
                continue;  // the figure's switch, comb, reach or arc: figure_input keeps this tap
            }
            // THE RACK'S BODY TAKES ITS PRESS BEFORE THE GROUND (B1619): VivariumHud::hit turns a press whose ray
            // meets the rack's body to the rack (godot_hud_compose_hit.cpp, rack_struck), and run rsm_e2e_1202g placed
            // the brook at 65,882 on the rack standing at the bank: the tap answered `hud tap act=rack`, no draw.
            if (rack_bodied && rack_struck(scene, camera, pixel)) {
                continue;
            }
            ::godot::Vector3 from;
            ::godot::Vector3 along;
            GodotGrndRstRay ray;
            if (!anchor.ray(back.xform(pixel), from, along, ray.reach_m)) {
                continue;
            }
            ray.origin_x = from.x;
            ray.origin_y = from.y;
            ray.origin_z = from.z;
            ray.toward_x = along.x;
            ray.toward_y = along.y;
            ray.toward_z = along.z;
            GodotGrndRstHit hit;
            if (pick_raster(skin, ray, hit)) {
                picked[k] = true;
                best_x[k] = static_cast<float>(hit.x);
                best_z[k] = static_cast<float>(hit.z);
            }
        }
        size_t run_from = 0;
        size_t run_length = 0;
        size_t open_from = 0;
        size_t open_length = 0;
        for (size_t k = 0; k < count; ++k) {
            bool lands = false;
            if (picked[k]) {
                const float along = ase::math::min(
                    1.0f, ase::math::max(0.0f, ((best_x[k] - static_cast<float>(stream.x)) * run_x +
                                                (best_z[k] - static_cast<float>(stream.z)) * run_z) / span));
                const float off_x = best_x[k] - (static_cast<float>(stream.x) + run_x * along);
                const float off_z = best_z[k] - (static_cast<float>(stream.z) + run_z * along);
                lands = static_cast<double>(ase::math::sqrt(off_x * off_x + off_z * off_z)) <= stream.half_m;
            }
            open_from = lands && open_length == 0 ? k : open_from;
            open_length = lands ? open_length + 1 : 0;
            if (open_length > run_length) {
                run_from = open_from;
                run_length = open_length;
            }
        }
        if (run_length == 0) {
            unplaced = "debug brook none column x=" + std::to_string(static_cast<int64_t>(column_x)) +
                       " y=" + std::to_string(static_cast<int64_t>(top)) + ".." +
                       std::to_string(static_cast<int64_t>(foot)) + " lands no pixel within half=" +
                       std::to_string(stream.half_m) + " of the brook";
            continue;
        }
        const size_t middle_k = run_from + run_length / 2;
        // place_line cuts toward zero, so the rect stands half a pixel inside the tapped one and the round trip
        // through the frame's inverse cannot fall to the pixel before it.
        const ::godot::Vector2 pixel(column_x + GODOT_HALF, top + static_cast<float>(middle_k) + GODOT_HALF);
        tap = ::godot::Rect2(back.xform(pixel), ::godot::Vector2());
        unplaced.clear();
        detail = " pick=" + std::to_string(best_x[middle_k]) + "," + std::to_string(best_z[middle_k]) +
                 " run=" + std::to_string(run_length) + "/" + std::to_string(count) +
                 " half=" + std::to_string(stream.half_m) + " candidate=" + std::to_string(chosen) + "/" +
                 std::to_string(candidate_x.size());
        return true;
    }
    if (unplaced.empty()) {
        unplaced = "debug brook none: no station of the bed shows its face within the drawn span x=" +
                   std::to_string(static_cast<int64_t>(span_left)) + ".." +
                   std::to_string(static_cast<int64_t>(span_right));
    }
    return false;
}

}  // namespace ase::adp::godot
