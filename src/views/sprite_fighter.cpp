// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/views/sprite_fighter.hpp"

#include <algorithm>
#include <filesystem>
#include <stdexcept>

#include "jimifight/animations.hpp"
#include "jimifight/assets.hpp"
#include "jimifight/core/fighter.hpp"

namespace jimi {

namespace fs = std::filesystem;

SpriteFighterView::SpriteFighterView(std::string styleId) : styleId_(std::move(styleId)) {
    fs::path folder = assetPath("cats/" + styleId_);
    std::error_code ec;
    if (fs::is_directory(folder, ec)) {
        std::vector<fs::path> files;
        for (const auto& entry : fs::directory_iterator(folder, ec)) {
            if (entry.is_regular_file() && entry.path().extension() == ".png") {
                files.push_back(entry.path());
            }
        }
        std::sort(files.begin(), files.end());
        for (const auto& p : files) {
            std::string stem = p.stem().string();
            auto [it, ok] = textures_.try_emplace(stem);
            if (it->second.loadFromFile(p.string())) {
                it->second.setSmooth(true);
                paths_[stem] = p.string();
                names_.insert(stem);
            } else {
                textures_.erase(it);
            }
        }
    }
    if (!textures_.count("idle")) {
        throw std::runtime_error("cat sprites missing in " + folder.string());
    }
}

const sf::Texture& SpriteFighterView::flashTexture(const std::string& pose, int strength) {
    auto key = std::make_pair(pose, strength);
    auto it = flash_.find(key);
    if (it != flash_.end()) return it->second;
    const sf::Texture& base = textures_.count(pose) ? textures_.at(pose) : textures_.at("idle");
    sf::Image img = base.copyToImage();
    sf::Vector2u sz = img.getSize();
    for (unsigned y = 0; y < sz.y; ++y) {
        for (unsigned x = 0; x < sz.x; ++x) {
            sf::Color c = img.getPixel(x, y);
            c.r = static_cast<sf::Uint8>(std::min(255, c.r + strength));
            c.g = static_cast<sf::Uint8>(std::min(255, c.g + strength));
            c.b = static_cast<sf::Uint8>(std::min(255, c.b + strength));
            img.setPixel(x, y, c);
        }
    }
    auto [jt, ok] = flash_.try_emplace(key);
    jt->second.loadFromImage(img);
    jt->second.setSmooth(true);
    return jt->second;
}

void SpriteFighterView::draw(sf::RenderTarget& target, const Fighter& fighter, int frame) {
    PoseSelection sel = selectPose(fighter, frame, names_);
    const std::string& pose = sel.pose;
    if (!textures_.count(pose)) {
        // 手动回退 idle
        sel.pose = "idle";
    }
    const sf::Texture* tex = nullptr;
    if (fighter.flash > 0) {
        int strength = fighter.flash > 4 ? 58 : 28;
        tex = &flashTexture(sel.pose, strength);
    } else {
        auto it = textures_.find(sel.pose);
        if (it == textures_.end()) it = textures_.find("idle");
        tex = &it->second;
    }
    sf::Sprite sprite(*tex);
    float px = static_cast<float>(fighter.rect.centerX() + sel.dx - ANCHOR_X);
    float py = static_cast<float>(fighter.rect.bottom() - ANCHOR_Y + sel.dy);
    bool flip = fighter.facing < 0;
    if (flip) {
        sprite.setScale(-1.f, 1.f);
        sprite.setPosition(px + static_cast<float>(tex->getSize().x), py);
    } else {
        sprite.setPosition(px, py);
    }
    target.draw(sprite);
}

} // namespace jimi
