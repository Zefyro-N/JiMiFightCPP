// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include "jimifight/core/input.hpp"

namespace jimi {

class Fighter;
class Match;

// 角色状态基类：状态对象为无状态单例，所有角色数据都在 Fighter 上
class State {
public:
    virtual ~State() = default;
    virtual const char* name() const = 0;
    virtual void enter(Fighter& fighter, Match& match) {
        (void)fighter;
        (void)match;
    }
    virtual void exit(Fighter& fighter, Match& match) {
        (void)fighter;
        (void)match;
    }
    virtual void update(Fighter& fighter, const FrameInput& inp, Match& match) = 0;
    virtual bool isInvulnerable(const Fighter& fighter) const {
        (void)fighter;
        return false;
    }
};

class NeutralState : public State {
public:
    const char* name() const override { return "neutral"; }
    void enter(Fighter& fighter, Match& match) override;
    void update(Fighter& fighter, const FrameInput& inp, Match& match) override;
};

class AttackState : public State {
public:
    const char* name() const override { return "attack"; }
    void update(Fighter& fighter, const FrameInput& inp, Match& match) override;
    void exit(Fighter& fighter, Match& match) override;
};

class FeintState : public State {
public:
    const char* name() const override { return "feint"; }
    void enter(Fighter& fighter, Match& match) override;
    void update(Fighter& fighter, const FrameInput& inp, Match& match) override;
};

class DodgeState : public State {
public:
    const char* name() const override { return "dodge"; }
    void enter(Fighter& fighter, Match& match) override;
    void update(Fighter& fighter, const FrameInput& inp, Match& match) override;
    bool isInvulnerable(const Fighter& fighter) const override;
};

class HitstunState : public State {
public:
    const char* name() const override { return "hit"; }
    void update(Fighter& fighter, const FrameInput& inp, Match& match) override;
};

class EscapeState : public State {
public:
    const char* name() const override { return "escape"; }
    void enter(Fighter& fighter, Match& match) override;
    void update(Fighter& fighter, const FrameInput& inp, Match& match) override;
    bool isInvulnerable(const Fighter& fighter) const override;
};

class BreakState : public State {
public:
    const char* name() const override { return "break"; }
    void enter(Fighter& fighter, Match& match) override;
    void update(Fighter& fighter, const FrameInput& inp, Match& match) override;
};

class HissState : public State {
public:
    const char* name() const override { return "hiss"; }
    void enter(Fighter& fighter, Match& match) override;
    void update(Fighter& fighter, const FrameInput& inp, Match& match) override;
};

class GumState : public State {
public:
    const char* name() const override { return "gum"; }
    void enter(Fighter& fighter, Match& match) override;
    void update(Fighter& fighter, const FrameInput& inp, Match& match) override;
};

class KoState : public State {
public:
    const char* name() const override { return "ko"; }
    void update(Fighter& fighter, const FrameInput& inp, Match& match) override;
};

class DuelState : public State {
public:
    const char* name() const override { return "duel"; }
    void enter(Fighter& fighter, Match& match) override;
    void update(Fighter& fighter, const FrameInput& inp, Match& match) override;
};

// 无状态单例
State* neutralState();
State* attackState();
State* feintState();
State* dodgeState();
State* hitstunState();
State* escapeState();
State* breakState();
State* hissState();
State* gumState();
State* koState();
State* duelState();

} // namespace jimi
