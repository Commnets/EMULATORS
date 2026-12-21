; License Generator Installer
; Copyright 2013 by Community Networks S.L.
; Ignacio Cea Forniés

#define MyAppName "ZX81Emulator"
#define MyAppExeName "ZX81Emulator.exe"
#define MyShortcutName "ZX81 Emulator"
#define MyAppConsoleExeName "ZX81EmulatorC.exe"
#define MyAppQtExeName "ZX81EmulatorQt.exe"
#define MyProductName "Community Networks ZX81Emulator"
#define MyProductInfo "Community Networks ZX81Emulator"
#define MyAppParameters "/mZX813 /w1 /g"
#define MyAppConsoleParameters MyAppParameters + " /p10,101"
#define MyAppQtParameters MyAppParameters
#define MyAlternativeShortcutName "ZX80 Emulator"
#define MyAlternativeAppParameters "/mZX80 /g"
#define MyAlternativeAppConsoleParameters MyAlternativeAppParameters + " /p10,101"
#define MyAlternativeAppQtParameters MyAlternativeAppParameters
#include "..\Commons\CommonsSDL2.iss"

[Setup]
AppId={{801E5813-3CEE-4BE0-B0F1-CC823D9912A9}
SetupIconFile=ZX81Logo.ico
UninstallDisplayIcon={app}\ZX81Logo.ico

[Files]
Source: "ZX81EmulatorC.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "ZX81Emulator.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "ZX81EmulatorQt.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "qt.conf"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\..\commonlibs\Qt5Win32\Qt5Core.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\..\commonlibs\Qt5Win32\Qt5Gui.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\..\commonlibs\Qt5Win32\Qt5Widgets.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\..\commonlibs\Qt5Win32\platforms\qwindows.dll"; DestDir: "{app}\platforms"; Flags: ignoreversion
Source: "RZX81Console.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "Z80Compiler.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "TestZ80.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "bios/zx80.rom"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/zx81_1.rom"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/zx81_2.rom"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/zx81_3.rom"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "ZX81Emulator_UserGuide.docx"; DestDir: "{app}"; Flags: ignoreversion
Source: "ZX81.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "ZX81RConsole.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "SINCLAIR.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "LocalConsole.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "Standard.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "console.def"; DestDir: "{app}"; Flags: ignoreversion
Source: "ZX81.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "ZX81RConsole.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "SINCLAIR.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "LocalConsole.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "Standard.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "Default.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "PSBasicPrinter.ps"; DestDir: "{app}"; Flags: ignoreversion
Source: "PSThermalPrinterI.ps"; DestDir: "{app}"; Flags: ignoreversion
Source: "PSThermalPrinterII.ps"; DestDir: "{app}"; Flags: ignoreversion
Source: "blkFormatter.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "ZX80SysVars.txt"; DestDir: "{app}"; Flags: ignoreversion
Source: "ZX81SysVars.txt"; DestDir: "{app}"; Flags: ignoreversion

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
