; License Generator Installer
; Copyright 2013 by Community Networks S.L.
; Ignacio Cea Forniés

#define MyAppName "C64Emulator"
#define MyAppExeName "C64Emulator.exe"
#define MyShortcutName "C64 Emulator"
#define MyAppConsoleExeName "C64EmulatorC.exe"
#define MyAppQtExeName "C64EmulatorQt.exe"
#define MyProductName "Community Networks C64Emulator"
#define MyProductInfo "Community Networks C64Emulator"
#define MyAppParameters "/wSID /g"
#define MyAppConsoleParameters MyAppParameters + " /p10,101"
#define MyAppQtParameters MyAppParameters
#include "..\Commons\CommonsSDL3.iss"

[Setup]
AppId={{53469E2A-24AE-4EEB-91CD-22CDF21BD7ED}
SetupIconFile=C64Logo.ico
UninstallDisplayIcon={app}\C64Logo.ico

[Files]
Source: "C64Emulator.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "C64EmulatorC.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "C64EmulatorQt.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "qt.conf"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\..\commonlibs\Qt5Win32\Qt5Core.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\..\commonlibs\Qt5Win32\Qt5Gui.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\..\commonlibs\Qt5Win32\Qt5Widgets.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\..\commonlibs\Qt5Win32\platforms\qwindows.dll"; DestDir: "{app}\platforms"; Flags: ignoreversion
Source: "R64Console.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "6500Compiler.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "Test6500.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "bios/basic.901226-01.bin"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/characters.901225-01-ENG.bin"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/characters.325018-02-SWE.bin"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/characters.325056-03-ESP.bin"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/characters.901225-01-DKA.bin"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/characters.906143-02-JAP.bin"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/kernal.901227-03-ENG.bin"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/kernal.325017-02-SWE.bin"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/kernal.901227-03-DKA.bin"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/kernal.906145-02-JAP.bin"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "C64Emulator_UserGuide.docx"; DestDir: "{app}"; Flags: ignoreversion
Source: "C64.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "C64RConsole.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "Commodore.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "LocalConsole.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "Standard.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "console.def"; DestDir: "{app}"; Flags: ignoreversion
Source: "C64.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "C64RConsole.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "Commodore.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "LocalConsole.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "Standard.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "Default.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "PSBasicPrinter.ps"; DestDir: "{app}"; Flags: ignoreversion
Source: "PSMPS801MatrixPrinterI.ps"; DestDir: "{app}"; Flags: ignoreversion
Source: "PSMPS801MatrixPrinterII.ps"; DestDir: "{app}"; Flags: ignoreversion
Source: "PSMPS802MatrixPrinterI.ps"; DestDir: "{app}"; Flags: ignoreversion
Source: "PSMPS802MatrixPrinterII.ps"; DestDir: "{app}"; Flags: ignoreversion
Source: "blkFormatter.fmt"; DestDir: "{app}"; Flags: ignoreversion

[Languages]
Name: "english"; MessagesFile: "compiler:Default.isl"
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[Run]

[Dirs]

[CustomMessages]

[Code]
{ Begin of code }

{ To install the special pages used by this install program.
  Those pages are to ask for information the installation needs }
Procedure createCustomWizardPages;
Begin
  
End;

{ The Initialize Wizard is an event launched
  when the setup program starts. This situation
  is here used to add special wizards to ask for the
  information that the server installation needs. }
Procedure InitializeWizard;
Begin

  CreateAboutButtonAndURLLabel (WizardForm, WizardForm.CancelButton);
  
  { 
    addLicensePage;
    This page defined in Commons.iss, 
    but it's been disabled in this installation.
  }
  
  {
    addDataDirPage;
    This page defined in Commons.iss, 
    but it's been disabled in this installation.
  }

  {
    addScalePage;
    This page defined in Commons.iss, 
    but it's been disabled in this installation.
  }

  createCustomWizardPages;

End;

{ To validate the local data introduced.
  This method is called from the common.iss page, in the NexButtonClick Event.
  Depending on the page you are, the data are validate.
  Once all data is valid, it is completed if needed. }
Function NextButtonClick (curPageId: Integer) : Boolean;
Var
  _message : String;

Begin

  _message := '';

  { This versión doesn't consider asking for a data page
    So this part of the code has been commented 
    Else
    If (curPageId = _dataDirPage.ID) Then
      _message := validateDataDirAtNextButtonClick ();
   }

  { This versión doesn't consider asking for a scale page
    So this part of the code has been commented 
    Else
    If (curPageId = _scalePage.ID) Then
      _message := validateScaleAtNextButtonClick ();
   }
  
  { This versión doesn't consider asking for a license file
    So this part of the code has been commented 
    Else
    If (curPageId = _licensePage.ID) Then
      _message := validateLicenseFileAtNextButtonClick ();
  }

  If (_message <> '') Then
  Begin
    MsgBox (_message, mbError, MB_OK);
    Result := False;
  End
  Else
    Result := True;

End;

{ Event shoot when the instalation of Conf.xml finishes. }
Procedure configureConf;
Begin

  { Configure the the data dir }
  changeTextInFile (ExpandConstant('{app}')+'\Conf.xml', '@@DATA_DIR@@', 
    _dataDirPage.Values [0]);

  { Configure the scale of the graphics system }
  changeTextInFile (ExpandConstant('{app}')+'\Conf.xml', '@@SCALE@@', 
    _scalePage.Values [0]);

End;

{ End of code }
