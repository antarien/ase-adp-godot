#pragma once

/**
 * ASE ADAPTER TESTS - THE HUD PLACES ON THE SCREENS HELD ACROSS (PLAN_ASE_VIVARIUM_LANDSCAPE U1 TO U6)
 *
 * @file        test_godot_acceptance_place.hpp
 * @design      DSGN_067
 * @brief       Scenario hud_landscape_place: the rules U1 to U6 of the landscape plan over four screens
 * @description The criteria AC-AVT-ADP-GODOT-0016 to 0021 judge the places of the HUD with the formula the
 *              window takes (godot_hud_place_formula.hpp, place_hud_tokens) on the values of SHA's theme.css in
 *              the tree, the one source the stage turns into design_tokens.json, and the rows of
 *              clients/avt-client-android/config/vivarium_hud_place.json. The screens are held across: 4:3
 *              (1440 x 1080), 16:9 (1920 x 1080), the Pixel 8 (2400 x 1080, 20:9) and 20:9 at 3200 x 1440; the
 *              portrait build (720 x 1280, the frame 360 x 640) gives the portrait value of every token.
 *              One sample per screen: place_miss is the largest distance in units between a place and the place
 *              the rule asks. The counter lays the portrait build on every screen (portrait 1): its places, for U1
 *              its sizes stretched to the surface height, and the rule turns red. Pure computation, no Godot.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-10
 * @modified    2026-12-28
 * @version     00.00.01.00004 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_place_formula.hpp>

#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>

#include <ase/tests/acceptance_criterion.hpp>
#include <ase/tests/acceptance_measure.hpp>

#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

namespace place_acc = ase::tests::acceptance;

/** A window in pixels. */
struct PlaceWindow {
    double x = 0.0;
    double y = 0.0;
};

// The screens held across: 4:3, 16:9, the Pixel 8 (20:9) and 20:9 at a larger size.
inline constexpr PlaceWindow kPlaceWindows[] = {{1440.0, 1080.0}, {1920.0, 1080.0}, {2400.0, 1080.0}, {3200.0, 1440.0}};
inline constexpr PlaceWindow kPlacePortrait = {720.0, 1280.0};  // the portrait build: the frame 360 x 640
inline constexpr double kPlaceBagShare = 7.0 / 18.0;            // K9: the bag windows are squares of 7/18 S.size.y
inline constexpr double kPlaceBarShare = 0.5;                   // E29 (operator 14:15): bars half as wide as portrait
inline constexpr double kPlaceHeadBand = 168.0;  // portrait head band ends at 168 units (plan, Regeln der Querformat-Spalte)
inline constexpr double kPlaceHandBand = 548.0;  // portrait hand band starts at 548 units: landscape 548 + cover.hand

/** theme.css and vivarium_hud_place.json from the tree. */
struct PlaceBook {
    std::string theme;
    std::string table;
    std::string bind;    // godot_hud_activity_bars_bind.cpp: the width its band row hands to activity_bars_row
    std::string writer;  // godot_hud_place_table.cpp: place_hud_tokens, which writes GODOT_HUD_SURFACE_WIDTH
};

inline const PlaceBook& place_book() {
    static const PlaceBook book = [] {
        const std::string dir(ASE_ADP_GODOT_ACCEPTANCE_DIR);  // adapter/ase-adp-godot/acceptance
        PlaceBook b;
        b.theme = ase::fileio::read_text(
            ase::fileio::path_join(dir, "../../../clients/sha-client-web/sha-web-styles/src/theme.css"));
        b.table = ase::fileio::read_text(
            ase::fileio::path_join(dir, "../../../clients/avt-client-android/config/vivarium_hud_place.json"));
        b.bind = ase::fileio::read_text(ase::fileio::path_join(dir, "../src/godot_hud_activity_bars_bind.cpp"));
        b.writer = ase::fileio::read_text(ase::fileio::path_join(dir, "../src/godot_hud_place_table.cpp"));
        return b;
    }();
    return book;
}

/** The value p of the token in theme.css ("--ase-hud-x-y: <number>"); false without it. */
inline bool place_token(const std::string& name, double& p) {
    std::string key = "--ase-" + name + ":";
    for (char& ch : key) {
        if (ch == '_') {
            ch = '-';
        }
    }
    const std::size_t at = place_book().theme.find(key);
    if (at == std::string::npos) {
        return false;
    }
    p = std::strtod(place_book().theme.c_str() + at + key.size(), nullptr);
    return true;
}

/** The row of the token in the place table; false for a token the table does not hold (its place is p). */
inline bool place_row(const std::string& name, double (&c)[GODOT_HUD_PLACE_TERMS]) {
    const std::string key = "\"" + name + "\": [";
    const std::size_t at = place_book().table.find(key);
    if (at == std::string::npos) {
        return false;
    }
    const char* cursor = place_book().table.c_str() + at + key.size();
    for (int64_t k = 0; k < GODOT_HUD_PLACE_TERMS; ++k) {
        char* end = nullptr;
        c[k] = std::strtod(cursor, &end);
        cursor = end;
        while (*cursor == ',' || *cursor == ' ') {
            ++cursor;
        }
    }
    return true;
}

/** The names of every token in the place table. */
inline std::vector<std::string> place_names() {
    std::vector<std::string> names;
    const std::string& table = place_book().table;
    std::size_t at = table.find("\"tokens\"");
    while (at != std::string::npos) {
        at = table.find("\"hud_", at + 1u);
        if (at == std::string::npos) {
            break;
        }
        const std::size_t end = table.find('"', at + 1u);
        names.push_back(table.substr(at + 1u, end - at - 1u));
        at = end;
    }
    return names;
}

/** The names of every HUD token of theme.css ("--ase-hud-x-y:" gives hud_x_y): U1 judges every size, also the ones
 * the place table does not hold (their place is p on every surface). */
inline std::vector<std::string> place_theme_names() {
    std::vector<std::string> names;
    const std::string& theme = place_book().theme;
    const std::string lead = "--ase-hud-";
    std::size_t at = theme.find(lead);
    while (at != std::string::npos) {
        const std::size_t end = theme.find(':', at);
        if (end == std::string::npos) {
            break;
        }
        std::string name = theme.substr(at + 6u, end - at - 6u);
        // a declaration "--ase-hud-x-y:" only: a use "var(--ase-hud-x-y)" carries no colon in its name
        bool declared = at > 0u && (theme[at - 1u] == ' ' || theme[at - 1u] == '\n' || theme[at - 1u] == '{');
        for (char& ch : name) {
            if (ch == '-') {
                ch = '_';
            } else if (!((ch >= 'a' && ch <= 'z') || (ch >= '0' && ch <= '9'))) {
                declared = false;
            }
        }
        if (declared) {
            names.push_back(name);
        }
        at = theme.find(lead, at + lead.size());
    }
    return names;
}

/** The place of the token on the surface s; false without its value. */
inline bool place_at(const std::string& name, const HudPlaceSurface& s, double frame_w, double frame_h, double& q) {
    double p = 0.0;
    if (!place_token(name, p)) {
        return false;
    }
    double c[GODOT_HUD_PLACE_TERMS] = {};
    q = place_row(name, c) ? hud_place_value(p, c, s, frame_w, frame_h) : p;
    return true;
}

/**
 * The width the band row of godot_hud_activity_bars_bind.cpp hands to activity_bars_row on the surface s, read off
 * its source: the token read into the row's first argument. GODOT_HUD_SURFACE_WIDTH is s.width where
 * place_hud_tokens writes surface.width under it, a quoted token is its place on s (hud_frame_width: the 360 of the
 * short side). false where the source does not show the argument and its token.
 */
inline bool place_bind_width(const HudPlaceSurface& s, double frame_w, double frame_h, double& width) {
    const std::string& bind = place_book().bind;
    const std::size_t call = bind.find("activity_bars_row(");
    if (call == std::string::npos) {
        return false;
    }
    const std::size_t from = call + 18u;
    const std::size_t comma = bind.find(',', from);
    if (comma == std::string::npos) {
        return false;
    }
    const std::string arg = bind.substr(from, comma - from);
    const std::size_t bound = bind.rfind("&" + arg + "}", call);
    const std::size_t open = bound == std::string::npos ? std::string::npos : bind.rfind('{', bound);
    if (open == std::string::npos) {
        return false;
    }
    std::string name = bind.substr(open + 1u, bound - open - 1u);
    while (!name.empty() && (name.back() == ' ' || name.back() == ',')) {
        name.pop_back();
    }
    if (name == "GODOT_HUD_SURFACE_WIDTH") {
        const std::string& writer = place_book().writer;
        if (writer.find("tokens[GODOT_HUD_SURFACE_WIDTH]") == std::string::npos ||
            writer.find("[\"value\"] = surface.width;") == std::string::npos) {
            return false;
        }
        width = s.width;
        return true;
    }
    if (name.size() < 3u || name.front() != '"' || name.back() != '"') {
        return false;
    }
    return place_at(name.substr(1u, name.size() - 2u), s, frame_w, frame_h, width);
}

/** Whether the table token is a size of an element that U1 holds (not a stroke, not an exception of U1). U1 holds
 * width, radius and font size; a height is U4 (only the edge columns shorten theirs), so no _h stands here. */
inline bool place_held_size(const std::string& name) {
    static const char* const kSuffixes[] = {"_w", "_size", "_radius", "_box", "_art", "_half", "_scale", "_reach"};
    static const char* const kExcepted[] = {"hud_bag_", "hud_pouch_", "hud_belt_", "hud_hand_", "hud_band_bars_w"};
    static const char* const kAreas[] = {"_hit_w", "_hit_h", "_dim_h"};
    const auto ends = [&name](const char* tail) {
        const std::string t(tail);
        return name.size() >= t.size() && name.compare(name.size() - t.size(), t.size(), t) == 0;
    };
    for (const char* prefix : kExcepted) {
        if (name.rfind(prefix, 0) == 0) {
            return false;  // E29, K8 (slot group with its tools), K9 (bag windows): U1 names them as exceptions
        }
    }
    for (const char* area : kAreas) {
        if (ends(area)) {
            return false;  // a tap area or shade of the surface: full width and height, U5
        }
    }
    for (const char* suffix : kSuffixes) {
        if (ends(suffix)) {
            return true;
        }
    }
    return false;
}

// U2: the middle elements E2 to E5, E21 to E23, E30 inner ends, E31, E32 (E40 takes its x), the start chip.
inline const char* const kPlaceMiddle[] = {"hud_arc_cx",       "hud_arc_hit_x",   "hud_arc_needle_x",
                                           "hud_arc_readout_x", "hud_year_x",      "hud_sys_x",
                                           "hud_band_switch_x", "hud_hand_x",      "hud_arrive_play_x",
                                           "hud_hand_divider_left_to", "hud_hand_divider_right_from"};
// U3: the elements on the right edge E10, E11, E15, E17 tap, E36, E37, E39, E41 fold, E57, E58, E60, E25 value column.
// The drawn line of E17 is no row here: held across it stands on the axis of the survival rail above it (operator
// 2026-12-28), which portrait does not do (348 beside 350). Rule 7 alone judges that axis: one fault, one red.
inline const char* const kPlaceRight[] = {"hud_band_debug_x",     "hud_skill_ring_x",      "hud_survival_rail_x",
                                          "hud_figure_zoom_hit_x", "hud_hand_reading_x",
                                          "hud_hand_put_away_x",  "hud_hand_root_text_x",  "hud_debug_fold_x",
                                          "hud_forecast_source_x", "hud_sheet_close_x",    "hud_survival_air_glyph_x",
                                          "hud_focus_row_value_x"};
// U5: the full width E18 (world tap area) and E30 (right end of the hand divider).
inline const char* const kPlaceFull[] = {"hud_world_hit_w", "hud_hand_divider_right_to"};
// U6: the bag windows E28 and E27.
inline const char* const kPlaceSquare[] = {"hud_bag_w", "hud_bag_h", "hud_pouch_w", "hud_pouch_h"};

/** The largest miss of rule on the window w; false without a token. sp is the surface the places are laid for. */
inline bool place_rule_miss(int rule, bool portrait, const PlaceWindow& w, double frame_w, double frame_h,
                            double& miss, double& bars) {
    HudPlaceSurface s;
    HudPlaceSurface sp;
    HudPlaceSurface up;
    if (!hud_place_surface(w.x, w.y, frame_w, frame_h, true, s) ||
        !hud_place_surface(kPlacePortrait.x, kPlacePortrait.y, frame_w, frame_h, true, up)) {
        return false;
    }
    sp = portrait ? up : s;
    miss = 0.0;
    const auto take = [&miss](double got, double want) { miss = std::fmax(miss, std::fabs(got - want)); };
    double q = 0.0;
    double qp = 0.0;
    switch (rule) {
        case 1:
            for (const std::string& name : place_theme_names()) {
                if (!place_held_size(name)) {
                    continue;
                }
                if (!place_at(name, sp, frame_w, frame_h, q) || !place_at(name, up, frame_w, frame_h, qp)) {
                    return false;
                }
                take(portrait ? qp * s.height / frame_h : q, qp);
            }
            return true;
        case 2:
            for (const char* name : kPlaceMiddle) {
                if (!place_at(name, sp, frame_w, frame_h, q) || !place_at(name, up, frame_w, frame_h, qp)) {
                    return false;
                }
                take(q - 0.5 * s.width, qp - 0.5 * frame_w);
            }
            {
                double a = 0.0;
                double b = 0.0;
                if (!place_at("hud_belt_1_x", sp, frame_w, frame_h, a) ||
                    !place_at("hud_belt_2_x", sp, frame_w, frame_h, b) ||
                    !place_at("hud_belt_1_x", up, frame_w, frame_h, q) ||
                    !place_at("hud_belt_2_x", up, frame_w, frame_h, qp)) {
                    return false;
                }
                take(0.5 * (a + b) - 0.5 * s.width, 0.5 * (q + qp) - 0.5 * frame_w);  // E33 stays centred
            }
            return true;
        case 3:
            for (const char* name : kPlaceRight) {
                if (!place_at(name, sp, frame_w, frame_h, q) || !place_at(name, up, frame_w, frame_h, qp)) {
                    return false;
                }
                take(q - s.width, qp - frame_w);
            }
            return true;
        case 4: {
            double sx = 0.0, sy = 0.0, sw = 0.0, sh = 0.0, ox = 0.0, oy = 0.0, ow = 0.0, oh = 0.0;
            double swp = 0.0, shp = 0.0, owp = 0.0, ohp = 0.0;
            if (!place_at("hud_figure_stick_zone_x", sp, frame_w, frame_h, sx) ||
                !place_at("hud_figure_stick_zone_y", sp, frame_w, frame_h, sy) ||
                !place_at("hud_figure_stick_zone_w", sp, frame_w, frame_h, sw) ||
                !place_at("hud_figure_stick_zone_h", sp, frame_w, frame_h, sh) ||
                !place_at("hud_figure_orbit_zone_x", sp, frame_w, frame_h, ox) ||
                !place_at("hud_figure_orbit_zone_y", sp, frame_w, frame_h, oy) ||
                !place_at("hud_figure_orbit_zone_w", sp, frame_w, frame_h, ow) ||
                !place_at("hud_figure_orbit_zone_h", sp, frame_w, frame_h, oh) ||
                !place_at("hud_figure_stick_zone_w", up, frame_w, frame_h, swp) ||
                !place_at("hud_figure_stick_zone_h", up, frame_w, frame_h, shp) ||
                !place_at("hud_figure_orbit_zone_w", up, frame_w, frame_h, owp) ||
                !place_at("hud_figure_orbit_zone_h", up, frame_w, frame_h, ohp)) {
                return false;
            }
            take(sw, swp);              // the stick zone keeps its portrait size
            take(sh, shp);
            take(ow, owp);              // the turn zone keeps its portrait size
            take(oh, ohp);
            take(sx, 0.0);              // decision 9: the stick zone in the lower left corner
            take(sy + sh, s.height);
            take(ox + ow, s.width);     // the turn zone in the lower right corner
            take(oy + oh, s.height);
            return true;
        }
        case 5: {
            for (const char* name : kPlaceFull) {
                if (!place_at(name, sp, frame_w, frame_h, q) || !place_at(name, up, frame_w, frame_h, qp)) {
                    return false;
                }
                take(q - s.width, qp - frame_w);
            }
            double bar_w = 0.0, bar_wp = 0.0, margin = 0.0, ceiling = 0.0;
            if (!place_at("hud_band_bars_w", sp, frame_w, frame_h, bar_w) ||
                !place_at("hud_band_bars_w", up, frame_w, frame_h, bar_wp) ||
                !place_at("hud_band_bars_x", sp, frame_w, frame_h, margin) ||
                !place_token("hud_band_bars_gap", ceiling)) {
                return false;
            }
            take(bar_w, kPlaceBarShare * bar_wp);
            uint32_t count = 0u;
            double gap = 0.0;
            double row_w = 0.0;
            if (!place_bind_width(s, frame_w, frame_h, row_w)) {
                return false;
            }
            take(row_w, s.width);  // the binding hands the frame width of the surface, surface width / unit
            if (!activity_bars_row(row_w, margin, bar_w, ceiling, count, gap) || count < 2u) {
                return false;
            }
            bars = static_cast<double>(count);
            const double span = s.width - 2.0 * margin;
            take(static_cast<double>(count) * bar_w + static_cast<double>(count - 1u) * gap, span);  // fills the row
            miss = std::fmax(miss, gap - ceiling);  // the gap stays at most its ceiling
            if (count > 2u) {
                const double fewer = (span - static_cast<double>(count - 1u) * bar_w) / static_cast<double>(count - 2u);
                miss = std::fmax(miss, ceiling - fewer);  // one bar fewer would need a gap over the ceiling
            }
            return true;
        }
        case 6:
            for (const char* name : kPlaceSquare) {
                if (!place_at(name, sp, frame_w, frame_h, q)) {
                    return false;
                }
                take(q, kPlaceBagShare * s.height);
            }
            return true;
        case 7: {
            // U4 with K1 and Jan 14:17 (plan status 2026-12-10 07:30): the right survival column on the heights of
            // SINAIS, the zoom rail under it on the same vertical down to the lower edge, focus bar and rack end
            // above the hand band, the debug drawer stands on the lower edge under the head band.
            const char* const names[] = {"hud_survival_rail_top", "hud_rail_top",       "hud_survival_rail_bottom",
                                         "hud_rail_bottom",       "hud_rail_system_y",  "hud_figure_zoom_top",
                                         "hud_figure_zoom_length", "hud_figure_zoom_x", "hud_survival_rail_x",
                                         "hud_focus_row_y",       "hud_focus_row_step", "hud_rack_dim_y",
                                         "hud_rack_dim_h",        "hud_rack_row_y",     "hud_rack_hit_h",
                                         "hud_debug_drawer_y",    "hud_debug_drawer_h"};
            double v[17] = {};
            for (int k = 0; k < 17; ++k) {
                if (!place_at(names[k], sp, frame_w, frame_h, v[k])) {
                    return false;
                }
            }
            const double band = kPlaceHandBand + s.hand;
            const auto over = [&miss](double got, double most) { miss = std::fmax(miss, got - most); };
            take(v[0], v[1]);                        // K1: the survival column's top on SINAIS' top
            take(v[2], v[3]);                        // and its bottom on SINAIS' bottom
            over(v[2], band);                        // above the hand band
            over(v[4], v[5]);                        // Jan 14:17: the zoom rail under the column's last glyph
            over(v[5] + v[6], s.height);             // down to the lower edge at most
            take(v[7], v[8]);                        // on the vertical of the survival rail (operator 2026-12-28)
            over(v[9] + v[10], band);                // E25: the first row of the focus bar above the hand band
            over(v[11] + v[12], band);               // E26: the rack's shade ends above the hand band
            over(v[13] + v[14], band);               // and its first row
            take(v[15] + v[16], s.height);           // E41: the debug drawer on the lower edge (R393)
            over(kPlaceHeadBand, v[15]);             // under the head band
            return true;
        }
        default:
            return false;
    }
}

/** Scenario hud_landscape_place: params rule (1 to 7) and portrait (0 the landscape build, 1 the counter). */
inline place_acc::Trace hud_landscape_place(const std::vector<place_acc::Param>& params) {
    place_acc::Trace trace;
    const float rule = place_acc::param_of(params, "rule");
    const float portrait = place_acc::param_of(params, "portrait");
    double frame_w = 0.0;
    double frame_h = 0.0;
    if (std::isnan(rule) || std::isnan(portrait) || place_book().theme.empty() || place_book().table.empty() ||
        !place_token("hud_frame_width", frame_w) || !place_token("hud_frame_height", frame_h)) {
        return trace;
    }
    trace.dt = 1.0f;
    for (const PlaceWindow& w : kPlaceWindows) {
        double miss = 0.0;
        double bars = 0.0;
        if (!place_rule_miss(static_cast<int>(rule), portrait >= 0.5f, w, frame_w, frame_h, miss, bars)) {
            return place_acc::Trace{};
        }
        place_acc::record(trace, "place_miss", static_cast<float>(miss));
        place_acc::record(trace, "bars", static_cast<float>(bars));
    }
    return trace;
}

}  // namespace ase::adp::godot::test
