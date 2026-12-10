param(
    [ValidateSet('c++17', 'c++1y')][string]$Standard = 'c++1y',
    [ValidateSet('all', 'tests', 'run-tests', 'clean')][string]$Target = 'all'
)

$ErrorActionPreference = 'Stop'
$root = Split-Path -Parent $MyInvocation.MyCommand.Path
Set-Location $root

$devBin = 'C:\Program Files (x86)\Dev-Cpp\MinGW64\bin'
if (Test-Path $devBin) {
    $env:PATH = "$devBin;$env:PATH"
}

$gpp = Get-Command g++ -ErrorAction SilentlyContinue
$make = Get-Command mingw32-make -ErrorAction SilentlyContinue
if ($null -eq $gpp -or $null -eq $make) {
    throw "Compiler/make tidak ditemukan. Pasang mingw-w64 atau jalankan dari IDE C++."
}

$version = (& $gpp.Source --version | Select-Object -First 1)
Write-Output "Compiler: $version"
Write-Output "Standar : $Standard"
Write-Output "Target  : $Target"

if ($Standard -eq 'c++17' -and $version -match '\b4\.\d+\.\d+') {
    Write-Warning 'GCC 4.x tidak mendukung -std=c++17; fallback ke c++1y.'
    $Standard = 'c++1y'
}

& $make.Source "CXXSTD=$Standard" "CC=gcc" $Target
if ($LASTEXITCODE -ne 0) {
    throw "Build gagal (exit $LASTEXITCODE)."
}

Write-Output 'Build selesai. Catatan: di mesin dengan WDAC, executable hasil build tidak dapat dijalankan.'
