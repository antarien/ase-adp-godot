/**
 * ASE ADAPTER TESTS - THE VERBS OF THE HAND NEVER OVERLAP
 *
 * @file        test_godot_hud_hand_verbs.cpp
 * @design      DSGN_067
 * @brief       Pins that the verb chips above the hand stand apart and that each label stands above its own chip
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 U.10 point P-d (verbs of the hand without overlap). HandMode::draw
 *              puts each verb of the held thing at hand_verb_angle on an arc of hud_hand_verb_distance above the hand,
 *              a chip of hud_hand_verb_radius, its label hud_hand_verb_label_dy above the chip's centre. The test
 *              reads these tokens from SHA's theme.css in the tree and measures, for one, two and three verbs, the
 *              straight distance between the centres of two neighbouring chips on the arc, 2 d sin(|a - b| / 2): it
 *              is greater than one chip's diameter, so no two chips overlap. The label of a chip stands with its
 *              baseline above the chip's top. Whether two labels overlap each other depends on the width of their
 *              words and is judged by the picture probe vivarium_acceptance.py:ground_verbs (verdict U10d). Pure
 *              computation and one read of the theme.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-04
 * @modified    2026-12-04
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_hand_verbs_pure.hpp>
#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <string>

namespace {

// SHA's theme in the tree, from the adapter's folder: the file the stage reads the tokens of
std::string theme_text() {
    const std::string adapter = ase::fileio::parent_of(ase::fileio::parent_of(__FILE__));
    return ase::fileio::read_text(
        ase::fileio::path_join(adapter, "../../clients/sha-client-web/sha-web-styles/src/theme.css"));
}

// the number of the custom property "--ase-<name>: <number>;" in the theme; found is false without it
double token(const std::string& theme, const std::string& name, bool& found) {
    const std::string key = "--ase-" + name + ":";
    const std::size_t at = theme.find(key);
    found = at != std::string::npos;
    if (!found) {
        return 0.0;
    }
    return std::strtod(theme.c_str() + at + key.size(), nullptr);
}

// the straight distance between two points on a circle of radius `distance` at the angles `a` and `b` in degrees
double chord(double distance, double a, double b) {
    const double half = std::fabs(a - b) * 0.5 * 3.14159265358979323846 / 180.0;
    return 2.0 * distance * std::sin(half);
}

// the verb tokens of the hand
struct VerbTokens {
    double distance = 0.0;
    double radius = 0.0;
    double two = 0.0;
    double three = 0.0;
    double label_dy = 0.0;
};

VerbTokens read_tokens() {
    const std::string theme = theme_text();
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");
    VerbTokens tokens;
    bool found = false;
    tokens.distance = token(theme, "hud-hand-verb-distance", found);
    REQUIRE_MESSAGE(found, "--ase-hud-hand-verb-distance");
    tokens.radius = token(theme, "hud-hand-verb-radius", found);
    REQUIRE_MESSAGE(found, "--ase-hud-hand-verb-radius");
    tokens.two = token(theme, "hud-hand-verb-two-angle", found);
    REQUIRE_MESSAGE(found, "--ase-hud-hand-verb-two-angle");
    tokens.three = token(theme, "hud-hand-verb-three-angle", found);
    REQUIRE_MESSAGE(found, "--ase-hud-hand-verb-three-angle");
    tokens.label_dy = token(theme, "hud-hand-verb-label-dy", found);
    REQUIRE_MESSAGE(found, "--ase-hud-hand-verb-label-dy");
    REQUIRE(tokens.distance > 0.0);
    REQUIRE(tokens.radius > 0.0);
    return tokens;
}

}  // namespace

namespace ase::adp::godot {

TEST_CASE("EXT_2 U.10 P-d: one verb stands on top, two either side, three left, top and right") {
    const VerbTokens tokens = read_tokens();
    CHECK(hand_verb_angle(1u, 0u, tokens.two, tokens.three) == 0.0);
    CHECK(hand_verb_angle(2u, 0u, tokens.two, tokens.three) == -tokens.two);
    CHECK(hand_verb_angle(2u, 1u, tokens.two, tokens.three) == tokens.two);
    CHECK(hand_verb_angle(3u, 0u, tokens.two, tokens.three) == -tokens.three);
    CHECK(hand_verb_angle(3u, 1u, tokens.two, tokens.three) == 0.0);
    CHECK(hand_verb_angle(3u, 2u, tokens.two, tokens.three) == tokens.three);
}

TEST_CASE("EXT_2 U.10 P-d: two neighbouring verb chips stand further apart than one chip's diameter") {
    const VerbTokens tokens = read_tokens();
    const double diameter = 2.0 * tokens.radius;
    for (std::size_t count = 2u; count <= 3u; ++count) {
        for (std::size_t index = 1u; index < count; ++index) {
            const double left = hand_verb_angle(count, index - 1u, tokens.two, tokens.three);
            const double right = hand_verb_angle(count, index, tokens.two, tokens.three);
            const double apart = chord(tokens.distance, left, right);
            INFO("count " << count << ", chips " << index - 1u << " and " << index << ", centres " << apart
                          << " apart, diameter " << diameter);
            CHECK(apart > diameter);
        }
    }
}

TEST_CASE("EXT_2 U.10 P-d: the label of a verb chip stands with its baseline above the chip's top") {
    const VerbTokens tokens = read_tokens();
    INFO("label dy " << tokens.label_dy << ", chip radius " << tokens.radius);
    CHECK(tokens.label_dy < -tokens.radius);
}

}  // namespace ase::adp::godot
