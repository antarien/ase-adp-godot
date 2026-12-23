/**
 * ASE GODOT ADAPTER - THE LEVELLING RASTER OVER THE GROUND SKIN: ONE CLASS TEXTURE AND ONE NEXT PASS
 *
 * @file        godot_grnd_flat_view.cpp
 * @brief       draw_ground_flat, clear_ground_flat - the class window of the levelling raster as next pass of the skin
 * @description PLAN_ASE_VIVARIUM_PHASE_11_TERR T.25 points 1 and 2. The array is made once the classes of the finest
 *              level came and its side and window match the skin of that level; from then a frame rewrites only the
 *              layers the class store lists as changed. Every frame the clip uniforms of the finest level are taken
 *              over by name onto the material of the levelling raster, and the material is laid as next pass of the
 *              skin material of that level while the view is on: a level the skin made anew carries a new material,
 *              and the pass follows it in the same frame. A class is written as the byte the port carried, the class
 *              of a missing tile as GODOT_GROUND_FLAT_UNKNOWN in the second channel, so the shader leaves it undrawn.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    render/pipeline/stage
 * @design      DSGN_066
 * @usecase     usecase:101339 - show the ground around plant
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-12-01
 * @modified    2026-12-09
 * @version     00.00.01.00007 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/ground/godot_grnd_flat_view.hpp>

#include <ase/adp/godot/godot_hud_ui_theme.hpp>
#include <ase/adp/godot/godot_plant_shader.hpp>
#include <ase/adp/godot/ground_micro/types.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/material.hpp>
#include <godot_cpp/classes/resource_loader.hpp>
#include <godot_cpp/classes/texture2d.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>
#include <godot_cpp/variant/typed_array.hpp>

#include <cstdint>

namespace ase::adp::godot {

namespace {

// The clip uniforms of the finest level of the skin the levelling raster lies on, taken over by name every frame.
constexpr const char* kClipUniforms[] = {
    GODOT_GROUND_CLIP_HEIGHTS,       GODOT_GROUND_CLIP_NORMALS,     GODOT_GROUND_CLIP_HOLES,
    GODOT_GROUND_CLIP_COARSE_HEIGHTS, GODOT_GROUND_CLIP_CELLS,      GODOT_GROUND_CLIP_COARSE_CELLS,
    GODOT_GROUND_CLIP_RATIO,         GODOT_GROUND_CLIP_WINDOW,      GODOT_GROUND_CLIP_COARSE_WINDOW,
    GODOT_GROUND_CLIP_FIRST,         GODOT_GROUND_CLIP_COARSE_FIRST, GODOT_GROUND_CLIP_CHUNK_M,
    GODOT_GROUND_CLIP_MORPH_BAND,    GODOT_GROUND_CLIP_MORPH};

/** The image of one layer of the class store: r the class as its byte, g whether the layer holds classes. */
::godot::Ref<::godot::Image> class_image(const GodotGrndRstResourceManager& flats, uint32_t layer, uint32_t side) {
    const int64_t nodes = static_cast<int64_t>(side) * static_cast<int64_t>(side);
    const float* class_at = flats.get_heights(GODOT_GRND_MIC_LEVEL, layer);
    ::godot::PackedByteArray bytes;
    bytes.resize(nodes * GODOT_GROUND_FLAT_CHANNELS);
    uint8_t* out = bytes.ptrw();
    for (int64_t node = 0; node < nodes; ++node) {
        float value = class_at != nullptr ? ase::math::round(class_at[node]) : 0.0f;
        value = value < 0.0f ? 0.0f : (value > GODOT_GROUND_FLAT_CLASS_MAX ? GODOT_GROUND_FLAT_CLASS_MAX : value);
        out[node * GODOT_GROUND_FLAT_CHANNELS] = static_cast<uint8_t>(value);
        out[node * GODOT_GROUND_FLAT_CHANNELS + 1] = class_at != nullptr ? GODOT_GROUND_FLAT_KNOWN : GODOT_GROUND_FLAT_UNKNOWN;
    }
    const auto edge = static_cast<int32_t>(side);
    return ::godot::Image::create_from_data(edge, edge, false, ::godot::Image::FORMAT_RG8, bytes);
}

/** Make the array of every layer of the window and the material it is bound to; the changes listed so far are taken. */
void make_classes(GodotGrndRstResourceManager& flats, uint32_t side, uint32_t window, GodotGrndFlatState& state) {
    ::godot::TypedArray<::godot::Image> layers;
    for (uint32_t layer = 0u; layer < window * window; ++layer) {
        layers.push_back(class_image(flats, layer, side));
    }
    state.classes.instantiate();
    (void)state.classes->create_from_images(layers);
    uint32_t taken[GODOT_GROUND_CLIP_TAKE_CAPACITY];
    while (flats.take_changed(GODOT_GRND_MIC_LEVEL, taken, GODOT_GROUND_CLIP_TAKE_CAPACITY) > 0u) {
    }
    if (!state.material.is_valid()) {
        state.material.instantiate();
        state.material->set_shader(load_plant_shader(GODOT_GROUND_FLAT_SHADER_FILE));
        // the glyph strip of the height number: without it the uniform stays transparent and no square shows its height
        const ::godot::Ref<::godot::Texture2D> digits =
            ::godot::ResourceLoader::get_singleton()->load(GODOT_GROUND_FLAT_DIGITS_FILE);
        if (digits.is_null()) {
            ::godot::UtilityFunctions::push_error(::godot::String("[") + GODOT_LOG_SOURCE + "] glyph strip " +
                                                  GODOT_GROUND_FLAT_DIGITS_FILE +
                                                  " does not load - the levelling squares show no height");
        } else {
            state.material->set_shader_parameter(GODOT_GROUND_FLAT_DIGITS, digits);
        }
        // the colours of the SSOT; without them the shader would draw its own defaults
        if (!state.coloured) {
            ::godot::UtilityFunctions::push_error(::godot::String("[") + GODOT_LOG_SOURCE +
                                                  "] levelling raster without the colours of the SSOT - "
                                                  "bind_ground_flat_colours was not called");
        }
        for (uint32_t c = 0u; state.coloured && c < GODOT_GROUND_FLAT_COLOURS; ++c) {
            state.material->set_shader_parameter(GODOT_GROUND_FLAT_COLOUR_UNIFORMS[c], state.colours[c]);
        }
    }
    state.material->set_shader_parameter(GODOT_GROUND_FLAT_CLASS, state.classes);
    state.side = side;
    state.window = window;
}

/** Rewrite the layers the class store lists as changed; the layers written. */
uint32_t write_classes(GodotGrndRstResourceManager& flats, GodotGrndFlatState& state) {
    uint32_t written = 0u;
    uint32_t taken[GODOT_GROUND_CLIP_TAKE_CAPACITY];
    uint32_t count = flats.take_changed(GODOT_GRND_MIC_LEVEL, taken, GODOT_GROUND_CLIP_TAKE_CAPACITY);
    while (count > 0u) {
        for (uint32_t t = 0u; t < count; ++t) {
            if (taken[t] >= state.window * state.window) {
                continue;
            }
            state.classes->update_layer(class_image(flats, taken[t], state.side), static_cast<int32_t>(taken[t]));
            ++written;
        }
        count = flats.take_changed(GODOT_GRND_MIC_LEVEL, taken, GODOT_GROUND_CLIP_TAKE_CAPACITY);
    }
    return written;
}

/** Take the pass away from the skin material it was laid on. */
void hide(GodotGrndClipState& clip, GodotGrndFlatState& state) {
    if (state.shown && clip.levels.size() > GODOT_GRND_MIC_LEVEL) {
        const ::godot::Ref<::godot::ShaderMaterial>& skin = clip.levels[GODOT_GRND_MIC_LEVEL].material;
        if (skin.is_valid() && skin->get_next_pass() == state.material) {
            skin->set_next_pass(::godot::Ref<::godot::Material>());
        }
    }
    state.shown = false;
}

/**
 * A frame that does not draw the classes takes their marks all the same and lays the window whole when it draws again
 * (AC-AVT-ADP-GODOT-0010): the host thread swaps the store for a buffer it laid up to the front's (lay_back_store in
 * godot_host_resource_manager.cpp), so a mark left waiting here would not come back with it.
 */
void forget_marks(GodotGrndRstResourceManager& flats, GodotGrndFlatState& state) {
    uint32_t taken[GODOT_GROUND_CLIP_TAKE_CAPACITY];
    for (uint32_t level = 0u; level < ase::kernel::HostRasterLevelsMax; ++level) {
        while (flats.take_changed(level, taken, GODOT_GROUND_CLIP_TAKE_CAPACITY) > 0u) {
        }
    }
    state.side = 0u;  // the next drawn frame runs make_classes over the whole window
}

}  // namespace

uint32_t draw_ground_flat(GodotGrndRstResourceManager& flats, int32_t centre_x, int32_t centre_z, bool shown,
                          GodotGrndClipState& clip, GodotGrndFlatState& state) {
    // the class window follows the figure as the skin does, whether drawn or not, so its changed list stays true
    (void)flats.set_centre(centre_x, centre_z);
    if (!shown) {
        hide(clip, state);
        forget_marks(flats, state);
        return 0u;
    }
    if (clip.levels.size() <= GODOT_GRND_MIC_LEVEL) {
        forget_marks(flats, state);
        return 0u;
    }
    const GodotGrndClipLevel& skin = clip.levels[GODOT_GRND_MIC_LEVEL];
    const uint32_t side = flats.get_side(GODOT_GRND_MIC_LEVEL);
    const uint32_t window = flats.get_window(GODOT_GRND_MIC_LEVEL);
    // the classes lie on the nodes of the skin: a side or a window of another layout would name other nodes
    if (!skin.material.is_valid() || side == 0u || side != skin.side || window != skin.window) {
        hide(clip, state);
        forget_marks(flats, state);
        return 0u;
    }
    uint32_t written = 0u;
    if (state.side != side || state.window != window || !state.classes.is_valid()) {
        make_classes(flats, side, window, state);
        written = window * window;
    } else {
        written = write_classes(flats, state);
    }
    // the shader of SHA did not come with the package (T.25a point 5): the ground stays without the levelling
    // raster, never a stand-in shader of the adapter; load_plant_shader logged the file, the view raises its panel
    if (state.material->get_shader().is_null()) {
        hide(clip, state);
        forget_marks(flats, state);
        return 0u;
    }
    for (const char* uniform : kClipUniforms) {
        state.material->set_shader_parameter(uniform, skin.material->get_shader_parameter(uniform));
    }
    if (skin.material->get_next_pass() != state.material) {
        skin.material->set_next_pass(state.material);
    }
    state.shown = true;
    return written;
}

bool bind_ground_flat_colours(const UiTheme& theme, GodotGrndFlatState& state, std::string& failed) {
    for (uint32_t c = 0u; c < GODOT_GROUND_FLAT_COLOURS; ++c) {
        if (!theme.color(GODOT_GROUND_FLAT_COLOUR_TOKENS[c], state.colours[c])) {
            failed = GODOT_GROUND_FLAT_COLOUR_TOKENS[c];
            return false;
        }
    }
    state.coloured = true;
    // a material made before the colours came takes them now
    for (uint32_t c = 0u; state.material.is_valid() && c < GODOT_GROUND_FLAT_COLOURS; ++c) {
        state.material->set_shader_parameter(GODOT_GROUND_FLAT_COLOUR_UNIFORMS[c], state.colours[c]);
    }
    return true;
}

void clear_ground_flat(GodotGrndClipState& clip, GodotGrndFlatState& state) {
    hide(clip, state);
    // the colours belong to the theme, not to the host: a new host lays the classes anew in the same colours
    GodotGrndFlatState fresh{};
    for (uint32_t c = 0u; c < GODOT_GROUND_FLAT_COLOURS; ++c) {
        fresh.colours[c] = state.colours[c];
    }
    fresh.coloured = state.coloured;
    state = fresh;
}

}  // namespace ase::adp::godot
