#pragma once

/**
 * ASE MODULE TYPES (SSOT)
 *
 * @file        types.hpp
 * @brief       Single Source of Truth for the value key of the cell kind on the ground cell port
 * @description ase-pl-ptg files every ground cell on its ground cell port with the kind of the cell beside its
 *              body and four corners (PtgHostGrndCellExptSystem, PTG_HOST_KEY_KIND): skin, floor, ceiling, wall
 *              or apron, the values RND_CONST_CELL_KIND_* of ase-render-data that ase-hub carries in
 *              HUB_GRND_CELL_KIND. The host reads it into VivariumGroundCellView::kind (ground_cell_view_of), so
 *              the view tells a cell of the gallery and of its apron from a cell of the skin.
 *
 *              WHY A HEADER OF ITS OWN: port/types.hpp is included by more than a hundred own units of the avt
 *              build and takes no new line (header ratchet, operator decision 2026-11-21); this key has one
 *              reader, the host resource manager, and is cut out by that purpose.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @usecase     usecase:100364 - host the engine embedded
 * @actor       Entity Registry Steward (ENTIREGSTE)
 * @created     2026-12-01
 * @modified    2026-12-01
 * @version     00.00.01.00001 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 *
 * ECS TYPES COMPLIANCE
 *
 * [ ] All constants defined (no magic numbers in code)
 * [ ] Every constant has inline comment (English, explains purpose)
 * [ ] NO enum class (only constexpr uint8_t for enumeration values)
 * [ ] Type aliases defined
 * [ ] InvalidEntityId = UINT32_MAX defined (if needed)
 * [ ] Abbreviations documented
 * [ ] NO structs (structs belong in Components)
 */

#include <cstdint>

namespace ase::adp::godot {

constexpr const char* GODOT_KEY_CELL_KIND = "kind";  // ground cell record: cell kind, skin, floor, ceiling, wall or apron (PTG_HOST_KEY_KIND, RND_CONST_CELL_KIND_*)

}  // namespace ase::adp::godot
