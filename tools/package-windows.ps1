# Monta o pacote portátil do 4clip para Windows x64 a partir de um build Release (com ou sem a
# libobs): <OutDir>/4clip/ com o 4clip.exe e tudo de que ele precisa, <OutDir>/4clip-Windows-x64.zip
# (o pacote da atualização automática) e <OutDir>/4clip-Windows-x64-setup.exe (o instalador, o que
# o site oferece; installer/4clip.iss). Precisa do ambiente do MSVC (VCToolsRedistDir, para as DLLs
# do runtime do Visual C++) e do Inno Setup 6 (iscc.exe no PATH ou na pasta padrão).
#   -BuildDir     pasta do build (onde está o 4clip.exe; fourclip_bundle_libobs já pôs a libobs ali)
#   -QtDir        pasta do kit do Qt (a que tem bin/windeployqt.exe)
#   -VcpkgPrefix  pasta com bin/ do OpenSSL e do zlib (vcpkg installed/x64-windows)
#   -OutDir       onde montar (padrão: dist)
# Uso: pwsh tools/package-windows.ps1 -BuildDir build/windows-obs -QtDir C:/Qt/6.10.3/msvc2022_64 `
#          -VcpkgPrefix C:/vcpkg/installed/x64-windows
param(
    [Parameter(Mandatory)] [string]$BuildDir,
    [Parameter(Mandatory)] [string]$QtDir,
    [Parameter(Mandatory)] [string]$VcpkgPrefix,
    [string]$OutDir = 'dist'
)
$ErrorActionPreference = 'Stop'
$Root = Resolve-Path (Join-Path $PSScriptRoot '..')
$Stage = Join-Path $OutDir '4clip'
$ZipName = '4clip-Windows-x64.zip'

if (-not (Test-Path (Join-Path $BuildDir '4clip.exe'))) { throw "4clip.exe não encontrado em $BuildDir" }
if (Test-Path $Stage) { Remove-Item -Recurse -Force $Stage }
New-Item -ItemType Directory -Force $Stage | Out-Null

# O executável, os avisos de terceiros e a libobs (DLLs, auxiliares obs-*.exe, core/ e data/).
Copy-Item (Join-Path $BuildDir '4clip.exe') $Stage
foreach ($pattern in @('*.dll', 'obs-*.exe', 'THIRD-PARTY-NOTICES.txt')) {
    Get-ChildItem -Path $BuildDir -Filter $pattern -File | Copy-Item -Destination $Stage
}
foreach ($dir in @('core', 'data')) {
    $source = Join-Path $BuildDir $dir
    if (Test-Path $source) { Copy-Item -Recurse $source (Join-Path $Stage $dir) }
}

# Qt: DLLs, plugins (plataforma, imagens, TLS, multimídia) e os módulos QML que a interface importa.
$QmlDirs = @('qml', 'plugins') | ForEach-Object { '--qmldir'; (Join-Path $Root $_) }
& (Join-Path $QtDir 'bin/windeployqt.exe') --release --no-compiler-runtime --no-system-d3d-compiler --skip-plugin-types qmltooling `
    @QmlDirs (Join-Path $Stage '4clip.exe')
if ($LASTEXITCODE) { throw 'windeployqt falhou' }

# OpenSSL (assinatura dos pacotes de plugin) e zlib.
Get-ChildItem -Path (Join-Path $VcpkgPrefix 'bin') -Filter '*.dll' | Copy-Item -Destination $Stage

# Runtime do Visual C++ ao lado do exe (instalação local do app, permitida pela Microsoft): o
# pacote abre sem instalar o vc_redist.
$Crt = Get-ChildItem -Directory (Join-Path $env:VCToolsRedistDir 'x64') -Filter 'Microsoft.VC*.CRT' | Select-Object -First 1
if (-not $Crt) { throw 'Runtime do Visual C++ não encontrado (rode no ambiente do MSVC)' }
Get-ChildItem -Path $Crt.FullName -Filter '*.dll' | Copy-Item -Destination $Stage

$Notices = Join-Path $Stage 'THIRD-PARTY-NOTICES.txt'
if (Test-Path $Notices) {
    @'


== Runtime do Microsoft Visual C++ ==

vcruntime140.dll, msvcp140.dll e as demais DLLs do Microsoft Visual C++ Redistributable
(Microsoft Corporation), distribuídas junto do programa como permitem os termos do Visual Studio.
'@ | Add-Content -Encoding utf8 $Notices
} else {
    Write-Warning 'Pacote sem THIRD-PARTY-NOTICES.txt'
}

$Zip = Join-Path $OutDir $ZipName
if (Test-Path $Zip) { Remove-Item -Force $Zip }
Push-Location $OutDir
try {
    & 7z a -tzip -mx=7 $ZipName '4clip' | Out-Null
    if ($LASTEXITCODE) { throw '7z falhou' }
} finally {
    Pop-Location
}
$Size = [math]::Round((Get-Item $Zip).Length / 1MB, 1)
Write-Host "Pronto: $Zip ($Size MB)"

# Instalador: a versão vem do project() do CMakeLists.txt, a mesma do 4clip.exe.
$Version = (Select-String -Path (Join-Path $Root 'CMakeLists.txt') -Pattern '^\s*VERSION\s+(\d+\.\d+\.\d+)' |
    Select-Object -First 1).Matches[0].Groups[1].Value
if (-not $Version) { throw 'Versão não encontrada no CMakeLists.txt' }
$Iscc = (Get-Command iscc.exe -ErrorAction SilentlyContinue).Source
if (-not $Iscc) { $Iscc = Join-Path ${env:ProgramFiles(x86)} 'Inno Setup 6/ISCC.exe' }
if (-not (Test-Path $Iscc)) { throw 'Inno Setup 6 não encontrado (choco install innosetup)' }
& $Iscc /Q "/DAppVersion=$Version" "/DSourceDir=$((Resolve-Path $Stage).Path)" "/DOutputDir=$((Resolve-Path $OutDir).Path)" `
    (Join-Path $Root 'installer/4clip.iss')
if ($LASTEXITCODE) { throw 'Inno Setup falhou' }
$Setup = Join-Path $OutDir '4clip-Windows-x64-setup.exe'
$Size = [math]::Round((Get-Item $Setup).Length / 1MB, 1)
Write-Host "Pronto: $Setup ($Size MB)"
