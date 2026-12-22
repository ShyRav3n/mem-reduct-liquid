#pragma once
#include "model.h"
// A one-shot timer keeps frame deadlines independent of the sampling timer.
struct FrameClock {
  HANDLE timer = nullptr;
  struct Track {
    HMONITOR monitor = nullptr;
    double period = 1000. / 60, deadline = 0;
    bool pending = false;
  } main, aux;
  Track &track(HWND h) { return h == mainWnd ? main : aux; }
  static unsigned targetHz(unsigned hz) {
    return hz <= 1 || hz > 1000 ? 60u : min(hz, 120u);
  }
  void refresh(HWND h, bool force = false) {
    auto &t = track(h);
    HMONITOR monitor = MonitorFromWindow(h, MONITOR_DEFAULTTONEAREST);
    if (!force && monitor == t.monitor)
      return;
    MONITORINFOEXW info{};
    info.cbSize = sizeof info;
    DEVMODEW mode{};
    mode.dmSize = sizeof mode;
    unsigned hz = 0;
    if (GetMonitorInfoW(monitor, &info) &&
        EnumDisplaySettingsW(info.szDevice, ENUM_CURRENT_SETTINGS, &mode))
      hz = mode.dmDisplayFrequency;
    t.monitor = monitor;
    t.period = 1000. / targetHz(hz);
    if (!t.pending)
      t.deadline = 0;
  }
  void start() {
    timer = CreateWaitableTimerExW(nullptr, nullptr, 2, TIMER_ALL_ACCESS);
    if (!timer)
      timer = CreateWaitableTimerW(nullptr, FALSE, nullptr);
  }
  double armedUntil = 0;
  void arm() {
    double next = main.pending ? main.deadline : 0;
    if (aux.pending && (!next || aux.deadline < next))
      next = aux.deadline;
    if (!timer || next == armedUntil)
      return;
    if (!next) {
      CancelWaitableTimer(timer);
      armedUntil = 0;
      return;
    }
    LARGE_INTEGER delay;
    delay.QuadPart = -max(1LL, llround((next - preciseMs()) * 10000));
    if (SetWaitableTimer(timer, &delay, 0, nullptr, nullptr, FALSE)) {
      armedUntil = next;
      return;
    }
    armedUntil = 0;
    for (HWND h : {mainWnd, popup})
      if (h && track(h).pending) {
        auto &t = track(h);
        t.pending = false;
        SetTimer(h, 2, UINT(ceil(t.period)), nullptr);
      }
  }
  void stop(HWND h) {
    track(h) = {};
    KillTimer(h, 2);
    arm();
  }
  void request(HWND h, double minimumMs = 0) {
    auto &t = track(h);
    if (!t.monitor)
      refresh(h);
    double interval = t.period * max(1., round(minimumMs / t.period));
    if (!timer) {
      SetTimer(h, 2, UINT(ceil(interval)), nullptr);
      return;
    }
    double now = preciseMs();
    if (t.pending && t.deadline <= now + interval)
      return;
    if (t.deadline <= now - interval || t.deadline > now)
      t.deadline = now;
    t.deadline += interval;
    t.pending = true;
    arm();
  }
  void dispatch() {
    armedUntil = 0;
    double now = preciseMs();
    for (HWND h : {mainWnd, popup})
      if (h) {
        auto &t = track(h);
        if (t.pending && t.deadline <= now + .05) {
          t.pending = false;
          if (IsWindowVisible(h) && !IsIconic(h))
            InvalidateRect(h, nullptr, FALSE);
        }
      }
    arm();
  }
  int run() {
    start();
    MSG msg{};
    for (;;) {
      DWORD result = MsgWaitForMultipleObjectsEx(
          timer ? 1 : 0, &timer, INFINITE, QS_ALLINPUT, MWMO_INPUTAVAILABLE);
      if (result == WAIT_FAILED)
        return 1;
      if (timer && result == WAIT_OBJECT_0)
        dispatch();
      while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
          if (timer)
            CloseHandle(timer);
          return msg.wParam;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
      }
    }
  }
} frames;
