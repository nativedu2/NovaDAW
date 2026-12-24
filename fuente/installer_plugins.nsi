; Instalador SOLO de los 10 plugins VST3 de NovaDAW (a prueba de bloqueos).
; Si un .vst3 esta en uso por un DAW, programa el reemplazo en el reinicio
; en vez de abortar con "error abriendo archivo para escritura".
Unicode true
Name "NovaDAW Plugins VST3"
OutFile "NovaDAW3-Plugins-Instalador.exe"
InstallDir "$COMMONFILES64\VST3"
RequestExecutionLevel admin
ShowInstDetails show

!include "MUI2.nsh"
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "Spanish"

Function .onInit
  MessageBox MB_OKCANCEL|MB_ICONINFORMATION \
    "Antes de continuar, CIERRA NovaDAW y cualquier DAW abierto (Bitwig, Reaper, Cubase...).$\n$\nAsi los plugins no estaran en uso y se podran actualizar. Si alguno sigue bloqueado, se reemplazara al reiniciar el equipo." \
    IDOK +2
  Abort
FunctionEnd

; macro: instala un plugin; si el destino esta bloqueado, lo reemplaza al reiniciar
!macro INSTPLUG NAME
  SetOutPath "$INSTDIR\${NAME}.vst3\Contents\x86_64-win"
  ClearErrors
  SetOverwrite try
  File "vst3\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3"
  ${If} ${Errors}
    ; estaba en uso: escribe copia nueva y programa el reemplazo en el reinicio
    SetOverwrite on
    File "/oname=$INSTDIR\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3.new" \
         "vst3\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3"
    Rename /REBOOTOK "$INSTDIR\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3.new" \
                     "$INSTDIR\${NAME}.vst3\Contents\x86_64-win\${NAME}.vst3"
    DetailPrint "${NAME}: en uso, se reemplazara al reiniciar."
  ${EndIf}
!macroend

!include "LogicLib.nsh"

Section "Plugins VST3 de NovaDAW"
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

  SetOutPath "$INSTDIR"
  WriteUninstaller "$INSTDIR\NovaDAW-Plugins-Desinstalar.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NovaDAWPlugins" "DisplayName" "NovaDAW Plugins VST3 (10 efectos)"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NovaDAWPlugins" "UninstallString" "$INSTDIR\NovaDAW-Plugins-Desinstalar.exe"
  WriteRegStr HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NovaDAWPlugins" "Publisher" "NovaDAW"

  IfRebootFlag 0 +2
    MessageBox MB_OK|MB_ICONINFORMATION "Alguno de los plugins estaba en uso. Reinicia el equipo para completar su actualizacion."
SectionEnd

Section "Uninstall"
  RMDir /r "$INSTDIR\NovaComp.vst3"
  RMDir /r "$INSTDIR\NovaEQ.vst3"
  RMDir /r "$INSTDIR\NovaVerb.vst3"
  RMDir /r "$INSTDIR\NovaDelay.vst3"
  RMDir /r "$INSTDIR\NovaDrive.vst3"
  RMDir /r "$INSTDIR\NovaGate.vst3"
  RMDir /r "$INSTDIR\NovaLimiter.vst3"
  RMDir /r "$INSTDIR\NovaDeEsser.vst3"
  RMDir /r "$INSTDIR\NovaChorus.vst3"
  RMDir /r "$INSTDIR\NovaFlanger.vst3"
  Delete "$INSTDIR\NovaDAW-Plugins-Desinstalar.exe"
  DeleteRegKey HKLM "Software\Microsoft\Windows\CurrentVersion\Uninstall\NovaDAWPlugins"
SectionEnd
