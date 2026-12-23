// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

namespace jimi {

// 与 pygame.Rect 对齐的整数矩形（左上角 x,y，宽高）
struct IntRect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;

    int right() const { return x + w; }
    int bottom() const { return y + h; }
    int centerX() const { return x + w / 2; }
    int centerY() const { return y + h / 2; }

    bool collides(const IntRect& o) const {
        return x < o.right() && right() > o.x && y < o.bottom() && bottom() > o.y;
    }
};

} // namespace jimi
