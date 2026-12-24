; ============================================================
;  NovaDAW3 — INSTALADOR TODO EN UNO
;  Programa + 10 plugins VST3 (sistema) + herramientas de IA
; ============================================================
Unicode true
!define APPNAME "NovaDAW3"
!define VERSION "4.89"
!define PUBLISHER "NovaDAW"

Name "${APPNAME} ${VERSION}"
OutFile "NovaDAW3-Instalador-Completo.exe"
InstallDir "$PROGRAMFILES64\${APPNAME}"
InstallDirRegKey HKLM "Software\${APPNAME}" "InstallDir"
RequestExecutionLevel admin
Icon "app.ico"
UninstallIcon "app.ico"
SetCompressor /SOLID lzma
BrandingText "${APPNAME} ${VERSION} — instalador completo"

!include "MUI2.nsh"
!include "LogicLib.nsh"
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

; --- instala un plugin de forma robusta: borra restos sueltos y, si el .vst3
;     está en uso, programa el reemplazo en el reinicio en vez de abortar ---
!macro INSTPLUG NAME
  Delete "$COMMONFILES64\VST3\${NAME}.vst3"   ; borra un archivo suelto obsoleto (no toca carpetas)
  SetOutPath "$COMMONFILES64\VST3\${NAME}.vst3\Contents\x86_64-win"
  ClearErrors
  SetOverwrite try
  File "vst3\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3"
  ${If} ${Errors}
    SetOverwrite on
    File "/oname=$COMMONFILES64\VST3\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3.new" \
         "vst3\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3"
    Rename /REBOOTOK "$COMMONFILES64\VST3\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3.new" \
                     "$COMMONFILES64\VST3\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3"
    DetailPrint "${NAME}: en uso, se reemplazará al reiniciar."
  ${EndIf}
!macroend

; ---------------- Programa (obligatorio) ----------------
Section "NovaDAW3 (programa)" SecApp
  SectionIn RO
  SetOverwrite on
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
  !insertmacro INSTPLUG "NovaComp"
  !insertmacro INSTPLUG "NovaEQ"
  !insertmacro INSTPLUG "NovaVerb"
  !insertmacro INSTPLUG "NovaDelay"
  !insertmacro INSTPLUG "NovaDrive"
  !insertmacro INSTPLUG "NovaGate"
  !insertmacro INSTPLUG "NovaLimiter"
  !insertmacro INSTPLUG "NovaDeEsser"
  !insertmacro INSTPLUG "NovaChorus"
  !insertmacro INSTPLUG "NovaFlanger"
  IfRebootFlag 0 +2
    MessageBox MB_OK|MB_ICONINFORMATION "Algún plugin estaba en uso. Reinicia el equipo para completar su actualización."
SectionEnd

; ---------------- Herramientas de IA (opcional) ----------------
Section "Herramientas de IA (stems + audio->MIDI)" SecIA
  SetOutPath "$INSTDIR\IA"
  File /r "ia\*.*"
  CreateShortcut "$SMPROGRAMS\${APPNAME}\Instalar IA (stems y audio a MIDI).lnk" "$INSTDIR\IA\instalar_IA.bat" "" "$INSTDIR\NovaDAW3.exe" 0
SectionEnd

LangString DESC_App ${LANG_SPANISH} "El programa NovaDAW3 v${VERSION} con sus 10 plugins incluidos en su carpeta, accesos directos y desinstalador."
LangString DESC_Vst ${LANG_SPANISH} "Instala los 10 plugins VST3 en la carpeta comun del sistema para que los vean Bitwig, Reaper y cualquier DAW. A prueba de bloqueos."
LangString DESC_IA  ${LANG_SPANISH} "Scripts de IA: separar stems (Demucs) y audio a MIDI (basic-pitch). Requiere Python; el acceso 'Instalar IA' prepara todo la primera vez (descarga dependencias)."
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecApp} $(DESC_App)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecVst} $(DESC_Vst)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecIA}  $(DESC_IA)
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; ---------------- Desinstalador ----------------
Section "Uninstall"
  Delete "$DESKTOP\NovaDAW3.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\NovaDAW3.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\Desinstalar.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\Instalar IA (stems y audio a MIDI).lnk"
  RMDir  "$SMPROGRAMS\${APPNAME}"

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
