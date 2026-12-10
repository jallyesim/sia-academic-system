# Reproduksi F1: perubahan header harus memicu rebuild objek.
# Skrip ini hanya menjalankan compiler/make, TIDAK menjalankan executable aplikasi.

param([string]$Root = (Split-Path -Parent (Split-Path -Parent $MyInvocation.MyCommand.Path)))

$ErrorActionPreference = 'Stop'
Set-Location $Root

$header = 'include/util/InputValidator.hpp'
$object = 'build/InputValidator.o'
$dep = 'build/InputValidator.d'
$originalTime = (Get-Item $header).LastWriteTimeUtc
$exitCode = 1

try {
    & .\build.ps1 -Target clean -Standard c++1y | Out-Null
    & .\build.ps1 -Target all -Standard c++1y | Out-Null

    if (-not (Test-Path $object)) {
        Write-Output 'FAIL: objek InputValidator.o tidak terbentuk'
        $exitCode = 1
    } else {
        $before = (Get-Item $object).LastWriteTimeUtc
        (Get-Item $header).LastWriteTimeUtc = [DateTime]::UtcNow.AddSeconds(20)
        & .\build.ps1 -Target all -Standard c++1y | Out-Null
        $after = (Get-Item $object).LastWriteTimeUtc
        $depGenerated = Test-Path $dep

        if ($after -le $before -or -not $depGenerated) {
            Write-Output ("FAIL: header diubah tetapi objek tidak rebuild (dep=" + $depGenerated + ")")
            $exitCode = 1
        } else {
            Write-Output 'PASS: perubahan header memicu rebuild objek dan file .d dibuat'
            $exitCode = 0
        }
    }
} finally {
    (Get-Item $header).LastWriteTimeUtc = $originalTime
}

exit $exitCode
