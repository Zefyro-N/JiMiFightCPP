// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include <SFML/Window/Keyboard.hpp>

#include "jimifight/content.hpp"
#include "jimifight/core/skills.hpp"

#include "test_framework.hpp"
#include "test_helpers.hpp"

namespace jimitest {

void testInputAndContent() {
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

} // namespace jimitest
