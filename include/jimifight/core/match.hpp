// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "jimifight/config.hpp"
#include "jimifight/core/effects.hpp"
#include "jimifight/core/events.hpp"
#include "jimifight/core/fighter.hpp"
#include "jimifight/core/input.hpp"
#include "jimifight/core/stats.hpp"

namespace jimi {

// 最终决斗运行时状态
struct FinalDuel {
    int initiatorSide = 1;
    std::string stage = "approach"; // approach / scramble / finish
    int timer = config::DUEL_APPROACH_FRAMES;
    std::map<int, int> clicks{{1, 0}, {2, 0}};
    std::string pendingResult;
    std::string pendingReason;

    const std::string& stageName() const { return stage; }
};

// Match：一局对战的协调者（流程/资源/连击/最终决斗/胜负），不涉及绘制
class Match {
public:
    Match(FighterSpec p1Spec, FighterSpec p2Spec);

    bool over() const { return phase == "over"; }
    Fighter& other(const Fighter& f);
    const Fighter& other(const Fighter& f) const;

    void emit(EventPtr ev) { events.push_back(std::move(ev)); }
    void spawnEffect(const std::string& kind, double x, double y, int duration, double radius = 26.0,
                     const std::string& style = "", const std::string& text = "");
    void triggerShake(int frames, double power);

    bool canStartDuel(const Fighter& fighter) const;
    void step(const FrameInput& inp1, const FrameInput& inp2);
    void dealHit(Fighter& attacker, Fighter& defender, int damage, double knockback, int hitstun,
                 int direction, int guardDrain = 0, double originX = 0.0, double originY = 0.0,
                 const std::string& skill = "", bool hasOrigin = false);

    Fighter p1;
    Fighter p2;

    std::vector<Effect> effects;
    EventList events;
    MatchStats stats;
    int frame = 0;

    std::string phase = "battle"; // battle / final_duel / over
    std::string result;           // "p1" / "p2" / "draw"（空=未结束）
    std::string resultReason;     // ko / time_up / duel_ko / duel_time
    int timeLeft = config::BATTLE_FRAMES;
    bool finalDuelUsed = false;
    std::unique_ptr<FinalDuel> duel;
    std::array<double, 3> duelFrom{};
    std::array<double, 3> duelTo{};

    int shakeFrames = 0;
    double shakePower = 0.0;

private:
    void checkFeintReactions(const FrameInput& inp1, const FrameInput& inp2);
    void resolveMelee();
    void separate();
    void updateEffects();
    void updateShake();
    void checkBattleEnd();
    void finish(const std::string& result, const std::string& reason);
    void startFinalDuel(Fighter& initiator);
    void placeX(double x1, double x2);
    void stepFinalDuel(const FrameInput& inp1, const FrameInput& inp2);
    void enterDuelFinish(const std::string& outcome, const std::string& reason);
    std::string duelTimeResult() const;
};

} // namespace jimi
