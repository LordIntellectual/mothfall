; SPDX-License-Identifier: MPL-2.0
; The release tool supplies only reviewed player files and their inventory.
Target amd64-unicode
Unicode true
RequestExecutionLevel user
ManifestDPIAware true
ManifestSupportedOS Win10
SetCompressor /FINAL zlib
SetDateSave off
CRCCheck force

!include "MUI2.nsh"
!include "LogicLib.nsh"
!include "inventory.nsh"

!define REGKEY "Software\Microsoft\Windows\CurrentVersion\Uninstall\Mothfall"
!define LOCATION "$LOCALAPPDATA\Programs\Mothfall"
Name "Mothfall"
OutFile "Mothfall-Setup-${VERSION}-x64.exe"
InstallDir "${LOCATION}"
Caption "Mothfall Setup"
BrandingText "Mothfall   /   Player Edition   ${VERSION}"
ShowInstDetails nevershow
ShowUninstDetails nevershow
VIProductVersion "${VERSION}.0"
VIAddVersionKey /LANG=1033 "FileDescription" "Mothfall Setup"
VIAddVersionKey /LANG=1033 "FileVersion" "${VERSION}"
VIAddVersionKey /LANG=1033 "ProductName" "Mothfall"
VIAddVersionKey /LANG=1033 "ProductVersion" "${VERSION}"
VIAddVersionKey /LANG=1033 "LegalCopyright" "Mothfall"

!define MUI_ICON "mothfall.ico"
!define MUI_UNICON "mothfall.ico"
!define MUI_WELCOMEFINISHPAGE_BITMAP "wizard.bmp"
!define MUI_WELCOMEFINISHPAGE_BITMAP_STRETCH "AspectFitHeight"
!define MUI_WELCOMEPAGE_TITLE "Install Mothfall"
!define MUI_WELCOMEPAGE_TEXT "Join Nightfire in a neon fight for survival. Rescue the Heat Seekers and bring down the Solar Crown.$\r$\n$\r$\nSetup installs Mothfall for your Windows account and adds it to the Start menu. Run setup again to repair the game. Your saved progress stays intact.$\r$\n$\r$\nRequires OpenGL 3.3 graphics. Contains bright flashes and fast motion."
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_INSTFILES
!define MUI_FINISHPAGE_TITLE "Ready for launch"
!define MUI_FINISHPAGE_TEXT "Find Mothfall in the Start menu.$\r$\n$\r$\nMove with WASD or the arrows. Press Space to dash. Your weapons fire automatically."
!define MUI_FINISHPAGE_RUN "$INSTDIR\Mothfall.exe"
!define MUI_FINISHPAGE_RUN_TEXT "Play Mothfall"
!define MUI_FINISHPAGE_SHOWREADME
!define MUI_FINISHPAGE_SHOWREADME_FUNCTION DesktopLink
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Create a desktop shortcut"
!define MUI_FINISHPAGE_SHOWREADME_NOTCHECKED
!insertmacro MUI_PAGE_FINISH
!define MUI_UNCONFIRMPAGE_TEXT_TOP "Mothfall will be removed from this Windows account. Your saved progress will be kept."
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_LANGUAGE "English"

Var Stage
Var Previous
Var SetupLock

!macro CheckRunning
    System::Call 'kernel32::OpenEventW(i 0x100000, i 0, w "Local\Mothfall.Player.Running")p.r0'
    ${If} $0 != 0
        System::Call 'kernel32::CloseHandle(p r0)'
        MessageBox MB_ICONEXCLAMATION|MB_OK "Close Mothfall and try again." /SD IDOK
        SetErrorLevel 10
        Quit
    ${EndIf}
!macroend

!macro Init
    SetShellVarContext current
    SetRegView 64
    System::Call 'kernel32::CreateMutexW(p 0, i 0, w "Local\Mothfall.Player.Setup")p.r0 ?e'
    Pop $1
    StrCpy $SetupLock $0
    ${If} $0 == 0
    ${OrIf} $1 == 183
        MessageBox MB_ICONEXCLAMATION|MB_OK "Another Mothfall setup is running." /SD IDOK
        SetErrorLevel 11
        Quit
    ${EndIf}
    ReadRegStr $Previous HKCU "${REGKEY}" "InstallLocation"
    !insertmacro CheckRunning
!macroend

Function .onInit
    !insertmacro Init
    StrCpy $INSTDIR "${LOCATION}"
FunctionEnd

Function un.onInit
    !insertmacro Init
    ${If} $INSTDIR != "${LOCATION}"
    ${OrIf} $Previous != $INSTDIR
        MessageBox MB_ICONSTOP|MB_OK "Run the installed copy of Uninstall.exe from the Mothfall folder." /SD IDOK
        SetErrorLevel 12
        Quit
    ${EndIf}
FunctionEnd

Function DesktopLink
    IfFileExists "$DESKTOP\Mothfall.lnk" done
    SetOutPath "$INSTDIR"
    ClearErrors
    CreateShortcut "$DESKTOP\Mothfall.lnk" "$INSTDIR\Mothfall.exe"
    IfErrors done
    WriteRegDWORD HKCU "${REGKEY}" "DesktopShortcut" 1
    done:
FunctionEnd

; Stage everything beside the destination, then move only named game files.
; Files from another application and user-created files stay where they are.
!macro CheckCollision name unused
    IfFileExists "$INSTDIR\${name}" collision
!macroend
!macro Backup name unused
    IfFileExists "$INSTDIR\${name}\*.*" recover
    ${If} ${FileExists} "$INSTDIR\${name}"
        ClearErrors
        Rename "$INSTDIR\${name}" "$Stage\old\${name}"
        IfErrors recover
    ${EndIf}
!macroend
!macro Put name unused
    ClearErrors
    Rename "$Stage\${name}" "$INSTDIR\${name}"
    IfErrors undo
!macroend
!macro UndoPut name unused
    ${IfNot} ${FileExists} "$Stage\${name}"
        Delete "$INSTDIR\${name}"
    ${EndIf}
!macroend
!macro Restore name unused
    ${If} ${FileExists} "$Stage\old\${name}"
        Rename "$Stage\old\${name}" "$INSTDIR\${name}"
    ${EndIf}
!macroend
!macro CheckRemovable name unused
    ${If} ${FileExists} "$INSTDIR\${name}"
        ; Request delete access before removing anything. Another program
        ; can have a music file open even when the game is closed.
        System::Call 'kernel32::CreateFileW(w "$INSTDIR\${name}", i 0x10000, i 7, p 0, i 3, i 0x00200000, p 0)p.r0'
        IntPtrCmp $0 -1 locked
        System::Call 'kernel32::CloseHandle(p r0)'
    ${EndIf}
!macroend
!macro DeleteFile name base
    Delete "${base}\${name}"
!macroend
!macro RemoveKnownFiles base
    !insertmacro AllFiles DeleteFile "${base}"
    RMDir "${base}\assets\art"
    RMDir "${base}\assets\fonts"
    RMDir "${base}\assets\audio"
    RMDir "${base}\assets"
    RMDir "${base}"
!macroend
!macro Prepare base
    CreateDirectory "${base}\assets\art"
    CreateDirectory "${base}\assets\fonts"
    CreateDirectory "${base}\assets\audio"
!macroend

Section "Mothfall"
    !insertmacro CheckRunning
    ${If} $Previous != $INSTDIR
        ${If} $Previous != ""
            Goto collision
        ${EndIf}
        !insertmacro AllFiles CheckCollision ""
    ${EndIf}
    ClearErrors
    CreateDirectory "$LOCALAPPDATA\Programs"
    GetTempFileName $Stage "$LOCALAPPDATA\Programs"
    IfErrors failed
    Delete "$Stage"
    CreateDirectory "$Stage"
    IfErrors failed
    !insertmacro ExtractFiles
    WriteUninstaller "$Stage\Uninstall.exe"
    IfErrors clean
    SetOutPath "$LOCALAPPDATA\Programs"
    !insertmacro Prepare "$Stage\old"
    !insertmacro Prepare "$INSTDIR"
    IfErrors clean
    !insertmacro AllFiles Backup ""
    !insertmacro AllFiles Put ""

    SetOutPath "$INSTDIR"
    WriteRegStr HKCU "${REGKEY}" "DisplayName" "Mothfall"
    WriteRegStr HKCU "${REGKEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr HKCU "${REGKEY}" "DisplayIcon" "$INSTDIR\Mothfall.exe"
    WriteRegStr HKCU "${REGKEY}" "UninstallString" '"$INSTDIR\Uninstall.exe"'
    WriteRegStr HKCU "${REGKEY}" "QuietUninstallString" '"$INSTDIR\Uninstall.exe" /S'
    WriteRegDWORD HKCU "${REGKEY}" "NoModify" 1
    WriteRegDWORD HKCU "${REGKEY}" "NoRepair" 1
    WriteRegDWORD HKCU "${REGKEY}" "EstimatedSize" ${SIZE_KB}
    WriteRegStr HKCU "${REGKEY}" "DisplayVersion" "${VERSION}"
    IfErrors undo
    ${IfNot} ${FileExists} "$SMPROGRAMS\Mothfall.lnk"
        CreateShortCut "$SMPROGRAMS\Mothfall.lnk" "$INSTDIR\Mothfall.exe"
        IfErrors undo
        WriteRegDWORD HKCU "${REGKEY}" "StartShortcut" 1
    ${EndIf}
    !insertmacro RemoveKnownFiles "$Stage\old"
    !insertmacro RemoveKnownFiles "$Stage"
    SetErrorLevel 0
    Goto done

    collision:
        MessageBox MB_ICONSTOP|MB_OK "The Mothfall folder already contains other files with the same names. Move them before installing." /SD IDOK
        SetErrorLevel 13
        Quit
    undo:
        ${If} $Previous == ""
            DeleteRegKey HKCU "${REGKEY}"
        ${EndIf}
        !insertmacro AllFiles UndoPut ""
    recover:
        !insertmacro AllFiles Restore ""
    clean:
        SetOutPath "$LOCALAPPDATA\Programs"
        ; Never delete a backup that could not be restored.
        RMDir "$Stage\old\assets\art"
        RMDir "$Stage\old\assets\fonts"
        RMDir "$Stage\old\assets\audio"
        RMDir "$Stage\old\assets"
        RMDir "$Stage\old"
        !insertmacro RemoveKnownFiles "$Stage"
    failed:
        MessageBox MB_ICONSTOP|MB_OK "Setup could not finish. Check free space, close the game and try again." /SD IDOK
        SetErrorLevel 14
        Abort
    done:
SectionEnd

Section "Uninstall"
    !insertmacro CheckRunning
    SetOutPath "$LOCALAPPDATA"
    !insertmacro AllFiles CheckRemovable ""
    ClearErrors
    Delete "$INSTDIR\Mothfall.exe"
    IfErrors locked
    ReadRegDWORD $0 HKCU "${REGKEY}" "StartShortcut"
    ${If} $0 == 1
        Delete "$SMPROGRAMS\Mothfall.lnk"
    ${EndIf}
    ReadRegDWORD $0 HKCU "${REGKEY}" "DesktopShortcut"
    ${If} $0 == 1
        Delete "$DESKTOP\Mothfall.lnk"
    ${EndIf}
    !insertmacro RemoveKnownFiles "$INSTDIR"
    DeleteRegKey HKCU "${REGKEY}"
    SetErrorLevel 0
    Goto end
    locked:
        MessageBox MB_ICONSTOP|MB_OK "Close Mothfall and any open game files before uninstalling." /SD IDOK
        SetErrorLevel 15
        Abort
    end:
SectionEnd
