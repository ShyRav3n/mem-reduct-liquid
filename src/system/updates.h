#pragma once
#include "model.h"
constexpr auto repo = L"https://github.com/nowheremarius/mem-reduct-liquid";
void browse(S link) {
  ShellExecuteW(nullptr, L"open", link.c_str(), nullptr, nullptr, SW_SHOW);
}
S jsonString(const S &data, S key) {
  auto i = data.find(L"\"" + key + L"\"");
  if (i == S::npos)
    return {};
  i = data.find(L':', i + key.size() + 2);
  if (i == S::npos)
    return {};
  i = data.find_first_not_of(L" \t\r\n", i + 1);
  if (i == S::npos || data[i] != L'"')
    return {};
  S value;
  while (++i < data.size() && data[i] != L'"' && value.size() < 1500) {
    wchar_t c = data[i];
    if (c == L'\\' && ++i < data.size()) {
      c = data[i];
      if (c == L'n')
        c = L'\n';
      if (c == L'r')
        continue;
      if (c == L'u' && i + 4 < data.size()) {
        c = wcstoul(data.substr(i + 1, 4).c_str(), nullptr, 16);
        i += 4;
      }
    }
    value += c;
  }
  return value;
}
bool newer(S version) {
  int a = 0, b = 0, c = 0;
  auto i = version.find_first_of(L"0123456789");
  return i != S::npos &&
         swscanf(version.c_str() + i, L"%d.%d.%d", &a, &b, &c) == 3 &&
         (a > 1 || (a == 1 && (b > 1 || (b == 1 && c > 0))));
}
S fetch() {
  auto h =
      WinHttpOpen(L"MemReductLiquid/1.1", WINHTTP_ACCESS_TYPE_AUTOMATIC_PROXY,
                  nullptr, nullptr, 0);
  if (!h)
    return {};
  WinHttpSetTimeouts(h, 4000, 4000, 4000, 6000);
  auto c = WinHttpConnect(h, L"api.github.com", 443, 0);
  auto r = c ? WinHttpOpenRequest(
                   c, L"GET",
                   L"/repos/nowheremarius/mem-reduct-liquid/releases/latest",
                   nullptr, nullptr, nullptr, WINHTTP_FLAG_SECURE)
             : nullptr;
  string bytes;
  if (r && WinHttpSendRequest(r, nullptr, 0, nullptr, 0, 0, 0) &&
      WinHttpReceiveResponse(r, nullptr)) {
    DWORD count;
    char buf[8192];
    while (bytes.size() < 1048576 &&
           WinHttpReadData(r, buf, sizeof buf, &count) && count)
      bytes.append(buf, count);
  }
  if (r)
    WinHttpCloseHandle(r);
  if (c)
    WinHttpCloseHandle(c);
  WinHttpCloseHandle(h);
  S data(bytes.size(), 0);
  data.resize(MultiByteToWideChar(CP_UTF8, 0, bytes.data(), bytes.size(),
                                  data.data(), data.size()));
  return data;
}
void check(bool manual) {
  if (checking)
    return;
  checking = true;
  thread([manual] {
    auto data = fetch();
    S tag = jsonString(data, L"tag_name");
    auto msg = new S(tag.empty()  ? L""
                     : newer(tag) ? tag + L"\n\n" + jsonString(data, L"body")
                                  : L"=");
    if (!PostMessageW(mainWnd, WM_APP + 3, manual, (LPARAM)msg))
      delete msg;
  }).detach();
}
