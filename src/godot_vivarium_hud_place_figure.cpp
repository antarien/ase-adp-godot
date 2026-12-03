/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES: THE FIGURE AND THE WORLD-ANCHORED MARKS
 *
 * @file        godot_vivarium_hud_place_figure.cpp
 * @brief       figure_place_lines: the place lines of the figure's controls, the rest pictogram and the world marks
 * @description PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07-G and EXT_2 T10, see godot_vivarium_hud_place_figure.hpp; cut from
 *              VivariumView::note_hud_places (godot_vivarium_hud_place.cpp), which calls it after the focus ring.
 *              The world-anchored places are cut at the drawn surface (register F1720).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448
 * @created     2026-12-03
 * @modified    2026-12-03
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_hud_place_figure.hpp>
#include <ase/adp/godot/godot_hud_compose_place.hpp>
#include <ase/adp/godot/godot_vivarium_hud_place_line.hpp>
#include <ase/adp/godot/godot_vivarium_hud_place_set.hpp>

#include <cstddef>
#include <cstdint>

namespace ase::adp::godot {

namespace {

/** Whether a world-anchored place can be reached on the drawn surface (place_on_surface, F1720). */
bool on_surface(const ::godot::Rect2& surface, const ::godot::Rect2& place) {
    return place_on_surface(surface.position.x, surface.position.y, surface.size.x, surface.size.y, place.position.x,
                            place.position.y, place.size.x, place.size.y);
}

}  // namespace

void figure_place_lines(const VivariumHud& hud, const VivariumFigureControls& figure, bool figure_view_shown,
                        const ::godot::Rect2& surface, const ::godot::Transform2D& frame,
                        std::vector<std::string>& lines) {
    const std::string none;
    // T10 THE WORLD-ANCHORED MARKS (EXT_2 rows 16, 13f, 133): every box of the fire's card (`firecard index=<n>`,
    // none without a tap on the fire) and every water mark (`watermark index=<n>`), so the acceptance judges at the
    // drawn marks that the card stays shut at rest and every mark keeps the free area. They follow the camera every
    // frame: one wholly outside the drawn surface gets no line, so the set names it gone once when it leaves the
    // surface and came once when it enters it again (F1720: 2058 of 2411 told watermark lines lay outside the window
    // in the run of 2026-12-03 12:22 to 12:32, data/probes/runs/place_moves_f1720_1203.txt).
    std::vector<::godot::Rect2> fire_card;
    std::vector<::godot::Rect2> water_marks;
    VivariumHudPlaces::world_marks(hud, fire_card, water_marks);
    for (size_t index = 0; index < fire_card.size(); ++index) {
        if (on_surface(surface, fire_card[index])) {
            lines.push_back(place_line("firecard", static_cast<uint32_t>(index), none, frame, fire_card[index]));
        }
    }
    for (size_t index = 0; index < water_marks.size(); ++index) {
        if (on_surface(surface, water_marks[index])) {
            lines.push_back(place_line("watermark", static_cast<uint32_t>(index), none, frame, water_marks[index]));
        }
    }
    // The figure (PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07-G), in the mockup's units of the same frame: cam.mode in every
    // camera (`cam_mode`); while the player camera stands the left half a finger takes the stick in (`stick`) and
    // the right half a drag turns the camera in (`orbit`), since the fixed view takes neither; while the seat's
    // figure stands the square round its reach (`figure`), whose middle opens and closes its focus; while that
    // focus is open the square round the comb soul.mode (`soul`), whose middle hands the figure to the AI or back.
    lines.push_back(place_line("cam_mode", UINT32_MAX, none, frame, figure.cam_switch.place()));
    if (figure_view_shown) {
        lines.push_back(place_line("stick", UINT32_MAX, none, frame, figure.stick_zone));
        lines.push_back(place_line("orbit", UINT32_MAX, none, frame, figure.orbit_zone));
    }
    // cam.zoom's rail wherever it was drawn: in the player camera and in the fixed view (EXT_2 row 17)
    if (figure.camera_drawn) {
        lines.push_back(place_line("zoom", UINT32_MAX, none, frame, figure.zoom.place()));
        // List 1.4 row 17c: the near and the far sign at the rail's ends, the "+" and the "−"
        ::godot::Rect2 zoom_ends;
        if (figure.zoom.ends_place(zoom_ends)) {
            lines.push_back(place_line("zoomends", UINT32_MAX, none, frame, zoom_ends));
        }
        // T03 at 17b: the zoom rail's pearl chain, the ink of its pieces and the knob
        std::vector<::godot::Rect2> zoom_lines;
        std::vector<::godot::Rect2> zoom_beads;
        figure.zoom.chain(zoom_lines, zoom_beads);
        for (size_t index = 0; index < zoom_lines.size(); ++index) {
            lines.push_back(place_line("chainline", UINT32_MAX, "zoom_" + std::to_string(index), frame,
                                       zoom_lines[index]));
        }
        for (size_t index = 0; index < zoom_beads.size(); ++index) {
            lines.push_back(place_line("chainbead", UINT32_MAX, "zoom_" + std::to_string(index), frame,
                                       zoom_beads[index]));
        }
    }
    // The figure's reach walks with the figure and the camera: wholly outside the drawn surface it gets no line (F1720:
    // 385 of 2060 told figure lines lay outside the window in the same run)
    ::godot::Rect2 reach;
    if (figure.led_known && figure.focus.reach_place(reach) && on_surface(surface, reach)) {
        lines.push_back(place_line("figure", figure.led, none, frame, reach));
    }
    ::godot::Rect2 comb;
    if (figure.focus_open && figure.focus.comb_place(comb)) {
        lines.push_back(place_line("soul", figure.led, figure.led_self ? "self" : "ai", frame, comb));
    }
    // The rest pictogram over the resting figure (EXT_2 row Z131): a tap here opens its flag, a second closes it; it
    // stands over the figure in the world, so wholly outside the drawn surface it gets no line either.
    ::godot::Rect2 rest;
    bool rest_hidden = true;
    VivariumHudPlaces::rest_place(hud, rest, rest_hidden);
    if (!rest_hidden && on_surface(surface, rest)) {
        lines.push_back(place_line("rest", UINT32_MAX, none, frame, rest));
    }
}

}  // namespace ase::adp::godot
