// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>
#include <vector>

#include "jimifight/core/fighter.hpp"
#include "jimifight/core/match.hpp"

namespace jimi {

// 一名玩家的 UI 操作提示（由按键方案生成）
struct PlayerHints {
    std::vector<std::string> lines;
    std::string ultimateKey;
    std::string attackKey;
};

// 招式表 / 角色 / 默认按键方案 / 对局工厂（对应 Python content.py）
FighterSpec makeP1Spec();
FighterSpec makeP2Spec();
ControlScheme makeP1Scheme();
ControlScheme makeP2Scheme();
std::shared_ptr<Match> newMatch();

std::string keyLabel(const ControlScheme& scheme, Action action);
PlayerHints buildPlayerHints(const ControlScheme& scheme);

} // namespace jimi
