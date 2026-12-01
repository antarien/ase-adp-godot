/**
 * ASE GODOT ADAPTER - HUD WATER MARK PLACES, THE PART WITHOUT A GODOT TYPE
 *
 * @file        godot_vivarium_hud_water_places_pure.cpp
 * @brief       Where the water marks stand in the world: along every brook and at every vessel that holds water
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD_EXT_2 rows 13f and 133, see godot_vivarium_hud_water_places_pure.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_067
 * @category    ecs/module
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-11-29
 * @modified    2026-12-01
 * @version     00.00.01.00002 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_vivarium_hud_water_places_pure.hpp>
#include <ase/adp/godot/hud/style/types.hpp>

#include <ase/math/math.hpp>

namespace ase::adp::godot {

uint32_t brook_spots(double x, double z, double end_x, double end_z, double spacing, std::vector<WaterSpot>& out) {
    const double run_x = end_x - x;
    const double run_z = end_z - z;
    // ase::math::sqrt works in float: the bed's square is narrowed on purpose, its length in metres keeps
    // far more than the centimetres a mark's place needs, and the root comes back as double
    const double length = static_cast<double>(ase::math::sqrt(static_cast<float>(run_x * run_x + run_z * run_z)));
    if (!(length > 0.0) || !(spacing > 0.0)) {
        return 0u;
    }
    // A positive share truncates to its floor: the whole spacings the bed holds, and one place more; what the bed
    // holds beyond them lies half before the first place and half after the last.
    const int64_t gaps = static_cast<int64_t>(length / spacing);
    const double first = (length - static_cast<double>(gaps) * spacing) * GODOT_HALF;
    uint32_t laid = 0u;
    for (int64_t index = 0; index <= gaps; ++index) {
        const double share = (first + static_cast<double>(index) * spacing) / length;
        WaterSpot spot;
        spot.x = x + run_x * share;
        spot.z = z + run_z * share;
        out.push_back(spot);
        ++laid;
    }
    return laid;
}

uint32_t vessel_spots(const std::vector<VivariumFigureGearView>& gear, const std::vector<VivariumFigureView>& figures,
                      double lift, std::vector<WaterSpot>& out) {
    uint32_t laid = 0u;
    for (const VivariumFigureGearView& piece : gear) {
        if (!piece.vessel || !(piece.water_l > 0.0)) {
            continue;
        }
        for (const VivariumFigureView& figure : figures) {
            if (figure.object_id != piece.bearer) {
                continue;
            }
            WaterSpot spot;
            spot.x = figure.x;
            spot.y = figure.y + lift;
            spot.z = figure.z;
            out.push_back(spot);
            ++laid;
            break;
        }
    }
    return laid;
}

double water_known_share(const std::vector<double>& shares, uint32_t level) {
    if (level == 0u || shares.empty()) {
        return 0.0;
    }
    const std::size_t row = level < shares.size() ? static_cast<std::size_t>(level) : shares.size();
    return static_cast<double>(ase::math::clamp(static_cast<float>(shares[row - 1u]), 0.0f, 1.0f));
}

}  // namespace ase::adp::godot
