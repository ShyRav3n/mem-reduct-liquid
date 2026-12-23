#pragma once
#include "model.h"
NOTIFYICONDATAW tray{sizeof tray};
bool added;
int previousPct = -1;
UINT taskbar;
const wchar_t *faces[] = {L"Segoe UI", L"Arial", L"Consolas"};
void icon(bool force = false) {
  int pct = lround(mem.freePct());
  int usedPct = lround(mem.pct());
  if (added && previousPct == pct && !force)
    return;
  previousPct = pct;
  int size = GetSystemMetricsForDpi(SM_CXSMICON, GetDpiForSystem());
  HDC dc = CreateCompatibleDC(nullptr);
  BITMAPINFO bi{};
  bi.bmiHeader = {sizeof(BITMAPINFOHEADER), size, -size, 1, 32, BI_RGB};
  DWORD *pixels = nullptr;
  auto bmp =
      CreateDIBSection(dc, &bi, DIB_RGB_COLORS, (void **)&pixels, nullptr, 0);
  if (!bmp) {
    DeleteDC(dc);
    return;
  }
  auto old = SelectObject(dc, bmp);
  auto font = CreateFontW(-int(size * (pct == 100 ? .83 : 1.10)), 0, 0, 0,
                          opt.weight ? 700 : 500, 0, 0, 0, DEFAULT_CHARSET, 0,
                          0, ANTIALIASED_QUALITY, 0, customFont.empty() ? faces[opt.font] : customFont.c_str());
  auto original = SelectObject(dc, font);
  SetTextColor(dc, 0xffffff);
  SetBkColor(dc, 0);
  RECT b{0, 0, size, size};
  DrawTextW(dc, n(pct).c_str(), -1, &b, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
  GdiFlush();
  int alert = usedPct >= opt.critical ? 3 : usedPct >= opt.warn ? 2 : 0;
  DWORD text = opt.colors[alert && !opt.bgAlert ? alert : 0],
        bg = opt.colors[alert && opt.bgAlert ? alert : 1];
  for (int i = 0; i < size * size; i++) {
    int a = pixels[i] & 255;
    int x = min(i % size, size - 1 - i % size),
        y = min(i / size, size - 1 - i / size);
    bool clear =
        (opt.transparent && !(alert && opt.bgAlert)) || x + y < size / 8;
    DWORD out = DWORD(clear ? a : 255) << 24;
    for (int k : {0, 8, 16})
      out |=
          (((text >> k & 255) * a + (clear ? 0 : (bg >> k & 255) * (255 - a))) /
           255)
          << k;
    pixels[i] = out;
  }
  SelectObject(dc, original);
  SelectObject(dc, old);
  auto mask = CreateBitmap(size, size, 1, 1, nullptr);
  ICONINFO ii{TRUE, 0, 0, mask, bmp};
  auto ic = CreateIconIndirect(&ii);
  DeleteObject(mask);
  DeleteObject(bmp);
  DeleteObject(font);
  DeleteDC(dc);
  tray.hWnd = mainWnd;
  tray.uID = 1;
  tray.uFlags = NIF_ICON | NIF_TIP | NIF_MESSAGE;
  tray.uCallbackMessage = WM_APP + 1;
  tray.hIcon = ic;
  wcscpy_s(tray.szTip, (S(title) + L"   " + n(pct) + L"%").c_str());
  added = Shell_NotifyIconW(added ? NIM_MODIFY : NIM_ADD, &tray);
  DestroyIcon(ic);
  tray.hIcon = nullptr;
}
void notify() {
  if (!opt.notify)
    return;
  tray.uFlags = NIF_INFO;
  tray.dwInfoFlags =
      (problem ? NIIF_ERROR : NIIF_INFO) | (opt.sound ? 0 : NIIF_NOSOUND);
  wcscpy_s(tray.szInfoTitle, title);
  wcscpy_s(tray.szInfo, status(problem, released).c_str());
  Shell_NotifyIconW(NIM_MODIFY, &tray);
}
bool startup;
constexpr auto runKey = L"Software\\Microsoft\\Windows\\CurrentVersion\\Run";
void autorun(bool change) {
  S cmd = L"\"" + exe + L"\"";
  if (change) {
    LSTATUS result =
        startup
            ? RegDeleteKeyValueW(HKEY_CURRENT_USER, runKey, L"MemReductLiquid")
            : RegSetKeyValueW(HKEY_CURRENT_USER, runKey, L"MemReductLiquid",
                              REG_SZ, cmd.c_str(), (cmd.size() + 1) * 2);
    if (result)
      error(tr(L"Ошибка автозагрузки", L"Startup registration failed"));
  }
  wchar_t buf[2048]{};
  DWORD len = sizeof buf;
  startup = RegGetValueW(HKEY_CURRENT_USER, runKey, L"MemReductLiquid",
                         RRF_RT_REG_SZ, nullptr, buf, &len) == 0 &&
            cmd == buf;
}
bool captureKey, shortcutUnavailable;
void hotkey() {
  shortcutUnavailable = false;
  UnregisterHotKey(mainWnd, 1);
  if (opt.key && !RegisterHotKey(mainWnd, 1, MOD_NOREPEAT | (opt.key >> 8),
                                 opt.key & 255)) {
    shortcutUnavailable = true;
    error(tr(L"Комбинация занята", L"Shortcut unavailable"));
  }
}
S keyName() {
  if (captureKey)
    return tr(L"Нажмите клавиши", L"Press shortcut");
  if (shortcutUnavailable)
    return tr(L"Занято", L"Unavailable");
  if (!opt.key)
    return tr(L"Выкл.", L"Off");
  wchar_t key[64]{};
  GetKeyNameTextW(MapVirtualKeyW(opt.key & 255, 0) << 16, key, 64);
  return S(opt.key & 512 ? L"Ctrl+" : L"") + (opt.key & 256 ? L"Alt+" : L"") +
         (opt.key & 1024 ? L"Shift+" : L"") + key;
}
