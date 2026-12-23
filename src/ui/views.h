#pragma once
#include "frames.h"
#include "settings.h"
void dashboard(bool graphVisible = true) {
  sliders.clear();
  Matrix3x2F layout;
  canvas->GetTransform(&layout);
  canvas->SetTransform(Matrix3x2F::Scale(.75f, .75f, {41, 35}) * layout);
  chip(41, 35, fg);
  canvas->SetTransform(layout);
  label(title, box(61, 14, 192, 42), 16, 600, -1);
  hit(box(265, 16, 38, 38), category(0), [] { go(0); }, 14);
  gear(284, 35);
  hit(
      box(304, 16, 38, 38), tr(L"Свернуть", L"Minimize"),
      [] { ShowWindow(mainWnd, SW_MINIMIZE); }, 14);
  line(317, 35, 329, 35, fg, 1.45);
  hit(
      box(343, 16, 38, 38), tr(L"Закрыть", L"Close"),
      [] { PostMessageW(mainWnd, WM_CLOSE, 0, 0); }, 14);
  closeGlyph(362, 35);
  gauge();
  hit(box(27, 312, 346, 66), category(11), [] { go(11); });
  if (graphVisible)
    chart(box(33, 316, 334, 62));
  hit(box(24, 380, 352, 82), category(10), [] { go(10); });
  for (int i = 0; i < 2; i++) {
    int z = 379 + i * 42;
    line(32, z, 368, z, fg, .7, .18);
    label(i ? tr(L"Кэш", L"Cache") : tr(L"Доступно", L"Available"),
          box(32, z, 200, 42), 16.5, 500, -1);
    label(gb(i ? mem.cache : shown.total - shown.used), box(200, z, 168, 42),
          16.5, 600, 1);
  }
  capsule(box(56, 481, 288, 50), [] { clean(); });
}
void panel() {
  auto open = []() {
    dismiss();
    show(-1);
  };
  auto prefs = []() {
    dismiss();
    show(0);
  };
  auto clear = []() {
    dismiss();
    clean();
  };
  if (!menu) {
    label(n(lround(mem.freePct())) + L"%", box(20, 10, 110, 54), 34, 700, -1);
    label(gb(mem.total - mem.used) + L" / " + gb(mem.total), box(95, 14, 164, 50), 15, 550, 1);
    chart(box(21, 72, 238, 49));
    capsule(box(40, 140, 200, 36), clear);
    hit(box(16, 187, 190, 40), title, open);
    label(title, box(26, 187, 180, 40), 14.5, 600, -1);
    hit(box(218, 187, 44, 40), category(0), prefs);
    gear(240, 207);
  } else {
    int z = 12;
    auto item = [&](S name, Action fn) {
      auto b = box(10, z, 260, 40);
      hit(b, name, fn);
      label(name, box(22, z, 240, 40), 14.5, 500, -1);
      z += 40;
    };
    item(title, open);
    item(tr(L"Очистить память", L"Clean memory"), clear);
    item(tr(L"Автоочистка", L"Auto cleanup"), [] {
      dismiss();
      show(2);
    });
    item(category(0), prefs);
    item(category(7), [] {
      dismiss();
      show(7);
    });
    item(tr(L"Выход", L"Exit"), exitApp);
  }
}
bool cachedDashboard() {
  if (!v->layer && FAILED(v->rt->CreateCompatibleRenderTarget(&v->layer)))
    return false;
  auto tenths = [](double bytes) { return lround(bytes * 10 / 1073741824.); };
  View::DashboardState key{lround(shown.freePct() * 30),
                           tenths(shown.used),
                           tenths(shown.total - shown.used),
                           tenths(mem.cache),
                           v->hover,
                           v->press,
                           v->focus,
                           dark,
                           opaque,
                           ru,
                           busy,
                           clockMs() < resultUntil};
  if (v->stamp != key || !v->bitmap || v->hits.empty() || !v->retained ||
      progress(hoverStart, 350) < 1 || progress(pressStart, 280) < 1) {
    v->retained = false;
    drop(v->bitmap);
    v->hits.clear();
    canvas = v->layer;
    canvas->BeginDraw();
    canvas->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
    surface();
    dashboard(false);
    auto result = canvas->EndDraw();
    canvas = v->rt;
    if (FAILED(result) || FAILED(v->layer->GetBitmap(&v->bitmap)))
      return false;
    v->stamp = key;
  }
  return true;
}
bool graphics() {
  if (!factory &&
      FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, &factory)))
    return false;
  if (!fonts && FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_ISOLATED,
                                           __uuidof(IDWriteFactory),
                                           (IUnknown **)&fonts)))
    return false;
  return true;
}
void paint(HWND hwnd, View &view) {
  if (!graphics()) {
    error(L"Direct2D / DirectWrite");
    PostQuitMessage(1);
    return;
  }
  v = &view;
  if (!v->rt) {
    RECT rc;
    GetClientRect(hwnd, &rc);
    auto props = RenderTargetProperties(
        D2D1_RENDER_TARGET_TYPE_DEFAULT,
        PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM,
                    windowFeatures.backdrop ? D2D1_ALPHA_MODE_PREMULTIPLIED
                                            : D2D1_ALPHA_MODE_IGNORE),
        96 * v->scale, 96 * v->scale);
    auto hp = HwndRenderTargetProperties(
        hwnd, SizeU(rc.right, rc.bottom),
        D2D1_PRESENT_OPTIONS(D2D1_PRESENT_OPTIONS_IMMEDIATELY |
                             D2D1_PRESENT_OPTIONS_RETAIN_CONTENTS));
    if (FAILED(factory->CreateHwndRenderTarget(props, hp, &v->rt))) {
      v->canRetain = false;
      hp.presentOptions = D2D1_PRESENT_OPTIONS_NONE;
      props.type = D2D1_RENDER_TARGET_TYPE_SOFTWARE;
      props.pixelFormat.alphaMode = D2D1_ALPHA_MODE_IGNORE;
      opaque = true;
      if (FAILED(factory->CreateHwndRenderTarget(props, hp, &v->rt))) {
        error(tr(L"Ошибка Direct2D", L"Direct2D failed"));
        PostQuitMessage(1);
        return;
      }
    }
    if (FAILED(v->rt->CreateSolidColorBrush(C(0xffffffu), &v->ink))) {
      v->release();
      return;
    }
    v->rt->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
  }
  canvas = v->rt;
#ifdef LIQUID_BENCH
  static double start = 0, previous = 0, worst = 0;
  static int count = 0;
  if (hwnd == mainWnd && graph.size() > 2) {
    double stamp = preciseMs();
    if (!count)
      start = previous = stamp;
    worst = max(worst, stamp - previous);
    previous = stamp;
    if (++count == 1201) {
      if (auto f = _wfopen((dir + L"bench.txt").c_str(), L"w")) {
        fwprintf(f, L"1200 intervals %.3f ms, %.2f fps, max %.2f ms",
                 stamp - start, 1200000 / (stamp - start), worst);
        fclose(f);
      }
    }
  }
#endif
  double t = progress(transition, 620);
  bool scrolling = motion && graph.size() > 1 &&
                   (hwnd == popup ? !menu : page < 0) &&
                   clockMs() < graph.back().t + 1120;
  bool active =
      progress(toggleStart, 430) < 1 || progress(themeStart, 560) < 1 ||
      progress(pressStart, 280) < 1 || t < 1 || progress(hoverStart, 350) < 1 ||
      (page < 0 && hwnd == mainWnd && abs(mem.pct() - from.pct()) > .15 &&
       progress(change, 850) < 1);
  if (active || scrolling)
    frames.request(hwnd, active ? 0. : min(100., 50. * opt.span / v->scale));
  bool cached = scrolling && hwnd == mainWnd && t >= 1 && cachedDashboard();
  canvas->BeginDraw();
  if (cached) {
    bool partial = v->canRetain && v->retained && v->focus < 0 && opaque;
    if (partial)
      canvas->PushAxisAlignedClip(box(30, 313, 340, 65.5),
                                  D2D1_ANTIALIAS_MODE_ALIASED);
    canvas->Clear(C(0, 0.f));
    canvas->DrawBitmap(v->bitmap);
    chart(box(33, 316, 334, 62));
    if (partial)
      canvas->PopAxisAlignedClip();
    v->retained = true;
  } else {
    v->retained = false;
    v->hits.clear();
    surface();
    canvas->SetTransform(Matrix3x2F::Translation(0, (1 - spring(t)) * 18));
    if (hwnd == popup)
      panel();
    else if (page < 0)
      dashboard();
    else {
      if (page == 11) {
        canvas->SetTransform(Matrix3x2F::Identity());
        dashboard(false);
        v->hits.clear();
        canvas->SetTransform(Matrix3x2F::Translation(0, (1 - spring(t)) * 12));
      }
      settings();
    }
  }
  if (progress(themeStart, 560) < 1)
    rect(box(0, 0, v->w, v->h), 32, dark ? 0xcde6ff : 0x0b1c34,
         .48 * (1 - progress(themeStart, 560)));
  if (v->focus >= 0 && v->focus < int(v->hits.size()))
    rect(v->hits[v->focus].box, 10, fg, .85, 1.7);
  canvas->SetTransform(Matrix3x2F::Identity());
  if (FAILED(canvas->EndDraw())) {
    v->release();
    InvalidateRect(hwnd, nullptr, FALSE);
  }
}
