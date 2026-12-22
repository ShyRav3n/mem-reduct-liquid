// Mem Reduct
// Copyright (c) 2011-2026 Henry++
// Adapted from main.c and main.h by nowheremarius, 2026-12-22. GPL-3.0.
#pragma once
#include "model.h"
bool flushVolumes() {
  wchar_t vol[1024];
  HANDLE list = FindFirstVolumeW(vol, 1024);
  if (list == INVALID_HANDLE_VALUE)
    return false;
  bool any = false, ok = true;
  do {
    if (GetDriveTypeW(vol) != DRIVE_FIXED)
      continue;
    vol[wcslen(vol) - 1] = 0;
    HANDLE h =
        CreateFileW(vol, GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE,
                    nullptr, OPEN_EXISTING, 0, nullptr);
    if (h == INVALID_HANDLE_VALUE) {
      ok = false;
      continue;
    }
    any = true;
    if (!FlushFileBuffers(h))
      ok = false;
    CloseHandle(h);
  } while (FindNextVolumeW(list, vol, 1024));
  FindVolumeClose(list);
  return any && ok;
}
int perform(int mask) {
  if (!IsUserAnAdmin())
    return 256;
  HANDLE mutex = CreateMutexW(nullptr, TRUE, L"Local\\MRLiquid.Operation");
  if (!mutex)
    return 256;
  if (GetLastError() == ERROR_ALREADY_EXISTS) {
    CloseHandle(mutex);
    return 258;
  }
  HANDLE token;
  if (OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES, &token)) {
    for (auto name : {SE_PROF_SINGLE_PROCESS_NAME, SE_INCREASE_QUOTA_NAME}) {
      TOKEN_PRIVILEGES p{1};
      p.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;
      if (LookupPrivilegeValueW(nullptr, name, &p.Privileges[0].Luid))
        AdjustTokenPrivileges(token, FALSE, &p, 0, nullptr, nullptr);
    }
    CloseHandle(token);
  }
  auto setInfo = reinterpret_cast<LONG(NTAPI *)(ULONG, PVOID, ULONG)>(
      GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "NtSetSystemInformation"));
  int failed = 0;
  auto list = [&](int bit, ULONG cmd) {
    if ((mask & bit) && (!setInfo || setInfo(80, &cmd, sizeof cmd) < 0))
      failed |= bit;
  };
  list(1, 2);
  struct Cache {
    SIZE_T current, peak;
    ULONG faults;
    SIZE_T min, max, transition, high;
    ULONG reuse, flags;
  } cache{};
  cache.min = cache.max = SIZE_MAX;
  if ((mask & 2) && (!setInfo || setInfo(81, &cache, sizeof cache) < 0))
    failed |= 2;
  if ((mask & 128) && !flushVolumes())
    failed |= 128;
  list(16, 3);
  list(8, 4);
  list(4, 5);
  if ((mask & 64) && (!setInfo || setInfo(155, nullptr, 0) < 0))
    failed |= 64;
  struct Combine {
    HANDLE handle;
    ULONG_PTR pages;
    ULONG flags;
  } combine{};
  if ((mask & 32) && (!setInfo || setInfo(130, &combine, sizeof combine) < 0))
    failed |= 32;
  ReleaseMutex(mutex);
  CloseHandle(mutex);
  return failed;
}
int requestCleanup(int mask) {
  if (admin)
    return perform(mask);
  S args = L"-worker:" + n(mask);
  SHELLEXECUTEINFOW info{sizeof info};
  info.lpVerb = L"runas";
  info.lpFile = exe.c_str();
  info.lpParameters = args.c_str();
  info.fMask = SEE_MASK_NOCLOSEPROCESS | SEE_MASK_NOASYNC;
  if (!ShellExecuteExW(&info) || !info.hProcess)
    return GetLastError() == ERROR_CANCELLED ? 257 : 256;
  WaitForSingleObject(info.hProcess, INFINITE);
  DWORD code = 256;
  GetExitCodeProcess(info.hProcess, &code);
  CloseHandle(info.hProcess);
  return code <= 258 ? code : 256;
}
S warning() {
  return tr(L"Возможны длительные паузы и повторная загрузка данных с диска. "
            L"Продолжить?",
            L"This may cause long pauses and extra disk reads. Continue?");
}
bool ask(S msg) {
  return MessageBoxW(mainWnd, msg.c_str(), title,
                     MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) == IDYES;
}
void clean(int src = 0, int mask = 0) {
  if (busy || quitting)
    return;
  if (!mask)
    mask = opt.mask;
  if (src == 1 && !opt.risky)
    mask &= ~24;
  if (!mask)
    return;
  busy = true;
  if ((src == 0 || src == 2) && (opt.confirm || (mask & 24)) &&
      !ask(mask & 24 ? warning() : tr(L"Очистить память?", L"Clean memory?"))) {
    busy = false;
    return;
  }
  source = src;
  resultUntil = 0;
  InvalidateRect(mainWnd, nullptr, FALSE);
  thread([mask] {
    CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED);
    MEMORYSTATUSEX before{sizeof before}, after{sizeof after};
    BOOL valid = GlobalMemoryStatusEx(&before);
    int code = requestCleanup(mask);
    U delta = valid && GlobalMemoryStatusEx(&after) &&
                      after.ullAvailPhys > before.ullAvailPhys && code < 256
                  ? after.ullAvailPhys - before.ullAvailPhys
                  : 0;
    CoUninitialize();
    PostMessageW(mainWnd, WM_APP + 2, code, delta);
  }).detach();
}
