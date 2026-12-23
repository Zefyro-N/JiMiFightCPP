// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <initializer_list>

#include "jimifight/config.hpp"
#include "jimifight/core/events.hpp"
#include "jimifight/core/input.hpp"
#include "jimifight/core/match.hpp"

namespace jimitest {

using namespace jimi;

inline FrameInput press(std::initializer_list<Action> actions) {
    FrameInput f;
    for (Action a : actions)
        f.pressed |= actionBit(a);
    return f;
}

inline FrameInput release(std::initializer_list<Action> actions) {
    FrameInput f;
    for (Action a : actions)
        f.released |= actionBit(a);
    return f;
}

inline FrameInput hold(std::initializer_list<Action> actions) {
    FrameInput f;
    for (Action a : actions)
        f.held |= actionBit(a);
    return f;
}

inline void stepIdle(Match& m, int frames = 1, FrameInput i1 = {}, FrameInput i2 = {}) {
    for (int i = 0; i < frames; ++i)
        m.step(i1, i2);
}

inline void putFacing(Match& m, int gap = 20) {
    m.p1.facing = 1;
    m.p2.facing = -1;
    m.p1.place(config::ARENA_LEFT + 220);
    m.p2.place(m.p1.x + config::FIGHTER_W + gap);
}

template <class T> inline int countEvents(const EventList& events) {
    int n = 0;
    for (const auto& e : events) {
        if (dynamic_cast<const T*>(e.get())) ++n;
    }
    return n;
}

} // namespace jimitest
