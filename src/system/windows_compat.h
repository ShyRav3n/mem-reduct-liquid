#pragma once
#include <windows.h>

// Decide once, before creating either window. Build 22000 has the new font
// and title-bar API, but the system backdrop arrived in build 22621.
struct WindowFeatures {
  bool modern;
  bool backdrop;
  const wchar_t *font;
};

constexpr WindowFeatures featuresForBuild(DWORD build) {
  return {build >= 22000, build >= 22621,
          build >= 22000 ? L"Segoe UI Variable Display" : L"Segoe UI"};
}

inline DWORD windowsBuild() {
  using GetVersionFn = LONG(WINAPI *)(OSVERSIONINFOW *);
  auto getVersion = reinterpret_cast<GetVersionFn>(
      GetProcAddress(GetModuleHandleW(L"ntdll.dll"), "RtlGetVersion"));
  OSVERSIONINFOW info{sizeof info};
  if (!getVersion || getVersion(&info) != 0)
    return 0;
  return info.dwBuildNumber;
}

inline WindowFeatures windowFeatures = featuresForBuild(0);
