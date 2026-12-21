// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <optional>
#include <string>

#include "geometry.hpp"

namespace jimi {

class Fighter;
class Match;

// 近身命中框：(前方偏移, 相对顶部偏移, 宽, 高)
struct HitBox {
    int dx = 0;
    int dy = 0;
    int w = 0;
    int h = 0;
};

// 一次攻击的帧数据（值对象）
struct MoveData {
    std::string key;
    std::string label;
    std::string animTag;
    int startup = 0;
    int active = 0;
    int recovery = 0;
    int damage = 0;
    double knockback = 0.0;
    int hitstun = 0;
    int cost = 0;
    HitBox box{};
    int cooldown = 0;
    int guardDrain = 0;

    int total() const { return startup + active + recovery; }
    bool hasMeleeBox() const { return active > 0 && box.w > 0 && box.h > 0; }
};

// 招式基类：默认行为是纯数据驱动的近身攻击；新机制可继承并覆盖钩子
class Skill {
public:
    explicit Skill(MoveData data) : data_(std::move(data)) {}
    virtual ~Skill() = default;

    const MoveData& data() const { return data_; }

    virtual void onStart(Fighter& owner, Match& match);
    virtual void onFrame(Fighter& owner, Match& match, int frame);
    virtual std::optional<IntRect> activeBox(const Fighter& owner) const;
    virtual void onHit(Fighter& attacker, Fighter& defender, Match& match,
                       double originX, double originY);

private:
    MoveData data_;
};

// 近身攻击：行为完全由 MoveData 决定（爪击 / 强化攻击复用）
class MeleeSkill : public Skill {
public:
    using Skill::Skill;
};

// 撼地掌：冲击判定开始的帧生成地面冲击波并震屏
class GroundSlamSkill : public MeleeSkill {
public:
    using MeleeSkill::MeleeSkill;
    void onFrame(Fighter& owner, Match& match, int frame) override;
};

} // namespace jimi
