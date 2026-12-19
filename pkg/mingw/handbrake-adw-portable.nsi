; HandBrake-Adw portable: a single .exe that runs without installing.
; On first run it unpacks the program into %LOCALAPPDATA%\HandBrake-Adw\<version>
; showing a progress bar (no admin rights, no registry, no shortcuts);
; later runs start it directly without any window of their own.
; makensis -DVERSION=x.y.z -DSRCDIR=<bundle> -DICON=<ico> -DOUTFILE=<exe> handbrake-adw-portable.nsi

Unicode true
SetCompressor /SOLID lzma
RequestExecutionLevel user
ShowInstDetails nevershow
AutoCloseWindow true

!include "MUI2.nsh"

!define APPNAME "HandBrake-Adw"

Name "${APPNAME} ${VERSION}"
Caption "${APPNAME} ${VERSION}"
OutFile "${OUTFILE}"
; One folder per build, so a new portable never runs an older unpacked copy.
InstallDir "$LOCALAPPDATA\${APPNAME}\${VERSION}-${BUILDID}"
BrandingText "${APPNAME} portable"

!define MUI_ICON "${ICON}"
!define MUI_INSTFILESPAGE_FINISHHEADER_TEXT "${APPNAME}"
!define MUI_PAGE_HEADER_TEXT "${APPNAME} ${VERSION}"
!define MUI_PAGE_HEADER_SUBTEXT "Preparing the program for the first run..."
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductName" "${APPNAME} (portable)"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileDescription" "${APPNAME} ${VERSION} portable"
VIAddVersionKey /LANG=${LANG_ENGLISH} "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=${LANG_ENGLISH} "LegalCopyright" "GPL-2.0. Unofficial fork of HandBrake."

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
  RMDir /r "$INSTDIR"
  SetOutPath "$INSTDIR"
  File /r "${SRCDIR}\*.*"
  FileOpen $0 "$INSTDIR\.unpacked" w
  FileClose $0
  Call Launch
SectionEnd
