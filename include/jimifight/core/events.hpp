// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <string>
#include <vector>

namespace jimi {

// 对局事件基类：音效/统计/视图特效消费 match.events（每帧清空）
class GameEvent {
public:
    virtual ~GameEvent() = default;
};

using EventPtr = std::shared_ptr<GameEvent>;
using EventList = std::vector<EventPtr>;

struct SkillStarted : GameEvent {
    int side;
    std::string skill;
    SkillStarted(int s, std::string sk) : side(s), skill(std::move(sk)) {}
};

struct GuardStarted : GameEvent {
    int side;
    explicit GuardStarted(int s) : side(s) {}
};

struct GuardBroken : GameEvent {
    int side;
    explicit GuardBroken(int s) : side(s) {}
};

struct Dodged : GameEvent {
    int side;
    explicit Dodged(int s) : side(s) {}
};

struct Escaped : GameEvent {
    int side;
    explicit Escaped(int s) : side(s) {}
};

struct FeintStarted : GameEvent {
    int side;
    explicit FeintStarted(int s) : side(s) {}
};

struct FeintSuccess : GameEvent {
    int side;
    explicit FeintSuccess(int s) : side(s) {}
};

struct HissStarted : GameEvent {
    int side;
    explicit HissStarted(int s) : side(s) {}
};

struct HissFinished : GameEvent {
    int side;
    explicit HissFinished(int s) : side(s) {}
};

struct GumStarted : GameEvent {
    int side;
    explicit GumStarted(int s) : side(s) {}
};

struct GumFinished : GameEvent {
    int side;
    explicit GumFinished(int s) : side(s) {}
};

struct HitLanded : GameEvent {
    int attackerSide;
    int defenderSide;
    int damage;
    bool blocked;
    double x;
    double y;
    std::string skill;
    int combo;
    HitLanded(int a, int d, int dmg, bool blk, double x_, double y_, std::string sk = "", int c = 0)
        : attackerSide(a), defenderSide(d), damage(dmg), blocked(blk), x(x_), y(y_), skill(std::move(sk)),
          combo(c) {}
};

struct KoOccurred : GameEvent {
    int winnerSide; // 0=无/平局
    int loserSide;
    KoOccurred(int w, int l) : winnerSide(w), loserSide(l) {}
};

struct FinalDuelStarted : GameEvent {
    int initiatorSide;
    explicit FinalDuelStarted(int s) : initiatorSide(s) {}
};

struct DuelTap : GameEvent {
    int side;
    explicit DuelTap(int s) : side(s) {}
};

struct MatchEnded : GameEvent {
    std::string result;
    std::string reason;
    MatchEnded(std::string r, std::string why) : result(std::move(r)), reason(std::move(why)) {}
};

} // namespace jimi
