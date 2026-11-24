# Entorno local para Gen5 Recomp (ports de Pokémon Blanco 2 / Negro 2). No toca el PATH del sistema.
# Uso: . .\tools\entorno-gen5.ps1   (luego cargo, rustc y gcc están en el PATH de esta consola)
# Rust se instaló con rustup en %LOCALAPPDATA%\Gen5Toolchain (--no-modify-path, host x86_64-pc-windows-gnu).
$g5 = Join-Path $env:LOCALAPPDATA 'Gen5Toolchain'
$env:RUSTUP_HOME = Join-Path $g5 'rustup'
$env:CARGO_HOME = Join-Path $g5 'cargo'
. (Join-Path $PSScriptRoot 'entorno-mods.ps1')   # MinGW 15.2, CMake y Ninja del toolchain de MP9
$env:PATH = (Join-Path $g5 'cargo\bin') + ';' + $env:PATH
# Checkout del upstream junto al launcher (SHA fijado en docs/pokemon/bw2/BUILD.md).
$env:GEN5_SRC = Join-Path (Split-Path (Split-Path $PSScriptRoot -Parent) -Parent) 'gen5-recomp'
$env:WL_GEN5_EXE = Join-Path $env:GEN5_SRC 'target\release\gen5.exe'
$env:WL_GEN5_CC = (Get-Command gcc -ErrorAction SilentlyContinue).Source
