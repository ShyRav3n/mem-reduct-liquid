$ErrorActionPreference='Stop'
Set-Location $PSScriptRoot
./build.ps1
New-Item -ItemType Directory -Force dist | Out-Null
makensis /NOCD /INPUTCHARSET UTF8 installer/setup.nsi
if ($LASTEXITCODE) {throw 'Installer build failed'}
New-Item -ItemType File -Force build/portable.flag | Out-Null
Compress-Archive -Path build/MemReductLiquid.exe,build/portable.flag,LICENSE,README.md,README.en.md -DestinationPath dist/MemReductLiquid-Portable-x64.zip -Force
