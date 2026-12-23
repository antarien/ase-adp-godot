/**
 * ASE GODOT ADAPTER - VIVARIUM ENTRY MENU
 *
 * @file        godot_vivarium_entry_menu.cpp
 * @brief       VivariumEntryMenu - reads the layout, draws the picture of this start and the menu over it
 * @description Described in godot_vivarium_entry_menu.hpp. From below: the picture, the shades and the arcs over it,
 *              the small hexagons, the lines, the buttons and the title.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:101019 - start the client window
 * @actor       Vivarium Steward (VIVARIUSTE)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_config_read.hpp>
#include <ase/adp/godot/godot_hud_ui_box.hpp>
#include <ase/adp/godot/godot_hud_ui_link.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/adp/godot/godot_vivarium_entry_menu.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/classes/file_access.hpp>
#include <godot_cpp/classes/image.hpp>
#include <godot_cpp/classes/image_texture.hpp>
#include <godot_cpp/classes/json.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_byte_array.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/rect2.hpp>
#include <godot_cpp/variant/variant.hpp>

#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

// the leaves of the layout file that name a colour
constexpr const char* ENTRY_TONE_LEAVES[] = {"face", "edge", "glyph", "label", "tone", "ink", "rule", "rim"};

constexpr const char* ENTRY_FIRE_TONE = "AVT_LOADER_SHADER_GLOW_ACCENT";  // the colour of the fire

/** Carries every leaf of `value` into `table`, under the path `path`. A key that opens with an underscore is a note. */
void entry_leaves(const ::godot::Variant& value, const std::string& path, EntryTable& table) {
    const std::string stem = path.empty() ? path : path + ".";
    if (value.get_type() == ::godot::Variant::DICTIONARY) {
        const ::godot::Dictionary section = value;
        const ::godot::Array keys = section.keys();
        for (int64_t i = 0; i < keys.size(); ++i) {
            const ::godot::String key = keys[i];
            if (!key.begins_with("_")) {
                entry_leaves(section[keys[i]], stem + key.utf8().get_data(), table);
            }
        }
    } else if (value.get_type() == ::godot::Variant::ARRAY) {
        const ::godot::Array list = value;
        for (int64_t i = 0; i < list.size(); ++i) {
            entry_leaves(list[i], stem + std::to_string(i), table);
        }
    } else if (value.get_type() == ::godot::Variant::STRING) {
        const ::godot::String word = value;
        table.words[path] = word.utf8().get_data();
    } else {
        table.numbers[path] = static_cast<double>(value);
    }
}

/** Whether the leaf at `path` names a colour. */
bool entry_names_tone(const std::string& path) {
    const std::string leaf = path.substr(path.rfind('.') + 1u);
    for (const char* name : ENTRY_TONE_LEAVES) {
        if (leaf == name) {
            return true;
        }
    }
    return false;
}

/** The picture in the file at `path`, read and decoded as it is: exported whole, without an import. */
::godot::Ref<::godot::Texture2D> entry_picture(const std::string& path) {
    const ::godot::PackedByteArray bytes =
        ::godot::FileAccess::get_file_as_bytes(::godot::String::utf8(path.c_str()));
    ::godot::Ref<::godot::Image> image;
    image.instantiate();
    if (bytes.is_empty() || image->load_webp_from_buffer(bytes) != ::godot::OK) {
        return {};
    }
    return ::godot::ImageTexture::create_from_image(image);
}

::godot::PackedVector2Array entry_hexagon(const UiHexPlace& place) {
    ::godot::PackedVector2Array points;
    for (uint32_t corner = 0u; corner < GODOT_UI_HEX_CORNERS; ++corner) {
        const UiPoint at = ui_hex_corner(place.centre, place.radius, corner);
        points.push_back(::godot::Vector2(at.x, at.y));
    }
    return points;
}

}  // anonymous namespace

bool VivariumEntryMenu::bind(const ::godot::Dictionary& root, const UiTheme& theme, std::string& failed) {
    ::godot::Dictionary screen;
    ::godot::Dictionary hud;
    ::godot::Dictionary fonts;
    ::godot::String menu;
    ::godot::String pictures;
    ::godot::String settings;
    ::godot::String font;
    double seed = 0.0;
    failed = "start_screen";
    if (!read_section(root, "start_screen", screen) || !read_text(screen, "entry_menu", menu) ||
        !read_text(screen, "entry_pictures", pictures) || !read_text(screen, "entry_settings", settings) ||
        !read_number(screen, "entry_seed", seed)) {
        return false;
    }
    pictures_ = pictures.utf8().get_data();
    settings_ = settings.utf8().get_data();
    seed_ = static_cast<uint32_t>(seed);

    failed = "hud.fonts.code";
    if (!read_section(root, "hud", hud) || !read_section(hud, "fonts", fonts) || !read_text(fonts, "code", font)) {
        return false;
    }
    const ::godot::Ref<::godot::FontFile> code = icon_font_of(font);
    if (code.is_null()) {
        return false;
    }
    faces_.bind(code);

    failed = menu.utf8().get_data();
    table_ = EntryTable{};
    const ::godot::Variant file = ::godot::JSON::parse_string(::godot::FileAccess::get_file_as_string(menu));
    if (file.get_type() != ::godot::Variant::DICTIONARY) {
        return false;
    }
    entry_leaves(file, std::string(), table_);
    const std::vector<std::string> variants = entry_variants(table_);
    if (variants.empty()) {
        return false;
    }
    variant_ = variants.front();
    tones_.clear();
    for (const auto& [path, word] : table_.words) {
        ::godot::Color colour;
        if (!entry_names_tone(path)) {
            continue;
        }
        if (!theme.color(word, colour)) {
            failed = word;
            return false;
        }
        tones_[word] = static_cast<uint32_t>(colour.to_rgba32());
    }

    ::godot::Color glow;
    if (!entry_loading_read(table_, loading_, failed)) {
        return false;
    }
    if (!theme.color(ENTRY_FIRE_TONE, glow)) {
        failed = ENTRY_FIRE_TONE;
        return false;
    }
    loading_fire_ = entry_picture(pictures_ + loading_.picture);
    if (loading_fire_.is_null()) {
        failed = loading_.picture;
        return false;
    }
    fire_.bind(GODOT_START_FIRE_SHADER);
    fire_.set("fire_glow", glow);
    rays_.bind(GODOT_START_RAYS_SHADER);
    return choice_.bind(theme, failed);
}

bool VivariumEntryMenu::place(const ::godot::Vector2& size, float stretch, bool open, std::string& failed) {
    const bool opens = open && !opened_;
    if (opens) {
        const std::vector<std::string> variants = entry_variants(table_);
        const ::godot::String settings = ::godot::String::utf8(settings_.c_str());
        const ::godot::String carried = ::godot::FileAccess::file_exists(settings)
                                            ? ::godot::FileAccess::get_file_as_string(settings)
                                            : ::godot::String();
        pick_.begin(seed_, static_cast<uint32_t>(variants.size()), carried.utf8().get_data());
        variant_ = variants[pick_.next()];
        const ::godot::Ref<::godot::FileAccess> kept =
            ::godot::FileAccess::open(settings, ::godot::FileAccess::WRITE);
        if (kept.is_valid()) {
            kept->store_string(::godot::String::utf8(pick_.stored().c_str()));
        }
        opened_ = true;
    }
    const std::string surface = entry_surface(table_, size.x, size.y);
    if (opens || layout_.surface != surface || layout_.variant != variant_) {
        if (!entry_layout_read(table_, variant_, surface, layout_, failed)) {
            return false;
        }
        states_.clear();
        for (const auto& [name, state] : layout_.states) {
            UiHexTones tones;
            tones.face = tones_[state.face];
            tones.edge = tones_[state.edge];
            tones.glyph = tones_[state.glyph];
            tones.label = tones_[state.label];
            tones.halo = state.halo;
            states_[name] = tones;
        }
        if (opened_) {
            failed = layout_.fire ? layout_.picture_fire_off : layout_.picture;
            picture_ = entry_picture(pictures_ + failed);
            picture_fire_ = layout_.fire ? entry_picture(pictures_ + layout_.picture)
                                         : ::godot::Ref<::godot::Texture2D>();
        }
        if (opens) {
            choice_.rest();
        }
        if (opened_ && picture_.is_null()) {
            return false;
        }
    }
    const EntryFit fit = entry_fit(layout_, size.x, size.y);
    const float unit = stretch > 0.0f ? 1.0f / stretch : 1.0f;  // units of the canvas per pixel of the screen
    frame_ = ::godot::Transform2D(0.0f, ::godot::Vector2(fit.scale * unit, fit.scale * unit), 0.0f,
                                  ::godot::Vector2(fit.left * unit, fit.top * unit));
    return true;
}

uint32_t VivariumEntryMenu::tone(const std::string& name, uint32_t alpha) const {
    const auto found = tones_.find(name);
    return found == tones_.end() ? 0u : ui_alpha(found->second, alpha);
}

void VivariumEntryMenu::draw_picture(::godot::CanvasItem& canvas) {
    if (picture_.is_null()) {
        return;
    }
    canvas.draw_set_transform_matrix(frame_);
    canvas.draw_texture_rect(picture_, ::godot::Rect2(0.0f, 0.0f, layout_.width, layout_.height), false);
    if (layout_.fire) {
        lay_fire(canvas, frame_, picture_fire_, layout_.flame);
    }
}

void VivariumEntryMenu::draw_loading(::godot::CanvasItem& canvas, const ::godot::Rect2& place) {
    if (loading_fire_.is_null()) {
        return;
    }
    const ::godot::Transform2D frame(
        0.0f, ::godot::Vector2(place.size.x / loading_.width, place.size.y / loading_.height), 0.0f, place.position);
    rays_.lay(canvas, frame, loading_fire_, ::godot::Rect2(0.0f, 0.0f, loading_.width, loading_.height));
    lay_fire(canvas, frame, loading_fire_, loading_.flame);
}

void VivariumEntryMenu::clear_effects() {
    fire_.clear();
    rays_.clear();
}

void VivariumEntryMenu::lay_fire(::godot::CanvasItem& canvas, const ::godot::Transform2D& frame,
                                 const ::godot::Ref<::godot::Texture2D>& picture, const EntryFlame& flame) {
    if (picture.is_null()) {
        return;
    }
    // the shader counts a place in shares of the picture and a length in heights of it
    const auto wide = static_cast<float>(picture->get_width());
    const auto high = static_cast<float>(picture->get_height());
    fire_.set("fire_foot", ::godot::Vector2(flame.foot.x / wide, flame.foot.y / high));
    fire_.set("fire_height", flame.height / high);
    fire_.set("fire_half", flame.half / high);
    fire_.set("light_reach", flame.reach / high);
    fire_.lay(canvas, frame, picture,
              ::godot::Rect2(flame.region.left, flame.region.top, flame.region.width, flame.region.height));
}

void VivariumEntryMenu::draw(UiPen& pen, const ::godot::String& title) {
    pen.draw_set_transform_matrix(frame_);
    for (const EntryShade& shade : layout_.shades) {
        const ::godot::Color from = ::godot::Color::hex(tone(shade.tone, shade.alpha_left));
        const ::godot::Color to = ::godot::Color::hex(tone(shade.tone, shade.alpha_right));
        ::godot::PackedVector2Array corners;
        corners.push_back(::godot::Vector2(shade.left, 0.0f));
        corners.push_back(::godot::Vector2(shade.right, 0.0f));
        corners.push_back(::godot::Vector2(shade.right, layout_.height));
        corners.push_back(::godot::Vector2(shade.left, layout_.height));
        ::godot::PackedColorArray colours;
        colours.push_back(from);
        colours.push_back(to);
        colours.push_back(to);
        colours.push_back(from);
        pen.draw_polygon(corners, colours);
    }
    for (const EntryArc& arc : layout_.arcs) {
        UiLink rim;
        rim.set(arc.points, tone(arc.rim, arc.rim_alpha), arc.rim_width);
        rim.draw_band(pen, arc.band, tone(arc.tone, arc.alpha));
        rim.draw(pen);
    }
    for (const EntrySpore& spore : layout_.spores) {
        ::godot::PackedVector2Array outline = entry_hexagon(spore.place);
        pen.draw_colored_polygon(outline, ::godot::Color::hex(tones_[spore.face]));
        outline.push_back(outline[0]);
        pen.draw_polyline(outline, ::godot::Color::hex(tones_[spore.tone]), layout_.button.inner_edge, true);
    }
    for (const EntryLink& link : layout_.links) {
        UiLink line;
        line.set(entry_link_shown(link, choice_.switches()), tone(link.tone, link.alpha), link.width);
        line.draw(pen);
    }
    choice_.draw(pen, frame_, faces_.face(layout_.button.weight), layout_, states_);

    const EntryTitle& head = layout_.title;
    const ::godot::Ref<::godot::Font> face =
        faces_.face(head.weight, static_cast<int32_t>(ase::math::round(head.spacing)));
    const auto size = static_cast<int32_t>(head.size);
    const ::godot::String words = title.to_upper();
    pen.draw_set_transform_matrix(frame_);
    pen.draw_string(face, ::godot::Vector2(head.at.x, head.at.y + face->get_ascent(size)), words,
                    ::godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f, size, ::godot::Color::hex(tones_[head.ink]));
    const float wide = face->get_string_size(words, ::godot::HORIZONTAL_ALIGNMENT_LEFT, -1.0f, size).x;
    const float under = head.at.y + head.size * head.rule_share;
    UiLink rule;
    rule.set({UiPoint{head.at.x, under}, UiPoint{head.at.x + wide, under}}, tones_[head.rule], head.rule_width);
    rule.draw(pen);
}

void VivariumEntryMenu::draw_versions(UiPen& pen, const std::vector<UiVersionLine>& lines) {
    pen.draw_set_transform_matrix(frame_);
    versions_.set(lines);
    versions_.draw(pen, UiBox{0.0f, 0.0f, layout_.width, layout_.height}, layout_.versions, layout_.badge,
                   faces_.face(layout_.versions.weight), badge_face(), tones_[layout_.version_ink]);
}

}  // namespace ase::adp::godot
