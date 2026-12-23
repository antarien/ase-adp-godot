#pragma once

/**
 * ASE MODULE ACCEPTANCE TEST - THE MATERIAL PARAMETERS OF LIVING ASSETS, A SOURCE SCENARIO OF ASE-ADP-GODOT
 *
 * @file        test_godot_acceptance_amas.hpp
 * @design      DSGN_016
 * @brief       The material parameters of living assets, a source scenario of ase-adp-godot
 * @description test_godot_acceptance.cpp runs this scenario through the acceptance kernel; the criterion stands as data
 *              in adapter/ase-adp-godot/acceptance/ (PLAN_ASE_AMAS AP 1, AP 13; ARCH_ASE_AMAS, section ase-render-data
 *              and adapter/ase-adp-godot: the adapter passes the three values of the row HUB_RND_MATL as material
 *              parameters to the shaders and computes no state).
 *
 *              THE SCENARIO material_params_passed (AC-AVT-ADP-GODOT-0043, UC-AMAS-29) follows each of the three values
 *              rust, humus and ore along its whole way, in CODE ONLY: every comment of a C++ source is taken out
 *              before a text is searched, so a field name in a comment proves nothing. The drawing reads no hub
 *              (ARCH_ASE_KERNEL_EMBEDDED, Bridge to the Drawing), so the way of a value runs over the ground plugin:
 *                1. ase-pl-ptg reads the field of the row HUB_RND_MATL with sdk::try_get_f32 (PtgHubMatlSyncSystem);
 *                2. ase-pl-ptg files the value under its key on the port (PtgHostGrndMatlExptSystem);
 *                3. the adapter reads that key from the record of the port ptg.ground.matl.v1 (record_value);
 *                4. the adapter sets the value with set_shader_parameter on its uniform matl_<value>;
 *                5. ground_paint_uniforms.gdshaderinc declares the uniform, ground_paint.gdshaderinc paints with it.
 *              wrong counts every missing step of every value, the port name the adapter does not read or the plugin
 *              does not declare, and every adapter source that reads a raw row of the material state
 *              (HUB_ENT_MTL_RUST, HUB_PED_CELL_HUMUS, HUB_GIS_MINR_GENS) itself. THE COUNTER PROBES: raw_probe adds
 *              one code text that reads HUB_ENT_MTL_RUST, drop_probe takes the set_shader_parameter call of matl_rust
 *              out of the adapter code; each must turn the measure red.
 *
 * @module      ase-adp-godot
 * @layer       4 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101396 - assure engine component quality
 * @actor       Engine Unit Test (ENGUTEST)
 * @created     2026-12-11
 * @modified    2026-12-11
 * @version     00.00.00.00001 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/fileio/text_reader.hpp>
#include <ase/tests/acceptance_criterion.hpp>
#include <ase/tests/acceptance_measure.hpp>

#include <array>
#include <cmath>
#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

namespace amas_acc = ase::tests::acceptance;

/**
 * The repository root, two folders above the adapter. The acceptance folder comes as tests/../acceptance, so the path
 * is normalised before its parents are taken: tests/.. is no folder level of its own.
 */
inline std::filesystem::path amas_repo_root() {
    return std::filesystem::path(ASE_ADP_GODOT_ACCEPTANCE_DIR).lexically_normal().parent_path().parent_path()
        .parent_path();
}

/**
 * The code of a C++ text without its comments: line and block comments become one space, string and character
 * literals stay whole (a "//" inside a string is no comment).
 */
inline std::string amas_code_only(const std::string& text) {
    std::string code;
    code.reserve(text.size());
    size_t i = 0u;
    while (i < text.size()) {
        const char c = text[i];
        const char next = i + 1u < text.size() ? text[i + 1u] : '\0';
        if (c == '/' && next == '/') {
            while (i < text.size() && text[i] != '\n') {
                ++i;
            }
            code.push_back(' ');
            continue;
        }
        if (c == '/' && next == '*') {
            i += 2u;
            while (i + 1u < text.size() && !(text[i] == '*' && text[i + 1u] == '/')) {
                ++i;
            }
            i += 2u;
            code.push_back(' ');
            continue;
        }
        if (c == '"' || c == '\'') {
            code.push_back(c);
            ++i;
            while (i < text.size() && text[i] != c) {
                if (text[i] == '\\' && i + 1u < text.size()) {
                    code.push_back(text[i]);
                    ++i;
                }
                code.push_back(text[i]);
                ++i;
            }
            if (i < text.size()) {
                code.push_back(text[i]);
                ++i;
            }
            continue;
        }
        code.push_back(c);
        ++i;
    }
    return code;
}

/** The code of every .cpp and .hpp under src/ and include/ of the adapter. */
inline std::vector<std::string> amas_adapter_sources() {
    std::vector<std::string> texts;
    const std::filesystem::path root = std::filesystem::path(ASE_ADP_GODOT_ACCEPTANCE_DIR).parent_path();
    for (const char* folder : {"src", "include"}) {
        const std::filesystem::path base = root / folder;
        std::error_code error;
        if (!std::filesystem::is_directory(base, error)) {
            continue;
        }
        for (const auto& entry : std::filesystem::recursive_directory_iterator(base, error)) {
            const std::string extension = entry.path().extension().string();
            if (entry.is_regular_file() && (extension == ".cpp" || extension == ".hpp")) {
                texts.push_back(amas_code_only(ase::fileio::read_text(entry.path().string())));
            }
        }
    }
    return texts;
}

/** Does any of `texts` hold `needle`? */
inline bool amas_any_holds(const std::vector<std::string>& texts, const std::string& needle) {
    for (const std::string& text : texts) {
        if (text.find(needle) != std::string::npos) {
            return true;
        }
    }
    return false;
}

/** THE SCENARIO material_params_passed. */
inline amas_acc::Trace material_params_passed(const std::vector<amas_acc::Param>& params) {
    amas_acc::Trace trace;
    trace.dt = 1.0f;  // one sample: the source tree as it stands
    const float raw_probe = amas_acc::param_of(params, "raw_probe");
    const float drop_probe = amas_acc::param_of(params, "drop_probe");
    if (std::isnan(raw_probe) || std::isnan(drop_probe)) {
        return trace;
    }
    std::vector<std::string> adapter = amas_adapter_sources();
    if (adapter.empty()) {
        return trace;
    }
    const std::filesystem::path root = amas_repo_root();
    const std::string ptg = root.string() + "/plugins/ase-pl-ptg/";
    const std::string sync = amas_code_only(ase::fileio::read_text(ptg + "src/hub/ptg_hub_matl_sync_sys.cpp"));
    const std::string expt = amas_code_only(ase::fileio::read_text(ptg + "src/host/ptg_host_grnd_matl_expt_sys.cpp"));
    const std::string ports = amas_code_only(ase::fileio::read_text(ptg + "include/ase/pl/ptg/types/material/types.hpp"));
    const std::string sha = root.string() + "/clients/sha-client-web/sha-web-shader/godot/";
    const std::string uniforms = ase::fileio::read_text(sha + "ground_paint_uniforms.gdshaderinc");
    const std::string paint = ase::fileio::read_text(sha + "ground_paint.gdshaderinc");

    if (raw_probe > 0.5f) {
        adapter.emplace_back("const float rust = hub::get(registry, owner, \"HUB_ENT_MTL_RUST\"_hs);");
    }
    if (drop_probe > 0.5f) {
        const std::string call = "set_shader_parameter(\"matl_rust\"";
        for (std::string& text : adapter) {
            for (size_t at = text.find(call); at != std::string::npos; at = text.find(call)) {
                text.replace(at, call.size(), "set_shader_parameter(\"matl_none\"");
            }
        }
    }

    struct Way {
        const char* value;    // the key on the port
        const char* field;    // the field of the row HUB_RND_MATL
        const char* key;      // the constant of the key in ase-pl-ptg
        const char* uniform;  // the uniform of the ground shader
    };
    const std::array<Way, 3> ways = {{{"rust", "HUB_RND_MATL_RUST", "PTG_HOST_KEY_MATL_RUST", "matl_rust"},
                                      {"humus", "HUB_RND_MATL_HUMUS", "PTG_HOST_KEY_MATL_HUMUS", "matl_humus"},
                                      {"ore", "HUB_RND_MATL_ORE", "PTG_HOST_KEY_MATL_ORE", "matl_ore"}}};
    float wrong = 0.0f;
    for (const Way& way : ways) {
        const std::string value = way.value;
        const std::string uniform = way.uniform;
        // 1. the plugin reads the field of the row with the SDK form of hub::try_get_f32
        wrong += sync.find(std::string("sdk::try_get_f32(r, id, \"") + way.field + "\"_hs") != std::string::npos
                     ? 0.0f : 1.0f;
        // 2. the plugin files the value under its key
        wrong += expt.find(std::string("file_value(first, ") + way.key + ", static_cast<double>(matl." + value + "))") !=
                         std::string::npos
                     ? 0.0f : 1.0f;
        wrong += ports.find(std::string(way.key) + " = \"" + value + "\"") != std::string::npos ? 0.0f : 1.0f;
        // 3. the adapter reads the key from the record of the port
        wrong += amas_any_holds(adapter, "record_value(record, \"" + value + "\")") ? 0.0f : 1.0f;
        // 4. the adapter sets the value on its uniform
        wrong += amas_any_holds(adapter, "set_shader_parameter(\"" + uniform + "\"") ? 0.0f : 1.0f;
        // 5. the shader declares the uniform and paints with it
        wrong += uniforms.find("uniform float " + uniform + "[") != std::string::npos ? 0.0f : 1.0f;
        wrong += paint.find(uniform + "[m]") != std::string::npos ? 0.0f : 1.0f;
    }
    // the port: declared by the plugin, read by the adapter
    wrong += ports.find("PTG_HOST_PORT_GROUND_MATL = \"ptg.ground.matl.v1\"") != std::string::npos ? 0.0f : 1.0f;
    wrong += amas_any_holds(adapter, "\"ptg.ground.matl.v1\"") ? 0.0f : 1.0f;
    // the adapter computes nothing of its own: no raw row of the material state in its code
    const std::array<const char*, 3> raw = {"HUB_ENT_MTL_RUST", "HUB_PED_CELL_HUMUS", "HUB_GIS_MINR_GENS"};
    for (const std::string& text : adapter) {
        bool reads_raw = false;
        for (const char* row : raw) {
            reads_raw = reads_raw || text.find(row) != std::string::npos;
        }
        wrong += reads_raw ? 1.0f : 0.0f;
    }
    amas_acc::record(trace, "wrong", wrong);
    return trace;
}

}  // namespace ase::adp::godot::test
