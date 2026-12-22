# Сборка

Для сборки под Windows 10 22H2 и Windows 11 x64 нужны PowerShell 7 и [LLVM-MinGW 20261215 UCRT x86_64](https://github.com/mstorsjo/llvm-mingw/releases/download/20261215/llvm-mingw-20261215-ucrt-x86_64.zip). Добавьте папку bin в PATH. Для упаковки добавьте в PATH каталог makensis.exe из [NSIS 3.11](https://sourceforge.net/projects/nsis/files/NSIS%203/3.11/nsis-3.11.zip/download).

Выполните из корня проекта

```powershell
./build.ps1
./test.ps1
./package.ps1
```

Первая команда создаёт build/MemReductLiquid.exe, вторая запускает тесты. Последняя пересобирает приложение и сохраняет установщик и переносной архив в dist. Закройте запущенную копию из build перед пересборкой. Появление portable.flag в build после упаковки включает локальное хранение настроек для этой копии.

Готовый значок включён в исходники. Для его повторной генерации запустите python icon.py из src/resources с Python 3.12 и Pillow 13.0.0. Для запуска приложения они не нужны.
