// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/content.hpp"

#include <SFML/Window/Keyboard.hpp>

#include "jimifight/core/actions.hpp"
#include "jimifight/core/input.hpp"
#include "jimifight/core/skills.hpp"

namespace jimi {

using Key = sf::Keyboard::Key;

static std::string keyName(Key key) {
    switch (key) {
    case Key::A:
        return "A";
    case Key::D:
        return "D";
    case Key::J:
        return "J";
    case Key::K:
        return "K";
    case Key::S:
        return "S";
    case Key::W:
        return "W";
    case Key::L:
        return "L";
    case Key::U:
        return "U";
    case Key::I:
        return "I";
    case Key::Left:
        return "←";
    case Key::Right:
        return "→";
    case Key::Up:
        return "↑";
    case Key::Down:
        return "↓";
    case Key::Numpad1:
    case Key::Num1:
        return "小1";
    case Key::Numpad2:
    case Key::Num2:
        return "小2";
    case Key::Numpad3:
    case Key::Num3:
        return "小3";
    case Key::Numpad4:
    case Key::Num4:
        return "小4";
    case Key::Numpad5:
    case Key::Num5:
        return "小5";
    default:
        return "?";
    }
}

std::string keyLabel(const ControlScheme& scheme, Action action) {
    int code = scheme.primaryKey(action);
    if (code < 0) return "?";
    return keyName(static_cast<Key>(code));
}

static std::unordered_map<std::string, std::shared_ptr<Skill>> buildAttacks() {
    MoveData claw;
    claw.key = "claw";
    claw.label = "普通爪击";
    claw.animTag = "claw";
    claw.startup = 5;
    claw.active = 4;
    claw.recovery = 12;
    claw.damage = 6;
    claw.knockback = 4.0;
    claw.hitstun = 14;
    claw.cost = 0;
    claw.box = HitBox{0, 20, 100, 74};

    MoveData heavy;
    heavy.key = "heavy";
    heavy.label = "强化攻击";
    heavy.animTag = "heavy";
    heavy.startup = 10;
    heavy.active = 5;
    heavy.recovery = 22;
    heavy.damage = 12;
    heavy.knockback = 11.0;
    heavy.hitstun = 24;
    heavy.cost = 15;
    heavy.box = HitBox{-6, 8, 128, 100};
    heavy.guardDrain = 4;

    MoveData slam;
    slam.key = "slam";
    slam.label = "撼地掌";
    slam.animTag = "slam";
    slam.startup = 16;
    slam.active = 8;
    slam.recovery = 28;
    slam.damage = 18;
    slam.knockback = 15.0;
    slam.hitstun = 34;
    slam.cost = 25;
    slam.box = HitBox{-8, 40, 168, 110};
    slam.guardDrain = 12;

    return {
        {"claw", std::make_shared<MeleeSkill>(claw)},
        {"heavy", std::make_shared<MeleeSkill>(heavy)},
        {"slam", std::make_shared<GroundSlamSkill>(slam)},
    };
}

FighterSpec makeP1Spec() {
    FighterSpec spec;
    spec.name = "玩家1 · 卷毛猫";
    spec.styleId = "p1";
    spec.maxHp = 100;
    spec.attacks = buildAttacks();
    return spec;
}

FighterSpec makeP2Spec() {
    FighterSpec spec;
    spec.name = "玩家2 · 黑猫";
    spec.styleId = "p2";
    spec.maxHp = 100;
    spec.attacks = buildAttacks();
    return spec;
}

ControlScheme makeP1Scheme() {
    ControlScheme s;
    s.name = "P1";
    s.bindings[Action::FORWARD] = {static_cast<int>(Key::D)};
    s.bindings[Action::BACKWARD] = {static_cast<int>(Key::A)};
    s.bindings[Action::ATTACK] = {static_cast<int>(Key::J)};
    s.bindings[Action::HEAVY] = {static_cast<int>(Key::K)};
    s.bindings[Action::GUARD] = {static_cast<int>(Key::S)};
    s.bindings[Action::HISS] = {static_cast<int>(Key::W)};
    s.bindings[Action::DODGE] = {static_cast<int>(Key::L)};
    s.bindings[Action::GUM] = {static_cast<int>(Key::U)};
    s.bindings[Action::DUEL] = {static_cast<int>(Key::I)};
    return s;
}

ControlScheme makeP2Scheme() {
    ControlScheme s;
    s.name = "P2";
    s.bindings[Action::FORWARD] = {static_cast<int>(Key::Left)};
    s.bindings[Action::BACKWARD] = {static_cast<int>(Key::Right)};
    s.bindings[Action::ATTACK] = {static_cast<int>(Key::Numpad1), static_cast<int>(Key::Num1)};
    s.bindings[Action::HEAVY] = {static_cast<int>(Key::Numpad2), static_cast<int>(Key::Num2)};
    s.bindings[Action::GUARD] = {static_cast<int>(Key::Down)};
    s.bindings[Action::HISS] = {static_cast<int>(Key::Up)};
    s.bindings[Action::DODGE] = {static_cast<int>(Key::Numpad3), static_cast<int>(Key::Num3)};
    s.bindings[Action::GUM] = {static_cast<int>(Key::Numpad4), static_cast<int>(Key::Num4)};
    s.bindings[Action::DUEL] = {static_cast<int>(Key::Numpad5), static_cast<int>(Key::Num5)};
    return s;
}

std::shared_ptr<Match> newMatch() {
    return std::make_shared<Match>(makeP1Spec(), makeP2Spec());
}

PlayerHints buildPlayerHints(const ControlScheme& scheme) {
    auto k = [&](Action a) { return keyLabel(scheme, a); };
    std::string f = k(Action::FORWARD);
    std::string b = k(Action::BACKWARD);
    std::string atk = k(Action::ATTACK);
    std::string heavy = k(Action::HEAVY);
    std::string dn = k(Action::GUARD);
    std::string up = k(Action::HISS);
    PlayerHints hints;
    hints.lines = {
        scheme.name + "  " + f + " 前进 " + b + " 后退 · " + atk + " 爪击 · " + heavy + " 重击",
        "    " + dn + " 防御/" + dn + "+" + atk + " 佯攻 · " + up + " 哈气/" + up + "+" + heavy + " 撼地掌",
        "    " + k(Action::DODGE) + " 闪避(前/后+方向) · " + k(Action::GUM) + " 口香糖 · " + k(Action::DUEL) +
            " 决斗",
    };
    hints.ultimateKey = k(Action::DUEL);
    hints.attackKey = k(Action::ATTACK);
    return hints;
}

} // namespace jimi
