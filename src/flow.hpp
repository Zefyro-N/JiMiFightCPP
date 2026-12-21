// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <memory>
#include <string>

#include <SFML/Graphics.hpp>

#include "core/input.hpp"
#include "core/match.hpp"

namespace jimi {

class Renderer;

// 场景接口：标题 → 选角 → 战斗（含最终决斗）→ 结算 → 重开
class Scene {
public:
    virtual ~Scene() = default;
    virtual std::unique_ptr<Scene> update(const FrameInput& inp1, const FrameInput& inp2,
                                          bool confirm) = 0;
    virtual void draw(Renderer& renderer, sf::RenderTarget& target, int frame,
                      bool showHitboxes = false, bool focused = true) = 0;
    virtual std::string bgmName() const = 0;
};

class TitleScene : public Scene {
public:
    std::unique_ptr<Scene> update(const FrameInput& inp1, const FrameInput& inp2,
                                  bool confirm) override;
    void draw(Renderer& renderer, sf::RenderTarget& target, int frame,
              bool showHitboxes = false, bool focused = true) override;
    std::string bgmName() const override { return "title_bgm"; }
};

class SelectScene : public Scene {
public:
    std::unique_ptr<Scene> update(const FrameInput& inp1, const FrameInput& inp2,
                                  bool confirm) override;
    void draw(Renderer& renderer, sf::RenderTarget& target, int frame,
              bool showHitboxes = false, bool focused = true) override;
    std::string bgmName() const override { return "title_bgm"; }

private:
    std::array<bool, 3> confirmed_{false, false, false};
};

class BattleScene : public Scene {
public:
    explicit BattleScene(std::shared_ptr<Match> match) : match(std::move(match)) {}
    std::unique_ptr<Scene> update(const FrameInput& inp1, const FrameInput& inp2,
                                  bool confirm) override;
    void draw(Renderer& renderer, sf::RenderTarget& target, int frame,
              bool showHitboxes = false, bool focused = true) override;
    std::string bgmName() const override {
        return match->duel ? "duel_bgm" : "battle_bgm";
    }

    std::shared_ptr<Match> match;
};

class ResultScene : public Scene {
public:
    explicit ResultScene(std::shared_ptr<Match> match) : match(std::move(match)) {}
    std::unique_ptr<Scene> update(const FrameInput& inp1, const FrameInput& inp2,
                                  bool confirm) override;
    void draw(Renderer& renderer, sf::RenderTarget& target, int frame,
              bool showHitboxes = false, bool focused = true) override;
    std::string bgmName() const override { return "title_bgm"; }

    std::shared_ptr<Match> match;
    int frames = 0;
};

} // namespace jimi
