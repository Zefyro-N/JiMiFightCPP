// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <string>

namespace jimi {

// 视觉特效数据：只描述在哪里/什么样式/持续多久，由视图层渲染
struct Effect {
    std::string kind; // spark / block / shockwave / dust / speedline / paw / ring / text
    double x = 0.0;
    double y = 0.0;
    int duration = 1;
    int timer = 1;
    double radius = 26.0;
    std::string style; // 来源角色 style_id（空=默认）
    std::string text;
};

} // namespace jimi
