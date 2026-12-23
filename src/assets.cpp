// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/assets.hpp"

#include <algorithm>
#include <cstdlib>
#include <set>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#else
#include <unistd.h>
#endif

namespace jimi {

namespace fs = std::filesystem;

static bool looksLikeAssets(const fs::path& p) {
    std::error_code ec;
    return fs::is_directory(p / "cats", ec) && fs::is_directory(p / "backgrounds", ec);
}

static void addCandidate(std::vector<fs::path>& out, const fs::path& p) {
    if (p.empty()) return;
    out.push_back(p);
}

static fs::path executableDir() {
#ifdef _WIN32
    wchar_t buf[MAX_PATH * 4];
    DWORD n = GetModuleFileNameW(nullptr, buf, static_cast<DWORD>(std::size(buf)));
    if (n > 0) return fs::path(std::wstring(buf, n)).parent_path();
#else
    std::error_code ec;
    auto p = fs::read_symlink("/proc/self/exe", ec);
    if (!ec && !p.empty()) return p.parent_path();
#endif
    return {};
}

std::filesystem::path assetsDir() {
    std::vector<fs::path> candidates;
    if (const char* env = std::getenv("JIMIFIGHT_ASSETS_DIR")) {
        if (*env) {
            fs::path envPath(env);
            if (looksLikeAssets(envPath)) return envPath;
            addCandidate(candidates, envPath / "jimifight" / "assets");
            addCandidate(candidates, envPath / "assets");
        }
    }

    auto addFromBase = [&](fs::path base) {
        if (base.empty()) return;
        std::error_code ec;
        base = fs::absolute(base, ec);
        for (int i = 0; i < 7 && !base.empty(); ++i) {
            addCandidate(candidates, base / "assets");
            addCandidate(candidates, base / "jimifight" / "assets");
            auto parent = base.parent_path();
            if (parent == base) break;
            base = parent;
        }
    };

    std::error_code ec;
    addFromBase(fs::current_path(ec));
    addFromBase(executableDir());

    for (const auto& c : candidates) {
        if (looksLikeAssets(c)) return c;
    }
    return fs::current_path(ec) / "jimifight" / "assets";
}

std::filesystem::path assetPath(const std::string& rel) {
    fs::path p = rel;
    fs::path out = assetsDir();
    for (const auto& part : p)
        out /= part;
    return out;
}

std::vector<std::string> requiredFiles() {
    static const std::vector<std::string> poses = {
        "idle", "walk_a",    "walk_b",    "claw",  "heavy",  "slam",   "guard", "feint",   "hiss",
        "gum",  "hit_light", "hit_heavy", "break", "escape", "puffed", "dizzy", "victory", "defeat"};
    static const std::vector<std::string> anims = {
        "idle_b",      "idle_c",       "walk_a_mid",  "walk_b_mid",  "claw_windup",
        "claw_follow", "heavy_follow", "slam_windup", "slam_follow", "hit_light_b",
        "hit_heavy_b", "guard_b",      "feint_b",     "hiss_b",      "gum_b",
        "break_b",     "dizzy_b",      "dizzy_c",     "victory_b",   "escape_b"};
    std::vector<std::string> files;
    auto addCat = [&](const std::string& style, const std::vector<std::string>& extra) {
        for (const auto& p : poses)
            files.push_back("cats/" + style + "/" + p + ".png");
        for (const auto& p : anims)
            files.push_back("cats/" + style + "/" + p + ".png");
        for (const auto& p : extra)
            files.push_back("cats/" + style + "/" + p + ".png");
    };
    addCat("p1", {"dodge", "dodge_b", "heavy_b", "duel_a", "duel_b"});
    addCat("p2", {"heavy_windup", "duel_a", "duel_b"});
    for (const auto& name : {"park_battle.png", "park_upper.png", "head_p1.png", "head_p2.png"}) {
        files.push_back(std::string("backgrounds/") + name);
    }
    for (const auto& name : {"cream.png", "black.png"}) {
        files.push_back(std::string("portraits/") + name);
    }
    for (const auto& name : {"shockwave.png", "dust.png", "speedline.png", "paw.png"}) {
        files.push_back(std::string("fx/") + name);
    }
    return files;
}

std::vector<std::string> missingRequiredAssets() {
    std::vector<std::string> missing;
    for (const auto& rel : requiredFiles()) {
        std::error_code ec;
        if (!fs::exists(assetPath(rel), ec)) missing.push_back(rel);
    }
    return missing;
}

std::vector<std::string> audioFilesPresent() {
    std::set<std::string> names;
    std::error_code ec;
    fs::path folder = assetPath("audio");
    if (!fs::is_directory(folder, ec)) return {};
    for (const auto& entry : fs::directory_iterator(folder, ec)) {
        if (!entry.is_regular_file()) continue;
        std::string ext = entry.path().extension().string();
        std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
        if (ext == ".ogg" || ext == ".wav") names.insert(entry.path().stem().string());
    }
    return {names.begin(), names.end()};
}

} // namespace jimi
