// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/config.hpp"
#include "jimifight/content.hpp"
#include "jimifight/core/skills.hpp"

#include "test_framework.hpp"
#include "test_helpers.hpp"

namespace jimitest {

void testInputBufferAndCancel() {
    // 输入缓冲：受击硬直中按下攻击，回到 neutral 自动执行
    auto m = newMatch();
    putFacing(*m, 200);
    m->dealHit(m->p2, m->p1, 2, 0.0, 4, -1);
    m->step(press({Action::ATTACK}), {});
    CHECK_EQ(m->p1.stateName(), "hit");
    CHECK_EQ(m->p1.inputBuffer, "claw");
    bool started = false;
    for (int i = 0; i < 12; ++i) {
        m->step({}, {});
        if (m->p1.stateName() == "attack") {
            started = true;
            break;
        }
    }
    CHECK(started);

    // 命中取消：后摇最后 4 帧缓冲的下一击取消收招
    m = newMatch();
    putFacing(*m, 20);
    m->step(press({Action::ATTACK}), {});
    stepIdle(*m, 9); // 命中后已进入后摇
    CHECK(m->p1.hitLanded);
    int total = m->p1.activeTotal;
    while (m->p1.skillFrame < total - config::HIT_CANCEL_FRAMES)
        m->step({}, {});
    m->step(press({Action::ATTACK}), {});
    // 下一帧在取消窗口内执行缓冲攻击
    m->step({}, {});
    CHECK(m->p1.stateName() == "attack" || m->p1.stateName() == "neutral");
    CHECK_EQ(m->stats.get(1, "atk_claw") >= 2, true);
}

void testComboAndDuel() {
    // 连击硬直递减
    auto m = newMatch();
    putFacing(*m, 20);
    m->dealHit(m->p1, m->p2, 4, 0.0, 24, 1);
    CHECK_EQ(m->p2.hitstun, 24);
    m->dealHit(m->p1, m->p2, 4, 0.0, 24, 1);
    CHECK_EQ(m->p2.hitstun, static_cast<int>(std::llround(24 * 0.85)));
    CHECK_EQ(m->p2.comboHits, 2);
    CHECK_EQ(m->p2.puffed, 120);

    // 最终决斗资格与流程
    m = newMatch();
    m->p1.place(300);
    m->p2.place(880);
    m->p1.hp = 40;
    m->p2.hp = 65;
    m->timeLeft = 560;
    // 560 已在最后 10 秒内、血量落后 25>=15，应可发起
    CHECK(m->canStartDuel(m->p1));
    CHECK(!m->canStartDuel(m->p2));
    m->step(press({Action::DUEL}), {});
    CHECK_EQ(m->phase, "final_duel");
    CHECK(m->duel != nullptr);
    CHECK_EQ(countEvents<FinalDuelStarted>(m->events), 1);
    stepIdle(*m, config::DUEL_APPROACH_FRAMES);
    CHECK_EQ(m->duel->stage, "scramble");
    int p1Taps = 0, p2Taps = 0;
    int hpBefore = m->p2.hp;
    for (int i = 0; i < 24; ++i) {
        m->step(press({Action::ATTACK}), {});
        p1Taps++;
        if (i % 3 == 0) {
            m->step({}, press({Action::ATTACK}));
            p2Taps++;
        }
    }
    CHECK_EQ(m->stats.get(1, "duel_taps"), p1Taps);
    CHECK_EQ(m->stats.get(2, "duel_taps"), p2Taps);
    CHECK(m->p2.hp < hpBefore);
    // 推进到结束
    bool finished = false;
    for (int i = 0; i < config::DUEL_SCRAMBLE_FRAMES + config::DUEL_FINISH_FRAMES + 20; ++i) {
        m->step({}, {});
        if (m->phase == "over") {
            finished = true;
            break;
        }
    }
    CHECK(finished);
    CHECK(m->result == "p1" || m->result == "p2" || m->result == "draw");
}

} // namespace jimitest
