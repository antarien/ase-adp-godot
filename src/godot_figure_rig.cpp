/**
 * ASE GODOT ADAPTER - FIGURE RIG IMPLEMENTATION
 *
 * @file        godot_figure_rig.cpp
 * @brief       Mixes the clips of the figure file by one AnimationTree and measures the eyes of its rig
 * @description See godot_figure_rig.hpp. The AnimationTree stands beside the AnimationPlayer of the instance, so
 *              both resolve the tracks from the same root; its blend space mixes idle, walk, run and rush by the
 *              gait, a Blend2 lays the turn clip over them, and a OneShot plays the bend clip once over the whole
 *              mix when the figure draws water at the brook (07.14): the body bends through the joints of its
 *              rig, hips, knees and spine as ase-assgen keyed them. All of it is the state stand of the pose
 *              machine godot_figure_rig_pose.cpp builds at the root, with the seats and the sleep of the camp fire
 *              beside it (T.11). The eyes are measured once from the rest pose of the skeleton, never from the
 *              posed bones of a clip.
 *              The pace of the gait clips (PLAN_ASE_VIVARIUM_LANDSCAPE step 3 point 5): the ground speed each of
 *              walk, run and rush draws is measured once from the planted foot of the clip, and a TimeScale behind
 *              the gait mix plays the mix at the drawn ground speed of the body over the speed of the mixed clip,
 *              so stride times cadence is the speed of the gait and no foot glides over the ground.
 *              THE RUSHING GEAR IS ITS OWN CLIP ON ITS OWN POINT (F1977, AC-AVT-CLIENT-ANDROID-0008): the code
 *              port names the rush point (gait_rush, the catalog row gait_scale.rush of ase-player), and the mix carries the
 *              rush clip there where the file carries it.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_030
 * @category    render/pipeline/stage
 * @usecase     usecase:101611 - animate character motion
 * @actor       SS/PC
 * @created     2026-11-14
 * @modified    2026-12-11
 * @version     00.00.22.00024 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_figure_rig.hpp>
#include <ase/adp/godot/godot_figure_rig_pose.hpp>
#include <ase/math/math.hpp>

#include <godot_cpp/classes/animation.hpp>
#include <godot_cpp/classes/animation_node_animation.hpp>
#include <godot_cpp/classes/animation_node_blend2.hpp>
#include <godot_cpp/classes/animation_node_blend_space1_d.hpp>
#include <godot_cpp/classes/animation_node_blend_tree.hpp>
#include <godot_cpp/classes/animation_node_one_shot.hpp>
#include <godot_cpp/classes/animation_node_state_machine.hpp>
#include <godot_cpp/classes/animation_node_state_machine_playback.hpp>
#include <godot_cpp/classes/animation_node_time_scale.hpp>
#include <godot_cpp/classes/animation_player.hpp>
#include <godot_cpp/classes/animation_tree.hpp>
#include <godot_cpp/classes/skeleton3d.hpp>
#include <godot_cpp/variant/node_path.hpp>
#include <godot_cpp/variant/transform3d.hpp>
#include <godot_cpp/variant/typed_array.hpp>
#include <godot_cpp/variant/vector3.hpp>

#include <cstdint>

namespace ase::adp::godot {

namespace {

/**
 * THE CLIPS, THE MIX AND THE EYE BONES OF THE FIGURE FILE. Only this unit builds the mix and reads the skeleton,
 * so the names stand here and not in types.hpp, which nearly every unit of the adapter includes.
 */
constexpr const char* kFigureMotion = "FigureMotion";       // name of the AnimationTree that mixes the clips of one figure
constexpr const char* kFigureClipIdle = "idle";             // the clips of villager_body (ase-assgen recipe), mixed in this order
constexpr const char* kFigureClipWalk = "walk";
constexpr const char* kFigureClipRun = "run";
constexpr const char* kFigureClipRush = "rush";             // the rushing gear as its own clip (F1977), looped where the file carries it
constexpr const char* kFigureClipTurn = "turn";
constexpr const char* kFigureClipBend = "bend";             // the bend at the brook, played once, never looped (villager_body version 2)
constexpr const char* kFigureParamMove = "parameters/stand/move/blend_position";  // gait of the clip mix, at the points of the code port
constexpr const char* kFigureParamTurn = "parameters/stand/mix/blend_amount";     // share of the turn clip in the mix
constexpr const char* kFigureParamBend = "parameters/stand/bend/request";         // fires the bend once over the mix
constexpr const char* kFigureParamBendActive = "parameters/stand/bend/active";    // true while the bend plays
constexpr const char* kFigureParamPlayback = "parameters/playback";               // the playback of the pose machine
constexpr const char* kFigureMetaPoses = "ase_poses";       // on the AnimationTree: the machine carries the camp states
constexpr const char* kFigureMetaPose = "ase_pose";         // on the AnimationTree: the pose last travelled to
constexpr float kFigureBendFadeIn = 0.15f;                  // seconds the bend takes to lay over the mix
constexpr float kFigureBendFadeOut = 0.2f;                  // seconds the mix takes to return after the bend
constexpr const char* kFigureBoneEyeLeft = "L_Eye";         // the eye bones of the rig of villager_body (Character Creator skeleton)
constexpr const char* kFigureBoneEyeRight = "R_Eye";
constexpr float kFigureEyeMean = 0.5f;                      // the eyes stand at the mean of both eye bones
constexpr const char* kFigureBoneShoulderLeft = "L_Upperarm";   // the shoulder joints of the rig of villager_body (Character Creator skeleton)
constexpr const char* kFigureBoneShoulderRight = "R_Upperarm";
constexpr double kFigureRadiusShare = 0.5;                  // the capsule's radius is half the span between both shoulder joints
constexpr const char* kFigureBoneFootLeft = "L_Foot";       // the ankle joints of the rig of villager_body (Character Creator skeleton)
constexpr const char* kFigureBoneFootRight = "R_Foot";
constexpr const char* kFigureParamPace = "parameters/stand/pace/scale";  // play rate of the gait mix
constexpr const char* kFigureMetaWalkPace = "ase_walk_pace";  // on the AnimationTree: ground speed the walk clip draws, m/s
constexpr const char* kFigureMetaRunPace = "ase_run_pace";    // on the AnimationTree: ground speed the run clip draws, m/s
constexpr const char* kFigureMetaRushPace = "ase_rush_pace";  // on the AnimationTree: ground speed the rush clip draws, m/s
constexpr const char* kFigureMetaGaitWalk = "ase_gait_walk";  // on the AnimationTree: the walk point of the gait scale
constexpr const char* kFigureMetaGaitRun = "ase_gait_run";    // on the AnimationTree: the run point of the gait scale
constexpr const char* kFigureMetaGaitTop = "ase_gait_top";    // on the AnimationTree: the highest point the mix carries a clip on
constexpr const char* kFigureMetaPlace = "ase_pace_place";    // on the AnimationTree: the body's place at the last drive
constexpr const char* kFigureMetaSpeed = "ase_pace_speed";    // on the AnimationTree: the followed ground speed of the body, m/s
constexpr int32_t kFigurePaceSamples = 48;                  // poses read over one clip to find its planted foot
constexpr double kFigurePaceNone = 1.0;                     // play rate of a clip at its own pace
constexpr double kFigurePaceMax = 3.0;                      // highest play rate, a jump of the place (teleport) never races the clip
constexpr double kFigurePaceFollow = 0.25;                  // share of the new frame's ground speed in the followed speed

/** The first Skeleton3D below the figure file `model`; nullptr when the file carries none. */
::godot::Skeleton3D* rig_skeleton(::godot::Node* model) {
    const ::godot::TypedArray<::godot::Node> skeletons = model->find_children("*", "Skeleton3D", true, false);
    if (skeletons.is_empty()) {
        return nullptr;
    }
    return ::godot::Object::cast_to<::godot::Skeleton3D>(skeletons[0]);
}

/** Every Node3D from `skeleton` up to `model`, the model's own transform included: the frame of the model's parent. */
::godot::Transform3D rig_frame(::godot::Skeleton3D* skeleton, ::godot::Node* model) {
    ::godot::Transform3D frame;
    for (::godot::Node* node = skeleton; node != nullptr; node = node->get_parent()) {
        if (auto* spatial = ::godot::Object::cast_to<::godot::Node3D>(node)) {
            frame = spatial->get_transform() * frame;
        }
        if (node == model) {
            break;
        }
    }
    return frame;
}

/** One clip node of the mix. */
::godot::Ref<::godot::AnimationNodeAnimation> clip_node(const char* clip) {
    ::godot::Ref<::godot::AnimationNodeAnimation> node;
    node.instantiate();
    node->set_animation(::godot::StringName(clip));
    return node;
}

/**
 * The ground speed the clip `clip` draws, m/s: the foot that stands lowest carries the body, so its sweep against
 * the hips over the time it stays the lower one is the speed the clip walks at. Read over the poses of the clip
 * before the mix exists; 0 when the rig carries no ankle joints or the clip never plants a foot twice in a row.
 */
double clip_ground_speed(::godot::AnimationPlayer* player, ::godot::Skeleton3D* skeleton, ::godot::Node* model,
                         const char* clip) {
    const int32_t left = skeleton->find_bone(kFigureBoneFootLeft);
    const int32_t right = skeleton->find_bone(kFigureBoneFootRight);
    const double length = static_cast<double>(player->get_animation(::godot::StringName(clip))->get_length());
    if (left < 0 || right < 0 || length <= 0.0) {
        return 0.0;
    }
    const ::godot::Transform3D frame = rig_frame(skeleton, model);
    const double step = length / static_cast<double>(kFigurePaceSamples);
    double sweep = 0.0;
    double planted = 0.0;
    int32_t foot_before = -1;
    ::godot::Vector3 place_before;
    player->play(::godot::StringName(clip));
    for (int32_t sample = 0; sample <= kFigurePaceSamples; ++sample) {
        player->seek(step * static_cast<double>(sample), true);
        const ::godot::Vector3 at_left = frame.xform(skeleton->get_bone_global_pose(left).origin);
        const ::godot::Vector3 at_right = frame.xform(skeleton->get_bone_global_pose(right).origin);
        const int32_t foot = at_left.y <= at_right.y ? left : right;
        const ::godot::Vector3 place = foot == left ? at_left : at_right;
        if (foot == foot_before) {
            const ::godot::Vector3 moved = place - place_before;
            sweep += static_cast<double>(ase::math::sqrt(moved.x * moved.x + moved.z * moved.z));
            planted += step;
        }
        foot_before = foot;
        place_before = place;
    }
    player->stop();
    return planted > 0.0 ? sweep / planted : 0.0;
}

/**
 * The play rate of the gait mix: between stand and walk the walk clip fades in at the ground speed over the walk
 * pace, between walk and run the pace of the mixed clip lies in proportion between both, and between run and rush
 * likewise between the run and the rush pace. A clip pace never measured keeps the clips at their own pace; a mix
 * without the rush clip (rush_pace 0) ends at the run point.
 */
double figure_pace(double gait, double gait_stand, double gait_walk, double gait_run, double gait_rush, double speed,
                   double walk_pace, double run_pace, double rush_pace) {
    if (walk_pace <= 0.0 || run_pace <= 0.0) {
        return kFigurePaceNone;
    }
    double share = kFigurePaceNone;
    double clip_pace = walk_pace;
    if (gait <= gait_walk) {
        share = gait_walk > gait_stand ? (gait - gait_stand) / (gait_walk - gait_stand) : kFigurePaceNone;
    } else if (gait > gait_run && gait_rush > gait_run && rush_pace > 0.0) {
        clip_pace = run_pace + (rush_pace - run_pace) * ase::math::min((gait - gait_run) / (gait_rush - gait_run), 1.0);
    } else if (gait_run > gait_walk) {
        clip_pace = walk_pace + (run_pace - walk_pace) * ase::math::min((gait - gait_walk) / (gait_run - gait_walk), 1.0);
    }
    const double rate = kFigurePaceNone + share * (speed / clip_pace - kFigurePaceNone);
    return ase::math::clamp(rate, 0.0, kFigurePaceMax);
}

/** The number meta `key` of the AnimationTree `motion`, `otherwise` while the mix never noted it. */
double motion_meta(::godot::AnimationTree* motion, const char* key, double otherwise) {
    return motion->has_meta(key) ? static_cast<double>(motion->get_meta(key)) : otherwise;
}

}  // namespace

bool add_figure_motion(::godot::Node* model, double gait_stand, double gait_walk, double gait_run, double gait_rush) {
    const ::godot::TypedArray<::godot::Node> players = model->find_children("*", "AnimationPlayer", true, false);
    if (players.is_empty()) {
        return false;
    }
    auto* player = ::godot::Object::cast_to<::godot::AnimationPlayer>(players[0]);
    const char* clips[] = {kFigureClipIdle, kFigureClipWalk, kFigureClipRun, kFigureClipTurn};
    for (const char* clip : clips) {
        if (player == nullptr || !player->has_animation(::godot::StringName(clip))) {
            return false;
        }
        player->get_animation(::godot::StringName(clip))->set_loop_mode(::godot::Animation::LOOP_LINEAR);
    }
    // the rushing gear draws its own clip on its own point (F1977); a file without the rush clip mixes up to the run
    // point, and a rushing figure is drawn there with the run clip at the pace of its ground speed
    const bool rush = player->has_animation(::godot::StringName(kFigureClipRush)) && gait_rush > gait_run;
    if (rush) {
        player->get_animation(::godot::StringName(kFigureClipRush))->set_loop_mode(::godot::Animation::LOOP_LINEAR);
    }
    // the ground speed of walk, run and rush, read from the poses of the clips before the mix takes the skeleton
    ::godot::Skeleton3D* skeleton = rig_skeleton(model);
    const double walk_pace = skeleton != nullptr ? clip_ground_speed(player, skeleton, model, kFigureClipWalk) : 0.0;
    const double run_pace = skeleton != nullptr ? clip_ground_speed(player, skeleton, model, kFigureClipRun) : 0.0;
    const double rush_pace = rush && skeleton != nullptr ? clip_ground_speed(player, skeleton, model, kFigureClipRush) : 0.0;
    const double gait_top = rush ? gait_rush : gait_run;

    ::godot::Ref<::godot::AnimationNodeBlendSpace1D> move;
    move.instantiate();
    move->set_min_space(static_cast<float>(gait_stand));
    move->set_max_space(static_cast<float>(gait_top));
    move->add_blend_point(clip_node(kFigureClipIdle), static_cast<float>(gait_stand));
    move->add_blend_point(clip_node(kFigureClipWalk), static_cast<float>(gait_walk));
    move->add_blend_point(clip_node(kFigureClipRun), static_cast<float>(gait_run));
    if (rush) {
        move->add_blend_point(clip_node(kFigureClipRush), static_cast<float>(gait_rush));
    }
    ::godot::Ref<::godot::AnimationNodeBlend2> mix;
    mix.instantiate();
    ::godot::Ref<::godot::AnimationNodeBlendTree> root;
    root.instantiate();
    ::godot::Ref<::godot::AnimationNodeTimeScale> pace;
    pace.instantiate();
    root->add_node("move", move);
    root->add_node("pace", pace);
    root->add_node("turn", clip_node(kFigureClipTurn));
    root->add_node("mix", mix);
    root->connect_node("pace", 0, "move");
    root->connect_node("mix", 0, "pace");
    root->connect_node("mix", 1, "turn");
    // the bend lies over the whole mix once per draw; a file of version 1 carries no bend clip, and its figure
    // keeps the four looping clips without the node, so the approved stage asset still moves
    if (player->has_animation(::godot::StringName(kFigureClipBend))) {
        player->get_animation(::godot::StringName(kFigureClipBend))->set_loop_mode(::godot::Animation::LOOP_NONE);
        ::godot::Ref<::godot::AnimationNodeOneShot> bend;
        bend.instantiate();
        bend->set_fadein_time(kFigureBendFadeIn);
        bend->set_fadeout_time(kFigureBendFadeOut);
        root->add_node("bend", bend);
        root->add_node("bend_clip", clip_node(kFigureClipBend));
        root->connect_node("bend", 0, "mix");
        root->connect_node("bend", 1, "bend_clip");
        root->connect_node("output", 0, "bend");
    } else {
        root->connect_node("output", 0, "mix");
    }

    // the gait mix is the state stand of the pose machine; the machine enters it at once, and the camp states
    // stand beside it where the file carries their clips (T.11, godot_figure_rig_pose.cpp)
    bool poses = false;
    const ::godot::Ref<::godot::AnimationNodeStateMachine> machine = figure_pose_machine(player, root, poses);

    // beside the player, so both resolve the tracks from the same root (their default root node "..")
    ::godot::AnimationTree* motion = memnew(::godot::AnimationTree);
    motion->set_name(kFigureMotion);
    motion->set_tree_root(machine);
    motion->set_animation_player(::godot::NodePath(::godot::String("../") + ::godot::String(player->get_name())));
    motion->set_meta(kFigureMetaPoses, poses);
    motion->set_meta(kFigureMetaPose, static_cast<int64_t>(FIGURE_POSE_STAND));
    motion->set_meta(kFigureMetaWalkPace, walk_pace);
    motion->set_meta(kFigureMetaRunPace, run_pace);
    motion->set_meta(kFigureMetaRushPace, rush_pace);
    motion->set_meta(kFigureMetaGaitWalk, gait_walk);
    motion->set_meta(kFigureMetaGaitRun, gait_run);
    motion->set_meta(kFigureMetaGaitTop, gait_top);
    player->get_parent()->add_child(motion);
    motion->set_active(true);
    return true;
}

void drive_figure_motion(::godot::Node3D* body, double gait, double gait_stand, double gait_rush, double turning,
                         bool bend, uint8_t pose) {
    const ::godot::TypedArray<::godot::Node> trees = body->find_children(kFigureMotion, "AnimationTree", true, false);
    if (trees.is_empty()) {
        return;
    }
    auto* motion = ::godot::Object::cast_to<::godot::AnimationTree>(trees[0]);
    if (motion == nullptr) {
        return;
    }
    // the mix ends at the highest point it carries a clip on: the rush point, or the run point of a file without rush
    const double gait_top = ase::math::min(motion_meta(motion, kFigureMetaGaitTop, gait_rush), gait_rush);
    const double gait_mixed = ase::math::clamp(gait, gait_stand, gait_top);
    motion->set(kFigureParamMove, gait_mixed);
    motion->set(kFigureParamTurn, turning);

    // the pace of the gait mix: the ground speed the body is drawn at, followed over the frames, over the pace of
    // the mixed clip, so the planted foot stays where it stands
    const double frame_time = body->get_process_delta_time();
    const ::godot::Vector3 place = body->get_global_position();
    double speed = motion_meta(motion, kFigureMetaSpeed, 0.0);
    if (motion->has_meta(kFigureMetaPlace) && frame_time > 0.0) {
        const ::godot::Vector3 moved = place - static_cast<::godot::Vector3>(motion->get_meta(kFigureMetaPlace));
        const double now = static_cast<double>(ase::math::sqrt(moved.x * moved.x + moved.z * moved.z)) / frame_time;
        speed += (now - speed) * kFigurePaceFollow;
    }
    motion->set_meta(kFigureMetaPlace, place);
    motion->set_meta(kFigureMetaSpeed, speed);
    motion->set(kFigureParamPace,
                figure_pace(gait_mixed, gait_stand, motion_meta(motion, kFigureMetaGaitWalk, gait_stand),
                            motion_meta(motion, kFigureMetaGaitRun, gait_top), gait_rush, speed,
                            motion_meta(motion, kFigureMetaWalkPace, 0.0), motion_meta(motion, kFigureMetaRunPace, 0.0),
                            motion_meta(motion, kFigureMetaRushPace, 0.0)));
    // a draw while the bend still plays adds no second bend: the figure is already down at the water
    if (bend && motion->get(kFigureParamBendActive).get_type() == ::godot::Variant::BOOL &&
        !static_cast<bool>(motion->get(kFigureParamBendActive))) {
        motion->set(kFigureParamBend, static_cast<int64_t>(::godot::AnimationNodeOneShot::ONE_SHOT_REQUEST_FIRE));
    }

    // the pose (T.11): travelled to once when it changes; the machine plays the passages on the way itself, so a
    // figure seated on the ground that falls asleep lies down from its seat, and one that falls asleep on a stone
    // stands up, sits down on the ground and lies down from there
    if (!motion->has_meta(kFigureMetaPoses) || !static_cast<bool>(motion->get_meta(kFigureMetaPoses))) {
        return;
    }
    if (static_cast<int64_t>(motion->get_meta(kFigureMetaPose)) == static_cast<int64_t>(pose)) {
        return;
    }
    auto* playback = ::godot::Object::cast_to<::godot::AnimationNodeStateMachinePlayback>(
        static_cast<::godot::Object*>(motion->get(kFigureParamPlayback)));
    if (playback == nullptr) {
        return;
    }
    playback->travel(::godot::StringName(figure_pose_state(pose)));
    motion->set_meta(kFigureMetaPose, static_cast<int64_t>(pose));
}

bool figure_motion_pose(::godot::Node3D* body, uint8_t& pose) {
    const ::godot::TypedArray<::godot::Node> trees = body->find_children(kFigureMotion, "AnimationTree", true, false);
    if (trees.is_empty()) {
        return false;
    }
    auto* motion = ::godot::Object::cast_to<::godot::AnimationTree>(trees[0]);
    if (motion == nullptr || !motion->has_meta(kFigureMetaPoses) || !static_cast<bool>(motion->get_meta(kFigureMetaPoses)) ||
        !motion->has_meta(kFigureMetaPose)) {
        return false;
    }
    pose = static_cast<uint8_t>(static_cast<int64_t>(motion->get_meta(kFigureMetaPose)));
    return true;
}

bool figure_eye_level(::godot::Node* model, double& eye) {
    ::godot::Skeleton3D* skeleton = rig_skeleton(model);
    if (skeleton == nullptr) {
        return false;
    }
    const int32_t left = skeleton->find_bone(kFigureBoneEyeLeft);
    const int32_t right = skeleton->find_bone(kFigureBoneEyeRight);
    if (left < 0 || right < 0) {
        return false;
    }
    const ::godot::Transform3D frame = rig_frame(skeleton, model);
    const ::godot::Vector3 eyes =
        (skeleton->get_bone_global_rest(left).origin + skeleton->get_bone_global_rest(right).origin) * kFigureEyeMean;
    eye = static_cast<double>(frame.xform(eyes).y);
    return true;
}

bool figure_body_radius(::godot::Node* model, double& radius) {
    ::godot::Skeleton3D* skeleton = rig_skeleton(model);
    if (skeleton == nullptr) {
        return false;
    }
    const int32_t left = skeleton->find_bone(kFigureBoneShoulderLeft);
    const int32_t right = skeleton->find_bone(kFigureBoneShoulderRight);
    if (left < 0 || right < 0) {
        return false;
    }
    // both joints in the frame of the model's parent; only the horizontal span counts, the capsule stands upright
    const ::godot::Transform3D frame = rig_frame(skeleton, model);
    const ::godot::Vector3 span = frame.xform(skeleton->get_bone_global_rest(left).origin) -
                                  frame.xform(skeleton->get_bone_global_rest(right).origin);
    radius = kFigureRadiusShare * static_cast<double>(ase::math::sqrt(span.x * span.x + span.z * span.z));
    return true;
}

}  // namespace ase::adp::godot
