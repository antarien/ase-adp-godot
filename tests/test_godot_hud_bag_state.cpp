/**
 * ASE ADAPTER TESTS - THE SPOIL RING OF THE BAG, WITHOUT GODOT
 *
 * @file        test_godot_hud_bag_state.cpp
 * @design      DSGN_067
 * @brief       Pins how the spoil ring ESTRAGO around the food of the bag is drawn, the condition bar of the chosen
 *              thing and that an open bag window closes every other flag, as PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2
 *              rows 19b, 19g and 142 order them
 * @description Host test ase-adp-godot-bagstate-test. The spoil ring (SurvivalSpoilRing::draw,
 *              godot_hud_survival_spoil_ring.cpp) strokes its arc in DOMAIN_ALERT, as thick as the arcs water and
 *              growth of the FocusRing (hud_focus_arc_width), and its word ESTRAGO stands 6 units (12 lg) higher than
 *              the mockup's cy - 22, size kept (row 19b, Jan 27.11. 18:08). Every measure is read from SHA's theme.css
 *              in the tree, the one source the stage turns into design_tokens.json, and the colour and token names
 *              from the drawer's source, so a moved token or a reverted colour fails here and never only in the
 *              window. While the pack or the pouch stands open the view mark BagWindow::MARK_OPEN holds and the rules
 *              hud.modes.hides of vivarium_start.json leave the flags of the body and a sign's open reading out, the
 *              pictograms stay; a tapped sign closes the pack and an opened pack ends the sign's reading (row 142,
 *              R1.2, R1.6). The resolution itself is pinned in test_godot_hud_context_resolver.cpp. A flag keeps across
 *              the change of camera and a press whose release the figure took never fires its long press (row 16a,
 *              runs 20261129-204717 and 20261129-205415): the chain from the view's input to VivariumHud::tick is read
 *              in its sources. A toast covers the shaded activity bars and skill rings only while it stands, on the
 *              clock every toast is posted on (B1441, B1450): the composer reads Toast::standing on wall_, never
 *              Toast::posted, which stays true after the first toast of a session, and a drop posts its toast on
 *              wall_ as well. A touch on a skill ring or its word shows the ring's hint (F1396, EXT.2): the hit asks
 *              SkillRings::hit on the top band before the sky arc, the act posts texts.hud.skill_ring.dcd_hint or
 *              acd_hint as a toast in DOMAIN_TIME, and both words stand in the HUD's word files of SHA. Pure
 *              computation, no Godot type.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-29
 * @modified    2026-12-27
 * @version     00.00.01.00007 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_vivarium_hud_carry_spoil_pure.hpp>
#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>

#include <cstdint>
#include <cstdlib>
#include <string>
#include <vector>

namespace {

// a file of the tree, from the adapter's folder
std::string tree_text(const char* relative) {
    const std::string adapter = std::string(ASE_ADP_GODOT_DIR);
    return ase::fileio::read_text(ase::fileio::path_join(adapter, relative));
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

}  // namespace

TEST_CASE("EXT_2 row 19b: the spoil arc is red and as thick as the FocusRing's arcs, ESTRAGO stands 12 lg higher") {
    const std::string theme = tree_text("../../clients/sha-client-web/sha-web-styles/src/theme.css");
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");
    const std::string ring = tree_text("src/godot_hud_survival_spoil_ring.cpp");
    REQUIRE_MESSAGE(!ring.empty(), "src/godot_hud_survival_spoil_ring.cpp");

    bool found = false;
    const double centre_y = token(theme, "hud-survival-food-centre-y", found);
    REQUIRE(found);
    const double word_y = token(theme, "hud-survival-food-word-y", found);
    REQUIRE(found);
    const double word_size = token(theme, "hud-survival-food-word-size", found);
    REQUIRE(found);
    const double arc_width = token(theme, "hud-focus-arc-width", found);
    REQUIRE(found);

    // the word: the mockup's cy - 22 raised by at least 5 units, Jan's 12 lg = 6 units; size 6 kept
    CHECK(centre_y - word_y == doctest::Approx(28.0));
    CHECK(centre_y - word_y - 22.0 >= 5.0);
    CHECK(word_size == doctest::Approx(6.0));

    // the arc: as thick as the arcs water and growth (2.4), no own stroke token left beside it
    CHECK(arc_width == doctest::Approx(2.4));
    token(theme, "hud-survival-food-line", found);
    CHECK_FALSE(found);
    CHECK(ring.find("\"hud_focus_arc_width\"") != std::string::npos);
    CHECK(ring.find("\"hud_survival_food_line\"") == std::string::npos);

    // the colour: the arc in DOMAIN_ALERT, the word still in DOMAIN_GROUND
    CHECK(ring.find("theme.color(\"DOMAIN_ALERT\", alert_)") != std::string::npos);
    CHECK(ring.find("spoil_ * GODOT_RING_TURN_DEG, alert_, line_, style)") != std::string::npos);
    CHECK(ring.find("word.color = ground_;") != std::string::npos);
}

TEST_CASE("EXT_2 row 19g: the chosen thing carries condition bar 1 with its number, the spoil of food from the engine") {
    const std::string theme = tree_text("../../clients/sha-client-web/sha-web-styles/src/theme.css");
    REQUIRE_MESSAGE(!theme.empty(), "clients/sha-client-web/sha-web-styles/src/theme.css");
    bool found = false;
    // the number stands in the size of the FPS number (row 1c), the smallest allowed
    const double size = token(theme, "hud-item-cond-size", found);
    REQUIRE(found);
    const double fps = token(theme, "hud-band-rate-size", found);
    REQUIRE(found);
    CHECK(size == fps);
    // the bar is slim: narrower than the dashed frame's padding round the chosen thing
    const double width = token(theme, "hud-item-cond-w", found);
    REQUIRE(found);
    const double pad = token(theme, "hud-item-select-pad", found);
    REQUIRE(found);
    CHECK(width > 0.0);
    CHECK(width < pad);
    token(theme, "hud-item-cond-dx", found);
    CHECK(found);
    token(theme, "hud-item-cond-line", found);
    CHECK(found);
    token(theme, "hud-item-cond-text-dx", found);
    CHECK(found);

    // the number's word stands in all three languages of SHA
    for (const char* language : {"de", "en", "pt-br"}) {
        const std::string path =
            std::string("../../clients/sha-client-web/sha-web-translations/hud/") + language + ".yaml";
        const std::string words = tree_text(path.c_str());
        REQUIRE_MESSAGE(!words.empty(), language);
        CHECK_MESSAGE(words.find("item_condition: \"{n}\"") != std::string::npos, language);
    }

    // the chain: the gear record's spoil (ENT_FOOD_ROT_LEVEL) and wear (HUB_EQP_ITEM_WEAR, N0643) into the gear view,
    // to the carried thing, into the bag (F1615)
    const std::string keys = tree_text("src/godot_host_figure_resource_manager.hpp");
    REQUIRE(!keys.empty());
    CHECK(keys.find("kFigureKeySpoil = \"spoil\"") != std::string::npos);
    CHECK(keys.find("kFigureKeyWear = \"wear\"") != std::string::npos);
    CHECK(keys.find("kFigureKeyPiece = \"piece\"") != std::string::npos);
    const std::string record = tree_text("src/godot_host_figure_resource_manager.cpp");
    REQUIRE(!record.empty());
    CHECK(record.find("out.spoil = spoil;") != std::string::npos);
    CHECK(record.find("out.wear = wear;") != std::string::npos);
    const std::string spoil = tree_text("src/godot_vivarium_hud_carry_spoil.cpp");
    REQUIRE(!spoil.empty());
    // two passes: the spoil over the pieces of food, then the wear over the pieces that are no food, the second only
    // for the carried things the first named no food
    CHECK(spoil.find("spoil_match(food, bearer, things, ambiguous)") != std::string::npos);
    CHECK(spoil.find("spoil_match(worn, bearer, things, ambiguous_worn)") != std::string::npos);
    CHECK(spoil.find("things[index].carried && !carried_[index].food") != std::string::npos);
    // carried means on the body: never a thing on the ground or at the tool place
    CHECK(spoil.find("!thing.rack && !same_place(thing.place, GODOT_HUD_PLACE_GROUND)") != std::string::npos);
    const std::string frame = tree_text("src/godot_vivarium_hud_carry_frame.cpp");
    REQUIRE(!frame.empty());
    CHECK(frame.find("bag.condition_shown = thing.food || thing.worn;") != std::string::npos);
    CHECK(frame.find("bag.condition = thing.food ? thing.spoil : thing.wear;") != std::string::npos);
    const std::string world = tree_text("src/godot_vivarium_hud_world.cpp");
    REQUIRE(!world.empty());
    // only the led figure's pieces count; without a led figure none does
    CHECK(world.find("figure_state_.figure_controls_.led_known ? figure_state_.figure_controls_.led") !=
          std::string::npos);
    // a carried thing that is no food and took no wear is a marked gap of the bridge, never a constant in its place
    // (N0643), and so is a kind the port cannot pair (N0644)
    CHECK(world.find("open_gap(VivariumCarryBridge::GAP_WEAR") != std::string::npos);
    CHECK(world.find("unworn > 0u") != std::string::npos);
    CHECK(world.find("open_gap(VivariumCarryBridge::GAP_PIECE") != std::string::npos);

    // the bar only for the chosen thing, in DOMAIN_ALERT, its number as whole per cent
    const std::string contents = tree_text("src/godot_hud_bag_contents.cpp");
    REQUIRE(!contents.empty());
    CHECK(contents.find("thing.condition_shown && !view.selected.empty() && view.selected == thing.key") !=
          std::string::npos);
    CHECK(contents.find("theme.color(\"DOMAIN_ALERT\", cond_ink_)") != std::string::npos);
    CHECK(contents.find("hud_percent(") != std::string::npos);
}

TEST_CASE("EXT_2 row 19g: a spoil goes only to the led figure's carried thing, never to another being's or piece's") {
    using ase::adp::godot::SpoilPiece;
    using ase::adp::godot::SpoilThing;
    using ase::adp::godot::spoil_match;
    const uint32_t led = 7u;
    const uint32_t other = 9u;
    const uint32_t bread = 101u;
    const uint32_t berry = 202u;
    const uint32_t apple = 303u;
    uint32_t ambiguous = 0u;

    // one piece of the led figure, one carried thing of its kind: the pair is certain
    std::vector<SpoilThing> things(1);
    things[0].kind = bread;
    things[0].carried = true;
    CHECK(spoil_match({SpoilPiece{led, bread, 0.4}}, led, things, ambiguous) == 1u);
    CHECK(things[0].food);
    CHECK(things[0].spoil == doctest::Approx(0.4));
    CHECK(ambiguous == 0u);

    // another figure's bread never reaches the led figure's bag; the led figure's own piece does
    CHECK(spoil_match({SpoilPiece{other, bread, 0.9}, SpoilPiece{led, bread, 0.2}}, led, things, ambiguous) == 1u);
    CHECK(things[0].spoil == doctest::Approx(0.2));
    CHECK(spoil_match({SpoilPiece{other, bread, 0.9}}, led, things, ambiguous) == 0u);
    CHECK_FALSE(things[0].food);
    CHECK(things[0].spoil == doctest::Approx(0.0));

    // a thing on the ground or at the tool place takes none, even of the led figure's kind
    things[0].carried = false;
    CHECK(spoil_match({SpoilPiece{led, bread, 0.4}}, led, things, ambiguous) == 0u);
    CHECK_FALSE(things[0].food);

    // two pieces or two carried things of one kind: no identity pairs them (N0644), no bar, the kind counts ambiguous
    std::vector<SpoilThing> bag(3);
    bag[0].kind = berry;
    bag[0].carried = true;
    bag[1].kind = berry;
    bag[1].carried = true;
    bag[2].kind = apple;
    bag[2].carried = true;
    CHECK(spoil_match({SpoilPiece{led, berry, 0.1}, SpoilPiece{led, apple, 0.6}}, led, bag, ambiguous) == 1u);
    CHECK(ambiguous == 1u);
    CHECK_FALSE(bag[0].food);
    CHECK_FALSE(bag[1].food);
    CHECK(bag[2].food);
    CHECK(bag[2].spoil == doctest::Approx(0.6));
    std::vector<SpoilThing> one(1);
    one[0].kind = apple;
    one[0].carried = true;
    CHECK(spoil_match({SpoilPiece{led, apple, 0.3}, SpoilPiece{led, apple, 0.8}}, led, one, ambiguous) == 0u);
    CHECK(ambiguous == 1u);
    CHECK_FALSE(one[0].food);
}

TEST_CASE("EXT_2 row 19g: a thing that knows its piece (N0644) takes that piece's share, two of one kind each their own") {
    using ase::adp::godot::SpoilPiece;
    using ase::adp::godot::SpoilThing;
    using ase::adp::godot::spoil_match;
    const uint32_t led = 7u;
    const uint32_t other = 9u;
    const uint32_t berry = 202u;
    uint32_t ambiguous = 0u;

    // two berries of the led figure, each knowing the host's id of its piece: no kind is ambiguous, each its own share
    std::vector<SpoilThing> known(2);
    known[0].kind = berry;
    known[0].carried = true;
    known[0].piece = 41u;
    known[1].kind = berry;
    known[1].carried = true;
    known[1].piece = 42u;
    CHECK(spoil_match({SpoilPiece{led, berry, 0.7, 42u}, SpoilPiece{led, berry, 0.1, 41u}}, led, known, ambiguous) ==
          2u);
    CHECK(ambiguous == 0u);
    CHECK(known[0].food);
    CHECK(known[0].spoil == doctest::Approx(0.1));
    CHECK(known[1].food);
    CHECK(known[1].spoil == doctest::Approx(0.7));

    // the id pairs only the led figure's piece: another being's piece of the same id never reaches the bag
    CHECK(spoil_match({SpoilPiece{other, berry, 0.9, 41u}, SpoilPiece{led, berry, 0.3, 42u}}, led, known, ambiguous) ==
          1u);
    CHECK_FALSE(known[0].food);
    CHECK(known[1].spoil == doctest::Approx(0.3));

    // a piece an id took is out of the pairing by kind: the thing without an id finds no other berry and stays bare
    std::vector<SpoilThing> mixed(2);
    mixed[0].kind = berry;
    mixed[0].carried = true;
    mixed[0].piece = 41u;
    mixed[1].kind = berry;
    mixed[1].carried = true;
    CHECK(spoil_match({SpoilPiece{led, berry, 0.5, 41u}}, led, mixed, ambiguous) == 1u);
    CHECK(mixed[0].spoil == doctest::Approx(0.5));
    CHECK_FALSE(mixed[1].food);
    CHECK(ambiguous == 0u);
}

TEST_CASE("EXT_2 row 142: an open bag window closes every other flag, a sign's reading closes the window") {
    const std::string start = tree_text("../../clients/avt-client-android/config/vivarium_start.json");
    REQUIRE_MESSAGE(!start.empty(), "clients/avt-client-android/config/vivarium_start.json");
    const std::string compose = tree_text("src/godot_hud_compose.cpp");
    REQUIRE_MESSAGE(!compose.empty(), "src/godot_hud_compose.cpp");
    const std::string act = tree_text("src/godot_hud_compose_act.cpp");
    REQUIRE_MESSAGE(!act.empty(), "src/godot_hud_compose_act.cpp");
    const std::string window = tree_text("include/ase/adp/godot/godot_hud_bag_window.hpp");
    REQUIRE_MESSAGE(!window.empty(), "include/ase/adp/godot/godot_hud_bag_window.hpp");

    // the rule is data: the flags of the body and a sign's open reading leave the mode while the window is open,
    // beside the inventory rule of the debug drawer that stood before (positive control)
    CHECK(start.find("\"inventory\": [\"debug_on\", \"drawer_open\"]") != std::string::npos);
    CHECK(start.find("\"body\": [\"bag_open\"]") != std::string::npos);
    CHECK(start.find("\"sign_open\": [\"bag_open\"]") != std::string::npos);
    CHECK(start.find("\"focus\": [\"bag_open\"]") != std::string::npos);  // the plant card and its fan (R1.6)
    CHECK(start.find("\"markers\": [\"bag_open\"]") == std::string::npos);  // the pictograms stay

    // the mark is the window's, the composition lays it while the pack or the pouch stands open
    CHECK(window.find("MARK_OPEN = \"bag_open\"") != std::string::npos);
    CHECK(compose.find("if (window_.pack_open() || window_.pouch_open()) {") != std::string::npos);
    CHECK(compose.find("state.marks.push_back(BagWindow::MARK_OPEN);") != std::string::npos);

    // at most one flag open (R1.2): a tapped sign closes the pack, an opened pack ends the sign's reading
    CHECK(act.find("if (window_.pack_open()) {\n            window_.toggle_pack();") != std::string::npos);
    // an opened pack or pouch ends sign, focus, rack, sky and sys (R1.6 names all five)
    CHECK(act.find("if (window_.pack_open() && (mode_ == MODE_SIGN || mode_ == MODE_FOCUS || mode_ == MODE_RACK ||\n"
                   "                                    mode_ == MODE_SKY || mode_ == MODE_SYS)) {\n            "
                   "set_mode(GODOT_HUD_MODE_REST);") != std::string::npos);
    CHECK(act.find("if (window_.pouch_open() && (mode_ == MODE_SIGN || mode_ == MODE_FOCUS || mode_ == MODE_RACK ||\n"
                   "                                         mode_ == MODE_SKY || mode_ == MODE_SYS)) {\n"
                   "                set_mode(GODOT_HUD_MODE_REST);") != std::string::npos);
    // the reverse: entering rack, sky or sys closes the pack and the pouch, on every path into those modes
    const std::size_t entry = compose.find("void VivariumHud::set_mode(const std::string& name) {");
    REQUIRE(entry != std::string::npos);
    const std::string body = compose.substr(entry, compose.find("\n}\n", entry) - entry);
    CHECK(body.find("if (changed && (mode_ == MODE_RACK || mode_ == MODE_SKY || mode_ == MODE_SYS)) {") !=
          std::string::npos);
    CHECK(body.find("window_.toggle_pack();") != std::string::npos);
    CHECK(body.find("window_.close_pouch();") != std::string::npos);
    // the rule moves the mode only where its ground is gone (resolve), never into rack, sky or sys: the paths in are
    // the user's acts, and each one runs through set_mode
    CHECK(act.find("set_mode(MODE_RACK);") != std::string::npos);
    CHECK(act.find("std::string(MODE_SKY)") != std::string::npos);
    const std::string gesture = tree_text("src/godot_hud_compose_gesture.cpp");
    REQUIRE(!gesture.empty());
    CHECK(gesture.find("set_mode(rail ? MODE_SYS : MODE_RACK);") != std::string::npos);
    // a tapped birch opens the plant card as the one flag: the pack and the pouch close
    const std::size_t tree = act.find("} else if (same(a, ACT_TREE)) {");
    REQUIRE(tree != std::string::npos);
    const std::size_t next = act.find("} else if", tree + 1);
    const std::string branch = act.substr(tree, next - tree);
    CHECK(branch.find("window_.toggle_pack();") != std::string::npos);
    CHECK(branch.find("window_.close_pouch();") != std::string::npos);
    // the view's own flags close with a tap on the bag (B1146): body, rest, fire, air and water are no mode of the
    // composition, so the press of the view closes them when the tap names the bag; the bag tap itself runs on
    const std::string flag = tree_text("src/godot_vivarium_hud_flag.cpp");
    REQUIRE_MESSAGE(!flag.empty(), "src/godot_vivarium_hud_flag.cpp");
    const std::size_t press = flag.find("void VivariumView::hud_flag_press(");
    REQUIRE(press != std::string::npos);
    const std::string pressed = flag.substr(press, flag.find("\n}\n", press) - press);
    CHECK(pressed.find("if (acted(hit.act, GODOT_HUD_ACT_PACK_CLOSE) && hud_flagged()) {\n"
                       "        hud_flags_close(\"by the bag window\");") != std::string::npos);
    // the positive control: the close beside the flags stands in the same body
    CHECK(pressed.find("hud_flags_close(\"by a tap beside\");") != std::string::npos);
    // B1147: a ground tap the HUD answers itself (the can at the brook, the planter, a dropped choice) is no tap on
    // the fire; the view names the same three branches act() takes under ACT_GROUND
    CHECK(pressed.find("(on_ground && !answers_ground(hud_state_.hud_))") != std::string::npos);
    CHECK(flag.find("return !hud.selected().empty() || hud.mode() == GODOT_HUD_MODE_SOW || "
                    "hud.mode() == GODOT_HUD_MODE_WATER;") != std::string::npos);
    CHECK(act.find("} else if (mode_ == GODOT_HUD_MODE_WATER) {\n            ask.kind = VivariumHudRequest::ASK_BROOK;") !=
          std::string::npos);
}

TEST_CASE("EXT_2 row 16a: a flag keeps across cam.mode, a release the figure took never fires the HUD's long press") {
    const std::string flag = tree_text("src/godot_vivarium_hud_flag.cpp");
    REQUIRE_MESSAGE(!flag.empty(), "src/godot_vivarium_hud_flag.cpp");
    const std::string input = tree_text("src/godot_vivarium_input.cpp");
    REQUIRE_MESSAGE(!input.empty(), "src/godot_vivarium_input.cpp");
    const std::string gesture = tree_text("src/godot_hud_compose_gesture.cpp");
    REQUIRE_MESSAGE(!gesture.empty(), "src/godot_hud_compose_gesture.cpp");
    const std::string hud = tree_text("src/godot_vivarium_hud.cpp");
    REQUIRE_MESSAGE(!hud.empty(), "src/godot_vivarium_hud.cpp");
    const std::string frame = tree_text("include/ase/adp/godot/godot_hud_compose_frame.hpp");
    REQUIRE_MESSAGE(!frame.empty(), "include/ase/adp/godot/godot_hud_compose_frame.hpp");

    // a press on cam.mode is never beside a flag: the HUD's hit names nothing there (hud tap act=none), the switch does
    CHECK(flag.find("const bool on_switch = figure.led_known && figure.cam_switch.hit(point);") != std::string::npos);
    CHECK(flag.find("const bool on_world = !on_switch && (hit.act == nullptr ||") != std::string::npos);
    // positive control: a tap beside in the world still closes the open flag
    CHECK(flag.find("hud_flags_close(\"by a tap beside\");") != std::string::npos);

    // the release figure_input keeps ends the HUD's press: the view marks it on the frame, inside the figure's branch
    const std::size_t taken = input.find("if (figure_input(local)) {");
    REQUIRE(taken != std::string::npos);
    const std::string branch = input.substr(taken, input.find("\n    }\n", taken) - taken);
    CHECK(branch.find("hud_state_.hud_down_ = false;") != std::string::npos);
    CHECK(branch.find("hud_state_.hud_now_.press_taken = true;") != std::string::npos);
    CHECK(branch.find("!touch->is_pressed()") != std::string::npos);  // only a release, never a press or a move
    CHECK(branch.find("!mouse->is_pressed()") != std::string::npos);

    // the mark survives a fill of the frame and starts unset
    CHECK(frame.find("bool press_taken = false;") != std::string::npos);
    CHECK(hud.find("hud_state_.hud_now_.press_taken = press_taken;") != std::string::npos);

    // tick lets the press go before it reads the long press, and clears the mark
    const std::size_t tick = gesture.find("bool VivariumHud::tick(");
    REQUIRE(tick != std::string::npos);
    const std::size_t let_go = gesture.find("if (now.press_taken) {\n        press_ = HudPress{};\n        now.press_taken = false;", tick);
    const std::size_t long_press = gesture.find("if (press_.down && press_.long_after > 0.0", tick);
    REQUIRE(let_go != std::string::npos);
    REQUIRE(long_press != std::string::npos);
    CHECK(let_go < long_press);
    // counter-check: the long press itself stays and still opens the tool place or the system ring
    CHECK(gesture.find("set_mode(rail ? MODE_SYS : MODE_RACK);") != std::string::npos);
}

TEST_CASE("B1441: a toast flattens the shaded bars and rings only while it stands, on the clock it was posted on") {
    const std::string compose = tree_text("src/godot_hud_compose.cpp");
    REQUIRE_MESSAGE(!compose.empty(), "src/godot_hud_compose.cpp");
    const std::string gesture = tree_text("src/godot_hud_compose_gesture.cpp");
    REQUIRE_MESSAGE(!gesture.empty(), "src/godot_hud_compose_gesture.cpp");
    const std::string toast_head = tree_text("include/ase/adp/godot/godot_hud_toast.hpp");
    REQUIRE_MESSAGE(!toast_head.empty(), "include/ase/adp/godot/godot_hud_toast.hpp");
    const std::string toast = tree_text("src/godot_hud_toast.cpp");
    REQUIRE_MESSAGE(!toast.empty(), "src/godot_hud_toast.cpp");

    // the toast stands from its post for hud_toast_ms and then goes; posted() stays true for the rest of the session
    CHECK(toast_head.find("bool standing(double now) const { return posted_ && now < until_; }") != std::string::npos);
    CHECK(toast.find("until_ = now + stands_;") != std::string::npos);

    // the composer's rule: bars and rings draw flat while a window, a drag, a standing toast or the debug view covers
    // them, and the toast is asked on wall_, the clock every other toast of the HUD is posted on
    const std::size_t rule = compose.find("const bool covered = ");
    REQUIRE(rule != std::string::npos);
    const std::string covered = compose.substr(rule, compose.find(';', rule) - rule);
    CHECK(covered.find("toast_.standing(wall_)") != std::string::npos);
    CHECK(covered.find("toast_.posted()") == std::string::npos);
    CHECK(covered.find("window_.pack_open()") != std::string::npos);  // positive control: the windows still cover
    CHECK(covered.find("debug_on_") != std::string::npos);
    CHECK(compose.find("now.bars.flat = covered;") != std::string::npos);
    CHECK(compose.find("now.skill.flat = covered;") != std::string::npos);

    // a drop posts its toast on wall_ too (B1450): on the capped HUD clock it stood shorter than hud_toast_ms
    CHECK(gesture.find("drag_.release(now.drag, toast_, wall_, let_go, failed)") != std::string::npos);
    CHECK(gesture.find("drag_.release(now.drag, toast_, clock,") == std::string::npos);
}

TEST_CASE("F1398: the real bonuses stand one line each above the streak, their words in SHA (EXT.4 item 3)") {
    const std::string draw = tree_text("src/godot_hud_activity_goal_draw.cpp");
    const std::string words_pt = tree_text("../../clients/sha-client-web/sha-web-translations/hud/pt-br.yaml");
    REQUIRE(!draw.empty());
    const std::size_t streak = draw.find("streak_.draw(canvas, frame, line);");
    const std::size_t bonuses = draw.find("activity_goal_bonuses(goal, bonuses_);");
    REQUIRE(streak != std::string::npos);
    REQUIRE(bonuses != std::string::npos);
    CHECK(streak < bonuses);  // the bonuses stack above the streak, never under it
    CHECK(draw.find("bonus_[which].draw(canvas, frame, line);") != std::string::npos);
    // the keys stand by GODOT_RSM_BONUS_* in the plan's order: next level, rule L01, level save
    const std::size_t next = draw.find("GODOT_RSM_GOAL_KEY_NEXT_LEVEL, GODOT_RSM_GOAL_KEY_RULE_L01");
    const std::size_t save = draw.find("GODOT_RSM_GOAL_KEY_LEVEL_SAVE};");
    REQUIRE(next != std::string::npos);
    REQUIRE(save != std::string::npos);
    CHECK(next < save);
    CHECK(draw.find("HudPortValue{\"level\", level}") != std::string::npos);
    for (const char* key : {"rsm_goal_next_level:", "rsm_goal_rule_l01:", "rsm_goal_level_save:"}) {
        CHECK(words_pt.find(key) != std::string::npos);
    }
}

TEST_CASE("F1396: a touch on a skill ring shows its hint as a toast, the ring's word in SHA (EXT.2)") {
    const std::string hit = tree_text("src/godot_hud_compose_hit.cpp");
    const std::string act = tree_text("src/godot_hud_compose_act.cpp");
    const std::string rings = tree_text("src/godot_hud_skill_rings_draw.cpp");
    const std::string types = tree_text("include/ase/adp/godot/rsm/types.hpp");
    const std::string words_de = tree_text("../../clients/sha-client-web/sha-web-translations/hud/de.yaml");
    const std::string words_pt = tree_text("../../clients/sha-client-web/sha-web-translations/hud/pt-br.yaml");
    REQUIRE(!hit.empty());
    REQUIRE(!act.empty());
    REQUIRE(!rings.empty());
    // the hit asks the rings on the top band, before the sky arc that stands beside them
    const std::size_t ring_hit = hit.find("rings_.hit(point - ::godot::Vector2(0.0f, static_cast<float>(cover_.head)), which)");
    const std::size_t arc_hit = hit.find("arc_.hit(point - ");
    REQUIRE(ring_hit != std::string::npos);
    REQUIRE(arc_hit != std::string::npos);
    CHECK(ring_hit < arc_hit);
    CHECK(hit.find("out.act = GODOT_RSM_ACT_RING;") != std::string::npos);
    // the rings answer from the squares they drew last, never from a fixed place
    CHECK(rings.find("bool SkillRings::hit(") != std::string::npos);
    CHECK(rings.find("drawn_[index].has_point(point)") != std::string::npos);
    // the act posts the ring's hint as a toast on the wall clock every toast stands on
    CHECK(act.find("same(a, GODOT_RSM_ACT_RING)") != std::string::npos);
    CHECK(act.find("GODOT_RSM_RING_HINT_COLOUR, wall_, failed)") != std::string::npos);
    CHECK(types.find("GODOT_RSM_RING_HINT_DCD = \"skill_ring.dcd_hint\"") != std::string::npos);
    CHECK(types.find("GODOT_RSM_RING_HINT_ACD = \"skill_ring.acd_hint\"") != std::string::npos);
    CHECK(types.find("GODOT_RSM_RING_HINT_COLOUR = \"DOMAIN_TIME\"") != std::string::npos);
    // both hints stand in the word files the stage turns into texts.hud
    CHECK(words_de.find("skill_ring.dcd_hint:") != std::string::npos);
    CHECK(words_de.find("skill_ring.acd_hint:") != std::string::npos);
    CHECK(words_pt.find("skill_ring.dcd_hint:") != std::string::npos);
    CHECK(words_pt.find("skill_ring.acd_hint:") != std::string::npos);
}
