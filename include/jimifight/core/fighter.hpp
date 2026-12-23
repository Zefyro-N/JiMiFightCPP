// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>

#include "jimifight/config.hpp"
#include "jimifight/core/actions.hpp"
#include "jimifight/core/geometry.hpp"
#include "jimifight/core/input.hpp"

namespace jimi {

class State;
class Skill;
class Match;
struct HitBox;

// 角色配置：显示名、外观 style_id、最大 HP、三段攻击
struct FighterSpec {
    std::string name;
    std::string styleId;
    int maxHp = 100;
    std::unordered_map<std::string, std::shared_ptr<Skill>> attacks;
};

// 格斗角色实体（猫）：状态行为委托给 State，招式行为委托给 Skill
class Fighter {
public:
    Fighter(FighterSpec spec, int side, double x, int facing);

    // ── 生命周期 / 状态 ──────────────────────────────
    void update(const FrameInput& inp, Match& match);
    void changeState(State* state, Match& match);
    std::string stateName() const;

    void place(double x);
    void place(double x, double y);
    void shift(double dx);
    void faceOpponent(Match& match);

    // ── 行动决策入口 ──────────────────────────────────
    bool canDodge() const;
    bool canEscape() const;
    std::string decodePress(const FrameInput& inp) const;
    bool executeCommand(const std::string& cmd, Match& match);
    void startDodge(bool forward, Match& match);
    bool tryStartAttack(const std::string& skillKey, Match& match);
    void startFeint(Match& match);
    void grantFeintBuff(Match& match);
    void startEscape(Match& match);
    void breakGuard(Match& match);

    // ── 判定框 / 受击 ────────────────────────────────
    IntRect boxRect(const HitBox& box) const;
    std::optional<IntRect> rawActiveBox() const;
    std::optional<IntRect> activeHitbox() const;
    bool isInvulnerable() const;
    void takeHit(int damage, double knockback, int hitstun, int direction, Match& match);
    void takeBlocked(int chip, Match& match);

private:
    void physics();
    void clampX();

public:
    // 数据字段（与 Python 版语义一致；为视图/状态/测试方便保持公开）
    std::string name;
    std::string styleId;
    int side = 1;
    int maxHp = 100;
    std::unordered_map<std::string, std::shared_ptr<Skill>> attacks;
    int facing = 1;

    double x = 0.0;
    double y = 0.0;
    double vx = 0.0;
    IntRect rect;

    int hp = 100;
    double energy = config::START_ENERGY;

    State* state = nullptr;
    int stateFrame = 0;
    bool blocking = false;
    bool blockStarted = false;

    int flash = 0;      // 受击闪白帧数（视图）
    int blockFlash = 0; // 格挡成功闪白帧数（视图）
    int puffed = 0;     // 炸毛表现计时（仅视觉）

    int hitstun = 0;
    std::shared_ptr<Skill> activeSkill;
    int skillFrame = 0;
    int activeStartup = 0;
    int activeTotal = 0;
    bool hitLanded = false;
    std::unordered_map<std::string, int> cooldowns;

    int attackHold = 0;
    std::string inputBuffer;
    int bufferTtl = 0;
    bool dodgeForward = false;
    int upHold = 0;
    std::string animOverride;
    bool feintRecovering = false;
    int feintRecoverLeft = 0;
    int feintBuff = 0;

    int dodgeCd = 0;
    int escapeCd = 0;
    int gumCd = 0;
    int comboHits = 0;
    int animFrame = 0;
};

} // namespace jimi
