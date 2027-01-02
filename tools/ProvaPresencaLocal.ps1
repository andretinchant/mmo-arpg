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
function Assert-Loopback($Process,[int]$ExpectedPort=0) {
    if ($Process.HasExited) { return $false }
    # Inspecao apos start, por PID, sem confiar em texto de log.
    # Erro de enumeracao falha fechado.
    $udp = @(Get-NetUDPEndpoint -ErrorAction Stop | Where-Object OwningProcess -eq $Process.Id)
    $tcp = @(Get-NetTCPConnection -ErrorAction Stop | Where-Object OwningProcess -eq $Process.Id)
    $bad = @($udp + $tcp | Where-Object LocalAddress -ne '127.0.0.1')
    if ($bad.Count -gt 0) { throw "PID $($Process.Id): endereco local nao-loopback; abortado." }
    $external = @($tcp | Where-Object {
        $_.State -notin @('Listen','Bound') -and $_.RemoteAddress -ne '127.0.0.1'
    })
    if ($external.Count -gt 0) { throw "PID $($Process.Id): conexao TCP nao-loopback; abortado." }
    if ($Process.HasExited) { return $false }
    if ($ExpectedPort -eq 0) { return $udp.Count -gt 0 }
    $game = @($udp | Where-Object LocalPort -eq $ExpectedPort)
    return $game.Count -eq 1
}
function Wait-LocalEndpoint($Starting,[int]$ExpectedPort=0) {
    $until = (Get-Date).AddSeconds(60)
    while ((Get-Date) -lt $until) {
        # Os processos previamente admitidos continuam sob verificacao.
        foreach ($prior in $Children) {
            if ($prior.Id -eq $Starting.Id) { continue }
            $wanted = if ($prior.Id -eq $server.Id) { $Port } else { 0 }
            if (!(Assert-Loopback $prior $wanted)) { throw "Bind anterior desapareceu: PID $($prior.Id)." }
        }
        if (Assert-Loopback $Starting $ExpectedPort) { return }
        if ($Starting.HasExited) { throw "PID $($Starting.Id) encerrou antes do bind." }
        Start-Sleep -Milliseconds 400
    }
    throw "PID $($Starting.Id): bind exclusivo nao observado; abortado."
}
try {
    & $Build CaisAmbarEditor Win64 Development "-Project=$Project" -WaitMutex
    if ($LASTEXITCODE -ne 0) { throw 'Falha de build UE; servidor nao iniciado.' }
    # Se a porta solicitada estiver ocupada, nao confiar em fallback do engine.
    $occupied = @(Get-NetUDPEndpoint -ErrorAction Stop | Where-Object LocalPort -eq $Port)
    if ($occupied.Count -ne 0) { throw 'Porta UDP ocupada; servidor nao iniciado.' }
    $serverLog = Join-Path $Evidence 'server.log'
    $server = Start-UE @("`"$Project`"",$Map,'-server','-nullrhi','-nosound','-unattended','-NoMessaging','-nosteam','-multihome=127.0.0.1',"-port=$Port","-abslog=`"$serverLog`"")
    Wait-LocalEndpoint $server $Port
    foreach ($i in 1,2) {
        foreach ($prior in $Children) {
            $wanted = if ($prior.Id -eq $server.Id) { $Port } else { 0 }
            if (!(Assert-Loopback $prior $wanted)) { throw "Bind mudou: PID $($prior.Id); abortado." }
        }
        $log = Join-Path $Evidence ("client-$i.log")
        $x = 30 + ($i-1)*800
        $p = Start-UE @("`"$Project`"","127.0.0.1:$Port",'-game','-windowed','-ResX=780','-ResY=600',"-WinX=$x",'-WinY=40','-NoMessaging','-nosteam','-multihome=127.0.0.1',"-abslog=`"$log`"")
        Wait-LocalEndpoint $p
        Write-Host "Cliente $i PID $($p.Id); bind local verificado"
    }
    Write-Host "Servidor PID $($server.Id); bind verificado 127.0.0.1:$Port; logs: $Evidence"
    Write-Host 'Feche as janelas dos clientes; o script encerra os processos restantes.'
    while (@($Children | Where-Object { $_.Id -ne $server.Id -and !$_.HasExited }).Count -gt 0) {
        if (!(Assert-Loopback $server $Port)) { throw 'Bind deixou de ser exclusivo; encerrando.' }
        foreach ($client in $Children) {
            if ($client.Id -eq $server.Id -or $client.HasExited) { continue }
            if (!(Assert-Loopback $client) -and !$client.HasExited) {
                throw "Bind do cliente desapareceu: PID $($client.Id)."
            }
        }
        Start-Sleep -Milliseconds 400
    }
}
finally {
    # Somente objetos de processo iniciados nesta execucao; nunca por nome
    # de imagem nem por novo lookup de PID. Confirma encerramento de todos.
    $cleanupFailures = [System.Collections.Generic.List[int]]::new()
    foreach ($p in $Children) {
        try {
            if (!$p.HasExited) {
                try { $p.Kill() } catch { if (!$p.HasExited) { throw } }
            }
            if (!$p.WaitForExit(10000) -or !$p.HasExited) {
                throw "Tempo de encerramento excedido"
            }
            Write-Host "PID $($p.Id): encerramento confirmado."
        } catch {
            $cleanupFailures.Add($p.Id)
        }
    }
    if ($cleanupFailures.Count -gt 0) {
        throw "Encerramento NAO confirmado dos PIDs desta execucao: $($cleanupFailures -join ', '). Verificar manualmente; nao executar de novo."
    }
}
