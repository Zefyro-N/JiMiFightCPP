// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <array>
#include <string>
#include <unordered_map>

namespace jimi {

// 对局统计计数器（GDD 21.5 平衡测试）
class MatchStats {
public:
    void add(int side, const std::string& key, int amount = 1);
    int get(int side, const std::string& key) const;
    const std::unordered_map<std::string, int>& data(int side) const;

private:
    std::array<std::unordered_map<std::string, int>, 3> data_{}; // index 1/2
};

} // namespace jimi
