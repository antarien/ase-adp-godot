#pragma once

/**
 * ASE GODOT ADAPTER - FIGURE RIG POSE MACHINE
 *
 * @file        godot_figure_rig_pose.hpp
 * @brief       The state machine at the root of the figure mix: the gait mix as state stand, the camp poses beside it
 * @description PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP T.11: the root of the clip mix of the figure file is a state
 *              machine. Its state stand holds the gait mix godot_figure_rig.cpp builds; where the file carries the
 *              seven clips of the camp fire (sit_ground, sit_stone, sit_down, sit_down_stone, sleep_back, sleep_side,
 *              lie_down), the seat on the ground, the seat on a ring stone and the sleep stand beside it, reached
 *              and left by their passages. The rig hands its gait mix here once when it builds the mix, and asks
 *              here every frame for the state that holds the pose ase-metabolism chose (godot_figure_pose.hpp).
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

#include <godot_cpp/classes/animation_node_blend_tree.hpp>
#include <godot_cpp/classes/animation_node_state_machine.hpp>
#include <godot_cpp/classes/animation_player.hpp>
#include <godot_cpp/classes/ref.hpp>

#include <cstdint>

namespace ase::adp::godot {

/**
 * The pose machine of one figure: `stand` (the gait mix) as its state stand, entered at once from the start node,
 * and where the AnimationPlayer `player` carries every clip of the camp fire, the camp states beside it with their
 * held clips looping and their passages played once. `poses` is true when the camp states stand in the machine.
 */
::godot::Ref<::godot::AnimationNodeStateMachine> figure_pose_machine(::godot::AnimationPlayer* player,
                                                                     const ::godot::Ref<::godot::AnimationNodeBlendTree>& stand,
                                                                     bool& poses);

/** The state of the pose machine that holds `pose` (FIGURE_POSE_*); stand for every pose without a camp state. */
const char* figure_pose_state(uint8_t pose);

}  // namespace ase::adp::godot
