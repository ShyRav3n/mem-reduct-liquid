$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
New-Item -ItemType Directory -Force build | Out-Null
clang++ -std=c++20 -O2 -static -D_WIN32_WINNT=0x0A00 -DWINVER=0x0A00 -DUNICODE -D_UNICODE -DNOMINMAX -Isrc/core -Isrc/graphics -Isrc/system -Isrc/ui tests/tests.cpp -o build/tests.exe -ld2d1 -ldwrite -ldwmapi -lole32 -lshell32 -lgdi32 -lpsapi -lwinhttp -lcomdlg32
if ($LASTEXITCODE) {throw 'compile'}
./build/tests.exe
if ($LASTEXITCODE) {throw 'test failed'}
