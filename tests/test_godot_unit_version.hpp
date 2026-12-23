/**
 * ASE ADAPTER TESTS - THE VERSION FILE OF A UNIT
 *
 * @file        test_godot_unit_version.hpp
 * @design      DSGN_016
 * @brief       A word of the VERSION file of a unit of the bundle, read from the source tree
 * @description Every tile of the loading screen carries the version and the status its unit's VERSION file holds
 *              (PLAN_ASE_VIVARIUM_PREP_LOADER V1, V2): stage_native.py writes both into build.identity, and the
 *              view reads them from there. The tests that judge a tile read the same file the stage reads: the
 *              acceptance scenario start_tiles_identity (test_godot_acceptance_tiles.hpp) and the host case 10.6
 *              (test_godot_host_unitload.cpp). One reader for both, so the two never read the file differently.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-12
 * @modified    2026-12-12
 * @version     00.00.00.00000 [seed]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#pragma once

#include <ase/adp/godot/godot_start_tiles.hpp>
#include <ase/fileio/path.hpp>
#include <ase/fileio/text_reader.hpp>

#include <sstream>
#include <string>

namespace ase::adp::godot::test {

/**
 * The word behind <UNIT><suffix>= in the VERSION file of `unit` under the source tree `root`: the version with an
 * empty suffix, the status with "_STATUS"; empty without the file or the line. The adapter's file stands under
 * adapter/, a plugin's under plugins/, every other unit's under modules/.
 */
inline std::string unit_version_word(const std::string& root, const std::string& unit, const std::string& suffix) {
    const bool plugin = unit.compare(0u, 7u, "ase-pl-") == 0;
    const std::string folder = unit == GODOT_TILE_ADAPTER ? "adapter/" : (plugin ? "plugins/" : "modules/");
    std::istringstream file(ase::fileio::read_text(ase::fileio::path_join(root, folder + unit + "/VERSION")));
    std::string key;
    for (const char letter : unit) {
        key += letter == '-' ? '_' : static_cast<char>(letter >= 'a' && letter <= 'z' ? letter - 'a' + 'A' : letter);
    }
    key += suffix + "=";
    std::string line;
    while (std::getline(file, line)) {
        if (line.compare(0u, key.size(), key) == 0) {
            return line.substr(key.size());
        }
    }
    return {};
}

}  // namespace ase::adp::godot::test
