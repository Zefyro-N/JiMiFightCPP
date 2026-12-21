// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace jimi {

// 解析素材根目录（jimifight/assets）：支持环境变量 JIMIFIGHT_ASSETS_DIR、
// 可执行文件旁 assets/ 以及源码仓库目录的多层向上查找。
std::filesystem::path assetsDir();
std::filesystem::path assetPath(const std::string& rel);

// 与 Python assets_manifest.py 对齐的必需图片清单与自检
std::vector<std::string> requiredFiles();
std::vector<std::string> missingRequiredAssets();
std::vector<std::string> audioFilesPresent();

} // namespace jimi
