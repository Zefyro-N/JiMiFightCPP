// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/core/fighter.hpp"

#include <algorithm>
#include <cmath>

#include "jimifight/core/events.hpp"
#include "jimifight/core/match.hpp"
#include "jimifight/core/skills.hpp"
#include "jimifight/core/states.hpp"

namespace jimi {

Fighter::Fighter(FighterSpec spec, int side_, double x_, int facing_)
    : name(std::move(spec.name)), styleId(std::move(spec.styleId)), side(side_), maxHp(spec.maxHp),
      attacks(std::move(spec.attacks)), facing(facing_), x(x_),
      y(static_cast<double>(config::FLOOR_Y - config::FIGHTER_H)), hp(spec.maxHp),
      energy(config::START_ENERGY) {
    rect.x = static_cast<int>(std::llround(x));
    rect.y = static_cast<int>(std::llround(y));
    rect.w = config::FIGHTER_W;
    rect.h = config::FIGHTER_H;
    state = neutralState();
}

std::string Fighter::stateName() const {
    return state ? state->name() : "neutral";
}

void Fighter::update(const FrameInput& inp, Match& match) {
    animFrame += 1;
    if (flash > 0) flash -= 1;
    if (blockFlash > 0) blockFlash -= 1;
    if (puffed > 0) puffed -= 1;
    if (feintBuff > 0) feintBuff -= 1;
    if (dodgeCd > 0) dodgeCd -= 1;
    if (escapeCd > 0) escapeCd -= 1;
    if (gumCd > 0) gumCd -= 1;
    for (auto& [key, cd] : cooldowns) {
        if (cd > 0) cd -= 1;
    }
    blocking = false;
    blockStarted = false;

    // 输入缓冲：不可行动状态下的攻击/闪避指令暂存
    if (bufferTtl > 0) {
        bufferTtl -= 1;
        if (bufferTtl <= 0) inputBuffer.clear();
    }
    const std::string nameNow = stateName();
    static const std::unordered_set<std::string> bufferStates = {"attack", "hit",   "feint", "dodge",
                                                                 "escape", "break", "hiss",  "gum"};
    if (bufferStates.count(nameNow)) {
        bool escapingNow = nameNow == "hit" && inp.isPressed(Action::DODGE) && canEscape();
        if (!escapingNow) {
            std::string cmd = decodePress(inp);
            if (!cmd.empty()) {
                inputBuffer = cmd;
                bufferTtl = config::INPUT_BUFFER_FRAMES;
            }
        }
    }

    if (nameNow == "ko") {
        state->update(*this, inp, match);
        stateFrame += 1;
        physics();
        return;
    }
    if (nameNow == "duel") {
        state->update(*this, inp, match);
        stateFrame += 1;
        return;
    }

    energy = std::min(config::MAX_ENERGY, energy + config::ENERGY_REGEN);
    state->update(*this, inp, match);
    stateFrame += 1;
    physics();
}

void Fighter::changeState(State* newState, Match& match) {
    if (state) state->exit(*this, match);
    state = newState;
    stateFrame = 0;
    upHold = 0;
    animOverride.clear();
    if (state) state->enter(*this, match);
}

void Fighter::place(double newX) {
    x = newX;
    vx = 0.0;
    rect.x = static_cast<int>(std::llround(x));
    rect.y = static_cast<int>(std::llround(y));
}

void Fighter::place(double newX, double newY) {
    x = newX;
    y = newY;
    vx = 0.0;
    rect.x = static_cast<int>(std::llround(x));
    rect.y = static_cast<int>(std::llround(y));
}

void Fighter::shift(double dx) {
    x += dx;
    clampX();
    rect.x = static_cast<int>(std::llround(x));
}

void Fighter::faceOpponent(Match& match) {
    Fighter& otherF = match.other(*this);
    int dx = otherF.rect.centerX() - rect.centerX();
    if (dx > 0)
        facing = 1;
    else if (dx < 0)
        facing = -1;
}

bool Fighter::canDodge() const {
    return stateName() == "neutral" && dodgeCd <= 0;
}

bool Fighter::canEscape() const {
    return stateName() == "hit" && energy >= config::ESCAPE_COST && escapeCd <= 0;
}

std::string Fighter::decodePress(const FrameInput& inp) const {
    if (inp.isPressed(Action::ATTACK)) {
        return inp.isHeld(Action::GUARD) ? "feint" : "claw";
    }
    if (inp.isPressed(Action::HEAVY)) {
        if (inp.isHeld(Action::HISS) || inp.isPressed(Action::HISS)) return "slam";
        return "heavy";
    }
    if (inp.isPressed(Action::DODGE)) {
        return inp.isHeld(Action::FORWARD) ? "dodge_fwd" : "dodge_back";
    }
    return "";
}

bool Fighter::executeCommand(const std::string& cmd, Match& match) {
    if (cmd == "claw") return tryStartAttack("claw", match);
    if (cmd == "heavy") return tryStartAttack("heavy", match);
    if (cmd == "slam") return tryStartAttack("slam", match);
    if (cmd == "feint") {
        if (stateName() != "neutral") return false;
        startFeint(match);
        return true;
    }
    if (cmd == "dodge_fwd" || cmd == "dodge_back") {
        if (!canDodge()) return false;
        startDodge(cmd == "dodge_fwd", match);
        return true;
    }
    return false;
}

void Fighter::startDodge(bool forward, Match& match) {
    dodgeForward = forward;
    changeState(dodgeState(), match);
}

bool Fighter::tryStartAttack(const std::string& skillKey, Match& match) {
    if (stateName() != "neutral") return false;
    auto it = attacks.find(skillKey);
    if (it == attacks.end() || !it->second) return false;
    const std::shared_ptr<Skill>& skill = it->second;
    const MoveData& d = skill->data();
    auto cdIt = cooldowns.find(d.key);
    if (cdIt != cooldowns.end() && cdIt->second > 0) return false;
    if (energy < d.cost) return false;

    int startup = d.startup;
    if (feintBuff > 0) {
        startup = std::max(1, static_cast<int>(d.startup * config::FEINT_BUFF_STARTUP_MULT + 0.5));
        feintBuff = 0;
    }

    energy -= d.cost;
    activeSkill = skill;
    skillFrame = 0;
    hitLanded = false;
    activeStartup = startup;
    activeTotal = startup + d.active + d.recovery;
    blocking = false;
    vx = 0.0;
    faceOpponent(match);
    changeState(attackState(), match);
    skill->onStart(*this, match);
    match.emit(std::make_shared<SkillStarted>(side, d.key));
    match.stats.add(side, "atk_" + d.key);
    return true;
}

void Fighter::startFeint(Match& match) {
    changeState(feintState(), match);
}

void Fighter::grantFeintBuff(Match& match) {
    feintBuff = config::FEINT_BUFF_FRAMES;
    match.emit(std::make_shared<FeintSuccess>(side));
    match.stats.add(side, "feint_successes");
}

void Fighter::startEscape(Match& match) {
    energy -= config::ESCAPE_COST;
    escapeCd = config::ESCAPE_COOLDOWN;
    comboHits = 0;
    changeState(escapeState(), match);
}

void Fighter::breakGuard(Match& match) {
    energy = 0.0;
    changeState(breakState(), match);
    match.emit(std::make_shared<GuardBroken>(side));
    match.stats.add(side, "guard_breaks");
}

void Fighter::physics() {
    x += vx;
    clampX();
    rect.x = static_cast<int>(std::llround(x));
}

void Fighter::clampX() {
    x = std::min(std::max(x, static_cast<double>(config::ARENA_LEFT)),
                 static_cast<double>(config::ARENA_RIGHT - config::FIGHTER_W));
}

IntRect Fighter::boxRect(const HitBox& box) const {
    int bx = 0;
    if (facing > 0)
        bx = rect.right() + box.dx;
    else
        bx = rect.x - box.dx - box.w;
    return IntRect{bx, rect.y + box.dy, box.w, box.h};
}

std::optional<IntRect> Fighter::rawActiveBox() const {
    if (stateName() != "attack" || !activeSkill) return std::nullopt;
    return activeSkill->activeBox(*this);
}

std::optional<IntRect> Fighter::activeHitbox() const {
    if (hitLanded) return std::nullopt;
    return rawActiveBox();
}

bool Fighter::isInvulnerable() const {
    return state && state->isInvulnerable(*this);
}

void Fighter::takeHit(int damage, double knockback, int newHitstun, int direction, Match& match) {
    hp = std::max(0, hp - damage);
    flash = 8;
    blocking = false;
    hitstun = newHitstun;
    vx = direction * knockback;
    if (hp <= 0) {
        hitstun = 0;
        changeState(koState(), match);
    } else {
        changeState(hitstunState(), match);
    }
}

void Fighter::takeBlocked(int chip, Match& match) {
    hp = std::max(0, hp - chip);
    blockFlash = 6;
    if (hp <= 0) {
        hitstun = 0;
        changeState(koState(), match);
    }
}

} // namespace jimi
