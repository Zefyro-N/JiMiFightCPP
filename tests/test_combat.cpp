// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/config.hpp"
#include "jimifight/content.hpp"
#include "jimifight/core/skills.hpp"

#include "test_framework.hpp"
#include "test_helpers.hpp"

namespace jimitest {

void testMovementAndAttacks() {
    auto m = newMatch();
    CHECK_EQ(m->p1.hp, 100);
    CHECK_EQ(m->timeLeft, config::BATTLE_FRAMES);
    CHECK_EQ(m->p1.stateName(), "neutral");
    CHECK_EQ(m->p1.rect.bottom(), config::FLOOR_Y);

    m->p1.place(400);
    m->p2.place(900);
    double start = m->p1.x;
    stepIdle(*m, 10, hold({Action::FORWARD}));
    CHECK_NEAR(m->p1.x - start, 10 * 4.2, 0.6);
    CHECK_EQ(m->p1.facing, 1);
    m->p1.place(400);
    stepIdle(*m, 10, hold({Action::BACKWARD}));
    CHECK_NEAR(400 - m->p1.x, 10 * 3.2, 0.6);

    // 爪击
    m = newMatch();
    putFacing(*m);
    m->step(press({Action::ATTACK}), {});
    CHECK_EQ(m->p1.stateName(), "attack");
    CHECK_EQ(m->p1.activeSkill->data().key, "claw");
    stepIdle(*m, 12);
    CHECK_EQ(m->p2.hp, 94);

    // 重击
    m = newMatch();
    putFacing(*m);
    m->step(press({Action::HEAVY}), {});
    CHECK_EQ(m->p1.activeSkill->data().key, "heavy");
    CHECK_NEAR(m->p1.energy, 85.0, 0.3);
    stepIdle(*m, 14);
    CHECK_EQ(m->p2.hp, 88);

    // 上+重击=撼地掌
    m = newMatch();
    putFacing(*m);
    m->step(
        [] {
            FrameInput f = press({Action::HEAVY});
            f.held |= actionBit(Action::HISS);
            return f;
        }(),
        {});
    CHECK_EQ(m->p1.activeSkill->data().key, "slam");
    stepIdle(*m, 18);
    CHECK_EQ(m->p2.hp, 82);
    bool hasShock = false;
    for (const auto& e : m->effects)
        hasShock = hasShock || e.kind == "shockwave";
    CHECK(hasShock);
    CHECK(m->shakeFrames > 0);

    // 能量不足不能重击
    m = newMatch();
    putFacing(*m);
    m->p1.energy = 5.0;
    m->step(press({Action::HEAVY}), {});
    CHECK_EQ(m->p1.stateName(), "neutral");
    CHECK(!m->p1.activeSkill);
}

void testGuardAndDodge() {
    // 格挡减伤 70%
    auto m = newMatch();
    putFacing(*m);
    m->step(press({Action::ATTACK}), hold({Action::GUARD}));
    for (int i = 0; i < 12; ++i)
        m->step({}, hold({Action::GUARD}));
    CHECK_EQ(m->p2.hp, 100 - 2); // 6 * 0.3 = 1.8 -> 2
    CHECK_EQ(m->p2.stateName(), "neutral");
    CHECK(m->p2.blocking);

    // 格挡耗能净 -1/s
    m = newMatch();
    m->p2.place(900);
    stepIdle(*m, 60, {}, hold({Action::GUARD}));
    CHECK_NEAR(m->p2.energy, 99.0, 0.3);

    // 破防
    m = newMatch();
    m->p2.place(900);
    m->p2.energy = 0.05;
    bool broke = false;
    for (int i = 0; i < 10; ++i) {
        m->step({}, hold({Action::GUARD}));
        if (m->p2.stateName() == "break") {
            broke = true;
            break;
        }
    }
    CHECK(broke);
    CHECK(!m->p2.blocking);
    CHECK_EQ(m->stats.get(2, "guard_breaks"), 1);
    stepIdle(*m, config::BREAK_FRAMES + 2);
    CHECK_EQ(m->p2.stateName(), "neutral");

    // 闪避：消耗/后撤/冷却
    m = newMatch();
    m->p1.place(300);
    m->p2.place(800);
    double start = m->p2.x;
    m->step({}, press({Action::DODGE}));
    CHECK_EQ(m->p2.stateName(), "dodge");
    CHECK_NEAR(m->p2.energy, 100 - config::DODGE_COST + config::ENERGY_REGEN, 0.2);
    stepIdle(*m, config::DODGE_FRAMES - 2);
    CHECK_EQ(m->p2.stateName(), "dodge");
    stepIdle(*m, 1);
    CHECK_EQ(m->p2.stateName(), "neutral");
    CHECK_NEAR(m->p2.x - start, config::DODGE_FRAMES * 16.0, 3.5);
    CHECK_EQ(m->stats.get(2, "dodges"), 1);
    m->step({}, press({Action::DODGE}));
    CHECK_EQ(m->p2.stateName(), "neutral"); // 冷却中

    // 前冲闪避
    m = newMatch();
    m->p1.place(300);
    m->p2.place(900);
    start = m->p1.x;
    m->step(
        [] {
            FrameInput f = press({Action::DODGE});
            f.held |= actionBit(Action::FORWARD);
            return f;
        }(),
        {});
    CHECK_EQ(m->p1.stateName(), "dodge");
    CHECK_EQ(m->stats.get(1, "forward_dodges"), 1);
    stepIdle(*m, config::DODGE_FRAMES - 1);
    CHECK_NEAR(m->p1.x - start, config::DODGE_FRAMES * 16.0, 3.5);

    // 受击脱身
    m = newMatch();
    m->p1.place(300);
    m->p2.place(500);
    m->dealHit(m->p1, m->p2, 4, 2.0, 30, 1);
    CHECK_EQ(m->p2.stateName(), "hit");
    m->p2.energy = 60.0;
    double sx = m->p2.x;
    m->step({}, press({Action::DODGE}));
    CHECK_EQ(m->p2.stateName(), "escape");
    CHECK(m->p2.isInvulnerable());
    CHECK_NEAR(m->p2.energy, 30.0 + config::ENERGY_REGEN, 0.3);
    stepIdle(*m, config::ESCAPE_FRAMES - 2);
    CHECK_EQ(m->p2.stateName(), "escape");
    stepIdle(*m, 1);
    CHECK_EQ(m->p2.stateName(), "neutral");
    CHECK_NEAR(m->p2.x - sx, config::ESCAPE_FRAMES * 20.0, 5.0);
}

} // namespace jimitest
