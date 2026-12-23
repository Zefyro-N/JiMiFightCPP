// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

namespace jimi::config {

// ── 窗口 ──────────────────────────────────────────────
inline constexpr int SCREEN_W = 1280;
inline constexpr int SCREEN_H = 720;
inline constexpr int FPS = 60;
inline constexpr const char* TITLE = "基米斗 · Kimi Clash";

// ── 场地 ──────────────────────────────────────────────
inline constexpr int FLOOR_Y = 600;
inline constexpr int ARENA_LEFT = 36;
inline constexpr int ARENA_RIGHT = SCREEN_W - 36;
inline constexpr int START_X = 300;
inline constexpr int FIGHTER_W = 96;
inline constexpr int FIGHTER_H = 126;

// ── 移动 ──────────────────────────────────────────────
inline constexpr double FORWARD_SPEED = 4.2;
inline constexpr double BACKWARD_SPEED = 3.2;

// ── 资源 ──────────────────────────────────────────────
inline constexpr double MAX_ENERGY = 100.0;
inline constexpr double START_ENERGY = 100.0;
inline constexpr double ENERGY_REGEN = 4.0 / FPS;

// ── 格挡与破防 ────────────────────────────────────────
inline constexpr double GUARD_DAMAGE_TAKEN = 0.30;
inline constexpr double GUARD_ENERGY_DRAIN = 5.0 / FPS;
inline constexpr int BREAK_FRAMES = 48;

// ── 闪避 ──────────────────────────────────────────────
inline constexpr int DODGE_COST = 18;
inline constexpr int DODGE_FRAMES = 15;
inline constexpr double DODGE_SPEED = 16.0;
inline constexpr int DODGE_INVULN_FRAMES = 10;
inline constexpr int DODGE_COOLDOWN = 18;

// ── 受击脱身 ──────────────────────────────────────────
inline constexpr int ESCAPE_COST = 30;
inline constexpr int ESCAPE_FRAMES = 18;
inline constexpr double ESCAPE_SPEED = 20.0;
inline constexpr int ESCAPE_INVULN_FRAMES = 13;
inline constexpr int ESCAPE_COOLDOWN = 60;

// ── 佯攻 ──────────────────────────────────────────────
inline constexpr int FEINT_MAX_FRAMES = 48;
inline constexpr int FEINT_RECOVERY_FRAMES = 10;
inline constexpr int FEINT_BUFF_FRAMES = 120;
inline constexpr double FEINT_BUFF_STARTUP_MULT = 0.5;

// ── 输入缓冲与连招 ────────────────────────────────────
inline constexpr int INPUT_BUFFER_FRAMES = 8;
inline constexpr int HIT_CANCEL_FRAMES = 4;
inline constexpr int UP_HISS_HOLD_FRAMES = 6;

// ── 哈气 / 嚼口香糖 ───────────────────────────────────
inline constexpr int HISS_FRAMES = 48;
inline constexpr int HISS_ENERGY_GAIN = 18;
inline constexpr int GUM_FRAMES = 90;
inline constexpr int GUM_HP_GAIN = 12;
inline constexpr int GUM_ENERGY_GAIN = 15;
inline constexpr int GUM_COOLDOWN = 600;

// ── 受击硬直与连击 ────────────────────────────────────
inline constexpr double HITSTUN_SLIDE_DECAY = 0.86;
inline constexpr double COMBO_HITSTUN_DECAY = 0.85;
inline constexpr int COMBO_PROTECT_HITS = 4;
inline constexpr double COMBO_PROTECT_DECAY = 0.55;
inline constexpr int COMBO_HITSTUN_FLOOR = 6;

// ── 对局阶段 / 最终决斗 ───────────────────────────────
inline constexpr int BATTLE_FRAMES = 60 * FPS;
inline constexpr int DUEL_OPEN_FRAMES = 10 * FPS;
inline constexpr int DUEL_HP_GAP = 15;
inline constexpr int DUEL_APPROACH_FRAMES = 30;
inline constexpr int DUEL_SCRAMBLE_FRAMES = 4 * FPS;
inline constexpr int DUEL_FINISH_FRAMES = 45;
inline constexpr int DUEL_TAP_DAMAGE = 1;
inline constexpr int DUEL_HUG_OFFSET = 34;

inline constexpr bool MEMES_ENABLED = true;

} // namespace jimi::config
