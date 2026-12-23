// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <cmath>
#include <iostream>

// 轻量单元测试框架：无需额外第三方依赖（课程/离线环境直接运行）
namespace jimitest {

inline int passed = 0;
inline int failed = 0;

void testInputAndContent();
void testMovementAndAttacks();
void testGuardAndDodge();
void testFeintHissGum();
void testInputBufferAndCancel();
void testComboAndDuel();
void testAnimationsAudioAssets();

} // namespace jimitest

#define CHECK(cond)                                                                                          \
    do {                                                                                                     \
        if (cond) {                                                                                          \
            ++jimitest::passed;                                                                              \
        } else {                                                                                             \
            ++jimitest::failed;                                                                              \
            std::cerr << "FAIL " << __FILE__ << ":" << __LINE__ << ": " #cond << "\n";                       \
        }                                                                                                    \
    } while (0)

#define CHECK_NEAR(a, b, eps) CHECK(std::abs((a) - (b)) <= (eps))
#define CHECK_EQ(a, b) CHECK((a) == (b))
