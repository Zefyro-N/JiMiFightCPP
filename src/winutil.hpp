// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#pragma once

namespace jimi {

// 让进程按物理像素创建窗口（Windows 高 DPI 下避免窗口被缩放/裁切）
void enableDpiAwareness();

// GUI 子系统程序从命令行运行 --check-assets 时，把输出接回父控制台（仅 Windows）
void attachParentConsole();

// Windows 输入法解绑（非 Windows 或失败返回 false，不影响运行）
bool disableIme(void* hwnd);
// 尝试将已显示窗口带到前台（非 Windows 或失败返回 false）
bool focusWindow(void* hwnd);

} // namespace jimi
