// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/core/stats.hpp"

namespace jimi {

void MatchStats::add(int side, const std::string& key, int amount) {
    if (side >= 1 && side <= 2) data_[side][key] += amount;
}

int MatchStats::get(int side, const std::string& key) const {
    if (side < 1 || side > 2) return 0;
    auto it = data_[side].find(key);
    return it == data_[side].end() ? 0 : it->second;
}

const std::unordered_map<std::string, int>& MatchStats::data(int side) const {
    static const std::unordered_map<std::string, int> empty;
    if (side < 1 || side > 2) return empty;
    return data_[side];
}

} // namespace jimi
