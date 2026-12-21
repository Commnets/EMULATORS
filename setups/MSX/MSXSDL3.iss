; License Generator Installer
; Copyright 2013 by Community Networks S.L.
; Ignacio Cea Forniés

#define MyAppName "MSXEmulator"
#define MyAppExeName "MSXEmulator.exe"
#define MyShortcutName "MSX Emulator"
#define MyAppConsoleExeName "MSXEmulatorC.exe"
#define MyAppQtExeName "MSXEmulatorQt.exe"
#define MyProductName "Community Networks MSXEmulator"
#define MyProductInfo "Community Networks MSXEmulator"
#define MyAppParameters "/mSVI728 /w0 /g"
#define MyAppConsoleParameters MyAppParameters + " /p10,101"
#define MyAppQtParameters MyAppParameters
#include "..\Commons\CommonsSDL3.iss"

[Setup]
AppId={{1496EB42-7A0D-4FB9-A451-8586E8BA567A}
SetupIconFile=MSXLogo.ico
UninstallDisplayIcon={app}\MSXLogo.ico

[Files]
Source: "MSXLogo.ico"; DestDir: "{app}"; Flags: ignoreversion
Source: "MSXEmulatorQt.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "qt.conf"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\..\commonlibs\Qt5Win32\Qt5Core.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\..\commonlibs\Qt5Win32\Qt5Gui.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\..\commonlibs\Qt5Win32\Qt5Widgets.dll"; DestDir: "{app}"; Flags: ignoreversion
Source: "..\..\..\commonlibs\Qt5Win32\platforms\qwindows.dll"; DestDir: "{app}\platforms"; Flags: ignoreversion
Source: "MSXEmulatorC.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "MSXEmulator.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "RMSXConsole.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "Z80Compiler.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "TestZ80.exe"; DestDir: "{app}"; Flags: ignoreversion
Source: "MSXEmulator_UserGuide.docx"; DestDir: "{app}"; Flags: ignoreversion
Source: "MSX.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "MSXRConsole.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "TexasInstruments.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "GeneralInstruments.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "LocalConsole.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "Standard.hlp"; DestDir: "{app}"; Flags: ignoreversion
Source: "console.def"; DestDir: "{app}"; Flags: ignoreversion
Source: "MSX.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "MSXRConsole.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "TexasInstruments.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "GeneralInstruments.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "LocalConsole.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "Standard.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "Default.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "PSBasicPrinter.ps"; DestDir: "{app}"; Flags: ignoreversion
Source: "blkFormatter.fmt"; DestDir: "{app}"; Flags: ignoreversion
Source: "bios/svi728_basic-bios_ENG.rom"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/svi728_basic-bios_ESP.rom"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/svi738_basic-bios_DEU.rom"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/svi738_basic-bios_ENG.rom"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/svi738_basic-bios_SEW.rom"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/canonv20_basic-bios_ENG.rom"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/philipsvg8010_basic-bios_ENG.rom"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/philipsvg8010_basic-bios_FRA.rom"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "bios/sonyhb10p_basic-bios_ENG.rom"; DestDir: "{app}/bios"; Flags: ignoreversion
Source: "MSXSysVars.txt"; DestDir: "{app}"; Flags: ignoreversion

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
