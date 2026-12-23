# 架构与工程规范（ARCHITECTURE）

## 1. 目录约定

项目采用 C++ 工程常见的 **`include/` 与 `src/` 分离 + 模块子目录镜像** 布局：

```
include/jimifight/          # 公共头文件（仅声明，目录结构镜像 src/）
├── config.hpp              # 全局数值常量（constexpr）
├── content.hpp             # 招式表 / 角色 / 键位方案 / 对局工厂
├── animations.hpp          # 动画表与纯函数选帧声明
├── assets.hpp              # 素材路径解析与必需素材清单
├── flow.hpp                # 场景接口与四个场景类
├── core/                   # 纯逻辑层：不依赖 SFML 图形（仅输入键码/事件类型）
│   ├── actions.hpp         # 9 个语义动作枚举
│   ├── geometry.hpp        # IntRect 值对象
│   ├── input.hpp           # FrameInput / ControlScheme / InputSource
│   ├── events.hpp          # 事件基类与各事件类型
│   ├── effects.hpp         # 特效数据（纯数据）
│   ├── stats.hpp           # 对局统计计数器
│   ├── skills.hpp          # MoveData / Skill / MeleeSkill / GroundSlamSkill
│   ├── fighter.hpp         # Fighter / FighterSpec
│   ├── states.hpp          # State 抽象基类 + 11 个状态类
│   └── match.hpp           # Match / FinalDuel
├── audio/audio.hpp         # AudioManager（SFML 音频）
├── views/                  # 视图层：只读 core 模型
│   ├── theme.hpp           # Palette 角色配色
│   ├── sprite_fighter.hpp  # SpriteFighterView 精灵帧加载/绘制
│   └── renderer.hpp        # Renderer / Fonts（场景、HUD、特效、粒子）
└── platform/winutil.hpp    # 平台适配（IME / DPI / 窗口焦点）

src/                        # 实现文件（与 include/jimifight 镜像）
├── main.cpp                # 程序入口：窗口、主循环、输入采集、场景切换
├── animations.cpp
├── assets.cpp
├── content.cpp
├── flow.cpp
├── audio/audio.cpp
├── core/{fighter,input,match,skills,states,stats}.cpp
├── platform/winutil.cpp
└── views/{renderer,sprite_fighter,theme}.cpp

tests/                      # C++ 单元测试（按模块拆分）
├── test_framework.hpp      # 轻量断言/统计/测试声明
├── test_helpers.hpp        # 输入构造与摆位辅助
├── test_main.cpp           # 测试入口
├── test_input_content.cpp
├── test_combat.cpp
├── test_skills.cpp
├── test_combo_duel.cpp
└── test_animations_audio_assets.cpp
```

**头文件引用规范**：项目内统一使用带命名空间的路径形式：
`#include "jimifight/core/fighter.hpp"`、`#include "jimifight/views/renderer.hpp"`。
不使用 `../` 相对路径；CMake 通过 `target_include_directories(jimi_core PUBLIC include)` 暴露头文件根目录。

## 2. 分层与依赖方向

```
main.cpp → flow (Scene) → content / core (Match)
   │            │
   │            ├→ views (Renderer / SpriteFighterView) ──只读──> core 模型 + assets
   │            └→ audio (AudioManager) ←── match.events ──事件通道
   └→ platform (winutil) / assets
```

- `core`：**不依赖 `views`**，不直接进行绘制；输入键码使用 SFML 的 `sf::Keyboard::Key` 仅作为按键编码常量。
- `views`：只读 `core` 模型，不修改对局状态；通过 `animations::selectPose()` 选帧。
- `content`：装配招式、角色、按键方案（数据与配置集中处，加/改内容优先改这里）。
- `flow`：场景状态机，连接 `core` 与 `views`；每个 `Scene` 子类实现 `update / draw / bgmName`。
- `audio`：独立事件消费者；通过 `match.events` 与场景 BGM 名驱动，不反向依赖 `core` 状态类。
- `platform`：Windows 专属逻辑集中在此；非 Windows 平台编译为空操作。

## 3. 面向对象设计要点

| 模式/原则 | 位置 | 说明 |
|---|---|---|
| 状态模式 | `core/states.*`, `Fighter::state` | `Fighter` 把每帧行为委托给当前 `State` 单例对象 |
| 策略/多态招式 | `core/skills.*` | `Skill` 抽象钩子；`GroundSlamSkill` 覆盖 `onFrame` 生成冲击波与震屏 |
| 观察者/事件通道 | `core/events.hpp`, `audio.*`, `views/renderer.*` | 事件只描述发生什么；音效/特效/统计分别消费 |
| 模板方法/数据驱动 | `content.cpp`, `animations.cpp` | `MoveData` 与动画表数据化；核心逻辑不认识具体招式 |
| 场景状态机 | `flow.*` | `Scene` 抽象基类 + 四个场景子类；通过多态更新/绘制/选曲 |
| 值对象/封装 | `IntRect`, `MoveData`, `FrameInput`, `Palette` | 数据行为封装、不可变/按值传递 |
| 单一职责/组合 | `Fighter`, `Match`, `Renderer` | 数值/状态/物理在 `Fighter`；对局协调在 `Match`；绘制在 `Renderer` |
| 接口抽象/依赖倒置 | `InputSource` | `KeyboardInputSource` 为键盘实现；未来 AI/回放实现同一接口 |

## 4. 代码规范

- 语言标准：C++17；命名空间统一 `jimi`；文件名小写下划线，类型 PascalCase，成员/方法 camelCase。
- 头文件全部 `#pragma once`；SPDX 许可证头（`MIT` + `Zefyro-N`）置于文件首行。
- 格式约定见 `.clang-format`（LLVM 基线、4 空格缩进、列宽 110、指针左对齐、include 分组排序）；
  编辑器基础约定见 `.editorconfig`；本项目源文件已按 `.clang-format` 统一格式化。
- 每个 `.cpp` 首个包含自己的公共头文件（`#include "jimifight/..."`），随后标准库、SFML、项目其他头文件。
- 数值不改写魔法数字：集中放在 `include/jimifight/config.hpp` 或 `content.cpp` 的 `MoveData`。
- 公共 API 头文件不暴露实现细节；内部辅助函数放入匿名命名空间，仅在模块内可见。
- 测试按模块拆分在 `tests/test_*.cpp`，使用轻量 `test_framework.hpp`（零外部测试依赖），由 CTest 统一运行。
