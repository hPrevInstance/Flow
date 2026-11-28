#pragma once
#include <windows.h>
#include <atomic>

inline std::atomic<bool> g_blockInput{false};

inline LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode >= 0 && g_blockInput.load(std::memory_order_relaxed))
    {
        return 1;
    }
    return CallNextHookEx(NULL, nCode, wParam, lParam);
}

inline LRESULT CALLBACK LowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode >= 0 && g_blockInput.load(std::memory_order_relaxed))
    {
        return 1;
    }
    return CallNextHookEx(NULL, nCode, wParam, lParam);
}