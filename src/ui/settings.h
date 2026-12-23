#pragma once
#include "cleanup.h"
#include "render.h"
#include "tray.h"
#include "updates.h"
void apply();
void show(int);
void exitApp();
void dismiss();
void go(int p) {
  page = p;
  captureKey = false;
  home.reset();
  transition = clockMs();
  InvalidateRect(mainWnd, nullptr, FALSE);
}
S category(int i) {
  S names[] = {tr(L"Настройки", L"Settings"),
               tr(L"Общие", L"General"),
               tr(L"Память", L"Memory"),
               tr(L"Внешний вид", L"Appearance"),
               tr(L"Системный трей", L"System tray"),
               tr(L"Уведомления", L"Notifications"),
               tr(L"История", L"History"),
               tr(L"О программе", L"About"),
               tr(L"Области очистки", L"Cleanup areas"),
               tr(L"Очистить отдельно", L"Clean separately"),
               tr(L"Использование памяти", L"Memory usage"),
               tr(L"Интервал графика", L"Graph range"),
               tr(L"Значок в трее", L"Tray icon")};
  return names[i];
}
void back() {
  go(page == 8 ? 2 : page == 12 ? 4 : page >= 1 && page <= 7 ? 0 : -1);
}
float y, step;
void row(S name, Action fn = {}, S value = L"", int state = -1, S sub = L"") {
  R b = box(26, y, 348, step - 1);
  if (fn)
    hit(b, name, state < 0 ? fn : Action([fn, where = y] {
          togglePage = page;
          toggleY = where;
          toggleStart = clockMs();
          fn();
        }));
  label(name, box(36, y, 328, sub.empty() ? step : step * .59),
        step < 42 ? 13 : 15, 500, -1);
  if (!sub.empty())
    label(sub, box(36, y + step * .49, 328, step * .45), 12, 400, -1, fg, .72);
  if (state >= 0) {
    float cy = y + step / 2;
    rect(box(333, cy - 9, 30, 18), 9, state ? 0x0078f7 : 0x75849a,
         state ? 1 : .6);
    float f = togglePage == page && toggleY == y
                  ? spring(progress(toggleStart, 430))
                  : 1;
    canvas->FillEllipse(Ellipse({342 + 12 * (state ? f : 1 - f), cy}, 7, 7),
                        brush(0xffffff));
  } else if (!value.empty())
    label(value, box(38, y, 325, step), 14, 600, 1, dark ? 0x8cddff : 0x0053b4);
  else if (fn) {
    float z = y + step / 2;
    line(354, z - 5, 359, z, fg, 1.35, .65);
    line(359, z, 354, z + 5, fg, 1.35, .65);
  }
  y += step;
  line(36, y, 364, y, fg, .7, .12);
}
void toggle(S name, int &flag, bool warn = false) {
  row(
      name,
      [&flag, warn] {
        if (flag || !warn || ask(warning())) {
          flag = !flag;
          apply();
        }
      },
      L"", flag);
}
void cycle(S name, int &value, vector<S> choices) {
  row(
      name,
      [&value, count = choices.size()] {
        value = (value + 1) % count;
        apply();
      },
      choices[value]);
}
struct Slider {
  R b;
  int *val;
  int maximum;
};
vector<Slider> sliders;
void slider(S name, int &val, int maximum = 100) {
  float z = y + step / 2;
  R b = box(205, y, 115, step);
  sliders.push_back({b, &val, maximum});
  row(
      name,
      [&val, maximum] {
        val = val % maximum + 1;
        apply();
      },
      n(val));
  rect(box(205, z - 2, 115, 4), 2, fg, .19);
  float w = 115.f * (val - 1) / (maximum - 1);
  rect(box(205, z - 2, w, 4), 2, blue);
  canvas->FillEllipse(Ellipse({205 + w, z}, 7, 7), brush(blue));
  canvas->FillEllipse(Ellipse({205 + w, z}, 5, 5), brush(0xffffff));
}
void areas() {
  S names[] = {tr(L"Рабочие наборы", L"Working sets"),
               tr(L"Файловый кэш системы", L"System file cache"),
               tr(L"Резерв приоритета 0", L"Standby priority 0"),
               tr(L"Весь резерв", L"Standby list"),
               tr(L"Изменённые страницы", L"Modified page list"),
               tr(L"Объединение страниц", L"Combine memory lists"),
               tr(L"Кэш реестра", L"Registry cache"),
               tr(L"Изменённый файловый кэш", L"Modified file cache")};
  S desc[] = {tr(L"Выгрузить неактивные страницы процессов",
                 L"Trim resident process pages"),
              tr(L"Сократить рабочий набор файлового кэша",
                 L"Trim the file cache working set"),
              tr(L"Освободить резерв низкого приоритета",
                 L"Purge low-priority cached pages"),
              tr(L"Удалить все резервные страницы. Возможны паузы",
                 L"Purge all standby pages. May stall apps"),
              tr(L"Записать изменения на диск. Возможны паузы",
                 L"Write dirty pages to disk. May stall apps"),
              tr(L"Объединить одинаковые страницы ОЗУ",
                 L"Merge identical physical pages"),
              tr(L"Сохранить изменения реестра на диск",
                 L"Flush registry hives to disk"),
              tr(L"Записать буферы локальных томов на диск",
                 L"Flush buffers on fixed volumes")};
  step = 52;
  for (int i = 0; i < 8; i++) {
    int bit = 1 << i;
    row(
        names[i],
        [bit] {
          if (page == 9) {
            clean(0, bit);
            go(-1);
            return;
          }
          if (opt.mask == bit)
            return;
          if (!(bit & 24) || opt.mask & bit || ask(warning())) {
            opt.mask ^= bit;
            apply();
          }
        },
        L"", page == 9 ? -1 : !!(opt.mask & bit), desc[i]);
  }
}
void settings() {
  sliders.clear();
  y = 88;
  step = 56;
  if (page == 11) {
    rect(box(30, 320, 340, 50), 23, dark ? 0x233650 : 0xf5faff, .98);
    rect(box(30, 320, 340, 50), 23, 0xffffff, dark ? .22 : .74, 1);
    int x = 36;
    for (int m : {1, 5, 15, 60}) {
      S name = n(m) + tr(L" мин", L" min");
      auto b = box(x, 326, 82, 38);
      hit(b, name, [m] {
        opt.span = m;
        apply();
        go(-1);
      });
      if (m == opt.span)
        rect(b, 18, blue, .19);
      label(name, b, 14, m == opt.span ? 600 : 450);
      x += 82;
    }
    return;
  }
  rect(box(12, 12, 376, 536), 26, dark ? 0x213149 : 0xf4f8ff, .65);
  rect(box(12, 12, 376, 536), 26, 0xffffff, dark ? .17 : .65, 1);
  hit(box(22, 28, 40, 40), tr(L"Назад", L"Back"), back);
  line(45, 42, 39, 48, fg, 1.45);
  line(39, 48, 45, 54, fg, 1.45);
  label(category(page), box(58, 26, 284, 44), 17, 600);
  hit(box(342, 28, 36, 40), tr(L"Готово", L"Done"), [] { go(-1); });
  closeGlyph(360, 48);
  switch (page) {
  case 0:
    for (int i = 1; i <= 7; i++)
      row(category(i), [i] { go(i); });
    break;
  case 1:
    row(
        tr(L"Запуск вместе с Windows", L"Launch at sign-in"),
        [] { autorun(true); }, L"", startup);
    toggle(tr(L"Запуск свёрнутым", L"Start minimized"), opt.mini);
    toggle(tr(L"Поверх всех окон", L"Always on top"), opt.top);
    toggle(tr(L"Подтверждать очистку", L"Confirm cleanup"), opt.confirm);
    cycle(tr(L"Язык", L"Language"), opt.lang,
          {tr(L"Системный", L"System"), L"Русский", L"English"});
    toggle(tr(L"Проверять обновления", L"Check for updates"), opt.updates);
    row(tr(L"Сбросить настройки", L"Reset settings"), [] {
      if (ask(tr(L"Сбросить настройки?", L"Reset settings?"))) {
        if (startup)
          autorun(true);
        opt = {};
        hotkey();
        apply();
      }
    });
    break;
  case 2:
    step = 50;
    toggle(tr(L"По загрузке ОЗУ", L"By RAM usage"), opt.percent);
    slider(tr(L"Порог, %", L"Threshold, %"), opt.limit);
    toggle(tr(L"По интервалу", L"By time interval"), opt.interval);
    slider(tr(L"Интервал, мин", L"Interval, min"), opt.minutes, 1440);
    row(
        tr(L"Горячая клавиша", L"Shortcut"), [] { captureKey = true; },
        keyName());
    row(category(8), [] { go(8); });
    toggle(tr(L"Разрешить паузы при автоочистке",
              L"Allow disruptive auto cleanup"),
           opt.risky, true);
    if (!admin)
      row(tr(L"Для автоочистки нужны права админа",
             L"Run as administrator for auto cleanup"));
    if (captureKey)
      label(tr(L"Ctrl / Alt + клавиша   •   Delete для сброса",
               L"Ctrl / Alt + key   •   Delete to clear"),
            box(30, 492, 340, 36), 13);
    break;
  case 3:
    cycle(tr(L"Тема", L"Theme"), opt.theme,
          {tr(L"Системная", L"System"), tr(L"Светлая", L"Light"),
           tr(L"Тёмная", L"Dark")});
    toggle(tr(L"Энергосбережение", L"Power saving"), opt.eco);
    label(tr(L"В этом режиме анимации отключены,",
             L"Power saving disables animations and"),
          box(36, y + 12, 330, 20), 13, 400, -1, fg, .68);
    label(tr(L"показатели обновляются раз в 5 секунд.",
             L"refreshes memory data every 5 seconds."),
          box(36, y + 32, 330, 20), 13, 400, -1, fg, .68);
    break;
  case 4: {
    vector<S> choices = {tr(L"Панель", L"Panel"), tr(L"Меню", L"Menu"),
                         tr(L"Окно", L"Window"), tr(L"Очистка", L"Clean"),
                         category(0)};
    row(category(12), [] { go(12); });
    slider(tr(L"Внимание, %", L"Warning, %"), opt.warn);
    slider(tr(L"Критично, %", L"Critical, %"), opt.critical);
    cycle(tr(L"Левая кнопка", L"Left click"), opt.left, choices);
    cycle(tr(L"Правая кнопка", L"Right click"), opt.right, choices);
    cycle(tr(L"Средняя кнопка", L"Middle click"), opt.middle, choices);
    break;
  }
  case 5:
    toggle(tr(L"Показывать результат", L"Show results"), opt.notify);
    toggle(tr(L"Звук уведомлений", L"Notification sound"), opt.sound);
    toggle(tr(L"Запись результатов в журнал", L"Log cleanup results"), opt.log);
    break;
  case 6:
    step = 38;
    if (history(0).empty()) {
      canvas->DrawEllipse(Ellipse({200, 235}, 17, 17), brush(fg, .54), 1.6);
      line(200, 225, 200, 235, fg, 1.6, .6);
      line(200, 235, 207, 239, fg, 1.6, .6);
      label(tr(L"Очисток пока нет", L"No cleanups yet"), box(30, 262, 340, 28),
            16, 600);
      label(tr(L"Здесь будут последние 10 результатов",
               L"Your last 10 results will appear here"),
            box(30, 291, 340, 24), 13, 400, 0, fg, .7);
    } else {
      for (int i = 0; i < 10; i++)
        if (auto h = history(i); !h.empty())
          row(h);
      row(tr(L"Очистить историю", L"Clear history"), [] {
        if (ask(tr(L"Удалить историю?", L"Clear history?")))
          for (int i = 0; i < 10; i++)
            write(L"h" + n(i), L"");
      });
    }
    break;
  case 7:
    rect(box(168, 90, 64, 64), 16, 0x087aff);
    chip(200, 122, 0xffffff);
    rect(box(196, 118, 8, 8), 2, 0xffffff);
    label(title, box(20, 162, 360, 35), 20, 600);
    label(L"1.1.0   /   GPL-3.0", box(20, 197, 360, 26), 14);
    y = 250;
    row(
        tr(L"Автор форка", L"Fork author"), [] { browse(repo); },
        L"nowheremarius");
    row(
        tr(L"Оригинал", L"Original"),
        [] { browse(L"https://github.com/henrypp/memreduct"); }, L"Henry++");
    row(
        tr(L"Проверить обновления", L"Check for updates"), [] { check(true); },
        checking ? tr(L"Проверка…", L"Checking…") : L"GitHub");
    break;
  case 8:
  case 9:
    areas();
    break;
  case 10:
    row(tr(L"Физическая память", L"Physical memory"), {}, gb(mem.total, 2));
    row(tr(L"Занято", L"In use"), {}, gb(mem.used, 2));
    row(tr(L"Доступно", L"Available"), {}, gb(mem.total - mem.used, 2));
    row(tr(L"Системный кэш", L"System cache"), {}, gb(mem.cache, 2));
    row(tr(L"Выделено виртуальной", L"Committed"), {}, gb(mem.commit, 2));
    row(tr(L"Лимит выделения", L"Commit limit"), {}, gb(mem.maxCommit, 2));
    break;

  case 12: {
    step = 54;
    S names[] = {tr(L"Текст", L"Text"), tr(L"Фон", L"Background"),
                 tr(L"Предупреждение", L"Warning"),
                 tr(L"Критическая нагрузка", L"Critical")};
    for (int i = 0; i < 4; i++) {
      row(names[i], [i] {
        static COLORREF palette[16];
        CHOOSECOLORW c{sizeof c};
        c.hwndOwner = mainWnd;
        c.lpCustColors = palette;
        c.Flags = CC_FULLOPEN | CC_RGBINIT;
        auto swapRB = [](int x) {
          return RGB(GetBValue(x), GetGValue(x), GetRValue(x));
        };
        c.rgbResult = swapRB(opt.colors[i]);
        if (ChooseColorW(&c)) {
          opt.colors[i] = swapRB(c.rgbResult);
          apply();
        }
      });
      rect(box(315, y - 37, 20, 20), 7, opt.colors[i]);
    }
        row(
        tr(L"Шрифт интерфейса", L"UI Font"),
        [] {
          LOGFONTW lf{};
          wcscpy_s(lf.lfFaceName, customFont.empty() ? windowFeatures.font
                                                     : customFont.c_str());
          CHOOSEFONTW cf{sizeof cf};
          cf.hwndOwner = mainWnd;
          cf.lpLogFont = &lf;
          cf.Flags = CF_SCREENFONTS | CF_INITTOLOGFONTSTRUCT;
          if (ChooseFontW(&cf)) {
            customFont = lf.lfFaceName;
            home.release();
            fly.release();
            apply();
          }
        },
        customFont.empty() ? windowFeatures.font : customFont);

    toggle(tr(L"Прозрачный фон", L"Transparent background"), opt.transparent);
    toggle(tr(L"Менять цвет фона", L"Change background on alert"), opt.bgAlert);
    cycle(tr(L"Шрифт", L"Font"), opt.font, {faces[0], faces[1], faces[2]});
    toggle(tr(L"Полужирный", L"Bold"), opt.weight);
    break;
  }
  }
}
