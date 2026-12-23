#pragma once

/**
 * ASE ADAPTER TESTS - THE PICTURE OF A BAKED PHASE
 *
 * @file        test_godot_acceptance_picture.hpp
 * @brief       write_birch_picture: the organs the workshop baked for one picture point, laid down as a PNG
 * @description AC-AVT-ADP-GODOT-0015. birch_stage_windows (test_godot_acceptance_world.hpp) lands one jump on each
 *              picture point of the birch (debug_stage 0 to 3) and lays the phase the workshop baked there down as a
 *              picture beside the verdict of the unit. The picture is drawn from the organs the host holds for the
 *              patch, the same views the window draws its meshes from: internodes along their frame and as thick as
 *              their radius, leaves as squares of their edge, seen from the south. The PNG is written without a
 *              library: one zlib stream of stored deflate blocks, the CRC and Adler sums computed here. The size of
 *              the picture and its colours are numbers of the test, on purpose: a frame a seedling and a grown birch
 *              both fill, never a value of the adapter.
 *
 *              ONE TARGET, ONE SOURCE (cmake/adp_godot_acceptance.cmake): test_godot_acceptance.cpp includes the
 *              scenario header, and the scenario header includes this one.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101635 - show the plant stage
 * @actor       Worldkeeper Perception Relay (WORLPERREL)
 * @created     2026-12-09
 * @modified    2026-12-09
 * @version     00.00.01.00001 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_host_support.hpp"

#include <ase/adp/godot/godot_host_organ_view_organ.hpp>
#include <ase/adp/godot/port/organ/class/types.hpp>

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <fstream>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

/** Width and height of a birch picture in pixels, and the grey of its ground. */
inline constexpr uint32_t picture_width = 384u;
inline constexpr uint32_t picture_height = 512u;
inline constexpr uint8_t picture_ground = 236u;

/** CRC-32 of a PNG chunk (ISO 3309), over its type and data. */
inline uint32_t png_crc(const std::vector<uint8_t>& bytes) {
    uint32_t crc = 0xFFFFFFFFu;
    for (uint8_t byte : bytes) {
        crc ^= byte;
        for (int bit = 0; bit < 8; ++bit) {
            crc = (crc & 1u) != 0u ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
        }
    }
    return crc ^ 0xFFFFFFFFu;
}

/** Appends a number big endian, as every PNG number stands. */
inline void png_be32(std::vector<uint8_t>& to, uint32_t value) {
    for (int shift = 24; shift >= 0; shift -= 8) {
        to.push_back(static_cast<uint8_t>(value >> shift));
    }
}

/** Appends one PNG chunk: length, type, data, CRC. */
inline void png_chunk(std::vector<uint8_t>& out, const char* type, const std::vector<uint8_t>& data) {
    png_be32(out, static_cast<uint32_t>(data.size()));
    std::vector<uint8_t> body(type, type + 4);
    body.insert(body.end(), data.begin(), data.end());
    out.insert(out.end(), body.begin(), body.end());
    png_be32(out, png_crc(body));
}

/**
 * Writes an RGB picture as a PNG: one zlib stream of stored deflate blocks, so the file needs no library.
 * False when the file cannot be written.
 */
inline bool write_png(const std::string& path, uint32_t width, uint32_t height, const std::vector<uint8_t>& rgb) {
    std::vector<uint8_t> raw;
    const std::size_t row_bytes = static_cast<std::size_t>(width) * 3u;
    for (uint32_t row = 0u; row < height; ++row) {
        raw.push_back(0u);  // filter type none
        const auto from = rgb.begin() + static_cast<std::ptrdiff_t>(row * row_bytes);
        raw.insert(raw.end(), from, from + static_cast<std::ptrdiff_t>(row_bytes));
    }
    std::vector<uint8_t> zlib = {0x78u, 0x01u};
    constexpr std::size_t block_max = 65535u;
    std::size_t at = 0u;
    do {
        const std::size_t len = raw.size() - at < block_max ? raw.size() - at : block_max;
        zlib.push_back(at + len >= raw.size() ? 1u : 0u);  // last block flag, stored
        zlib.push_back(static_cast<uint8_t>(len & 0xFFu));
        zlib.push_back(static_cast<uint8_t>(len >> 8));
        zlib.push_back(static_cast<uint8_t>(~len & 0xFFu));
        zlib.push_back(static_cast<uint8_t>((~len >> 8) & 0xFFu));
        zlib.insert(zlib.end(), raw.begin() + static_cast<std::ptrdiff_t>(at),
                    raw.begin() + static_cast<std::ptrdiff_t>(at + len));
        at += len;
    } while (at < raw.size());
    uint32_t sum_a = 1u;
    uint32_t sum_b = 0u;
    for (uint8_t byte : raw) {
        sum_a = (sum_a + byte) % 65521u;
        sum_b = (sum_b + sum_a) % 65521u;
    }
    png_be32(zlib, (sum_b << 16) | sum_a);
    std::vector<uint8_t> header;
    png_be32(header, width);
    png_be32(header, height);
    header.insert(header.end(), {8u, 2u, 0u, 0u, 0u});  // 8 bit, RGB, deflate, filter 0, no interlace
    std::vector<uint8_t> out = {0x89u, 'P', 'N', 'G', '\r', '\n', 0x1Au, '\n'};
    png_chunk(out, "IHDR", header);
    png_chunk(out, "IDAT", zlib);
    png_chunk(out, "IEND", {});
    std::ofstream file(path, std::ios::binary | std::ios::trunc);
    file.write(reinterpret_cast<const char*>(out.data()), static_cast<std::streamsize>(out.size()));
    return static_cast<bool>(file);
}

/** One organ as the picture draws it: base, extent along its frame, thickness and colour. */
struct PictureMark {
    double x = 0.0;
    double y = 0.0;
    double dx = 0.0;
    double dy = 0.0;
    double size = 0.0;
    uint8_t r = 0u;
    uint8_t g = 0u;
    uint8_t b = 0u;
};

/**
 * The picture of the phase the workshop baked for one picture point: the organs of the patch as the host holds
 * them, seen from the south (east to the right, up to the top), internodes brown along their frame and as thick as
 * their radius, leaves green squares of their edge. The frame holds the plant with a tenth to spare, so a seedling
 * and a grown birch both fill it; metres_shown carries the height of the frame for the log line.
 */
inline bool write_birch_picture(GodotHostResourceManager& host, uint32_t patch_id, const std::string& path,
                                double& metres_shown) {
    std::vector<uint8_t> rgb(static_cast<std::size_t>(picture_width) * picture_height * 3u, picture_ground);
    std::vector<PictureMark> marks;
    double top = 0.0;
    double side = 0.0;
    auto take = [&](uint8_t kind, uint8_t r, uint8_t g, uint8_t b, bool along) {
        for (const VivariumOrganView& organ : host.get_organs(kind)) {
            if (organ.body != patch_id) {
                continue;
            }
            // the up axis of the organ, turned by its frame
            const double dx = 2.0 * (organ.qx * organ.qy - organ.qw * organ.qz) * organ.length;
            const double dy = (1.0 - 2.0 * (organ.qx * organ.qx + organ.qz * organ.qz)) * organ.length;
            PictureMark mark;
            mark.x = organ.x;
            mark.y = organ.y;
            mark.dx = along ? dx : 0.0;
            mark.dy = along ? dy : 0.0;
            mark.size = along ? organ.radius * 2.0 : organ.length;
            mark.r = r;
            mark.g = g;
            mark.b = b;
            marks.push_back(mark);
            top = std::fmax(top, std::fmax(organ.y, organ.y + mark.dy));
            side = std::fmax(side, std::fabs(organ.x) + std::fabs(mark.dx) + mark.size);
        }
    };
    take(GODOT_ORGAN_SEGMENT, 110u, 78u, 50u, true);
    take(GODOT_ORGAN_LEAF, 70u, 150u, 60u, false);
    const double aspect = static_cast<double>(picture_height) / static_cast<double>(picture_width);
    metres_shown = std::fmax(std::fmax(top, side * 2.0 * aspect), 0.05) * 1.1;
    const double px_per_m = picture_height / metres_shown;
    auto dot = [&](double mx, double my, double half_px, const PictureMark& mark) {
        const double cx = picture_width * 0.5 + mx * px_per_m;
        const double cy = picture_height - 1.0 - my * px_per_m;
        const double half = std::fmax(half_px, 0.5);
        for (double py = std::floor(cy - half); py <= cy + half; py += 1.0) {
            for (double px = std::floor(cx - half); px <= cx + half; px += 1.0) {
                if (px < 0.0 || py < 0.0 || px >= picture_width || py >= picture_height) {
                    continue;
                }
                const std::size_t at =
                    (static_cast<std::size_t>(py) * picture_width + static_cast<std::size_t>(px)) * 3u;
                rgb[at] = mark.r;
                rgb[at + 1u] = mark.g;
                rgb[at + 2u] = mark.b;
            }
        }
    };
    for (const PictureMark& mark : marks) {
        const double steps = std::fmax(std::hypot(mark.dx, mark.dy) * px_per_m, 1.0);
        for (double s = 0.0; s <= steps; s += 1.0) {
            dot(mark.x + mark.dx * s / steps, mark.y + mark.dy * s / steps, mark.size * px_per_m * 0.5, mark);
        }
    }
    return write_png(path, picture_width, picture_height, rgb);
}

}  // namespace ase::adp::godot::test
