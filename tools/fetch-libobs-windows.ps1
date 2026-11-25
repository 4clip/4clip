# Baixa o necessário para compilar o 4clip com a libobs no Windows x64 (FOURCLIP_WITH_LIBOBS=ON), no
# mesmo padrão do tools/fetch-libobs.sh do macOS:
#   external/obs-windows/          binários oficiais do OBS Studio (bin/64bit, obs-plugins, data)
#   external/obs-windows/lib/obs.lib  import library gerada do obs.dll (dumpbin + lib)
#   external/obs-studio-src/libobs cabeçalhos na mesma versão
# Precisa do ambiente do MSVC (dumpbin e lib no PATH: "x64 Native Tools Command Prompt" ou
# ilammy/msvc-dev-cmd no CI) e do git.
# Uso: pwsh tools/fetch-libobs-windows.ps1 [-Version 33.0.1]
param(
    [string]$Version = '33.0.1'
)
$ErrorActionPreference = 'Stop'
$ProgressPreference = 'SilentlyContinue'

$Root = Resolve-Path (Join-Path $PSScriptRoot '..')
$External = Join-Path $Root 'external'
$Downloads = Join-Path $External 'downloads'
$ObsDir = Join-Path $External 'obs-windows'
$Zip = Join-Path $Downloads "OBS-Studio-$Version-Windows-x64.zip"
$Url = "https://github.com/obsproject/obs-studio/releases/download/$Version/OBS-Studio-$Version-Windows-x64.zip"

New-Item -ItemType Directory -Force $Downloads | Out-Null

if (-not (Test-Path (Join-Path $ObsDir 'bin/64bit/obs.dll'))) {
    if (-not (Test-Path $Zip)) {
        Write-Host "Baixando OBS $Version (Windows x64)..."
        Invoke-WebRequest -Uri $Url -OutFile $Zip
    }
    Write-Host 'SHA-256 do zip (confira com o publicado pelo OBS):'
    (Get-FileHash -Algorithm SHA256 $Zip).Hash
    if (Test-Path $ObsDir) { Remove-Item -Recurse -Force $ObsDir }
    Expand-Archive -Path $Zip -DestinationPath $ObsDir
}

# A versão do obs.dll tem de ser a dos cabeçalhos.
$DllVersion = (Get-Item (Join-Path $ObsDir 'bin/64bit/obs.dll')).VersionInfo.ProductVersion
if ($DllVersion -and -not $DllVersion.StartsWith($Version)) {
    throw "obs.dll é $DllVersion, cabeçalhos são $Version. Use a mesma versão."
}
# Lida por cmake/make-third-party-notices.sh (versão do OBS nos avisos de terceiros).
Set-Content -NoNewline -Encoding ascii (Join-Path $ObsDir 'fourclip-obs-version.txt') $Version

$Headers = Join-Path $External 'obs-studio-src'
if (-not (Test-Path (Join-Path $Headers 'libobs/obs.h'))) {
    Write-Host "Baixando cabeçalhos da libobs $Version..."
    git clone -q --depth 1 --branch $Version --filter=blob:none --sparse `
        https://github.com/obsproject/obs-studio.git $Headers
    if ($LASTEXITCODE) { throw 'git clone falhou' }
    git -C $Headers sparse-checkout set libobs
    if ($LASTEXITCODE) { throw 'git sparse-checkout falhou' }
}

# O zip do OBS não traz a import library: ela sai da lista de exportações do obs.dll.
$Lib = Join-Path $ObsDir 'lib'
$ObsLib = Join-Path $Lib 'obs.lib'
if (-not (Test-Path $ObsLib)) {
    New-Item -ItemType Directory -Force $Lib | Out-Null
    $Dll = Join-Path $ObsDir 'bin/64bit/obs.dll'
    $Exports = & dumpbin /nologo /exports $Dll
    if ($LASTEXITCODE) { throw 'dumpbin falhou (rode no ambiente do MSVC)' }
    # Linhas da tabela: "ordinal hint RVA nome".
    $Names = $Exports | ForEach-Object {
        if ($_ -match '^\s+\d+\s+[0-9A-Fa-f]+\s+[0-9A-Fa-f]{8}\s+(\S+)') { $Matches[1] }
    }
    if (-not $Names) { throw 'nenhuma exportação encontrada no obs.dll' }
    $Def = Join-Path $Lib 'obs.def'
    @('LIBRARY obs', 'EXPORTS') + ($Names | ForEach-Object { "    $_" }) | Set-Content -Encoding ascii $Def
    & lib /nologo /def:$Def /machine:x64 /out:$ObsLib
    if ($LASTEXITCODE) { throw 'lib falhou' }
    Write-Host "obs.lib com $($Names.Count) exportações"
}

Write-Host "Pronto: libobs $Version em $ObsDir"
