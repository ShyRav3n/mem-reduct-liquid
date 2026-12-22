// Separate executable. No cleanup calls, no registry writes.
#include "views.h"
#include <cassert>
#include <cstdio>
void apply() {}
void show(int) {}
void exitApp() {}
void dismiss() {}
Memory testSample(int p) { return {8e9, p * 8e7, 1e9, 4e9, 12e9}; }
LRESULT CALLBACK testProc(HWND h, UINT m, WPARAM w, LPARAM l) {
  if (m == WM_PAINT && mainWnd) {
    PAINTSTRUCT ps;
    BeginPaint(h, &ps);
    paint(h, h == mainWnd ? home : fly);
    EndPaint(h, &ps);
    return 0;
  }
  return DefWindowProcW(h, m, w, l);
}
void draw(int p) {
  page = p;
  InvalidateRect(mainWnd, nullptr, FALSE);
  UpdateWindow(mainWnd);
  assert(home.rt && !home.hits.empty());
}
void stats() {
  PROCESS_MEMORY_COUNTERS_EX pm{};
  GetProcessMemoryInfo(GetCurrentProcess(), (PROCESS_MEMORY_COUNTERS *)&pm,
                       sizeof pm);
  DWORD handles;
  GetProcessHandleCount(GetCurrentProcess(), &handles);
  printf("GDI %lu USER %lu handles %lu private %llu\n",
         GetGuiResources(GetCurrentProcess(), 0),
         GetGuiResources(GetCurrentProcess(), 1), handles, pm.PrivateUsage);
  fflush(stdout);
}
int main() {
  static_assert(!featuresForBuild(0).backdrop);
  static_assert(!featuresForBuild(19045).modern);
  static_assert(!featuresForBuild(19045).backdrop);
  static_assert(featuresForBuild(22000).modern);
  static_assert(!featuresForBuild(22000).backdrop);
  static_assert(featuresForBuild(22621).backdrop);
  static_assert(featuresForBuild(26100).backdrop);
  const DWORD hostBuild = windowsBuild();
  printf("Windows build %lu\n", hostBuild);
  assert(hostBuild >= 19045);
  for (unsigned hz : {24u, 50u, 59u, 60u, 75u, 100u, 120u})
    assert(FrameClock::targetHz(hz) == hz);
  for (unsigned hz : {144u, 165u, 240u, 360u})
    assert(FrameClock::targetHz(hz) == 120);
  assert(FrameClock::targetHz(0) == 60 && FrameClock::targetHz(1) == 60);

  wchar_t temp[MAX_PATH], path[MAX_PATH];
  GetTempPathW(MAX_PATH, temp);
  GetTempFileNameW(temp, L"mrl", 0, path);
  ini = path;
  assert(opt.mask == 231 && !opt.risky);
  opt.percent = opt.interval = 1;
  assert(!due(99, 29) && due(90, 30) && !due(89, 1799) && due(89, 1800) &&
         due(100, 99999));
  opt.theme = 2;
  opt.span = 15;
  config(true);
  opt = {};
  config(false);
  assert(opt.theme == 2 && opt.span == 15);
  write(L"theme", L"broken");
  opt = {};
  config(false);
  assert(opt.theme == 0);
  for (int i = 1; i <= 11; i++) {
    released = i;
    remember();
  }
  assert(read(L"h9").ends_with(L" 2") && read(L"h0").ends_with(L" 11"));
  opt = {1, 2, 1, 1,  1,  1,  1, 1, 81, 1, 47, 37, 1, 635,
         0, 1, 1, 60, 61, 83, 1, 0, 4,  3, 1,  2,  0, {1, 2, 3, 4}};
  auto preferences = opt;
  config(true);
  opt = {};
  config(false);
  assert(opt == preferences);
  assert(read(L"h9").ends_with(L" 2") && read(L"h0").ends_with(L" 11"));
  opt = {};
  ru = true;
  assert(decimal(3.5) == L"3,5");
  ru = false;
  assert(decimal(3.5) == L"3.5");
  assert(newer(L"v1.1.1") && newer(L"v1.2.0") && newer(L"v2.0.0"));
  assert(!newer(L"v1.1.0") && !newer(L"v1.0.9") && !newer(L"v0.9.9"));
  assert(jsonString(L"{\"tag_name\":\"v2.0.0\"}", L"tag_name") == L"v2.0.0");
  for (int i = 0; i < 8000; i++)
    record(i * 1000, 45 + i % 5);
  assert(graph.size() == 3601);
  DeleteFileW(path);
  CoInitialize(nullptr);
  D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory);
  DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                      (IUnknown **)&fonts);
  WNDCLASSW wc{};
  wc.hInstance = GetModuleHandleW(nullptr);
  wc.lpfnWndProc = testProc;
  wc.lpszClassName = L"MRLiquidTest";
  RegisterClassW(&wc);
  auto window = [&](int w, int h) {
    return CreateWindowExW(WS_EX_TOOLWINDOW, wc.lpszClassName,
                           L"Liquid UI test", WS_POPUP, -2000, -2000, w, h,
                           nullptr, nullptr, wc.hInstance, nullptr);
  };
  mainWnd = window(400, 560);
  ShowWindow(mainWnd, SW_SHOWNOACTIVATE);
  shown = mem = testSample(52);
  for (DWORD build : {19045UL, 22000UL, 22621UL, hostBuild}) {
    windowFeatures = featuresForBuild(build);
    for (int mode : {1, 2}) {
      home.release();
      opt.theme = mode;
      theme();
      motion = false;
      glass(mainWnd, 1, 400, 560);
      if (build < 22621)
        assert(opaque);
      draw(-1);
      assert(!home.formats.empty());
      wchar_t family[80]{};
      assert(
          SUCCEEDED(home.formats.front().text->GetFontFamilyName(family, 80)));
      assert(wcscmp(family, build < 22000 ? L"Segoe UI"
                                          : L"Segoe UI Variable Display") == 0);
      if (build < 22621)
        assert(home.rt->GetPixelFormat().alphaMode == D2D1_ALPHA_MODE_IGNORE);
      for (int section = 0; section <= 12; ++section)
        draw(section);
    }
  }
  home.release();
  windowFeatures = featuresForBuild(hostBuild);
  opt = {};
  theme();
  opaque = true;
  motion = false;
  shown = mem = testSample(12);
  draw(-1);
  shown = mem = testSample(97);
  draw(-1);
  home.release();
  draw(0);
  fly.w = 280;
  fly.h = 240;
  auto panelTest = [&] {
    popup = window(280, 240);
    ShowWindow(popup, SW_SHOWNOACTIVATE);
    InvalidateRect(popup, nullptr, FALSE);
    UpdateWindow(popup);
    if (!fly.rt)
      paint(popup, fly);
    assert(fly.rt);
    fly.release();
    DestroyWindow(popup);
    popup = nullptr;
  };
  panelTest();
  stats();
  U start = GetTickCount64();
  for (int i = 0; i < 1000; i++) {
    mem = shown = testSample(i % 101);
    ru = i % 2;
    draw(0);
    draw(1 + i % 7);
    if (i % 2 == 0) {
      dark = !dark;
      draw(3);
      panelTest();
    }
    draw(-1);
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
      DispatchMessageW(&msg);
    if (i % 250 == 249)
      stats();
  }
  printf("PASS %llu ms\n", GetTickCount64() - start);
  home.release();
  DestroyWindow(mainWnd);
  drop(factory);
  drop(fonts);
  CoUninitialize();
}
