// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <set>
#include <string>

namespace jimi {

class Fighter;

// 选帧结果：姿势名 + 叠加在角色位置上的屏幕像素偏移
struct PoseSelection {
    std::string pose = "idle";
    int dx = 0;
    int dy = 0;
};

// 数据驱动的动画选帧纯函数（对应 Python animations.select_pose）
PoseSelection selectPose(const Fighter& fighter, int frame,
                         const std::set<std::string>& available);

} // namespace jimi
