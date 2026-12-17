; ==========================================================
;  CustCalc installer (NSIS 3.x, Modern UI 2)
;  Put these files in the SAME folder as this script:
;    CustCalc.ico   setup.bmp (164x314)   header.bmp (150x57)
;    License.txt    CustCalc\   (the folder with your built app)
;  No full paths are used, so it builds on any computer.
; ==========================================================

Unicode true
ManifestDPIAware true
SetCompressor /SOLID lzma

!include "MUI2.nsh"
!include "FileFunc.nsh"
!include "LogicLib.nsh"
!insertmacro GetSize
!insertmacro GetParent

; ---------- Product info ----------
!define PRODUCT_NAME        "CustCalc"
!define PRODUCT_VERSION     "4.1.2"
!define PRODUCT_PUBLISHER   "Arsh"
!define PRODUCT_WEB_SITE    "https://github.com/arshc0der/CustCalc-Smart-Calculator"
!define PRODUCT_EXE         "CustCalc.exe"
!define PRODUCT_DIR_REGKEY  "Software\Microsoft\Windows\CurrentVersion\App Paths\${PRODUCT_EXE}"
!define PRODUCT_UNINST_KEY  "Software\Microsoft\Windows\CurrentVersion\Uninstall\${PRODUCT_NAME}"
!define PRODUCT_ROOT_KEY    "HKLM"

; ---------- Files next to this script ----------
!define ASSETS "${__FILEDIR__}"

Name "${PRODUCT_NAME} ${PRODUCT_VERSION}"
OutFile "CustCalc_${PRODUCT_VERSION}_WIN_SETUP.exe"
InstallDir "$PROGRAMFILES64\${PRODUCT_NAME}"
RequestExecutionLevel admin
ShowInstDetails show
ShowUnInstDetails show
BrandingText "${PRODUCT_NAME} ${PRODUCT_VERSION}  |  Free and open source"

; ---------- Version info (shown in file properties) ----------
VIProductVersion "${PRODUCT_VERSION}.0"
VIAddVersionKey "ProductName"      "${PRODUCT_NAME}"
VIAddVersionKey "FileVersion"      "${PRODUCT_VERSION}"
VIAddVersionKey "ProductVersion"   "${PRODUCT_VERSION}"
VIAddVersionKey "CompanyName"      "${PRODUCT_PUBLISHER}"
VIAddVersionKey "LegalCopyright"   "Open Source"
VIAddVersionKey "FileDescription"  "${PRODUCT_NAME} Setup"

; ---------- Look and feel ----------
!define MUI_ABORTWARNING
!define MUI_ICON   "${ASSETS}\CustCalc.ico"
!define MUI_UNICON "${ASSETS}\CustCalc.ico"

; Header image (top-right on License / Folder / Install pages)
!define MUI_HEADERIMAGE
!define MUI_HEADERIMAGE_RIGHT
!define MUI_HEADERIMAGE_BITMAP   "${ASSETS}\header.bmp"
!define MUI_HEADERIMAGE_UNBITMAP "${ASSETS}\header.bmp"

; Big side image (Welcome and Finish pages)
!define MUI_WELCOMEFINISHPAGE_BITMAP   "${ASSETS}\setup.bmp"
!define MUI_UNWELCOMEFINISHPAGE_BITMAP "${ASSETS}\setup.bmp"

; Welcome page text
!define MUI_WELCOMEPAGE_TITLE "Welcome to ${PRODUCT_NAME} ${PRODUCT_VERSION}"
!define MUI_WELCOMEPAGE_TEXT  "This wizard will install ${PRODUCT_NAME} on your computer.$\r$\n$\r$\n200+ calculators, 2D/3D graphs, statistics, finance, a whiteboard and more. It is free, open source and works offline.$\r$\n$\r$\nClick Next to continue."

; Finish page: launch app, optional desktop shortcut, website link
!define MUI_FINISHPAGE_TITLE "${PRODUCT_NAME} is installed"
!define MUI_FINISHPAGE_RUN "$INSTDIR\${PRODUCT_EXE}"
!define MUI_FINISHPAGE_RUN_TEXT "Start ${PRODUCT_NAME} now"
!define MUI_FINISHPAGE_SHOWREADME ""
!define MUI_FINISHPAGE_SHOWREADME_TEXT "Create a desktop shortcut"
!define MUI_FINISHPAGE_SHOWREADME_FUNCTION CreateDesktopShortcut
!define MUI_FINISHPAGE_LINK "Visit the CustCalc website"
!define MUI_FINISHPAGE_LINK_LOCATION "${PRODUCT_WEB_SITE}"

; ---------- Installer pages ----------
!insertmacro MUI_PAGE_WELCOME
!insertmacro MUI_PAGE_LICENSE "${ASSETS}\License.txt"
!insertmacro MUI_PAGE_DIRECTORY
!insertmacro MUI_PAGE_INSTFILES
!insertmacro MUI_PAGE_FINISH

; ---------- Uninstaller pages ----------
!insertmacro MUI_UNPAGE_WELCOME
!insertmacro MUI_UNPAGE_CONFIRM
!insertmacro MUI_UNPAGE_INSTFILES
!insertmacro MUI_UNPAGE_FINISH

!insertmacro MUI_LANGUAGE "English"

; ---------- Helpers ----------
Function CreateDesktopShortcut
    CreateShortCut "$DESKTOP\${PRODUCT_NAME}.lnk" "$INSTDIR\${PRODUCT_EXE}" "" "$INSTDIR\${PRODUCT_EXE}" 0
FunctionEnd

Function .onInit
    ; Only one installer at a time
    System::Call 'kernel32::CreateMutex(p 0, i 0, t "CustCalcSetupMutex") p .r1 ?e'
    Pop $0
    ${If} $0 == 183
        MessageBox MB_ICONEXCLAMATION|MB_OK "The ${PRODUCT_NAME} installer is already running."
        Abort
    ${EndIf}
    SetRegView 64
    ; If an older version is installed, reuse its folder (App Paths holds the exe path)
    ReadRegStr $0 ${PRODUCT_ROOT_KEY} "${PRODUCT_DIR_REGKEY}" ""
    ${If} $0 != ""
        ${GetParent} "$0" $INSTDIR
    ${EndIf}
FunctionEnd

; ---------- Install ----------
Section "MainSection" SEC01
    SetRegView 64
    SetShellVarContext all
    SetOverwrite on

    ; Close the app if it is running (silent, ignore errors)
    nsExec::Exec 'taskkill /F /IM "${PRODUCT_EXE}"'
    Pop $0
    Sleep 500

    SetOutPath "$INSTDIR"
    File /r "${ASSETS}\CustCalc\*.*"

    ; Start menu
    CreateDirectory "$SMPROGRAMS\${PRODUCT_NAME}"
    CreateShortCut "$SMPROGRAMS\${PRODUCT_NAME}\${PRODUCT_NAME}.lnk" "$INSTDIR\${PRODUCT_EXE}" "" "$INSTDIR\${PRODUCT_EXE}" 0

    WriteUninstaller "$INSTDIR\uninst.exe"
SectionEnd

Section -AdditionalIcons
    SetShellVarContext all
    WriteIniStr "$INSTDIR\${PRODUCT_NAME}.url" "InternetShortcut" "URL" "${PRODUCT_WEB_SITE}"
    CreateShortCut "$SMPROGRAMS\${PRODUCT_NAME}\Website.lnk" "$INSTDIR\${PRODUCT_NAME}.url"
    CreateShortCut "$SMPROGRAMS\${PRODUCT_NAME}\Uninstall.lnk" "$INSTDIR\uninst.exe"
SectionEnd

Section -Post
    SetRegView 64
    ; Size shown in Settings > Apps
    ${GetSize} "$INSTDIR" "/S=0K" $0 $1 $2
    IntFmt $0 "0x%08X" $0

    WriteRegStr   ${PRODUCT_ROOT_KEY} "${PRODUCT_DIR_REGKEY}" "" "$INSTDIR\${PRODUCT_EXE}"
    WriteRegStr   ${PRODUCT_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "DisplayName"     "${PRODUCT_NAME}"
    WriteRegStr   ${PRODUCT_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "UninstallString" "$\"$INSTDIR\uninst.exe$\""
    WriteRegStr   ${PRODUCT_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "QuietUninstallString" "$\"$INSTDIR\uninst.exe$\" /S"
    WriteRegStr   ${PRODUCT_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "InstallLocation" "$INSTDIR"
    WriteRegStr   ${PRODUCT_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "DisplayIcon"     "$INSTDIR\${PRODUCT_EXE}"
    WriteRegStr   ${PRODUCT_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "DisplayVersion"  "${PRODUCT_VERSION}"
    WriteRegStr   ${PRODUCT_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "URLInfoAbout"    "${PRODUCT_WEB_SITE}"
    WriteRegStr   ${PRODUCT_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "Publisher"       "${PRODUCT_PUBLISHER}"
    WriteRegDWORD ${PRODUCT_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "EstimatedSize"   $0
    WriteRegDWORD ${PRODUCT_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "NoModify" 1
    WriteRegDWORD ${PRODUCT_ROOT_KEY} "${PRODUCT_UNINST_KEY}" "NoRepair" 1
SectionEnd

; ---------- Uninstall ----------
Function un.onInit
    SetRegView 64
    MessageBox MB_ICONQUESTION|MB_YESNO|MB_DEFBUTTON2 "Are you sure you want to completely remove ${PRODUCT_NAME} and all of its components?" IDYES +2
    Abort
FunctionEnd

Function un.onUninstSuccess
    HideWindow
    MessageBox MB_ICONINFORMATION|MB_OK "${PRODUCT_NAME} was successfully removed from your computer."
FunctionEnd

Section Uninstall
    SetRegView 64
    SetShellVarContext all

    nsExec::Exec 'taskkill /F /IM "${PRODUCT_EXE}"'
    Pop $0
    Sleep 500

    ; Safety: only remove the folder if it really is a CustCalc install
    ${If} ${FileExists} "$INSTDIR\${PRODUCT_EXE}"
        RMDir /r "$INSTDIR"
    ${Else}
        Delete "$INSTDIR\${PRODUCT_NAME}.url"
        Delete "$INSTDIR\uninst.exe"
        RMDir "$INSTDIR"
    ${EndIf}

    Delete "$DESKTOP\${PRODUCT_NAME}.lnk"
    Delete "$SMPROGRAMS\${PRODUCT_NAME}\${PRODUCT_NAME}.lnk"
    Delete "$SMPROGRAMS\${PRODUCT_NAME}\Website.lnk"
    Delete "$SMPROGRAMS\${PRODUCT_NAME}\Uninstall.lnk"
    RMDir "$SMPROGRAMS\${PRODUCT_NAME}"

    DeleteRegKey ${PRODUCT_ROOT_KEY} "${PRODUCT_UNINST_KEY}"
    DeleteRegKey ${PRODUCT_ROOT_KEY} "${PRODUCT_DIR_REGKEY}"
    SetAutoClose true
SectionEnd
