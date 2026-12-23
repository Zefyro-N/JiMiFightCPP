// SPDX-FileCopyrightText: 2026 Zefyro-N
// SPDX-License-Identifier: MIT
#include "jimifight/platform/winutil.hpp"

#ifdef _WIN32
#include <cstdio>
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#ifdef _MSC_VER
#pragma comment(lib, "user32.lib")
#endif
#endif

namespace jimi {

void enableDpiAwareness() {
#ifdef _WIN32
    using Fn = BOOL(WINAPI*)(HANDLE);
    HMODULE user32 = GetModuleHandleA("user32.dll");
    if (user32) {
        auto fn = reinterpret_cast<Fn>(GetProcAddress(user32, "SetProcessDpiAwarenessContext"));
        if (fn && fn(reinterpret_cast<HANDLE>(static_cast<intptr_t>(-4)))) return; // PER_MONITOR_AWARE_V2
        auto oldFn = reinterpret_cast<BOOL(WINAPI*)()>(GetProcAddress(user32, "SetProcessDPIAware"));
        if (oldFn) oldFn();
    }
#endif
}

void attachParentConsole() {
#ifdef _WIN32
    HANDLE out = GetStdHandle(STD_OUTPUT_HANDLE);
    if (out == nullptr || out == INVALID_HANDLE_VALUE) {
        if (AttachConsole(ATTACH_PARENT_PROCESS)) {
#ifdef _MSC_VER
            FILE* f = nullptr;
            freopen_s(&f, "CONOUT$", "w", stdout);
            freopen_s(&f, "CONOUT$", "w", stderr);
#else
            freopen("CONOUT$", "w", stdout);
            freopen("CONOUT$", "w", stderr);
#endif
        }
    }
#endif
}

bool disableIme(void* hwnd) {
#ifdef _WIN32
    if (!hwnd) return false;
    HMODULE imm = GetModuleHandleA("imm32.dll");
    if (!imm) imm = LoadLibraryA("imm32.dll");
    if (!imm) return false;
    using AssocFn = HANDLE(WINAPI*)(HWND, HANDLE);
    auto fn = reinterpret_cast<AssocFn>(GetProcAddress(imm, "ImmAssociateContext"));
    if (!fn) return false;
    fn(static_cast<HWND>(hwnd), nullptr);
    return true;
#else
    (void)hwnd;
    return false;
#endif
}

bool focusWindow(void* hwnd) {
#ifdef _WIN32
    if (!hwnd) return false;
    HWND h = static_cast<HWND>(hwnd);
    if (GetForegroundWindow() == h) return true;
    SetForegroundWindow(h);
    if (GetForegroundWindow() == h) return true;
    const BYTE vkMenu = 0x12; // Alt
    const DWORD keyup = 0x0002;
    keybd_event(vkMenu, 0, 0, 0);
    SetForegroundWindow(h);
    keybd_event(vkMenu, 0, keyup, 0);
    return GetForegroundWindow() == h;
#else
    (void)hwnd;
    return false;
#endif
}

} // namespace jimi
