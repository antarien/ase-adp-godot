/**
 * ASE ADAPTER TESTS - A WAITING LINE READIES A BUDGET A FRAME BEFORE IT SHOWS, WITHOUT GODOT
 *
 * @file        test_godot_hud_ui_warm.cpp
 * @design      DSGN_067
 * @brief       Pins the readying budget of a frame and the held clock of a waiting layer (P0777)
 * @description Host test ase-adp-godot-uiwarm-test. warm_take (godot_hud_ui_warm_pure.cpp) is called frame after frame
 *              with the budget of SHA's --ase-hud-text-warm-glyphs (16, as UiTextBlock::bind_face reads it): no frame
 *              takes more than the budget, the unit that opens a size stands alone in its frame, and the readying
 *              ends. warm_held is stepped on a clock of 0.5 s a frame: the layer's clock stands at 0 while a line is
 *              unready, runs from the frame they all are, and begins anew when the layer opens again. The line
 *              lengths are numbers of the test, on purpose: a layer of the arrival's shape, never a value of the
 *              adapter.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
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

#include <doctest/doctest.h>

#include <ase/adp/godot/godot_hud_ui_warm_pure.hpp>

#include <cstdint>
#include <vector>

namespace ase::adp::godot {

namespace {

constexpr int64_t kBudget = 16;     // --ase-hud-text-warm-glyphs 16
constexpr double kStep = 0.5;       // the clock moves in half seconds a frame
constexpr double kRowDelay = 0.15;  // --ase-hud-arrive-row-delay 0.15: the first row's fade waits this long

/** One readying pass as UiTextBlock::step runs it: `chars` to shape, then as many glyphs to raster; the first unit
 *  of each part opens a size. */
struct Pass {
    int64_t chars = 0;
    int64_t shaped = 0;
    int64_t rastered = 0;
    bool opened = false;
    bool stroked = false;
};

/** One frame over `passes` in order with one budget: the units it took in `taken`; false where a unit that opened a
 *  size shared its frame with another unit. */
bool frame(std::vector<Pass>& passes, int64_t& taken) {
    int64_t budget = kBudget;
    taken = 0;
    bool alone = true;
    for (Pass& pass : passes) {
        while (budget > 0 && pass.shaped < pass.chars) {
            const bool fresh = !pass.opened;
            const int64_t before = taken;
            const int64_t take = warm_take(budget, kBudget, pass.chars - pass.shaped, fresh);
            if (take <= 0) {
                break;  // an open without a whole budget waits for the next frame, still fresh (UiTextBlock::step)
            }
            pass.opened = true;
            alone = alone && (!fresh || (before == 0 && budget == 0));
            pass.shaped += take;
            taken += take;
        }
        while (budget > 0 && pass.shaped == pass.chars && pass.rastered < pass.chars) {
            const bool fresh = !pass.stroked;
            const int64_t before = taken;
            const int64_t take = warm_take(budget, kBudget, pass.chars - pass.rastered, fresh);
            if (take <= 0) {
                break;
            }
            pass.stroked = true;
            alone = alone && (!fresh || (before == 0 && budget == 0));
            pass.rastered += take;
            taken += take;
        }
    }
    return alone;
}

bool done(const std::vector<Pass>& passes) {
    for (const Pass& pass : passes) {
        if (pass.rastered < pass.chars) {
            return false;
        }
    }
    return true;
}

}  // namespace

TEST_CASE("P0777: warm_take takes what the budget allows, a fresh size alone, nothing when spent") {
    int64_t budget = kBudget;
    CHECK(warm_take(budget, kBudget, 40, false) == kBudget);  // more wait than the budget holds: the whole budget
    CHECK(budget == 0);
    CHECK(warm_take(budget, kBudget, 40, false) == 0);  // spent: nothing more this frame

    budget = kBudget;
    CHECK(warm_take(budget, kBudget, 5, false) == 5);  // fewer wait: all of them, the rest stays for the next line
    CHECK(budget == kBudget - 5);
    CHECK(warm_take(budget, kBudget, 40, true) == 0);  // a size to open after other units: none, the frame is over
    CHECK(budget == 0);

    budget = kBudget;
    CHECK(warm_take(budget, kBudget, 40, true) == 1);  // a size to open from a whole budget: one unit, frame over
    CHECK(budget == 0);

    budget = kBudget;
    CHECK(warm_take(budget, kBudget, 0, true) == 0);  // nothing waits: no unit and no budget spent
    CHECK(budget == kBudget);
}

TEST_CASE("P0777: a waiting layer readies in slices, never more than the budget a frame, each opening alone") {
    // a layer of the arrival's shape: a title, a span, five rows of date, title and line, the play label
    std::vector<Pass> passes;
    for (const int64_t chars : std::vector<int64_t>{14, 22, 9, 12, 27, 9, 13, 25, 9, 11, 30, 9, 12, 26, 9, 14, 28, 8}) {
        Pass pass;
        pass.chars = chars;
        passes.push_back(pass);
    }
    int64_t units = 0;
    for (const Pass& pass : passes) {
        units += pass.chars + pass.chars;  // each character shaped once and its glyph rastered once
    }
    int frames = 0;
    int64_t spent = 0;
    while (!done(passes)) {
        int64_t taken = 0;
        CHECK(frame(passes, taken));
        CHECK(taken <= kBudget);
        CHECK(taken > 0);  // every frame moves the readying on
        spent += taken;
        ++frames;
        REQUIRE(frames < 1000);
    }
    CHECK(spent == units);
    // two openings a line, each alone in its frame and each ending at most one frame early before it, the rest in
    // whole budgets: the readying ends within that
    CHECK(frames <= static_cast<int>(passes.size()) * 4 + static_cast<int>(units / kBudget) + 1);
}

TEST_CASE("P0777: warm_take chained across the holders' passes never readies more than one budget a frame") {
    // the shape of VivariumHud::draw while the inventory layer is hidden: the hand, the bag icon, the bars (two
    // switch words and the sum), the toast and the windows as one chain of passes, each a face at one raster; the
    // budget handed on by reference in draw itself is pinned by the window run, this case pins warm_take's share
    std::vector<Pass> passes;
    for (const int64_t chars : std::vector<int64_t>{40, 40, 6, 5, 40, 40, 40, 40, 40, 40, 40, 40}) {
        Pass pass;
        pass.chars = chars;
        passes.push_back(pass);
    }
    int frames = 0;
    while (!done(passes)) {
        int64_t taken = 0;
        CHECK(frame(passes, taken));
        CHECK(taken <= kBudget);  // the chain never readies more than one budget in one frame
        CHECK(taken > 0);
        ++frames;
        REQUIRE(frames < 1000);
    }
    CHECK(done(passes));
}

TEST_CASE("P0777: a block readying two rasters in turn never ends, one block a raster does") {
    // UiTextBlock::warm and ::ready keep one pass and ask warm_begins whether it begins anew at the frame's raster:
    // a window face drawn at two sizes and readied by one block at both starts over at each, so it never ends
    // (BagWindow::ready gives every further size a block of its own)
    constexpr int64_t kTitle = 18;
    constexpr int64_t kLoad = 22;
    Pass shared;
    shared.chars = 40;
    int64_t shared_raster = 0;
    int64_t shared_done = 0;
    for (int count = 0; count < 200; ++count) {
        for (const int64_t raster : {kTitle, kLoad}) {
            if (shared_done == raster) {
                continue;  // UiTextBlock::warm returns before its step
            }
            if (warm_begins(shared_raster, shared_done, raster)) {
                shared = Pass();
                shared.chars = 40;
                shared_raster = raster;
            }
            std::vector<Pass> one{shared};
            int64_t taken = 0;
            frame(one, taken);
            shared = one.front();
            if (shared.rastered == shared.chars) {
                shared_done = raster;
            }
        }
    }
    CHECK(shared.rastered < shared.chars);
    CHECK(shared_done == 0);

    // one block a raster: the pass that readies its raster goes on where it stood and ends
    Pass own;
    own.chars = 40;
    int64_t own_raster = 0;
    int64_t own_done = 0;
    int frames = 0;
    while (own_done != kTitle) {
        if (warm_begins(own_raster, own_done, kTitle)) {
            own = Pass();
            own.chars = 40;
            own_raster = kTitle;
        }
        std::vector<Pass> one{own};
        int64_t taken = 0;
        CHECK(frame(one, taken));
        own = one.front();
        if (own.rastered == own.chars) {
            own_done = kTitle;
        }
        ++frames;
        REQUIRE(frames < 1000);
    }
    CHECK_FALSE(warm_begins(kTitle, 0, kTitle));    // readying this raster: goes on, never anew
    CHECK_FALSE(warm_begins(kTitle, kLoad, kLoad));  // ended at this raster: nothing begins
    CHECK(warm_begins(kTitle, 0, kLoad));            // another raster: begins anew
    CHECK(warm_begins(0, kTitle, kLoad));            // ended at another raster: begins anew
}

TEST_CASE("P0777: the layer's clock stands at 0 until its lines are ready, then the fades run in their order") {
    WarmHold hold;
    // the lines ready over three frames: elapsed 0.0, 0.5 and 1.0 hold the clock, so no fade has begun
    CHECK(warm_held(0.0 * kStep, false, hold) == doctest::Approx(0.0));
    CHECK(warm_held(1.0 * kStep, false, hold) == doctest::Approx(0.0));
    CHECK(warm_held(2.0 * kStep, false, hold) == doctest::Approx(0.0));
    // all ready at elapsed 1.5: the clock runs from the last unready frame on
    CHECK(warm_held(3.0 * kStep, true, hold) == doctest::Approx(kStep));
    CHECK(warm_held(4.0 * kStep, true, hold) == doctest::Approx(2.0 * kStep));
    CHECK(warm_held(5.0 * kStep, true, hold) == doctest::Approx(3.0 * kStep));
    // an unready frame between (new words of a row) stands the clock again, and it runs on from there
    CHECK(warm_held(6.0 * kStep, false, hold) == doctest::Approx(0.0));
    CHECK(warm_held(7.0 * kStep, true, hold) == doctest::Approx(kStep));
}

TEST_CASE("P0777: a layer opened anew begins its clock again, and lines readied before wait on nothing") {
    WarmHold hold;
    CHECK(warm_held(0.0, false, hold) == doctest::Approx(0.0));
    CHECK(warm_held(kStep, false, hold) == doctest::Approx(0.0));
    CHECK(warm_held(4.0 * kStep, true, hold) == doctest::Approx(3.0 * kStep));
    // the keeper leaves and returns: the arrival opens again at 0 with its lines still ready at their raster
    CHECK(warm_held(0.0, true, hold) == doctest::Approx(0.0));
    CHECK(warm_held(kStep, true, hold) == doctest::Approx(kStep));
    // the first row's fade waits kRowDelay on the held clock: under it in the first frame, past it from the second
    CHECK(warm_held(2.0 * kStep, true, hold) > kRowDelay);
}

}  // namespace ase::adp::godot
