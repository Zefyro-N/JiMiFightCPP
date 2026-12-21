// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "flow.hpp"

#include "content.hpp"
#include "views/renderer.hpp"

namespace jimi {

std::unique_ptr<Scene> TitleScene::update(const FrameInput& inp1, const FrameInput& inp2,
                                          bool confirm) {
    if (confirm || inp1.isPressed(Action::ATTACK) || inp2.isPressed(Action::ATTACK)) {
        return std::make_unique<SelectScene>();
    }
    return nullptr;
}

void TitleScene::draw(Renderer& renderer, sf::RenderTarget& target, int frame, bool, bool) {
    renderer.drawTitle(target, frame);
}

std::unique_ptr<Scene> SelectScene::update(const FrameInput& inp1, const FrameInput& inp2,
                                           bool confirm) {
    if (confirm) confirmed_[1] = confirmed_[2] = true;
    if (inp1.isPressed(Action::ATTACK)) confirmed_[1] = true;
    if (inp2.isPressed(Action::ATTACK)) confirmed_[2] = true;
    if (confirmed_[1] && confirmed_[2]) {
        return std::make_unique<BattleScene>(newMatch());
    }
    return nullptr;
}

void SelectScene::draw(Renderer& renderer, sf::RenderTarget& target, int frame, bool, bool) {
    renderer.drawSelect(target, confirmed_, frame);
}

std::unique_ptr<Scene> BattleScene::update(const FrameInput& inp1, const FrameInput& inp2,
                                           bool) {
    match->step(inp1, inp2);
    if (match->phase == "over") {
        return std::make_unique<ResultScene>(match);
    }
    return nullptr;
}

void BattleScene::draw(Renderer& renderer, sf::RenderTarget& target, int frame,
                       bool showHitboxes, bool focused) {
    renderer.drawBattle(target, *match, showHitboxes, focused);
}

std::unique_ptr<Scene> ResultScene::update(const FrameInput& inp1, const FrameInput& inp2,
                                           bool confirm) {
    frames += 1;
    if (frames > 20 &&
        (confirm || inp1.isPressed(Action::ATTACK) || inp2.isPressed(Action::ATTACK))) {
        return std::make_unique<BattleScene>(newMatch());
    }
    return nullptr;
}

void ResultScene::draw(Renderer& renderer, sf::RenderTarget& target, int frame, bool, bool focused) {
    (void)frame;
    renderer.drawResult(target, *match, focused);
}

} // namespace jimi
