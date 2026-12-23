#pragma once

/**
 * ASE GODOT ADAPTER - THE LOAD ORDER OF THE BUNDLE
 *
 * @file        godot_host_bundle_order.hpp
 * @brief       Puts the units of the bundle into the order the kernel loads them in and names what each one needs
 * @description The bundle index lists the units by name. The kernel loads them by their manifests, each behind the
 *              units it requires. The start screen lights one tile per unit in that order, so the adapter asks the
 *              kernel for it (host_load_order, kernel_host_load_order.hpp) and holds no order of its own.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_016
 * @category    ecs/module
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-21
 * @modified    2026-12-21
 * @version     00.00.00.00001 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_bundle_info.hpp>

#include <string>
#include <vector>

namespace ase::adp::godot {

/**
 * Orders the units of `bundle` and their manifest texts `manifests`, one per unit in the same sequence, as the kernel
 * loads them, and files on each unit the places of the units it requires (VivariumBundleUnit::needs), all before it.
 *
 * @return false with both left as they came: a manifest the kernel cannot read, a ring of dependencies, or another
 *         number of manifests than units. KernelEmbeddedHost::load_units refuses such a bundle and names the unit.
 */
[[nodiscard]] bool bundle_load_order(VivariumBundleInfo& bundle, std::vector<std::string>& manifests);

}  // namespace ase::adp::godot
