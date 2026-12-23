// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/config.hpp"
#include "jimifight/content.hpp"
#include "jimifight/core/skills.hpp"

#include "test_framework.hpp"
#include "test_helpers.hpp"

namespace jimitest {

void testFeintHissGum() {
    // 佯攻进入与成功收益
    auto m = newMatch();
    putFacing(*m, 200);
    m->step(
        [] {
            FrameInput f = press({Action::ATTACK});
            f.held |= actionBit(Action::GUARD);
            return f;
        }(),
        {});
    CHECK_EQ(m->p1.stateName(), "feint");
    CHECK(!m->p1.activeSkill);
    CHECK(!m->p1.blocking);
    CHECK_EQ(m->stats.get(1, "feints"), 1);

    // 对手提前格挡 → 佯攻成功
    m->step(hold({Action::ATTACK}), press({Action::GUARD}));
    CHECK_EQ(m->p1.feintBuff > 0, true);
    CHECK_EQ(m->stats.get(1, "feint_successes"), 1);
    m->step(release({Action::ATTACK}), {});
    stepIdle(*m, config::FEINT_RECOVERY_FRAMES + 1);
    CHECK_EQ(m->p1.stateName(), "neutral");
    m->step(press({Action::ATTACK}), {});
    CHECK_EQ(m->p1.activeSkill->data().key, "claw");
    CHECK_EQ(m->p1.activeStartup, 3); // round(5*0.5 + 0.5) -> 3
    CHECK_EQ(m->p1.feintBuff, 0);

    // 哈气：6 帧窗口 + 能量收益
    m = newMatch();
    m->p1.energy = 20.0;
    for (int i = 0; i < config::UP_HISS_HOLD_FRAMES; ++i) {
        m->step(hold({Action::HISS}), {});
    }
    CHECK_EQ(m->p1.stateName(), "hiss");
    stepIdle(*m, config::HISS_FRAMES - 2);
    CHECK_EQ(m->p1.stateName(), "hiss");
    stepIdle(*m, 1);
    CHECK_EQ(m->p1.stateName(), "neutral");
    CHECK_EQ(m->p1.energy >= 37.0, true);

    // 口香糖：回血回能 + 冷却
    m = newMatch();
    m->p1.hp = 60;
    m->p1.energy = 20.0;
    m->step(press({Action::GUM}), {});
    CHECK_EQ(m->p1.stateName(), "gum");
    stepIdle(*m, config::GUM_FRAMES - 1);
    CHECK_EQ(m->p1.stateName(), "neutral");
    CHECK_EQ(m->p1.hp, 60 + config::GUM_HP_GAIN);
    CHECK_EQ(m->p1.energy >= 20 + config::GUM_ENERGY_GAIN, true);
    CHECK(m->p1.gumCd > 0);
}

} // namespace jimitest
