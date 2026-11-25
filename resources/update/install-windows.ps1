# Auxiliar de atualização do 4clip no Windows (src/update/ScriptUpdateInstaller). Roda fora do 4clip,
# depois que ele fecha: extrai o zip baixado (já conferido pelo 4clip: tamanho e SHA-256 do feed
# assinado) ao lado da pasta do 4clip e troca as pastas. Se algo falhar, a pasta antiga fica (ou
# volta) no lugar.
# Uso: install-windows.ps1 <pid do 4clip> <4clip-Windows-x64.zip> <pasta do 4clip.exe> <1|0: abrir depois> <log>
param(
    [Parameter(Mandatory)] [int]$ProcessId,
    [Parameter(Mandatory)] [string]$Package,
    [Parameter(Mandatory)] [string]$Target,
    [Parameter(Mandatory)] [string]$Relaunch,
    [Parameter(Mandatory)] [string]$Log
)
$ErrorActionPreference = 'Stop'
$WaitMs = 120000     # dois minutos para o 4clip fechar
$MoveAttempts = 20   # meio segundo cada: auxiliares do 4clip (navegador) ainda saindo
$Stage = "$Target.new-update"
$Backup = "$Target.old-update"

function Write-Log([string]$Text) {
    $line = "$(Get-Date -Format 'yyyy-MM-dd HH:mm:ss') $Text"
    Add-Content -LiteralPath $Log -Encoding utf8 -Value $line
    Write-Host $line # some na janela escondida do app; aparece nos testes
}
function Start-4clip {
    if ($Relaunch -eq '1') { Start-Process -FilePath (Join-Path $Target '4clip.exe') -WorkingDirectory $Target }
}
function Stop-Update([string]$Why) {
    Write-Log "falhou: $Why"
    Remove-Item -LiteralPath $Stage -Recurse -Force -ErrorAction SilentlyContinue
    Start-4clip
    exit 1
}
function Move-WithRetry([string]$From, [string]$To) {
    for ($i = 0; $i -lt $MoveAttempts; $i++) {
        try { Move-Item -LiteralPath $From -Destination $To; return $true } catch { Start-Sleep -Milliseconds 500 }
    }
    return $false
}

Write-Log "início: $Package -> $Target"

# 1. Espera o 4clip fechar. Se ele não fechar, não mexe em nada.
$fourclip = Get-Process -Id $ProcessId -ErrorAction SilentlyContinue
if ($fourclip -and -not $fourclip.WaitForExit($WaitMs)) { Write-Log 'o 4clip não fechou'; exit 1 }

# 2. Extrai ao lado (mesmo disco: a troca é só renomear). O zip tem a pasta 4clip\ com o 4clip.exe.
Remove-Item -LiteralPath $Stage -Recurse -Force -ErrorAction SilentlyContinue
# Direto pelo .NET, não pelo Expand-Archive: com o PowerShell 7 instalado, o powershell.exe pode
# carregar o módulo Archive dele (PSModulePath herdado) e falhar no ExtractToDirectory.
try {
    Add-Type -AssemblyName System.IO.Compression.FileSystem
    [System.IO.Compression.ZipFile]::ExtractToDirectory($Package, $Stage)
} catch { Stop-Update "não extraiu o zip: $_" }
$New = Join-Path $Stage '4clip'
if (-not (Test-Path -LiteralPath (Join-Path $New '4clip.exe'))) { Stop-Update 'o zip não tem 4clip\4clip.exe' }

# 3. Troca: a pasta antiga vai para o lado, a nova entra; se falhar, a antiga volta.
Remove-Item -LiteralPath $Backup -Recurse -Force -ErrorAction SilentlyContinue
if (-not (Move-WithRetry $Target $Backup)) { Stop-Update "sem permissão para trocar $Target" }
if (-not (Move-WithRetry $New $Target)) {
    Move-Item -LiteralPath $Backup -Destination $Target
    Stop-Update "não colocou a pasta nova em $Target"
}
Remove-Item -LiteralPath $Stage -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath $Backup -Recurse -Force -ErrorAction SilentlyContinue
Remove-Item -LiteralPath $Package -Force -ErrorAction SilentlyContinue
Write-Log 'instalado'
Start-4clip
exit 0
