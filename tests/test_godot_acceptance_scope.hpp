#pragma once

/**
 * ASE ADAPTER TESTS - THE SCOPE OF A HOOK RUN, WHICH CRITERIA ONE RUN JUDGES AND WHICH VERDICT FILE IT WRITES
 *
 * @file        test_godot_acceptance_scope.hpp
 * @design      DSGN_066
 * @brief       Reads the scope the unit hook names in the environment and answers which criterion belongs to it
 * @description THE SCOPE OF A HOOK RUN (ARCH_ASE_AUT, section Der Hook-Lauf): the unit hook (tools/ase-forge/
 *              ase-harness/lib/unit_acceptance.py, scope_env) names in ASE_ACCEPTANCE_ONLY what a run judges, in
 *              ASE_ACCEPTANCE_SKIP what it leaves to the other scope and in ASE_ACCEPTANCE_VERDICT_FILE the verdict
 *              file of the scope, the form test_physics_acceptance.cpp reads (RunScope). The drafts of ase-adp-godot
 *              run in a scope of their own (state draft, drafts.json), the active criteria in the fast run
 *              (verdict.json): a draft is judged by a test build before it turns active (skill ase-aut) and never
 *              leaves the fast verdict not green. Without the environment a run holds every criterion and writes
 *              verdict.json.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-28
 * @modified    2026-12-28
 * @version     00.00.00.00001 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/tests/acceptance_criterion.hpp>
#include <ase/tests/acceptance_verdict.hpp>

#include <cstddef>
#include <cstdlib>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

/** What one run judges, what it leaves out, and the verdict file it writes. */
struct RunScope {
    std::vector<std::string> only;
    std::vector<std::string> skip;
    std::string file = ase::tests::acceptance::VERDICT_FILE;
};

/** The comma separated names of `text`; empty for a null or empty text. */
inline std::vector<std::string> scope_names(const char* text) {
    std::vector<std::string> names;
    std::string name;
    for (const char* at = text; at != nullptr && *at != '\0'; ++at) {
        if (*at == ',') {
            if (!name.empty()) {
                names.push_back(name);
            }
            name.clear();
        } else {
            name.push_back(*at);
        }
    }
    if (!name.empty()) {
        names.push_back(name);
    }
    return names;
}

/** Whether `file` is a plain verdict file name: lower case letters, digits and underscores, ending in .json. */
inline bool plain_verdict_name(const std::string& file) {
    const std::string suffix = ".json";
    if (file.size() <= suffix.size() || file.compare(file.size() - suffix.size(), suffix.size(), suffix) != 0) {
        return false;
    }
    for (size_t i = 0u; i + suffix.size() < file.size(); ++i) {
        const char c = file[i];
        if (!((c >= 'a' && c <= 'z') || (c >= '0' && c <= '9') || c == '_')) {
            return false;
        }
    }
    return true;
}

/** The scope the environment of this run names; a file name that is no plain verdict name falls back to verdict.json. */
inline RunScope run_scope() {
    RunScope scope;
    scope.only = scope_names(std::getenv("ASE_ACCEPTANCE_ONLY"));
    scope.skip = scope_names(std::getenv("ASE_ACCEPTANCE_SKIP"));
    const char* file = std::getenv("ASE_ACCEPTANCE_VERDICT_FILE");
    if (file != nullptr && plain_verdict_name(file)) {
        scope.file = file;
    }
    return scope;
}

/** Whether `scope` is the draft run of the hook: it names states, and every name it names is the state draft. */
inline bool draft_scope(const RunScope& scope) {
    if (scope.only.empty()) {
        return false;
    }
    for (const std::string& name : scope.only) {
        if (name != "draft") {
            return false;
        }
    }
    return true;
}

/** Whether `criterion` belongs to `scope`: its state or its scenario named, never skipped. */
inline bool in_scope(const RunScope& scope, const ase::tests::acceptance::Criterion& criterion) {
    for (const std::string& name : scope.skip) {
        if (name == criterion.state || name == criterion.scenario) {
            return false;
        }
    }
    if (scope.only.empty()) {
        return true;
    }
    for (const std::string& name : scope.only) {
        if (name == criterion.state || name == criterion.scenario) {
            return true;
        }
    }
    return false;
}

}  // namespace ase::adp::godot::test
