#pragma once
#include "model.h"
#include "windows_compat.h"
bool contrast;
DWORD personalization(const wchar_t *name) {
  DWORD value = 1, len = 4;
  RegGetValueW(
      HKEY_CURRENT_USER,
      L"Software\\Microsoft\\Windows\\CurrentVersion\\Themes\\Personalize",
      name, RRF_RT_REG_DWORD, nullptr, &value, &len);
  return value;
}
void theme() {
  ru = opt.lang ? opt.lang == 1
                : PRIMARYLANGID(GetUserDefaultUILanguage()) == LANG_RUSSIAN;
  HIGHCONTRASTW hc{sizeof hc};
  SystemParametersInfoW(SPI_GETHIGHCONTRAST, sizeof hc, &hc, 0);
  contrast = hc.dwFlags & HCF_HIGHCONTRASTON;
  dark = contrast    ? GetGValue(GetSysColor(COLOR_WINDOW)) < 128
         : opt.theme ? opt.theme == 2
                     : !personalization(L"AppsUseLightTheme");
  BOOL anim = TRUE;
  SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &anim, 0);
  motion = anim && !opt.eco && !contrast;
  opaque = !windowFeatures.backdrop || opt.eco || contrast ||
           !personalization(L"EnableTransparency");
}
void glass(HWND h, float scale, int w, int height) {
  int radius = round((w == 400 ? 68 : 42) * scale);
  SetWindowRgn(h,
               CreateRoundRectRgn(0, 0, round(w * scale) + 1,
                                  round(height * scale) + 1, radius, radius),
               TRUE);
  if (windowFeatures.modern) {
    BOOL d = dark;
    DwmSetWindowAttribute(h, DWMWA_USE_IMMERSIVE_DARK_MODE, &d, sizeof d);
  }
  if (!windowFeatures.backdrop) {
    opaque = true;
    return;
  }
  int type = opaque ? 1 : 3;
  MARGINS m{-1};
  DwmExtendFrameIntoClientArea(h, &m);
  if (FAILED(DwmSetWindowAttribute(h, DWMWA_SYSTEMBACKDROP_TYPE, &type,
                                   sizeof type)))
    opaque = true;
}
U transition, change, hoverStart, toggleStart, themeStart, pressStart;
int togglePage = -1;
float toggleY = -1;
double progress(U start, double duration) {
  return motion ? min(1., (clockMs() - start) / duration) : 1;
}
double spring(double t) {
  return t >= 1 ? 1 : 1 - exp(-5.4 * t) * (cos(5.5 * t) + .98 * sin(5.5 * t));
}
