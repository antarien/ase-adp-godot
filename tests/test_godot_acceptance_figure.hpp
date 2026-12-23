#pragma once

/**
 * ASE ADAPTER TESTS - THE HEIGHT OF THE PLAYER FIGURE
 *
 * @file        test_godot_acceptance_figure.hpp
 * @brief       figure_stature: the height of the figure from the recipe of its file to the stand-in of the scene
 * @description AC-AVT-ADP-GODOT-0042, criterion Q4 of PLAN_ASE_VIVARIUM_LANDSCAPE (step 3.2): the figure stands
 *              1.78 m high from its soles to its crown, plus or minus 0.02 m. The adapter measures that height on
 *              the node it builds from the figure file (godot_figure_scene.cpp, kFigureMetaHeight), so the height
 *              is made where the file is made: the recipe villager_body names it (build.fit), the build of the file
 *              (ase-assgen, scripts/figure.py) fits the figure to it and holds the written file against it, and the
 *              stand-in body of the scene, which stands while no file is bound, has the same height.
 *
 *                figure_stature  one sample per place that names the height; wrong counts a value outside the
 *                                height, a tolerance wider than the one of the criterion and a build step that is
 *                                missing in scripts/figure.py.
 *
 *              The scenario reads sources and no built file: it holds before any build and needs no window run.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101611 - animate character motion
 * @actor       SS/PC
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.01.00000 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_acceptance_chain.hpp"
#include "test_godot_acceptance_tiles.hpp"

#include <cmath>
#include <cstdio>
#include <regex>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

/** The number that follows `key` in `text` as `"key": number` or `key = numberf`; NaN where it stands nowhere. */
inline double stature_number(const std::string& text, const std::string& key) {
    const std::regex form("\\b" + key + "\"?\\s*[:=]\\s*([0-9]+\\.[0-9]+)");
    std::smatch hit;
    return std::regex_search(text, hit, form) ? std::stod(hit[1].str()) : std::nan("");
}

/** The text of the file `name` below the root of the repository, as it stands. */
inline std::string stature_file(const std::string& name) {
    return ase::fileio::read_text(ase::fileio::path_join(ASE_ADP_GODOT_ACCEPTANCE_DIR, "../../../" + name));
}

/** True when `code` holds the line `line` as a statement of its own, not as part of a comment or a text. */
inline bool stature_has_line(const std::string& code, const std::string& line) {
    return code.find("\n    " + line + "\n") != std::string::npos;
}

/**
 * figure_stature: the places that name the height of the figure. height_m is the height the criterion holds the
 * figure to, tolerance_m the room the criterion leaves it. The recipe's build.fit gives height and tolerance
 * of the fit, the scene gives the stand-in's height, scripts/figure.py has to carry out the fit and check the
 * written file against it. height_m 2.0746 (the counter probe) is the figure as the source character stands,
 * unfitted.
 */
inline tile_acc::Trace figure_stature(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"height_m", "tolerance_m"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const double height = static_cast<double>(tile_acc::param_of(params, "height_m"));
    const double room = static_cast<double>(tile_acc::param_of(params, "tolerance_m"));
    const auto inside = [&](double value) { return std::isfinite(value) && std::fabs(value - height) <= room + 1.0e-9; };

    // the recipe of the file: the height of the fit and the room it holds the fitted figure to
    const std::string recipe = stature_file("tools/ase-forge/ase-assgen/recipes/villager_body.json");
    const std::size_t fit_at = recipe.find("\"fit\"");
    const std::string fit = fit_at == std::string::npos ? std::string() : recipe.substr(fit_at, recipe.find('}', fit_at) - fit_at);
    const double fit_height = stature_number(fit, "height_m");
    const double fit_room = stature_number(fit, "tolerance_m");
    uint32_t wrong = (inside(fit_height) ? 0u : 1u) + (std::isfinite(fit_room) && fit_room <= room + 1.0e-9 ? 0u : 1u);
    std::printf("figure_stature: recipe fit %.4f m within %.4f m\n", fit_height, fit_room);
    tile_acc::record(trace, "wrong", static_cast<float>(wrong));

    // the stand-in body of the scene, in the code without its comments
    const std::string scene = chain_code(stature_file("adapter/ase-adp-godot/src/godot_figure_scene.cpp"));
    const double stand_in = stature_number(scene, "kFigureStandInHeight");
    std::printf("figure_stature: stand-in %.4f m\n", stand_in);
    tile_acc::record(trace, "wrong", inside(stand_in) ? 0.0f : 1.0f);

    // the build of the file: the fit is carried out, held against the recipe and checked on the written file
    const std::string build = stature_file("tools/ase-forge/ase-assgen/scripts/figure.py");
    uint32_t missing = 0u;
    for (const char* line : {"factor = fit_factor(fit, source_height)", "fit_height(rig, sources, factor)",
                             "fitted = crown_height(world_points(sources))"}) {
        if (!stature_has_line(build, line)) {
            std::printf("figure_stature: figure.py lacks the step %s\n", line);
            ++missing;
        }
    }
    if (build.find("distant, widen, factor)}") == std::string::npos) {
        std::printf("figure_stature: figure.py does not hold the written file against the fit\n");
        ++missing;
    }
    tile_acc::record(trace, "wrong", static_cast<float>(missing));
    return trace;
}

}  // namespace ase::adp::godot::test

