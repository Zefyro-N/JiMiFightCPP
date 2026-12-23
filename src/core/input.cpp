// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/core/input.hpp"

namespace jimi {

const std::vector<int>& ControlScheme::keysFor(Action action) const {
    static const std::vector<int> empty;
    auto it = bindings.find(action);
    return it == bindings.end() ? empty : it->second;
}

int ControlScheme::primaryKey(Action action) const {
    const auto& keys = keysFor(action);
    return keys.empty() ? -1 : keys.front();
}

FrameInput ControlScheme::map(const std::unordered_set<int>& heldKeys,
                              const std::unordered_set<int>& pressedKeys,
                              const std::unordered_set<int>& releasedKeys) const {
    FrameInput inp;
    for (const auto& [action, keys] : bindings) {
        for (int k : keys) {
            if (heldKeys.count(k)) inp.held |= actionBit(action);
            if (pressedKeys.count(k)) inp.pressed |= actionBit(action);
            if (releasedKeys.count(k)) inp.released |= actionBit(action);
        }
    }
    return inp;
}

FrameInput KeyboardInputSource::poll(const std::unordered_set<int>& heldKeys,
                                     const std::unordered_set<int>& pressedKeys,
                                     const std::unordered_set<int>& releasedKeys) {
    return scheme_.map(heldKeys, pressedKeys, releasedKeys);
}

} // namespace jimi
