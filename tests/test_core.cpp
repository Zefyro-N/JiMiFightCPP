// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include <cmath>
#include <initializer_list>
#include <iostream>
#include <string>

#include <SFML/Window/Keyboard.hpp>

#include "animations.hpp"
#include "assets.hpp"
#include "audio.hpp"
#include "config.hpp"
#include "content.hpp"
#include "core/events.hpp"
#include "core/input.hpp"
#include "core/match.hpp"
#include "core/skills.hpp"

using namespace jimi;

static int g_fail = 0;
static int g_pass = 0;

#define CHECK(cond)                                                                                \
    do {                                                                                           \
        if (cond) {                                                                                \
            ++g_pass;                                                                              \
        } else {                                                                                   \
            ++g_fail;                                                                              \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << ": " #cond << "\n";          \
        }                                                                                          \
    } while (0)

#define CHECK_NEAR(a, b, eps) CHECK(std::abs((a) - (b)) <= (eps))
#define CHECK_EQ(a, b) CHECK((a) == (b))

static FrameInput press(std::initializer_list<Action> actions) {
    FrameInput f;
    for (Action a : actions) f.pressed |= actionBit(a);
    return f;
}
static FrameInput release(std::initializer_list<Action> actions) {
    FrameInput f;
    for (Action a : actions) f.released |= actionBit(a);
    return f;
}
static FrameInput hold(std::initializer_list<Action> actions) {
    FrameInput f;
    for (Action a : actions) f.held |= actionBit(a);
    return f;
}

static void stepIdle(Match& m, int frames = 1, FrameInput i1 = {}, FrameInput i2 = {}) {
    for (int i = 0; i < frames; ++i) m.step(i1, i2);
}

static void putFacing(Match& m, int gap = 20) {
    m.p1.facing = 1;
    m.p2.facing = -1;
    m.p1.place(config::ARENA_LEFT + 220);
    m.p2.place(m.p1.x + config::FIGHTER_W + gap);
}

template <class T>
static int countEvents(const EventList& events) {
    int n = 0;
    for (const auto& e : events) {
        if (dynamic_cast<const T*>(e.get())) ++n;
    }
    return n;
}

static void testInputAndContent() {
    ControlScheme p1 = makeP1Scheme();
    ControlScheme p2 = makeP2Scheme();
    CHECK_EQ(p1.primaryKey(Action::ATTACK), static_cast<int>(sf::Keyboard::J));
    CHECK_EQ(p1.primaryKey(Action::DUEL), static_cast<int>(sf::Keyboard::I));
    CHECK_EQ(p2.primaryKey(Action::ATTACK), static_cast<int>(sf::Keyboard::Numpad1));
    CHECK_EQ(p2.primaryKey(Action::DUEL), static_cast<int>(sf::Keyboard::Numpad5));

    KeyboardInputSource src(p2);
    FrameInput inp = src.poll({static_cast<int>(sf::Keyboard::Up), static_cast<int>(sf::Keyboard::Down)},
                              {static_cast<int>(sf::Keyboard::Num2), static_cast<int>(sf::Keyboard::Num4)},
                              {static_cast<int>(sf::Keyboard::Num1)});
    CHECK(inp.isHeld(Action::HISS));
    CHECK(inp.isHeld(Action::GUARD));
    CHECK(inp.isPressed(Action::HEAVY));
    CHECK(inp.isPressed(Action::GUM));
    CHECK(inp.isReleased(Action::ATTACK));

    PlayerHints h1 = buildPlayerHints(p1);
    PlayerHints h2 = buildPlayerHints(p2);
    CHECK_EQ(h1.ultimateKey, "I");
    CHECK_EQ(h1.attackKey, "J");
    CHECK_EQ(h2.ultimateKey, "小5");
    CHECK_EQ(h2.attackKey, "小1");
    CHECK_EQ(h1.lines.size(), 3u);

    FighterSpec s1 = makeP1Spec();
    CHECK_EQ(s1.attacks.at("claw")->data().damage, 6);
    CHECK_EQ(s1.attacks.at("heavy")->data().cost, 15);
    CHECK_EQ(s1.attacks.at("slam")->data().damage, 18);
    CHECK_EQ(s1.attacks.at("slam")->data().guardDrain, 12);
    CHECK(s1.attacks.at("slam")->data().box.w > s1.attacks.at("claw")->data().box.w);
}

static void testMovementAndAttacks() {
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
    m->step([] {
        FrameInput f = press({Action::HEAVY});
        f.held |= actionBit(Action::HISS);
        return f;
    }(), {});
    CHECK_EQ(m->p1.activeSkill->data().key, "slam");
    stepIdle(*m, 18);
    CHECK_EQ(m->p2.hp, 82);
    bool hasShock = false;
    for (const auto& e : m->effects) hasShock = hasShock || e.kind == "shockwave";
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

static void testGuardAndDodge() {
    // 格挡减伤 70%
    auto m = newMatch();
    putFacing(*m);
    m->step(press({Action::ATTACK}), hold({Action::GUARD}));
    for (int i = 0; i < 12; ++i) m->step({}, hold({Action::GUARD}));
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
    m->step([] {
        FrameInput f = press({Action::DODGE});
        f.held |= actionBit(Action::FORWARD);
        return f;
    }(), {});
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

static void testFeintHissGum() {
    // 佯攻进入与成功收益
    auto m = newMatch();
    putFacing(*m, 200);
    m->step([] {
        FrameInput f = press({Action::ATTACK});
        f.held |= actionBit(Action::GUARD);
        return f;
    }(), {});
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

static void testInputBufferAndCancel() {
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
    while (m->p1.skillFrame < total - config::HIT_CANCEL_FRAMES) m->step({}, {});
    m->step(press({Action::ATTACK}), {});
    // 下一帧在取消窗口内执行缓冲攻击
    m->step({}, {});
    CHECK(m->p1.stateName() == "attack" || m->p1.stateName() == "neutral");
    CHECK_EQ(m->stats.get(1, "atk_claw") >= 2, true);
}

static void testComboAndDuel() {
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

static void testAnimationsAudioAssets() {
    auto m = newMatch();
    putFacing(*m, 20);
    std::set<std::string> avail = {"idle", "walk_a", "walk_b", "claw", "claw_windup", "claw_follow"};
    PoseSelection sel = selectPose(m->p1, 0, avail);
    CHECK_EQ(sel.pose, "idle");
    m->step(press({Action::ATTACK}), {});
    m->step({}, {});
    sel = selectPose(m->p1, m->frame, avail);
    CHECK_EQ(sel.pose, "claw_windup");

    // 音频映射
    CHECK_EQ(eventSoundName(SkillStarted(1, "claw")), "attack_claw");
    CHECK_EQ(eventSoundName(SkillStarted(1, "slam")), "attack_slam");
    CHECK_EQ(eventSoundName(HitLanded(1, 2, 6, true, 0, 0, "claw", 0)), "block");
    CHECK_EQ(eventSoundName(HitLanded(1, 2, 12, false, 0, 0, "heavy", 1)), "hit_heavy");
    CHECK_EQ(eventSoundName(HitLanded(1, 2, 6, false, 0, 0, "claw", 1)), "hit_light");
    CHECK_EQ(eventSoundName(HissStarted(1)), "hiss_start");
    CHECK_EQ(bgmTrackGain("title_bgm"), 1.0);
    CHECK_NEAR(bgmTrackGain("battle_bgm"), 0.20, 1e-9);
    CHECK_EQ(bgmTrackGain("duel_bgm"), 1.0);
    CHECK_EQ(resolveBgmName("duel_bgm", {"title_bgm"}), "title_bgm");
    CHECK_EQ(resolveBgmName("battle_bgm", {}), "");

    // 素材清单
    auto missing = missingRequiredAssets();
    CHECK_EQ(missing.size(), 0u);
    if (!missing.empty()) std::cerr << "first missing asset: " << missing[0] << "\n";
    auto audio = audioFilesPresent();
    CHECK(audio.size() >= 13u);
}

int main() {
    testInputAndContent();
    testMovementAndAttacks();
    testGuardAndDodge();
    testFeintHissGum();
    testInputBufferAndCancel();
    testComboAndDuel();
    testAnimationsAudioAssets();
    std::cout << "C++ tests: " << g_pass << " passed, " << g_fail << " failed\n";
    return g_fail == 0 ? 0 : 1;
}
