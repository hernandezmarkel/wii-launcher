<#
Transición de WiiLauncher (Beta 2) a Erronka Ports sobre copias aisladas, con un feed local (127.0.0.1).
No toca GitHub ni los datos reales: WL_LOCALAPPDATA y WL_APPDATA apuntan a carpetas de -Work, y los
accesos directos de prueba van en WL_SHORTCUT_DIRS (solo builds de pruebas).

Necesita builds con -DWL_UPDATER_TESTING=ON y la misma clave pública de pruebas:
  -OldExe   wii-launcher.exe de la Beta 2 (1.1.0-beta.2, f0cd267)
  -NewExe   erronka-ports.exe 1.1.0-beta.2.1
  -NewerExe erronka-ports.exe 1.1.0-beta.2.2 (WL_VERSION_OVERRIDE), para la actualización siguiente
  -Release  wl_release.exe, -Key clave privada de pruebas
  -Roaming  copia de %APPDATA%\WiiLauncher para usar como datos (se copia otra vez; el original no se toca)
Uso:
  powershell -ExecutionPolicy Bypass -File tests\e2e\transicion-erronka.ps1 -OldExe ... -NewExe ... -NewerExe ... `
      -Release ... -Key ... -Work ... -Python ... -Fonts ... [-Roaming ...] [-PokemonCache ... -Rand ... -GamesRoot %LOCALAPPDATA%]
Resultados en <Work>\resultados.md.
#>
param(
    [Parameter(Mandatory)] [string]$OldExe,
    [Parameter(Mandatory)] [string]$NewExe,
    [Parameter(Mandatory)] [string]$NewerExe,
    [Parameter(Mandatory)] [string]$Release,
    [Parameter(Mandatory)] [string]$Key,
    [Parameter(Mandatory)] [string]$Work,
    [Parameter(Mandatory)] [string]$Python,
    [Parameter(Mandatory)] [string]$Fonts,
    [string]$Roaming = "",
    [string]$PokemonCache = "",
    [string]$Rand = "",
    [string]$GamesRoot = "",
    [string[]]$Only = @()
)
$ErrorActionPreference = "Stop"
$Only = @($Only | ForEach-Object { $_ -split "," } | Where-Object { $_ })
$repo = Resolve-Path "$PSScriptRoot\..\.."
$results = New-Object System.Collections.Generic.List[object]
$port = 18860
function Hash($p) { (Get-FileHash -LiteralPath $p -Algorithm SHA256).Hash.ToLower() }
function Want($id) { $Only.Count -eq 0 -or $Only -contains $id }
function Record($id, $scenario, $pass, $observed) {
    $results.Add([pscustomobject]@{ Id = $id; Escenario = $scenario; Estado = $(if ($pass) { "PASS" } else { "FAIL" }); Observado = $observed })
    Write-Host ("{0,-6} {1}  {2}" -f $id, $(if ($pass) { "PASS" } else { "FAIL" }), $observed)
}
function Tree-Hashes($dir) {
    $map = @{}
    if (-not (Test-Path -LiteralPath $dir)) { return $map }
    Get-ChildItem -LiteralPath $dir -Recurse -File | ForEach-Object { $map[$_.FullName.Substring($dir.Length)] = Hash $_.FullName }
    return $map
}
function Same-Tree($a, $b) {
    if ($a.Count -ne $b.Count) { return $false }
    foreach ($k in $a.Keys) { if ($a[$k] -ne $b[$k]) { return $false } }
    return $true
}
function Read-Shared($path) {
    if (-not (Test-Path -LiteralPath $path)) { return "" }
    try {
        $s = [IO.File]::Open($path, [IO.FileMode]::Open, [IO.FileAccess]::Read, [IO.FileShare]::ReadWrite -bor [IO.FileShare]::Delete)
        try { return [IO.StreamReader]::new($s).ReadToEnd() } finally { $s.Dispose() }
    } catch [IO.IOException] { return "" }
}

function New-Case($name, $exe, [switch]$WithInstall) {
    $root = Join-Path $Work $name
    if (Test-Path $root) { Remove-Item -Recurse -Force $root }
    $inst = Join-Path $root "instalacion"
    New-Item -ItemType Directory -Force "$inst\manifests", "$inst\fonts", "$inst\pokemon\gen5", "$root\local\WiiLauncher", "$root\roaming", "$root\accesos" | Out-Null
    Copy-Item $exe "$inst\wii-launcher.exe"
    Copy-Item "$repo\manifests\*.toml" "$inst\manifests\"
    Copy-Item "$Fonts\Inter-Regular.ttf", "$Fonts\Inter-SemiBold.ttf" "$inst\fonts\"
    Set-Content "$inst\pokemon\gen5\gen5.exe" "gen5 antiguo de la Beta 2 (de prueba)" -Encoding ascii
    if ($Roaming) { Copy-Item -Recurse $Roaming "$root\roaming\WiiLauncher" }
    else { New-Item -ItemType Directory -Force "$root\roaming\WiiLauncher\pokemon\saves" | Out-Null; Set-Content "$root\roaming\WiiLauncher\pokemon\saves\slots.json" '{"prueba":1}' }
    if ($WithInstall -and $PokemonCache) {
        # Copia de una instalación de Pokémon (y la expansión) con su registro .install apuntando a la copia.
        $cache = "$root\local\WiiLauncher\pokemon\cache"
        New-Item -ItemType Directory -Force $cache | Out-Null
        foreach ($rec in Get-ChildItem "$PokemonCache\*.install") {
            $src = (Get-Content $rec.FullName -Raw).Trim()
            $edition = $rec.BaseName
            $dst = "$cache\$edition\$(Split-Path $src -Leaf)"
            New-Item -ItemType Directory -Force (Split-Path $dst) | Out-Null
            & robocopy $src $dst /E /NFL /NDL /NJH /NJS /NP | Out-Null
            [IO.File]::WriteAllText("$cache\$($rec.Name)", $dst)
        }
        if (Test-Path "$PokemonCache\expansion") { & robocopy "$PokemonCache\expansion" "$cache\expansion" /E /NFL /NDL /NJH /NJS /NP | Out-Null }
    }
    if ($WithInstall -and $GamesRoot) {
        # Ports de wii_recomp (Wii Party, MP9…): solo lo que mira la detección (ejecutable, revisión y boot.bin del disco).
        foreach ($m in Get-ChildItem "$repo\manifests\*.toml") {
            $t = Get-Content $m.FullName -Raw
            if ($t -notmatch '(?m)^install_folder = "([^"]+)"') { continue }
            $folder = $Matches[1]
            if ($t -notmatch '(?m)^executable = "([^"]+)"') { continue }
            $exeRel = $Matches[1] -replace '/', '\'
            $src = Join-Path $GamesRoot $folder
            if (-not (Test-Path "$src\$exeRel")) { continue }
            $dst = "$root\local\$folder"
            New-Item -ItemType Directory -Force (Split-Path "$dst\$exeRel") | Out-Null
            Copy-Item "$src\$exeRel" "$dst\$exeRel"
            if (Test-Path "$src\.launcher-revision") { Copy-Item "$src\.launcher-revision" "$dst\" }
            foreach ($boot in Get-ChildItem "$src\games\*\extracted\sys\boot.bin" -ErrorAction SilentlyContinue) {
                $rel = $boot.FullName.Substring($src.Length)
                New-Item -ItemType Directory -Force (Split-Path "$dst$rel") | Out-Null
                Copy-Item $boot.FullName "$dst$rel"
            }
        }
    }
    [IO.File]::WriteAllText("$root\local\WiiLauncher\prefs.ini", "online_name=Tester`nupdate.channel=beta`n")
    $shell = New-Object -ComObject WScript.Shell
    $lnk = $shell.CreateShortcut("$root\accesos\Wii Launcher.lnk")
    $lnk.TargetPath = "$inst\wii-launcher.exe"; $lnk.WorkingDirectory = $inst; $lnk.Save()
    return @{ Root = $root; Inst = $inst; Local = "$root\local"; Roaming = "$root\roaming"; Links = "$root\accesos" }
}

function New-Feed($name, $ver, $exe) {
    $f = Join-Path $Work "feed-$name"
    if (Test-Path $f) { Remove-Item -Recurse -Force $f }
    $pkg = Join-Path $Work "pkg-$name"
    if (Test-Path $pkg) { Remove-Item -Recurse -Force $pkg }
    New-Item -ItemType Directory -Force "$pkg\manifests", "$pkg\fonts" | Out-Null
    Copy-Item $exe "$pkg\erronka-ports.exe"
    Copy-Item "$repo\manifests\*.toml" "$pkg\manifests\"
    Copy-Item "$Fonts\Inter-Regular.ttf", "$Fonts\Inter-SemiBold.ttf" "$pkg\fonts\"
    $dl = "$f\download\v$ver"
    New-Item -ItemType Directory -Force $dl, "$f\latest" | Out-Null
    Set-Content "$Work\notas.txt" "- Erronka Ports $ver de prueba." -Encoding utf8
    & $Release pack $pkg $dl $ver beta "$Work\notas.txt" | Out-Null
    if ($LASTEXITCODE) { throw "pack falló" }
    $env:WL_UPDATE_SIGNING_KEY_FILE = $Key
    & $Release sign "$dl\update.txt" | Out-Null
    Remove-Item Env:\WL_UPDATE_SIGNING_KEY_FILE
    Copy-Item "$dl\update.txt" "$f\latest\update.txt"
    Set-Content "$f\releases.json" "[{`"tag_name`":`"v$ver`"}]" -Encoding ascii
    return $f
}

function Start-Feed($root) {
    $script:port++
    $p = Start-Process $Python -ArgumentList "-I", "`"$repo\tests\e2e\feed_server.py`"", "`"$root`"", $script:port -PassThru -WindowStyle Hidden
    Start-Sleep -Milliseconds 800
    return @{ Proc = $p; Url = "http://127.0.0.1:$($script:port)/" }
}

function Stop-Case($c) {
    Get-Process -Name "wii-launcher", "erronka-ports", "aplicador" -ErrorAction SilentlyContinue | Where-Object {
        $_.Path -and ($_.Path.StartsWith($c.Root, [StringComparison]::OrdinalIgnoreCase))
    } | Stop-Process -Force -ErrorAction SilentlyContinue
}

function Run-Case($c, $exeName, $feedUrl, [scriptblock]$until, [hashtable]$extraEnv = @{}, [int]$timeout = 120, [string]$snap = "", [string[]]$extraArgs = @()) {
    $env:WL_LOCALAPPDATA = $c.Local
    $env:WL_APPDATA = $c.Roaming
    $env:WL_UPDATE_FEED = $feedUrl
    $env:WL_UPDATE_INTERVAL_S = "0"
    $env:WL_SHORTCUT_DIRS = $c.Links
    foreach ($k in $extraEnv.Keys) { Set-Item "Env:\$k" $extraEnv[$k] }
    $sw = [Diagnostics.Stopwatch]::StartNew()
    Start-Process (Join-Path $c.Inst $exeName) -ArgumentList (@("--auto-update") + $extraArgs) | Out-Null
    $ok = $false
    while ($sw.Elapsed.TotalSeconds -lt $timeout) {
        Start-Sleep -Milliseconds 500
        if (& $until) { $ok = $true; break }
    }
    $secs = [math]::Round($sw.Elapsed.TotalSeconds, 1)
    Start-Sleep -Seconds 2
    if ($snap) {
        Start-Sleep -Seconds 6
        Add-Type -AssemblyName System.Windows.Forms, System.Drawing
        $b = [Windows.Forms.Screen]::PrimaryScreen.Bounds
        $bmp = New-Object Drawing.Bitmap $b.Width, $b.Height
        $g = [Drawing.Graphics]::FromImage($bmp); $g.CopyFromScreen($b.Location, [Drawing.Point]::Empty, $b.Size)
        $bmp.Save($snap); $g.Dispose(); $bmp.Dispose()
    }
    Stop-Case $c
    foreach ($k in $extraEnv.Keys) { Remove-Item "Env:\$k" -ErrorAction SilentlyContinue }
    Remove-Item Env:\WL_UPDATE_FEED, Env:\WL_LOCALAPPDATA, Env:\WL_APPDATA, Env:\WL_SHORTCUT_DIRS -ErrorAction SilentlyContinue
    return @{ Ok = $ok; Secs = $secs }
}
function Journal($c) { Read-Shared "$($c.Local)\WiiLauncher\updates\journal.txt" }
function Log-Text($c) { Read-Shared "$($c.Local)\WiiLauncher\updater.log" }
function Link-Target($c) { (New-Object -ComObject WScript.Shell).CreateShortcut("$($c.Links)\Wii Launcher.lnk").TargetPath }

New-Item -ItemType Directory -Force $Work | Out-Null
$hOld = Hash $OldExe; $hNew = Hash $NewExe; $hNewer = Hash $NewerExe
$feed = New-Feed "beta.2.1" "1.1.0-beta.2.1" $NewExe
$srv = Start-Feed $feed
$feed2 = New-Feed "beta.2.2" "1.1.0-beta.2.2" $NewerExe
$srv2 = Start-Feed $feed2
try {
    if (Want "TR-01") {
        $c = New-Case "tr01" $OldExe -WithInstall
        $roamBefore = Tree-Hashes $c.Roaming
        $localPokemon = Tree-Hashes "$($c.Local)\WiiLauncher\pokemon\cache"
        $r = Run-Case $c "wii-launcher.exe" $srv.Url {
            ((Journal $c) -match "state = done") -and -not (Test-Path "$($c.Inst)\wii-launcher.exe")
        }
        $j = Journal $c
        $erronka = Test-Path "$($c.Inst)\erronka-ports.exe"
        $hashOk = $erronka -and (Hash "$($c.Inst)\erronka-ports.exe") -eq $hNew
        $legacyGone = -not (Test-Path "$($c.Inst)\wii-launcher.exe")
        Record "TR-01" "Beta 2 -> Erronka Ports con el updater antiguo" ($r.Ok -and $hashOk -and $j -match "health = ok") "done y salud en $($r.Secs) s; erronka-ports.exe = 1.1.0-beta.2.1: $hashOk"
        Record "TR-02" "wii-launcher.exe retirado tras la transición" $legacyGone "wii-launcher.exe presente: $(-not $legacyGone)"
        $target = Link-Target $c
        Record "TR-03" "Acceso directo redirigido a erronka-ports.exe" ($target -ieq "$($c.Inst)\erronka-ports.exe") "destino: $target"
        $backup = "$($c.Inst)\.wl-backup\1.1.0-beta.2\wii-launcher.exe"
        Record "TR-04" "Copia de seguridad de la Beta 2 conservada" ((Test-Path $backup) -and (Hash $backup) -eq $hOld) "backup: $(Test-Path $backup)"
        $roamAfter = Tree-Hashes $c.Roaming
        Record "TR-05" "Partidas y datos de %APPDATA%\WiiLauncher idénticos (SHA-256 de cada archivo)" (Same-Tree $roamBefore $roamAfter) "$($roamBefore.Count) archivos antes, $($roamAfter.Count) después"
        Record "TR-06" "Instalaciones y expansión de %LOCALAPPDATA%\WiiLauncher\pokemon idénticas" (Same-Tree $localPokemon (Tree-Hashes "$($c.Local)\WiiLauncher\pokemon\cache")) "$($localPokemon.Count) archivos"
        $prefs = Get-Content "$($c.Local)\WiiLauncher\prefs.ini" -Raw
        Record "TR-07" "Preferencias conservadas" ($prefs -match "online_name=Tester") "prefs.ini con online_name"
        Record "TR-08" "El gen5.exe suelto de la Beta 2 no se usa ni se borra" ((Get-Content "$($c.Inst)\pokemon\gen5\gen5.exe" -Raw) -match "de prueba") "pokemon\gen5\gen5.exe intacto"
        $log = Log-Text $c
        Record "TR-09" "Registro del puente y de la retirada" ($log -match "puente: erronka-ports.exe colocado" -and $log -match "retirado wii-launcher.exe") (($log -split "`n" | Where-Object { $_ -match "puente|retirad" }) -join " | ").Trim()

        if (Want "TR-10") {
            # Con el feed al día el launcher solo pide releases.json (e instaladores.txt): no descarga nada.
            $hits = { ([regex]::Matches((Read-Shared "$feed\server.log"), "releases\.json")).Count }
            $before = & $hits
            $journalBefore = Journal $c
            $r2 = Run-Case $c "erronka-ports.exe" $srv.Url { (& $hits) -gt $before } -timeout 40 -snap "$Work\tr10-erronka.png"
            $quiet = (Journal $c) -eq $journalBefore
            Record "TR-10" "Reabrir Erronka Ports con el mismo feed: al día, sin bucle" ($r2.Ok -and $quiet -and -not (Test-Path "$($c.Inst)\wii-launcher.exe") -and (Hash "$($c.Inst)\erronka-ports.exe") -eq $hNew) "consulta el feed: $($r2.Ok); diario sin cambios: $quiet; wii-launcher.exe no reaparece"
        }
        if ((Want "TR-13") -and $GamesRoot) {
            $ports = @(Get-ChildItem "$($c.Local)" -Directory | Where-Object { $_.Name -ne "WiiLauncher" } | ForEach-Object Name)
            $r4 = Run-Case $c "erronka-ports.exe" $srv.Url { $true } -timeout 5 -snap "$Work\tr13-pokemon.png" -extraArgs @("--pokemon")
            Record "TR-13" "Ports existentes detectados tras la transición (ver capturas tr10 y tr13)" ($ports.Count -gt 0) "copias mínimas de: $($ports -join ', '); Pokémon con su instalación copiada"
        }
        if (Want "TR-11") {
            $r3 = Run-Case $c "erronka-ports.exe" $srv2.Url { ((Journal $c) -match "to = 1.1.0-beta.2.2") -and ((Journal $c) -match "state = done") }
            $j3 = Journal $c
            Record "TR-11" "Erronka 1.1.0-beta.2.1 -> 1.1.0-beta.2.2 con el updater nuevo" ($r3.Ok -and (Hash "$($c.Inst)\erronka-ports.exe") -eq $hNewer -and $j3 -match "exe = erronka-ports.exe" -and -not (Test-Path "$($c.Inst)\wii-launcher.exe")) "done en $($r3.Secs) s; exe nuevo en su sitio; sin wii-launcher.exe"
            Record "TR-12" "Partidas idénticas tras dos actualizaciones" (Same-Tree $roamBefore (Tree-Hashes $c.Roaming)) "$($roamBefore.Count) archivos"
        }
        if ((Want "TR-40") -and $Rand) {
            # Tras la transición, las Randomlockes v10 siguen en su sitio y la migración de «Mejores movimientos»
            # (el mismo prepare_random_run que llama erronka-ports.exe antes de jugar) las encuentra y migra.
            $runs = @(Get-ChildItem "$($c.Roaming)\WiiLauncher\pokemon\saves" -Recurse -Filter run.json | Where-Object { $_.Directory.Name -eq "random" })
            $isPending = { param($t) $t -match '"algorithm": "wl-rand-gen5-10"' -and $t -match 'betterMovesets.":1' -and $t -notmatch 'moves.":3' -and $t -notmatch '"trainerMovesMigration"' }
            $pending = @($runs | Where-Object { & $isPending (Get-Content $_.FullName -Raw) })
            $notes = @()
            $allOk = $pending.Count -gt 0
            foreach ($run in $runs) {
                $expect = & $isPending (Get-Content $run.FullName -Raw)
                $patchBefore = Hash (Join-Path $run.Directory.FullName "run.g5rp")
                $dir = $run.Directory.FullName
                $edition = $run.Directory.Parent.Parent.Name
                $rom = @(Get-ChildItem "$($c.Local)\WiiLauncher\pokemon\cache\$edition" -Recurse -Filter rom.nds -ErrorAction SilentlyContinue)[0]
                if (-not $rom -and $PokemonCache) { $rom = @(Get-ChildItem "$PokemonCache\$edition" -Recurse -Filter rom.nds)[0] }
                $save = Join-Path $run.Directory.Parent.FullName "save.bin"
                $saveBefore = if (Test-Path $save) { Hash $save } else { "" }
                $out = (& $Rand prepare-run $dir $rom.FullName 2>&1 | Out-String).Trim()
                $code = $LASTEXITCODE
                $json = Get-Content $run.FullName -Raw
                $migrated = if ($expect) { $json -match '"trainerMovesMigration": 1' } else { (Hash (Join-Path $dir "run.g5rp")) -eq $patchBefore -and $json -notmatch '"trainerMovesMigration"' }
                $saveSame = (-not $saveBefore) -or ((Hash $save) -eq $saveBefore)
                $again = (& $Rand prepare-run $dir $rom.FullName 2>&1 | Out-String).Trim()
                $idem = (Get-Content $run.FullName -Raw) -eq $json
                $allOk = $allOk -and $code -eq 0 -and $migrated -and $saveSame -and $idem
                $notes += "$edition/$($run.Directory.Parent.Name): $(if ($expect) { 'pendiente, migrada' } else { 'no aplica, sin tocar' })=$migrated guardado idéntico=$saveSame segunda vez sin cambios=$idem ($($out -replace '\s+', ' '))"
            }
            Record "TR-40" "Migración de «Mejores movimientos» encontrada y aplicada tras la transición" $allOk "$($pending.Count) de $($runs.Count) Randomlockes pendientes. $($notes -join ' || ')"
        }
    }

    if (Want "TR-20") {
        $c = New-Case "tr20" $OldExe
        $roamBefore = Tree-Hashes $c.Roaming
        $r = Run-Case $c "wii-launcher.exe" $srv.Url { ((Journal $c) -match "state = rolled_back") -and ((Log-Text $c) -match "rollback completo[\s\S]*comprobaci") } -extraEnv @{ WL_UPDATER_FAULT = "no-health" } -timeout 150
        Start-Sleep -Seconds 1
        $launches = ([regex]::Matches((Log-Text $c), "aplicador lanzado")).Count
        $restored = (Hash "$($c.Inst)\wii-launcher.exe") -eq $hOld
        $noErronka = -not (Test-Path "$($c.Inst)\erronka-ports.exe")
        Record "TR-20" "Erronka no arranca: el updater de la Beta 2 vuelve atrás" ($r.Ok -and $restored -and $noErronka) "rolled_back en $($r.Secs) s; Beta 2 restaurada: $restored; sin erronka-ports.exe: $noErronka"
        Record "TR-23" "Tras la vuelta atrás, la Beta 2 reabierta avisa y no reintenta sola (sin bucle)" ($launches -eq 1) "aplicador lanzado $launches vez/veces; la Beta 2 solo reinstala si el usuario pulsa Instalar"
        Record "TR-21" "Partidas idénticas tras la vuelta atrás" (Same-Tree $roamBefore (Tree-Hashes $c.Roaming)) "$($roamBefore.Count) archivos"
        Record "TR-22" "Acceso directo sigue apuntando a wii-launcher.exe" ((Link-Target $c) -ieq "$($c.Inst)\wii-launcher.exe") "destino: $(Link-Target $c)"
    }

    if (Want "TR-30") {
        # Alguien abre a mano un wii-launcher.exe nuevo junto a un erronka-ports.exe más moderno: no se rebaja.
        $c = New-Case "tr30" $NewExe
        Copy-Item $NewerExe "$($c.Inst)\erronka-ports.exe"
        $r = Run-Case $c "wii-launcher.exe" "http://127.0.0.1:9/" { (Log-Text $c) -match "retirado wii-launcher.exe" } -timeout 40
        Record "TR-30" "Puente sin actualización: no sustituye un erronka-ports.exe existente" ($r.Ok -and (Hash "$($c.Inst)\erronka-ports.exe") -eq $hNewer) "erronka-ports.exe conservado (1.1.0-beta.2.2)"
    }
} finally {
    foreach ($s in @($srv, $srv2)) { Stop-Process $s.Proc -Force -ErrorAction SilentlyContinue }
}
$md = @("# Transición WiiLauncher -> Erronka Ports (feed local)", "", "| Id | Escenario | Estado | Observado |", "|---|---|---|---|")
foreach ($r in $results) { $md += "| $($r.Id) | $($r.Escenario) | $($r.Estado) | $($r.Observado -replace '\|', '/') |" }
$md | Set-Content "$Work\resultados.md" -Encoding utf8
$fail = @($results | Where-Object Estado -ne "PASS").Count
Write-Host "$($results.Count - $fail)/$($results.Count) PASS"
exit $fail
