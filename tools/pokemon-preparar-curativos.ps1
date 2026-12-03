# Prepara un lote local. Los PNG se proporcionan por separado y quedan fuera del repositorio.
param(
    [Parameter(Mandatory)][string]$Rom,
    [Parameter(Mandatory)][string]$Base,
    [Parameter(Mandatory)][string]$PokeApiCsv,
    [Parameter(Mandatory)][string]$IconDir,
    [Parameter(Mandatory)][string]$OutDir,
    [Parameter(Mandatory)][string]$Tool,
    [switch]$TiendasQA
)
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Drawing
$temporary = Join-Path ([IO.Path]::GetTempPath()) ("gen5-curativos-" + [guid]::NewGuid().ToString('N'))
$null = New-Item -ItemType Directory -Path $temporary
$names = 'shalour-sable', 'big-malasada', 'pewter-crunchies'
try {
    foreach ($name in $names) {
        $source = (Resolve-Path -LiteralPath (Join-Path $IconDir "$name.png")).ProviderPath
        $bitmap = [Drawing.Bitmap]::new($source)
        try {
            if ($bitmap.Width -notin 24,32 -or $bitmap.Width -ne $bitmap.Height) {
                throw "$name requiere un PNG cuadrado de 24 o 32 píxeles."
            }
            $margin = (32 - $bitmap.Width) / 2
            $pixels = [int[]]::new(1024)
            $colors = [Collections.Generic.List[int]]::new()
            $frequency = @{}
            for ($y=0; $y -lt $bitmap.Height; ++$y) {
                for ($x=0; $x -lt $bitmap.Width; ++$x) {
                    $pixel = $bitmap.GetPixel($x,$y)
                    if ($pixel.A -eq 0) { continue }
                    if ($pixel.A -ne 255) { throw "$name requiere transparencia binaria." }
                    $color = ([int]$pixel.R -shr 3) -bor (([int]$pixel.G -shr 3) -shl 5) -bor (([int]$pixel.B -shr 3) -shl 10)
                    if (!$frequency.ContainsKey($color)) { $colors.Add($color) }
                    $frequency[$color] = 1 + $frequency[$color]
                    $pixels[($y + $margin) * 32 + $x + $margin] = 1 + $color
                }
            }
        } finally { $bitmap.Dispose() }
        if ($colors.Count -lt 1 -or $colors.Count -gt 16) { throw "Paleta incompatible para $name." }
        $discarded = -1
        $replacement = -1
        if ($colors.Count -eq 16) {
            $best = 6
            foreach ($color in $colors) {
                foreach ($other in $colors) {
                    if ($color -eq $other -or $frequency[$color] -gt $frequency[$other]) { continue }
                    $red = ($color -band 31) - ($other -band 31)
                    $green = (($color -shr 5) -band 31) - (($other -shr 5) -band 31)
                    $blue = ($color -shr 10) - ($other -shr 10)
                    $distance = $red*$red + $green*$green + $blue*$blue
                    if ($distance -ge $best) { continue }
                    $best = $distance
                    $discarded = $color
                    $replacement = $other
                }
            }
            if ($discarded -lt 0) { throw "$name supera los 15 colores disponibles." }
            $null = $colors.Remove($discarded)
            Write-Host "$name ajusta $($frequency[$discarded]) píxeles a un color vecino de la paleta."
        }
        $buffer = [byte[]]::new(544)
        $indices = @{}
        for ($i=0; $i -lt $colors.Count; ++$i) {
            $color = $colors[$i]
            $indices[$color] = 1 + $i
            $at = 514 + 2*$i
            $buffer[$at] = $color -band 255
            $buffer[$at + 1] = $color -shr 8
        }
        for ($y=0; $y -lt 32; ++$y) {
            for ($x=0; $x -lt 32; ++$x) {
                $encoded = $pixels[$y*32 + $x]
                if ($encoded -eq 0) { continue }
                $color = $encoded - 1
                if ($color -eq $discarded) { $color = $replacement }
                $tile = (($y -shr 3) * 4) + ($x -shr 3)
                $at = $tile*32 + ($y -band 7)*4 + (($x -band 7) -shr 1)
                $buffer[$at] = $buffer[$at] -bor ($indices[$color] -shl (4*($x -band 1)))
            }
        }
        [IO.File]::WriteAllBytes((Join-Path $temporary "$name.4bpp"), $buffer)
    }
    $argsTool = @('append-medicines', $Rom, $Base, $PokeApiCsv, $temporary, $OutDir)
    if ($TiendasQA) { $argsTool += '--qa-shop' }
    & $Tool @argsTool
    if ($LASTEXITCODE -ne 0) { throw "No se pudo preparar el lote (código $LASTEXITCODE)." }
} finally {
    foreach ($name in $names) {
        $file = Join-Path $temporary "$name.4bpp"
        if (Test-Path -LiteralPath $file) { Remove-Item -LiteralPath $file }
    }
    Remove-Item -LiteralPath $temporary
}
