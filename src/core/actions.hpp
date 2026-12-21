// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>

namespace jimi {

// 9 个语义动作（v0.6 组合键方案）
enum class Action : int {
    FORWARD = 0,
    BACKWARD,
    ATTACK,
    HEAVY,
    GUARD,
    HISS,
    DODGE,
    GUM,
    DUEL,
    COUNT
};

inline constexpr int ACTION_COUNT = static_cast<int>(Action::COUNT);
inline constexpr std::uint16_t actionBit(Action a) {
    return static_cast<std::uint16_t>(1u << static_cast<int>(a));
}

} // namespace jimi
