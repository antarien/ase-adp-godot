/**
 * ASE ADAPTER TESTS - GODOT HOST SKILL PORTS
 *
 * @file        test_godot_host_skill.cpp
 * @design      DSGN_074
 * @brief       Pins what the skill ports of one game host carry: the learning entry of a working figure and its progress
 * @description MIG_ASE_SKILL_RSM B3 against the real bundle, with the configuration of test_godot_host_support.hpp
 *              and the figure and skill ports of the client's start configuration (test_godot_host_figure_support.hpp):
 *              a dig of the led figure is booked as its work, ase-skill keeps a learning entry for it, and
 *              ase-pl-avatar lays that entry on avatar.skill.v1 and its four measurements on avatar.skill.prg.v1 -
 *              the progress toward the next plateau (0 to 100), the smoothed rate of experience, the seconds the
 *              entry has been measured and the units of work booked while the session runs. read_skill_prgs joins
 *              the four to the entry by its id; the RSM table of the debug layer shows them in the rows PRG, VEL,
 *              MSR and VOL. PLAN_ASE_VIVARIUM_RSM_HUD_EXT adds the goal values tuc_left, tul_gain, slc_gain and
 *              slc_best to the same record and the event port avatar.skill.evt.v1 of the notice lane, read by
 *              read_skill_evts. Step 3 of that plan pins the perception stage: ase-skill computes it on the
 *              agriculture row of the figure, ase-pl-flora lays it on flora.skill.v1 under the key level, and
 *              read_skill_levels takes only a whole stage of at least one; the adapter computes none.
 *
 *              ONE GAME HOST PER RUN, in its own executable beside those of test_godot_host_figure.cpp and
 *              test_godot_host_camera.cpp, with the figure ports added to the shared configuration.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101305 - show skill progress
 * @actor       SS/PC
 * @created     2026-11-25
 * @modified    2026-12-02
 * @version     00.00.03.00008 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_figure_support.hpp"

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>
#include <ase/kernel/kernel_embedded_host.hpp>

#include <cmath>
#include <cstdint>

namespace ase::adp::godot {

using test::AdapterEnvironment;
using test::advance_frames;
using test::figure_environment;
using test::kFigureBoundFrames;
using test::the_figure;

namespace {

/** Metres beside the figure the stab at a corner lands, east and north (usecase:100411, booked as its work). */
constexpr double kStrokeOffsetM = 1.0;
/** The top of the progress toward the next plateau, HUB_SKL_RSM_PRG: progress_percent runs 0 to 100. */
constexpr double kPercentMax = 100.0;
/** The last kind of SKL_RSM_EVENT_* of ase-skill types.hpp: 6 the day streak grew by a world day. */
constexpr double kEventKindLast = 6.0;
/** Seconds of one frame of advance_frames. */
constexpr double kFrameSeconds = 0.25;
/** SKL_LEARNING_GRACE_SECONDS of ase-skill types.hpp: an entry without an action stops learning after this long. */
constexpr double kLearningGraceS = 60.0;
/**
 * Frames until the row stands once the player let the figure go: the bound of one answer of the host. The sign-off
 * ends the learning in the same tick (SkillOflTag, skill_ctl_sys.cpp), so the stage comes long before the grace
 * period of kLearningGraceS / kFrameSeconds frames would have ended.
 */
constexpr uint32_t kStageBoundFrames = kFigureBoundFrames;
/** The first and the last perception stage of PHASE_06_HUD: I words, III number. */
constexpr double kStageWords = 1.0;
constexpr double kStageNumber = 3.0;

}  // namespace

TEST_CASE("usecase:101305 show skill progress: the host offers the skill ports of the start configuration") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    // RED when: ase-pl-avatar offers no avatar.skill.prg.v1 - the rows PRG VEL MSR VOL of the RSM table stay a dash.
    CHECK(resources.skill_offered());
    CHECK(resources.skill_qnt_offered());
    CHECK(resources.skill_bar_offered());
    CHECK(resources.skill_prg_offered());
    // RED when: ase-pl-avatar offers no avatar.skill.evt.v1 - the notice lane of the HUD never hears of an event.
    CHECK(resources.skill_evt_offered());
    // RED when: ase-pl-avatar offers no avatar.skill.lvl.v1 - no real bonus ever stands over the bars (EXT.4 item 3).
    CHECK(resources.skill_lvl_offered());
    // RED when: ase-pl-avatar offers no avatar.skill.sess.v1 - a held bar draws no session curve (EXT.5).
    CHECK(resources.skill_sess_offered());
}

TEST_CASE("usecase:101305 show skill progress: the level, the bonuses and the sessions stand as ase-skill laid them") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    advance_frames(resources, kFigureBoundFrames);
    // lvl and next_lvl stand together or not at all; l01 and ssp_next are 0 or 1 where a record stood (NaN fails both).
    for (const VivariumSkillView& skill : resources.get_skills()) {
        CHECK(std::isnan(skill.lvl) == std::isnan(skill.next_lvl));
        CHECK((std::isnan(skill.l01) || skill.l01 == 0.0 || skill.l01 == 1.0));
        CHECK((std::isnan(skill.ssp_next) || skill.ssp_next == 0.0 || skill.ssp_next == 1.0));
    }
    // RED when: back leaves the ring - the newest session must be 0 and every other within len.
    for (const VivariumSkillSessView& session : resources.get_skill_sess()) {
        REQUIRE(session.len >= 1.0);
        CHECK(session.back >= 0.0);
        CHECK(session.back < session.len);
        CHECK(session.back == std::fmod(session.head - 1.0 - session.slot + session.len, session.len));
    }
}

TEST_CASE("usecase:101305 show skill progress: the learning entry of a digging figure carries its progress, rate, measured time and work") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    REQUIRE(resources.skill_prg_offered());
    const VivariumFigureView* first = the_figure(resources);
    REQUIRE(first != nullptr);
    const uint32_t figure = first->object_id;
    CHECK(resources.stroke_vertex(first->x + kStrokeOffsetM, first->z + kStrokeOffsetM, false, figure) ==
          ase::kernel::HostStatusOk);

    // The skill and progress ports are laid in every Regulation pass: frames advance until the figure's entry stands
    // with its four measurements, a bounded number.
    bool found = false;
    VivariumSkillView entry;
    for (uint32_t frame = 0u; frame < kFigureBoundFrames && !found; ++frame) {
        advance_frames(resources, 1u);
        for (const VivariumSkillView& skill : resources.get_skills()) {
            if (skill.bearer == static_cast<double>(figure) && std::isfinite(skill.prg)) {
                entry = skill;
                found = true;
                break;
            }
        }
    }
    // RED when: the four values never join the entry by its id - read_skill_prgs drops the record or the host never
    // lays it, and the table shows no progress for a figure that works.
    REQUIRE(found);
    CHECK(entry.prg >= 0.0);
    CHECK(entry.prg <= kPercentMax);
    CHECK(std::isfinite(entry.vel));
    CHECK(entry.msr >= 0.0);
    CHECK(entry.vol >= 0.0);
    // RED when: the goal values of the HUD never reach the entry - the milestone strip and the "+1" over the bar
    // would have nothing of the server to show.
    CHECK(entry.tuc_left >= 0.0);
    CHECK(entry.tul_gain >= 0.0);
    CHECK(entry.slc_gain >= 0.0);
    CHECK(entry.slc_best >= 0.0);

    // Every event the port shows belongs to a figure and carries a kind of ase-skill; the adapter computes none.
    for (const VivariumSkillEventView& event : resources.get_skill_events()) {
        CHECK(event.object_id != 0u);
        CHECK(std::isfinite(event.bearer));
        CHECK(event.kind >= 0.0);
        CHECK(event.kind <= kEventKindLast);
        CHECK(std::isfinite(event.value));
    }
}

TEST_CASE("usecase:101305 show skill progress: a digging figure gets a perception stage of ase-skill on flora.skill.v1") {
    AdapterEnvironment& env = figure_environment();
    REQUIRE(env.booted == ase::kernel::HostStatusOk);
    GodotHostResourceManager& resources = env.resources;
    // RED when: ase-pl-flora offers no flora.skill.v1 - the HUD keeps gap N0453 and its start stage.
    REQUIRE(resources.skill_level_offered());
    const VivariumFigureView* first = the_figure(resources);
    REQUIRE(first != nullptr);
    const uint32_t figure = first->object_id;
    CHECK(resources.stroke_vertex(first->x - kStrokeOffsetM, first->z - kStrokeOffsetM, false, figure) ==
          ase::kernel::HostStatusOk);

    // A stroke of the spade tends what is grown; ase-skill opens the learning entry with the action, and the
    // agriculture row arises with the first tick of the post-learning phase (SkillLvlWrtSystem). That phase begins
    // after SKL_LEARNING_GRACE_SECONDS without an action - 240 ticks at the App's frame ceiling of 0.25 s
    // (tick_scheduler.hpp max_frame_time_), past the 30 s ctest grants the program: run 1202l of ase avt -B test
    // ended this case at Timeout 30.10 s - or in the same tick once the player lets the figure go (SkillOflTag on
    // a figure in HUB_PLR_SPND without HUB_LIFE_SSPC, MIG_ASE_SKILL_RSM M5). The case takes that second way of the
    // game: it waits for the learning entry of the figure, hands the figure to the AI (soul.mode, release_figure:
    // CharacterSoulRelsSystem withdraws HUB_LIFE_SSPC) and waits a bounded number of frames for the stage.
    bool learning = false;
    for (uint32_t frame = 0u; frame < kFigureBoundFrames && !learning; ++frame) {
        advance_frames(resources, 1u);
        for (const VivariumSkillView& skill : resources.get_skills()) {
            learning = learning || skill.bearer == static_cast<double>(figure);
        }
    }
    // RED when: the stroke opens no learning entry - the post-learning phase then has nothing to end.
    REQUIRE(learning);
    REQUIRE(resources.release_figure(figure) == ase::kernel::HostStatusOk);
    bool found = false;
    uint32_t waited = 0u;
    VivariumSkillLevelView seen;
    for (uint32_t frame = 0u; frame < kStageBoundFrames && !found; ++frame) {
        advance_frames(resources, 1u);
        waited += 1u;
        for (const VivariumSkillLevelView& level : resources.get_skill_levels()) {
            if (level.object_id == figure) {
                seen = level;
                found = true;
                break;
            }
        }
    }
    // RED when: ase-skill never files SKL_PERCEPTION_STAGE for the figure or ase-pl-flora never lays it.
    REQUIRE(found);
    // RED when: the stage came only with the end of the grace period - the sign-off did not end the learning.
    CHECK(static_cast<double>(waited) * kFrameSeconds < kLearningGraceS);
    CHECK(seen.level >= kStageWords);
    CHECK(seen.level <= kStageNumber);
    CHECK(seen.level == std::floor(seen.level));

    // Every record the adapter kept is a whole stage of ase-skill; read_skill_levels refuses every other.
    for (const VivariumSkillLevelView& level : resources.get_skill_levels()) {
        CHECK(level.object_id != 0u);
        CHECK(level.level >= kStageWords);
        CHECK(level.level <= kStageNumber);
    }
}

}  // namespace ase::adp::godot
