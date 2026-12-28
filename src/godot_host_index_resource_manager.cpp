/**
 * ASE RESOURCE MANAGER IMPLEMENTATION (OOP-ECS Bridge)
 *
 * @file        godot_host_index_resource_manager.cpp
 * @brief       GodotHostResourceManager bundle index - the text of the bundle index read into its units and data files
 * @description parse_index reads the bundle index the boot loads from: one data root, one unit line per unit with its
 *              fields, one data line per data file, comment lines skipped; fields_of splits one of its values at the
 *              blanks. They stood in godot_host_boot_resource_manager.cpp; the class header hands every function doc
 *              to its definition (register P2153, INST_ASE_LINT 8.1), and with the docs that part would pass the
 *              dedication floor, so the reader of the index takes its own part, signature and body unchanged.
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
 *   bundle index text            VivariumBundleInfo
 *   ┌────────────────┐          ┌────────────────────────────────────┐
 *   │ data_root,     │ ───────> │ data_root, units (six fields),     │
 *   │ unit, data     │          │ data files                         │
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

#include <ase/adp/godot/godot_host_bundle_info.hpp>             // VivariumBundleInfo, VivariumBundleUnit
#include <ase/adp/godot/godot_host_resource_manager_class.hpp>  // GodotHostResourceManager
#include <ase/adp/godot/host/types.hpp>                         // GODOT_BUNDLE_*: the keys and the separator

#include <cstddef>
#include <string>
#include <vector>

namespace ase::adp::godot {

namespace {

/** The words of one index value, split at blanks. */
std::vector<std::string> fields_of(const std::string& value) {
    std::vector<std::string> fields;
    std::string field;
    for (const char c : value) {
        if (c == ' ' || c == '\t') {
            if (!field.empty()) {
                fields.push_back(field);
                field.clear();
            }
        } else {
            field.push_back(c);
        }
    }
    if (!field.empty()) {
        fields.push_back(field);
    }
    return fields;
}

}  // namespace

// THE BUNDLE INDEX

/**
 * The bundle index text, parsed: one `data_root`, one `unit` line per unit with six fields, a
 * `data` line per data file, '#' lines as comments. false - and `out` emptied - for an index
 * without data root or unit, a unit line of another shape, or a line of an unknown key: an
 * index this adapter does not understand is never half read.
 */
bool GodotHostResourceManager::parse_index(const std::string& text, VivariumBundleInfo& out) {
    out = VivariumBundleInfo{};
    const std::string separator(GODOT_BUNDLE_SEPARATOR);
    std::size_t start = 0u;
    while (start < text.size()) {
        const std::size_t newline = text.find('\n', start);
        const std::size_t end = newline == std::string::npos ? text.size() : newline;
        std::string line = text.substr(start, end - start);
        start = end + 1u;
        while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) {
            line.pop_back();
        }
        if (line.empty() || line[0] == '#') {
            continue;
        }
        const std::size_t at = line.find(separator);
        if (at == std::string::npos) {
            out = VivariumBundleInfo{};
            return false;
        }
        const std::string key = line.substr(0u, at);
        const std::string value = line.substr(at + separator.size());
        if (key == GODOT_BUNDLE_KEY_DATA_ROOT) {
            out.data_root = value;
        } else if (key == GODOT_BUNDLE_KEY_UNIT) {
            const std::vector<std::string> fields = fields_of(value);
            if (fields.size() != GODOT_BUNDLE_UNIT_FIELDS) {
                out = VivariumBundleInfo{};
                return false;
            }
            VivariumBundleUnit unit;
            unit.unit = fields[0];
            unit.library = fields[1];
            unit.manifest = fields[2];
            unit.version = fields[3];
            unit.api_version = fields[4];
            out.units.push_back(unit);
        } else if (key == GODOT_BUNDLE_KEY_DATA) {
            out.data.push_back(value);
        } else {
            out = VivariumBundleInfo{};
            return false;
        }
    }
    if (out.data_root.empty() || out.units.empty()) {
        out = VivariumBundleInfo{};
        return false;
    }
    return true;
}

}  // namespace ase::adp::godot
