/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_stand_resource_manager.cpp
 * @brief       GodotHostResourceManager body views - survival, skill, camp and figure, and whether figures stand
 * @description The getters and port checks the frame thread reads the bodies with: the survival bodies, rests,
 *              foods, comforts, dangers, smokes and fires, the skills with their bars, sessions, events and
 *              levels, the camp body and refuels, the figure gear, code, bumps and stands, and figures_standing,
 *              which holds the start until every figure of the seat stands on its ground. Each view reads the
 *              set the front holds through front_view; each *_offered asks whether its port stands. They stood in
 *              godot_host_resource_manager.cpp; the split of that source by purpose (register D3291, P2115) lays
 *              them here, every body unchanged.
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
 *   host thread                  frame thread
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ handover set   │ ───────> │ front_view: get_survival_bodies,   │
 *   │ (back → front) │          │ get_skills, get_figure_stands      │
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

#include "godot_host_thread_resource_manager.hpp"  // front_view, GodotHostWorker: the set the front holds

#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager, GodotHostViews

#include <vector>

namespace ase::adp::godot {

/** The body of every figure as the survival body port showed it, read with every snapshot; empty without the port. */
const std::vector<VivariumSurvivalBodyView>& GodotHostResourceManager::get_survival_bodies() const {
    return front_view(worker_, survival_bodies_, &GodotHostViews::survival_bodies_);
}

/** true when the running host offers the survival body port of the start configuration. */
bool GodotHostResourceManager::survival_body_offered() const {
    return has_host() &&!config_.survival_body_port.empty() && port_offered(config_.survival_body_port.c_str());
}

/** The rest of every figure as the survival rest port showed it, read with every snapshot; empty without the port. */
const std::vector<VivariumSurvivalRestView>& GodotHostResourceManager::get_survival_rests() const {
    return front_view(worker_, survival_rests_, &GodotHostViews::survival_rests_);
}

/** Every learning entry of every figure as the skill port showed it, read with every snapshot; empty without the port. */
const std::vector<VivariumSkillView>& GodotHostResourceManager::get_skills() const {
    return front_view(worker_, skills_, &GodotHostViews::skills_);
}

/** true when the running host offers the skill port of the start configuration. */
bool GodotHostResourceManager::skill_offered() const {
    return has_host() &&!config_.skill_port.empty() && port_offered(config_.skill_port.c_str());
}

/** Every time slice of every figure as the skill bar port showed it, read with every snapshot; empty without the port. */
const std::vector<VivariumSkillBarView>& GodotHostResourceManager::get_skill_bars() const {
    return front_view(worker_, skill_bars_, &GodotHostViews::skill_bars_);
}

/** true when the running host offers the skill qnt port of the start configuration (its values join the skill entries). */
bool GodotHostResourceManager::skill_qnt_offered() const {
    return has_host() &&!config_.skill_qnt_port.empty() && port_offered(config_.skill_qnt_port.c_str());
}

/** true when the running host offers the skill progress port of the start configuration (its values join the skill entries). */
bool GodotHostResourceManager::skill_prg_offered() const {
    return has_host() &&!config_.skill_prg_port.empty() && port_offered(config_.skill_prg_port.c_str());
}

/** true when the running host offers the skill bar port of the start configuration. */
bool GodotHostResourceManager::skill_bar_offered() const {
    return has_host() &&!config_.skill_bar_port.empty() && port_offered(config_.skill_bar_port.c_str());
}

/** Every booked session of every figure as the skill session port showed it, read with every snapshot; empty without the port. */
const std::vector<VivariumSkillSessView>& GodotHostResourceManager::get_skill_sess() const {
    return front_view(worker_, skill_sess_, &GodotHostViews::skill_sess_);
}

/** true when the running host offers the skill session port of the start configuration (the curve on hold, EXT.5). */
bool GodotHostResourceManager::skill_sess_offered() const {
    return has_host() &&!config_.skill_sess_port.empty() && port_offered(config_.skill_sess_port.c_str());
}

/** true when the running host offers the skill level port of the start configuration (its values join the skill entries). */
bool GodotHostResourceManager::skill_lvl_offered() const {
    return has_host() &&!config_.skill_lvl_port.empty() && port_offered(config_.skill_lvl_port.c_str());
}

/** Every skill event of every figure as the skill event port showed it, read with every snapshot; empty without the port. */
const std::vector<VivariumSkillEventView>& GodotHostResourceManager::get_skill_events() const {
    return front_view(worker_, skill_events_, &GodotHostViews::skill_events_);
}

/** true when the running host offers the skill event port of the start configuration (the notice lane, EXT.3). */
bool GodotHostResourceManager::skill_evt_offered() const {
    return has_host() &&!config_.skill_evt_port.empty() && port_offered(config_.skill_evt_port.c_str());
}

/** The perception stage of every figure ase-skill filed one for, as the flora skill port showed it; empty without the port. */
const std::vector<VivariumSkillLevelView>& GodotHostResourceManager::get_skill_levels() const {
    return front_view(worker_, skill_levels_, &GodotHostViews::skill_levels_);
}

/** true when the running host offers the flora skill port of the start configuration (the perception stage, Z1). */
bool GodotHostResourceManager::skill_level_offered() const {
    return has_host() &&!config_.skill_level_port.empty() && port_offered(config_.skill_level_port.c_str());
}

/** true when the running host offers the survival rest port of the start configuration. */
bool GodotHostResourceManager::survival_rest_offered() const {
    return has_host() &&!config_.survival_rest_port.empty() && port_offered(config_.survival_rest_port.c_str());
}

/** The spoil of the food of every figure that carries food, read with every snapshot; empty without the port. */
const std::vector<VivariumSurvivalFoodView>& GodotHostResourceManager::get_survival_foods() const {
    return front_view(worker_, survival_foods_, &GodotHostViews::survival_foods_);
}

/** true when the running host offers the survival food port of the start configuration. */
bool GodotHostResourceManager::survival_food_offered() const {
    return has_host() &&!config_.survival_food_port.empty() && port_offered(config_.survival_food_port.c_str());
}

/** The comfort zone of the body values of every figure, read with every snapshot; empty without the port. */
const std::vector<VivariumSurvivalComfortView>& GodotHostResourceManager::get_survival_comforts() const {
    return front_view(worker_, survival_comforts_, &GodotHostViews::survival_comforts_);
}

/** true when the running host offers the survival comfort port of the start configuration. */
bool GodotHostResourceManager::survival_comfort_offered() const {
    return has_host() && !config_.survival_comfort_port.empty() && port_offered(config_.survival_comfort_port.c_str());
}

/** The bad ends of the body values of every figure, read with every snapshot; empty without the port. */
const std::vector<VivariumSurvivalDangerView>& GodotHostResourceManager::get_survival_dangers() const {
    return front_view(worker_, survival_dangers_, &GodotHostViews::survival_dangers_);
}

/** true when the running host offers the survival danger port of the start configuration. */
bool GodotHostResourceManager::survival_danger_offered() const {
    return has_host() && !config_.survival_danger_port.empty() && port_offered(config_.survival_danger_port.c_str());
}

/** The soot in the air of the cell of every figure ase-gis tracks, read with every snapshot; empty without the port. */
const std::vector<VivariumSurvivalSmokeView>& GodotHostResourceManager::get_survival_smokes() const {
    return front_view(worker_, survival_smokes_, &GodotHostViews::survival_smokes_);
}

/** true when the running host offers the survival smoke port of the start configuration. */
bool GodotHostResourceManager::survival_smoke_offered() const {
    return has_host() &&!config_.survival_smoke_port.empty() && port_offered(config_.survival_smoke_port.c_str());
}

/** true when the running host offers the camp body port of the start configuration. */
bool GodotHostResourceManager::camp_body_offered() const {
    return has_host() &&!config_.camp_body_port.empty() && port_offered(config_.camp_body_port.c_str());
}

/** Every keeper laying wood as ingle.refuel.v1 showed it, read with every snapshot; empty without the port. */
const std::vector<VivariumCampRefuelView>& GodotHostResourceManager::get_camp_refuels() const {
    return front_view(worker_, camp_refuels_, &GodotHostViews::camp_refuels_);
}

/** true when the running host offers the camp refuel port of the start configuration. */
bool GodotHostResourceManager::camp_refuel_offered() const {
    return has_host() &&!config_.camp_refuel_port.empty() && port_offered(config_.camp_refuel_port.c_str());
}

/** Every fire cell as the fire port showed it, read with every snapshot; empty without the port or a fire. */
const std::vector<VivariumSurvivalFireView>& GodotHostResourceManager::get_survival_fires() const {
    return front_view(worker_, survival_fires_, &GodotHostViews::survival_fires_);
}

/** true when the running host offers the fire port of the start configuration. */
bool GodotHostResourceManager::survival_fire_offered() const {
    return has_host() &&!config_.survival_fire_port.empty() && port_offered(config_.survival_fire_port.c_str());
}

/** true when the running host offers the port of the ash and the burn time of the start configuration. */
bool GodotHostResourceManager::survival_left_offered() const {
    return has_host() &&!config_.survival_left_port.empty() && port_offered(config_.survival_left_port.c_str());
}

/**
 * The pieces the figures carry as the gear port showed them, read with every snapshot (07.10): the plugin
 * closes the set every Production run, so a figure without a piece holds nothing. Empty without figures.
 */
const std::vector<VivariumFigureGearView>& GodotHostResourceManager::get_figure_gear() const {
    return front_view(worker_, figure_gear_, &GodotHostViews::figure_gear_);
}

/**
 * The codes of the body record as the code port showed them, read with every snapshot (usecase:101611): the
 * plugin files the one code record every Production run. known false without figures.
 */
const VivariumFigureCodeView& GodotHostResourceManager::get_figure_code() const {
    return front_view(worker_, figure_code_, &GodotHostViews::figure_code_);
}

/**
 * The bumps of the walking bodies against the chunk edge as the boundary port showed them, read with every
 * snapshot (07.13, usecase:101612): the plugin closes the set every Production run, so a body without a
 * record has never bumped. Empty without figures.
 */
const std::vector<VivariumFigureBumpView>& GodotHostResourceManager::get_figure_bumps() const {
    return front_view(worker_, figure_bumps_, &GodotHostViews::figure_bumps_);
}

/**
 * Whether ase-physics holds each figure on its ground as the stand port showed it, read with every snapshot
 * (usecase:101588): the plugin closes the set every Production run, one record per figure. Empty without figures.
 */
const std::vector<VivariumFigureStandView>& GodotHostResourceManager::get_figure_stands() const {
    return front_view(worker_, figure_stands_, &GodotHostViews::figure_stands_);
}

/**
 * true once every figure of the body port has a stand record with ground 1, and on a host that offers no figure
 * ports; false while the figure of this seat has no body record yet. The step physics of the start screen.
 */
bool GodotHostResourceManager::figures_standing() const {
    // a host without the figure ports draws no figure, and no figure can fall through its ground
    if (!figure_offered()) {
        return true;
    }
    // the figure of this seat is asked for at boot: until its body record stands, nothing stands
    const std::vector<VivariumFigureView>& figures = get_figures();
    if (figures.empty()) {
        return false;
    }
    for (const VivariumFigureView& figure : figures) {
        bool stands = false;
        for (const VivariumFigureStandView& stand : get_figure_stands()) {
            stands = stands || (stand.object_id == figure.object_id && stand.ground);
        }
        if (!stands) {
            return false;
        }
    }
    return true;
}

}  // namespace ase::adp::godot
