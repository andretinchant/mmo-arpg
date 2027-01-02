# Execucao manual APENAS sob autorizacao, Windows + UE 5.9.
[CmdletBinding()]
param(
    [string]$UE = "$env:ProgramFiles\Epic Games\UE_5.9",
    [ValidateRange(1024,65535)][int]$Port = 17777
)
$ErrorActionPreference = 'Stop'
$Root = Split-Path -Parent $PSScriptRoot
$Project = Join-Path $Root 'CaisAmbar.uproject'
$Build = Join-Path $UE 'Engine\Build\BatchFiles\Build.bat'
$Exe = Join-Path $UE 'Engine\Binaries\Win64\UnrealEditor.exe'
$Map = '/Engine/Maps/Entry?game=/Script/CaisAmbar.ProvaPresencaMode'
if (!(Test-Path -LiteralPath $Build) -or !(Test-Path -LiteralPath $Exe)) {
    throw 'Unreal nao encontrado. Informe -UE; nenhum servidor foi iniciado.'
}
# Verifica que o monitor de sockets existe ANTES de abrir qualquer processo.
if (!(Get-Command Get-NetUDPEndpoint -ErrorAction SilentlyContinue) -or
    !(Get-Command Get-NetTCPConnection -ErrorAction SilentlyContinue)) {
    throw 'Sem monitor de sockets Windows; abortado.'
}
$Children = [System.Collections.Generic.List[System.Diagnostics.Process]]::new()
$Evidence = Join-Path $Root ('Saved\ProvaPresenca\' + [Guid]::NewGuid().ToString('N'))
New-Item -ItemType Directory -Path $Evidence | Out-Null
function Start-UE([string[]]$LaunchArgs) {
    $p = Start-Process -FilePath $Exe -ArgumentList $LaunchArgs -WorkingDirectory $Root -PassThru
    $Children.Add($p)
    return $p
}
function Assert-Loopback($Server) {
    if ($Server.HasExited) { throw 'Servidor encerrou.' }
    # Consultas por PID, sem depender do texto do log ou de -multihome.
    # Erro de enumeracao falha fechado, nao permite abrir clientes.
    $udp = @(Get-NetUDPEndpoint -ErrorAction Stop | Where-Object OwningProcess -eq $Server.Id)
    $tcp = @(Get-NetTCPConnection -ErrorAction Stop | Where-Object { $_.OwningProcess -eq $Server.Id -and $_.State -eq 'Listen' })
    $bad = @($udp + $tcp | Where-Object LocalAddress -ne '127.0.0.1')
    if ($bad.Count -gt 0) { throw 'Endereco de escuta diferente de 127.0.0.1; abortado.' }
    $game = @($udp | Where-Object { $_.LocalAddress -eq '127.0.0.1' -and $_.LocalPort -eq $Port })
    return $game.Count -eq 1
}
try {
    & $Build CaisAmbarEditor Win64 Development "-Project=$Project" -WaitMutex
    if ($LASTEXITCODE -ne 0) { throw 'Falha de build UE; servidor nao iniciado.' }
    # Se a porta solicitada estiver ocupada, nao confiar em fallback do engine.
    $occupied = @(Get-NetUDPEndpoint -ErrorAction Stop | Where-Object LocalPort -eq $Port)
    if ($occupied.Count -ne 0) { throw 'Porta UDP ocupada; servidor nao iniciado.' }
    $serverLog = Join-Path $Evidence 'server.log'
    $server = Start-UE @("`"$Project`"",$Map,'-server','-nullrhi','-nosound','-unattended','-NoMessaging','-nosteam','-multihome=127.0.0.1',"-port=$Port","-abslog=`"$serverLog`"")
    $until = (Get-Date).AddSeconds(60)
    $ready = $false
    while ((Get-Date) -lt $until) {
        if (Assert-Loopback $server) { $ready = $true; break }
        Start-Sleep -Milliseconds 400
    }
    if (!$ready) { throw 'Bind exclusivo de loopback nao observado; nenhum cliente iniciado.' }
    foreach ($i in 1,2) {
        if (!(Assert-Loopback $server)) { throw 'Bind mudou; abortado.' }
        $log = Join-Path $Evidence ("client-$i.log")
        $x = 30 + ($i-1)*800
        $p = Start-UE @("`"$Project`"","127.0.0.1:$Port",'-game','-windowed','-ResX=780','-ResY=600',"-WinX=$x",'-WinY=40','-NoMessaging','-nosteam',"-abslog=`"$log`"")
        Write-Host "Cliente $i PID $($p.Id)"
    }
    Write-Host "Servidor PID $($server.Id); bind verificado 127.0.0.1:$Port; logs: $Evidence"
    Write-Host 'Feche as janelas dos clientes; o script encerra os processos restantes.'
    while (@($Children | Where-Object { $_.Id -ne $server.Id -and !$_.HasExited }).Count -gt 0) {
        if (!(Assert-Loopback $server)) { throw 'Bind deixou de ser exclusivo; encerrando.' }
        Start-Sleep -Milliseconds 400
    }
}
finally {
    # Somente processos iniciados por esta execução, nunca por nome de imagem.
    foreach ($p in $Children) {
        if (!$p.HasExited) { try { $p.Kill() } catch { Write-Warning 'Verifique o encerramento do PID registrado.' } }
    }
}
