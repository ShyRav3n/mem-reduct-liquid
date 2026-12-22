param([switch]$Benchmark)
$extra=if($Benchmark){'-DLIQUID_BENCH'}else{'-DNDEBUG'}
$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build | Out-Null
windres -I src/resources src/resources/app.rc -O coff -o build/app.o
if ($LASTEXITCODE) {throw 'resource'}
clang++ $extra -std=c++20 -Wall -O2 -static -s -municode -mwindows -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -DUNICODE -D_UNICODE -DNOMINMAX -Isrc/core -Isrc/graphics -Isrc/system -Isrc/ui src/main.cpp build/app.o -o build/MemReductLiquid.exe -ld2d1 -ldwrite -ldwmapi -lole32 -lshell32 -lgdi32 -lpsapi -lwinhttp -lcomdlg32 '-Wl,--no-insert-timestamp'
if ($LASTEXITCODE) {throw 'compile'}
