// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/animations.hpp"

#include <algorithm>
#include <cmath>
#include <optional>
#include <vector>

#include "jimifight/config.hpp"
#include "jimifight/core/fighter.hpp"
#include "jimifight/core/skills.hpp"

namespace jimi {

namespace {

const std::vector<std::string> IDLE_CYCLE = {"idle", "idle_b", "idle", "idle_c"};
const std::vector<std::string> WALK_FWD = {"walk_a", "walk_a_mid", "walk_b", "walk_b_mid"};
const std::vector<std::string> WALK_BACK = {"walk_b", "walk_b_mid", "walk_a", "walk_a_mid"};
constexpr int IDLE_HOLD = 20;
constexpr int WALK_HOLD = 4;

const std::vector<std::string> HEAVY_NO_B = {"heavy_windup", "heavy", "heavy_follow"};
const std::vector<std::string> FEINT_CYCLE = {"feint", "feint_b"};
const std::vector<std::string> HISS_CYCLE = {"hiss", "hiss_b"};
const std::vector<std::string> GUM_CYCLE = {"gum", "gum_b"};
const std::vector<std::string> BREAK_CYCLE = {"break", "break_b"};
const std::vector<std::string> ESCAPE_CYCLE = {"escape", "escape_b"};
const std::vector<std::string> DODGE_CYCLE = {"dodge", "dodge_b"};
const std::vector<std::string> DODGE_FALLBACK_CYCLE = {"escape", "escape_b"};
const std::vector<std::string> DUEL_SCRAMBLE_CYCLE = {"duel_a",      "duel_b", "duel_b",     "duel_a",
                                                      "claw_follow", "duel_b", "hit_light_b"};
const std::vector<std::string> DUEL_SCRAMBLE_FALLBACK = {"claw", "feint", "claw_follow", "heavy_b",
                                                         "hit_light_b"};

constexpr int HISS_HOLD = 5;
constexpr int GUM_HOLD = 7;
constexpr int BREAK_HOLD = 6;
constexpr int DODGE_HOLD = 3;
constexpr int DUEL_HOLD = 3;

std::string pick(const std::set<std::string>& avail, std::initializer_list<const char*> names) {
    for (const char* n : names) {
        if (avail.count(n)) return n;
    }
    return "idle";
}

std::vector<std::string> seq(const std::set<std::string>& avail, const std::vector<std::string>& names) {
    std::vector<std::string> out;
    for (const auto& n : names) {
        if (avail.count(n)) out.push_back(n);
    }
    if (out.empty()) out.push_back("idle");
    return out;
}

struct AttackTriple {
    std::string windup;
    std::string strike;
    std::string follow;
};

AttackTriple attackTriple(const std::set<std::string>& avail, const std::string& key) {
    if (key == "heavy") {
        std::string wind, strike, follow;
        if (avail.count("heavy_b")) {
            wind = "heavy";
            strike = "heavy_b";
            follow = "heavy_follow";
        } else {
            wind = "heavy_windup";
            strike = "heavy";
            follow = "heavy_follow";
        }
        return {
            pick(avail, {wind.c_str(), "heavy", "heavy_windup", "idle"}),
            pick(avail, {strike.c_str(), "heavy", "idle"}),
            pick(avail, {follow.c_str(), strike.c_str(), "idle"}),
        };
    }
    std::string wind = "claw_windup", strike = "claw", follow = "claw_follow";
    if (key == "slam") {
        wind = "slam_windup";
        strike = "slam";
        follow = "slam_follow";
    }
    return {
        pick(avail, {wind.c_str(), strike.c_str(), "idle"}),
        pick(avail, {strike.c_str(), "idle"}),
        pick(avail, {follow.c_str(), strike.c_str(), "idle"}),
    };
}

int attackBack(const std::string& key) {
    if (key == "heavy") return 7;
    if (key == "slam") return 4;
    return 5;
}

int attackLunge(const std::string& key) {
    if (key == "heavy") return 14;
    if (key == "slam") return 6;
    return 8;
}

} // namespace

PoseSelection selectPose(const Fighter& fighter, int frame, const std::set<std::string>& avail) {
    const std::string st = fighter.stateName();
    int af = fighter.animFrame;
    int facing = fighter.facing;
    int dx = 0;
    int dy = 0;

    // ── 待机 / 格挡 / 炸毛 / 移动 ──
    if (st == "neutral") {
        if (fighter.blocking) {
            if (fighter.blockFlash > 0) {
                return {pick(avail, {"guard_b", "guard", "idle"}), -facing * 2, 0};
            }
            return {pick(avail, {"guard", "idle"}), 0, 0};
        }
        if (fighter.puffed > 0) {
            dx = static_cast<int>(std::llround(std::sin(af * 0.9) * 1.3));
            return {pick(avail, {"puffed", "idle"}), dx, 0};
        }
        if (std::abs(fighter.vx) > 0.1) {
            auto s = seq(avail, (fighter.vx * facing > 0) ? WALK_FWD : WALK_BACK);
            std::string pose = s[(af / WALK_HOLD) % static_cast<int>(s.size())];
            int bob = static_cast<int>(std::llround(-1.6 * std::abs(std::sin(af * M_PI / 8.0))));
            return {pose, facing, bob};
        }
        auto s = seq(avail, IDLE_CYCLE);
        return {s[(af / IDLE_HOLD) % static_cast<int>(s.size())], 0, 0};
    }

    // ── 攻击：前摇蓄力 → 判定出击 → 后摇收势 ──
    if (st == "attack" && fighter.activeSkill) {
        const MoveData& data = fighter.activeSkill->data();
        const std::string& key = data.key;
        AttackTriple tri = attackTriple(avail, key);
        int back = attackBack(key);
        int lunge = attackLunge(key);
        int sf = fighter.skillFrame;
        int startup = std::max(1, fighter.activeStartup);
        int activeEnd = startup + std::max(0, data.active);
        int total = std::max(activeEnd + 1, fighter.activeTotal);
        if (sf < startup) {
            double p = std::min(1.0, sf / static_cast<double>(startup));
            dx = -facing * static_cast<int>(std::llround(back * p));
            if (key == "slam") dy = -static_cast<int>(std::llround(5 * p));
            return {tri.windup, dx, dy};
        }
        if (sf < activeEnd) {
            double p =
                std::min(1.0, std::max(0.0, (sf - startup) / static_cast<double>(std::max(1, data.active))));
            dx = facing * static_cast<int>(std::llround(lunge * (0.55 + 0.45 * std::sin(p * M_PI))));
            return {tri.strike, dx, 0};
        }
        double p = std::min(
            1.0, std::max(0.0, (sf - activeEnd) / static_cast<double>(std::max(1, total - activeEnd))));
        dx = facing * static_cast<int>(std::llround(lunge * 0.45 * std::pow(1.0 - p, 2)));
        return {tri.follow, dx, 0};
    }

    // ── 佯攻 / 哈气 / 口香糖 ──
    if (st == "feint") {
        std::string pose =
            fighter.feintRecovering ? pick(avail, {"feint_b", "feint"}) : pick(avail, {"feint"});
        dy = static_cast<int>(std::llround(std::sin(fighter.stateFrame * 1.1) * 1.2));
        return {pose, 0, dy};
    }
    if (st == "hiss") {
        auto s = seq(avail, HISS_CYCLE);
        return {s[(fighter.stateFrame / HISS_HOLD) % static_cast<int>(s.size())], 0, 0};
    }
    if (st == "gum") {
        auto s = seq(avail, GUM_CYCLE);
        return {s[(fighter.stateFrame / GUM_HOLD) % static_cast<int>(s.size())], 0, 0};
    }

    // ── 闪避 / 受击脱身 ──
    if (st == "dodge") {
        auto s = seq(avail, avail.count("dodge") ? DODGE_CYCLE : DODGE_FALLBACK_CYCLE);
        return {s[(fighter.stateFrame / DODGE_HOLD) % static_cast<int>(s.size())], -facing * 2, 0};
    }
    if (st == "escape") {
        auto s = seq(avail, ESCAPE_CYCLE);
        return {s[(fighter.stateFrame / DODGE_HOLD) % static_cast<int>(s.size())], -facing * 2, 0};
    }

    // ── 受击硬直 ──
    if (st == "hit") {
        bool heavy = fighter.puffed > 0 && avail.count("hit_heavy");
        std::string base = heavy ? "hit_heavy" : "hit_light";
        std::string rebound = base + "_b";
        std::string pose = (fighter.stateFrame >= 4 && avail.count(rebound))
                               ? pick(avail, {rebound.c_str()})
                               : pick(avail, {base.c_str(), "idle"});
        int back = heavy ? 4 : 2;
        int shift = std::max(0, static_cast<int>(std::llround(back - fighter.stateFrame * 0.6)));
        return {pose, -facing * shift, 0};
    }

    // ── 破防失衡 ──
    if (st == "break") {
        auto s = seq(avail, BREAK_CYCLE);
        dx = static_cast<int>(std::llround(std::sin(fighter.stateFrame * 0.42) * 2.5));
        return {s[(fighter.stateFrame / BREAK_HOLD) % static_cast<int>(s.size())], dx, 0};
    }

    // ── 倒地 ──
    if (st == "ko") {
        return {pick(avail, {"defeat", "break", "idle"}), 0, 0};
    }

    // ── 最终决斗：逼近 → 缠斗循环 → 收尾 ──
    if (st == "duel") {
        const std::string& overridePose = fighter.animOverride;
        if (!overridePose.empty()) {
            if (overridePose == "victory") {
                return {pick(avail, {"victory", "victory_b", "idle"}), 0,
                        -static_cast<int>(std::llround(std::abs(std::sin(frame * 0.35)) * 7))};
            }
            return {pick(avail, {overridePose.c_str(), "hit_heavy_b", "hit_heavy", "idle"}), -facing * 6, 0};
        }
        int t = fighter.stateFrame;
        if (t < config::DUEL_APPROACH_FRAMES) {
            double p = t / static_cast<double>(std::max(1, config::DUEL_APPROACH_FRAMES));
            std::string pose =
                p < 0.32 ? pick(avail, {"claw_windup", "idle"}) : pick(avail, {"claw", "heavy_b", "idle"});
            return {pose, facing * static_cast<int>(std::llround(4 + 7 * p)), 0};
        }
        if (t < config::DUEL_APPROACH_FRAMES + config::DUEL_SCRAMBLE_FRAMES) {
            int elapsed = t - config::DUEL_APPROACH_FRAMES;
            auto s = seq(avail, avail.count("duel_a") ? DUEL_SCRAMBLE_CYCLE : DUEL_SCRAMBLE_FALLBACK);
            std::string pose = s[(elapsed / DUEL_HOLD) % static_cast<int>(s.size())];
            dx = facing * static_cast<int>(std::llround(4 + std::sin(frame * 0.9 + fighter.side * 1.7) * 7));
            dy = static_cast<int>(std::llround(std::sin(frame * 0.7 + fighter.side) * 4));
            return {pose, dx, dy};
        }
        int elapsed = t - config::DUEL_APPROACH_FRAMES - config::DUEL_SCRAMBLE_FRAMES;
        double p = std::min(
            1.0, std::max(0.0, elapsed / static_cast<double>(std::max(1, config::DUEL_FINISH_FRAMES))));
        return {pick(avail, {"hit_heavy_b", "hit_heavy", "idle"}),
                -facing * static_cast<int>(std::llround(6 * (1.0 - p))), 0};
    }

    return {"idle", 0, 0};
}

} // namespace jimi
