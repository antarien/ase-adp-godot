/**
 * ASE GODOT ADAPTER - VIVARIUM VIEW EXIT
 *
 * @file        godot_vivarium_exit.cpp
 * @brief       VivariumView::exit_tree - everything the view holds on the engine let go while its servers stand
 * @design      DSGN_066
 * @description The view leaves the tree before Godot tears down its rendering server; whatever it holds there goes
 *              here and never in ~VivariumView, where a last unreference meets a server already gone (signal 11,
 *              F1582, ~PlantSceneLook, ~FigureSceneLook). The loads still running end first, so no task writes into a
 *              look being freed; then the camp's meshes, the pen's kept disc and ring meshes (B1754), the scene's and
 *              the figure's looks, the ground skin and the looseness texture; last the heap line of B0361, which tells
 *              what a freed scene leaves behind for the next boot of the window suite.
 *
 *              WHY A UNIT OF ITS OWN: the release at exit is one responsibility with its own causes and registers;
 *              cut out of godot_vivarium_node.cpp, which carries the lifecycle, the boot and the frame, when the
 *              pen's meshes joined the release and the node unit reached the dedication floor.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100387 - view the plant
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-12-04
 * @modified    2026-12-04
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_node.hpp>
#include <ase/adp/godot/godot_hud_ground_crumbs.hpp>
#include <ase/adp/godot/godot_view_support.hpp>

#include <godot_cpp/classes/rendering_server.hpp>

#if defined(__GLIBC__)
#include <malloc.h>  // mallinfo2: the heap a freed scene leaves behind (register B0361)
#endif

namespace ase::adp::godot {

void VivariumView::exit_tree() {
    if (in_editor()) {
        return;
    }
    note("exit " + measure(GODOT_NO_PLACE));
    // a figure file still loading writes into figure_state_.figure_look_: the view waits for its task before it leaves
    end_figure_load(figure_state_.figure_look_.load);
    for (auto& [kind, tool] : figure_state_.figure_look_.tools) {
        end_figure_load(tool.load);
    }
    // the rack loads like a tool (ready() starts it); its task writes into rack.load by address, and the reset of
    // the figure's look below frees that load, so the task ends here first
    end_figure_load(figure_state_.figure_look_.rack.load);
    end_camp(camp_);  // the camp loads end the same way and let their meshes and flame material go here (F1582)
    hud_state_.hud_discs_.clear();  // the pen's kept disc and ring meshes go the same way (B1754, F1582)
    hud_state_.hud_rims_.clear();   // and its kept rims, Godot arrays that would otherwise outlive the view's Godot side
    resources_.clear_all();
    // The scene's materials are let go while the rendering server still stands: held until ~VivariumView, their last
    // unreference freed a material on a server Godot had already torn down (signal 11 in ~PlantSceneLook at the
    // close of figure-20261129-190447, figure_touch_godot.log)
    scene_state_.scene_look_ = PlantSceneLook();
    // The figure's look goes the same way: its packed figure file, the stand-in material, the packed tools and the
    // rack, held until ~VivariumView, crashed Godot with signal 11 in ~FigureSceneLook when the window suite freed its
    // first scene (data/probes/runs/walk_memory_1203.txt, 00:48). Its loads ended above, so nothing writes into it any
    // more; the motion load_figure_hud read stays, since ready() binds the next look with it.
    const FigureSceneMotion motion = figure_state_.figure_look_.motion;
    figure_state_.figure_look_ = FigureSceneLook();
    figure_state_.figure_look_.motion = motion;
    clear_ground_skin();  // the skin's arrays and material go with the scene's, while the rendering server stands
    // The looseness texture of the ground (GroundCrumbs::paint) hangs as meta on the rendering server: held to the
    // end, it was freed after the server and left "1 RID allocations of type Texture were leaked at exit" and a null
    // server in ~ImageTexture (run 20261202-205534, every godot log). It goes here, while the server stands.
    ::godot::RenderingServer* server = ::godot::RenderingServer::get_singleton();
    if (server != nullptr) {
        server->remove_meta(GODOT_GROUND_LOOSE_TEXTURE_META);
        server->remove_meta(GODOT_GROUND_LOOSE_BYTES_META);
    }
#if defined(__GLIBC__)
    // THE HEAP THE SCENE LEAVES (register B0361). The window suite boots a scene per test; the run of 2026-12-03 01:22
    // (walk_knockout_1203d.txt) freed its first scene at 3469 MB resident and the kernel ended the second boot at the
    // bound of 4G, while Godot's own memory stood near 100 MB. This line tells which heap stays once host and looks are
    // gone: in_use is memory still allocated (a leak of the scene), free_held is freed memory the allocator keeps from
    // the system (the arenas of the host and loader threads). Both summed over every arena of the process.
    // The freed heap goes back to the system first: kept, the next boot of the same Godot grew on top of it until the
    // bound ended it (04:07:46, 2026-12-03; held free 5998261680 of 7455162368 bytes after one suite alone).
    malloc_trim(0);
    const struct mallinfo2 heap = mallinfo2();
    note("exit heap in_use_bytes " + ::godot::String::num_uint64(heap.uordblks + heap.hblkhd) + " free_held_bytes " +
         ::godot::String::num_uint64(heap.fordblks) + " arena_bytes " + ::godot::String::num_uint64(heap.arena));
#endif
}

}  // namespace ase::adp::godot
