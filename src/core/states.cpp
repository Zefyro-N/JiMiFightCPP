// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/core/states.hpp"

#include <algorithm>
#include <memory>

#include "jimifight/config.hpp"
#include "jimifight/core/events.hpp"
#include "jimifight/core/fighter.hpp"
#include "jimifight/core/match.hpp"
#include "jimifight/core/skills.hpp"

namespace jimi {

// ── 待机 / 行动（唯一接受玩家操作的状态）─────────────────
void NeutralState::enter(Fighter& fighter, Match&) {
    fighter.comboHits = 0;
    fighter.blocking = false;
}

static void startHiss(Fighter& fighter, Match& match) {
    match.emit(std::make_shared<HissStarted>(fighter.side));
    match.stats.add(fighter.side, "hiss_uses");
    fighter.changeState(hissState(), match);
}

void NeutralState::update(Fighter& f, const FrameInput& inp, Match& match) {
    f.faceOpponent(match);

    // 0. 组合键指令优先；先本帧按键，再输入缓冲
    std::string cmd = f.decodePress(inp);
    if (!cmd.empty()) {
        f.inputBuffer.clear();
        f.bufferTtl = 0;
        if (f.executeCommand(cmd, match)) return;
    } else if (!f.inputBuffer.empty()) {
        std::string buffered = f.inputBuffer;
        f.inputBuffer.clear();
        f.bufferTtl = 0;
        if (f.executeCommand(buffered, match)) return;
    }

    // 1. 格挡：按住下方向；持续耗能；能量归零立即破防
    if (inp.isHeld(Action::GUARD) && f.energy > 0) {
        f.blocking = true;
        f.vx = 0.0;
        if (inp.isPressed(Action::GUARD)) {
            match.emit(std::make_shared<GuardStarted>(f.side));
        }
        f.energy -= config::GUARD_ENERGY_DRAIN;
        match.stats.add(f.side, "guard_frames");
        if (f.energy <= 0) {
            f.energy = 0.0;
            f.breakGuard(match);
        }
        return;
    }

    // 2. 上方向：哈气；按住达阈值或松开进入哈气（窗口内重击已在 0 步处理）
    bool upHeld = inp.isHeld(Action::HISS);
    if (upHeld) {
        f.upHold = inp.isPressed(Action::HISS) ? 1 : f.upHold + 1;
        if (f.upHold >= config::UP_HISS_HOLD_FRAMES) {
            f.upHold = 0;
            startHiss(f, match);
            return;
        }
    } else {
        if (inp.isPressed(Action::HISS) || f.upHold > 0) {
            f.upHold = 0;
            startHiss(f, match);
            return;
        }
        f.upHold = 0;
    }

    // 3. 嚼口香糖
    if (inp.isPressed(Action::GUM)) {
        if (f.gumCd <= 0) {
            match.emit(std::make_shared<GumStarted>(f.side));
            match.stats.add(f.side, "gum_uses");
            f.changeState(gumState(), match);
        }
        return;
    }

    // 4. 前进 / 后退（相对朝向）
    if (inp.isHeld(Action::FORWARD)) {
        f.vx = f.facing * config::FORWARD_SPEED;
    } else if (inp.isHeld(Action::BACKWARD)) {
        f.vx = -f.facing * config::BACKWARD_SPEED;
    } else {
        f.vx = 0.0;
    }
}

// ── 出招中 ────────────────────────────────────────────
void AttackState::update(Fighter& f, const FrameInput&, Match& match) {
    if (!f.activeSkill) {
        f.changeState(neutralState(), match);
        return;
    }
    f.skillFrame += 1;
    f.activeSkill->onFrame(f, match, f.skillFrame);
    f.vx = 0.0;

    // 命中取消窗口：后摇最后 HIT_CANCEL_FRAMES 帧内可用缓冲的下一击/闪避取消收招
    const std::string& b = f.inputBuffer;
    bool cancelableCmd = !b.empty() && b != "feint";
    if (f.hitLanded && f.skillFrame >= f.activeTotal - config::HIT_CANCEL_FRAMES &&
        f.skillFrame < f.activeTotal && cancelableCmd) {
        std::string cmd = f.inputBuffer;
        f.inputBuffer.clear();
        f.bufferTtl = 0;
        f.changeState(neutralState(), match);
        if (f.executeCommand(cmd, match)) return;
    }
    if (f.skillFrame >= f.activeTotal) {
        f.changeState(neutralState(), match);
    }
}

void AttackState::exit(Fighter& f, Match&) {
    if (f.activeSkill && f.activeSkill->data().cooldown) {
        f.cooldowns[f.activeSkill->data().key] = f.activeSkill->data().cooldown;
    }
    f.activeSkill.reset();
    f.skillFrame = 0;
    f.activeStartup = 0;
    f.activeTotal = 0;
    f.hitLanded = false;
}

// ── 佯攻 ──────────────────────────────────────────────
void FeintState::enter(Fighter& f, Match& match) {
    f.feintRecovering = false;
    f.feintRecoverLeft = 0;
    f.vx = 0.0;
    match.emit(std::make_shared<FeintStarted>(f.side));
    match.stats.add(f.side, "feints");
}

void FeintState::update(Fighter& f, const FrameInput& inp, Match& match) {
    f.vx = 0.0;
    f.faceOpponent(match);
    if (!f.feintRecovering) {
        if (inp.isReleased(Action::ATTACK) || f.stateFrame >= config::FEINT_MAX_FRAMES - 1) {
            f.feintRecovering = true;
            f.feintRecoverLeft = config::FEINT_RECOVERY_FRAMES;
        }
    } else {
        f.feintRecoverLeft -= 1;
        if (f.feintRecoverLeft <= 0) f.changeState(neutralState(), match);
    }
}

// ── 闪避 ──────────────────────────────────────────────
static double dodgeDirection(const Fighter& f) {
    return f.dodgeForward ? 1.0 : -1.0;
}

void DodgeState::enter(Fighter& f, Match& match) {
    f.vx = f.facing * config::DODGE_SPEED * dodgeDirection(f);
    f.energy = std::max(0.0, f.energy - config::DODGE_COST);
    f.dodgeCd = config::DODGE_FRAMES + config::DODGE_COOLDOWN;
    match.emit(std::make_shared<Dodged>(f.side));
    match.stats.add(f.side, "dodges");
    if (f.dodgeForward) match.stats.add(f.side, "forward_dodges");
    match.spawnEffect("speedline", f.rect.centerX(), f.rect.centerY(), 12, 48.0, f.styleId);
}

void DodgeState::update(Fighter& f, const FrameInput&, Match& match) {
    f.vx = f.facing * config::DODGE_SPEED * dodgeDirection(f);
    if (f.stateFrame >= config::DODGE_FRAMES - 1) f.changeState(neutralState(), match);
}

bool DodgeState::isInvulnerable(const Fighter& f) const {
    return f.stateFrame <= config::DODGE_INVULN_FRAMES;
}

// ── 受击硬直 + 受击脱身入口 ─────────────────────────────
void HitstunState::update(Fighter& f, const FrameInput& inp, Match& match) {
    if (inp.isPressed(Action::DODGE) && f.canEscape()) {
        f.startEscape(match);
        return;
    }
    f.hitstun -= 1;
    f.vx *= config::HITSTUN_SLIDE_DECAY;
    if (f.hitstun <= 0) f.changeState(neutralState(), match);
}

// ── 受击脱身 ───────────────────────────────────────────
void EscapeState::enter(Fighter& f, Match& match) {
    f.vx = -f.facing * config::ESCAPE_SPEED;
    match.emit(std::make_shared<Escaped>(f.side));
    match.stats.add(f.side, "escapes");
    match.spawnEffect("speedline", f.rect.centerX(), f.rect.centerY(), 14, 56.0, f.styleId);
}

void EscapeState::update(Fighter& f, const FrameInput&, Match& match) {
    f.vx = -f.facing * config::ESCAPE_SPEED;
    if (f.stateFrame >= config::ESCAPE_FRAMES - 1) f.changeState(neutralState(), match);
}

bool EscapeState::isInvulnerable(const Fighter& f) const {
    return f.stateFrame <= config::ESCAPE_INVULN_FRAMES;
}

// ── 破防 ──────────────────────────────────────────────
void BreakState::enter(Fighter& f, Match&) {
    f.vx = 0.0;
    f.blocking = false;
}

void BreakState::update(Fighter& f, const FrameInput&, Match& match) {
    f.vx = 0.0;
    if (f.stateFrame >= config::BREAK_FRAMES - 1) f.changeState(neutralState(), match);
}

// ── 哈气 ──────────────────────────────────────────────
void HissState::enter(Fighter& f, Match&) {
    f.vx = 0.0;
}

void HissState::update(Fighter& f, const FrameInput&, Match& match) {
    f.vx = 0.0;
    if (f.stateFrame >= config::HISS_FRAMES - 1) {
        f.energy = std::min(config::MAX_ENERGY, f.energy + config::HISS_ENERGY_GAIN);
        match.emit(std::make_shared<HissFinished>(f.side));
        match.stats.add(f.side, "hiss_completed");
        f.changeState(neutralState(), match);
    }
}

// ── 嚼口香糖 ──────────────────────────────────────────
void GumState::enter(Fighter& f, Match&) {
    f.vx = 0.0;
    f.gumCd = config::GUM_COOLDOWN;
}

void GumState::update(Fighter& f, const FrameInput&, Match& match) {
    f.vx = 0.0;
    if (f.stateFrame >= config::GUM_FRAMES - 1) {
        f.hp = std::min(f.maxHp, f.hp + config::GUM_HP_GAIN);
        f.energy = std::min(config::MAX_ENERGY, f.energy + config::GUM_ENERGY_GAIN);
        match.emit(std::make_shared<GumFinished>(f.side));
        match.stats.add(f.side, "gum_completed");
        f.changeState(neutralState(), match);
    }
}

// ── 倒地 / 最终决斗 ────────────────────────────────────
void KoState::update(Fighter& f, const FrameInput&, Match&) {
    f.vx *= 0.9;
}

void DuelState::enter(Fighter& f, Match&) {
    f.vx = 0.0;
    f.blocking = false;
}

void DuelState::update(Fighter& f, const FrameInput&, Match&) {
    f.vx = 0.0;
}

// 无状态单例
State* neutralState() {
    static NeutralState s;
    return &s;
}
State* attackState() {
    static AttackState s;
    return &s;
}
State* feintState() {
    static FeintState s;
    return &s;
}
State* dodgeState() {
    static DodgeState s;
    return &s;
}
State* hitstunState() {
    static HitstunState s;
    return &s;
}
State* escapeState() {
    static EscapeState s;
    return &s;
}
State* breakState() {
    static BreakState s;
    return &s;
}
State* hissState() {
    static HissState s;
    return &s;
}
State* gumState() {
    static GumState s;
    return &s;
}
State* koState() {
    static KoState s;
    return &s;
}
State* duelState() {
    static DuelState s;
    return &s;
}

} // namespace jimi
