#pragma once
#include <algorithm>
#include <cmath>
#include <ctime>
#include <d2d1.h>
#include <deque>
#include <dwmapi.h>
#include <dwrite.h>
#include <functional>
#include <psapi.h>
#include <shellapi.h>
#include <shlobj.h>
#include <string>
#include <thread>
#include <vector>
#include <windows.h>
#include <windowsx.h>
#include <winhttp.h>
using namespace std;
using S = wstring;
using U = unsigned long long;
double preciseMs() {
  static double factor = [] {
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    return 1000. / f.QuadPart;
  }();
  LARGE_INTEGER q;
  QueryPerformanceCounter(&q);
  return q.QuadPart * factor;
}
U clockMs() { return U(preciseMs()); }
constexpr auto title = L"Mem Reduct Liquid";
constexpr auto cls = L"Nowhere.MemReductLiquid.1";
HWND mainWnd, popup;
S exe, dir, ini, customFont;
bool admin, ru, dark, opaque, motion, busy, checking, quitting, cli;
int page, menu, source, problem;
U released, resultUntil;
struct Options {
  int theme = 0, lang = 0, eco = 0, top = 0, mini = 0, confirm = 0, updates = 0,
      percent = 0, limit = 90, interval = 0, minutes = 30, mask = 231,
      risky = 0, key = 0, notify = 1, sound = 0, log = 0, span = 1, warn = 70,
      critical = 90, transparent = 0, bgAlert = 1, left = 0, right = 1,
      middle = 2, font = 0, weight = 1;
  bool operator==(const Options &) const = default;
  int colors[4] = {0xffffff, 0x006be0, 0xf88020, 0xe72041};
} opt;
S tr(const wchar_t *r, const wchar_t *e) { return ru ? r : e; }
S n(long long x) { return to_wstring(x); }
S decimal(double v, int places = 1) {
  wchar_t buf[64];
  swprintf(buf, 64, L"%.*f", places, v);
  S s = buf;
  if (ru)
    replace(s.begin(), s.end(), L'.', L',');
  return s;
}
S gb(double bytes, int digits = 1) {
  return decimal(bytes / 1073741824., digits) + tr(L" ГБ", L" GB");
}
S amount(U b) {
  return b >= 1073741824 ? gb(b, 2)
         : b >= 1048576  ? decimal(b / 1048576., 2) + tr(L" МБ", L" MB")
                         : n(b) + tr(L" Б", L" B");
}
void error(S s) {
  if (auto f = _wfopen((dir + L"errors.log").c_str(), L"a, ccs=UTF-8")) {
    fwprintf(f, L"%lld %ls\n", time(nullptr), s.c_str());
    fclose(f);
  }
  MessageBoxW(mainWnd, s.c_str(), title, MB_ICONERROR);
}
bool write(S key, S value) {
  return WritePrivateProfileStringW(L"Liquid", key.c_str(), value.c_str(),
                                    ini.c_str());
}
S read(S key, S fallback = L"") {
  wchar_t b[256];
  GetPrivateProfileStringW(L"Liquid", key.c_str(), fallback.c_str(), b, 256,
                           ini.c_str());
  return b;
}
// Keep the Liquid section backwards compatible and leave history intact.
void config(bool save) {
  static Options saved;
  static S savedPath;
  if (save && savedPath == ini && saved == opt)
    return;
  bool ok = true, complete = true;
  auto item = [&](S key, int &v, int lo = 0, int hi = 1) {
    if (save) {
      S value = n(v);
      if (read(key) != value && !write(key, value))
        ok = false;
    } else {
      S a = read(key);
      wchar_t *end;
      long x = wcstol(a.c_str(), &end, 10);
      if (!a.empty() && !*end && x >= lo && x <= hi)
        v = x;
      else
        complete = false;
    }
  };
#define FIELD(x, ...) item(L## #x, opt.x __VA_OPT__(, ) __VA_ARGS__)
  FIELD(theme, 0, 2);
  FIELD(lang, 0, 2);
  FIELD(eco);
  FIELD(top);
  FIELD(mini);
  FIELD(confirm);
  FIELD(updates);
  FIELD(percent);
  FIELD(limit, 1, 100);
  FIELD(interval);
  FIELD(minutes, 1, 1440);
  FIELD(mask, 1, 255);
  FIELD(risky);
  FIELD(key, 0, 4095);
  FIELD(notify);
  FIELD(sound);
  FIELD(log);
  FIELD(span, 1, 60);
  FIELD(warn, 1, 100);
  FIELD(critical, 1, 100);
  FIELD(transparent);
  FIELD(bgAlert);
  FIELD(left, 0, 4);
  FIELD(right, 0, 4);
  FIELD(middle, 0, 4);
  FIELD(font, 0, 2);
  FIELD(weight);
#undef FIELD
  for (int i = 0; i < 4; i++)
    item(L"color" + n(i), opt.colors[i], 0, 0xffffff);
  if (save) {
    if (read(L"customFont") != customFont && !write(L"customFont", customFont))
      ok = false;
  } else {
    customFont = read(L"customFont");
  }
  if (ok && (save || complete)) {
    saved = opt;
    savedPath = ini;
  } else
    savedPath.clear();
  if (!ok)
    error(
        tr(L"Не удалось сохранить настройки в ", L"Cannot save settings to ") +
        ini);
}
struct Memory {
  double total, used, cache, commit, maxCommit;
  double pct() const { return total ? used * 100 / total : 0; }
  double freePct() const { return total ? (total - used) * 100 / total : 0; }
} mem{}, shown{}, from{};
Memory sample() {
  MEMORYSTATUSEX m{sizeof m};
  PERFORMANCE_INFORMATION p{sizeof p};
  if (!GlobalMemoryStatusEx(&m) || !GetPerformanceInfo(&p, sizeof p))
    return mem;
  return {double(m.ullTotalPhys), double(m.ullTotalPhys - m.ullAvailPhys),
          double(p.SystemCache * p.PageSize),
          double(p.CommitTotal * p.PageSize),
          double(p.CommitLimit * p.PageSize)};
}
struct Point {
  U t;
  double v;
};
deque<Point> graph;
void record(U t, double v) {
  graph.push_back({t, v});
  while (graph.size() > 3601 || t - graph.front().t > 3600000)
    graph.pop_front();
}
long long last;
bool due(int pct, long long seconds) {
  return (opt.percent && pct >= opt.limit && seconds >= 30) ||
         (opt.interval && seconds >= 60 * opt.minutes);
}
S status(int code, U bytes) {
  if (code == 256)
    return tr(L"Нет прав администратора", L"Administrator required");
  if (code == 257)
    return tr(L"Запрос отклонён", L"Request declined");
  if (code == 258)
    return tr(L"Операция уже идёт", L"Already running");
  if (code)
    return tr(L"Ошибка операций ", L"Failed operations ") + n(code);
  return bytes ? tr(L"Освобождено ", L"Freed ") + amount(bytes)
               : tr(L"Без изменений", L"No memory freed");
}
S history(int i) {
  S line = read(L"h" + n(i));
  long long t;
  int src, c;
  U b;
  if (swscanf(line.c_str(), L"%lld %d %d %llu", &t, &src, &c, &b) != 4 ||
      src < 0 || src > 3 || t <= 0 || t > 32500000000LL)
    return L"";
  tm local{};
  if (localtime_s(&local, &t))
    return L"";
  wchar_t date[40];
  wcsftime(date, 40, ru ? L"%d.%m.%y %H:%M" : L"%y-%m-%d %H:%M", &local);
  S types[] = {tr(L"Вручную", L"Manual"), tr(L"Авто", L"Auto"),
               tr(L"Клавиши", L"Hotkey"), tr(L"Команда", L"CLI")};
  return S(date) + L"   " + types[src] + L"   " + status(c, b) +
         (c && b ? L"  " + amount(b) : L"");
}
void remember() {
  last = time(nullptr);
  write(L"last", n(last));
  for (int i = 9; i > 0; i--)
    write(L"h" + n(i), read(L"h" + n(i - 1)));
  write(L"h0",
        n(last) + L" " + n(source) + L" " + n(problem) + L" " + n(released));
  if (opt.log)
    if (auto f = _wfopen((dir + L"results.log").c_str(), L"a, ccs=UTF-8")) {
      fwprintf(f, L"%ls\n", history(0).c_str());
      fclose(f);
    }
}
