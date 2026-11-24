# Instala o Qt para MSVC 2022 x64 direto do repositório oficial (download.qt.io), sem conta e sem
# o instalador: lê o Updates.xml de cada repositório, baixa os .7z dos pacotes e extrai em
# <OutDir>/<versão>/msvc2022_64. Usado pelo CI do Windows; o aqtinstall ainda não lê o layout
# novo do repositório (Qt 6.11+). Precisa do 7z no PATH.
#   -Version  versão do Qt (padrão 6.12.0, a mesma do Homebrew no macOS)
#   -OutDir   pasta raiz (padrão C:/Qt)
# Grava QT_ROOT_DIR em $env:GITHUB_ENV quando roda no Actions.
param(
    [string]$Version = '6.12.0',
    [string]$OutDir = 'C:/Qt'
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

$Arch = 'win64_msvc2022_64'
$Compact = $Version -replace '\.', ''
$Base = 'https://download.qt.io/online/qtsdkrepository/windows_x86'
$Desktop = "$Base/desktop/qt6_$Compact/qt6_${Compact}_msvc2022_64"
# Módulos que o Take usa (find_package no CMakeLists.txt). qttools (linguist) e qtsvg vêm no pacote base.
$Addons = @('qtmultimedia', 'qtwebsockets', 'qthttpserver', 'qtnetworkauth', 'qtremoteobjects', 'qtshadertools',
    'qtimageformats')
$Packages = @(@{ Repo = $Desktop; Name = "qt.qt6.$Compact.$Arch" })
$Packages += $Addons | ForEach-Object { @{ Repo = $Desktop; Name = "qt.qt6.$Compact.addons.$_.$Arch" } }
# Qt PDF fica no repositório de extensões.
$Packages += @{ Repo = "$Base/extensions/qtpdf/$Compact/msvc2022_64"; Name = "extensions.qtpdf.$Compact.$Arch" }

$Target = Join-Path $OutDir "$Version/msvc2022_64"
function Publish-QtRoot {
    if ($env:GITHUB_ENV) { "QT_ROOT_DIR=$Target" | Out-File $env:GITHUB_ENV -Append }
}
if (Test-Path (Join-Path $Target 'lib/cmake/Qt6/Qt6Config.cmake')) {
    Write-Host "Qt $Version já está em $Target"
    Publish-QtRoot
    exit 0
}
$Downloads = Join-Path ([IO.Path]::GetTempPath()) "qt-$Version"
New-Item -ItemType Directory -Force $Target, $Downloads | Out-Null

$Updates = @{}
foreach ($package in $Packages) {
    if (-not $Updates.ContainsKey($package.Repo)) {
        $Updates[$package.Repo] = [xml](Invoke-WebRequest -UseBasicParsing "$($package.Repo)/Updates.xml").Content
    }
    $node = $Updates[$package.Repo].Updates.PackageUpdate | Where-Object { $_.Name -eq $package.Name }
    if (-not $node) { throw "Pacote $($package.Name) não encontrado em $($package.Repo)" }
    $archives = $node.DownloadableArchives -split ',\s*' | Where-Object { $_ -and $_ -notmatch '^qtdoc-' }
    foreach ($archive in $archives) {
        $file = Join-Path $Downloads $archive
        $url = "$($package.Repo)/$($package.Name)/$($node.Version)$archive"
        Write-Host "Baixando $archive"
        Invoke-WebRequest -UseBasicParsing -Uri $url -OutFile $file
        # Os arquivos do repositório novo são relativos à pasta do kit (bin/, lib/, include/...).
        & 7z x -y "-o$Target" $file | Out-Null
        if ($LASTEXITCODE) { throw "7z falhou em $archive" }
        Remove-Item $file
    }
}

if (-not (Test-Path (Join-Path $Target 'lib/cmake/Qt6/Qt6Config.cmake'))) {
    throw "Qt não ficou em $Target"
}
# Kit pronto para usar direto (o instalador oficial grava o mesmo qt.conf).
Set-Content -Encoding ascii (Join-Path $Target 'bin/qt.conf') "[Paths]`nPrefix=..`n"
Publish-QtRoot
Write-Host "Pronto: Qt $Version em $Target"
