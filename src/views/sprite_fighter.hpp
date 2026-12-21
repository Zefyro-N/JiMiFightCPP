// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <map>
#include <set>
#include <string>

#include <SFML/Graphics.hpp>

namespace jimi {

class Fighter;

// 加载透明 PNG 动作帧并绘制两只猫（素材 560×316、锚点 (280,302)、统一朝右）
class SpriteFighterView {
public:
    static constexpr int ANCHOR_X = 280;
    static constexpr int ANCHOR_Y = 302;

    explicit SpriteFighterView(std::string styleId);

    void draw(sf::RenderTarget& target, const Fighter& fighter, int frame);
    bool hasFrame(const std::string& pose) const { return textures_.count(pose) != 0; }

private:
    const sf::Texture& flashTexture(const std::string& pose, int strength);

    std::string styleId_;
    std::map<std::string, sf::Texture> textures_;
    std::map<std::string, std::string> paths_;
    std::set<std::string> names_;
    std::map<std::pair<std::string, int>, sf::Texture> flash_;
};

} // namespace jimi
