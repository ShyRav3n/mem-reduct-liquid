#include "views.h"
void resize(HWND h, View &a, int x, int y0) {
  MONITORINFO m{sizeof m};
  GetMonitorInfoW(MonitorFromPoint({x, y0}, MONITOR_DEFAULTTONEAREST), &m);
  auto r = m.rcWork;
  a.release();
  a.scale = min({GetDpiForWindow(h) / 96.f, (r.bottom - r.top - 4) / float(a.h),
                 (r.right - r.left - 4) / float(a.w)});
  int w = round(a.w * a.scale), height = round(a.h * a.scale);
  SetWindowPos(h, nullptr, clamp(x, int(r.left), int(r.right) - w),
               clamp(y0, int(r.top), int(r.bottom) - height), w, height,
               SWP_NOZORDER | SWP_NOACTIVATE);
  glass(h, a.scale, a.w, a.h);
}
void releaseGraphics() {
  if (!popup && !IsWindowVisible(mainWnd)) {
    home.release();
    home.reset();
    drop(factory);
    drop(fonts);
  }
}
void dismiss() {
  if (popup)
    DestroyWindow(popup);
}
void show(int p) {
  go(p);
  ShowWindow(mainWnd, SW_RESTORE);
  SetForegroundWindow(mainWnd);
}
void exitApp() {
  if (!cli && !quitting)
    config(true);
  dismiss();
  quitting = true;
  if (!busy)
    DestroyWindow(mainWnd);
  else
    ShowWindow(mainWnd, SW_HIDE);
}
void action(int id) {
  dismiss();
  if (id == 2 || id == 4) {
    show(id == 2 ? -1 : 0);
    return;
  }
  if (id == 3) {
    clean();
    return;
  }
  menu = id;
  fly.w = 280;
  fly.h = menu ? 264 : 240;
  fly.reset();
  POINT p;
  GetCursorPos(&p);
  popup = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, cls, title,
                          WS_POPUP, p.x, p.y, 1, 1, nullptr, nullptr,
                          GetModuleHandleW(nullptr), nullptr);
  if (!popup)
    return;
  float s = GetDpiForWindow(popup) / 96.f;
  resize(popup, fly, p.x - 140 * s, p.y - fly.h * s - 8);
  transition = clockMs();
  ShowWindow(popup, SW_SHOW);
  SetForegroundWindow(popup);
}
void apply() {
  bool before = dark;
  config(true);
  theme();
  if (before != dark)
    themeStart = clockMs();
  glass(mainWnd, home.scale, 400, 560);
  SetWindowPos(mainWnd, opt.top ? HWND_TOPMOST : HWND_NOTOPMOST, 0, 0, 0, 0,
               SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE);
  SetTimer(mainWnd, 1, opt.eco ? 5000 : 1000, nullptr);
  icon(true);
  InvalidateRect(mainWnd, nullptr, FALSE);
}
// Pause only for a covering client area. Skip translucent, shaped and
// cloaked windows. A single slow check resumes rendering after uncovering.
bool covered(HWND h) {
  if (GetForegroundWindow() == h)
    return false;
  RECT bounds;
  if (!GetWindowRect(h, &bounds))
    return false;
  HWND other = GetWindow(h, GW_HWNDPREV);
  for (int i = 0; other && i < 40; ++i, other = GetWindow(other, GW_HWNDPREV)) {
    if (!IsWindowVisible(other) || IsIconic(other) ||
        GetWindowLongW(other, GWL_EXSTYLE) &
            (WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_NOREDIRECTIONBITMAP))
      continue;
    RECT client;
    if (!GetClientRect(other, &client))
      continue;
    MapWindowPoints(other, nullptr, (POINT *)&client, 2);
    if (client.left > bounds.left || client.right < bounds.right ||
        client.top > bounds.top || client.bottom < bounds.bottom)
      continue;
    DWORD cloaked = 0;
    if (FAILED(DwmGetWindowAttribute(other, DWMWA_CLOAKED, &cloaked,
                                     sizeof cloaked)) ||
        cloaked)
      continue;
    RECT region;
    if (GetWindowRgnBox(other, &region) != ERROR)
      continue;
    return true;
  }
  return false;
}
bool pausePaint(HWND h) {
  static U next = 0;
  static bool paused = false;
  if (h != mainWnd)
    return false;
  if (GetForegroundWindow() == h) {
    paused = false;
    next = 0;
  } else if (clockMs() >= next) {
    paused = covered(h);
    next = clockMs() + 320;
  }
  if (paused) {
    frames.stop(h);
    SetTimer(h, 3, 340, nullptr);
  }
  return paused;
}
void tick() {
  auto now = clockMs();
  from = shown;
  mem = sample();
  record(now, mem.freePct());
  if (IsWindowVisible(mainWnd) && page < 0)
    change = now;
  else
    shown = mem;
  icon();
  if (!frames.main.pending && IsWindowVisible(mainWnd) &&
      (page < 0 || page == 10))
    InvalidateRect(mainWnd, nullptr, FALSE);
  if (popup && !menu && !frames.aux.pending)
    InvalidateRect(popup, nullptr, FALSE);
  if (admin && !busy && !cli && due(lround(mem.pct()), time(nullptr) - last))
    clean(1);
  static long long checked = 0;
  if (opt.updates && !cli && time(nullptr) - checked >= 86400) {
    checked = time(nullptr);
    check(false);
  }
}
void key(HWND h, View &a, int k) {
  if (captureKey && h == mainWnd) {
    int mods = (GetKeyState(VK_CONTROL) < 0 ? 2 : 0) |
               (GetKeyState(VK_MENU) < 0 ? 1 : 0) |
               (GetKeyState(VK_SHIFT) < 0 ? 4 : 0);
    if (k == VK_ESCAPE)
      captureKey = false;
    else if (k == VK_DELETE ||
             ((mods & 3) && k > VK_SPACE && k != VK_LWIN && k != VK_RWIN)) {
      opt.key = k == VK_DELETE ? 0 : k | (mods << 8);
      captureKey = false;
      hotkey();
      apply();
    }
    return;
  }
  if (k == VK_ESCAPE) {
    if (h == popup)
      dismiss();
    else if (page >= 0)
      back();
    else
      ShowWindow(h, SW_HIDE);
    return;
  }
  int count = a.hits.size();
  if (!count)
    return;
  if (a.focus >= 0 && a.focus < count && h == mainWnd &&
      (k == VK_LEFT || k == VK_RIGHT))
    for (auto s : sliders)
      if (s.b.top == a.hits[a.focus].box.top) {
        *s.val = clamp(*s.val + (k == VK_RIGHT ? 1 : -1), 1, s.maximum);
        apply();
        return;
      }
  if (k == VK_TAB || k == VK_DOWN || k == VK_UP) {
    bool reverse = k == VK_UP || (k == VK_TAB && GetKeyState(VK_SHIFT) < 0);
    a.focus = (a.focus < 0 ? (reverse ? count - 1 : 0)
                           : (a.focus + (reverse ? -1 : 1) + count) % count);
    SetWindowTextW(h, (S(title) + L" | " + a.hits[a.focus].name).c_str());
  }
  if (a.focus >= 0 && a.focus < count && (k == VK_RETURN || k == VK_SPACE)) {
    auto fn = a.hits[a.focus].run;
    fn();
  }
}
LRESULT CALLBACK proc(HWND h, UINT msg, WPARAM wp, LPARAM lp) {
  if (!mainWnd || !(h == mainWnd || h == popup))
    return DefWindowProcW(h, msg, wp, lp);
  auto &a = h == mainWnd ? home : fly;
  float x = GET_X_LPARAM(lp) / a.scale, z = GET_Y_LPARAM(lp) / a.scale;
  int i = a.at(x, z);
  if (taskbar && msg == taskbar && h == mainWnd) {
    added = false;
    icon(true);
    return 0;
  }
  switch (msg) {
  case WM_APP + 1:
    if (lp == WM_LBUTTONUP)
      action(opt.left);
    else if (lp == WM_RBUTTONUP)
      action(opt.right);
    else if (lp == WM_MBUTTONUP)
      action(opt.middle);
    return 0;
  case WM_APP + 2:
    busy = false;
    problem = wp;
    released = lp;
    remember();
    notify();
    resultUntil = clockMs() + 4400;
    if (quitting || cli) {
      exitApp();
      return 0;
    }
    tick();
    InvalidateRect(h, nullptr, FALSE);
    return 0;
  case WM_APP + 3: {
    checking = false;
    unique_ptr<S> data((S *)lp);
    if (data->empty() || *data == L"=") {
      if (wp)
        MessageBoxW(
            h,
            data->empty()
                ? tr(L"Нет доступных релизов или GitHub недоступен",
                     L"No releases found or GitHub unavailable")
                      .c_str()
                : tr(L"Установлена последняя версия", L"Up to date").c_str(),
            title, MB_OK);
    } else if (ask(*data + tr(L"\n\nОткрыть страницу релиза?",
                              L"\n\nOpen release page?")))
      browse(S(repo) + L"/releases/latest");
    InvalidateRect(h, nullptr, FALSE);
    return 0;
  }
  case WM_ERASEBKGND:
    return 1;
  case WM_PAINT: {
    PAINTSTRUCT ps;
    BeginPaint(h, &ps);
    if (IsWindowVisible(h) && !IsIconic(h) && !pausePaint(h)) {
      if (h == mainWnd) {
        double t = progress(change, 850);
        shown = mem;
        shown.used = from.used + (mem.used - from.used) * (t * t * (3 - 2 * t));
      }
      paint(h, a);
    }
    EndPaint(h, &ps);
    return 0;
  }
  case WM_TIMER:
    if (wp == 1)
      tick();
    else {
      KillTimer(h, wp);
      if (IsWindowVisible(h))
        InvalidateRect(h, nullptr, FALSE);
    }
    return 0;
  case WM_MOVE:
    if (IsWindowVisible(h) && !IsIconic(h))
      frames.refresh(h);
    break;
  case WM_SHOWWINDOW:
    if (!wp) {
      frames.stop(h);
      KillTimer(h, 3);
      a.release();
      a.reset();
      PostMessageW(mainWnd, WM_APP + 4, 0, 0);
    } else
      InvalidateRect(h, nullptr, FALSE);
    break;
  case WM_DPICHANGED: {
    auto r = (RECT *)lp;
    resize(h, a, r->left, r->top);
    return 0;
  }
  case WM_DISPLAYCHANGE: {
    frames.refresh(h, true);
    RECT r;
    GetWindowRect(h, &r);
    resize(h, a, r.left, r.top);
    break;
  }
  case WM_THEMECHANGED:
  case WM_SETTINGCHANGE:
    theme();
    glass(h, a.scale, a.w, a.h);
    InvalidateRect(h, nullptr, FALSE);
    break;
  case WM_SYSCOMMAND:
    if ((wp & 0xfff0) == SC_MINIMIZE) {
      ShowWindow(h, SW_HIDE);
      return 0;
    }
    break;
  case WM_APP + 4:
    releaseGraphics();
    return 0;
  case WM_SIZE:
    if (wp == SIZE_MINIMIZED) {
      ShowWindow(h, SW_HIDE);
      PostMessageW(mainWnd, WM_APP + 4, 0, 0);
    }
    return 0;
  case WM_ACTIVATE:
    if (h == mainWnd && LOWORD(wp) != WA_INACTIVE)
      InvalidateRect(h, nullptr, FALSE);
    if (h == popup && LOWORD(wp) == WA_INACTIVE)
      PostMessageW(h, WM_CLOSE, 0, 0);
    break;
  case WM_HOTKEY:
    clean(2);
    return 0;
  case WM_SYSKEYDOWN:
    if (!captureKey || wp == VK_F4)
      break;
    [[fallthrough]];
  case WM_KEYDOWN:
    key(h, a, wp);
    InvalidateRect(h, nullptr, FALSE);
    return 0;
  case WM_MOUSEMOVE:
    if (h == mainWnd && a.press >= 0 && a.press < int(a.hits.size()) &&
        (wp & MK_LBUTTON))
      for (auto s : sliders)
        if (s.b.top == a.hits[a.press].box.top) {
          *s.val = 1 + lround(clamp((x - s.b.left) / 115, 0.f, 1.f) *
                              (s.maximum - 1));
          InvalidateRect(h, nullptr, FALSE);
        }
    if (a.hover != i) {
      a.hover = i;
      hoverStart = clockMs();
      TRACKMOUSEEVENT t{sizeof t, TME_LEAVE, h, 0};
      TrackMouseEvent(&t);
      InvalidateRect(h, nullptr, FALSE);
    }
    if (i >= 0)
      SetCursor(LoadCursorW(nullptr, IDC_HAND));
    return 0;
  case WM_MOUSELEAVE:
    a.hover = -1;
    InvalidateRect(h, nullptr, FALSE);
    return 0;
  case WM_LBUTTONDOWN:
    if (i < 0 && h == mainWnd && z < 76 && page != 11)
      return SendMessageW(h, WM_NCLBUTTONDOWN, HTCAPTION, 0);
    if (i < 0 && page == 11 && h == mainWnd) {
      go(-1);
      return 0;
    }
    pressStart = clockMs();
    a.press = i;
    a.focus = -1;
    SetCapture(h);
    InvalidateRect(h, nullptr, FALSE);
    return 0;
  case WM_QUERYENDSESSION:
    if (h == mainWnd && !cli)
      config(true);
    return TRUE;
  case WM_CAPTURECHANGED:
    if (h == mainWnd && a.press >= 0 && !sliders.empty())
      config(true);
    a.press = -1;
    return 0;
  case WM_LBUTTONUP: {
    if (h == mainWnd && a.press >= 0 && !sliders.empty() && i != a.press)
      config(true);
    int pressed = a.press;
    a.press = -1;
    ReleaseCapture();
    if (i >= 0 && i == pressed) {
      if (h == mainWnd)
        for (auto s : sliders)
          if (z >= s.b.top && z <= s.b.bottom && x >= s.b.left &&
              x <= s.b.right) {
            *s.val = 1 + lround((x - s.b.left) / 115 * (s.maximum - 1));
            apply();
            return 0;
          }
      auto fn = a.hits[i].run;
      fn();
    }
    if (IsWindow(h))
      InvalidateRect(h, nullptr, FALSE);
    return 0;
  }
  case WM_RBUTTONUP:
    if (h == mainWnd && page < 0 && z >= 475 && z <= 538 && x >= 50 && x <= 350)
      go(9);
    return 0;
  case WM_CLOSE:
    if (h == popup)
      dismiss();
    else
      exitApp();
    return 0;
  case WM_DESTROY:
    frames.stop(h);
    a.release();
    if (h == popup) {
      popup = nullptr;
      PostMessageW(mainWnd, WM_APP + 4, 0, 0);
    } else {
      Shell_NotifyIconW(NIM_DELETE, &tray);
      UnregisterHotKey(h, 1);
      PostQuitMessage(cli ? problem : 0);
    }
    return 0;
  }
  return DefWindowProcW(h, msg, wp, lp);
}
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR args, int) {
  admin = IsUserAnAdmin();
  S cmd = args;
  if (cmd.starts_with(L"-worker:")) {
    int m = _wtoi(cmd.c_str() + 8);
    return m > 0 && m <= 255 ? perform(m) : 256;
  }
  windowFeatures = featuresForBuild(windowsBuild());
  theme();
  wchar_t buf[32768];
  GetModuleFileNameW(nullptr, buf, 32768);
  exe = buf;
  dir = exe.substr(0, exe.rfind(L'\\') + 1);
  if (GetFileAttributesW((dir + L"portable.flag").c_str()) ==
      INVALID_FILE_ATTRIBUTES) {
    SHGetFolderPathW(nullptr, CSIDL_LOCAL_APPDATA, nullptr, 0, buf);
    dir = S(buf) + L"\\MemReductLiquid\\";
    CreateDirectoryW(dir.c_str(), nullptr);
  }
  ini = dir + L"liquid.ini";
  config(false);
  theme();
  cli = cmd == L"-clean" || cmd == L"-clean:full";
  if (!cmd.empty() && !cli) {
    MessageBoxW(nullptr, L"MemReductLiquid.exe  -clean  |  -clean:full", title,
                MB_OK);
    return 0;
  }
  if (!cli)
    for (HWND existing = nullptr;
         (existing = FindWindowExW(nullptr, existing, cls, nullptr));) {
      if (GetWindowLongW(existing, GWL_EXSTYLE) & WS_EX_TOOLWINDOW)
        continue;
      ShowWindow(existing, SW_RESTORE);
      SetForegroundWindow(existing);
      return 0;
    }
  CoInitialize(nullptr);
  if (!graphics()) {
    error(L"Direct2D / DirectWrite");
    return 1;
  }
  WNDCLASSW wc{};
  wc.hInstance = instance;
  wc.lpfnWndProc = proc;
  wc.lpszClassName = cls;
  wc.hIcon = LoadIconW(instance, MAKEINTRESOURCEW(1));
  wc.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  RegisterClassW(&wc);
  mainWnd =
      CreateWindowExW(0, cls, title, WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU, 0,
                      0, 400, 560, nullptr, nullptr, instance, nullptr);
  if (!mainWnd) {
    error(L"CreateWindow " + n(GetLastError()));
    return 1;
  }
  int s = GetDpiForWindow(mainWnd);
  resize(mainWnd, home,
         max(0, (GetSystemMetrics(SM_CXSCREEN) - 400 * s / 96) / 2),
         max(0, (GetSystemMetrics(SM_CYSCREEN) - 560 * s / 96) / 2));
  taskbar = RegisterWindowMessageW(L"TaskbarCreated");
  page = -1;
  shown = from = mem = sample();
  last = _wtoi64(read(L"last").c_str());
  if (!mem.total) {
    error(L"GlobalMemoryStatusEx / GetPerformanceInfo");
    return 1;
  }
  if (cli) {
    icon();
    clean(3, cmd == L"-clean" ? 231 : 255);
  } else {
    autorun(false);
    hotkey();
    apply();
    tick();
    if (!opt.mini || !added)
      show(-1);
    else
      releaseGraphics();
  }
  int result = frames.run();
  drop(factory);
  drop(fonts);
  CoUninitialize();
  return result;
}
