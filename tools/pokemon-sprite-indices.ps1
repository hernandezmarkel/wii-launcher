# Convierte los sprites PNG de 96x96 de una especie (frente, espalda y sus variocolor) al formato intermedio
# G5SP que empaqueta wl_pokemon_rand: índices de 4 bits y dos paletas de 16 colores (normal y variocolor) en BGR555.
# Solo para la expansión local: los PNG y el .g5sp quedan fuera de Git.
# Uso: .\tools\pokemon-sprite-indices.ps1 -Folder <carpeta con 906.png, back-906.png, shiny-906.png, back-shiny-906.png> -Number 906 -Out <archivo.g5sp>
param(
    [Parameter(Mandatory)][string]$Folder,
    [Parameter(Mandatory)][int]$Number,
    [Parameter(Mandatory)][string]$Out
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing

function Read-Pixels([string]$path) {
    $image = [Drawing.Bitmap]::FromFile($path)
    try {
        if ($image.Width -ne 96 -or $image.Height -ne 96) { throw "$path no mide 96x96" }
        $pixels = New-Object 'int[]' (96 * 96)
        for ($y = 0; $y -lt 96; $y++) { for ($x = 0; $x -lt 96; $x++) { $pixels[$y * 96 + $x] = $image.GetPixel($x, $y).ToArgb() } }
        return , $pixels
    } finally { $image.Dispose() }
}
# Color de 32 bits -> BGR555 (los bits bajos se pierden como en la DS); transparente si alfa < 128.
function To-555([int]$argb) {
    if ((($argb -shr 24) -band 0xFF) -lt 128) { return -1 }
    $r = ($argb -shr 19) -band 31; $g = ($argb -shr 11) -band 31; $b = ($argb -shr 3) -band 31
    return $r -bor ($g -shl 5) -bor ($b -shl 10)
}

$front = Read-Pixels (Join-Path $Folder "$Number.png")
$back = Read-Pixels (Join-Path $Folder "back-$Number.png")
$frontShiny = Read-Pixels (Join-Path $Folder "shiny-$Number.png")
$backShiny = Read-Pixels (Join-Path $Folder "back-shiny-$Number.png")

# Colores de frente y espalda por frecuencia; el índice 0 es el transparente.
$counts = @{}
foreach ($set in @($front, $back)) { foreach ($p in $set) { $c = To-555 $p; if ($c -ge 0) { $counts[$c] = 1 + [int]$counts[$c] } } }
$colors = @($counts.GetEnumerator() | Sort-Object Value -Descending | ForEach-Object { [int]$_.Key })
$palette = @(0) + ($colors | Select-Object -First 15)
function Nearest([int]$c) {
    $best = 1; $bestDistance = [int]::MaxValue
    for ($i = 1; $i -lt $palette.Count; $i++) {
        $p = $palette[$i]
        $d = [math]::Pow(($c -band 31) - ($p -band 31), 2) + [math]::Pow((($c -shr 5) -band 31) - (($p -shr 5) -band 31), 2) + [math]::Pow((($c -shr 10) -band 31) - (($p -shr 10) -band 31), 2)
        if ($d -lt $bestDistance) { $bestDistance = $d; $best = $i }
    }
    return $best
}
$lookup = @{}
function Index-Of([int]$argb) {
    $c = To-555 $argb
    if ($c -lt 0) { return 0 }
    if (-not $lookup.ContainsKey($c)) { $lookup[$c] = Nearest $c }
    return $lookup[$c]
}
$frontIndices = New-Object 'byte[]' 9216; $backIndices = New-Object 'byte[]' 9216
for ($i = 0; $i -lt 9216; $i++) { $frontIndices[$i] = Index-Of $front[$i]; $backIndices[$i] = Index-Of $back[$i] }

# Paleta variocolor: el color que tiene cada índice en el sprite variocolor, en las mismas posiciones.
$shiny = New-Object 'int[]' 16
for ($i = 0; $i -lt 16; $i++) { $shiny[$i] = $palette[[math]::Min($i, $palette.Count - 1)] }
$seen = New-Object 'bool[]' 16
foreach ($pair in @(@($frontIndices, $frontShiny), @($backIndices, $backShiny))) {
    for ($i = 0; $i -lt 9216; $i++) {
        $index = $pair[0][$i]; $c = To-555 $pair[1][$i]
        if ($index -gt 0 -and $c -ge 0 -and -not $seen[$index]) { $shiny[$index] = $c; $seen[$index] = $true }
    }
}

$buffer = New-Object System.Collections.Generic.List[byte]
$buffer.AddRange([Text.Encoding]::ASCII.GetBytes('G5SP'))
$buffer.AddRange([BitConverter]::GetBytes([uint16]$Number))
$buffer.AddRange([BitConverter]::GetBytes([uint16]($palette.Count - 1)))
for ($i = 0; $i -lt 16; $i++) { $buffer.AddRange([BitConverter]::GetBytes([uint16]($(if ($i -lt $palette.Count) { $palette[$i] } else { 0 })))) }
for ($i = 0; $i -lt 16; $i++) { $buffer.AddRange([BitConverter]::GetBytes([uint16]$shiny[$i])) }
$buffer.AddRange($frontIndices); $buffer.AddRange($backIndices)
[IO.File]::WriteAllBytes($Out, $buffer.ToArray())
Write-Host ("G5SP {0}: {1} colores (de {2} distintos), {3} bytes" -f $Number, ($palette.Count - 1), $colors.Count, $buffer.Count)
