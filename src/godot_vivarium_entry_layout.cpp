/**
 * ASE GODOT ADAPTER - VIVARIUM ENTRY LAYOUT
 *
 * @file        godot_vivarium_entry_layout.cpp
 * @brief       Reads the entry menu from the layout file of SHA and lays it on a screen
 * @description Described in godot_vivarium_entry_layout.hpp. A leaf the file does not hold stops the reading with its
 *              path: a menu is never drawn with a figure it invented.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_016
 * @category    ecs/module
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

#include <ase/adp/godot/godot_vivarium_entry_layout.hpp>
#include <ase/adp/godot/godot_hud_ui_link.hpp>
#include <ase/math/math.hpp>

#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

constexpr const char* ENTRY_VARIANTS = "variants.";  // start of every leaf of a picture
constexpr const char* ENTRY_SURFACES = "surfaces.";  // start of every leaf of a surface

constexpr const char* ENTRY_BUTTONS[] = {"online", "offline", "initial", "resume", "begin"};

/** Reads leaves of a table and keeps the path of the first one it misses. */
class EntryReader {
public:
    EntryReader(const EntryTable& table, std::string& failed) : table_(table), failed_(failed) {}

    float number(const std::string& path) {
        const auto found = table_.numbers.find(path);
        if (found == table_.numbers.end()) {
            miss(path);
            return 0.0f;
        }
        return static_cast<float>(found->second);
    }

    uint32_t count(const std::string& path) { return static_cast<uint32_t>(number(path)); }

    std::string word(const std::string& path) {
        const auto found = table_.words.find(path);
        if (found == table_.words.end()) {
            miss(path);
            return {};
        }
        return found->second;
    }

    UiPoint place(const std::string& path) { return UiPoint{number(path + ".0"), number(path + ".1")}; }

    [[nodiscard]] bool holds(const std::string& path) const { return table_.numbers.count(path) > 0u; }

    [[nodiscard]] bool names(const std::string& path) const { return table_.words.count(path) > 0u; }

    [[nodiscard]] bool whole() const { return whole_; }

private:
    void miss(const std::string& path) {
        failed_ = whole_ ? path : failed_;
        whole_ = false;
    }

    const EntryTable& table_;
    std::string&      failed_;
    bool              whole_ = true;
};

/** The names one step below `stem` in the paths of `table`, each once. */
std::vector<std::string> entry_names(const EntryTable& table, const std::string& stem) {
    std::vector<std::string> names;
    for (auto leaf = table.numbers.lower_bound(stem);
         leaf != table.numbers.end() && leaf->first.compare(0u, stem.size(), stem) == 0; ++leaf) {
        const std::string name = leaf->first.substr(stem.size(), leaf->first.find('.', stem.size()) - stem.size());
        if (names.empty() || names.back() != name) {
            names.push_back(name);
        }
    }
    return names;
}

void read_surface(EntryReader& read, const std::string& stem, EntryLayout& layout) {
    layout.width = read.number(stem + "width");
    layout.height = read.number(stem + "height");
    layout.badge.weight = read.count(stem + "badge.weight");
    layout.badge.size = read.number(stem + "badge.size");
    layout.badge.height = read.number(stem + "badge.height");
    layout.badge.pad = read.number(stem + "badge.pad");
    layout.badge.radius = read.number(stem + "badge.radius");
    layout.badge.edge = read.number(stem + "badge.edge");
    layout.versions.weight = read.count(stem + "versions.weight");
    layout.versions.size = read.number(stem + "versions.size");
    layout.versions.gap = read.number(stem + "versions.gap");
    layout.versions.line = read.number(stem + "versions.line");
    layout.versions.right = read.number(stem + "versions.right");
    layout.version_ink = read.word(stem + "versions.ink");
    layout.title.weight = read.count(stem + "title.weight");
    layout.title.spacing = read.number(stem + "title.spacing");
    layout.title.ink = read.word(stem + "title.ink");
    layout.title.rule = read.word(stem + "title.rule");
    layout.title.rule_share = read.number(stem + "title.rule_share");
    layout.title.rule_width = read.number(stem + "title.rule_width");
    layout.button.edge = read.number(stem + "button.edge");
    layout.button.inner = read.number(stem + "button.inner");
    layout.button.inner_edge = read.number(stem + "button.inner_edge");
    layout.button.inner_alpha = read.count(stem + "button.inner_alpha");
    layout.button.weight = read.count(stem + "button.weight");
    layout.button.label_share = read.number(stem + "button.label_share");
    layout.button.label_drop = read.number(stem + "button.label_drop");
    layout.button.glyph_share = read.number(stem + "button.glyph_share");
    layout.button.glyph_lift = read.number(stem + "button.glyph_lift");
    layout.button.halo_steps = read.count(stem + "button.halo_steps");
    layout.button.halo_step = read.number(stem + "button.halo_step");
    layout.button.halo_alpha = read.count(stem + "button.halo_alpha");
}

void read_buttons(EntryReader& read, const std::string& stem, EntryLayout& layout) {
    for (const char* name : ENTRY_BUTTONS) {
        EntryButton button;
        button.name = name;
        button.state = read.word(std::string("buttons.") + name);
        button.place.centre = read.place(stem + name);
        button.place.radius = read.number(stem + name + ".2");
        const std::string tones = "states." + button.state + ".";
        EntryState state;
        state.face = read.word(tones + "face");
        state.edge = read.word(tones + "edge");
        state.glyph = read.word(tones + "glyph");
        state.label = read.word(tones + "label");
        state.halo = read.number(tones + "halo") > 0.0f;
        layout.states[button.state] = state;
        layout.buttons.push_back(button);
    }
}

void read_links(EntryReader& read, const std::string& stem, uint32_t pieces, EntryLayout& layout) {
    std::map<std::string, UiPoint> places;
    for (const EntryButton& button : layout.buttons) {
        places[button.name] = button.place.centre;
    }
    for (uint32_t i = 0u; read.holds(stem + std::to_string(i) + ".width"); ++i) {
        const std::string row = stem + std::to_string(i) + ".";
        EntryLink link;
        link.width = read.number(row + "width");
        link.tone = read.word(row + "tone");
        link.alpha = read.count(row + "alpha");
        if (read.names(row + "through.0")) {
            for (uint32_t at = 0u; read.names(row + "through." + std::to_string(at)); ++at) {
                link.names.push_back(read.word(row + "through." + std::to_string(at)));
                link.points.push_back(places[link.names.back()]);
            }
        } else {
            link.names = {read.word(row + "from"), read.word(row + "to")};
            link.points = ui_link_curve(places[read.word(row + "from")], places[read.word(row + "to")],
                                        read.place(row + "bend"), pieces);
        }
        layout.links.push_back(link);
    }
}

void read_decoration(EntryReader& read, const std::string& stem, EntryLayout& layout) {
    for (uint32_t i = 0u; read.holds(stem + "spores." + std::to_string(i) + ".radius"); ++i) {
        const std::string row = stem + "spores." + std::to_string(i) + ".";
        EntrySpore spore;
        spore.place.centre = read.place(row + "at");
        spore.place.radius = read.number(row + "radius");
        spore.tone = read.word(row + "tone");
        spore.face = read.word(row + "face");
        layout.spores.push_back(spore);
    }
    for (uint32_t i = 0u; read.holds(stem + "shades." + std::to_string(i) + ".right"); ++i) {
        const std::string row = stem + "shades." + std::to_string(i) + ".";
        EntryShade shade;
        shade.left = read.number(row + "left");
        shade.right = read.number(row + "right");
        shade.tone = read.word(row + "tone");
        shade.alpha_left = read.count(row + "alpha_left");
        shade.alpha_right = read.count(row + "alpha_right");
        layout.shades.push_back(shade);
    }
    for (uint32_t i = 0u; read.holds(stem + "arcs." + std::to_string(i) + ".span"); ++i) {
        const std::string row = stem + "arcs." + std::to_string(i) + ".";
        EntryArc arc;
        arc.points = ui_link_wave(read.number(row + "from"), read.number(row + "span"), read.number(row + "base"),
                                  read.number(row + "rise"), read.count(row + "points"));
        arc.band = read.number(row + "width");
        arc.tone = read.word(row + "tone");
        arc.alpha = read.count(row + "alpha");
        arc.rim = read.word(row + "rim");
        arc.rim_width = read.number(row + "rim_width");
        arc.rim_alpha = read.count(row + "rim_alpha");
        layout.arcs.push_back(arc);
    }
}

EntryFlame read_flame(EntryReader& read, const std::string& stem) {
    EntryFlame flame;
    flame.region.left = read.number(stem + "region.0");
    flame.region.top = read.number(stem + "region.1");
    flame.region.width = read.number(stem + "region.2");
    flame.region.height = read.number(stem + "region.3");
    flame.foot = read.place(stem + "foot");
    flame.height = read.number(stem + "height");
    flame.half = read.number(stem + "half");
    flame.reach = read.number(stem + "reach");
    return flame;
}

/** The rectangle around `points`, half of `width` wider on every side. */
UiBox box_around(const std::vector<UiPoint>& points, float width) {
    UiBox box;
    float right = 0.0f;
    float bottom = 0.0f;
    for (std::size_t i = 0u; i < points.size(); ++i) {
        box.left = i == 0u ? points[i].x : ase::math::min(box.left, points[i].x);
        box.top = i == 0u ? points[i].y : ase::math::min(box.top, points[i].y);
        right = i == 0u ? points[i].x : ase::math::max(right, points[i].x);
        bottom = i == 0u ? points[i].y : ase::math::max(bottom, points[i].y);
    }
    box.left -= width * 0.5f;
    box.top -= width * 0.5f;
    box.width = right + width * 0.5f - box.left;
    box.height = bottom + width * 0.5f - box.top;
    return box;
}

}  // anonymous namespace

std::vector<std::string> entry_variants(const EntryTable& table) {
    return entry_names(table, ENTRY_VARIANTS);
}

std::string entry_surface(const EntryTable& table, float width, float height) {
    std::string nearest;
    float nearest_gap = 0.0f;
    float nearest_width = 0.0f;
    if (width <= 0.0f || height <= 0.0f) {
        return nearest;
    }
    for (const std::string& name : entry_names(table, ENTRY_SURFACES)) {
        std::string failed;
        EntryReader read(table, failed);
        const float own_width = read.number(ENTRY_SURFACES + name + ".width");
        const float own_height = read.number(ENTRY_SURFACES + name + ".height");
        if (!read.whole() || own_height <= 0.0f) {
            continue;
        }
        const float gap = ase::math::abs(width / height - own_width / own_height);
        if (nearest.empty() || gap < nearest_gap || (gap == nearest_gap && own_width > nearest_width)) {
            nearest = name;
            nearest_gap = gap;
            nearest_width = own_width;
        }
    }
    return nearest;
}

bool entry_layout_read(const EntryTable& table, const std::string& variant, const std::string& surface,
                       EntryLayout& layout, std::string& failed) {
    EntryReader read(table, failed);
    const std::string on_surface = ENTRY_SURFACES + surface + ".";
    const std::string in_variant = ENTRY_VARIANTS + variant + ".";
    const std::string here = in_variant + surface + ".";
    EntryLayout out;
    out.variant = variant;
    out.surface = surface;
    out.fire = read.number(in_variant + "fire") > 0.0f;
    const std::string name = read.word("picture.stem") + variant + "_" + read.word(on_surface + "file");
    out.picture = name + read.word("picture.end");
    out.picture_fire_off = name + read.word("picture.fire_off_end");
    read_surface(read, on_surface, out);
    out.title.at = read.place(here + "title");
    out.title.size = read.number(here + "title.2");
    out.versions.bottom = read.number(here + "versions_bottom");
    read_buttons(read, here, out);
    read_links(read, here + "links.", read.count(on_surface + "pieces"), out);
    read_decoration(read, here, out);
    if (out.fire) {
        out.flame = read_flame(read, here + "flame.");
    }
    if (!read.whole()) {
        return false;
    }
    layout = out;
    return true;
}

bool entry_loading_read(const EntryTable& table, EntryLoading& loading, std::string& failed) {
    EntryReader read(table, failed);
    EntryLoading out;
    out.picture = read.word("loading.picture");
    out.width = read.number("loading.width");
    out.height = read.number("loading.height");
    out.flame = read_flame(read, "loading.flame.");
    if (!read.whole()) {
        return false;
    }
    loading = out;
    return true;
}

EntryFit entry_fit(const EntryLayout& layout, float width, float height) {
    EntryFit fit;
    if (layout.width <= 0.0f || layout.height <= 0.0f) {
        return fit;
    }
    fit.scale = ase::math::min(1.0f, ase::math::min(width / layout.width, height / layout.height));
    fit.left = (width - layout.width * fit.scale) * 0.5f;
    fit.top = (height - layout.height * fit.scale) * 0.5f;
    return fit;
}

std::vector<UiPoint> entry_link_shown(const EntryLink& link, const VivariumStartSwitches& switches) {
    const bool through = link.names.size() == link.points.size();
    std::vector<UiPoint> shown;
    bool whole = true;
    for (std::size_t at = 0u; at < link.names.size(); ++at) {
        const bool here = switches.shows(link.names[at]);
        whole = whole && here;
        if (through && here) {
            shown.push_back(link.points[at]);
        }
    }
    return whole ? link.points : shown;
}

std::vector<UiBox> entry_boxes(const EntryLayout& layout, float advance, uint32_t title_letters,
                               uint32_t version_lines, uint32_t version_letters, uint32_t badge_letters) {
    std::vector<UiBox> boxes;
    for (const EntryButton& button : layout.buttons) {
        std::vector<UiPoint> corners;
        for (uint32_t corner = 0u; corner < GODOT_UI_HEX_CORNERS; ++corner) {
            corners.push_back(ui_hex_corner(button.place.centre, button.place.radius, corner));
        }
        boxes.push_back(box_around(corners, layout.button.edge));
    }
    UiBox title;
    title.left = layout.title.at.x;
    title.top = layout.title.at.y;
    title.width = static_cast<float>(title_letters) * (layout.title.size * advance + layout.title.spacing);
    title.height = layout.title.size * layout.title.rule_share + layout.title.rule_width;
    boxes.push_back(title);
    const UiBox surface{0.0f, 0.0f, layout.width, layout.height};
    const float word = static_cast<float>(badge_letters) * layout.badge.size * advance;
    const float text = static_cast<float>(version_letters) * layout.versions.size * advance;
    for (uint32_t line = 0u; line < version_lines; ++line) {
        const UiBox row = ui_version_row(layout.versions, surface, version_lines, line);
        const UiBox badge = ui_badge_place(layout.badge, word, row.left + row.width, row.top + row.height * 0.5f);
        UiBox letters = row;
        letters.left = ui_version_text_right(layout.versions, row, badge.width) - text;
        letters.width = text;
        boxes.push_back(badge);
        boxes.push_back(letters);
    }
    for (const EntryLink& link : layout.links) {
        boxes.push_back(box_around(link.points, link.width));
    }
    return boxes;
}

}  // namespace ase::adp::godot
