// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <cstdint>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "actions.hpp"

namespace jimi {

// 一帧内某玩家的输入快照（pressed/released=边沿，held=持续按住）
struct FrameInput {
    std::uint16_t pressed = 0;
    std::uint16_t released = 0;
    std::uint16_t held = 0;

    bool isPressed(Action a) const { return (pressed & actionBit(a)) != 0; }
    bool isReleased(Action a) const { return (released & actionBit(a)) != 0; }
    bool isHeld(Action a) const { return (held & actionBit(a)) != 0; }
};

// 一名玩家的按键方案：动作 -> 可接受的键码列表（第一项为主键）
class ControlScheme {
public:
    std::string name;
    std::unordered_map<Action, std::vector<int>> bindings;

    const std::vector<int>& keysFor(Action action) const;
    int primaryKey(Action action) const; // 无绑定返回 -1
    FrameInput map(const std::unordered_set<int>& heldKeys,
                   const std::unordered_set<int>& pressedKeys,
                   const std::unordered_set<int>& releasedKeys) const;
};

// 每帧产出一个 FrameInput 的输入源接口（键盘 / 未来 AI / 录像回放）
class InputSource {
public:
    virtual ~InputSource() = default;
    virtual FrameInput poll(const std::unordered_set<int>& heldKeys,
                            const std::unordered_set<int>& pressedKeys,
                            const std::unordered_set<int>& releasedKeys) = 0;
};

class KeyboardInputSource : public InputSource {
public:
    explicit KeyboardInputSource(ControlScheme scheme) : scheme_(std::move(scheme)) {}

    FrameInput poll(const std::unordered_set<int>& heldKeys,
                    const std::unordered_set<int>& pressedKeys,
                    const std::unordered_set<int>& releasedKeys) override;

private:
    ControlScheme scheme_;
};

} // namespace jimi
