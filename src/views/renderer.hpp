// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include <SFML/Graphics.hpp>

#include "../content.hpp"
#include "../core/effects.hpp"
#include "../core/match.hpp"

namespace jimi {

class SpriteFighterView;

// 界面字体（启动时匹配系统中文字体；找不到时静默）
class Fonts {
public:
    Fonts();
    const sf::Font& font(bool bold) const { return bold ? boldFont_ : normalFont_; }
    bool ok() const { return normalOk_; }

private:
    sf::Font normalFont_;
    sf::Font boldFont_;
    bool normalOk_ = false;
    bool boldOk_ = false;
};

// Renderer：只读 core 模型；负责标题/选角/战斗/结算画面与粒子特效
class Renderer {
public:
    Renderer(PlayerHints h1, PlayerHints h2);
    ~Renderer();

    void drawTitle(sf::RenderTarget& target, int frame);
    void drawSelect(sf::RenderTarget& target, const std::array<bool, 3>& confirmed, int frame);
    void drawBattle(sf::RenderTarget& target, Match& match, bool showHitboxes = false,
                    bool focused = true);
    void drawResult(sf::RenderTarget& target, Match& match, bool focused = true);

private:
    struct FurParticle {
        double x = 0, y = 0, vx = 0, vy = 0, rot = 0, vr = 0;
        int life = 0, maxLife = 1, size = 8;
        sf::Color color;
        bool landed = false;
        double groundY = 0;
    };
    struct Meme {
        double x = 0, y = 0;
        std::string text;
        int life = 46, duration = 46;
    };

    void updateViewFx(const Match& match);
    void spawnFur(const Fighter& fighter, int count);
    void spawnFurDuel(const Match& match, int count, int side = 0);
    void spawnMeme(double x, double y);

    void drawShadow(sf::RenderTarget& target, const Fighter& f);
    void drawEffects(sf::RenderTarget& target, const Match& match);
    void drawEffect(sf::RenderTarget& target, const Effect& e);
    void drawFur(sf::RenderTarget& target);
    void drawMemes(sf::RenderTarget& target);
    void drawDuelBackdrop(sf::RenderTarget& target, const Match& match);
    void drawDebugBoxes(sf::RenderTarget& target, const Match& match);
    void drawHud(sf::RenderTarget& target, const Match& match);
    void drawPlayerPanel(sf::RenderTarget& target, const Match& match, const Fighter& f,
                         bool left, const PlayerHints& hint);
    void drawCenterInfo(sf::RenderTarget& target, const Match& match);
    void drawHints(sf::RenderTarget& target);
    void drawFocusBanner(sf::RenderTarget& target);
    void drawSpriteOrFallback(sf::RenderTarget& target, const Fighter& f, int frame);

    void veil(sf::RenderTarget& target, sf::Color color);
    void centeredText(sf::RenderTarget& target, const std::string& text, unsigned size,
                      float y, sf::Color color, float centerX = 640.f, bool bold = true,
                      bool shadow = false);
    void drawTextLeft(sf::RenderTarget& target, const std::string& text, unsigned size,
                      float x, float y, sf::Color color, bool bold = false, bool shadow = false);
    void drawResultText(sf::RenderTarget& target, const std::string& text, unsigned size,
                        float x, float y, sf::Color color, bool bold, bool shadow);
    bool loadTexture(sf::Texture& tex, const std::string& rel);
    const sf::Texture* portrait(const std::string& style);

    Fonts fonts_;
    PlayerHints hints_[2];
    sf::Texture background_;
    bool hasBackground_ = false;
    sf::Texture portraits_[2];
    bool hasPortrait_[2] = {false, false};
    sf::Texture heads_[2];
    bool hasHead_[2] = {false, false};
    sf::Texture fx_[4];
    bool hasFx_[4] = {false, false, false, false};
    std::unique_ptr<SpriteFighterView> views_[2];

    std::mt19937 rng_{20261217};
    std::vector<FurParticle> fur_;
    std::vector<Meme> memes_;
    double heat_ = 0.0;
    int fxFrame_ = -1;
};

} // namespace jimi
