/**
 * ASE GODOT ADAPTER - THE LOAD ORDER OF THE BUNDLE
 *
 * @file        godot_host_bundle_order.cpp
 * @brief       The units of the bundle in the load order of the kernel, each with the places of what it requires
 * @description Described in godot_host_bundle_order.hpp. GodotHostResourceManager::read_manifests calls it once per
 *              boot, behind the last manifest it read.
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

#include <ase/adp/godot/godot_host_bundle_order.hpp>
#include <ase/kernel/kernel_host_load_order.hpp>

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace ase::adp::godot {

bool bundle_load_order(VivariumBundleInfo& bundle, std::vector<std::string>& manifests) {
    const std::size_t count = bundle.units.size();
    if (manifests.size() != count) {
        return false;
    }
    std::vector<const char*> bytes;
    std::vector<uint32_t> lengths;
    for (const std::string& manifest : manifests) {
        bytes.push_back(manifest.c_str());
        lengths.push_back(static_cast<uint32_t>(manifest.size()));
    }
    std::vector<uint32_t> order(count, 0u);
    std::vector<uint8_t> needs(count * count, 0u);
    if (ase::kernel::host_load_order(bytes.data(), lengths.data(), static_cast<uint32_t>(count), order.data(),
                                     needs.data()) != ase::kernel::HostStatusOk) {
        return false;
    }
    std::vector<VivariumBundleUnit> units;
    std::vector<std::string> texts;
    units.reserve(count);
    texts.reserve(count);
    for (const uint32_t index : order) {
        VivariumBundleUnit unit = bundle.units[index];
        unit.needs.clear();
        // a required unit stands before the one that requires it, so its place is already laid
        for (uint32_t place = 0u; place < units.size(); ++place) {
            if (needs[static_cast<std::size_t>(index) * count + order[place]] != 0u) {
                unit.needs.push_back(place);
            }
        }
        units.push_back(unit);
        texts.push_back(manifests[index]);
    }
    bundle.units.swap(units);
    manifests.swap(texts);
    return true;
}

}  // namespace ase::adp::godot
