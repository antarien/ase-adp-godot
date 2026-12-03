#pragma once

/**
 * ASE GODOT ADAPTER - INSTANCE BUFFERS OF THE PLANTS
 *
 * @file        godot_plant_instances.hpp
 * @brief       Sorts the records of an instance port by body and order into the buffers MultiMesh takes
 * @description PLAN_ASE_VIVARIUM_PHASE_03_ASSETS 03.1 point 4 and 03.11 step 2: every organ the view draws is an
 *              instance of a template, and its 3x4 is the one ase-render-data computed - the view copies it.
 *              rows_by_body sorts the records of one instance port by the body and the order their organ
 *              record names and puts beside each its custom data, the bend of its leaf card across and along
 *              (PLAN_ASE_VIVARIUM_TREEGEN T.6, the bend port); the bark and its tiling reach the tube on CUSTOM0 of
 *              its vertices (godot_tube_ring.cpp lay_tube_ring). Nothing is
 *              computed: no ring, no frame, no scale and no place - the values of a record go to the buffer as
 *              the port carried them.
 *
 *              NO GODOT TYPE: plain numbers in, plain arrays out, so the host tests check it without a Godot
 *              process.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    render/pipeline/stage
 * @usecase     usecase:101348 - hand organ instances to app
 * @actor       Organ Instance Courier (ORGNINST)
 * @created     2026-10-26
 * @modified    2026-12-03
 * @version     00.00.21.00022 [init]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_host_organ_view_instance.hpp>
#include <ase/adp/godot/godot_host_organ_view_organ.hpp>

#include <cstdint>
#include <unordered_map>
#include <vector>

namespace ase::adp::godot {

/**
 * One body's instance records of one organ class, split at an order: the twelve values of each record
 * as the port carried them, record after record in the order the port listed them - the buffer
 * MultiMesh::set_buffer takes for TRANSFORM_3D (basis row 0 and origin x, basis row 1 and origin y,
 * basis row 2 and origin z).
 */
struct PlantBodyRows {
    std::vector<float> up_to;         // the organs of an order up to the split
    std::vector<float> above;         // the organs of an order above it
    std::vector<float> up_to_custom;  // per organ of up_to its GODOT_INSTANCE_CUSTOM_VALUES: the bend across and along and the colour offset of its leaf card, then its atlas cell packed by GODOT_ATLS_PACK
    std::vector<float> above_custom;  // per organ of above its GODOT_INSTANCE_CUSTOM_VALUES: the bend across and along and the colour offset of its leaf card, then its atlas cell packed by GODOT_ATLS_PACK
    std::vector<float> up_to_sway;    // per organ of up_to its GODOT_SWAY_VALUES: frequency, mean x and z, gust x and z, share at base and top, one spare
    std::vector<float> above_sway;    // per organ of above its GODOT_SWAY_VALUES, the same order
};

/**
 * Sorts the records of one instance port by the body and the order their organ record names - the
 * organ record of the same object id carries both (VivariumInstanceView) - and beside each record its
 * custom data: the bend of its leaf card across and along as the bend port carried it (usecase:6540;
 * GODOT_BEND_NONE for an organ without a bend record), its colour offset as the tint port carried it
 * (GODOT_TINT_NONE for an organ without a tint record), then its atlas cell and cells as the atlas port carried
 * them, packed as cell * GODOT_ATLS_PACK + (cells - 1) (0 for an organ without an atlas record), and its sway
 * (usecase:101335 animate the branch sway; all zero for an organ without a sway record). A record
 * without an organ record is not drawn: both ports are read in the same snapshot, so the gap is a broken
 * port, never an organ of an unknown plant. GODOT_ORDER_EVERY as `split_order` puts every organ above it -
 * a class the order budget does not split. `card` keeps only the organs whose view carries that template
 * code (VivariumOrganView::card): GODOT_TMPL_LEAF for the near leaves and every class without a card,
 * GODOT_TMPL_LEAF_CORS for the leaves of a body in the far band, which the scene draws as a bundle of its
 * own on the coarse 1 x 1 card (PLAN_ASE_VIVARIUM_TREEGEN T.6).
 */
std::unordered_map<uint32_t, PlantBodyRows> rows_by_body(const std::vector<VivariumInstanceView>& instances,
                                                         const std::vector<VivariumOrganView>& organs,
                                                         double split_order, uint32_t card);

}  // namespace ase::adp::godot
