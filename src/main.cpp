// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include <iostream>
#include <memory>
#include <string>
#include <unordered_set>

#include <SFML/Graphics.hpp>
#include <SFML/Window/Keyboard.hpp>

#include "jimifight/assets.hpp"
#include "jimifight/audio/audio.hpp"
#include "jimifight/config.hpp"
#include "jimifight/content.hpp"
#include "jimifight/flow.hpp"
#include "jimifight/platform/winutil.hpp"
#include "jimifight/views/renderer.hpp"

namespace {

sf::String toSf(const std::string& s) {
    return sf::String::fromUtf8(s.begin(), s.end());
}

void printAssetReport() {
    auto missing = jimi::missingRequiredAssets();
    auto audio = jimi::audioFilesPresent();
    std::cout << "required images: " << jimi::requiredFiles().size() << ", missing: " << missing.size()
              << "\n";
    for (const auto& m : missing)
        std::cout << "  [MISSING] " << m << "\n";
    std::cout << "audio files present: " << audio.size() << "\n";
}

} // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::string(argv[1]) == "--check-assets") {
        jimi::attachParentConsole();
        printAssetReport();
        return jimi::missingRequiredAssets().empty() ? 0 : 1;
    }

    jimi::enableDpiAwareness();
    sf::RenderWindow window(sf::VideoMode(jimi::config::SCREEN_W, jimi::config::SCREEN_H),
                            toSf(jimi::config::TITLE), sf::Style::Titlebar | sf::Style::Close);
    window.setFramerateLimit(jimi::config::FPS);
    window.setKeyRepeatEnabled(false);
    {
        sf::Image icon;
        if (icon.loadFromFile(jimi::assetPath("backgrounds/head_p2.png").string())) {
            window.setIcon(icon.getSize().x, icon.getSize().y, icon.getPixelsPtr());
        }
    }

#ifdef _WIN32
    void* hwnd = static_cast<void*>(window.getSystemHandle());
#else
    void* hwnd = nullptr;
#endif
    jimi::disableIme(hwnd);

    jimi::ControlScheme scheme1 = jimi::makeP1Scheme();
    jimi::ControlScheme scheme2 = jimi::makeP2Scheme();
    jimi::Renderer renderer(jimi::buildPlayerHints(scheme1), jimi::buildPlayerHints(scheme2));
    jimi::KeyboardInputSource source1(scheme1);
    jimi::KeyboardInputSource source2(scheme2);
    jimi::AudioManager audio;
    std::unique_ptr<jimi::Scene> scene = std::make_unique<jimi::TitleScene>();
    audio.setBgm(scene->bgmName(), 0);

    bool showHitboxes = false;
    bool running = true;
    int frameIndex = 0;
    std::unordered_set<int> heldKeys;

    while (running && window.isOpen()) {
        std::unordered_set<int> pressedKeys;
        std::unordered_set<int> releasedKeys;
        sf::Event event{};
        while (window.pollEvent(event)) {
            if (event.type == sf::Event::Closed) {
                running = false;
            } else if (event.type == sf::Event::LostFocus) {
                heldKeys.clear();
            } else if (event.type == sf::Event::KeyPressed) {
                int code = static_cast<int>(event.key.code);
                if (code < 0) continue;
                pressedKeys.insert(code);
                heldKeys.insert(code);
                if (code == static_cast<int>(sf::Keyboard::Escape))
                    running = false;
                else if (code == static_cast<int>(sf::Keyboard::F1))
                    showHitboxes = !showHitboxes;
            } else if (event.type == sf::Event::KeyReleased) {
                int code = static_cast<int>(event.key.code);
                if (code < 0) continue;
                releasedKeys.insert(code);
                heldKeys.erase(code);
            }
        }

        jimi::FrameInput inp1 = source1.poll(heldKeys, pressedKeys, releasedKeys);
        jimi::FrameInput inp2 = source2.poll(heldKeys, pressedKeys, releasedKeys);
        bool confirm = pressedKeys.count(static_cast<int>(sf::Keyboard::Enter)) ||
                       pressedKeys.count(static_cast<int>(sf::Keyboard::Space)) ||
                       pressedKeys.count(static_cast<int>(sf::Keyboard::R));

        auto next = scene->update(inp1, inp2, confirm);
        if (auto* battle = dynamic_cast<jimi::BattleScene*>(scene.get())) {
            audio.update(battle->match->events);
        }
        if (next) scene = std::move(next);
        audio.setBgm(scene->bgmName());

        bool focused = window.hasFocus();
        scene->draw(renderer, window, frameIndex, showHitboxes, focused);
        window.display();
        if (frameIndex == 2 && !focused) jimi::focusWindow(hwnd);
        frameIndex += 1;
    }
    return 0;
}
