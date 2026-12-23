/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW LOADING SCREEN
 *
 * @file        godot_vivarium_load.cpp
 * @brief       VivariumView - the start screen while the world loads: spinner, line, bar, client steps, unit tiles
 * @description PLAN_ASE_VIVARIUM_PREP_LOADER V1 to V6. The screen shows what the port hub.unit.v1 and the client's own
 *              steps carry and computes none of it: follow_tiles files every snapshot into the tiles once per frame,
 *              draw_load_screen draws them.
 *
 *              EVERY LENGTH IS A PIXEL OF THE SCREEN (V3): the canvas of the client stretches with the surface, so
 *              use_pixels takes that stretch off, and start_load_layout places each zone in the pixels it finds.
 *              A surface with more pixels shows more tiles beside one another, never larger ones.
 *
 *              THE ADAPTER IS A UNIT OF ITS OWN: the port names the units the kernel loaded, and the adapter is
 *              none of them. Its tile, the last, takes its phase from the client's steps: it loads once the host
 *              announced its patches, warms up once the scene stands, and is ready with the figures on the ground.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-12-11
 * @modified    2026-12-17
 * @version     00.00.01.00000 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_config_read.hpp>
#include <ase/adp/godot/godot_host_unit_view.hpp>
#include <ase/adp/godot/godot_hud_ui_badge.hpp>
#include <ase/adp/godot/godot_hud_ui_pen_class.hpp>
#include <ase/adp/godot/godot_hud_ui_version_lines.hpp>
#include <ase/adp/godot/godot_start_bar.hpp>
#include <ase/adp/godot/godot_start_hold.hpp>
#include <ase/adp/godot/godot_start_tiles.hpp>
#include <ase/adp/godot/godot_view_colours.hpp>
#include <ase/adp/godot/godot_view_support.hpp>
#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/host/types.hpp>
#include <ase/adp/godot/types.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/classes/font.hpp>
#include <godot_cpp/classes/time.hpp>
#include <godot_cpp/classes/viewport.hpp>
#include <godot_cpp/variant/array.hpp>
#include <godot_cpp/variant/color.hpp>
#include <godot_cpp/variant/packed_color_array.hpp>
#include <godot_cpp/variant/packed_vector2_array.hpp>
#include <godot_cpp/variant/utility_functions.hpp>

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

// THE LOOK OF A TILE, in pixels of a tile of GODOT_TILE_WIDTH by GODOT_TILE_HEIGHT
constexpr float TILE_PAD = 10.0f;            // free pixels between the edge of a tile and its words
constexpr float TILE_DOT = 6.0f;             // radius of the status dot
constexpr float TILE_LABEL_LEFT = 28.0f;     // left edge of the short name, right of the dot
constexpr float TILE_LINE = 38.0f;           // height of each of its two lines
constexpr int32_t TILE_FONT_LABEL = 20;      // size of the short name
constexpr int32_t TILE_FONT_SMALL = 13;      // size of the load time and the version, whose line the badge shares
constexpr float TILE_BADGE = 28.0f;          // height of the badge
constexpr float TILE_EDGE = 1.0f;            // width of the line around a tile
constexpr uint32_t COLOUR_ALPHA = 0xFFu;     // the alpha bits of a colour 0xRRGGBBAA

/** A word of build.identity; empty without it. */
std::string identity_word(const ::godot::Dictionary& identity, const char* key) {
    ::godot::String word;
    return read_text(identity, key, word) ? std::string(word.utf8().get_data()) : std::string();
}

/** Draws `text` in the middle of the height of `rect`, aligned in its width. */
void draw_line(::godot::CanvasItem& canvas, const ::godot::Ref<::godot::Font>& font, const GodotLoadRect& rect,
               const ::godot::String& text, ::godot::HorizontalAlignment align, int32_t size, uint32_t colour) {
    const float baseline = rect.top + (rect.height - font->get_height(size)) * 0.5f + font->get_ascent(size);
    canvas.draw_string(font, ::godot::Vector2(rect.left, baseline), text, align, rect.width, size,
                       ::godot::Color::hex(colour));
}

/** `colour`, 0xRRGGBBAA, at `share` of its own strength. */
uint32_t faded(uint32_t colour, float share) {
    const auto alpha = static_cast<uint32_t>(static_cast<float>(colour & COLOUR_ALPHA) * share);
    return (colour & ~COLOUR_ALPHA) | alpha;
}

/**
 * Draws the badge of one unit at the right end of the second line of its tile, with the measures `look` in the size of
 * the tile and in the colour `badge` at the strength `fade`; grey while the tile waits.
 */
void draw_tile_badge(UiPen& pen, const ::godot::Ref<::godot::Font>& face, const GodotLoadRect& place,
                     const GodotStartTile& tile, const UiBadgeLook& look, const VivariumColours& colours,
                     uint32_t badge, float fade) {
    const float scale = place.width / GODOT_TILE_WIDTH;
    const uint32_t mark = tile.shown == GODOT_TILE_WAITING ? colours.text_pending : badge;
    UiBadge word;
    word.set(tile.status, faded(mark, fade), ui_badge_scaled(look, scale * TILE_BADGE / look.height));
    (void)word.draw(pen, face, place.left + place.width - TILE_PAD * scale,
                    place.top + (TILE_LINE + TILE_LINE * 0.5f) * scale);
}

/**
 * Draws one unit: dot, short name and load time on the first line, the version on the second, each in the colours of
 * what the tile shows (waiting, active, done) at the strength `fade` (start_tile_fade). A waiting tile is grey whole.
 * `place` stands on whole pixels of the window (start_tile_snapped), and `edge` is the width of its frame in whole
 * pixels (start_tile_edge): the frame is four filled strips inside the tile, so every side of every tile is drawn.
 */
void draw_tile(::godot::CanvasItem& canvas, const ::godot::Ref<::godot::Font>& font, const GodotLoadRect& place,
               const GodotStartTile& tile, const VivariumColours& colours, float fade, float edge) {
    const float scale = place.width / GODOT_TILE_WIDTH;
    const auto small = static_cast<int32_t>(static_cast<float>(TILE_FONT_SMALL) * scale);
    const bool waits = tile.shown == GODOT_TILE_WAITING;
    const uint32_t words = faded(waits ? colours.text_pending : colours.text, fade);
    const uint32_t meta = faded(waits ? colours.text_pending : colours.text_meta, fade);
    const ::godot::Rect2 face(place.left, place.top, place.width, place.height);
    canvas.draw_rect(face, ::godot::Color::hex(faded(colours.tile_surface[tile.shown], fade)));
    // the two upright strips stand between the two lying ones, so no corner is blended twice while the tile fades in
    const ::godot::Color frame = ::godot::Color::hex(faded(colours.tile_border[tile.shown], fade));
    const float upright = place.height - 2.0f * edge;
    canvas.draw_rect(::godot::Rect2(place.left, place.top, place.width, edge), frame);
    canvas.draw_rect(::godot::Rect2(place.left, place.top + place.height - edge, place.width, edge), frame);
    canvas.draw_rect(::godot::Rect2(place.left, place.top + edge, edge, upright), frame);
    canvas.draw_rect(::godot::Rect2(place.left + place.width - edge, place.top + edge, edge, upright), frame);
    GodotLoadRect line;
    line.left = place.left + TILE_PAD * scale;
    line.top = place.top;
    line.width = place.width - 2.0f * TILE_PAD * scale;
    line.height = TILE_LINE * scale;
    canvas.draw_circle(::godot::Vector2(line.left + TILE_DOT * scale, line.top + line.height * 0.5f), TILE_DOT * scale,
                       ::godot::Color::hex(faded(colours.tile_dot[tile.shown], fade)));
    draw_line(canvas, font, line, ::godot::String::num(tile.ms, 0) + " ms", ::godot::HORIZONTAL_ALIGNMENT_RIGHT, small,
              meta);
    GodotLoadRect label = line;
    label.left = place.left + TILE_LABEL_LEFT * scale;
    label.width = place.left + place.width - label.left;
    draw_line(canvas, font, label, ::godot::String::utf8(tile.label.c_str()), ::godot::HORIZONTAL_ALIGNMENT_LEFT,
              static_cast<int32_t>(static_cast<float>(TILE_FONT_LABEL) * scale), words);
    line.top += line.height;
    draw_line(canvas, font, line, ::godot::String::utf8(tile.version.c_str()), ::godot::HORIZONTAL_ALIGNMENT_LEFT,
              small, meta);
}

}  // anonymous namespace

void VivariumView::follow_tiles(const StartHoldReading& reading, uint64_t now_ms) {
    std::vector<GodotStartTile>& tiles = start_hold_.tiles;
    const std::vector<VivariumBundleUnit>& bundle = resources_.get_bundle().units;
    if (tiles.empty()) {
        if (bundle.empty()) {
            return;  // the host has not read its bundle yet
        }
        std::vector<std::string> units;
        for (const VivariumBundleUnit& unit : bundle) {
            units.push_back(unit.unit);
        }
        units.push_back(GODOT_TILE_ADAPTER);
        std::map<std::string, std::string> identity;
        for (const std::string& unit : units) {
            const std::string key = GODOT_TILE_IDENTITY + unit;
            identity[key] = identity_word(identity_, key.c_str());
        }
        start_tiles_lay(tiles, units, identity, texts_.unit_tiles);
        // the tiles stand in the load order of the kernel, each behind the units it needs (bundle_load_order, B4327)
        for (std::size_t i = 0u; i < bundle.size(); ++i) {
            tiles[i].needs = bundle[i].needs;
        }
        start_hold_.began_ms = now_ms;
        start_hold_.show_ms = 0u;
        start_hold_.show_wall_ms = now_ms;
        start_hold_.overdue.clear();
        // each tile names its status and the colour of its badge once, when it is laid (row 11.3 of
        // PLAN_ASE_VIVARIUM_PREP_LOADER, AC-AVT-ADP-GODOT-0027): the Godot suite reads the badge the screen draws
        for (const GodotStartTile& tile : tiles) {
            note(::godot::String("start_screen tile unit=") + tile.unit.c_str() + " label=" + tile.label.c_str() +
                 " status=" + tile.status.c_str() + " badge=" +
                 ::godot::String::num_uint64(status_colour(texts_.unit_tiles, tile.status)));
        }
    }
    const std::vector<VivariumUnitView>& units = resources_.get_units();
    const std::size_t listed = ase::math::min(units.size(), tiles.size() - 1u);
    for (std::size_t i = 0u; i < listed; ++i) {
        start_tile_load(tiles[i], units[i].phases, units[i].phase, units[i].ms);
    }
    // the adapter runs through the same five phases, their numbers those the port carries with every unit
    VivariumUnitPhases phases;
    for (const VivariumUnitView& unit : units) {
        phases = unit_phases_named(unit.phases) ? unit.phases : phases;
    }
    // the adapter itself: the client's steps of the bar up to the frame the figures stand on the ground
    GodotStartTile& own = tiles.back();
    const bool standing = reading.patches_announced && reading.brooks_carried && reading.ground_laid &&
                          reading.scene_built && reading.sky_and_clock && !reading.figure_loading &&
                          reading.figures_standing;
    uint32_t phase = phases.init;
    phase = reading.patches_announced ? phases.preload : phase;
    phase = reading.scene_built ? phases.warmup : phase;
    phase = standing ? phases.ready : phase;
    const double ran_ms = static_cast<double>(now_ms - start_hold_.began_ms);
    const bool ended = unit_load_share(own.phases, own.phase) >= 1.0;
    start_tile_load(own, phases, phase, ended ? own.ms : ran_ms);
    // the tiles and the bar run on the clock of the screen, which a long frame carries on by one step only
    start_hold_.show_ms += start_show_step(now_ms - start_hold_.show_wall_ms);
    start_hold_.show_wall_ms = now_ms;
    start_tiles_open(tiles, GODOT_TILE_BEAT_MS, now_ms - start_hold_.began_ms, start_hold_.show_ms);
    // A UNIT THAT DOES NOT LOAD IS AN ERROR (operator 2026-12-21, B4327): its tile stays grey, and the units are named
    // once per change of their set, in the host log and as an error of the app
    if (const std::string overdue = start_tiles_overdue(tiles, now_ms - start_hold_.began_ms);
        overdue != start_hold_.overdue) {
        start_hold_.overdue = overdue;
        const ::godot::String line = ::godot::String("start_screen overdue units=") +
                                     (overdue.empty() ? "none" : overdue.c_str()) + " after_ms=" +
                                     ::godot::String::num_uint64(now_ms - start_hold_.began_ms);
        note(line);
        if (!overdue.empty()) {
            ::godot::UtilityFunctions::push_error(line);
        }
    }
}

GodotLoadRect VivariumView::use_pixels() {
    const ViewSurface& drawn = drawn_surface_;
    const float pixel = canvas_stretch();
    node_->draw_set_transform(::godot::Vector2(), 0.0f, ::godot::Vector2(1.0f / pixel, 1.0f / pixel));
    GodotLoadRect safe;
    safe.left = drawn.inset_left * pixel;
    safe.top = drawn.inset_top * pixel;
    safe.width = (drawn.width - drawn.inset_left - drawn.inset_right) * pixel;
    safe.height = (drawn.height - drawn.inset_top - drawn.inset_bottom) * pixel;
    return safe;
}

void VivariumView::draw_load_screen() {
    const std::vector<GodotStartTile>& tiles = start_hold_.tiles;
    const GodotLoadRect safe = use_pixels();
    const ::godot::Vector2 size(drawn_surface_.width * canvas_stretch(), drawn_surface_.height * canvas_stretch());
    const GodotLoadLayout places =
        start_load_layout(safe, static_cast<uint32_t>(tiles.size()), GODOT_HOLD_STEPS,
                          entry_versions_top(entry_.layout(), entry_fit(entry_.layout(), size.x, size.y),
                                             GODOT_LOAD_VERSION_LINES));
    const ::godot::Ref<::godot::Font> font = view_font();
    draw_line(*node_, font, places.title, texts_.title, ::godot::HORIZONTAL_ALIGNMENT_LEFT, GODOT_FONT_TITLE,
              colours_.text);

    // the spinner: GODOT_SPINNER_DOTS dots on a circle, the leading one full, each one behind it dimmer
    const ::godot::Time* clock = ::godot::Time::get_singleton();
    const uint64_t now_ms = clock == nullptr ? start_hold_.hold_since_ms : clock->get_ticks_msec();
    const double turn = static_cast<double>(now_ms % GODOT_SPINNER_PERIOD_MS) / static_cast<double>(GODOT_SPINNER_PERIOD_MS);
    const uint32_t leading = static_cast<uint32_t>(turn * static_cast<double>(GODOT_SPINNER_DOTS)) % GODOT_SPINNER_DOTS;
    const ::godot::Vector2 hub(places.spinner.left + places.spinner.width * 0.5f,
                               places.spinner.top + places.spinner.height * 0.5f);
    for (uint32_t dot = 0u; dot < GODOT_SPINNER_DOTS; ++dot) {
        const float angle = ase::math::TWO_PI * static_cast<float>(dot) / static_cast<float>(GODOT_SPINNER_DOTS);
        const ::godot::Vector2 at(hub.x + GODOT_SPINNER_RADIUS * ase::math::sin(angle),
                                  hub.y - GODOT_SPINNER_RADIUS * ase::math::cos(angle));
        const uint32_t behind = (leading + GODOT_SPINNER_DOTS - dot) % GODOT_SPINNER_DOTS;
        const float along = static_cast<float>(behind) / static_cast<float>(GODOT_SPINNER_DOTS - 1u);  // 0 the head, 1 the tail
        ::godot::Color colour =
            ::godot::Color::hex(colours_.spinner_lead).lerp(::godot::Color::hex(colours_.spinner_trail), along);
        colour.a = 1.0f - (1.0f - GODOT_SPINNER_DIM) * along;
        node_->draw_circle(at, GODOT_SPINNER_DOT, colour);
    }
    draw_line(*node_, font, places.loading, texts_.loading, ::godot::HORIZONTAL_ALIGNMENT_CENTER, GODOT_FONT_BODY,
              colours_.text_dim);

    // the one bar and its line: whole percent, units ready, and the unit that loads, or the client step that holds
    // the screen (B0357) once every unit is done
    const ::godot::Rect2 track(places.bar.left, places.bar.top, places.bar.width, places.bar.height);
    const auto shown = static_cast<float>(start_hold_.bar.shown);
    node_->draw_rect(track, ::godot::Color::hex(colours_.progress_track));
    if (shown > 0.0f) {
        // the fill runs from its start colour at the left end to its end colour at the right end of the whole bar
        const ::godot::Color from = ::godot::Color::hex(colours_.progress_start);
        const ::godot::Color to = from.lerp(::godot::Color::hex(colours_.progress_end), shown);
        const ::godot::Vector2 wide(track.size.x * shown, 0.0f);
        const ::godot::Vector2 deep(0.0f, track.size.y);
        ::godot::PackedVector2Array corners;
        corners.append(track.position);
        corners.append(track.position + wide);
        corners.append(track.position + wide + deep);
        corners.append(track.position + deep);
        ::godot::PackedColorArray shades;
        shades.append(from);
        shades.append(to);
        shades.append(to);
        shades.append(from);
        node_->draw_polygon(corners, shades);
    }
    ::godot::String percent = ::godot::String::num_uint64(start_bar_percent(start_hold_.bar)) + " %" + texts_.separator +
                              texts_.hold_units + " (" + ::godot::String::num_uint64(start_tiles_ready(tiles)) + " / " +
                              ::godot::String::num_uint64(tiles.size()) + ")";
    if (const GodotStartTile* active = start_tiles_active(tiles)) {
        percent += texts_.separator + ::godot::String::utf8(active->label.c_str()) + " (" + start_phase_name(*active) + ")";
    } else if (!start_hold_.hold_word.is_empty()) {
        percent += texts_.separator + start_hold_.hold_word;
    }
    draw_line(*node_, font, places.percent, percent, ::godot::HORIZONTAL_ALIGNMENT_CENTER, GODOT_FONT_BODY,
              colours_.text_dim);

    // THE TIME LIST: every client step by its log name with the milliseconds it held the screen in this boot. A step
    // behind the one that holds stands with its closed time, the holding one counts on with the wall clock in the
    // text colour, a step not reached yet stands dim without a time. start_hold_step returns the first step in bar
    // order that is not done, so every step before the holding one is done, held or not; a step behind it that held
    // before (render fell back to the pipelines) keeps its time.
    for (uint8_t s = 0u; s < GODOT_HOLD_STEPS; ++s) {
        const bool holding = s == start_hold_.step;
        uint64_t held = start_hold_.held_ms[s];
        if (holding && now_ms >= start_hold_.hold_since_ms) {
            held += now_ms - start_hold_.hold_since_ms;
        }
        const bool reached = holding || (start_hold_.step < GODOT_HOLD_STEPS && s < start_hold_.step) || held > 0u;
        ::godot::String line = ::godot::String(start_hold_name(s));
        uint32_t colour = reached ? colours_.text_dim : colours_.text_pending;
        colour = holding ? colours_.text : colour;
        if (reached) {
            line += "  " + ::godot::String::num_uint64(held) + " ms";
        }
        const uint32_t column = s % places.step_columns;
        const uint32_t row = s / places.step_columns;
        GodotLoadRect place;
        place.left = places.steps.left + static_cast<float>(column) * GODOT_LOAD_STEP_WIDTH;
        place.top = places.steps.top + static_cast<float>(row) * GODOT_LOAD_STEP_HEIGHT;
        place.width = ase::math::min(GODOT_LOAD_STEP_WIDTH, places.steps.width);
        place.height = GODOT_LOAD_STEP_HEIGHT;
        draw_line(*node_, font, place, line, ::godot::HORIZONTAL_ALIGNMENT_CENTER, GODOT_FONT_SMALL, colour);
    }
    const float edge = start_tile_edge(TILE_EDGE, places.grid.scale);
    for (std::size_t i = 0u; i < tiles.size(); ++i) {
        draw_tile(*node_, font, start_tile_snapped(start_tile_place(places, static_cast<uint32_t>(i))), tiles[i],
                  colours_, start_tile_fade(tiles[i], start_hold_.show_ms), edge);
    }
    use_canvas();

    // the badges over their tiles, drawn by the HUD's pen in the same pixels
    UiPen pen(*node_, hud_state_.hud_discs_, hud_state_.hud_rims_);  // the HUD's kept circles and rims (B1754)
    const float pixel = 1.0f / canvas_stretch();
    pen.draw_set_transform_matrix(
        ::godot::Transform2D(0.0f, ::godot::Vector2(pixel, pixel), 0.0f, ::godot::Vector2()));
    for (std::size_t i = 0u; i < tiles.size(); ++i) {
        draw_tile_badge(pen, entry_.badge_face(), start_tile_place(places, static_cast<uint32_t>(i)), tiles[i],
                        entry_.layout().badge, colours_, status_colour(texts_.unit_tiles, tiles[i].status),
                        start_tile_fade(tiles[i], start_hold_.show_ms));
    }
    use_canvas();
}

void VivariumView::draw_version_lines() {
    // the build of the product on top, the game under it, the adapter last (V2): name and version in letters, the
    // status as the same badge the tiles carry, at the same place on the entry menu and while the world loads
    std::vector<UiVersionLine> lines;
    for (const char* part : {"product", "client", "adapter"}) {
        const std::string key(part);
        lines.push_back(start_version_line(
            texts_.unit_tiles, identity_word(identity_, (key + "_name").c_str()),
            identity_word(identity_, (key + "_version").c_str()), identity_word(identity_, (key + "_status").c_str())));
    }
    use_canvas();
    UiPen pen(*node_, hud_state_.hud_discs_, hud_state_.hud_rims_);  // the HUD's kept circles and rims (B1754)
    entry_.draw_versions(pen, lines);
    use_canvas();
}

}  // namespace ase::adp::godot
