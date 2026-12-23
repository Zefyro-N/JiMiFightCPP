# 基米斗 · Kimi Clash（C++ 版）

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white)
![SFML](https://img.shields.io/badge/SFML-2.6.1-8CC445)
![CMake](https://img.shields.io/badge/CMake-%E2%89%A53.20-064F8C?logo=cmake&logoColor=white)
![Visual Studio](https://img.shields.io/badge/Visual%20Studio-2026-5C2D91?logo=visualstudio&logoColor=white)
![License](https://img.shields.io/badge/License-MIT-green)

> 本地离线、同屏双人的 2D 轻竞技格斗游戏 **《基米斗 Kimi Clash》C++17 + SFML 2.6.1 实现**。
>
> 本项目是面向对象编程课程设计版本，源自同作者的 Python（pygame-ce）版《基米斗》，
> 与其共享同一套 GDD 规则、数值、角色/背景/音频素材与操作方案；本仓库为**独立可构建、可运行**的 C++ 工程。

## 游戏预览

<table>
  <tr>
    <td align="center"><img src="docs/screenshots/01-title.jpg" alt="标题页" width="100%"/><br/>标题页</td>
    <td align="center"><img src="docs/screenshots/02-select.jpg" alt="选角确认" width="100%"/><br/>选角确认</td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screenshots/03-battle.jpg" alt="战斗画面" width="100%"/><br/>公园战斗</td>
    <td align="center"><img src="docs/screenshots/05-slam.jpg" alt="撼地掌" width="100%"/><br/>撼地掌与特效</td>
  </tr>
</table>

## 功能特性

- **纯本地同屏双人**：无需联网、账号或 AI 对手；两名玩家共用一块键盘。
- **完整 GDD 核心机制**：
  - 爪击 / 重击 / 撼地掌（含能量消耗、格挡压力、冲击波与震屏）
  - 格挡（70% 减伤、持续耗能、能量归零破防失衡）
  - 带方向闪避（前冲/后撤同参数、前 10 帧无敌、冷却）、受击脱身（30 能量、短暂无敌）
  - 佯攻（下方向+攻击触发；对手提前格挡/闪避时获得下一次攻击前摇 -50% 收益）
  - 哈气（+18 能量）、嚼口香糖（+12 HP / +15 能量，10 秒冷却）
  - 连击硬直递减与连击保护、输入缓冲（8 帧）、命中后摇取消窗口（最后 4 帧）
  - 60 秒计时；最终决斗（最后 10 秒、血量落后 ≥15、每局一次；逼近→缠斗→收尾；点击伤害与 HP/点击数结算）
- **完整画面表现**：
  - 双猫 40+ 帧精灵动画（待机呼吸、行走、攻击三段、受击/格挡闪白、破防、眩晕、胜利/倒地、决斗缠斗帧）
  - 公园背景、地面阴影、冲击波/尘土/速度线/星火/爪印特效、猫毛粒子（喷溅/重力/落地）
  - 最终决斗放射速度线、地面弧线与持续震屏；文字梗；HUD（HP/能量/状态/计时/连击/决斗点击/操作提示）
  - 标题 / 选角 / 战斗 / 结算四场景；`F1` 判定框调试显示
- **音频**：10 个事件音效 + 3 首循环 BGM（标题/选角/结算、普通战斗、最终决斗自动切换）；首页与最终决斗保持原始音量，战斗 BGM 为 20%；支持 `JIMIFIGHT_MUTE=1` 静音。
- **Windows 体验优化**：GUI 子系统（双击不弹黑色控制台窗口）、DPI 感知（高 DPI 不裁切）、启动自动解绑输入法、内置窗口图标、`--check-assets` 素材自检。
- **面向对象架构**：状态模式、策略/多态招式、事件通道、MVC/分层、数据驱动配置；详见下文。

## 使用 Visual Studio 2026 打开与运行

工程已配置 `CMakePresets.json` 并**内置 SFML 2.6.1**（`third_party/SFML-2.6.1`，含头文件/库/DLL/CMake 配置），
无需额外安装第三方库：

1. 打开 **Visual Studio 2026** → `文件` → `打开` → `文件夹` → 选择本目录 `JiMiFightCPP`。
2. VS 会自动识别 `CMakeLists.txt` 与 `CMakePresets.json`；在配置下拉框选择预设 **`vs2026-x64`**
   （生成器 `Visual Studio 18 2026`，架构 `x64`）。
3. 启动项已设为 `JiMiFightCpp`（`VS_STARTUP_PROJECT`），调试工作目录已设为项目根目录；
   直接按 `F5` 或 `Ctrl+Shift+B` 生成后运行即可。
4. 构建后 CMake 会自动：
   - 把 `assets/` 复制到 `JiMiFightCpp.exe` 所在目录（输出目录可独立运行）；
   - 把 SFML 运行所需 DLL 与 `openal32.dll` 复制到 exe 旁。
5. 运行单元测试：VS 菜单 `测试` → `测试资源管理器` 中运行 `jimi_tests`，或命令行执行
   ```powershell
   ctest --preset release
   ```

> 若使用旧版 Visual Studio / 其他 IDE：请在 CMake 生成器中选择匹配本机 VS 版本的生成器（本项目在
> Visual Studio 2026 / MSVC 14.52 + CMake 4.3 下验证）；Linux/macOS 需系统提供 SFML 2.6 并通过
> `-DSFML_DIR=<SFML>/lib/cmake/SFML` 指定。

### 命令行构建（可选）

```powershell
# 配置（默认使用内置 SFML 2.6.1）
cmake --preset vs2026-x64

# 编译 Release
cmake --build --preset release

# 运行（在仓库根目录或任意目录均可；exe 旁已复制 assets）
.\build\bin\Release\JiMiFightCpp.exe

# 运行 C++ 单元测试
ctest --preset release
# 或 .\build\bin\Release\jimi_tests.exe
```

### 素材自检

```powershell
.\build\bin\Release\JiMiFightCpp.exe --check-assets
# required images: 94, missing: 0
# audio files present: 13
```

## 打包 Windows 便携版

便携版包含 `JiMiFightCpp.exe`、5 个 Release 运行 DLL（SFML/OpenAL）、`assets/`、便携说明与许可文件，
无需安装 Visual Studio / SFML / Python 即可在 Windows x64 直接运行：

```powershell
powershell -ExecutionPolicy Bypass -File .\package.ps1
# 若 cmake 不在 PATH，可显式指定：
# powershell -ExecutionPolicy Bypass -File .\package.ps1 -Cmake "<cmake.exe 的路径>"

# 产物：
# dist\JiMiFightCpp-v0.8.3-win64-portable\JiMiFightCpp.exe
# dist\JiMiFightCpp-v0.8.3-win64-portable.zip
```

`dist/` 为构建产物目录，已加入 `.gitignore`；发布时可将 zip 作为 GitHub Release 附件上传。
将解压后的文件夹整体移动即可运行，素材在 exe 同目录的 `assets/` 中。

素材查找顺序：`JIMIFIGHT_ASSETS_DIR` 环境变量 → 当前目录/可执行文件所在目录向上查找 `assets/`。
构建后 `build/bin/Release/assets/` 已自动生成；发布时把 `JiMiFightCpp.exe`、DLLs 与 `assets/` 放在同一目录即可独立运行。

## 操作方式

| 动作 | 玩家 1 · 卷毛猫 | 玩家 2 · 黑猫 |
|---|---|---|
| 前进 / 后退 | `D` / `A` | `←` / `→` |
| 爪击（普通攻击，按下当帧出招） | `J` | 小键盘 `1`（数字行 `1` 亦可） |
| 重击（强化攻击，15 能量 / 12 伤害） | `K` | 小键盘 `2`（数字行 `2` 亦可） |
| 撼地掌（25 能量 / 18 伤害） | `W`（上）+ `K` | `↑`（上）+ 小键盘 `2`（或数字行 `2`） |
| 佯攻 | `S`（下）+ `J` | `↓`（下）+ 小键盘 `1`（或数字行 `1`） |
| 防御（按住格挡） | 按住 `S` | 按住 `↓` |
| 哈气（+18 能量，0.8 秒） | `W` | `↑` |
| 闪避 / 受击脱身 | `L`（按住前进=前冲，其余=后撤） | 小键盘 `3`（同上 + 方向） |
| 嚼口香糖（+12 HP，+15 能量，冷却 10 秒） | `U` | 小键盘 `4` |
| 发起最终决斗 | `I` | 小键盘 `5` |

其它：`F1` 显示/隐藏判定框，`Esc` 退出，`Enter` / 空格 / `R` 菜单确认。

- 佯攻 = 按住下方向同时按攻击键（优先于格挡；格挡中按攻击转为佯攻）。
- 撼地掌 = 上方向 + 重击；上方向有 6 帧（100ms）判定窗口用于区分哈气与撼地掌。
- 闪避方向：前进方向 + 闪避 = 前冲；无方向或后退 + 闪避 = 后撤；两者消耗/帧数/速度/无敌完全一致。
- 输入缓冲 8 帧：不可行动状态下提前按下的攻击/闪避会在恢复后自动执行（能量/冷却不足丢弃）。
- 命中取消窗口：攻击命中后，后摇最后 4 帧内缓冲的下一击或闪避可取消收招（落空不可取消）。

## 核心机制数值（当前首版）

数值集中在 `include/jimifight/config.hpp`（全局常量）与 `src/content.cpp`（招式表/角色/按键），与 Python 原版一致：

| 项目 | 当前值 |
|---|---|
| HP / 能量 | 100 / 100；能量自然恢复 4 / 秒 |
| 爪击 / 重击 / 撼地掌 | 伤害 6 / 12 / 18；能量 0 / 15 / 25；前摇-判定-后摇 5-4-12 / 10-5-22 / 16-8-28；重击/撼地掌格挡压力 4 / 12 |
| 格挡 | 承受 30% 伤害；每秒耗 5 能量；能量归零立即破防失衡 48 帧 |
| 闪避 | 18 能量；15 帧；16px/帧；前 10 帧无敌；冷却 18 帧；前冲/后撤同参数 |
| 受击脱身 | 30 能量；18 帧（前 13 帧无敌）；冷却 60 帧 |
| 佯攻 | 最长 48 帧；收爪恢复 10 帧；成功收益：下一次攻击前摇 -50%，120 帧内有效、用掉即失效 |
| 哈气 / 口香糖 | 哈气 48 帧 +18 能量；口香糖 90 帧 +12 HP +15 能量、冷却 600 帧、被打断保留冷却 |
| 连击硬直 | 后续 ×0.85；>4 连 ×0.55；下限 6 帧；回到 neutral / 脱身清零 |
| 最终决斗 | 最后 10 秒 + 血量差 ≥15 + 落后方发起（每局 1 次）；逼近 30 帧 → 缠斗 240 帧 → 收尾 45 帧；每次有效点击 1 HP；按 HP → 点击数 → 平局结算 |

## 面向对象设计（课程展示）

| 模块 / 文件 | 主要类 / 职责 | 体现的 OOP 思想 |
|---|---|---|
| `include/jimifight/core/actions.hpp`、`input.hpp` | `Action` 枚举、`ControlScheme`、`FrameInput`、`InputSource`/`KeyboardInputSource` | 封装、接口抽象、依赖倒置（未来 AI/回放实现 `InputSource` 即可） |
| `include/jimifight/core/geometry.hpp` | `IntRect` | 值对象、与渲染无关的几何类型 |
| `include/jimifight/core/events.hpp` | `GameEvent` 基类 + 14 类事件 | 观察者/事件总线式解耦（音效、特效、统计独立消费） |
| `include/jimifight/core/skills.hpp` + `src/core/skills.cpp` | `MoveData`、`Skill` 抽象基类、`MeleeSkill`、`GroundSlamSkill` | 继承、虚函数多态、模板方法（`onStart/onFrame/activeBox/onHit` 钩子） |
| `include/jimifight/core/states.hpp` + `src/core/states.cpp` | `State` 抽象基类 + 11 个状态类（Neutral/Attack/Feint/Dodge/Hitstun/Escape/Break/Hiss/Gum/Ko/Duel） | **状态模式**：Fighter 委托给当前状态；无状态单例 |
| `include/jimifight/core/fighter.hpp` + `src/core/fighter.cpp` | `Fighter`、`FighterSpec` | 单一职责、组合（状态/招式）、值对象配置 |
| `include/jimifight/core/match.hpp` + `src/core/match.cpp` | `Match`、`FinalDuel`、`MatchStats` | 协调者/Facade、阶段状态机、发布-订阅（事件通道） |
| `include/jimifight/content.hpp` + `src/content.cpp` | `makeP1Spec/makeP2Spec/makeP1Scheme/makeP2Scheme/newMatch` | 内容装配与数据驱动（加角色/改键位/改招式不动核心逻辑） |
| `include/jimifight/animations.hpp` + `src/animations.cpp` | `selectPose()` 纯函数 + 动画常量表 | 逻辑与渲染解耦、数据驱动、纯函数可测试 |
| `include/jimifight/audio/audio.hpp` + `src/audio/audio.cpp` | `AudioManager` | 资源管理（RAII）、事件→音效映射、BGM 场景切换与缺失回退 |
| `include/jimifight/flow.hpp` + `src/flow.cpp` | `Scene` 抽象基类、`TitleScene`/`SelectScene`/`BattleScene`/`ResultScene` | 多态场景状态机、开闭原则 |
| `include/jimifight/views/renderer.hpp` + `src/views/renderer.cpp` | `Renderer`、`Fonts`、`Palette`、粒子/特效/HUD | 视图层只读模型；封装绘制细节；主题配色 |
| `include/jimifight/views/sprite_fighter.hpp` + `src/views/sprite_fighter.cpp` | `SpriteFighterView` | 资源缓存、贴图翻转/闪白变换封装 |
| `src/assets.cpp`、`include/jimifight/platform/winutil.hpp` + `src/platform/winutil.cpp` | 素材路径/清单解析、IME/DPI/焦点适配 | 平台适配层隔离（非 Windows 编译为空操作） |

**依赖方向**：`core` 不依赖 `views` / SFML 图形（仅使用 SFML 键码与音频类型）；`views` 只读 `core` 模型；
`content` 负责装配技能/角色/键位；`flow` 连接场景与 `core`；`main.cpp` 是窗口/输入/音频/主循环外壳。

**工程规范**：采用标准 `include/jimifight/`（公共头文件 + 模块子目录）与 `src/`（实现镜像）分离布局；
头文件统一 `#include "jimifight/..."` 引用；已附 `.clang-format`（LLVM 基线、4 空格、列宽 110、include 分组排序）
与 `.editorconfig`；详细分层与代码规范见 [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md)。

```
JiMiFightCPP/
├── CMakeLists.txt / CMakePresets.json / package.ps1
├── assets/                     # 双猫精灵帧、背景、特效、肖像、头像、音频（OGG + duel_bgm.wav）
├── docs/
│   ├── ARCHITECTURE.md         # 目录树、分层与依赖规则、OOP 设计、代码规范
│   ├── 基米斗机制文档.md         # GDD v1.0 + 附录 A 键位修订
│   ├── README-portable.txt     # 便携版运行说明模板
│   └── screenshots/            # README 预览截图
├── include/jimifight/          # 公共头文件（目录镜像 src/）
│   ├── config.hpp / content.hpp / animations.hpp / assets.hpp / flow.hpp
│   ├── core/                   # actions/geometry/input/events/effects/stats/skills/fighter/states/match
│   ├── audio/audio.hpp
│   ├── views/                  # theme/sprite_fighter/renderer
│   └── platform/winutil.hpp
├── src/                        # 实现（目录镜像 include/jimifight/）
│   ├── main.cpp                # 窗口/主循环/输入收集/场景切换
│   ├── animations.cpp / assets.cpp / content.cpp / flow.cpp
│   ├── core/                   # fighter/input/match/skills/states/stats
│   ├── audio/audio.cpp
│   ├── views/                  # theme/sprite_fighter/renderer
│   └── platform/winutil.cpp
├── tests/                      # 按模块拆分的 C++ 单元测试（框架 + helpers + 5 个测试文件）
├── tools/e2e_windows_input.ps1 # Windows 真实按键 E2E 回归脚本
├── third_party/SFML-2.6.1/     # 内置 SFML 依赖（zlib 许可，见其中 license.md）
├── .clang-format / .editorconfig / .gitignore / .gitattributes
├── LICENSE / AUTHORS
└── README.md
```

## 测试与验证

- C++ 单元测试 `jimi_tests`（`tests/test_*.cpp` 按模块拆分）：**118 项断言全部通过**（输入映射/内容数值/移动与朝向/三种攻击/格挡破防/
  闪避脱身/佯攻收益/哈气/口香糖/输入缓冲/命中取消/连击硬直/最终决斗流程/动画选帧/音频映射与 BGM 回退/素材清单）。
- 素材自检：`JiMiFightCpp.exe --check-assets` → 必需图片 94 项缺失 0、音频文件 13 个。
- Windows 真实按键 E2E 回归（`tools/e2e_windows_input.ps1` 同类脚本）：标题→选角→战斗→移动→爪击→重击→
  撼地掌→佯攻全链路真实窗口按键通过，8 张窗口截图核对画面正常。

## 说明与扩展

- 本项目与同作者 Python 版保持规则/数值一致；如果后续调整平衡数值，请同步修改 `include/jimifight/config.hpp` 与
  `src/content.cpp`（Python 版对应 `jimifight/config.py`、`jimifight/content.py`）。
- 更换角色素材：按 `assets/cats/<p1|p2>/<pose>.png` 命名放入即可，缺失帧自动回退到相近帧/`idle`；
  新增姿势可在 `src/animations.cpp` 表中配置。
- 音频完全可选：缺少音频或无声卡时静默运行；文件名与事件映射见 `src/audio/audio.cpp` 与
  `docs/基米斗机制文档.md`（或原 Python 项目 `docs/AUDIO_GUIDE.md`）。
- 本地中文字体：Windows 使用系统微软雅黑/黑体回退；Linux/macOS 可放置 `assets/fonts/` 字体或设置
  `JIMIFIGHT_FONT` 环境变量。

## 许可证与致谢

- 代码与素材采用 **MIT License**，版权归 **Zefyro-N** 所有，详见 [`LICENSE`](LICENSE) 与 [`AUTHORS`](AUTHORS)。
- 角色设定、美术、配音/音效由项目作者提供或生成，可随项目以 MIT 分发。
- 图形/窗口/音频库：[SFML 2.6.1](https://www.sfml-dev.org/)（zlib 许可，见 `third_party/SFML-2.6.1/license.md`）。
- 游戏设计文档：`docs/基米斗机制文档.md`（GDD v1.0 + 附录 A）。
