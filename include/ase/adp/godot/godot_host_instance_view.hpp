#pragma once

/**
 * ASE GODOT ADAPTER - HOST INSTANCE VIEW
 *
 * @file        godot_host_instance_view.hpp
 * @brief       One drawn organ's instance as the last snapshot of its instance port showed it
 * @description The copy GodotHostResourceManager keeps of one instance record: the plant-local 3x4 of every drawn
 *              organ. The one purpose of godot_host_organ_view_instance.hpp, which reached more than a hundred own
 *              units of the avt build and took no changed line (header ratchet, operator decision 2026-11-21, A1839):
 *              it is dedicated and stays a pure collector of this header. Its width comes from
 *              port/view/instance/types.hpp alone, so the tile and sway defaults of an organ view no longer reach
 *              every unit that holds an instance.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-03
 * @modified    2026-12-03
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/port/view/instance/types.hpp>

#include <cstdint>

namespace ase::adp::godot {

/**
 * One organ's instance as the last snapshot of its instance port showed it - a copy. The twelve values
 * are the plant-local 3x4 ase-render-data computed, in the row order of MultiMesh::set_buffer for
 * TRANSFORM_3D; the view hands them over unchanged and stands the plant at its patch as a scene node.
 * The organ record of the same object id names body and order.
 */
struct VivariumInstanceView {
    uint32_t object_id = 0;                    // the organ, as the plugin names it on its port
    float    rows[GODOT_INSTANCE_VALUES] = {};  // row 0 (east), row 1 (up), row 2 (north): x, y, z axis and origin
};

}  // namespace ase::adp::godot
