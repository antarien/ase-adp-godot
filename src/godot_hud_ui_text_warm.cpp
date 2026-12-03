/**
 * ASE GODOT ADAPTER - HUD UI TEXT WARM
 *
 * @file        godot_hud_ui_text_warm.cpp
 * @brief       Readies one HUD text line's glyphs a budget a frame before the line first shows
 * @description Register entry P0777, see godot_hud_ui_text_line.hpp (warm, ready) and godot_hud_ui_warm_pure.hpp.
 *              Cut from godot_hud_ui_text_block.cpp by purpose: that source shapes and draws a line, this one readies
 *              it ahead of its first draw. Both raster at the same size: raster_of is the one place that names it,
 *              so a line readied here is the line draw() draws.
 *
 *              THE SLICES. One sample shaped whole cost 21518 usec on hephaistos and 37526 usec on VM100 in one
 *              frame (draw_inventory_hand_warm), and the arrive layer drew in 80924 usec on VM100 v00.88.22.04422 in
 *              the frame its words faded in. A pass (UiTextWarm) shapes a slice of its characters and rasters a
 *              slice of their glyphs for the fill and the outline each call, one unit of the frame's budget per
 *              character and per glyph; the first unit at a size the text server holds no cache of opens that size
 *              and stands alone in its frame (warm_take).
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @register    P0777
 * @created     2026-12-01
 * @modified    2026-12-03
 * @version     00.00.01.00003 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_text_line.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_raster.hpp>
#include <ase/adp/godot/godot_hud_ui_warm_pure.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/classes/text_server.hpp>
#include <godot_cpp/classes/text_server_manager.hpp>
#include <godot_cpp/variant/dictionary.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/vector2i.hpp>

namespace ase::adp::godot {

namespace {

/**
 * `size`, raised to hud_text_floor_size where it lies below: no HUD line is drawn smaller than the smallest font,
 * 3b at 11.2 lg (Jan 27.11. 18:49, EXT_2 T04). bind_face refused a theme without the token, so it is always read.
 */
double floored(const UiTheme& theme, double size) {
    double floor = 0.0;
    return theme.measure("hud_text_floor_size", floor) ? ase::math::max(size, floor) : size;
}

/**
 * True where the text server holds a size cache of `font` at `size` (the raster, and the outline at it). The first
 * shaping or raster at a size it lacks opens the face at that size, one cost as large as a frame's whole budget
 * (P0777: 21518 usec on hephaistos for one sample shaped whole), so warm_take lets it stand alone in its frame.
 */
bool cached_at(const ::godot::Ref<::godot::TextServer>& server, const ::godot::RID& font, const ::godot::Vector2i& size) {
    const ::godot::TypedArray<::godot::Vector2i> sizes = server->font_get_size_cache_list(font);
    for (int64_t index = 0; index < sizes.size(); ++index) {
        const ::godot::Vector2i held = sizes[index];
        if (held == size) {
            return true;
        }
    }
    return false;
}

}  // namespace

int64_t UiTextBlock::raster_of(const UiPen& canvas, const ::godot::Transform2D& frame, double size,
                               double& pixel) const {
    pixel = 0.0;
    if (theme_ == nullptr) {
        return 0;
    }
    const ::godot::Transform2D device = canvas.screen() * frame;
    pixel = static_cast<double>(ase::math::abs(device.get_scale().x));
    if (pixel <= 0.0) {
        return 0;
    }
    return hud_raster(device, floored(*theme_, size));  // never below the floor (T04), as draw() rasters it
}

void UiTextBlock::begin(UiTextWarm& pass, const ::godot::String& text, int64_t raster, double pixel) const {
    // Upper case where the class writes it, so the glyphs are the drawn ones; each character once, as the text server
    // holds a glyph once per size and a second turn of it would spend the budget on a lookup.
    const ::godot::String written = upper_ ? text.to_upper() : text;
    pass = UiTextWarm();
    for (int64_t index = 0; index < written.length(); ++index) {
        const ::godot::String letter = written.substr(index, 1);
        if (pass.sample.find(letter) < 0) {
            pass.sample += letter;
        }
    }
    pass.raster = raster;
    pass.stroke = outline(pixel);
}

void UiTextBlock::step(UiTextWarm& pass, int64_t& budget) const {
    const ::godot::Ref<::godot::TextServer> server = ::godot::TextServerManager::get_singleton()->get_primary_interface();
    const ::godot::TypedArray<::godot::RID> rids = face_->get_rids();
    const ::godot::RID own = rids.size() > 0 ? ::godot::RID(rids[0]) : ::godot::RID();
    const ::godot::String language = ::godot::String::utf8(theme_->language().c_str());
    // The shaping, a slice of the sample at a time: the shaper names each character's glyph in the face's own font
    // (its rids; UiTheme gives no face a second font) as draw() takes it from shape(). The first slice at a raster the
    // face holds no cache of opens it there and stands alone in its frame (warm_take). Only the pass's first slice can
    // be such a one: the cache list confirms an open size, and where it names none the face stands open after it. An
    // open the frame has no whole budget left for waits for the next frame and stays fresh until it is taken.
    const int64_t full = static_cast<int64_t>(warm_budget_);
    while (budget > 0 && pass.shaped < pass.sample.length()) {
        const bool fresh = !pass.opened && own.is_valid() &&
                           !cached_at(server, own, ::godot::Vector2i(static_cast<int32_t>(pass.raster), 0));
        const int64_t take = warm_take(budget, full, pass.sample.length() - pass.shaped, fresh);
        if (take <= 0) {
            break;
        }
        pass.opened = true;
        const ::godot::RID shaped = server->create_shaped_text();
        server->shaped_text_add_string(shaped, pass.sample.substr(pass.shaped, take), face_->get_rids(), pass.raster,
                                       ::godot::Dictionary(), language);
        server->shaped_text_shape(shaped);
        const ::godot::TypedArray<::godot::Dictionary> glyphs = server->shaped_text_get_glyphs(shaped);
        for (int64_t index = 0; index < glyphs.size(); ++index) {
            const ::godot::Dictionary glyph = glyphs[index];
            UiTextGlyph named;
            named.font = glyph["font_rid"];
            named.index = static_cast<int64_t>(glyph["index"]);
            named.raster = static_cast<int64_t>(glyph["font_size"]);
            pass.glyphs.push_back(named);
        }
        server->free_rid(shaped);
        pass.shaped += take;
    }
    // The raster: the fill at (raster, 0) and the shadow's outline at (raster, outline), the keys draw() draws at, a
    // glyph the text server already holds at a key costing a lookup only. The outline is a size cache of its own: the
    // first glyph at it opens it and stands alone in its frame.
    while (budget > 0 && pass.next < pass.glyphs.size()) {
        const bool fresh = !pass.stroked && pass.stroke > 0 && own.is_valid() &&
                           !cached_at(server, own, ::godot::Vector2i(static_cast<int32_t>(pass.raster),
                                                                     static_cast<int32_t>(pass.stroke)));
        const int64_t take = warm_take(budget, full, static_cast<int64_t>(pass.glyphs.size() - pass.next), fresh);
        if (take <= 0) {
            break;
        }
        pass.stroked = true;
        for (int64_t count = 0; count < take; ++count) {
            const UiTextGlyph& glyph = pass.glyphs[pass.next];
            if (glyph.font.is_valid()) {
                server->font_render_glyph(glyph.font, ::godot::Vector2i(static_cast<int32_t>(glyph.raster), 0),
                                          glyph.index);
                if (pass.stroke > 0) {
                    server->font_render_glyph(glyph.font,
                                              ::godot::Vector2i(static_cast<int32_t>(glyph.raster),
                                                                static_cast<int32_t>(pass.stroke)),
                                              glyph.index);
                }
            }
            ++pass.next;
        }
    }
    if (pass.shaped >= pass.sample.length() && pass.next >= pass.glyphs.size()) {
        pass.done = pass.raster;
        pass.glyphs.clear();
        pass.sample = ::godot::String();
    }
}

void UiTextBlock::warm(const UiPen& canvas, const ::godot::Transform2D& frame, double size, int64_t& budget) {
    if (size <= 0.0) {
        return;  // a line draw() would not draw readies nothing
    }
    double pixel = 0.0;
    const int64_t raster = raster_of(canvas, frame, size, pixel);
    if (raster <= 0 || budget <= 0 || alphabet_warm_.done == raster) {
        return;
    }
    if (warm_begins(alphabet_warm_.raster, alphabet_warm_.done, raster)) {
        begin(alphabet_warm_, ::godot::String(WARM_NUMBERS) + theme_->alphabet(), raster, pixel);
    }
    step(alphabet_warm_, budget);
}

bool UiTextBlock::ready(const UiPen& canvas, const ::godot::Transform2D& frame, double size, int64_t& budget) {
    if (size <= 0.0) {
        return true;  // a line draw() would not draw waits on nothing
    }
    double pixel = 0.0;
    const int64_t raster = raster_of(canvas, frame, size, pixel);
    if (raster <= 0 || line_warm_.done == raster) {
        return true;
    }
    if (warm_begins(line_warm_.raster, line_warm_.done, raster)) {
        // the text runs as draw() shapes them; an icon run is a glyph of the data face UiIcon draws itself
        ::godot::String text;
        for (const HudRun& run : runs_) {
            if (run.icon.empty()) {
                text += ::godot::String::utf8(run.text.c_str());
            }
        }
        begin(line_warm_, text, raster, pixel);
    }
    if (budget > 0) {
        step(line_warm_, budget);
    }
    // an empty line is done by its first step; without budget it is done on the next frame's
    return line_warm_.done == raster;
}

}  // namespace ase::adp::godot
