#pragma once

/**
 * ASE RESOURCE MANAGER (NOT A COMPONENT!)
 *
 * @file        godot_host_camp_resource_manager.hpp
 * @brief       GodotHostResourceManager camp - the keys of the camp ports and the form of a camp id
 * @description The keys of the five camp ports (place, hull, part, body, refuel) the adapter writes into and reads
 *              from ase-pl-ingle, the value of the key fuel and the largest id a camp port carries. They stood in the
 *              anonymous namespace of godot_host_resource_manager.cpp; the split of that source by purpose (register
 *              D3291) declares them here, private to the parts under src, read by GodotHostResourceManager::
 *              read_camp_bodies and read_camp_refuels in godot_host_camp_resource_manager.cpp and by the self test,
 *              every name, value and comment unchanged.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-26
 * @modified    2026-12-26
 * @version     00.00.00.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * FLYWEIGHT PATTERN (INST_ASE_ECS_SER)
 *
 *   read_camp_bodies()           Camp ports (ase-pl-ingle)
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ camp_bodies_   │ <─────── │ one record per part body           │
 *   │ camp_refuels_  │ <─────── │ one record per keeper laying wood  │
 *   └────────────────┘          └────────────────────────────────────┘
 *
 * ECS RESOURCE MANAGER HEADER COMPLIANCE
 *
 * [ ] NOT a Component - lives outside ECS registry
 * [ ] Accessed via registry.ctx().get<ResourceManager&>()
 * [ ] Components store ONLY uint32_t IDs
 * [ ] Header contains ONLY declarations (implementations in .cpp!)
 * [ ] Thread-safe method signatures (const where possible)
 * [ ] store_*(), get_*(), remove_*(), has_*() method pattern
 * [ ] clear_all() for shutdown cleanup
 * [ ] Private mutex for thread safety
 * [ ] Private maps for resource storage
 * [ ] NO inline implementations (prevents mass rebuilds!)
 */

namespace ase::adp::godot {

/**
 * THE KEYS OF THE CAMP PORTS (T.3, T.7): the adapter writes place, hull and part requests for ase-pl-ingle and reads
 * one record per part body and per keeper back. Only this unit reads them, so they stand here and not in types.hpp.
 */
// The camp ports of ase-pl-ingle (PLAN_ASE_VIVARIUM_PHASE_08_FIRECAMP T.3, T.7; IGL_HOST_KEY_* of its types.hpp).
inline constexpr const char* kCampKeyEast = "x";        // camp and part request: metres east (IGL_HOST_KEY_X)
inline constexpr const char* kCampKeyNorth = "y";       // camp and part request: metres north, the second horizontal axis (IGL_HOST_KEY_Y)
inline constexpr const char* kCampKeyDrop = "drop";     // part request: release height above the stem foot, metres
inline constexpr const char* kCampKeyFall = "fall";     // part request: fall speed in still air, m/s
inline constexpr const char* kCampKeyMass = "mass";     // part request: mass of the recipe variant, kg
inline constexpr const char* kCampKeyMake = "make";     // part, hull and body: name id of the recipe variant
inline constexpr const char* kCampKeyFuel = "fuel";     // part request: present on a part that burns
inline constexpr const char* kCampKeyRough = "rough";   // part request: roughness of the recipe variant, metres beneath its convex hull (IGL_HOST_KEY_ROUGH)
inline constexpr const char* kCampKeyHullX = "hx";      // hull request: corner, metres east of the centre of mass
inline constexpr const char* kCampKeyHullY = "hy";      // hull request: corner, metres above the centre of mass
inline constexpr const char* kCampKeyHullZ = "hz";      // hull request: corner, metres north of the centre of mass
inline constexpr const char* kCampKeyPatch = "patch";   // body record: the patch whose frame the body lies in
inline constexpr const char* kCampKeyTurnX = "tx";      // body record and part request: rotation vector, east component, radians
inline constexpr const char* kCampKeyTurnY = "ty";      // body record and part request: rotation vector, up component, radians
inline constexpr const char* kCampKeyTurnZ = "tz";      // body record and part request: rotation vector, north component, radians
inline constexpr const char* kCampKeyLow = "low";      // body record: metres of the lowest hull corner over the ground under it (IGL_HOST_KEY_LOW), absent until measured
inline constexpr const char* kCampKeyBody = "body";     // refuel record: the fuel body the keeper lays wood on
inline constexpr const char* kCampKeyCell = "cell";     // refuel record: the fire cell of that body
inline constexpr double kCampFuelMark = 1.0;            // the value the key fuel carries; the plugin reads its presence
inline constexpr double kCampIdMax = 4294967295.0;      // the largest entity id or name id a uint32_t holds

}  // namespace ase::adp::godot
