; ============================================================
;  NovaDAW3 — INSTALADOR TODO EN UNO
;  Programa + 33 plugins VST3 (sistema) + herramientas de IA
; ============================================================
Unicode true
!define APPNAME "NovaDAW3"
!define VERSION "5.65"
!define PUBLISHER "NovaDAW"

Name "${APPNAME} ${VERSION}"
OutFile "NovaDAW3-Instalador-Completo-con-Fuentes.exe"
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
  !insertmacro INSTPLUG "NovaAcustica"
  !insertmacro INSTPLUG "NovaBite"
  !insertmacro INSTPLUG "NovaChoral"
  !insertmacro INSTPLUG "NovaChorus"
  !insertmacro INSTPLUG "NovaComp"
  !insertmacro INSTPLUG "NovaDeEsser"
  !insertmacro INSTPLUG "NovaDelay"
  !insertmacro INSTPLUG "NovaDirt"
  !insertmacro INSTPLUG "NovaDrive"
  !insertmacro INSTPLUG "NovaEQ"
  !insertmacro INSTPLUG "NovaEQGrafico"
  !insertmacro INSTPLUG "NovaElectrica"
  !insertmacro INSTPLUG "NovaEspanola"
  !insertmacro INSTPLUG "NovaFET"
  !insertmacro INSTPLUG "NovaFlanger"
  !insertmacro INSTPLUG "NovaGate"
  !insertmacro INSTPLUG "NovaGlue"
  !insertmacro INSTPLUG "NovaLimiter"
  !insertmacro INSTPLUG "NovaMiGuitarra"
  !insertmacro INSTPLUG "NovaMiVoz"
  !insertmacro INSTPLUG "NovaOpto"
  !insertmacro INSTPLUG "NovaPhasis"
  !insertmacro INSTPLUG "NovaPultec"
  !insertmacro INSTPLUG "NovaRaum"
  !insertmacro INSTPLUG "NovaReplika"
  !insertmacro INSTPLUG "NovaSidechain"
  !insertmacro INSTPLUG "NovaTonalidad"
  !insertmacro INSTPLUG "NovaTransient"
  !insertmacro INSTPLUG "NovaTune"
  !insertmacro INSTPLUG "NovaVC160"
  !insertmacro INSTPLUG "NovaVerb"
  !insertmacro INSTPLUG "NovaVozCoros"
  !insertmacro INSTPLUG "NovaVozLead"
  IfRebootFlag 0 +2
    MessageBox MB_OK|MB_ICONINFORMATION "Algún plugin estaba en uso. Reinicia el equipo para completar su actualización."
SectionEnd

; ---------------- Herramientas de IA (opcional) ----------------
Section "Herramientas de IA (stems + audio->MIDI)" SecIA
  SetOutPath "$INSTDIR\IA"
  File /r "ia\*.*"
  CreateShortcut "$SMPROGRAMS\${APPNAME}\Instalar IA (stems y audio a MIDI).lnk" "$INSTDIR\IA\instalar_IA.bat" "" "$INSTDIR\NovaDAW3.exe" 0
SectionEnd

; ---------------- Código fuente (opcional) ----------------
Section "Código fuente" SecSrc
  SetOutPath "$INSTDIR\Fuentes"
  File /r "fuentes_pkg\*.*"
SectionEnd

LangString DESC_Src ${LANG_SPANISH} "Código fuente completo del programa y de los plugins."
LangString DESC_App ${LANG_SPANISH} "El programa NovaDAW3 v${VERSION} con sus 33 plugins incluidos en su carpeta, accesos directos y desinstalador."
LangString DESC_Vst ${LANG_SPANISH} "Instala los 33 plugins VST3 en la carpeta comun del sistema para que los vean Bitwig, Reaper y cualquier DAW. A prueba de bloqueos."
LangString DESC_IA  ${LANG_SPANISH} "Scripts de IA: separar stems (Demucs) y audio a MIDI (basic-pitch). Requiere Python; el acceso 'Instalar IA' prepara todo la primera vez (descarga dependencias)."
!insertmacro MUI_FUNCTION_DESCRIPTION_BEGIN
  !insertmacro MUI_DESCRIPTION_TEXT ${SecApp} $(DESC_App)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecVst} $(DESC_Vst)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecIA}  $(DESC_IA)
  !insertmacro MUI_DESCRIPTION_TEXT ${SecSrc} $(DESC_Src)
!insertmacro MUI_FUNCTION_DESCRIPTION_END

; ---------------- Desinstalador ----------------
Section "Uninstall"
  Delete "$DESKTOP\NovaDAW3.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\NovaDAW3.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\Desinstalar.lnk"
  Delete "$SMPROGRAMS\${APPNAME}\Instalar IA (stems y audio a MIDI).lnk"
  RMDir  "$SMPROGRAMS\${APPNAME}"

  RMDir /r "$COMMONFILES64\VST3\NovaAcustica.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaBite.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaChoral.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaChorus.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaComp.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaDeEsser.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaDelay.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaDirt.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaDrive.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaEQ.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaEQGrafico.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaElectrica.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaEspanola.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaFET.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaFlanger.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaGate.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaGlue.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaLimiter.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaMiGuitarra.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaMiVoz.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaOpto.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaPhasis.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaPultec.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaRaum.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaReplika.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaSidechain.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaTonalidad.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaTransient.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaTune.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaVC160.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaVerb.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaVozCoros.vst3"
  RMDir /r "$COMMONFILES64\VST3\NovaVozLead.vst3"

  RMDir /r "$INSTDIR"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\${APPNAME}"
  DeleteRegKey HKLM "Software\${APPNAME}"
SectionEnd
