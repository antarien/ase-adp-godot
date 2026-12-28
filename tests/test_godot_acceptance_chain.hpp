#pragma once

/**
 * ASE ADAPTER TESTS - THE CHAIN UNDER THE BLOCKS OF THE INTERFACE
 *
 * @file        test_godot_acceptance_chain.hpp
 * @brief       entry_chain, entry_reuse, route_tokens, start_effects: where the blocks of the entry menu take their
 *              looks from, who uses them, where the catalog takes its colours from, and how the shaders of SHA reach
 *              the drawn start screen
 * @description AC-AVT-ADP-GODOT-0040, 0041, 0045 and 0044, rows 13.10, 13.11, 12.2, 12.7 and 12.8 of
 *              PLAN_ASE_VIVARIUM_PREP_LOADER,
 *              over the sources of the adapter, the colour table, the layout file and the Godot shaders of SHA and the
 *              catalog route of the web server.
 *
 *                entry_chain  one sample per source file, per colour name of the layout file and per state of the
 *                             status chain; wrong counts the colours, faces and lengths a file carries itself, and a
 *                             name or a state whose colour is not the one of SHA.
 *                entry_reuse  one sample per block; wrong counts a user too few and a word of the entry menu in it.
 *                start_effects one sample per link from a shader file of SHA to the drawn frame and per shader
 *                             file; missing counts a link or a file that stands nowhere.
 *                start_shader_tokens one sample per start shader, colour uniform, colour number and token of the
 *                             entry menu; wrong counts an undelivered shader, a colour the shader holds itself and a
 *                             token colors.json lacks (AC-AVT-ADP-GODOT-0046).
 *
 *              A comment is no code: both scenarios read the sources without their comments.
 *
 * @module      ase-adp-godot
 * @layer       5 (Adapter)
 * @category    process/validation/check
 * @usecase     usecase:101440 - grow the interface with skills
 * @actor       Interface Growth Director (INTEGRODIR)
 * @created     2026-12-11
 * @modified    2026-12-27
 * @version     00.00.01.00001 [feat]
 *
 * Copyright (c) Jan Ohlmann. All rights reserved.
 * Licensed to ANTARES SIMULACAO LTDA. Use is governed by LICENSE.md and PJV.md in this repository.
 * SPDX-License-Identifier: LicenseRef-ASE-LIC
 */

#include "test_godot_acceptance_tiles.hpp"
#include "test_godot_acceptance_ui.hpp"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <filesystem>
#include <regex>
#include <string>
#include <vector>

namespace ase::adp::godot::test {

/** The sources of the entry menu and of its blocks, below the adapter. */
inline const char* const CHAIN_FILES[] = {"src/godot_hud_ui_badge.cpp",
                                          "src/godot_hud_ui_version_lines.cpp",
                                          "src/godot_hud_ui_link.cpp",
                                          "src/godot_hud_ui_hex_button.cpp",
                                          "src/godot_hud_ui_faces.cpp",
                                          "src/godot_vivarium_entry_menu.cpp",
                                          "src/godot_vivarium_entry_layout.cpp",
                                          "src/godot_vivarium_entry_pick.cpp",
                                          "src/godot_vivarium_start_choice.cpp",
                                          "src/godot_start_effect.cpp",
                                          "include/ase/adp/godot/godot_hud_ui_badge.hpp",
                                          "include/ase/adp/godot/godot_hud_ui_version_lines.hpp",
                                          "include/ase/adp/godot/godot_hud_ui_link.hpp",
                                          "include/ase/adp/godot/godot_hud_ui_hex_button.hpp",
                                          "include/ase/adp/godot/godot_hud_ui_hex_look.hpp",
                                          "include/ase/adp/godot/godot_hud_ui_box.hpp",
                                          "include/ase/adp/godot/godot_hud_ui_faces.hpp",
                                          "include/ase/adp/godot/godot_vivarium_entry_menu.hpp",
                                          "include/ase/adp/godot/godot_vivarium_entry_layout.hpp",
                                          "include/ase/adp/godot/godot_vivarium_entry_pick.hpp",
                                          "include/ase/adp/godot/godot_vivarium_start_choice.hpp",
                                          "include/ase/adp/godot/godot_vivarium_start_switches.hpp",
                                          "include/ase/adp/godot/godot_start_effect.hpp"};

/** One block of the interface: its files, and the types by which a user names it. */
struct ChainBlock {
    const char* file;
    const char* names;  // a pattern
};

inline const ChainBlock CHAIN_BLOCKS[] = {{"godot_hud_ui_badge", "\\bUiBadge\\b"},
                                          {"godot_hud_ui_hex_button", "\\bUiHexButton\\b"},
                                          {"godot_hud_ui_link", "\\bUiLink\\b"},
                                          {"godot_hud_ui_version_lines", "\\bUiVersionLines?\\b"}};

/** `text` without its comments. */
inline std::string chain_code(const std::string& text) {
    std::string code;
    for (std::size_t at = 0u; at < text.size(); ++at) {
        const std::string two = text.substr(at, 2u);
        if (two == "//" || two == "/*") {
            const std::size_t end = two == "//" ? text.find('\n', at) : text.find("*/", at);
            if (end == std::string::npos) {
                break;
            }
            at = two == "//" ? end - 1u : end + 1u;
            continue;
        }
        if (text[at] == '"') {  // a text in quotes is code, whatever it holds
            std::size_t end = at + 1u;
            while (end < text.size() && text[end] != '"') {
                end += text[end] == '\\' ? 2u : 1u;
            }
            code += text.substr(at, end - at + 1u);
            at = end;
            continue;
        }
        code += text[at];
    }
    return code;
}

/** The code of the adapter's file `name`. */
inline std::string chain_file(const std::string& name) {
    return chain_code(ase::fileio::read_text(ase::fileio::path_join(ASE_ADP_GODOT_ACCEPTANCE_DIR, "../" + name)));
}

/** The places of `pattern` in `code`, each named in the output. */
inline uint32_t chain_hits(const std::string& code, const std::string& pattern, const std::string& name) {
    const std::regex form(pattern);
    uint32_t hits = 0u;
    for (std::sregex_iterator hit(code.begin(), code.end(), form), end; hit != end; ++hit) {
        std::printf("chain: %s in %s\n", hit->str().c_str(), name.c_str());
        ++hits;
    }
    return hits;
}

/**
 * entry_chain: the sources, the colour names of the layout file and the states of the status chain. planted 1 (the
 * counter probe) writes a colour, a face and a length into every source.
 */
inline tile_acc::Trace entry_chain(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"planted"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const bool planted = tile_acc::param_of(params, "planted") > 0.5f;
    for (const char* name : CHAIN_FILES) {
        std::string code = chain_file(name);
        uint32_t wrong = code.empty() ? 1u : 0u;
        code += planted ? " \"#E0803A\" \"FiraCodeVF-latin.woff2\" 27.0f " : "";
        wrong += chain_hits(code, "#[0-9A-Fa-f]{6}\\b", name);          // a colour of the web
        wrong += chain_hits(code, "\\b0x[0-9A-Fa-f]{6,8}u?\\b", name);  // a colour as a number
        wrong += chain_hits(code, "\\.(woff2?|ttf|otf)\\b", name);      // a face
        // a length: every number with a fraction but nothing, a half, the whole and the double
        wrong += chain_hits(code, "\\b(?!(0\\.0|0\\.5|1\\.0|2\\.0)f?\\b)[0-9]+\\.[0-9]+f?\\b", name);
        tile_acc::record(trace, "wrong", static_cast<float>(wrong));
    }

    const std::string colours = entry_style("colors.ts");
    const EntryTable table = entry_table();
    uint32_t named = 0u;
    for (const auto& [path, word] : table.words) {
        if (word.compare(0u, 11u, "AVT_LOADER_") != 0) {
            continue;
        }
        ++named;
        const bool held = start_tile_colour(tile_colour_word(colours, word)) != 0u;
        if (!held) {
            std::printf("chain: %s of %s is no colour of SHA\n", word.c_str(), path.c_str());
        }
        tile_acc::record(trace, "wrong", held ? 0.0f : 1.0f);
    }
    tile_acc::record(trace, "wrong", named > 0u ? 0.0f : 1.0f);

    const std::string route = ase::fileio::read_text(ase::fileio::path_join(
        ASE_ADP_GODOT_ACCEPTANCE_DIR, "../../../plugins/ase-pl-webserver/src/routes/catalog_meta_routes.cpp"));
    for (const std::string state : GODOT_STATUS_CHAIN) {
        std::string capitals = state;
        std::transform(capitals.begin(), capitals.end(), capitals.begin(),
                       [](unsigned char letter) { return static_cast<char>(std::toupper(letter)); });
        const uint32_t badge = start_tile_colour(tile_colour_word(colours, start_status_token(state)));
        const uint32_t status = start_tile_colour(tile_colour_word(colours, "STATUS_" + capitals));
        const std::string shown = tile_word(route, route.find("{\"id\", \"" + state + "\"}"), "\"color\", \"");
        const bool right = badge != 0u && badge == status && badge == start_tile_colour(tile_colour_word(colours, shown));
        if (!right) {
            std::printf("chain: the colour of %s stands apart\n", state.c_str());
        }
        tile_acc::record(trace, "wrong", right ? 0.0f : 1.0f);
    }
    return trace;
}

/**
 * entry_reuse: the files of the adapter that name each block. A block has at least users_min of them beside its own
 * two, outside_min of these no part of the entry menu. alone 1 (the counter probe) counts the entry menu alone.
 */
inline tile_acc::Trace entry_reuse(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"users_min", "outside_min", "alone"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const bool alone = tile_acc::param_of(params, "alone") > 0.5f;
    for (const ChainBlock& block : CHAIN_BLOCKS) {
        uint32_t users = 0u;
        uint32_t outside = 0u;
        uint32_t wrong = 0u;
        const std::regex form(block.names);
        for (const char* folder : {"src", "include/ase/adp/godot"}) {
            const std::string home = ase::fileio::path_join(ASE_ADP_GODOT_ACCEPTANCE_DIR, std::string("../") + folder);
            for (const auto& entry : std::filesystem::directory_iterator(home)) {
                const std::string file = entry.path().filename().string();
                const std::string ending = entry.path().extension().string();
                if (ending != ".cpp" && ending != ".hpp") {
                    continue;
                }
                const std::string whole = ase::fileio::read_text(entry.path().string());
                if (file == block.file + ending) {
                    wrong += chain_hits(whole, "VivariumEntry|VivariumStart|Entry[A-Z]|entry_", file);
                    continue;
                }
                const bool menu = file.find("vivarium_entry") != std::string::npos ||
                                  file.find("start_choice") != std::string::npos;
                if ((menu || !alone) && std::regex_search(chain_code(whole), form)) {
                    ++users;
                    outside += menu ? 0u : 1u;
                }
            }
        }
        std::printf("entry_reuse: %s has %u users, %u outside the entry menu\n", block.file, users, outside);
        wrong += static_cast<float>(users) < tile_acc::param_of(params, "users_min") ? 1u : 0u;
        wrong += static_cast<float>(outside) < tile_acc::param_of(params, "outside_min") ? 1u : 0u;
        tile_acc::record(trace, "wrong", static_cast<float>(wrong));
    }
    return trace;
}

/** The files that share the status and layer colours with the start screen, from the root of the repository. */
inline const char* const ROUTE_TOKEN_FILES[] = {"plugins/ase-pl-webserver/src/routes/catalog_meta_routes.cpp",
                                                "modules/ase-catalog/data/catalog.json"};

/**
 * route_tokens: one sample per file of ROUTE_TOKEN_FILES. wrong counts the colour values a file carries itself, the
 * colour fields whose word is no token of colors.ts, and a file without colour fields. planted 1 (the counter probe)
 * plants a colour value of its own into each file.
 */
inline tile_acc::Trace route_tokens(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"planted"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const bool planted = tile_acc::param_of(params, "planted") > 0.5f;
    const std::string colours = entry_style("colors.ts");
    for (const char* name : ROUTE_TOKEN_FILES) {
        const std::string whole =
            ase::fileio::read_text(ase::fileio::path_join(ASE_ADP_GODOT_ACCEPTANCE_DIR, std::string("../../../") + name));
        std::string code = std::string(name).find(".cpp") != std::string::npos ? chain_code(whole) : whole;
        code += planted ? " {\"color\", \"#E0803A\"} " : "";
        uint32_t wrong = whole.empty() ? 1u : 0u;
        wrong += chain_hits(code, "#[0-9A-Fa-f]{6}\\b", name);  // a colour of its own
        const std::regex field("\"color\"\\s*[,:]\\s*\"([^\"]*)\"");
        uint32_t fields = 0u;
        for (std::sregex_iterator hit(code.begin(), code.end(), field), end; hit != end; ++hit) {
            ++fields;
            const std::string word = (*hit)[1].str();
            if (start_tile_colour(tile_colour_word(colours, word)) == 0u) {
                std::printf("route_tokens: %s in %s is no token of SHA\n", word.c_str(), name);
                ++wrong;
            }
        }
        wrong += fields == 0u ? 1u : 0u;
        tile_acc::record(trace, "wrong", static_cast<float>(wrong));
    }
    return trace;
}

/** One link of the chain from a shader of SHA to the drawn start screen: the file and the code that carries it. */
struct EffectLink {
    const char* file;
    const char* pattern;
};

inline const EffectLink EFFECT_LINKS[] = {
    {"src/godot_vivarium_entry_menu.cpp", "fire_\\.bind\\(GODOT_START_FIRE_SHADER\\)"},
    {"src/godot_vivarium_entry_menu.cpp", "rays_\\.bind\\(GODOT_START_RAYS_SHADER\\)"},
    {"src/godot_vivarium_entry_menu.cpp", "rays_\\.lay\\("},
    {"src/godot_vivarium_entry_menu.cpp", "fire_\\.lay\\("},
    {"src/godot_vivarium_start.cpp", "entry_\\.draw_loading\\("},
    {"src/godot_vivarium_start.cpp", "entry_\\.draw_picture\\("},
    {"src/godot_vivarium_draw.cpp", "entry_\\.clear_effects\\(\\)"},
    {"src/godot_vivarium_load.cpp", "resources_\\.get_units\\(\\)"},
    {"src/godot_vivarium_load.cpp", "start_tile_load\\(tiles\\[i\\], units\\[i\\]\\.phases"},
    {"src/godot_start_tiles.cpp", "unit_load_share\\(tile\\.phases, tile\\.phase\\)"},
    {"src/godot_host_unit_resource_manager.cpp", "snapshot_all\\(\\*host_, GODOT_UNIT_PORT"},
};

/** The shader files StartEffect binds: the file names of the shader paths in its header. */
inline std::vector<std::string> effect_shader_names() {
    const std::string code = chain_file("include/ase/adp/godot/godot_start_effect.hpp");
    const std::regex form("\"[^\"]*/([A-Za-z0-9_]+\\.gdshader)\"");
    std::vector<std::string> names;
    for (std::sregex_iterator hit(code.begin(), code.end(), form), end; hit != end; ++hit) {
        names.push_back((*hit)[1].str());
    }
    return names;
}

/**
 * start_effects: one sample per link of EFFECT_LINKS and per shader of StartEffect. missing counts a link that
 * stands nowhere in the code of its file and a shader file that SHA does not carry. cut 1 (the counter probe) reads
 * every file with the code of its links cut out.
 */
inline tile_acc::Trace start_effects(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"cut"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const bool cut = tile_acc::param_of(params, "cut") > 0.5f;
    for (const EffectLink& link : EFFECT_LINKS) {
        std::string code = chain_file(link.file);
        if (cut) {
            code = std::regex_replace(code, std::regex(link.pattern), "");
        }
        const uint32_t hits = chain_hits(code, link.pattern, link.file);
        if (hits == 0u) {
            std::printf("start_effects: %s missing in %s\n", link.pattern, link.file);
        }
        tile_acc::record(trace, "missing", hits > 0u ? 0.0f : 1.0f);
    }
    const std::vector<std::string> shaders = effect_shader_names();
    tile_acc::record(trace, "missing", shaders.size() == 2u ? 0.0f : 1.0f);  // the fire and the rays
    for (const std::string& name : shaders) {
        const std::string shader = ase::fileio::path_join(
            ASE_ADP_GODOT_ACCEPTANCE_DIR, "../../../clients/sha-client-web/sha-web-shader/godot/" + name);
        const bool held = !cut && std::filesystem::exists(shader);
        std::printf("start_effects: %s %s\n", shader.c_str(), held ? "held" : "missing");
        tile_acc::record(trace, "missing", held ? 0.0f : 1.0f);
    }
    return trace;
}

/** The text of the shader `name` as ase npm sha -b delivers it into the public/ of avt-client-android. */
inline std::string delivered_shader(const std::string& name) {
    return ase::fileio::read_text(ase::fileio::path_join(
        ASE_ADP_GODOT_ACCEPTANCE_DIR, "../../../clients/avt-client-android/public/shaders/godot/" + name));
}

/** The names of the colour uniforms (source_color) of a shader's code, and how many of them carry a default. */
inline std::vector<std::string> shader_colour_uniforms(const std::string& code, uint32_t& defaulted) {
    const std::regex form("uniform\\s+vec[34]\\s+([A-Za-z0-9_]+)\\s*:\\s*source_color\\s*(=)?");
    std::vector<std::string> names;
    for (std::sregex_iterator hit(code.begin(), code.end(), form), end; hit != end; ++hit) {
        names.push_back((*hit)[1].str());
        defaulted += (*hit)[2].matched ? 1u : 0u;
    }
    return names;
}

/** The text of the colors.json that ase npm sha -b delivers into the public/ of avt-client-android. */
inline std::string delivered_colours() {
    return ase::fileio::read_text(ase::fileio::path_join(
        ASE_ADP_GODOT_ACCEPTANCE_DIR, "../../../clients/avt-client-android/public/console/generated/colors.json"));
}

/** Whether the delivered colors.json carries the token `token` as a name. */
inline bool colours_hold(const std::string& token) {
    return delivered_colours().find("\"" + token + "\"") != std::string::npos;
}

/**
 * The token the code `menu` gives the colour uniform `uniform`: the colour set by .set("<uniform>", <colour>), read by
 * theme.color(<NAME>, <colour>), with <NAME> a constant whose text is the token; empty where a link of the three is
 * missing.
 */
inline std::string uniform_token(const std::string& menu, const std::string& uniform) {
    std::smatch set;
    if (!std::regex_search(menu, set, std::regex("\\.set\\(\"" + uniform + "\",\\s*([A-Za-z_][A-Za-z0-9_]*)\\)"))) {
        return {};
    }
    std::smatch read;
    if (!std::regex_search(menu, read,
                           std::regex("\\.color\\(([A-Z][A-Z0-9_]*),\\s*" + set[1].str() + "\\)"))) {
        return {};
    }
    std::smatch named;
    if (!std::regex_search(menu, named,
                           std::regex(read[1].str() + "\\s*=\\s*\"(AVT_[A-Z0-9_]+)\""))) {
        return {};
    }
    return named[1].str();
}

/**
 * start_shader_tokens: one sample per shader of StartEffect, per colour uniform of it, per colour number in it and
 * per token the entry menu names. wrong counts a shader whose delivered file in the public/ of avt-client-android is
 * missing or differs from the file of SHA, a colour uniform with a default of its own or one the entry menu never
 * sets, a colour number written in the shader (a vec3 or vec4 of three literal numbers), and a token of the entry
 * menu that the delivered colors.json does not carry. cut 1 (the counter probe) reads every shader with a colour
 * uniform added that carries its own colour number and that no code sets.
 */
inline tile_acc::Trace start_shader_tokens(const std::vector<tile_acc::Param>& params) {
    tile_acc::Trace trace;
    if (!tile_params(params, {"cut"})) {
        return trace;
    }
    trace.dt = 1.0f;
    const bool cut = tile_acc::param_of(params, "cut") > 0.5f;
    const std::string menu = chain_file("src/godot_vivarium_entry_menu.cpp");
    const std::vector<std::string> shaders = effect_shader_names();
    tile_acc::record(trace, "wrong", shaders.size() == 2u ? 0.0f : 1.0f);  // the fire and the rays
    const std::regex number("vec[34]\\s*\\(\\s*[0-9.]+\\s*,\\s*[0-9.]+\\s*,\\s*[0-9.]+");
    for (const std::string& name : shaders) {
        const std::string source = ase::fileio::read_text(ase::fileio::path_join(
            ASE_ADP_GODOT_ACCEPTANCE_DIR, "../../../clients/sha-client-web/sha-web-shader/godot/" + name));
        const bool pushed = !source.empty() && delivered_shader(name) == source;
        std::printf("start_shader_tokens: %s %s\n", name.c_str(), pushed ? "delivered" : "not delivered");
        tile_acc::record(trace, "wrong", pushed ? 0.0f : 1.0f);
        std::string code = chain_code(source);
        if (cut) {
            code += "\nuniform vec3 probe_tone : source_color = vec3(0.9, 0.5, 0.2);\n";
        }
        uint32_t defaulted = 0u;
        for (const std::string& uniform : shader_colour_uniforms(code, defaulted)) {
            // THE TOKEN OF THE UNIFORM: .set("<uniform>", <colour>) in the entry menu, <colour> read by
            // theme.color(<NAME>, <colour>), and <NAME> a constant naming a token that colors.json carries
            const std::string token = uniform_token(menu, uniform);
            const bool held = !token.empty() && colours_hold(token);
            std::printf("start_shader_tokens: %s of %s from %s\n", uniform.c_str(), name.c_str(),
                        token.empty() ? "no token" : token.c_str());
            tile_acc::record(trace, "wrong", held ? 0.0f : 1.0f);
        }
        for (uint32_t i = 0u; i < defaulted; ++i) {
            std::printf("start_shader_tokens: a colour uniform of %s carries its own colour\n", name.c_str());
            tile_acc::record(trace, "wrong", 1.0f);
        }
        for (std::sregex_iterator hit(code.begin(), code.end(), number), end; hit != end; ++hit) {
            std::printf("start_shader_tokens: colour number %s in %s\n", hit->str().c_str(), name.c_str());
            tile_acc::record(trace, "wrong", 1.0f);
        }
    }
    const std::regex token("\"(AVT_[A-Z0-9_]+)\"");
    for (std::sregex_iterator hit(menu.begin(), menu.end(), token), end; hit != end; ++hit) {
        const bool held = colours_hold((*hit)[1].str());
        if (!held) {
            std::printf("start_shader_tokens: token %s not in colors.json\n", (*hit)[1].str().c_str());
        }
        tile_acc::record(trace, "wrong", held ? 0.0f : 1.0f);
    }
    return trace;
}

}  // namespace ase::adp::godot::test
