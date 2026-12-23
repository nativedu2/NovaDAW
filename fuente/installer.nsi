; Instalador unificado de NovaDAW3 (programa + plugins VST3)
Unicode true
!define APPNAME "NovaDAW3"
!define VERSION "4.80"
!define PUBLISHER "NovaDAW"

Name "${APPNAME} ${VERSION}"
OutFile "NovaDAW3-Instalador.exe"
InstallDir "$PROGRAMFILES64\${APPNAME}"
InstallDirRegKey HKLM "Software\${APPNAME}" "InstallDir"
RequestExecutionLevel admin
Icon "app.ico"
UninstallIcon "app.ico"
SetCompressor /SOLID lzma
BrandingText "${APPNAME} ${VERSION}"

!include "MUI2.nsh"
!define MUI_ABORTWARNING
!define MUI_ICON "app.ico"
!define MUI_UNICON "app.ico"

!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_COMPONENTS
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_RUN "$INSTDIR\NovaDAW3.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Abrir NovaDAW3 ahora"
!insertmacro MUI_PAGE_FINISH

!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES

!insertmacro MUI_LANGUAGE "Spanish"

; ---------------- Programa (obligatorio) ----------------
Section "NovaDAW3 (programa)" SecApp
  SectionIn RO
  SetOutPath "$INSTDIR"
  File /r "program\*.*"

  CreateDirectory "$SMPROGRAMS\${APPNAME}"
  CreateShortcut "$SMPROGRAMS\${APPNAME}\NovaDAW3.lnk" "$INSTDIR\NovaDAW3.exe" "" "$INSTDIR\NovaDAW3.exe" 0
  CreateShortcut "$SMPROGRAMS\${APPNAME}\Desinstalar.lnk" "$INSTDIR\Desinstalar.exe"
  CreateShortcut "$DESKTOP\NovaDAW3.lnk" "$INSTDIR\NovaDAW3.exe" "" "$INSTDIR\NovaDAW3.exe" 0

  WriteRegStr HKLM "Software\${APPNAME}" "InstallDir" "$INSTDIR"
  WriteUninstaller "$INSTDIR\Desinstalar.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "DisplayName" "${APPNAME}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "DisplayVersion" "${VERSION}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "Publisher" "${PUBLISHER}"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "DisplayIcon" "$INSTDIR\NovaDAW3.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}" "UninstallString" "$INSTDIR\Desinstalar.exe"
SectionEnd

; ---------------- Plugins VST3 en el sistema ----------------
Section "Plugins VST3 para todos los DAW" SecVst
  SetOutPath "$COMMONFILES64\VST3"
  File /r "vst3\*.*"
SectionEnd

LangString DESC_App ${LANG_SPANISH} "El programa NovaDAW3 con sus 10 plugins VST3 incluidos en su carpeta."
LangString DESC_Vst ${LANG_SPANISH} "Instala los 10 plugins VST3 de NovaDAW en la carpeta comun del sistema para que los vean Bitwig, Reaper y cualquier otro DAW."
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecApp} $(DESC_App)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecVst} $(DESC_Vst)
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; ---------------- Desinstalador ----------------
Section "Uninstall"
  Delete "$DESKTOP\NovaDAW3.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\NovaDAW3.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\Desinstalar.lnk"
  RMDir  "$SMPROGRAMS\${APPNAME}"

  ; plugins VST3 del sistema
  RMDir /r "$COMMONFILES64\VST3\NovaComp.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaEQ.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaVerb.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaDelay.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaDrive.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaGate.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaLimiter.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaDeEsser.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaChorus.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaFlanger.vst3"

  RMDir /r "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}"
  DeleteRegKey HKLM "Software\${APPNAME}"
SectionEnd
