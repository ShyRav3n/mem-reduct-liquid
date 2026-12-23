#pragma once
#include "theme.h"
using namespace D2D1;
using R = D2D1_RECT_F;
using P = D2D1_POINT_2F;
using C = ColorF;
using Action = function<void()>;
ID2D1Factory *factory;
IDWriteFactory *fonts;
template <class T> void drop(T *&o) {
  if (o)
    o->Release();
  o = nullptr;
}
struct Hit {
  R box;
  S name;
  Action run;
};
struct View {
  int w = 400, h = 560, hover = -1, press = -1, focus = -1;
  float scale = 1;
  ID2D1HwndRenderTarget *rt = nullptr;
  ID2D1SolidColorBrush *ink = nullptr;
  vector<Hit> hits;
  ID2D1BitmapRenderTarget *layer = nullptr;
  ID2D1Bitmap *bitmap = nullptr;
  struct DashboardState {
    long arc, used, available, cache;
    int hover, press, focus;
    bool dark, opaque, ru, busy, result;
    bool operator==(const DashboardState &) const = default;
  };
  DashboardState stamp{};
  bool retained = false, canRetain = true;
  struct Format {
    float size;
    int weight, align;
    IDWriteTextFormat *text;
  };
  vector<Format> formats;
  void release() {
    drop(bitmap);
    drop(layer);
    retained = false;
    for (auto &f : formats)
      drop(f.text);
    formats.clear();
    drop(ink);
    drop(rt);
    hits.clear();
  }
  int at(float x, float y) {
    for (int i = int(hits.size()) - 1; i >= 0; i--) {
      auto b = hits[i].box;
      if (x >= b.left && x <= b.right && y >= b.top && y <= b.bottom)
        return i;
    }
    return -1;
  }
  void reset() {
    focus = hover = press = -1;
    hits.clear();
  }
} home, fly;
View *v;
ID2D1RenderTarget *canvas;
int fg, blue;
R box(float x, float y, float w, float h) { return RectF(x, y, x + w, y + h); }
auto brush(int rgb, float alpha = 1) {
  v->ink->SetColor(C(rgb, alpha));
  return v->ink;
}
void rect(R b, float r, int rgb, float a = 1, float border = 0) {
  auto rr = RoundedRect(b, r, r);
  if (border)
    canvas->DrawRoundedRectangle(rr, brush(rgb, a), border);
  else
    canvas->FillRoundedRectangle(rr, brush(rgb, a));
}
void line(float x, float y, float xx, float yy, int rgb, float width = 1,
          float alpha = 1) {
  canvas->DrawLine({x, y}, {xx, yy}, brush(rgb, alpha), width);
}
ID2D1LinearGradientBrush *gradient(P a, P b,
                                   initializer_list<D2D1_GRADIENT_STOP> stops) {
  ID2D1GradientStopCollection *set = nullptr;
  ID2D1LinearGradientBrush *g = nullptr;
  if (SUCCEEDED(canvas->CreateGradientStopCollection(stops.begin(),
                                                     stops.size(), &set))) {
    canvas->CreateLinearGradientBrush(LinearGradientBrushProperties(a, b), set,
                                      &g);
    set->Release();
  }
  return g;
}
void label(const S &s, R b, float size, int weight = 400, int align = 0,
           int color = -1, float alpha = 1) {
  IDWriteTextFormat *f = nullptr;
  for (auto &item : v->formats)
    if (item.size == size && item.weight == weight && item.align == align) {
      f = item.text;
      break;
    }
  if (!f) {
    if (FAILED(fonts->CreateTextFormat(
            customFont.empty() ? windowFeatures.font : customFont.c_str(),
            nullptr, (DWRITE_FONT_WEIGHT)weight,
            DWRITE_FONT_STYLE_NORMAL, DWRITE_FONT_STRETCH_NORMAL, size, L"",
            &f)))
      return;
    f->SetTextAlignment(align < 0   ? DWRITE_TEXT_ALIGNMENT_LEADING
                        : align > 0 ? DWRITE_TEXT_ALIGNMENT_TRAILING
                                    : DWRITE_TEXT_ALIGNMENT_CENTER);
    f->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
    f->SetWordWrapping(DWRITE_WORD_WRAPPING_NO_WRAP);
    v->formats.push_back({size, weight, align, f});
  }
  canvas->DrawText(s.c_str(), s.size(), f, b,
                   brush(color < 0 ? fg : color, alpha));
}
int hit(R b, S name, Action run, float r = 11) {
  int i = v->hits.size();
  v->hits.push_back({b, name, run});
  if (v->hover == i || v->press == i)
    rect(b, r, fg, v->press == i ? .15 : .07 * progress(hoverStart, 270));
  return i;
}
void chip(float x, float y, int color) {
  rect(box(x - 8, y - 8, 16, 16), 2, color, 1, 2);
  for (int i = -5; i <= 5; i += 5)
    for (int j : {-1, 1}) {
      line(x + i, y + 8 * j, x + i, y + 12 * j, color, 2);
      line(x + 8 * j, y + i, x + 12 * j, y + i, color, 2);
    }
}
void closeGlyph(float x, float y) {
  line(x - 5, y - 5, x + 5, y + 5, fg, 1.45);
  line(x - 5, y + 5, x + 5, y - 5, fg, 1.45);
}
void gear(float x, float y) {
  for (int i = 0; i < 8; i++) {
    float a = i * .785398f;
    line(x + 5.6 * cosf(a), y + 5.6 * sinf(a), x + 7.6 * cosf(a),
         y + 7.6 * sinf(a), fg, 2.45);
  }
  for (float r : {2.1f, 5.55f})
    canvas->DrawEllipse(Ellipse({x, y}, r, r), brush(fg), 1.4);
}
void arc(float radius, float width, double fraction, int rgb, float alpha) {
  P center{200, 188};
  auto pen = brush(rgb, alpha);
  if (fraction >= .99999) {
    canvas->DrawEllipse(Ellipse(center, radius, radius), pen, width);
    return;
  }
  if (fraction <= 0)
    return;
  ID2D1PathGeometry *g = nullptr;
  ID2D1GeometrySink *s = nullptr;
  if (FAILED(factory->CreatePathGeometry(&g)))
    return;
  if (SUCCEEDED(g->Open(&s))) {
    double a = 6.283185307 * fraction;
    P start{200, 188 - radius},
        end{float(200 + radius * sin(a)), float(188 - radius * cos(a))};
    s->BeginFigure(start, D2D1_FIGURE_BEGIN_HOLLOW);
    s->AddArc(
        ArcSegment(end, {radius, radius}, 0, D2D1_SWEEP_DIRECTION_CLOCKWISE,
                   fraction > .5 ? D2D1_ARC_SIZE_LARGE : D2D1_ARC_SIZE_SMALL));
    s->EndFigure(D2D1_FIGURE_END_OPEN);
    s->Close();
    canvas->DrawGeometry(g, pen, width);
    for (P p : {start, end})
      canvas->FillEllipse(Ellipse(p, width / 2, width / 2), pen);
    drop(s);
  }
  drop(g);
}
void gauge() {
  arc(108, 17, 1, dark ? 0x9bcaff : 0xffffff, .2);
  arc(116.5, 1, 1, 0xffffff, .6);
  arc(99.5, 1, 1, 0xffffff, .3);
  double p = shown.freePct() / 100;
  double avail = shown.total - shown.used;
  arc(108, 18, p, 0x84eaff, 1);
  arc(108, 16.5, p, 0x00baff, 1);
  for (int i = 0; i < 7; i++)
    arc(107.6, 15 - 2 * i, p, 0x0062f4, .32);
  arc(115, .9, p, 0x92ffff, .6);
  label(n(lround(shown.freePct())) + L"%", box(0, 132, 400, 86), 64, 700);
  label(gb(avail).substr(0, gb(avail).size() - 3) +
            tr(L" из ", L" of ") +
            gb(shown.total, abs(round(shown.total / 1073741824.) -
                                shown.total / 1073741824.) < .08
                                ? 0
                                : 1),
        box(0, 206, 400, 35), 20, 600, 0, fg, .72);
}
// Keep a sample in reserve. The viewport moves on the monotonic clock,
// independently of WM_TIMER jitter. No extrapolation beyond the latest sample.
void chart(R b) {
  if (graph.empty())
    return;
  double end = graph.back().t, range = opt.span * 60000.;
  if (motion && graph.size() > 1)
    end = clamp(double(clockMs()) - 1120., double(graph.front().t), end);
  double low = 100, high = 0;
  static vector<Point> samples;
  static U latest = 0;
  static int lastSpan = 0;
  if (latest != graph.back().t || lastSpan != opt.span || samples.empty()) {
    latest = graph.back().t;
    lastSpan = opt.span;
    samples.clear();
    for (size_t i = 0; i < graph.size(); i++) {
      auto a = graph[i];
      if (a.t < end - range - 20000)
        continue;
      double sum = 0, weight = 0;
      int radius = min(24, 2 + opt.span);
      for (int k = -radius; k <= radius; k++) {
        auto j = int(i) + k;
        if (j < 0 || j >= int(graph.size()))
          continue;
        double w = radius + 1 - abs(k);
        sum += graph[j].v * w;
        weight += w;
      }
      a.v = sum / weight;

      if (!samples.empty() && a.t - samples.back().t < range / 500 &&
          i + 1 < graph.size())
        continue;
      samples.push_back(a);
    }
  }
  if (samples.empty())
    return;
  for (auto a : samples)
    if (a.t >= end - range) {
      low = min(low, a.v);
      high = max(high, a.v);
    }
  double target = clamp((low + high) * .5, 1.5, 98.5),
         span = max(3., (high - low) * 1.3);
  struct Axis {
    double center = 0, extent = 0;
    U time = 0;
  };
  static Axis axes[2];
  auto &axis = axes[v == &fly];
  U now = clockMs();
  double blend =
      motion && axis.time ? 1 - exp(-double(now - axis.time) / 650.) : 1;
  axis.center += (target - axis.center) * blend;
  axis.extent += (span - axis.extent) * blend;
  axis.time = now;
  vector<P> pts;
  pts.reserve(samples.size());
  for (auto a : samples)
    pts.push_back({float(b.right - (end - a.t) / range * (b.right - b.left)),
                   float(b.bottom - (.5 + (a.v - axis.center) / axis.extent) *
                                        (b.bottom - b.top))});
  canvas->PushAxisAlignedClip(b, D2D1_ANTIALIAS_MODE_ALIASED);
  auto slope = [](P a, P b) { return (b.y - a.y) / max(.001f, b.x - a.x); };
  auto tangent = [&](size_t i) {
    if (!i || i + 1 >= pts.size())
      return 0.f;
    float a = slope(pts[i - 1], pts[i]), z = slope(pts[i], pts[i + 1]);
    return a * z <= 0 ? 0.f : 2 * a * z / (a + z);
  };
  for (bool fill : {true, false}) {
    ID2D1PathGeometry *g = nullptr;
    ID2D1GeometrySink *s = nullptr;
    if (FAILED(factory->CreatePathGeometry(&g)))
      break;
    if (SUCCEEDED(g->Open(&s))) {
      s->BeginFigure(pts.front(), D2D1_FIGURE_BEGIN_FILLED);
      for (size_t i = 1; i < pts.size(); i++) {
        auto a = pts[i - 1], z = pts[i];
        float dx = (z.x - a.x) / 3;
        s->AddBezier(BezierSegment({a.x + dx, a.y + tangent(i - 1) * dx},
                                   {z.x - dx, z.y - tangent(i) * dx}, z));
      }
      if (fill) {
        s->AddLine({pts.back().x, b.bottom});
        s->AddLine({pts.front().x, b.bottom});
      }
      s->EndFigure(fill ? D2D1_FIGURE_END_CLOSED : D2D1_FIGURE_END_OPEN);
      s->Close();
      drop(s);
      if (fill) {
        auto grad = gradient({0, b.top}, {0, b.bottom},
                             {{0, C(0x008aff, .58f)}, {1, C(0x008aff, .01f)}});
        if (grad)
          canvas->FillGeometry(g, grad);
        drop(grad);
      } else
        canvas->DrawGeometry(g, brush(blue), 1.55);
    }
    drop(g);
  }
  canvas->PopAxisAlignedClip();
  if (pts.size() == 1)
    canvas->FillEllipse(Ellipse(pts[0], 2.2, 2.2), brush(blue));
}
void capsule(R b, Action action) {
  bool result = clockMs() < resultUntil;
  S name = busy     ? tr(L"Очистка…", L"Cleaning…")
           : result ? status(problem, released)
                    : tr(L"Очистить память", L"Clean memory");
  int i = busy ? -1
               : hit({b.left - 4, b.top - 4, b.right + 4, b.bottom + 4}, name,
                     action, 32);
  float d = i < 0           ? 0
            : v->press == i ? 3 * spring(progress(pressStart, 280))
            : v->hover == i ? -1.5 * spring(progress(hoverStart, 350))
                            : 0;
  b.left += d;
  b.right -= d;
  b.top += d;
  b.bottom -= d;
  float r = (b.bottom - b.top) / 2;
  bool success = result && !problem && released;
  int base = success ? 0x008453
             : dark  ? 0x004bd2
                     : 0x0069ed,
      light = success ? 0x21d29d : 0x1199ff;
  if (!opt.eco)
    for (int j = 1; j <= 7; j++)
      rect({b.left - j, b.top + 4 - j * .4f, b.right + j, b.bottom + 4 + j},
           r + j, base, .025);
  auto grad = gradient({0, b.top}, {0, b.bottom},
                       {{0, C(0x8beaffu)},
                        {.07f, C(light)},
                        {.43f, C(base)},
                        {.82f, C(base)},
                        {1, C(light)}});
  if (grad)
    canvas->FillRoundedRectangle(RoundedRect(b, r, r), grad);
  drop(grad);
  auto shine = gradient({b.left, b.top}, {b.left + r * .7f, b.bottom},
                        {{0, C(0xffffff, .68f)},
                         {.42f, C(0xffffff, .025f)},
                         {.83f, C(0x00afff, 0.f)},
                         {1, C(0x00aaff, .15f)}});
  if (shine)
    canvas->FillRoundedRectangle(RoundedRect(b, r, r), shine);
  drop(shine);
  rect(b, r, 0xbeffff, .78, 1);
  if (busy)
    rect(b, r, 0x434e72, .5);
  if (success) {
    float x = b.left + 21, y = (b.top + b.bottom) / 2;
    line(x - 6, y, x - 2, y + 5, 0xffffff, 2);
    line(x - 2, y + 5, x + 6, y - 5, 0xffffff, 2);
    b.left += 16;
  }
  label(name, b, v == &fly ? 13 : result ? 15 : 18, 650, 0, 0xffffff);
}
void surface() {
  float w = v->w, h = v->h, r = w == 400 ? 34 : 21;
  fg = dark ? 0xf9fbff : 0x0a1422;
  blue = dark ? 0x58c6ff : 0x007afa;
  canvas->Clear(C(dark ? 0x101e33 : 0xd9e8f9, opaque ? 1.f : .74f));
  if (!contrast && !opt.eco) {
    auto wash = gradient({0, 0}, {0, h},
                         {{0, C(0xffffff, dark ? .045f : .24f)},
                          {1, C(0x739cce, dark ? .025f : .08f)}});
    if (wash)
      canvas->FillRectangle(box(0, 0, w, h), wash);
    drop(wash);
  }
  rect(box(1, 1, w - 2, h - 2), r - 1, 0xffffff, dark ? .25f : .67f, 1);
}
