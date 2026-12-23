// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include <set>

#include "jimifight/animations.hpp"
#include "jimifight/assets.hpp"
#include "jimifight/audio/audio.hpp"
#include "jimifight/content.hpp"
#include "jimifight/core/skills.hpp"

#include "test_framework.hpp"
#include "test_helpers.hpp"

namespace jimitest {

void testAnimationsAudioAssets() {
    auto m = newMatch();
    putFacing(*m, 20);
    std::set<std::string> avail = {"idle", "walk_a", "walk_b", "claw", "claw_windup", "claw_follow"};
    PoseSelection sel = selectPose(m->p1, 0, avail);
    CHECK_EQ(sel.pose, "idle");
    m->step(press({Action::ATTACK}), {});
    m->step({}, {});
    sel = selectPose(m->p1, m->frame, avail);
    CHECK_EQ(sel.pose, "claw_windup");

    // 音频映射
    CHECK_EQ(eventSoundName(SkillStarted(1, "claw")), "attack_claw");
    CHECK_EQ(eventSoundName(SkillStarted(1, "slam")), "attack_slam");
    CHECK_EQ(eventSoundName(HitLanded(1, 2, 6, true, 0, 0, "claw", 0)), "block");
    CHECK_EQ(eventSoundName(HitLanded(1, 2, 12, false, 0, 0, "heavy", 1)), "hit_heavy");
    CHECK_EQ(eventSoundName(HitLanded(1, 2, 6, false, 0, 0, "claw", 1)), "hit_light");
    CHECK_EQ(eventSoundName(HissStarted(1)), "hiss_start");
    CHECK_EQ(bgmTrackGain("title_bgm"), 1.0);
    CHECK_NEAR(bgmTrackGain("battle_bgm"), 0.20, 1e-9);
    CHECK_EQ(bgmTrackGain("duel_bgm"), 1.0);
    CHECK_EQ(resolveBgmName("duel_bgm", {"title_bgm"}), "title_bgm");
    CHECK_EQ(resolveBgmName("battle_bgm", {}), "");

    // 素材清单
    auto missing = missingRequiredAssets();
    CHECK_EQ(missing.size(), 0u);
    if (!missing.empty()) std::cerr << "first missing asset: " << missing[0] << "\n";
    auto audio = audioFilesPresent();
    CHECK(audio.size() >= 13u);
}

} // namespace jimitest
