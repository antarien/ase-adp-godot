#pragma once

/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW HUD PLACES: THE BROOK
 *
 * @file        godot_vivarium_hud_place_brook.hpp
 * @brief       The point of the first brook's bed a tap in the mode water lands in, for the place lines
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD 06.11: VivariumView::note_hud_places (godot_vivarium_hud_place.cpp)
 *              names every place the window acceptance taps; in the mode water one of them is the brook (`brook`),
 *              the point a tap on the ground asks brookTap at (ACT_GROUND sends ASK_BROOK there). Finding that
 *              point is a search of its own: every pixel of a candidate column is resolved as a tap is, by the
 *              ray of the camera through it over the ground skin (pick_raster, PLAN_ASE_VIVARIUM_PHASE_11_TERR
 *              T.7b point 5), so it stands here, beside the lines that name it. The view passes what it reads (the
 *              ground, the anchor, the frame, the eye, the drawn line, the first stream, the window store of the
 *              skin, the figure's controls); the function reads nothing else and writes only its outputs.
 *              A TAP IS ANSWERED BY THE FIGURE BEFORE THE HUD: VivariumView::figure_input keeps the release on the
 *              switch cam.mode, the open comb, the figure's reach and its arc, and the HUD never sees it; so a pixel
 *              the figure claims is no landing pixel (register B1098, run rsm_20261130-005916: the place 245,717 lay
 *              in the reach of the figure standing at the brook, and no draw was asked).
 *              A TAP ON THE RACK'S BODY IS THE RACK'S: VivariumHud::hit answers a press whose ray meets the body of
 *              the tool rack with the rack before the ground (rack_struck), so such a pixel is no landing pixel either
 *              (register B1619, run rsm_e2e_1202g: the place 65,882 lay on the rack standing at the brook, the tap
 *              turned the HUD to rack and no draw was asked).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    carrier N0448, B1098, B1619
 * @created     2026-11-25
 * @modified    2026-12-02
 * @version     00.00.41.00042 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_stream_view.hpp>
#include <ase/adp/godot/godot_hud_ui_anchor.hpp>
#include <ase/adp/godot/godot_hud_ui_ground.hpp>
#include <ase/adp/godot/godot_vivarium_figure_controls.hpp>
#include <ase/adp/godot/ground/godot_grnd_rst_resource_manager.hpp>

#include <godot_cpp/classes/camera3d.hpp>
#include <godot_cpp/classes/node3d.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/transform3d.hpp>

#include <string>
#include <vector>

namespace ase::adp::godot {

/** The place a tap fills the can at in the brook `stream` drawn as `line`: true with the tapped pixel in `tap`
 *  (mockup units, a rect of no size) and " pick=x,z run=n/m half=h" in `detail`; false where the brook's ends do not
 *  stand on the ground (both outputs empty) or where its column lands no pixel in the bed (the column in `unplaced`).
 *  `eye` is the camera's global transform of this frame, `skin` the window store of the ground skin a tap is picked
 *  on. `surface_left` and `surface_right` are the columns of the drawn surface in mockup units: the line keeps its
 *  whole length where none of it lies over the surface (SignMarker::lay_brook), so it alone never bounds a tap.
 *  `figure` are the controls of the led figure: while it stands, a pixel its switch, open comb, reach or arc takes is
 *  never chosen, as figure_input answers that tap before the HUD. `scene` and `camera` are the view's scene and
 *  camera: while `rack_bodied` (the rack stands as a body in the scene), a pixel whose ray meets the rack's body
 *  (rack_struck) is never chosen, as VivariumHud::hit answers that press with the rack before the ground. */
bool brook_place(const UiGround& ground, const UiAnchor& anchor, const ::godot::Transform2D& frame,
                 const ::godot::Transform3D& eye, const ::godot::PackedVector2Array& line, float surface_left,
                 float surface_right, const VivariumStreamView& stream, const GodotGrndRstResourceManager& skin,
                 const VivariumFigureControls& figure, ::godot::Node3D* scene, const ::godot::Camera3D* camera,
                 bool rack_bodied, ::godot::Rect2& tap, std::string& detail, std::string& unplaced);

}  // namespace ase::adp::godot
