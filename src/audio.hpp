// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

#include <SFML/Audio.hpp>

#include "core/events.hpp"

namespace jimi {

inline constexpr double DEFAULT_VOLUME = 0.75;
inline constexpr double DEFAULT_BGM_VOLUME = 0.55;

// 分曲目 BGM 增益：首页与最终决斗保持原始音量；战斗 BGM 降到 20%
double bgmTrackGain(const std::string& name);

// 缺失目标 BGM 时的回退链
std::string resolveBgmName(const std::string& name, const std::set<std::string>& available);

// 事件 -> 音效名映射（对应 Python audio.event_sound_name）
std::string eventSoundName(const GameEvent& ev);

// 音频管理：SFX 订阅 match.events；BGM 按场景循环切换（缺失/无声卡静默）
class AudioManager {
public:
    AudioManager(bool enabled = true, double volume = DEFAULT_VOLUME,
                 double bgmVolume = DEFAULT_BGM_VOLUME);
    ~AudioManager();

    bool play(const std::string& name);
    bool setBgm(const std::string& name, int fadeMs = 350);
    void stopBgm();
    void update(const EventList& events);

    bool isEnabled() const { return enabled_; }
    const std::string& bgmName() const { return bgmName_; }
    std::vector<std::string> availableNames() const;
    std::vector<std::string> bgmAvailableNames() const;
    const std::set<std::string>& missingPlayed() const { return missingPlayed_; }

private:
    void loadSounds();
    void scanBgm();

    bool enabled_ = true;
    double volume_ = DEFAULT_VOLUME;
    double bgmVolume_ = DEFAULT_BGM_VOLUME;
    std::unordered_map<std::string, sf::SoundBuffer> buffers_;
    std::unordered_map<std::string, std::unique_ptr<sf::Sound>> sounds_;
    std::unordered_map<std::string, std::string> bgmPaths_;
    std::unique_ptr<sf::Music> music_;
    std::string bgmName_;
    std::set<std::string> missingPlayed_;
};

} // namespace jimi
