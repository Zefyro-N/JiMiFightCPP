// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/audio/audio.hpp"

#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <vector>

#include "jimifight/assets.hpp"
#include "jimifight/core/events.hpp"

namespace jimi {

namespace fs = std::filesystem;

static const std::set<std::string> BGM_NAMES = {"title_bgm", "battle_bgm", "duel_bgm"};

double bgmTrackGain(const std::string& name) {
    if (name == "title_bgm") return 1.0;
    if (name == "battle_bgm") return 0.20;
    if (name == "duel_bgm") return 1.0;
    return 1.0;
}

std::string resolveBgmName(const std::string& name, const std::set<std::string>& available) {
    if (name.empty()) return "";
    if (available.count(name)) return name;
    if (name == "duel_bgm") {
        if (available.count("battle_bgm")) return "battle_bgm";
        if (available.count("title_bgm")) return "title_bgm";
    } else if (name == "battle_bgm") {
        if (available.count("title_bgm")) return "title_bgm";
    }
    return "";
}

std::string eventSoundName(const GameEvent& ev) {
    if (auto* e = dynamic_cast<const SkillStarted*>(&ev)) {
        if (e->skill == "claw") return "attack_claw";
        if (e->skill == "heavy") return "attack_heavy";
        if (e->skill == "slam") return "attack_slam";
        return "";
    }
    if (dynamic_cast<const GuardStarted*>(&ev)) return "guard_start";
    if (dynamic_cast<const GuardBroken*>(&ev)) return "guard_break";
    if (dynamic_cast<const Dodged*>(&ev)) return "dodge";
    if (dynamic_cast<const Escaped*>(&ev)) return "escape";
    if (dynamic_cast<const FeintStarted*>(&ev)) return "feint_start";
    if (dynamic_cast<const FeintSuccess*>(&ev)) return "feint_success";
    if (dynamic_cast<const HissStarted*>(&ev)) return "hiss_start";
    if (dynamic_cast<const HissFinished*>(&ev)) return "hiss_finish";
    if (dynamic_cast<const GumStarted*>(&ev)) return "gum_start";
    if (dynamic_cast<const GumFinished*>(&ev)) return "gum_finish";
    if (auto* e = dynamic_cast<const HitLanded*>(&ev)) {
        if (e->blocked) return "block";
        if (e->skill == "heavy" || e->skill == "slam" || e->combo >= 2) return "hit_heavy";
        return "hit_light";
    }
    if (dynamic_cast<const KoOccurred*>(&ev)) return "ko";
    if (dynamic_cast<const FinalDuelStarted*>(&ev)) return "duel_start";
    if (dynamic_cast<const DuelTap*>(&ev)) return "duel_tap";
    if (dynamic_cast<const MatchEnded*>(&ev)) return "match_end";
    return "";
}

AudioManager::AudioManager(bool enabled, double volume, double bgmVolume)
    : enabled_(enabled), volume_(volume), bgmVolume_(bgmVolume) {
    if (const char* m = std::getenv("JIMIFIGHT_MUTE")) {
        std::string v(m);
        std::transform(v.begin(), v.end(), v.begin(), ::tolower);
        if (v == "1" || v == "true" || v == "yes") enabled_ = false;
    }
    if (!enabled_) return;
    loadSounds();
    scanBgm();
}

AudioManager::~AudioManager() {
    if (music_) music_->stop();
}

void AudioManager::loadSounds() {
    fs::path folder = assetPath("audio");
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return;
    for (const char* ext : {".wav", ".ogg"}) { // 后写 .ogg 优先
        for (const auto& entry : fs::directory_iterator(folder, ec)) {
            if (!entry.is_regular_file()) continue;
            if (entry.path().extension().string() != ext) continue;
            std::string stem = entry.path().stem().string();
            if (BGM_NAMES.count(stem)) continue;
            sf::SoundBuffer buf;
            if (!buf.loadFromFile(entry.path().string())) continue;
            buffers_[stem] = std::move(buf);
            auto snd = std::make_unique<sf::Sound>();
            snd->setBuffer(buffers_[stem]);
            snd->setVolume(static_cast<float>(100.0 * volume_));
            sounds_[stem] = std::move(snd);
        }
    }
}

void AudioManager::scanBgm() {
    fs::path folder = assetPath("audio");
    std::error_code ec;
    if (!fs::is_directory(folder, ec)) return;
    for (const char* ext : {".wav", ".ogg"}) { // 后写 .ogg 优先
        for (const auto& entry : fs::directory_iterator(folder, ec)) {
            if (!entry.is_regular_file()) continue;
            if (entry.path().extension().string() != ext) continue;
            std::string stem = entry.path().stem().string();
            if (BGM_NAMES.count(stem)) bgmPaths_[stem] = entry.path().string();
        }
    }
}

std::vector<std::string> AudioManager::availableNames() const {
    std::vector<std::string> names;
    for (const auto& [k, v] : sounds_)
        names.push_back(k);
    std::sort(names.begin(), names.end());
    return names;
}

std::vector<std::string> AudioManager::bgmAvailableNames() const {
    std::vector<std::string> names;
    for (const auto& [k, v] : bgmPaths_)
        names.push_back(k);
    std::sort(names.begin(), names.end());
    return names;
}

bool AudioManager::play(const std::string& name) {
    if (!enabled_) return false;
    auto it = sounds_.find(name);
    if (it == sounds_.end()) {
        missingPlayed_.insert(name);
        return false;
    }
    it->second->play();
    return true;
}

bool AudioManager::setBgm(const std::string& name, int fadeMs) {
    (void)fadeMs;
    if (!enabled_) return false;
    std::set<std::string> avail;
    for (const auto& [k, v] : bgmPaths_)
        avail.insert(k);
    std::string target = resolveBgmName(name, avail);
    if (target == bgmName_) return !target.empty();
    if (target.empty()) {
        stopBgm();
        return false;
    }
    auto it = bgmPaths_.find(target);
    if (it == bgmPaths_.end()) {
        stopBgm();
        return false;
    }
    if (!music_) music_ = std::make_unique<sf::Music>();
    music_->stop();
    if (!music_->openFromFile(it->second)) {
        bgmName_.clear();
        return false;
    }
    music_->setLoop(true);
    music_->setVolume(static_cast<float>(100.0 * bgmVolume_ * bgmTrackGain(target)));
    music_->play();
    bgmName_ = target;
    return true;
}

void AudioManager::stopBgm() {
    if (music_) music_->stop();
    bgmName_.clear();
}

void AudioManager::update(const EventList& events) {
    if (!enabled_) return;
    for (const auto& ev : events) {
        if (!ev) continue;
        std::string name = eventSoundName(*ev);
        if (!name.empty()) play(name);
    }
}

} // namespace jimi
