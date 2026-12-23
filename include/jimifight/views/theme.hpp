// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <string>
#include <vector>

#include <SFML/Graphics.hpp>

namespace jimi {

// 一名角色（猫）的配色
struct Palette {
    sf::Color body;
    sf::Color accent;
    sf::Color glow;
    sf::Color outline;
    sf::Color eye;
    std::vector<sf::Color> fur;
};

const Palette& paletteFor(const std::string& styleId);

} // namespace jimi
