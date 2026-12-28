/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_tend_resource_manager.cpp
 * @brief       GodotHostResourceManager world requests - tend, shape, clock, camera and log line
 * @description The requests the frame thread files that name no figure port: irrigate, prune, level, lay_brook,
 *              stroke_vertex, lay_rack and loosen tend the ground and its plants, pace, seek, seek_date,
 *              seek_event and seek_weather move the one clock of the host, shape sets the relief, view the
 *              camera, and note hands a log line to the host thread. They stood in godot_host_resource_manager.cpp;
 *              the split of that source by purpose (register D3291, P2115) lays them here, every body unchanged;
 *              the three keys of the vertex request stand as constants inside stroke_vertex.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-27
 * @modified    2026-12-27
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   frame thread                 host thread (ase-kernel host)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ irrigate, seek │ ───────> │ submit_request: the ports of the   │
 *   │ note           │ ───────> │ plugins, before the tick           │
 *   └────────────────┘          └────────────────────────────────────┘
 *
 * ECS RESOURCE MANAGER IMPLEMENTATION COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Thread-safe via std::mutex
 * [ ] Proper cleanup in clear_all() - closes/stops BEFORE clearing
 * [ ] No ECS anti-patterns (this is intentionally OOP bridge code)
 * [ ] Implementations in .cpp to avoid mass rebuilds
 * [ ] Header contains ONLY declarations
 * [ ] Layer dependencies checked (only depend on lower layers)
 * [ ] NO file-level static/constexpr (constants → types.hpp)
 * [ ] Filename matches convention
 * [ ] 1 File = 1 ResourceManager
 * [ ] Folder structure matches convention (src/{category}/)
 * [ ] Layer dependencies respected (no upward dependencies)
 * [ ] NO std::shared_ptr in Components - stored HERE via Flyweight Pattern
 * [ ] External resources (shared_ptr, handles) accessed via registry.ctx()
 * [ ] ResourceManager registered in on_start() via registry.ctx().emplace<>()
 * [ ] clear_all() closes resources in REVERSE dependency order
 * [ ] clear_all() called from IniSystem::on_stop() or ShutdownSystem
 */

#include "godot_host_check_resource_manager.hpp"   // put_value, brook_input
#include "godot_host_figure_resource_manager.hpp"  // kFigureKeyBearer: the figure that bears a stroke
#include "godot_host_thread_resource_manager.hpp"  // GodotHostWorker, GodotHostRequest: the note goes to the thread

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager
#include <ase/adp/godot/godot_host_start_ops.hpp>               // VivariumStartOps: the operation names behind config_.ops
#include <ase/adp/godot/host/types.hpp>                         // GODOT_LOG_SOURCE
#include <ase/adp/godot/port/clock/types.hpp>                   // GODOT_KEY_FACTOR, GODOT_KEY_SEQ and the seek keys
#include <ase/adp/godot/port/ground/types.hpp>                  // GODOT_KEY_HALF, GODOT_KEY_DEPTH, the relief keys
#include <ase/adp/godot/port/organ/class/types.hpp>             // GODOT_ORGAN_SEGMENT
#include <ase/adp/godot/port/plant/types.hpp>                   // GODOT_KEY_AMOUNT_MM
#include <ase/adp/godot/port/record/types.hpp>                  // GODOT_KEY_X, GODOT_KEY_Y, GODOT_KEY_Z, the aim keys
#include <ase/adp/godot/shape/types.hpp>                        // GODOT_KEY_SAND_MAX, GODOT_KEY_GRASS_MAX, GODOT_KEY_DIRT_MAX
#include <ase/adp/godot/types.hpp>                              // GODOT_KEY_KIND
#include <ase/kernel/kernel_embedded_host.hpp>                  // HostStatus, KernelHostInput
#include <ase/utils/boot_clock.hpp>                             // boot_nanos: the wait for the lock

#include <cstdint>
#include <mutex>
#include <utility>

namespace ase::adp::godot {

using ase::kernel::HostStatus;
using ase::kernel::KernelHostInput;

/**
 * Pour `amount_mm` on one patch; the plugin takes it in its next Reception run. Its one caller is the
 * button Regar (VivariumView::water), which pours irrigate_amount_mm (usecase:100367). The HUD's can never
 * comes here: it lets its litres go through the drain port of the figure (VivariumView::water_from_can,
 * drain_figure), and ase-equipment lays their column on the soil (EquipmentReqWatrSystem, N0517).
 */
HostStatus GodotHostResourceManager::irrigate(uint32_t object_id, double amount_mm) {
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    KernelHostInput input{};
    input.object_id = object_id;
    if (!put_value(input, GODOT_KEY_AMOUNT_MM, amount_mm)) {
        return ase::kernel::HostStatusCapacity;
    }
    return submit_request(config_.patch_port.c_str(), config_.ops->op_irrigate.c_str(), &input);
}

/**
 * Cut the branch the internode `object_id` sits on (03.10 step 9): a prune request on the segment
 * port; the plugin files it in its next Reception run, ase-phytomer fells the branch. `figure` is the
 * figure of the seat that made the cut, InvalidEntityId while none is led; ase-phytomer books a cut
 * that fell on its count of work (MIG_ASE_SKILL_RSM B2, Schritt 12).
 */
HostStatus GodotHostResourceManager::prune(uint32_t object_id, uint32_t figure) {
    // The cut names the internode and the figure that made it: which branch it sits on and what falls with it
    // is ase-phytomer's, and whether the figure books the cut as work is checked by ase-pl-flora and booked by
    // ase-phytomer (MIG_ASE_SKILL_RSM B2). The request goes on the port the internode is laid out on.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    KernelHostInput input{};
    input.object_id = object_id;
    if (!put_value(input, kFigureKeyBearer, static_cast<double>(figure))) {
        return ase::kernel::HostStatusCapacity;
    }
    return submit_request(config_.organ_ports[GODOT_ORGAN_SEGMENT].c_str(), config_.ops->op_prune.c_str(), &input);
}

/**
 * Level the ground of the patch `object_id` (03.8 point 2, PLAN_..._PHASE_11_TERR T.29): a level request on the
 * level port that names the figure whose stabs level it (bearer); the plugin refuses a request without one.
 */
HostStatus GodotHostResourceManager::level(uint32_t object_id, uint32_t figure) {
    // The request names the patch and the figure whose stabs level it (T.29, CAUSA_ASE_TERRAIN "A patch levelled by
    // stabs"): FloraHostLvlSystem refuses a request without bearer, and the patch then carries no level.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    KernelHostInput input{};
    input.object_id = object_id;
    if (!put_value(input, kFigureKeyBearer, static_cast<double>(figure))) {
        return ase::kernel::HostStatusCapacity;
    }
    return submit_request(config_.level_port.c_str(), config_.ops->op_level.c_str(), &input);
}

/**
 * Lay one more brook bed while the host runs (03.8, the bed the player draws): the lay request of the
 * start configuration's brooks on the brook port, the same form; ase-pl-flora files it in its next
 * Reception run, ase-terrain carves the bed and ase-hydro lets its water run.
 */
HostStatus GodotHostResourceManager::lay_brook(const VivariumBrookSpec& brook) {
    // The bed the player draws goes the way the configured brooks go at the start (lay_brooks).
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    const KernelHostInput input = brook_input(brook);
    return submit_request(config_.brook_port.c_str(), config_.ops->op_lay.c_str(), &input);
}

/**
 * Stab one corner of the levelling raster where the player tapped (PLAN_ASE_VIVARIUM_PHASE_11_TERR T.29
 * point 1, usecase:5939 - adapt area terrain): a vertex request on the flatten port with the ground point
 * `x`, `z`, world metres, and the direction under the key sign (`raises` false lowers, true raises).
 * ase-pl-ptg files it as one stab row HUB_TERN_MUT_VTX (PtgHostVtxSystem); ase-terrain snaps the point to the
 * nearest corner of the 0.5 m raster, moves it by TER_CONST_DIG_STEP_M and lays the four tiles at it flat
 * between their corners (TerrainMutVtxSystem). No radius and no depth ride along: the step is the kernel's,
 * the area the four tiles. `figure` is the figure that stabs, carried under kFigureKeyBearer as prune carries
 * it; its bag gives or takes the earth, so the plugin refuses a stab of GODOT_NO_OBJECT.
 */
HostStatus GodotHostResourceManager::stroke_vertex(double x, double z, bool raises, uint32_t figure) {
    // The request names a ground point and a direction, no radius and no depth: ase-terrain snaps the point to the
    // nearest corner of its levelling raster and moves it by its own step (TerrainMutVtxSystem). The figure rides
    // along as the bearer, as with prune; its bag gives or takes the earth, so the plugin refuses a stab without it.
    constexpr const char* kVertexKeySign = "sign";      // vertex request: direction of the stroke
    constexpr double kVertexSignLower = -1.0;           // vertex request: the value under kVertexKeySign that lowers
    constexpr double kVertexSignRaise = 1.0;            // vertex request: the value under kVertexKeySign that raises
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    KernelHostInput input{};
    (void)put_value(input, GODOT_KEY_X, x);
    (void)put_value(input, GODOT_KEY_Z, z);
    (void)put_value(input, kVertexKeySign, raises ? kVertexSignRaise : kVertexSignLower);
    if (!put_value(input, kFigureKeyBearer, static_cast<double>(figure))) {
        return ase::kernel::HostStatusCapacity;
    }
    return submit_request(config_.flatten_port.c_str(), config_.ops->op_vertex.c_str(), &input);
}

/**
 * Lay the tool rack of the patch `patch` at `x`, `z`, metres east and north of its stem foot
 * (usecase:101625): a lay request on the toolrack scene port; ase-pl-toolrack files it in its next
 * Reception run as one prop body to ase-physics, which drops it onto the ground. A patch holds one rack;
 * a second request on it is refused by the plugin. HostStatusNotFound while the host offers no rack port.
 */
HostStatus GodotHostResourceManager::lay_rack(uint32_t patch, double x, double z) {
    // The request names the patch and a place in its frame: the body and its height are ase-physics', the
    // range check and the one rack per patch the plugin's (ToolrackHostPlcmSystem).
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (!rack_offered()) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    input.object_id = patch;
    (void)put_value(input, GODOT_KEY_X, x);
    (void)put_value(input, GODOT_KEY_Z, z);
    return submit_request(config_.toolrack_scene_port.c_str(), config_.ops->op_lay.c_str(), &input);
}

/**
 * Loosen the soil where the player tapped with the hoe or the digging stick (soltar, furar; B0649): a loosen
 * request on the loosen port with the centre `x`, `z`, the half side `half_m` and the tilth depth `depth_m`,
 * metres; ase-pl-ptg files it as a cultivation order to ase-terrain (PtgHostCultSystem), whose compaction
 * the patch reads back through the soil layer of ase-gis (CAUSA_ASE_TERRAIN, loosened soil). A host that does
 * not hold the port answers HostStatusNotFound, and the view keeps its bridge under N0456. `figure` as for
 * flatten: the cause of the mutation.
 */
HostStatus GodotHostResourceManager::loosen(double x, double z, double half_m, double depth_m, uint32_t figure) {
    // A hoe stroke names a place, no patch: ase-pl-ptg files it as a cultivation order (PtgHostCultSystem),
    // ase-terrain loosens the topsoil of the block (B0649). The port is asked first: a plugin set without it
    // answers NotFound, never a refused submit, and the view keeps its bridge (N0456).
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (config_.loosen_port.empty() || !port_offered(config_.loosen_port.c_str())) {
        return ase::kernel::HostStatusNotFound;
    }
    KernelHostInput input{};
    (void)put_value(input, GODOT_KEY_X, x);
    (void)put_value(input, GODOT_KEY_Z, z);
    (void)put_value(input, GODOT_KEY_HALF, half_m);
    (void)put_value(input, GODOT_KEY_DEPTH, depth_m);
    // the figure of the stroke as its cause, as with flatten
    if (!put_value(input, kFigureKeyBearer, static_cast<double>(figure))) {
        return ase::kernel::HostStatusCapacity;
    }
    return submit_request(config_.loosen_port.c_str(), config_.ops->op_loosen.c_str(), &input);
}

/**
 * Run the host's own game clock at a multiple of ase-time's base pace - the time lapse of the debug
 * mode: a pace request on the pace port with `factor` (1, 2, 4, 10, 100 ...), GODOT_PACE_NONE for the
 * default pace back. ase-pl-flora multiplies it with the base pace it reads from the star and writes
 * the product as TIM_REQ_TIME_SCALE, ase-time runs this host's clock at it; no server clock is touched.
 */
HostStatus GodotHostResourceManager::pace(double factor) {
    // The request names no object: the clock is the one clock of this host. The view sends the factor
    // only; the base pace it multiplies and the highest pace that is valid are ase-time's, read from the
    // star by ase-pl-flora (FloraHostPaceSystem).
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    KernelHostInput input{};
    (void)put_value(input, GODOT_KEY_FACTOR, factor);
    return submit_request(config_.pace_port.c_str(), config_.ops->op_pace.c_str(), &input);
}

/**
 * Move the host's own game clock: a seek request on the seek port numbered `seq` with ONE of three
 * forms, the others GODOT_SEEK_FORM_NONE - `game_hour` an absolute game hour, `ahead_h` game hours
 * ahead of the clock, `day_hour` the next occurrence of an hour of the game day. ase-pl-flora writes
 * them as TIM_REQ_TIME_SEEK_*, ase-time lays the target from its own clock and judges it: ahead, at,
 * behind or refused, filed with `seq` on the clock record (VivariumClockView::seek_*). The view
 * computes no game time and compares no clock part: the verdict is ase-time's.
 */
HostStatus GodotHostResourceManager::seek(double seq, double game_hour, double ahead_h, double day_hour) {
    // The request names no object: the clock is the one clock of this host. Every form stands on the
    // request, the unused ones as GODOT_SEEK_FORM_NONE; where the target lies and whether the clock can
    // reach it is ase-time's to judge from its own clock, and its verdict comes back with `seq`.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    KernelHostInput input{};
    (void)put_value(input, GODOT_KEY_GAME_HOUR, game_hour);
    (void)put_value(input, GODOT_KEY_AHEAD_H, ahead_h);
    (void)put_value(input, GODOT_KEY_DAY_HOUR, day_hour);
    (void)put_value(input, GODOT_KEY_SEQ, seq);
    return submit_request(config_.seek_port.c_str(), config_.ops->op_seek.c_str(), &input);
}

/**
 * Set the host's own game clock to a SURA date: a date request on the date port numbered `seq` with
 * VECTUM `year`, LUNBREX `month`, TUMBRAE `month_day` and HORAX `hour`. ase-pl-flora writes them as
 * CAL_REQ_DATE_SEEK_*, ase-calendar turns the date with its own constants into a game hour, and
 * ase-time moves this host's clock there, keeping its pace, and files its verdict with `seq`. The
 * view computes no date: what a year, a month or a day is stands in ase-calendar, never here.
 */
HostStatus GodotHostResourceManager::seek_date(double seq, double year, double month, double month_day, double hour) {
    // The request names no object: the clock is the one clock of this host. Whether the date exists is
    // ase-calendar's to check with its own constants, whether it lies behind the clock ase-time's to
    // judge; the verdict comes back with `seq` on the same channel as that of a seek.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    KernelHostInput input{};
    (void)put_value(input, GODOT_KEY_SEQ, seq);
    (void)put_value(input, GODOT_KEY_YEAR, year);
    (void)put_value(input, GODOT_KEY_MONTH, month);
    (void)put_value(input, GODOT_KEY_MONTH_DAY, month_day);
    (void)put_value(input, GODOT_KEY_HOUR, hour);
    return submit_request(config_.date_port.c_str(), config_.ops->op_seek_date.c_str(), &input);
}

/**
 * Move the host's own game clock to the next occurrence of an event kind: an event request on the
 * event port numbered `seq` with the code `kind` (CAL_CONST_EVNT_<KIND>_CODE, read from config, or
 * next_kind of the arc record for "Ereignis ▸"). ase-pl-flora writes them as CAL_REQ_EVNT_SEEK_KIND
 * and CAL_REQ_EVNT_SEEK_SEQ, ase-calendar lays the occurrence minus its lead on the date seek, and
 * ase-time moves the clock there and files its verdict with `seq`. The view names the kind only: it
 * computes no target and compares no hour.
 */
HostStatus GodotHostResourceManager::seek_event(double seq, double kind) {
    // The request names the kind only: which occurrence comes next and how long before it the jump lands
    // is ase-calendar's to compute with its own constants, whether the target lies behind the clock
    // ase-time's to judge; the verdict comes back with `seq` on the channel of every seek.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    KernelHostInput input{};
    (void)put_value(input, GODOT_KEY_SEQ, seq);
    (void)put_value(input, GODOT_KEY_KIND, kind);
    return submit_request(config_.event_port.c_str(), config_.ops->op_seek_event.c_str(), &input);
}

/**
 * Have ase-atmosphere hold the air of a weather case: a hold request on the weather port numbered `seq`
 * with the code `kind` (one code of the code record sky.weather.code.v1, ATM_CONST_WEATHER_KIND_*).
 * SkyHostWthrSeekSystem of ase-pl-sky files it as ATM_REQ_WTH_HOLD_KIND and ATM_REQ_WTH_HOLD_SEQ, and
 * ase-atmosphere computes the weather of that case (B2155). The view sets no humidity, cover or rain.
 */
HostStatus GodotHostResourceManager::seek_weather(double seq, double kind) {
    // The request names the case only: which air mass holds it and what weather that air gives is
    // ase-atmosphere's to compute; SkyHostWthrSeekSystem checks `seq` against ase-time's bounds and the
    // code against the kind codes before it files the hold (B2155).
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    KernelHostInput input{};
    (void)put_value(input, GODOT_KEY_SEQ, seq);
    (void)put_value(input, GODOT_KEY_KIND, kind);
    return submit_request(config_.weather_port.c_str(), config_.ops->op_seek_weather.c_str(), &input);
}

/**
 * Shape the relief of the whole ground - a shape request on the elevation port with the height
 * amplitude `height_scale_m` and the ground level `base_height_m`, metres. ase-pl-ptg writes them
 * as TER_GEN_HGT_SCL and TER_GEN_BAS_HGT (PtgHostElevSystem), ase-terrain derives every height from them; the seed keeps
 * the shape of the landscape. The request carries the material bands of the start configuration with them
 * (ground.sand_max_m, grass_max_m, dirt_max_m as TER_GEN_SND_MAX, _GRS_MAX, _DRT_MAX, B1052). Which values
 * are valid is the plugin's to check.
 */
HostStatus GodotHostResourceManager::shape(double height_scale_m, double base_height_m) {
    // The request names no object: the relief is the one relief of this world. Which values are valid
    // is ase-pl-ptg's (PtgHostElevSystem) and ase-terrain's to check.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    KernelHostInput input{};
    (void)put_value(input, GODOT_KEY_HEIGHT_SCALE, height_scale_m);
    (void)put_value(input, GODOT_KEY_BASE_HEIGHT, base_height_m);
    // The material bands are the place's, not the relief button's: every shape request carries the bands of
    // the start configuration, so a higher relief keeps the floodplain's grass (B1052)
    (void)put_value(input, GODOT_KEY_SAND_MAX, config_.ground.sand_max_m);
    (void)put_value(input, GODOT_KEY_GRASS_MAX, config_.ground.grass_max_m);
    (void)put_value(input, GODOT_KEY_DIRT_MAX, config_.ground.dirt_max_m);
    return submit_request(config_.elevation_port.c_str(), config_.ops->op_shape.c_str(), &input);
}

/**
 * Tell the engine where the view's camera stands (`x`, `y`, `z`) and the point it looks at (`aim_x`,
 * `aim_y`, `aim_z`), world metres east, up and north - a view request on the view port. ase-pl-flora
 * files it for ase-camera, whose camera the level of detail of ase-render-data measures from
 * (PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.11 point 7) and whose heading the stick of the figure steers
 * along in the fixed view (PLAN_ASE_VIVARIUM_PHASE_07_FIGURE 07.4). Which points are valid is the
 * plugin's to check.
 */
HostStatus GodotHostResourceManager::view(double x, double y, double z, double aim_x, double aim_y,
                                          double aim_z) {
    // The request names no object: the camera is the one camera of this view.
    if (!running()) {
        return ase::kernel::HostStatusInvalidState;
    }
    KernelHostInput input{};
    (void)put_value(input, GODOT_KEY_X, x);
    (void)put_value(input, GODOT_KEY_Y, y);
    (void)put_value(input, GODOT_KEY_Z, z);
    (void)put_value(input, GODOT_KEY_AIM_X, aim_x);
    (void)put_value(input, GODOT_KEY_AIM_Y, aim_y);
    (void)put_value(input, GODOT_KEY_AIM_Z, aim_z);
    return submit_request(config_.view_port.c_str(), config_.ops->op_view.c_str(), &input);
}

/** One line of the view itself (boot line, action, measurement) through the host's logger. */
HostStatus GodotHostResourceManager::note(const char* text) {
    if (!has_host()) {
        return ase::kernel::HostStatusInvalidState;
    }
    if (worker_) {
        // the line is written by the host's thread between two ticks, in the order the lines were handed over
        GodotHostRequest request;
        request.note = true;
        request.text = text;
        {
            const int64_t asked_ns = ase::utils::boot_nanos();
            const std::lock_guard<std::mutex> lock(worker_->mutex);
            count_lock_wait(asked_ns);
            worker_->requests.push_back(std::move(request));
        }
        return ase::kernel::HostStatusOk;  // the thread writes the line at its next wake (serve_hand, host_wake_due)
    }
    return host_->note(GODOT_LOG_SOURCE, text);
}

}  // namespace ase::adp::godot
