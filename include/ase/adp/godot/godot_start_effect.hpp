#pragma once

/**
 * ASE GODOT ADAPTER - START EFFECT
 *
 * @file        godot_start_effect.hpp
 * @brief       StartEffect: one shader laid over a part of a picture of the start screen
 * @description PLAN_ASE_VIVARIUM_PREP_LOADER rows 12.7, 12.8 and 13.8. The pictures of the start screen move: the sun
 *              falls into the dome, the fire burns. Godot binds a material to a canvas item, never to a single draw
 *              command, so each effect has an item of its own under the screen's item, as UiShade has for the HUD. The
 *              shader reads the picture as its texture: lay() gives the part of it in the picture's own pixels.
 *
 *              An item keeps its shapes while its parent is drawn anew: the view clears every effect at the start
 *              of each frame, and only the start screen lays one again.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    render/pipeline/stage
 * @usecase     usecase:101019 - start the client window
 * @actor       Vivarium Steward (VIVARIUSTE)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <godot_cpp/classes/canvas_item.hpp>
#include <godot_cpp/classes/ref.hpp>
#include <godot_cpp/classes/shader_material.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/rid.hpp>
#include <godot_cpp/variant/transform2d.hpp>
#include <godot_cpp/variant/variant.hpp>

namespace ase::adp::godot {

constexpr const char* GODOT_START_FIRE_SHADER = "res://shaders/sha/start_camp_fire.gdshader";  // the fire beside the sleeper
constexpr const char* GODOT_START_RAYS_SHADER = "res://shaders/sha/start_sun_rays.gdshader";   // the sun in the dome

/** One shader over a part of a picture. */
class StartEffect {
public:
    StartEffect() = default;
    ~StartEffect();
    StartEffect(const StartEffect&) = delete;
    StartEffect& operator=(const StartEffect&) = delete;

    /** Loads the shader in the file `path`; a file that does not load is named in the log and the effect draws nothing. */
    void bind(const char* path);

    /** Sets the uniform `name` of the shader. */
    void set(const char* name, const ::godot::Variant& value);

    /** Lays the effect over `part` of `picture`, whose pixels `frame` carries onto `canvas`. */
    void lay(::godot::CanvasItem& canvas, const ::godot::Transform2D& frame,
             const ::godot::Ref<::godot::Texture2D>& picture, const ::godot::Rect2& part);

    /** Takes the effect off the canvas. */
    void clear();

private:
    ::godot::Ref<::godot::ShaderMaterial> material_;  // null before bind and where the shader did not load
    ::godot::RID                          item_;      // made at the first lay
    ::godot::RID                          parent_;    // the canvas item it hangs under
};

}  // namespace ase::adp::godot
