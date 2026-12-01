; Instalador do 4clip para Windows x64 (Inno Setup 6): 4clip-Windows-x64-setup.exe.
;
; Instala só para o usuário atual, sem pedir administrador, em %LOCALAPPDATA%\Programs\4clip. É
; uma pasta em que o próprio 4clip grava, então a atualização automática (o zip, trocado no lugar
; por install-windows.ps1) continua funcionando. Cria os atalhos no menu Iniciar e na área de
; trabalho, registra os links fourclip:// e deixa o desinstalador em Configurações › Aplicativos.
;
; Quem monta é tools/package-windows.ps1, depois da pasta do pacote pronta:
;   iscc /DAppVersion=0.3.0 /DSourceDir=dist\4clip /DOutputDir=dist installer\4clip.iss

#ifndef AppVersion
  #error Passe /DAppVersion=<versão>
#endif
#ifndef SourceDir
  #error Passe /DSourceDir=<pasta do pacote, com o 4clip.exe>
#endif
#ifndef OutputDir
  #define OutputDir "."
#endif

#define AppName "4clip"
#define AppExe "4clip.exe"

[Setup]
; Id fixo: é por ele que o Windows reconhece uma instalação anterior e a atualiza no lugar.
AppId={{6F4C1C2E-4C1D-4E7A-9A2B-4C11F0C1A1D0}
AppName={#AppName}
AppVersion={#AppVersion}
AppVerName={#AppName} {#AppVersion}
AppPublisher={#AppName}
AppPublisherURL=https://4clip.io
AppSupportURL=https://4clip.io
VersionInfoVersion={#AppVersion}
PrivilegesRequired=lowest
DefaultDirName={autopf}\{#AppName}
DefaultGroupName={#AppName}
DisableProgramGroupPage=yes
DisableDirPage=auto
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
MinVersion=10.0
OutputDir={#OutputDir}
OutputBaseFilename=4clip-Windows-x64-setup
SetupIconFile={#SourcePath}\..\resources\4clip.ico
UninstallDisplayIcon={app}\{#AppExe}
UninstallDisplayName={#AppName}
Compression=lzma2/ultra64
SolidCompression=yes
WizardStyle=modern
; O 4clip aberto é fechado antes de trocar os arquivos (e reaberto no fim, se estava aberto).
CloseApplications=yes
RestartApplications=no

[Languages]
Name: "ptbr"; MessagesFile: "compiler:Languages\BrazilianPortuguese.isl"
Name: "en"; MessagesFile: "compiler:Default.isl"

[Tasks]
Name: "desktopicon"; Description: "{cm:CreateDesktopIcon}"; GroupDescription: "{cm:AdditionalIcons}"

[Files]
Source: "{#SourceDir}\*"; DestDir: "{app}"; Flags: ignoreversion recursesubdirs createallsubdirs

[Icons]
Name: "{group}\{#AppName}"; Filename: "{app}\{#AppExe}"
Name: "{autodesktop}\{#AppName}"; Filename: "{app}\{#AppExe}"; Tasks: desktopicon

[Registry]
; Links fourclip:// (login pelo site, presets compartilhados): o mesmo que o 4clip grava ao abrir
; (UrlSchemeRegistration), já na instalação e apagado na desinstalação.
Root: HKCU; Subkey: "Software\Classes\fourclip"; ValueType: string; ValueName: ""; ValueData: "URL:4clip"; Flags: uninsdeletekey
Root: HKCU; Subkey: "Software\Classes\fourclip"; ValueType: string; ValueName: "URL Protocol"; ValueData: ""
Root: HKCU; Subkey: "Software\Classes\fourclip\shell\open\command"; ValueType: string; ValueName: ""; ValueData: """{app}\{#AppExe}"" ""%1"""

[Run]
Filename: "{app}\{#AppExe}"; Description: "{cm:LaunchProgram,{#AppName}}"; Flags: nowait postinstall skipifsilent

[UninstallDelete]
; Sobras da atualização automática dentro da pasta do programa. Os dados do usuário (projetos,
; presets, licença, logs) ficam em %APPDATA%\4clip e não são apagados.
Type: filesandordirs; Name: "{app}"
