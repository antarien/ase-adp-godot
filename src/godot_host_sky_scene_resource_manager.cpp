/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_sky_scene_resource_manager.cpp
 * @brief       GodotHostResourceManager sky scene view - the records of the sky port as one VivariumSkyView
 * @description sky_view_of turns the records of the sky port of ase-pl-sky into one view: sun, ambient, background
 *              and fog, and a slot for every moon, comet, planet, companion, half, belt, shower, eclipse and
 *              predicted eclipse, with the turn of the star sphere and the wind drift. GodotHostResourceManager::
 *              read_sky reads it with every snapshot. The function stood in godot_host_resource_manager.cpp; the
 *              split of that source by purpose (register D3291, P2115) lays it here, signature and body unchanged.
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
 *   read_sky()                   Sky port (ase-pl-sky)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ sky_view_of    │ <─────── │ sun, ambient, background, fog,     │
 *   │ (VivariumSky-  │          │ moon, comet, planet, companion,    │
 *   │  View)         │          │ fragment, belt, shower, eclipse,   │
 *   │                │          │ eclipse next, turn, wind records   │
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

#include "godot_host_sky_resource_manager.hpp"

#include <ase/adp/godot/godot_host_record.hpp>                 // record_value
#include <ase/adp/godot/godot_host_sky_view.hpp>               // VivariumSkyView and its slot views
#include <ase/adp/godot/port/record/types.hpp>                 // GODOT_KEY_X, GODOT_KEY_Y, GODOT_KEY_Z
#include <ase/adp/godot/types.hpp>                             // GODOT_SKY_RECORD_*, GODOT_SKY_*_MAX

#include <cmath>
#include <cstdint>
#include <vector>

namespace ase::adp::godot {

using ase::kernel::KernelHostRecord;

/**
 * The four records of the sky port and its brightest moon as one view. false for a set without one of the
 * four records, a record that misses a key, or a value that is no finite number: ase-pl-sky lays all four
 * records with all their keys in one publication, and a moon record with all of its keys for every visible
 * moon (SkyHostScneExptSystem), so a gap is a broken port - never a scene lit from the origin or in black.
 * Every moon record takes the next slot of the view; without one the view stands with no moon in the sky.
 * Every comet record takes the next comet slot the same way (usecase:101274 - track the comets), every
 * planet record the next planet slot (usecase:101273 - track the neighbour planet), every companion record
 * the next companion slot (usecase:101272 - track the companion star), every fragment record the next slot
 * of the halves of Aurora (usecase:101384 - place sun and moon spatially), every belt record the next belt
 * slot (usecase:2758 - generated asteroids).
 */
bool sky_view_of(const std::vector<KernelHostRecord>& records, uint32_t written, VivariumSkyView& out) {
    out = VivariumSkyView{};
    const KernelHostRecord* sun = sky_record(records, written, GODOT_SKY_RECORD_SUN);
    const KernelHostRecord* ambient = sky_record(records, written, GODOT_SKY_RECORD_AMBIENT);
    const KernelHostRecord* background = sky_record(records, written, GODOT_SKY_RECORD_BACKGROUND);
    const KernelHostRecord* fog = sky_record(records, written, GODOT_SKY_RECORD_FOG);
    if (sun == nullptr || ambient == nullptr || background == nullptr || fog == nullptr) {
        return false;
    }
    out.sun_x = record_value(*sun, GODOT_KEY_X);
    out.sun_y = record_value(*sun, GODOT_KEY_Y);
    out.sun_z = record_value(*sun, GODOT_KEY_Z);
    out.sun_r = record_value(*sun, GODOT_KEY_R);
    out.sun_g = record_value(*sun, GODOT_KEY_G);
    out.sun_b = record_value(*sun, GODOT_KEY_B);
    out.sun_intensity = record_value(*sun, GODOT_KEY_INTENSITY);
    out.sun_size = record_value(*sun, GODOT_KEY_SIZE);
    out.sun_disc_r = record_value(*sun, GODOT_KEY_DISC_R);
    out.sun_disc_g = record_value(*sun, GODOT_KEY_DISC_G);
    out.sun_disc_b = record_value(*sun, GODOT_KEY_DISC_B);
    out.ambient_r = record_value(*ambient, GODOT_KEY_R);
    out.ambient_g = record_value(*ambient, GODOT_KEY_G);
    out.ambient_b = record_value(*ambient, GODOT_KEY_B);
    out.ambient_intensity = record_value(*ambient, GODOT_KEY_INTENSITY);
    out.background_r = record_value(*background, GODOT_KEY_R);
    out.background_g = record_value(*background, GODOT_KEY_G);
    out.background_b = record_value(*background, GODOT_KEY_B);
    out.fog_r = record_value(*fog, GODOT_KEY_R);
    out.fog_g = record_value(*fog, GODOT_KEY_G);
    out.fog_b = record_value(*fog, GODOT_KEY_B);
    out.fog_near = record_value(*fog, GODOT_KEY_NEAR);
    out.fog_far = record_value(*fog, GODOT_KEY_FAR);
    out.fog_shimmer = record_value(*fog, GODOT_KEY_SHIMMER);
    const double values[] = {out.sun_x,        out.sun_y,        out.sun_z,         out.sun_r,
                             out.sun_g,        out.sun_b,        out.sun_intensity, out.sun_size,
                             out.sun_disc_r,   out.sun_disc_g,   out.sun_disc_b,    out.ambient_r,
                             out.ambient_g,    out.ambient_b,    out.ambient_intensity,
                             out.background_r, out.background_g, out.background_b,  out.fog_r,
                             out.fog_g,        out.fog_b,        out.fog_near,      out.fog_far,
                             out.fog_shimmer};
    for (const double value : values) {
        if (!std::isfinite(value)) {
            out = VivariumSkyView{};
            return false;
        }
    }
    // the moons: every moon record must be whole, and each takes the next slot - its own light and disc
    for (uint32_t i = 0u; i < written && i < records.size(); ++i) {
        if (records[i].object_id != GODOT_SKY_RECORD_MOON) {
            continue;
        }
        if (out.moons >= GODOT_SKY_MOONS_MAX) {
            out = VivariumSkyView{};
            return false;
        }
        const KernelHostRecord& moon = records[i];
        const double moon_values[] = {record_value(moon, GODOT_KEY_X), record_value(moon, GODOT_KEY_Y),
                                      record_value(moon, GODOT_KEY_Z), record_value(moon, GODOT_KEY_R),
                                      record_value(moon, GODOT_KEY_G), record_value(moon, GODOT_KEY_B),
                                      record_value(moon, GODOT_KEY_INTENSITY), record_value(moon, GODOT_KEY_SIZE),
                                      record_value(moon, GODOT_KEY_DISC_R),    record_value(moon, GODOT_KEY_DISC_G),
                                      record_value(moon, GODOT_KEY_DISC_B)};
        for (const double value : moon_values) {
            if (!std::isfinite(value)) {
                out = VivariumSkyView{};
                return false;
            }
        }
        VivariumMoonView& slot = out.moon[out.moons];
        slot.x = moon_values[0];
        slot.y = moon_values[1];
        slot.z = moon_values[2];
        slot.r = moon_values[3];
        slot.g = moon_values[4];
        slot.b = moon_values[5];
        slot.intensity = moon_values[6];
        slot.size = moon_values[7];
        // the disc colour ase-pl-sky files: the moonlight darkened by the shadow of a lunar eclipse (usecase:101276)
        slot.disc_r = moon_values[8];
        slot.disc_g = moon_values[9];
        slot.disc_b = moon_values[10];
        out.moons += 1u;
    }
    // the comets: every comet record must be whole, and each takes the next slot - its head and its tail
    for (uint32_t i = 0u; i < written && i < records.size(); ++i) {
        if (records[i].object_id != GODOT_SKY_RECORD_COMET) {
            continue;
        }
        if (out.comets >= GODOT_SKY_COMETS_MAX) {
            out = VivariumSkyView{};
            return false;
        }
        const KernelHostRecord& comet = records[i];
        const double comet_values[] = {record_value(comet, GODOT_KEY_X),      record_value(comet, GODOT_KEY_Y),
                                       record_value(comet, GODOT_KEY_Z),      record_value(comet, GODOT_KEY_INTENSITY),
                                       record_value(comet, GODOT_KEY_TAIL_X), record_value(comet, GODOT_KEY_TAIL_Y),
                                       record_value(comet, GODOT_KEY_TAIL_Z), record_value(comet, GODOT_KEY_LENGTH)};
        for (const double value : comet_values) {
            if (!std::isfinite(value)) {
                out = VivariumSkyView{};
                return false;
            }
        }
        VivariumCometView& slot = out.comet[out.comets];
        slot.x = comet_values[0];
        slot.y = comet_values[1];
        slot.z = comet_values[2];
        slot.intensity = comet_values[3];
        slot.tail_x = comet_values[4];
        slot.tail_y = comet_values[5];
        slot.tail_z = comet_values[6];
        slot.length = comet_values[7];
        out.comets += 1u;
    }
    // the planets: every planet record must be whole, and each takes the next slot - its disc
    for (uint32_t i = 0u; i < written && i < records.size(); ++i) {
        if (records[i].object_id != GODOT_SKY_RECORD_PLANET) {
            continue;
        }
        if (out.planets >= GODOT_SKY_PLANETS_MAX) {
            out = VivariumSkyView{};
            return false;
        }
        const KernelHostRecord& planet = records[i];
        const double planet_values[] = {record_value(planet, GODOT_KEY_X), record_value(planet, GODOT_KEY_Y),
                                        record_value(planet, GODOT_KEY_Z), record_value(planet, GODOT_KEY_SIZE),
                                        record_value(planet, GODOT_KEY_PHASE)};
        for (const double value : planet_values) {
            if (!std::isfinite(value)) {
                out = VivariumSkyView{};
                return false;
            }
        }
        VivariumPlanetView& slot = out.planet[out.planets];
        slot.x = planet_values[0];
        slot.y = planet_values[1];
        slot.z = planet_values[2];
        slot.size = planet_values[3];
        slot.phase = planet_values[4];
        out.planets += 1u;
    }
    // the companion stars: every companion record must be whole, and each takes the next slot - its disc
    for (uint32_t i = 0u; i < written && i < records.size(); ++i) {
        if (records[i].object_id != GODOT_SKY_RECORD_COMPANION) {
            continue;
        }
        if (out.companions >= GODOT_SKY_COMPANIONS_MAX) {
            out = VivariumSkyView{};
            return false;
        }
        const KernelHostRecord& companion = records[i];
        const double companion_values[] = {record_value(companion, GODOT_KEY_X),    record_value(companion, GODOT_KEY_Y),
                                           record_value(companion, GODOT_KEY_Z),    record_value(companion, GODOT_KEY_SIZE),
                                           record_value(companion, GODOT_KEY_INTENSITY)};
        for (const double value : companion_values) {
            if (!std::isfinite(value)) {
                out = VivariumSkyView{};
                return false;
            }
        }
        VivariumCompanionView& slot = out.companion[out.companions];
        slot.x = companion_values[0];
        slot.y = companion_values[1];
        slot.z = companion_values[2];
        slot.size = companion_values[3];
        slot.intensity = companion_values[4];
        out.companions += 1u;
    }
    // the moon halves: every fragment record must be whole, and each takes the next slot - its disc
    for (uint32_t i = 0u; i < written && i < records.size(); ++i) {
        if (records[i].object_id != GODOT_SKY_RECORD_FRAGMENT) {
            continue;
        }
        if (out.fragments >= GODOT_SKY_FRAGMENTS_MAX) {
            out = VivariumSkyView{};
            return false;
        }
        const KernelHostRecord& fragment = records[i];
        const double fragment_values[] = {record_value(fragment, GODOT_KEY_X),    record_value(fragment, GODOT_KEY_Y),
                                          record_value(fragment, GODOT_KEY_Z),    record_value(fragment, GODOT_KEY_SIZE),
                                          record_value(fragment, GODOT_KEY_INTENSITY)};
        for (const double value : fragment_values) {
            if (!std::isfinite(value)) {
                out = VivariumSkyView{};
                return false;
            }
        }
        VivariumFragmentView& slot = out.fragment[out.fragments];
        slot.x = fragment_values[0];
        slot.y = fragment_values[1];
        slot.z = fragment_values[2];
        slot.size = fragment_values[3];
        slot.intensity = fragment_values[4];
        out.fragments += 1u;
    }
    // the asteroid belts: every belt record must be whole, and each takes the next slot - its grains
    for (uint32_t i = 0u; i < written && i < records.size(); ++i) {
        if (records[i].object_id != GODOT_SKY_RECORD_BELT) {
            continue;
        }
        if (out.belts >= GODOT_SKY_BELTS_MAX) {
            out = VivariumSkyView{};
            return false;
        }
        const KernelHostRecord& belt = records[i];
        const double belt_values[] = {record_value(belt, GODOT_KEY_X),         record_value(belt, GODOT_KEY_Y),
                                      record_value(belt, GODOT_KEY_Z),         record_value(belt, GODOT_KEY_SPAN),
                                      record_value(belt, GODOT_KEY_INTENSITY), record_value(belt, GODOT_KEY_DENSITY)};
        for (const double value : belt_values) {
            if (!std::isfinite(value)) {
                out = VivariumSkyView{};
                return false;
            }
        }
        VivariumBeltView& slot = out.belt[out.belts];
        slot.x = belt_values[0];
        slot.y = belt_values[1];
        slot.z = belt_values[2];
        slot.span = belt_values[3];
        slot.intensity = belt_values[4];
        slot.density = belt_values[5];
        out.belts += 1u;
    }
    // the meteor showers: every shower record must be whole, and each takes the next slot - its streaks
    for (uint32_t i = 0u; i < written && i < records.size(); ++i) {
        if (records[i].object_id != GODOT_SKY_RECORD_SHOWER) {
            continue;
        }
        if (out.showers >= GODOT_SKY_SHOWERS_MAX) {
            out = VivariumSkyView{};
            return false;
        }
        const KernelHostRecord& shower = records[i];
        const double shower_values[] = {record_value(shower, GODOT_KEY_X),         record_value(shower, GODOT_KEY_Y),
                                        record_value(shower, GODOT_KEY_Z),         record_value(shower, GODOT_KEY_INTENSITY),
                                        record_value(shower, GODOT_KEY_RATE)};
        for (const double value : shower_values) {
            if (!std::isfinite(value)) {
                out = VivariumSkyView{};
                return false;
            }
        }
        VivariumShowerView& slot = out.shower[out.showers];
        slot.x = shower_values[0];
        slot.y = shower_values[1];
        slot.z = shower_values[2];
        slot.intensity = shower_values[3];
        slot.rate = shower_values[4];
        out.showers += 1u;
    }
    // the eclipse: a standing eclipse record must be whole and takes the next slot - the jump to an eclipse
    // reads its kind and the hours to its maximum (usecase:101276 - predict the eclipses)
    for (uint32_t i = 0u; i < written && i < records.size(); ++i) {
        if (records[i].object_id != GODOT_SKY_RECORD_ECLIPSE) {
            continue;
        }
        if (out.eclipses >= GODOT_SKY_ECLIPSES_MAX) {
            out = VivariumSkyView{};
            return false;
        }
        const KernelHostRecord& eclipse = records[i];
        const double eclipse_values[] = {record_value(eclipse, GODOT_KEY_KIND), record_value(eclipse, GODOT_KEY_OBSCURATION),
                                         record_value(eclipse, GODOT_KEY_HOURS_TO_MAX), record_value(eclipse, GODOT_KEY_DURATION)};
        for (const double value : eclipse_values) {
            if (!std::isfinite(value)) {
                out = VivariumSkyView{};
                return false;
            }
        }
        VivariumEclipseView& slot = out.eclipse[out.eclipses];
        slot.kind = eclipse_values[0];
        slot.obscuration = eclipse_values[1];
        slot.hours_to_max = eclipse_values[2];
        slot.duration = eclipse_values[3];
        out.eclipses += 1u;
    }
    // the predicted eclipses: an eclipse next record must be whole and takes the next slot - the jump to an
    // eclipse seeks the clock by its game hours (usecase:101276 - predict the eclipses)
    for (uint32_t i = 0u; i < written && i < records.size(); ++i) {
        if (records[i].object_id != GODOT_SKY_RECORD_ECLIPSE_NEXT) {
            continue;
        }
        if (out.eclipse_nexts >= GODOT_SKY_ECLIPSE_NEXTS_MAX) {
            out = VivariumSkyView{};
            return false;
        }
        const KernelHostRecord& prediction = records[i];
        const double next_values[] = {record_value(prediction, GODOT_KEY_NEXT_SOLAR),
                                      record_value(prediction, GODOT_KEY_NEXT_LUNAR),
                                      record_value(prediction, GODOT_KEY_NEXT_MOONRISE)};
        for (const double value : next_values) {
            if (!std::isfinite(value)) {
                out = VivariumSkyView{};
                return false;
            }
        }
        VivariumEclipseNextView& slot = out.eclipse_next[out.eclipse_nexts];
        slot.next_solar = next_values[0];
        slot.next_lunar = next_values[1];
        slot.next_moonrise = next_values[2];
        out.eclipse_nexts += 1u;
    }
    // the turn of the star sphere: at most one record, whole - the starfield turns by it every frame, and its
    // marks tell whether the stars port carries a new set (the stars themselves stand on the stars port)
    for (uint32_t i = 0u; i < written && i < records.size(); ++i) {
        if (records[i].object_id != GODOT_SKY_RECORD_TURN) {
            continue;
        }
        if (out.turn_known) {
            out = VivariumSkyView{};
            return false;
        }
        const KernelHostRecord& turn = records[i];
        const double turn_values[] = {record_value(turn, GODOT_KEY_W),           record_value(turn, GODOT_KEY_X),
                                      record_value(turn, GODOT_KEY_Y),           record_value(turn, GODOT_KEY_Z),
                                      record_value(turn, GODOT_KEY_SET_SIDEREAL), record_value(turn, GODOT_KEY_SET_ZENITH),
                                      record_value(turn, GODOT_KEY_SET_MOON)};
        for (const double value : turn_values) {
            if (!std::isfinite(value)) {
                out = VivariumSkyView{};
                return false;
            }
        }
        out.turn_w = turn_values[0];
        out.turn_x = turn_values[1];
        out.turn_y = turn_values[2];
        out.turn_z = turn_values[3];
        out.set_sidereal = turn_values[4];
        out.set_zenith = turn_values[5];
        out.set_moon = turn_values[6];
        out.turn_known = true;
    }
    // the wind drift (ase-pl-sky SKY_HOST_RECORD_WIND): at most one record, whole and inside its ranges - the
    // haze and the cloud banks move along it. ase-pl-sky files it only once wind arrived; a set without it
    // leaves wind_known false here, and the read keeps the drift of the last set that carried one.
    for (uint32_t i = 0u; i < written && i < records.size(); ++i) {
        if (records[i].object_id != GODOT_SKY_RECORD_WIND) {
            continue;
        }
        if (out.wind_known) {
            out = VivariumSkyView{};
            return false;
        }
        const KernelHostRecord& wind = records[i];
        const double drift_x = record_value(wind, GODOT_KEY_DRIFT_X);
        const double drift_z = record_value(wind, GODOT_KEY_DRIFT_Z);
        const double share = record_value(wind, GODOT_KEY_WIND);
        const bool drift_inside = drift_x >= GODOT_SKY_DRIFT_MIN && drift_x <= GODOT_SKY_DRIFT_MAX &&
                                  drift_z >= GODOT_SKY_DRIFT_MIN && drift_z <= GODOT_SKY_DRIFT_MAX;
        const bool share_inside = share >= GODOT_SKY_WIND_MIN && share <= GODOT_SKY_WIND_MAX;
        if (!drift_inside || !share_inside) {
            out = VivariumSkyView{};
            return false;
        }
        out.drift_x = drift_x;
        out.drift_z = drift_z;
        out.wind = share;
        out.wind_known = true;
    }
    out.known = true;
    return true;
}

}  // namespace ase::adp::godot
