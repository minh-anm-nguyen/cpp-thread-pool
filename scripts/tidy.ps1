<#
.SYNOPSIS
    Chay clang-tidy tren toan bo translation unit cua my_thread_pool (ticket MTP-004).

.DESCRIPTION
    clang-tidy CAN file compile_commands.json, ma generator Visual Studio KHONG sinh ra
    file do (chi Ninja va Makefile sinh). Script nay tu configure mot thu muc build rieng
    bang Ninja neu chua co, roi chay clang-tidy tren do.

    Luu y: clang-tidy chi phan tich duoc file .cpp (mot translation unit). Header duoc
    kiem tra gian tiep khi no duoc include, theo HeaderFilterRegex trong .clang-tidy.

.PARAMETER Fix
    Tu dong sua nhung loi ma clang-tidy sua duoc. Nen commit truoc khi dung.

.EXAMPLE
    .\scripts\tidy.ps1
    .\scripts\tidy.ps1 -Fix
#>
[CmdletBinding()]
param(
    [switch]$Fix
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot
$buildDir = Join-Path $repo 'build-ninja'

function Find-ClangTidy
{
    $onPath = Get-Command clang-tidy -ErrorAction SilentlyContinue
    if ($null -ne $onPath) { return $onPath.Source }

    $roots = @(
        $env:VCINSTALLDIR,
        "$env:ProgramFiles\Microsoft Visual Studio",
        "${env:ProgramFiles(x86)}\Microsoft Visual Studio",
        'D:\Program Files\Microsoft Visual Studio'
    ) | Where-Object { $_ -and (Test-Path $_) }

    foreach ($root in $roots)
    {
        $found = Get-ChildItem -Path $root -Filter 'clang-tidy.exe' -Recurse -ErrorAction SilentlyContinue |
            Where-Object { $_.FullName -match 'Llvm\\x64\\bin' } |
            Select-Object -First 1
        if ($null -ne $found) { return $found.FullName }
    }

    $llvm = "$env:ProgramFiles\LLVM\bin\clang-tidy.exe"
    if (Test-Path $llvm) { return $llvm }

    return $null
}

$clangTidy = Find-ClangTidy
if ($null -eq $clangTidy)
{
    Write-Error 'Khong tim thay clang-tidy. Cai "C++ Clang tools for Windows" trong Visual Studio Installer.'
}

Write-Host "clang-tidy: $clangTidy"

if (-not (Test-Path (Join-Path $buildDir 'compile_commands.json')))
{
    Write-Host 'Chua co compile_commands.json - configure bang Ninja...'
    & cmake -S $repo -B $buildDir -G Ninja
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
}

$sources = @(
    Get-ChildItem -Path (Join-Path $repo 'tests\*.cpp') -ErrorAction SilentlyContinue
    Get-ChildItem -Path (Join-Path $repo 'examples\*.cpp') -ErrorAction SilentlyContinue
)

Write-Host "So translation unit: $($sources.Count)`n"

$tidyArgs = @('-p', $buildDir)
if ($Fix) { $tidyArgs += '--fix' }

$failed = $false
foreach ($src in $sources)
{
    Write-Host "--- $($src.Name) ---"
    & $clangTidy @tidyArgs $src.FullName
    if ($LASTEXITCODE -ne 0) { $failed = $true }
}

if ($failed)
{
    Write-Host "`nclang-tidy tim thay van de." -ForegroundColor Red
    exit 1
}

Write-Host "`nclang-tidy: sach." -ForegroundColor Green
