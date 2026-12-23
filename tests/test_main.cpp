// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include <iostream>

#include "test_framework.hpp"

int main() {
    using namespace jimitest;
    testInputAndContent();
    testMovementAndAttacks();
    testGuardAndDodge();
    testFeintHissGum();
    testInputBufferAndCancel();
    testComboAndDuel();
    testAnimationsAudioAssets();
    std::cout << "C++ tests: " << passed << " passed, " << failed << " failed\n";
    return failed == 0 ? 0 : 1;
}
