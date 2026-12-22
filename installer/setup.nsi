Unicode True
!include "MUI2.nsh"
!include "x64.nsh"
Name "Mem Reduct Liquid"
OutFile "dist\MemReductLiquid-Setup-x64.exe"
InstallDir "$LOCALAPPDATA\Programs\Mem Reduct Liquid"
RequestExecutionLevel user
SetCompressor /SOLID lzma
!define MUI_ICON "src\resources\liquid.ico"
!define MUI_UNICON "src\resources\liquid.ico"
!define MUI_FINISHPAGE_RUN "$INSTDIR\MemReductLiquid.exe"
!define MUI_LANGDLL_ALLLANGUAGES
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "LICENSE"
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"
!insertmacro MUI_LANGUAGE "Russian"
LangString stopApp 1033 "Close Mem Reduct Liquid before continuing."
LangString stopApp 1049 "Перед продолжением закройте Mem Reduct Liquid."
!define UNKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\MemReductLiquid"
!macro checkApp
 FindWindow $0 "Nowhere.MemReductLiquid.1"
 StrCmp $0 0 +3
 MessageBox MB_ICONSTOP "$(stopApp)" /SD IDOK
 Abort
!macroend
Function .onInit
 !insertmacro MUI_LANGDLL_DISPLAY
 ${IfNot} ${RunningX64}
 Abort
 ${EndIf}
 !insertmacro checkApp
FunctionEnd
Section
 SetOutPath "$INSTDIR"
 File "build\MemReductLiquid.exe"
 File "LICENSE"
 WriteUninstaller "$INSTDIR\Uninstall.exe"
 CreateShortcut "$SMPROGRAMS\Mem Reduct Liquid.lnk" "$INSTDIR\MemReductLiquid.exe"
 CreateShortcut "$DESKTOP\Mem Reduct Liquid.lnk" "$INSTDIR\MemReductLiquid.exe"
 WriteRegStr HKCU "${UNKEY}" "DisplayName" "Mem Reduct Liquid"
 WriteRegStr HKCU "${UNKEY}" "Publisher" "nowheremarius"
 WriteRegStr HKCU "${UNKEY}" "DisplayVersion" "1.1.0"
 WriteRegStr HKCU "${UNKEY}" "DisplayIcon" "$INSTDIR\MemReductLiquid.exe"
 WriteRegStr HKCU "${UNKEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
 WriteRegStr HKCU "${UNKEY}" "Lang" "$LANGUAGE"
SectionEnd
Function un.onInit
 ReadRegStr $LANGUAGE HKCU "${UNKEY}" "Lang"
 !insertmacro checkApp
FunctionEnd
Section "Uninstall"
 ReadRegStr $0 HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "MemReductLiquid"
 StrCmp $0 '"$INSTDIR\MemReductLiquid.exe"' 0 +2
 DeleteRegValue HKCU "Software\Microsoft\Windows\CurrentVersion\Run" "MemReductLiquid"
 Delete "$INSTDIR\MemReductLiquid.exe"
 Delete "$INSTDIR\LICENSE"
 Delete "$INSTDIR\Uninstall.exe"
 Delete "$DESKTOP\Mem Reduct Liquid.lnk"
 Delete "$SMPROGRAMS\Mem Reduct Liquid.lnk"
 DeleteRegKey HKCU "${UNKEY}"
 RMDir "$INSTDIR"
SectionEnd
