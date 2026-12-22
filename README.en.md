# Mem Reduct Liquid

Monitor and clean system memory on Windows 10 and 11. A fork of [Mem Reduct](https://github.com/henrypp/memreduct) with a redesigned interface.

**[Download installer](https://github.com/nowheremarius/mem-reduct-liquid/releases/download/v1.1.0/MemReductLiquid-Setup-x64.exe)** · **[Portable](https://github.com/nowheremarius/mem-reduct-liquid/releases/download/v1.1.0/MemReductLiquid-Portable-x64.zip)** · [Русский](README.md)

![Memory usage on Windows 11](screenshots/english.png)

[General settings](screenshots/generalEN.png) · [Memory settings](screenshots/enMemory.png) · [Cleanup areas](screenshots/enAreas.png)

## Features

The main window shows memory in use, available memory and the system cache. Click the graph to switch between 1, 5, 15 and 60 minutes.

- Run a cleanup manually, at a usage threshold or on a timer.
- Select from eight cleanup areas, assign a shortcut and review the last ten results.
- Check memory usage in the system tray and customize mouse actions.
- Follow the Windows theme or choose light or dark mode. Power saving disables animations and samples memory every five seconds.

## Getting started

Requires Windows 10 22H2 x64 or Windows 11 x64. On Windows 10, the app uses Segoe UI and an opaque background.

Choose Setup for a per-user installation or extract Portable to a writable folder and run `MemReductLiquid.exe`. Keep `portable.flag` beside the executable.

Monitoring works without elevation. A manual cleanup may trigger a UAC prompt. Start the app as administrator for automatic cleanup.

Click the memory figures to see physical memory and commit usage. Right-click **Clean memory** for individual operations. To change the defaults, open **Settings → Memory → Cleanup areas**.

Applications may need to read cached data from disk again after cleanup. More available memory does not guarantee faster performance.

Settings and cleanup history stay on your device. [Privacy](PRIVACY.md)

## Development

Run `./build.ps1` from the repository root in PowerShell. The executable is written to `build/MemReductLiquid.exe`.

[Build instructions](docs/building.md) · [Tests](docs/testing.md) · [Architecture](docs/architecture.md)

## Credits and license

Original [Mem Reduct](https://github.com/henrypp/memreduct) by [Henry++](https://github.com/henrypp). Mem Reduct Liquid by [nowheremarius](https://github.com/nowheremarius).

[GNU General Public License v3.0](LICENSE)
