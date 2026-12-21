// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "match.hpp"

#include <algorithm>
#include <cmath>

#include "skills.hpp"
#include "states.hpp"

namespace jimi {

Match::Match(FighterSpec p1Spec, FighterSpec p2Spec)
    : p1(std::move(p1Spec), 1, config::START_X, +1),
      p2(std::move(p2Spec), 2, config::SCREEN_W - config::START_X - config::FIGHTER_W, -1) {}

Fighter& Match::other(const Fighter& f) {
    return &f == &p1 ? p2 : p1;
}

const Fighter& Match::other(const Fighter& f) const {
    return &f == &p1 ? p2 : p1;
}

void Match::spawnEffect(const std::string& kind, double x, double y, int duration,
                        double radius, const std::string& style, const std::string& text) {
    Effect e;
    e.kind = kind;
    e.x = x;
    e.y = y;
    e.duration = duration;
    e.timer = duration;
    e.radius = radius;
    e.style = style;
    e.text = text;
    effects.push_back(std::move(e));
}

void Match::triggerShake(int frames, double power) {
    shakeFrames = std::max(shakeFrames, frames);
    shakePower = std::max(shakePower, power);
}

bool Match::canStartDuel(const Fighter& fighter) const {
    if (phase != "battle" || finalDuelUsed) return false;
    if (timeLeft > config::DUEL_OPEN_FRAMES) return false;
    const Fighter& otherF = other(fighter);
    if (fighter.hp >= otherF.hp) return false;
    return (otherF.hp - fighter.hp) >= config::DUEL_HP_GAP;
}

void Match::step(const FrameInput& inp1, const FrameInput& inp2) {
    events.clear();

    if (phase == "over") {
        FrameInput empty;
        p1.update(empty, *this);
        p2.update(empty, *this);
        updateEffects();
        updateShake();
        frame += 1;
        return;
    }

    if (phase == "final_duel") {
        stepFinalDuel(inp1, inp2);
        updateEffects();
        updateShake();
        frame += 1;
        return;
    }

    // battle：先看是否发起最终决斗
    if (inp1.isPressed(Action::DUEL) && canStartDuel(p1)) {
        startFinalDuel(p1);
        updateEffects();
        updateShake();
        frame += 1;
        return;
    }
    if (inp2.isPressed(Action::DUEL) && canStartDuel(p2)) {
        startFinalDuel(p2);
        updateEffects();
        updateShake();
        frame += 1;
        return;
    }

    checkFeintReactions(inp1, inp2);
    p1.update(inp1, *this);
    p2.update(inp2, *this);
    resolveMelee();
    separate();
    updateEffects();
    updateShake();

    timeLeft = std::max(0, timeLeft - 1);
    checkBattleEnd();
    frame += 1;
}

void Match::checkFeintReactions(const FrameInput& inp1, const FrameInput& inp2) {
    struct Pair {
        Fighter& f;
        const FrameInput& inp;
        Fighter& other;
    };
    Pair pairs[2] = {{p1, inp1, p2}, {p2, inp2, p1}};
    for (auto& p : pairs) {
        bool reacted = false;
        if (p.f.stateName() == "neutral") {
            if (p.inp.isPressed(Action::GUARD) && p.f.energy > 0) {
                reacted = true;
            } else if (p.inp.isPressed(Action::DODGE) && p.f.canDodge()) {
                reacted = true;
            }
        } else if (p.f.stateName() == "hit") {
            if (p.inp.isPressed(Action::DODGE) && p.f.canEscape()) reacted = true;
        }
        if (reacted && p.other.stateName() == "feint" && !p.other.feintRecovering) {
            p.other.grantFeintBuff(*this);
        }
    }
}

void Match::resolveMelee() {
    struct Pair {
        Fighter& attacker;
        Fighter& defender;
    };
    Pair pairs[2] = {{p1, p2}, {p2, p1}};
    for (auto& p : pairs) {
        if (p.attacker.stateName() != "attack" || !p.attacker.activeSkill) continue;
        if (p.attacker.hitLanded || p.defender.hp <= 0) continue;
        if (p.defender.isInvulnerable()) continue;
        auto box = p.attacker.activeHitbox();
        if (!box) continue;
        if (!box->collides(p.defender.rect)) continue;
        p.attacker.hitLanded = true;
        p.attacker.activeSkill->onHit(p.attacker, p.defender, *this,
                                      box->centerX(), box->centerY());
    }
}

void Match::dealHit(Fighter& attacker, Fighter& defender, int damage, double knockback,
                    int hitstun, int direction, int guardDrain,
                    double originX, double originY, const std::string& skill, bool hasOrigin) {
    double cx = hasOrigin ? originX : defender.rect.centerX();
    double cy = hasOrigin ? originY : defender.rect.centerY();

    // 格挡：减伤 70%，不进入受击硬直；扣额外格挡压力
    if (defender.blocking) {
        int taken = std::max(1, static_cast<int>(std::llround(damage * config::GUARD_DAMAGE_TAKEN)));
        defender.takeBlocked(taken, *this);
        if (guardDrain) defender.energy = std::max(0.0, defender.energy - guardDrain);
        if (defender.hp > 0 && defender.energy <= 0.0 &&
            defender.stateName() == "neutral" && defender.blocking) {
            defender.breakGuard(*this);
        }
        spawnEffect("block", cx, cy, 10, 34.0, attacker.styleId);
        triggerShake(4, 2.0);
        emit(std::make_shared<HitLanded>(attacker.side, defender.side, taken, true, cx, cy,
                                         skill, 0));
        stats.add(attacker.side, "hits");
        stats.add(attacker.side, "damage", taken);
        return;
    }

    // 未格挡：连击计数 + 硬直递减 / 连击保护
    defender.comboHits += 1;
    int n = defender.comboHits;
    int appliedStun;
    if (n <= 1) {
        appliedStun = hitstun;
    } else {
        double decay = n > config::COMBO_PROTECT_HITS ? config::COMBO_PROTECT_DECAY
                                                      : config::COMBO_HITSTUN_DECAY;
        appliedStun = std::max(config::COMBO_HITSTUN_FLOOR,
                               static_cast<int>(std::llround(hitstun * std::pow(decay, n - 1))));
    }

    defender.takeHit(damage, knockback, appliedStun, direction, *this);
    if (damage >= 12 || n >= 2) defender.puffed = 120;

    bool big = damage >= 12;
    spawnEffect("spark", cx, cy, big ? 14 : 9, big ? 50.0 : 28.0, attacker.styleId);
    if (big) {
        spawnEffect("dust", defender.rect.centerX(), config::FLOOR_Y - 6, 16, 30.0);
        triggerShake(6, 4.0);
    }
    if (skill == "slam") {
        spawnEffect("paw", cx, cy, 14, 26.0, attacker.styleId);
        triggerShake(8, 5.0);
    }

    emit(std::make_shared<HitLanded>(attacker.side, defender.side, damage, false, cx, cy,
                                     skill, n));
    stats.add(attacker.side, "hits");
    stats.add(attacker.side, "damage", damage);
    if (n > stats.get(attacker.side, "best_combo")) {
        stats.add(attacker.side, "best_combo", n - stats.get(attacker.side, "best_combo"));
    }
}

void Match::separate() {
    Fighter& a = p1;
    Fighter& b = p2;
    if (!a.rect.collides(b.rect)) return;
    int overlap = std::min(a.rect.right(), b.rect.right()) - std::max(a.rect.x, b.rect.x);
    if (overlap <= 0) return;
    double half = overlap / 2.0;
    if (a.rect.centerX() <= b.rect.centerX()) {
        a.shift(-half);
        b.shift(half);
    } else {
        a.shift(half);
        b.shift(-half);
    }
}

void Match::updateEffects() {
    for (auto& e : effects) e.timer -= 1;
    effects.erase(std::remove_if(effects.begin(), effects.end(),
                                 [](const Effect& e) { return e.timer <= 0; }),
                  effects.end());
}

void Match::updateShake() {
    if (shakeFrames > 0) shakeFrames -= 1;
    if (shakeFrames == 0) shakePower = 0.0;
}

void Match::checkBattleEnd() {
    bool p1Dead = p1.hp <= 0;
    bool p2Dead = p2.hp <= 0;
    if (p1Dead || p2Dead) {
        if (p1Dead && p2Dead) finish("draw", "ko");
        else if (p2Dead) finish("p1", "ko");
        else finish("p2", "ko");
        return;
    }
    if (timeLeft <= 0) {
        if (p1.hp > p2.hp) finish("p1", "time_up");
        else if (p2.hp > p1.hp) finish("p2", "time_up");
        else finish("draw", "time_up");
    }
}

void Match::finish(const std::string& res, const std::string& reason) {
    if (phase == "over") return;
    phase = "over";
    result = res;
    resultReason = reason;
    if (reason == "ko" || reason == "duel_ko") {
        if (res == "p1") emit(std::make_shared<KoOccurred>(1, 2));
        else if (res == "p2") emit(std::make_shared<KoOccurred>(2, 1));
        else emit(std::make_shared<KoOccurred>(0, 0));
    }
    emit(std::make_shared<MatchEnded>(res, reason));
}

void Match::startFinalDuel(Fighter& initiator) {
    phase = "final_duel";
    finalDuelUsed = true;
    int center = config::SCREEN_W / 2;
    duelTo[1] = static_cast<double>(center - config::DUEL_HUG_OFFSET - config::FIGHTER_W / 2);
    duelTo[2] = static_cast<double>(center + config::DUEL_HUG_OFFSET - config::FIGHTER_W / 2);
    duelFrom[1] = p1.x;
    duelFrom[2] = p2.x;
    duel = std::make_unique<FinalDuel>();
    duel->initiatorSide = initiator.side;
    p1.animOverride.clear();
    p2.animOverride.clear();
    p1.changeState(duelState(), *this);
    p2.changeState(duelState(), *this);
    p1.facing = 1;
    p2.facing = -1;
    emit(std::make_shared<FinalDuelStarted>(initiator.side));
    triggerShake(8, 4.0);
    spawnEffect("speedline", p1.rect.centerX(), config::FLOOR_Y - 90, 12, 56.0, "p1");
    spawnEffect("speedline", p2.rect.centerX(), config::FLOOR_Y - 90, 12, 56.0, "p2");
}

void Match::placeX(double x1, double x2) {
    Fighter* fs[2] = {&p1, &p2};
    double xs[2] = {x1, x2};
    for (int i = 0; i < 2; ++i) {
        fs[i]->x = xs[i];
        fs[i]->vx = 0.0;
        fs[i]->rect.x = static_cast<int>(std::llround(xs[i]));
    }
}

void Match::stepFinalDuel(const FrameInput& inp1, const FrameInput& inp2) {
    FinalDuel& d = *duel;
    FrameInput empty;
    p1.update(empty, *this);
    p2.update(empty, *this);

    if (d.stage == "approach") {
        int elapsed = config::DUEL_APPROACH_FRAMES - std::max(0, d.timer);
        double progress = std::min(1.0, elapsed / static_cast<double>(config::DUEL_APPROACH_FRAMES));
        placeX(duelFrom[1] + (duelTo[1] - duelFrom[1]) * progress,
               duelFrom[2] + (duelTo[2] - duelFrom[2]) * progress);
        d.timer -= 1;
        if (d.timer <= 0) {
            placeX(duelTo[1], duelTo[2]);
            d.stage = "scramble";
            d.timer = config::DUEL_SCRAMBLE_FRAMES;
            spawnEffect("dust", config::SCREEN_W / 2, config::FLOOR_Y - 6, 18, 48.0);
            spawnEffect("spark", config::SCREEN_W / 2, config::FLOOR_Y - 96, 14, 44.0);
            triggerShake(8, 5.0);
            return;
        }
    } else if (d.stage == "scramble") {
        placeX(duelTo[1], duelTo[2]);
        triggerShake(2, 1.8);
        int elapsed = config::DUEL_SCRAMBLE_FRAMES - std::max(0, d.timer);
        if (elapsed % 18 == 0) {
            Fighter& who = ((elapsed / 18) % 2 == 0) ? p1 : p2;
            spawnEffect("dust", who.rect.centerX(), config::FLOOR_Y - 6, 14, 30.0);
        }
        if (elapsed % 11 == 0) {
            spawnEffect("speedline", config::SCREEN_W / 2,
                        config::FLOOR_Y - 108 - (elapsed % 4) * 12, 10, 76.0,
                        ((elapsed / 11) % 2 == 0) ? "p1" : "p2");
        }
        struct TapPair {
            Fighter& attacker;
            bool tapped;
            Fighter& defender;
        };
        TapPair taps[2] = {
            {p1, inp1.isPressed(Action::ATTACK), p2},
            {p2, inp2.isPressed(Action::ATTACK), p1},
        };
        for (auto& t : taps) {
            if (!t.tapped) continue;
            d.clicks[t.attacker.side] += 1;
            t.defender.hp = std::max(0, t.defender.hp - config::DUEL_TAP_DAMAGE);
            t.defender.flash = 6;
            stats.add(t.attacker.side, "duel_taps");
            emit(std::make_shared<DuelTap>(t.attacker.side));
            spawnEffect("spark", t.defender.rect.centerX(), t.defender.rect.y + 46, 8, 28.0,
                        t.attacker.styleId);
            triggerShake(5, 4.5);
        }
        d.timer -= 1;

        bool p1Dead = p1.hp <= 0;
        bool p2Dead = p2.hp <= 0;
        if (p1Dead || p2Dead) {
            std::string outcome;
            if (p1Dead && p2Dead) outcome = "draw";
            else if (p2Dead) outcome = "p1";
            else outcome = "p2";
            enterDuelFinish(outcome, "duel_ko");
        } else if (d.timer <= 0) {
            enterDuelFinish(duelTimeResult(), "duel_time");
        }
    } else if (d.stage == "finish") {
        int elapsed = config::DUEL_FINISH_FRAMES - std::max(0, d.timer);
        double progress = std::min(1.0, elapsed / static_cast<double>(config::DUEL_FINISH_FRAMES));
        placeX(duelTo[1] - progress * 110.0, duelTo[2] + progress * 110.0);
        d.timer -= 1;
        if (d.timer <= 0) {
            finish(d.pendingResult.empty() ? "draw" : d.pendingResult, d.pendingReason);
        }
    }
}

void Match::enterDuelFinish(const std::string& outcome, const std::string& reason) {
    FinalDuel& d = *duel;
    d.stage = "finish";
    d.timer = config::DUEL_FINISH_FRAMES;
    d.pendingResult = outcome;
    d.pendingReason = reason;
    if (reason == "duel_ko") {
        if (p1.hp <= 0) p1.changeState(koState(), *this);
        if (p2.hp <= 0) p2.changeState(koState(), *this);
    }
    p1.animOverride.clear();
    p2.animOverride.clear();
    if (outcome == "p1") {
        p1.animOverride = "victory";
        p2.animOverride = "hit_heavy";
    } else if (outcome == "p2") {
        p2.animOverride = "victory";
        p1.animOverride = "hit_heavy";
    } else {
        p1.animOverride = "break";
        p2.animOverride = "break";
    }
    spawnEffect("dust", config::SCREEN_W / 2, config::FLOOR_Y - 8, 20, 60.0);
    spawnEffect("speedline", config::SCREEN_W / 2, config::FLOOR_Y - 100, 16, 90.0, "p1");
    triggerShake(10, 6.0);
}

std::string Match::duelTimeResult() const {
    const FinalDuel& d = *duel;
    if (p1.hp > p2.hp) return "p1";
    if (p2.hp > p1.hp) return "p2";
    int c1 = d.clicks.count(1) ? d.clicks.at(1) : 0;
    int c2 = d.clicks.count(2) ? d.clicks.at(2) : 0;
    if (c1 > c2) return "p1";
    if (c2 > c1) return "p2";
    return "draw";
}

} // namespace jimi
