/**
 * ASE GODOT ADAPTER - FIGURE RIG POSE MACHINE IMPLEMENTATION
 *
 * @file        godot_figure_rig_pose.cpp
 * @brief       Builds the pose machine of the figure mix and names the state that holds a pose
 * @description See godot_figure_rig_pose.hpp. The held poses loop - the figure breathes while it sits and sleeps -
 *              and the passages between them play once. Sitting and lying down end in the held pose by
 *              themselves; standing up ends in stand, waking in the ground seat. The sleep is reached only from
 *              the ground seat, so a figure that falls asleep sits down first and never lies down from standing.
 *              The sleep on the side is reached only from the sleep on the back, the mix rolling the body over in
 *              the fade, and left the same way, so a figure always wakes from its back. Standing up and waking
 *              play the clips of sitting and lying down backward.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_025
 * @category    render/pipeline/stage
 * @usecase     usecase:2157 - go to Sleep
 * @actor       Sleeping Phases (SLEEPPHASES)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_figure_rig_pose.hpp>
#include <ase/adp/godot/godot_figure_pose.hpp>

#include <godot_cpp/classes/animation.hpp>
#include <godot_cpp/classes/animation_node_animation.hpp>
#include <godot_cpp/classes/animation_node_state_machine_transition.hpp>
#include <godot_cpp/variant/string_name.hpp>

#include <cstdint>

namespace ase::adp::godot {

namespace {

/**
 * THE STATES AND CLIPS OF THE POSE MACHINE. Only this unit builds the machine, so the names stand here and not in
 * types.hpp, which nearly every unit of the adapter includes.
 */
constexpr const char* kPoseStateStart = "Start";              // the entry node every root state machine of Godot carries
constexpr const char* kPoseStateStand = "stand";              // the gait mix with turn and bend
constexpr const char* kPoseClipSitGround = "sit_ground";      // the camp fire clips of villager_body (T.11): the held seats
constexpr const char* kPoseClipSitStone = "sit_stone";
constexpr const char* kPoseClipSitDown = "sit_down";          // standing onto the ground seat, backward back up
constexpr const char* kPoseClipSitDownStone = "sit_down_stone";  // standing onto the stone seat, backward back up
constexpr const char* kPoseClipSleepBack = "sleep_back";      // the held sleep, breathing
constexpr const char* kPoseClipSleepSide = "sleep_side";      // the held sleep on the side, rolled into from the back
constexpr const char* kPoseClipLieDown = "lie_down";          // the ground seat into the sleep, backward awake again
constexpr const char* kPoseStateStandUp = "stand_up";         // sit_down played backward
constexpr const char* kPoseStateStandUpStone = "stand_up_stone";  // sit_down_stone played backward
constexpr const char* kPoseStateWake = "wake";                // lie_down played backward
constexpr float kPoseFade = 0.25f;                            // seconds one pose state fades into the next

/** One clip node of the machine, played forward, or backward for standing up and waking. */
::godot::Ref<::godot::AnimationNodeAnimation> pose_clip_node(const char* clip, bool backward) {
    ::godot::Ref<::godot::AnimationNodeAnimation> node;
    node.instantiate();
    node->set_animation(::godot::StringName(clip));
    if (backward) {
        node->set_play_mode(::godot::AnimationNodeAnimation::PLAY_MODE_BACKWARD);
    }
    return node;
}

/**
 * One transition of the pose machine. `at_end` holds the state until its clip played out (sitting down, lying
 * down, standing up, waking), and `automatic` advances it without a travel asking for it; a travel takes every
 * transition on its path, since each is enabled.
 */
void pose_transition(::godot::AnimationNodeStateMachine* machine, const char* from, const char* to, bool at_end,
                     bool automatic) {
    ::godot::Ref<::godot::AnimationNodeStateMachineTransition> transition;
    transition.instantiate();
    transition->set_xfade_time(kPoseFade);
    transition->set_switch_mode(at_end ? ::godot::AnimationNodeStateMachineTransition::SWITCH_MODE_AT_END
                                       : ::godot::AnimationNodeStateMachineTransition::SWITCH_MODE_IMMEDIATE);
    transition->set_advance_mode(automatic ? ::godot::AnimationNodeStateMachineTransition::ADVANCE_MODE_AUTO
                                           : ::godot::AnimationNodeStateMachineTransition::ADVANCE_MODE_ENABLED);
    machine->add_transition(::godot::StringName(from), ::godot::StringName(to), transition);
}

/** true when the AnimationPlayer `player` carries every clip of the camp fire the pose machine plays. */
bool carries_camp_clips(::godot::AnimationPlayer* player) {
    const char* clips[] = {kPoseClipSitGround, kPoseClipSitStone, kPoseClipSitDown, kPoseClipSitDownStone,
                           kPoseClipSleepBack, kPoseClipSleepSide, kPoseClipLieDown};
    for (const char* clip : clips) {
        if (!player->has_animation(::godot::StringName(clip))) {
            return false;
        }
    }
    return true;
}

/** The seat on the ground, the seat on a ring stone and the sleep beside stand (T.11), with their passages. */
void add_camp_poses(::godot::AnimationPlayer* player, ::godot::AnimationNodeStateMachine* machine) {
    for (const char* held : {kPoseClipSitGround, kPoseClipSitStone, kPoseClipSleepBack, kPoseClipSleepSide}) {
        player->get_animation(::godot::StringName(held))->set_loop_mode(::godot::Animation::LOOP_LINEAR);
    }
    for (const char* passage : {kPoseClipSitDown, kPoseClipSitDownStone, kPoseClipLieDown}) {
        player->get_animation(::godot::StringName(passage))->set_loop_mode(::godot::Animation::LOOP_NONE);
    }
    machine->add_node(kPoseClipSitDown, pose_clip_node(kPoseClipSitDown, false));
    machine->add_node(kPoseClipSitGround, pose_clip_node(kPoseClipSitGround, false));
    machine->add_node(kPoseStateStandUp, pose_clip_node(kPoseClipSitDown, true));
    machine->add_node(kPoseClipSitDownStone, pose_clip_node(kPoseClipSitDownStone, false));
    machine->add_node(kPoseClipSitStone, pose_clip_node(kPoseClipSitStone, false));
    machine->add_node(kPoseStateStandUpStone, pose_clip_node(kPoseClipSitDownStone, true));
    machine->add_node(kPoseClipLieDown, pose_clip_node(kPoseClipLieDown, false));
    machine->add_node(kPoseClipSleepBack, pose_clip_node(kPoseClipSleepBack, false));
    machine->add_node(kPoseClipSleepSide, pose_clip_node(kPoseClipSleepSide, false));
    machine->add_node(kPoseStateWake, pose_clip_node(kPoseClipLieDown, true));

    pose_transition(machine, kPoseStateStand, kPoseClipSitDown, false, false);
    pose_transition(machine, kPoseClipSitDown, kPoseClipSitGround, true, true);
    pose_transition(machine, kPoseClipSitGround, kPoseStateStandUp, false, false);
    pose_transition(machine, kPoseStateStandUp, kPoseStateStand, true, true);
    pose_transition(machine, kPoseStateStand, kPoseClipSitDownStone, false, false);
    pose_transition(machine, kPoseClipSitDownStone, kPoseClipSitStone, true, true);
    pose_transition(machine, kPoseClipSitStone, kPoseStateStandUpStone, false, false);
    pose_transition(machine, kPoseStateStandUpStone, kPoseStateStand, true, true);
    pose_transition(machine, kPoseClipSitGround, kPoseClipLieDown, false, false);
    pose_transition(machine, kPoseClipLieDown, kPoseClipSleepBack, true, true);
    pose_transition(machine, kPoseClipSleepBack, kPoseStateWake, false, false);
    pose_transition(machine, kPoseStateWake, kPoseClipSitGround, true, true);
    pose_transition(machine, kPoseClipSleepBack, kPoseClipSleepSide, false, false);
    pose_transition(machine, kPoseClipSleepSide, kPoseClipSleepBack, false, false);
}

}  // namespace

::godot::Ref<::godot::AnimationNodeStateMachine> figure_pose_machine(::godot::AnimationPlayer* player,
                                                                     const ::godot::Ref<::godot::AnimationNodeBlendTree>& stand,
                                                                     bool& poses) {
    ::godot::Ref<::godot::AnimationNodeStateMachine> machine;
    machine.instantiate();
    machine->add_node(kPoseStateStand, stand);
    pose_transition(machine.ptr(), kPoseStateStart, kPoseStateStand, false, true);
    poses = carries_camp_clips(player);
    if (poses) {
        add_camp_poses(player, machine.ptr());
    }
    return machine;
}

const char* figure_pose_state(uint8_t pose) {
    if (pose == FIGURE_POSE_SIT_GROUND) {
        return kPoseClipSitGround;
    }
    if (pose == FIGURE_POSE_SIT_STONE) {
        return kPoseClipSitStone;
    }
    if (pose == FIGURE_POSE_SLEEP) {
        return kPoseClipSleepBack;
    }
    if (pose == FIGURE_POSE_SLEEP_SIDE) {
        return kPoseClipSleepSide;
    }
    return kPoseStateStand;
}

}  // namespace ase::adp::godot
