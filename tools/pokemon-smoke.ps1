# Smoke headless de Blanco 2 / Negro 2 con gen5 (F2). Estado aislado, watchdog, informe y código de salida.
# Todo lo generado (capturas, save.bin, informe) queda en una carpeta local fuera de Git.
# Uso: .\tools\pokemon-smoke.ps1 -Cache <instalación> [-Inputs archivo] [-Frames 2300] [-State carpeta] [-RequireSaveChange]
# Salida: 0 PASS (fotograma y requisitos), 1 FAIL (fotograma o guardado sin verificar), 2 BLOCKED (sin instalación/gen5).
# Llegar al fotograma no prueba el escenario: las capturas se revisan aparte (ver TESTS.md).
param(
    [Parameter(Mandatory)][string]$Cache,
    [string]$Inputs,
    [string]$Touches,
    [UInt64]$Frames = 2300,
    [UInt64]$Seconds = 900,
    [UInt64]$ScreenshotEvery = 300,
    [string]$State,             # carpeta con save.bin/firmware.bin de partida; se copia, nunca se modifica
    [string]$Name = 'smoke',
    [string]$Out = (Join-Path $env:LOCALAPPDATA 'Gen5Toolchain\qa\runs'),
    [string]$Gen5 = $env:WL_GEN5_EXE,
    [switch]$RequireSaveChange  # exigir que gen5 cree o cambie el archivo de guardado
)
$ErrorActionPreference = 'Stop'
if (-not $Gen5 -or -not (Test-Path -LiteralPath $Gen5)) { Write-Host 'BLOCKED: falta gen5.exe (WL_GEN5_EXE)'; exit 2 }
if (-not (Test-Path -LiteralPath (Join-Path $Cache 'manifest.json'))) { Write-Host "BLOCKED: no hay instalación en $Cache"; exit 2 }
$run = Join-Path $Out ("{0}-{1}" -f (Get-Date -Format 'yyyyMMdd-HHmmss'), $Name)
$stateDir = Join-Path $run 'state'
New-Item -ItemType Directory -Force -Path $stateDir, (Join-Path $run 'screens') | Out-Null
if ($State) { Copy-Item -Path (Join-Path $State '*.bin') -Destination $stateDir }
$savePath = Join-Path $stateDir 'save.bin'
$beforeSave = if (Test-Path -LiteralPath $savePath -PathType Leaf) {
    (Get-FileHash -LiteralPath $savePath -Algorithm SHA256).Hash
}
$names = 'GEN5_INPUT', 'GEN5_INPUT_FILE', 'GEN5_TOUCH', 'GEN5_STATE_DIR', 'GEN5_BOOT_SECONDS', 'GEN5_SCREEN_EVERY', 'GEN5_SETTINGS_FILE'
$previous = @{}
foreach ($n in $names) { $previous[$n] = [Environment]::GetEnvironmentVariable($n) }
$sw = [Diagnostics.Stopwatch]::StartNew()
try {
    $env:GEN5_INPUT = $null
    $env:GEN5_INPUT_FILE = $null
    if ($Inputs) {
        Copy-Item -LiteralPath $Inputs -Destination (Join-Path $run 'replay.inputs')
        $env:GEN5_INPUT_FILE = (Resolve-Path -LiteralPath (Join-Path $run 'replay.inputs')).ProviderPath
    }
    $env:GEN5_TOUCH = $null
    if ($Touches) {
        $env:GEN5_TOUCH = (Get-Content -LiteralPath $Touches | ForEach-Object { ($_ -split '#', 2)[0].Trim() } | Where-Object { $_ }) -join ','
    }
    $env:GEN5_STATE_DIR = $stateDir
    $env:GEN5_SETTINGS_FILE = Join-Path $run 'pc-settings.json'
    $env:GEN5_BOOT_SECONDS = "$Seconds"
    $env:GEN5_SCREEN_EVERY = "$ScreenshotEvery"
    # Los avisos de gen5 por stderr no deben detener el smoke (ErrorActionPreference Stop en PowerShell 5.1).
    $ErrorActionPreference = 'Continue'
    & $Gen5 boot $Cache $Frames (Join-Path $run 'screens') 2>&1 | ForEach-Object { "$_" } | Set-Content -LiteralPath (Join-Path $run 'report.txt') -Encoding utf8
    $code = $LASTEXITCODE
    $ErrorActionPreference = 'Stop'
} finally {
    foreach ($n in $names) { [Environment]::SetEnvironmentVariable($n, $previous[$n]) }
}
$report = Join-Path $run 'report.txt'
$reached = Select-String -LiteralPath $report -SimpleMatch "=== stopped: reached frame $Frames" -Quiet
$afterSave = if (Test-Path -LiteralPath $savePath -PathType Leaf) {
    (Get-FileHash -LiteralPath $savePath -Algorithm SHA256).Hash
}
$saveChanged = [bool]($afterSave -and $afterSave -ne $beforeSave)
$result = if ($code -eq 0 -and $reached -and (-not $RequireSaveChange -or $saveChanged)) { 'PASS' } else { 'FAIL' }
$summary = [ordered]@{
    scenario = $Name; result = $result; exit = $code; frames = $Frames; seconds = [math]::Round($sw.Elapsed.TotalSeconds, 1)
    gen5 = (& $Gen5 version --json | ConvertFrom-Json).version
    game = (Get-Content -LiteralPath (Join-Path $Cache 'manifest.json') -Raw | ConvertFrom-Json).game
    save_written = [bool]$afterSave
    save_changed = $saveChanged
    save_change_required = [bool]$RequireSaveChange
    last_lines = @(Get-Content -LiteralPath $report -Tail 4)
}
$summary | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $run 'summary.json') -Encoding utf8
Write-Host "$result $Name ($($summary.seconds) s) -> $run"
if ($result -eq 'PASS') { exit 0 } else { exit 1 }
