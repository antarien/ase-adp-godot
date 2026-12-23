/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW DRAWING
 *
 * @file        godot_vivarium_draw.cpp
 * @brief       VivariumView - the placement of the layout on the visible surface and the canvas drawn over the scene
 * @description THE LAYOUT IS PLACED, NOT STRETCHED (PLAN_ASE_VIVARIUM_PHASE_02_ANDROID 02.3): the expand aspect
 *              of the project hands the view the whole visible surface, of any aspect ratio. draw() fills
 *              it with the background, places the three bands of the layout through place_view
 *              (godot_view_layout.hpp) and draws every element with the transform of its band; the header
 *              colour reaches up to the top edge, over a camera cut-out. The rectangles placed here are
 *              the ones a tap is matched against (godot_vivarium_input.cpp).
 *
 *              PROJECTIONS OF THE LAST SNAPSHOTS, NOTHING ELSE: every drawn value is a value the ports
 *              reported after the last advance. While the 3D scene stands (godot_plant_scene.hpp) a patch
 *              is a frame over it - its label, its soil water and the selection; without the scene the
 *              patch draws its ground, cover and seeds flat. A ground whose asset is missing is drawn in
 *              the error material (03.2, ground_color).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-10-18
 * @modified    2026-12-09
 * @version     00.00.23.00026 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_view_layout.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/adp/godot/arc/types.hpp>
#include <ase/adp/godot/asset/types.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>
#include <ase/adp/godot/hud/window/types.hpp>
#include <ase/adp/godot/patch/types.hpp>
#include <ase/adp/godot/port/clock/types.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/classes/display_server.hpp>
#include <godot_cpp/classes/os.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/rect2i.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/transform2d.hpp>

#include <cstddef>
#include <cstdint>
#include <string>

namespace ase::adp::godot {

namespace {

/** The short name of a day period code of ase-time, empty for a code outside ASO..NOX. */
::godot::String period_name(double code) {
    const char* const names[] = {GODOT_PERIOD_ASO, GODOT_PERIOD_VEL, GODOT_PERIOD_RAL,
                                 GODOT_PERIOD_CRE, GODOT_PERIOD_PEX, GODOT_PERIOD_NOX};
    const int index = static_cast<int>(ase::math::floor(static_cast<float>(code)));
    if (index < GODOT_PERIOD_FIRST || index > GODOT_PERIOD_LAST) {
        return {};
    }
    return names[index];
}

/**
 * The flank line `debug surface inset_top= inset_bottom= cutout=x,y,w,h` (PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT,
 * E02): the safe area of the surface the frame is placed on and the display's first cut-out, the camera's,
 * both in logical pixels of the canvas. The cut-out comes in window pixels like the safe area in surface(),
 * so the same inverse of the viewport's final transform maps it onto the canvas; a display without a
 * cut-out writes the empty rectangle 0,0,0,0.
 */
::godot::String surface_line(::godot::Node2D* node, const ViewSurface& surface) {
    const ::godot::Rect2 visible = node->get_viewport_rect();
    const ::godot::Transform2D to_canvas = node->get_viewport()->get_final_transform().affine_inverse();
    const ::godot::TypedArray<::godot::Rect2> cutouts = ::godot::DisplayServer::get_singleton()->get_display_cutouts();
    ::godot::Rect2 cutout;
    if (!cutouts.is_empty()) {
        const ::godot::Rect2 window = cutouts[0];
        const ::godot::Vector2 start = to_canvas.xform(window.position) - visible.position;
        const ::godot::Vector2 end = to_canvas.xform(window.position + window.size) - visible.position;
        cutout = ::godot::Rect2(start, end - start);
    }
    const auto pixel = [](float value) { return ::godot::String::num(value, GODOT_ARC_PIXEL_DECIMALS); };
    return ::godot::String(GODOT_ARC_LINE_SURFACE) + " inset_top=" + pixel(surface.inset_top) +
           " inset_bottom=" + pixel(surface.inset_bottom) + " cutout=" + pixel(cutout.position.x) + "," +
           pixel(cutout.position.y) + "," + pixel(cutout.size.x) + "," + pixel(cutout.size.y);
}

/** One whole part of the SURA number - every part is a count, the hour is its whole hour. */
::godot::String sura_part(double value) {
    return ::godot::String::num_int64(static_cast<int64_t>(ase::math::floor(static_cast<float>(value))));
}

/**
 * The SURA date line "<PERIOD> VECTUM.AETRIX.CYCLUM.LUNBREX.TUMBRAE.HORAX" (ARCH_ASE_CALENDAR 2.9.1),
 * empty while the clock record carries no date. Every part comes from ase-calendar and ase-time
 * through the clock record; the view counts nothing itself.
 */
::godot::String sura_line(const VivariumClockView& clock) {
    if (!clock.known || !clock.date_known) {
        return {};
    }
    return period_name(clock.period) + GODOT_SURA_PERIOD_GAP + sura_part(clock.year) + GODOT_SURA_PART_GAP +
           sura_part(clock.epoch) + GODOT_SURA_PART_GAP + sura_part(clock.cycle) + GODOT_SURA_PART_GAP +
           sura_part(clock.month) + GODOT_SURA_PART_GAP + sura_part(clock.month_day) + GODOT_SURA_PART_GAP +
           sura_part(clock.hour);
}

/** A share held inside 0..1 - a drawn share, never a simulation value. */
double share(double value) {
    if (!(value > 0.0)) {
        return 0.0;
    }
    return value < 1.0 ? value : 1.0;
}

/** The cover colour of a patch: its condition first (a dead or wilted stand), then its stage. */
::godot::Color cover_color(const VivariumPatchView& patch, const VivariumColours& colours) {
    if (patch.dead) {
        return ::godot::Color::hex(colours.dead);
    }
    if (patch.wilted) {
        return ::godot::Color::hex(colours.wilted);
    }
    if (!patch.cond_known || patch.stage == GODOT_CODE_UNKNOWN) {
        return ::godot::Color::hex(colours.unknown);
    }
    if (patch.mature) {
        return ::godot::Color::hex(colours.mature);
    }
    if (patch.grow) {
        return ::godot::Color::hex(colours.grow);
    }
    return ::godot::Color::hex(colours.sprout);
}

}  // namespace

// PLACEMENT - the layout's three bands on the visible surface (godot_view_layout.hpp)

ViewSurface VivariumView::surface() const {
    // The visible part of the canvas. With the expand aspect it starts at the origin and carries
    // the window's aspect ratio, in the logical units of the layout.
    const ::godot::Rect2 visible = node_->get_viewport_rect();
    ViewSurface surface;
    surface.width = visible.size.x;
    surface.height = visible.size.y;
    // Camera cut-out and gesture bar exist on a handset only. On the desktop the safe area is the
    // screen's, not the window's, and would push the layout off any window that is not maximised.
    if (!::godot::OS::get_singleton()->has_feature(GODOT_FEATURE_MOBILE)) {
        return surface;
    }
    // DisplayServer reports the safe area in window pixels; the viewport's final transform maps
    // the canvas onto them, so its inverse maps the safe area back onto the canvas.
    const ::godot::Rect2i safe = ::godot::DisplayServer::get_singleton()->get_display_safe_area();
    const ::godot::Transform2D to_canvas = node_->get_viewport()->get_final_transform().affine_inverse();
    const ::godot::Vector2 safe_start = to_canvas.xform(::godot::Vector2(safe.position));
    const ::godot::Vector2 safe_end = to_canvas.xform(::godot::Vector2(safe.position + safe.size));
    surface.inset_left = ase::math::max(0.0f, safe_start.x - visible.position.x);
    surface.inset_top = ase::math::max(0.0f, safe_start.y - visible.position.y);
    surface.inset_right = ase::math::max(0.0f, visible.get_end().x - safe_end.x);
    surface.inset_bottom = ase::math::max(0.0f, visible.get_end().y - safe_end.y);
    return surface;
}

::godot::Rect2 VivariumView::placed(const ::godot::Rect2& rect) const {
    // The same mapping use_band hands the canvas: scale, then the column and the band's offset.
    const float scale = placement_.scale;
    return ::godot::Rect2(placement_.offset_x + rect.position.x * scale,
                          band_offset(layout_.bands, placement_, rect.position.y) + rect.position.y * scale,
                          rect.size.x * scale, rect.size.y * scale);
}

void VivariumView::use_band(float layout_y) {
    const float scale = placement_.scale;
    node_->draw_set_transform(
        ::godot::Vector2(placement_.offset_x, band_offset(layout_.bands, placement_, layout_y)), 0.0f,
        ::godot::Vector2(scale, scale));
}

void VivariumView::use_canvas() {
    node_->draw_set_transform(::godot::Vector2(), 0.0f, ::godot::Vector2(1.0f, 1.0f));
}

// DRAWING - projections of the last snapshots, nothing else

void VivariumView::draw() {
    if (in_editor()) {
        return;
    }
    drawn_surface_ = surface();
    // Safe area and cut-out exist on a handset only (surface()): there the line is written at the first
    // frame and on every change, the acceptance reads the cut-out the arc must keep clear from it (E02).
    if (::godot::OS::get_singleton()->has_feature(GODOT_FEATURE_MOBILE)) {
        const ::godot::String line = surface_line(node_, drawn_surface_);
        const std::string flank(line.utf8().get_data());
        if (flank != hud_state_.hud_surface_) {
            hud_state_.hud_surface_ = flank;
            note(line);
        }
    }
    const ::godot::Rect2 visible(0.0f, 0.0f, drawn_surface_.width, drawn_surface_.height);
    use_canvas();
    // The shaded bars and rings lie on child items of the canvas, which keep their shapes while the canvas is cleared:
    // emptied here every frame, laid again only by the HUD of this frame.
    hud_state_.bar_shade_.clear();
    hud_state_.ring_shade_.clear();
    entry_.clear_effects();  // the same for the fire and the sun of the start screen
    // The canvas draws over the 3D scene (03.1 point 2): while the scene stands, no background covers it.
    if (scene_state_.scene_ == nullptr) {
        node_->draw_rect(visible, ::godot::Color::hex(colours_.background));
    }
    if (!configured_) {
        // Without a configuration there is no layout to place: the error panel takes the surface.
        placement_ = ViewPlacement{};
        draw_failure(visible.grow(-GODOT_PATCH_INSET));
        return;
    }
    placement_ = place_view(layout_.bands, drawn_surface_);
    if (!(placement_.scale > 0.0f)) {
        return;  // a surface without room for the layout: the background stands alone
    }
    if (!initialised_ && failure_text_.is_empty()) {
        // The world is initialised under the start screen (follow_initialisation): nothing of the scene
        // and nothing of the view is seen before the first complete picture. Once every part stands the HUD draws
        // under it (hud_shown), so its faces, glyphs and pipelines are built behind the opaque screen; a HUD that
        // fails there gives the error panel below instead of the screen.
        if (hud_shown()) {
            draw_hud();
            // the opaque start screen covers the HUD: no shaded shape above it
            hud_state_.bar_shade_.clear();
            hud_state_.ring_shade_.clear();
        }
        if (failure_text_.is_empty()) {
            draw_start_screen(visible);
            return;
        }
        use_canvas();
    }
    // THE CARE VIEW'S HUD (godot_vivarium_hud.cpp): it takes the canvas over the scene; only a HUD that could not
    // draw falls through to the error panel below, which names why and keeps Reiniciar.
    if (hud_live()) {
        const uint64_t hud_begin_usec = ::godot::Time::get_singleton()->get_ticks_usec();
        const uint64_t hud_begin_cpu_usec = thread_cpu_usec();  // P0690: CPU against wall, the rest waits for a core
        draw_hud();
        ground_watch_.last_draw_cpu_usec = thread_cpu_usec() - hud_begin_cpu_usec;
        ground_watch_.last_draw_usec = ::godot::Time::get_singleton()->get_ticks_usec() - hud_begin_usec;
        if (failure_text_.is_empty()) {
            return;
        }
        // the failure panel takes the surface: no shaded shape above it
        hud_state_.bar_shade_.clear();
        hud_state_.ring_shade_.clear();
        use_canvas();
    }
    // The header colour runs over the whole width and up to the top edge - over a camera
    // cut-out too - and ends where the placed header band ends.
    node_->draw_rect(::godot::Rect2(0.0f, 0.0f, visible.size.x,
                                    placement_.top_y + layout_.header_height * placement_.scale),
                     ::godot::Color::hex(colours_.header));
    const ::godot::Ref<::godot::Font> font = view_font();
    use_band(layout_.title_at.y);
    node_->draw_string(font, layout_.title_at, texts_.title, ::godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f,
                       GODOT_FONT_TITLE, ::godot::Color::hex(colours_.text));
    // The SURA date stands on the title line, right-aligned in the width the title leaves free.
    const ::godot::String date_line = sura_line(resources_.get_clock());
    if (!date_line.is_empty()) {
        const float title_width =
            font->get_string_size(texts_.title, ::godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f, GODOT_FONT_TITLE).x;
        const float date_from = layout_.title_at.x + title_width + layout_.title_at.x;
        const float date_width = layout_.size.x - layout_.title_at.x - date_from;
        if (date_width > 0.0f) {
            node_->draw_string(font, ::godot::Vector2(date_from, layout_.title_at.y), date_line,
                               ::godot::HORIZONTAL_ALIGNMENT_RIGHT, date_width,
                               fitting_size(date_line, date_width, GODOT_FONT_BODY),
                               ::godot::Color::hex(colours_.text));
        }
    }
    use_band(layout_.build_at.y);
    node_->draw_string(font, layout_.build_at, build_line_, ::godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f,
                       build_font_size_, ::godot::Color::hex(colours_.text_dim));

    if (failure_text_.is_empty()) {
        for (std::size_t place = 0; place < layout_.place_rects.size(); ++place) {
            use_band(layout_.place_rects[place].position.y);
            draw_patch(layout_.place_rects[place], static_cast<uint32_t>(place));
        }
    } else {
        // The error panel stands where the patches stand, in their band.
        ::godot::Rect2 panel = layout_.place_rects.front();
        for (const ::godot::Rect2& rect : layout_.place_rects) {
            panel = panel.merge(rect);
        }
        use_band(panel.position.y);
        draw_failure(panel);
    }
    draw_info();
    draw_debug();
    use_band(layout_.water_rect.position.y);
    draw_button(layout_.water_rect, texts_.water, can_water());
    use_band(layout_.level_rect.position.y);
    draw_button(layout_.level_rect, texts_.level, can_level());
    use_band(layout_.prune_rect.position.y);
    draw_button(layout_.prune_rect, texts_.prune, can_prune());
    use_band(layout_.bed_rect.position.y);
    draw_button(layout_.bed_rect, texts_.bed, can_bed());
    use_band(layout_.flatten_rect.position.y);
    draw_button(layout_.flatten_rect, texts_.flatten, can_flatten());
    use_band(layout_.reset_rect.position.y);
    draw_button(layout_.reset_rect, texts_.reset, true);
    use_canvas();
}

::godot::String VivariumView::stage_text(const VivariumPatchView& patch) const {
    // The word of the stage marks the snapshot set against ase-plant's stage codes (usecase:101635, D2455).
    if (patch.mature) {
        return texts_.stage_mature;
    }
    if (patch.grow) {
        return texts_.stage_grow;
    }
    if (patch.sprout) {
        return texts_.stage_sprout;
    }
    if (patch.seed) {
        return texts_.stage_seed;
    }
    return texts_.unknown;
}

::godot::String VivariumView::patch_text(const VivariumPatchView& patch) const {
    // "área 2 · Broto" - and the condition, when the stand carries one. A String first: in a const
    // member texts_ is const, and godot-cpp's String + const char* is no const member.
    ::godot::String text = ::godot::String(texts_.area) + " " + ::godot::String::num_uint64(patch.place + 1u) +
                           texts_.separator + stage_text(patch);
    if (patch.dead) {
        text += texts_.separator + texts_.condition_dead;
    } else if (patch.wilted) {
        text += texts_.separator + texts_.condition_wilted;
    } else if (!patch.cond_known) {
        text += texts_.separator + texts_.unknown;
    }
    return text;
}

uint32_t VivariumView::ground_color(const VivariumPatchView* patch) const {
    // The ground of a patch is a material of the asset list (03.2): its role follows the soil the
    // record carries, and while that role's asset is missing it is drawn in the error material. A
    // place without a record, or with a soil code the view does not know, has no role to bind.
    if (patch == nullptr || patch->soil >= GODOT_SOIL_COUNT) {
        return colours_.soil;
    }
    const auto role = scene_state_.asset_roles_.find(patch->soil == GODOT_SOIL_FOREST ? GODOT_ROLE_GROUND_FOREST
                                                                         : GODOT_ROLE_GROUND_MEADOW);
    return asset_color(scene_state_.assets_, role == scene_state_.asset_roles_.end() ? std::string() : role->second, colours_.soil);
}

void VivariumView::draw_patch(const ::godot::Rect2& rect, uint32_t place) {
    const VivariumPatchView* patch = resources_.get_patch_at(place);
    // With the 3D scene standing the patch is a frame over it - its label, its soil water and the
    // selection; the ground, the cover and the seeds are the scene's (03.1 point 3).
    const bool flat = scene_state_.scene_ == nullptr;
    if (flat) {
        node_->draw_rect(rect, ::godot::Color::hex(ground_color(patch)));
    }
    const ::godot::Rect2 inner = rect.grow(-GODOT_PATCH_INSET);
    if (patch != nullptr) {
        // The coverage decides the covered AREA: the cover square grows with its square root.
        const double cover = flat ? share(patch->coverage) : 0.0;
        if (cover > 0.0) {
            const ::godot::Vector2 cover_size = inner.size * ase::math::sqrt(static_cast<float>(cover));
            const ::godot::Rect2 cover_rect(inner.get_center() - cover_size * GODOT_HALF, cover_size);
            node_->draw_rect(cover_rect, cover_color(*patch, colours_));
            if (patch->dead) {
                const ::godot::Vector2 end = cover_rect.get_end();
                node_->draw_line(cover_rect.position, end, ::godot::Color::hex(colours_.soil),
                                 GODOT_BORDER_WIDTH);
                node_->draw_line(::godot::Vector2(cover_rect.position.x, end.y),
                                 ::godot::Vector2(end.x, cover_rect.position.y),
                                 ::godot::Color::hex(colours_.soil), GODOT_BORDER_WIDTH);
            }
        }
        if (flat && patch->seed) {
            // Sown soil shows its seeds while nothing covers it yet.
            const float step_x = inner.size.x / static_cast<float>(GODOT_SEED_DOTS + 1);
            const float step_y = inner.size.y / static_cast<float>(GODOT_SEED_DOTS + 1);
            for (int32_t row = 1; row <= GODOT_SEED_DOTS; ++row) {
                for (int32_t column = 1; column <= GODOT_SEED_DOTS; ++column) {
                    node_->draw_circle(::godot::Vector2(inner.position.x + step_x * static_cast<float>(column),
                                                        inner.position.y + step_y * static_cast<float>(row)),
                                       GODOT_SEED_DOT_RADIUS, ::godot::Color::hex(colours_.seed));
                }
            }
        }
        // The soil water as a bar along the bottom edge: its share of the field capacity.
        const ::godot::Rect2 track(inner.position.x, inner.get_end().y - GODOT_BAR_HEIGHT, inner.size.x,
                                   GODOT_BAR_HEIGHT);
        node_->draw_rect(track, ::godot::Color::hex(colours_.water_track));
        const double wet = share(patch->soil_rel);
        if (wet > 0.0) {
            node_->draw_rect(::godot::Rect2(track.position,
                                            ::godot::Vector2(track.size.x * static_cast<float>(wet), track.size.y)),
                             ::godot::Color::hex(colours_.water));
        }
        node_->draw_string(view_font(), rect.position + ::godot::Vector2(GODOT_PATCH_INSET, GODOT_LABEL_OFFSET),
                           patch_text(*patch), ::godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f, GODOT_FONT_SMALL,
                           ::godot::Color::hex(colours_.text));
    }
    node_->draw_rect(rect, ::godot::Color::hex(colours_.text_dim), false, GODOT_BORDER_WIDTH);
    if (place == selected_place_) {
        node_->draw_rect(rect.grow(GODOT_FRAME_WIDTH * GODOT_HALF), ::godot::Color::hex(colours_.selection),
                         false, GODOT_FRAME_WIDTH);
    }
}

void VivariumView::draw_button(const ::godot::Rect2& rect, const ::godot::String& label, bool enabled) {
    const ::godot::Ref<::godot::Font> font = view_font();
    node_->draw_rect(rect, ::godot::Color::hex(enabled ? colours_.button : colours_.button_off));
    node_->draw_rect(rect, ::godot::Color::hex(colours_.text_dim), false, GODOT_BORDER_WIDTH);
    const float baseline = rect.get_center().y +
                           (font->get_ascent(GODOT_FONT_BODY) - font->get_descent(GODOT_FONT_BODY)) * GODOT_HALF;
    node_->draw_string(font, ::godot::Vector2(rect.position.x, baseline), label,
                       ::godot::HORIZONTAL_ALIGNMENT_CENTER, rect.size.x, GODOT_FONT_BODY,
                       ::godot::Color::hex(enabled ? colours_.text : colours_.text_dim));
}

void VivariumView::draw_info() {
    // Each line in the band of its baseline (load_bands holds the three info lines in one).
    // EVERY LINE FITS ITS WIDTH (register D1748): the lines grow with the game - the day, the steps, a
    // patch label - and drawn at the body size without a bound they ran out of the window on the right
    // (run 20261026-124615, debug_stage_3.png). Each takes the largest size up to its own that fits the
    // width between the left inset and the same inset on the right, as the build line does
    // (godot_vivarium_node.cpp).
    const ::godot::Ref<::godot::Font> font = view_font();
    ::godot::Vector2 at = layout_.info_at;
    const float width = layout_.size.x - 2.0f * at.x;
    const VivariumPatchView* patch =
        selected_place_ == GODOT_NO_PLACE ? nullptr : resources_.get_patch_at(selected_place_);
    use_band(at.y);
    const ::godot::String selection_line =
        texts_.selection + ": " + (patch == nullptr ? texts_.selection_none : patch_text(*patch));
    node_->draw_string(font, at, selection_line, ::godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f,
                       fitting_size(selection_line, width, GODOT_FONT_BODY), ::godot::Color::hex(colours_.text));
    at.y += layout_.info_line;
    if (patch != nullptr) {
        use_band(at.y);
        const ::godot::String patch_line =
            texts_.coverage + " " + ::godot::String::num(patch->coverage * GODOT_PERCENT, GODOT_TEXT_DECIMALS) +
            " %" + texts_.separator + texts_.soil + " " + ::godot::String::num(patch->soil_mm, GODOT_TEXT_DECIMALS) +
            " mm (" + ::godot::String::num(patch->soil_rel * GODOT_PERCENT, GODOT_TEXT_DECIMALS) + " %)";
        node_->draw_string(font, at, patch_line, ::godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f,
                           fitting_size(patch_line, width, GODOT_FONT_BODY), ::godot::Color::hex(colours_.text));
    }
    at.y += layout_.info_line;
    const VivariumClockView& clock = resources_.get_clock();
    ::godot::String time_line = texts_.simulation + " " +
                                ::godot::String::num(resources_.simulation_seconds(), GODOT_TEXT_DECIMALS) + " s" +
                                texts_.separator + ::godot::String::num_uint64(resources_.tick_count()) + " " +
                                texts_.ticks;
    if (clock.known) {
        time_line = texts_.day + " " + ::godot::String::num(clock.day, 0) + texts_.separator + texts_.hour + " " +
                    ::godot::String::num(clock.hour, GODOT_TEXT_DECIMALS) + texts_.separator + time_line;
    }
    use_band(at.y);
    node_->draw_string(font, at, time_line, ::godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f,
                       fitting_size(time_line, width, GODOT_FONT_BODY), ::godot::Color::hex(colours_.text_dim));
    use_band(layout_.note_at.y);
    node_->draw_string(font, layout_.note_at, texts_.restart_note, ::godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f,
                       fitting_size(texts_.restart_note, layout_.size.x - 2.0f * layout_.note_at.x, GODOT_FONT_SMALL),
                       ::godot::Color::hex(colours_.text_dim));
}

void VivariumView::draw_failure(const ::godot::Rect2& panel) {
    // The error picture instead of an empty surface: where it broke and with which status. The
    // caller hands the panel in the coordinates of the transform it set.
    // A configuration that broke before the palette stood leaves every colour at 0: the engine's own ground and its
    // opposite carry the words then, so the reason is read either way.
    const bool palette = colours_.text != 0u;
    const ::godot::Color words = palette ? ::godot::Color::hex(colours_.text) : ::godot::Color().inverted();
    node_->draw_rect(panel, palette ? ::godot::Color::hex(colours_.error) : ::godot::Color());
    node_->draw_multiline_string(view_font(), panel.position + ::godot::Vector2(GODOT_PATCH_INSET, GODOT_LABEL_OFFSET),
                                 failure_text_, ::godot::HORIZONTAL_ALIGNMENT_LEFT,
                                 panel.size.x - GODOT_PATCH_INSET - GODOT_PATCH_INSET, GODOT_FONT_BODY,
                                 GODOT_ERROR_LINES, words);
}

}  // namespace ase::adp::godot
