// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/views/theme.hpp"

namespace jimi {

static Palette makeP1Palette() {
    Palette p;
    p.body = sf::Color(232, 208, 172);
    p.accent = sf::Color(250, 240, 222);
    p.glow = sf::Color(255, 222, 168);
    p.outline = sf::Color(108, 78, 54);
    p.eye = sf::Color(92, 138, 92);
    p.fur = {sf::Color(236, 215, 182), sf::Color(206, 170, 120), sf::Color(248, 238, 220)};
    return p;
}

static Palette makeP2Palette() {
    Palette p;
    p.body = sf::Color(74, 72, 86);
    p.accent = sf::Color(116, 114, 130);
    p.glow = sf::Color(196, 196, 214);
    p.outline = sf::Color(30, 28, 38);
    p.eye = sf::Color(250, 198, 64);
    p.fur = {sf::Color(74, 72, 86), sf::Color(46, 44, 56), sf::Color(110, 108, 124)};
    return p;
}

const Palette& paletteFor(const std::string& styleId) {
    static const Palette p1 = makeP1Palette();
    static const Palette p2 = makeP2Palette();
    if (styleId == "p2") return p2;
    return p1;
}

} // namespace jimi
