; HandBrake-Adw portable: a single .exe that runs without installing.
; On first run it unpacks the program into %LOCALAPPDATA%\HandBrake-Adw\<version>
; without any window (no admin rights, no registry, no shortcuts);
; later runs start it directly.
; makensis -DVERSION=x.y.z -DSRCDIR=<bundle> -DICON=<ico> -DOUTFILE=<exe> handbrake-adw-portable.nsi

Unicode true
SetCompressor /SOLID lzma
RequestExecutionLevel user
; No window at all: the first run unpacks quietly, then the program opens.
SilentInstall silent
ShowInstDetails nevershow
AutoCloseWindow true

!define APPNAME "HandBrake-Adw"

Name "${APPNAME} ${VERSION}"
Caption "${APPNAME} ${VERSION}"
OutFile "${OUTFILE}"
; One folder per build, so a new portable never runs an older unpacked copy.
InstallDir "$LOCALAPPDATA\${APPNAME}\${VERSION}-${BUILDID}"
BrandingText "${APPNAME} portable"

Icon "${ICON}"

VIProductVersion "${VERSION}.0"
VIAddVersionKey "ProductName" "${APPNAME} (portable)"
VIAddVersionKey "FileDescription" "${APPNAME} ${VERSION} portable"
VIAddVersionKey "FileVersion" "${VERSION}"
VIAddVersionKey "ProductVersion" "${VERSION}"
VIAddVersionKey "LegalCopyright" "GPL-2.0. Unofficial fork of HandBrake."

Var ARGS

; Arguments given to the portable exe (e.g. a file dropped on it), passed on.
Function GetArgs
  System::Call 'kernel32::GetCommandLineW() w .r1'
  StrCpy $2 $1 1
  StrCmp $2 '"' quoted
    StrCpy $3 0
    loop_u:
      StrCpy $2 $1 1 $3
      StrCmp $2 "" none
      StrCmp $2 " " found
      IntOp $3 $3 + 1
      Goto loop_u
  quoted:
    StrCpy $3 1
    loop_q:
      StrCpy $2 $1 1 $3
      StrCmp $2 "" none
      StrCmp $2 '"' found_q
      IntOp $3 $3 + 1
      Goto loop_q
    found_q:
      IntOp $3 $3 + 1
  found:
    StrCpy $ARGS $1 "" $3
    Return
  none:
    StrCpy $ARGS ""
FunctionEnd

Function Launch
  SetOutPath "$INSTDIR"
  Exec '"$INSTDIR\HandBrake-Adw.exe"$ARGS'
FunctionEnd

Function .onInit
  Call GetArgs
  ; Already unpacked: start right away, without showing anything.
  IfFileExists "$INSTDIR\.unpacked" 0 +3
    Call Launch
    Quit
FunctionEnd

Section
  ; Remove copies left by previous portable builds
  FindFirst $0 $1 "$LOCALAPPDATA\${APPNAME}\*"
  clean:
    StrCmp $1 "" cleaned
    StrCmp $1 "." next
    StrCmp $1 ".." next
    StrCmp $1 "${VERSION}-${BUILDID}" next
    RMDir /r "$LOCALAPPDATA\${APPNAME}\$1"
  next:
    FindNext $0 $1
    Goto clean
  cleaned:
  FindClose $0
  ; Loading screen (logo, name, "Cargando...") while unpacking, first run
  ; only: a borderless always-on-top window showing splash.bmp, centered.
  InitPluginsDir
  File "/oname=$PLUGINSDIR\splash.bmp" "${SPLASH}"
  System::Call 'user32::LoadImageW(p 0, w "$PLUGINSDIR\splash.bmp", i 0, i 0, i 0, i 0x10) p .r5'
  System::Call 'user32::GetSystemMetrics(i 0) i .r6'
  System::Call 'user32::GetSystemMetrics(i 1) i .r7'
  IntOp $6 $6 - ${SPLASH_W}
  IntOp $6 $6 / 2
  IntOp $7 $7 - ${SPLASH_H}
  IntOp $7 $7 / 2
  ; WS_EX_TOPMOST|WS_EX_TOOLWINDOW, "STATIC", WS_POPUP|WS_VISIBLE|SS_BITMAP
  System::Call 'user32::CreateWindowExW(i 0x88, w "STATIC", w "${APPNAME}", i 0x9000000E, i r6, i r7, i ${SPLASH_W}, i ${SPLASH_H}, p 0, p 0, p 0, p 0) p .r8'
  System::Call 'user32::SendMessageW(p r8, i 0x172, i 0, p r5)'
  System::Call 'user32::UpdateWindow(p r8)'
  RMDir /r "$INSTDIR"
  SetOutPath "$INSTDIR"
  File /r "${SRCDIR}\*.*"
  FileOpen $0 "$INSTDIR\.unpacked" w
  FileClose $0
  System::Call 'user32::DestroyWindow(p r8)'
  System::Call 'gdi32::DeleteObject(p r5)'
  Call Launch
SectionEnd
