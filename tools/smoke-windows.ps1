# Teste de fumaça do pacote do Windows: descompacta o 4clip-Windows-x64.zip numa pasta limpa e abre
# o 4clip.exe sem tela (QT_QPA_PLATFORM=offscreen), sem câmera nem microfone (FOURCLIP_NO_DEVICES), e
# com a captura da janela (FOURCLIP_SCREENSHOT), que fecha o app sozinha. Duas vezes:
#   1. motor simulado (FOURCLIP_ENGINE=simulated): a interface abre só com o que está no zip;
#   2. motor padrão: com a libobs, o log tem de dizer que ela iniciou ("libobs ... iniciada");
#      sem tela primeiro e, se não der, com a janela nativa do Windows.
# Nas duas, o log tem de sair em UTF-8 com acentos certos ("sessão iniciada", que o main.cpp
# escreve ao abrir): sem o manifesto com activeCodePage UTF-8, o Qt escreve o stderr na página de
# código ANSI (o "ã" vira um byte só, inválido em UTF-8) e o teste falha.
# Sem placa de vídeo (runner do CI), o Direct3D 11 usa o WARP, o renderizador de software do Windows.
#   -Zip      o pacote                -WorkDir  pasta de trabalho (apagada antes)
#   -QtDir    kit do Qt: o plugin de plataforma "offscreen" vem dele (o pacote só leva o "windows")
#   -NoLibobs pula a exigência do passo 2 (pacote montado sem a libobs)
param(
    [Parameter(Mandatory)] [string]$Zip,
    [Parameter(Mandatory)] [string]$WorkDir,
    [Parameter(Mandatory)] [string]$QtDir,
    [switch]$NoLibobs
)
$ErrorActionPreference = 'Stop'
$TimeoutSeconds = 120

if (Test-Path $WorkDir) { Remove-Item -Recurse -Force $WorkDir }
New-Item -ItemType Directory -Force $WorkDir | Out-Null
$WorkDir = (Resolve-Path $WorkDir).Path
Expand-Archive -Path $Zip -DestinationPath $WorkDir
$Exe = Join-Path $WorkDir '4clip/4clip.exe'
if (-not (Test-Path $Exe)) { throw "4clip.exe não está em 4clip/ dentro do zip" }
# Só na cópia descompactada para o teste: o 4clip do usuário abre sempre com a janela do Windows.
Copy-Item (Join-Path $QtDir 'plugins/platforms/qoffscreen.dll') (Join-Path $WorkDir '4clip/platforms')

# Lê o log como UTF-8 estrito (um byte inválido lança erro) e confere a linha acentuada do início.
# O acento vai como código ([char]0xE3, "ã") para não depender da codificação deste arquivo.
function Assert-Utf8Log([string]$Name, [string]$Log) {
    $strict = [System.Text.UTF8Encoding]::new($false, $true)
    try {
        $text = $strict.GetString([System.IO.File]::ReadAllBytes($Log))
    } catch {
        throw "$Name`: o log não está em UTF-8 (acentos na página de código ANSI; veja o manifesto do 4clip.exe)"
    }
    $expected = "sess$([char]0x00E3)o iniciada"
    if (-not $text.Contains($expected)) {
        throw "$Name`: o log não tem a linha `"$expected`" em UTF-8"
    }
    Write-Host "$Name`: log em UTF-8, com acentos."
    return $text
}

# Devolve o log; com -Soft, devolve $null em vez de falhar (para tentar de novo de outro jeito).
function Invoke-4clip([string]$Name, [hashtable]$Environment, [switch]$Soft) {
    $png = Join-Path $WorkDir "$Name.png"
    $log = Join-Path $WorkDir "$Name.log"
    $env:QT_QPA_PLATFORM = 'offscreen'
    # O offscreen do Windows procura fontes em lib/fonts ao lado do exe: sem isso, a captura sai
    # com quadradinhos no lugar do texto.
    $env:QT_QPA_FONTDIR = Join-Path $env:WINDIR 'Fonts'
    $env:FOURCLIP_NO_DEVICES = '1'
    $env:FOURCLIP_SCREENSHOT = $png
    $env:FOURCLIP_SCREENSHOT_DELAY_MS = '4000'
    # Logs do Qt no stderr (um app de janela do Windows escreveria só no depurador).
    $env:QT_FORCE_STDERR_LOGGING = '1'
    # Configurações e presets numa pasta só deste teste.
    $env:APPDATA = Join-Path $WorkDir "$Name-appdata"
    $env:LOCALAPPDATA = Join-Path $WorkDir "$Name-localappdata"
    Remove-Item Env:FOURCLIP_ENGINE -ErrorAction SilentlyContinue
    foreach ($key in $Environment.Keys) { Set-Item "Env:$key" $Environment[$key] }

    $process = Start-Process -FilePath $Exe -PassThru -NoNewWindow `
        -RedirectStandardError $log -RedirectStandardOutput (Join-Path $WorkDir "$Name.out")
    $problem = $null
    if (-not $process.WaitForExit($TimeoutSeconds * 1000)) {
        $process.Kill()
        $problem = "$Name`: o 4clip não fechou em $TimeoutSeconds s"
    } elseif ($process.ExitCode -ne 0) {
        $problem = "$Name`: o 4clip saiu com o código $($process.ExitCode)"
    } elseif (-not (Test-Path $png) -or (Get-Item $png).Length -eq 0) {
        $problem = "$Name`: captura $png não foi gravada"
    }
    Get-Content $log -ErrorAction SilentlyContinue | Select-Object -Last 80 | Out-Host
    if ($problem) {
        if ($Soft) { Write-Warning $problem; return $null }
        throw $problem
    }
    Write-Host "$Name`: ok, captura em $png"
    return Assert-Utf8Log $Name $log
}

Invoke-4clip 'simulado' @{ FOURCLIP_ENGINE = 'simulated' } | Out-Null

# Com a libobs, primeiro sem tela (offscreen). Se a janela sem tela não fechar ou não capturar
# (os displays da libobs precisam de uma janela nativa de verdade), de novo com a plataforma
# nativa do Windows: o runner do CI tem uma área de trabalho.
$log = Invoke-4clip 'libobs' @{} -Soft
if ($null -eq $log) {
    $log = Invoke-4clip 'libobs-janela' @{ QT_QPA_PLATFORM = 'windows' }
}
if ($log -match 'libobs \S+ iniciada') {
    Write-Host 'libobs: iniciou no pacote.'
} elseif ($NoLibobs) {
    Write-Host 'libobs: pacote sem a libobs (motor simulado).'
} else {
    throw 'libobs: o log não diz que a libobs iniciou (veja libobs.log acima)'
}
