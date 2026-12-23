/**
 * ASE GODOT ADAPTER - HUD UI GROUND
 *
 * @file        godot_hud_ui_ground.cpp
 * @brief       The ground as the raster store holds the skin, read at a world place: its height and its point on the HUD
 * @description PLAN_ASE_VIVARIUM_PHASE_06_HUD package 06.3, see godot_hud_ui_ground.hpp.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @design      DSGN_066
 * @category    ecs/module
 * @usecase     usecase:100389 - level the ground
 * @actor       Plant Keeper (PLNTKEEPER)
 * @created     2026-11-10
 * @modified    2026-12-07
 * @version     00.00.23.00024 [refine]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include <ase/adp/godot/godot_hud_ui_ground.hpp>
#include <ase/adp/godot/ground/types.hpp>
#include <ase/adp/godot/hud/hand/types.hpp>
#include <ase/adp/godot/hud/style/types.hpp>

#include <ase/math/math.hpp>

#include <godot_cpp/core/math.hpp>
#include <godot_cpp/variant/vector3.hpp>

namespace ase::adp::godot {

void UiGround::follow(const GodotGrndRstResourceManager& skin, const VivariumGroundSpec& square) {
    // the front's store alternates between the host thread's two buffers (B2598): an equal revision of another store
    // says nothing, so the store is followed with its revision
    const uint64_t revision = skin.get_revision();
    const void* store = &skin;
    if (followed_ && revision == revision_ && store == store_) {
        return;
    }
    followed_ = true;
    revision_ = revision;
    store_ = store;
    step_ = square.step_m;
    origin_x_ = square.x - square.half_m;
    origin_z_ = square.z - square.half_m;
    side_ = step_ > 0.0 ? static_cast<int64_t>(::godot::Math::round((square.half_m + square.half_m) / step_)) + 1 : 0;
    const auto points = static_cast<size_t>(side_ * side_);
    heights_.assign(points, 0.0);
    held_.assign(points, 0u);
    tops_.lay(side_);
    // the heights of the skin as its CPU copy holds them (T.7b point 5): the same bytes the clip shader lifts the
    // grid with, on its triangles; a chunk without a tile or an open cell gives no height
    const auto chunk_m = static_cast<double>(skin.get_chunk_m());
    for (int64_t row = 0; row < side_; ++row) {
        for (int64_t column = 0; column < side_; ++column) {
            const double x = origin_x_ + static_cast<double>(column) * step_;
            const double z = origin_z_ + static_cast<double>(row) * step_;
            double ground = 0.0;
            if (!skin.get_height(x, z, chunk_m, ground)) {
                continue;
            }
            const auto point = static_cast<size_t>(row * side_ + column);
            heights_[point] = ground;
            held_[point] = 1u;
            tops_.add(column, row, ground);
        }
    }
}

int64_t UiGround::side() const {
    return side_;
}

int64_t UiGround::lattice(double world, double origin) const {
    return static_cast<int64_t>(::godot::Math::round((world - origin) / step_));
}

bool UiGround::at(int64_t column, int64_t row, double& out) const {
    if (column < 0 || row < 0 || column >= side_ || row >= side_) {
        return false;
    }
    const auto point = static_cast<size_t>(row * side_ + column);
    if (point >= held_.size() || held_[point] == 0u) {
        return false;
    }
    out = heights_[point];
    return true;
}

bool UiGround::height(double x, double z, double& out) const {
    if (side_ < 2) {
        return false;
    }
    return lattice_height((x - origin_x_) / step_, (z - origin_z_) / step_, out);
}

bool UiGround::lattice_height(double fx, double fz, double& out) const {
    const auto last = static_cast<double>(side_ - 1);
    if (fx < 0.0 || fz < 0.0 || fx > last || fz > last) {
        return false;
    }
    // On the far edge the last cell carries the place: its share there is 1, not 0 of a cell off the square.
    const auto column = ase::math::min(static_cast<int64_t>(::godot::Math::floor(fx)), side_ - 2);
    const auto row = ase::math::min(static_cast<int64_t>(::godot::Math::floor(fz)), side_ - 2);
    double sw = 0.0;
    double se = 0.0;
    double nw = 0.0;
    double ne = 0.0;
    if (!at(column, row, sw) || !at(column + 1, row, se) || !at(column, row + 1, nw) || !at(column + 1, row + 1, ne)) {
        return false;
    }
    const double ax = fx - static_cast<double>(column);
    const double az = fz - static_cast<double>(row);
    // the skin draws the cell as the triangles (sw, se, ne) and (sw, ne, nw): the place lies on the first east of
    // the diagonal from sw to ne, on the second north of it, and each is a plane through its corners.
    if (ax >= az) {
        out = sw + (se - sw) * ax + (ne - se) * az;
    } else {
        out = sw + (ne - nw) * ax + (nw - sw) * az;
    }
    return true;
}

bool UiGround::sees(const ::godot::Vector3& eye, const ::godot::Vector3& point, ::godot::Vector3& over) const {
    if (side_ < 2) {
        return true;
    }
    // Half a lattice step between two places asked: the drawn mesh bends at no finer distance.
    const double run = ::godot::Vector2(point.x - eye.x, point.z - eye.z).length();
    const GroundSightLine line{(eye.x - origin_x_) / step_,
                               (eye.z - origin_z_) / step_,
                               eye.y,
                               (point.x - origin_x_) / step_,
                               (point.z - origin_z_) / step_,
                               point.y,
                               static_cast<int64_t>(::godot::Math::ceil(run / (step_ * GODOT_HALF)))};
    double ground = 0.0;
    const int64_t place = tops_.first_over(
        line,
        [](const void* land, double column, double row, double& out) {
            return static_cast<const UiGround*>(land)->lattice_height(column, row, out);
        },
        this, ground);
    if (place == GODOT_GROUND_NO_PLACE) {
        return true;
    }
    const double share = static_cast<double>(place) / static_cast<double>(line.places);
    over = ::godot::Vector3(static_cast<float>(eye.x + (point.x - eye.x) * share), static_cast<float>(ground),
                            static_cast<float>(eye.z + (point.z - eye.z) * share));
    return false;
}

bool UiGround::across(double share_x, double share_z, ::godot::Vector3& out) const {
    const double edge = static_cast<double>(side_ - 1) * step_;
    const double x = origin_x_ + share_x * edge;
    const double z = origin_z_ + share_z * edge;
    double ground = 0.0;
    if (!height(x, z, ground)) {
        return false;
    }
    out = ::godot::Vector3(static_cast<float>(x), static_cast<float>(ground), static_cast<float>(z));
    return true;
}

bool UiGround::surface(const UiAnchor& anchor, double x, double z, double lift, ::godot::Vector2& out) const {
    double ground = 0.0;
    if (!height(x, z, ground)) {
        return false;
    }
    return anchor.place(
        ::godot::Vector3(static_cast<float>(x), static_cast<float>(ground + lift), static_cast<float>(z)), out);
}

bool UiGround::ring(const UiAnchor& anchor, double x, double z, double radius, int64_t steps,
                    ::godot::PackedVector2Array& out) const {
    out.clear();
    if (steps <= 0) {
        return false;
    }
    for (int64_t step = 0; step <= steps; ++step) {
        // A full turn in radians is pi over a half.
        const double turn = static_cast<double>(step) / static_cast<double>(steps) * ase::math::PI / GODOT_HALF;
        ::godot::Vector2 point;
        if (!surface(anchor, x + ::godot::Math::cos(turn) * radius, z + ::godot::Math::sin(turn) * radius, 0.0, point)) {
            out.clear();
            return false;
        }
        out.push_back(point);
    }
    return true;
}

}  // namespace ase::adp::godot
