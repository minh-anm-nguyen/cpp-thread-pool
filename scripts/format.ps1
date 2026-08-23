<#
.SYNOPSIS
    Chay clang-format tren toan bo source cua my_thread_pool (ticket MTP-004).

.DESCRIPTION
    Tuong duong "cmake --build build --target format" nhung khong can configure CMake truoc.
    Tu do tim clang-format trong ban cai Visual Studio neu no khong nam tren PATH.

.PARAMETER Check
    Chi kiem tra, khong sua file. Tra exit code 1 neu co file chua dung dinh dang.
    Dung cho CI.

.EXAMPLE
    .\scripts\format.ps1
    .\scripts\format.ps1 -Check
#>
[CmdletBinding()]
param(
    [switch]$Check
)

$ErrorActionPreference = 'Stop'
$repo = Split-Path -Parent $PSScriptRoot

function Find-ClangFormat
{
    $onPath = Get-Command clang-format -ErrorAction SilentlyContinue
    if ($null -ne $onPath) { return $onPath.Source }

    # clang-format di kem Visual Studio nhung khong duoc them vao PATH.
    $roots = @(
        $env:VCINSTALLDIR,
        "$env:ProgramFiles\Microsoft Visual Studio",
        "${env:ProgramFiles(x86)}\Microsoft Visual Studio",
        'D:\Program Files\Microsoft Visual Studio'
    ) | Where-Object { $_ -and (Test-Path $_) }

    foreach ($root in $roots)
    {
        $found = Get-ChildItem -Path $root -Filter 'clang-format.exe' -Recurse -ErrorAction SilentlyContinue |
            Where-Object { $_.FullName -match 'Llvm\\x64\\bin' } |
            Select-Object -First 1
        if ($null -ne $found) { return $found.FullName }
    }

    $llvm = "$env:ProgramFiles\LLVM\bin\clang-format.exe"
    if (Test-Path $llvm) { return $llvm }

    return $null
}

$clangFormat = Find-ClangFormat
if ($null -eq $clangFormat)
{
    Write-Error 'Khong tim thay clang-format. Cai "C++ Clang tools for Windows" trong Visual Studio Installer, hoac cai LLVM.'
}

Write-Host "clang-format: $clangFormat"

$patterns = @('include\*.hpp', 'tests\*.hpp', 'tests\*.cpp', 'examples\*.cpp')
$files = foreach ($p in $patterns) { Get-ChildItem -Path (Join-Path $repo $p) -ErrorAction SilentlyContinue }

if (-not $files)
{
    Write-Error "Khong tim thay file nguon nao trong $repo"
}

Write-Host "So file: $($files.Count)"

if ($Check)
{
    & $clangFormat --dry-run --Werror --style=file $files.FullName
    if ($LASTEXITCODE -ne 0)
    {
        Write-Host 'Co file chua dung dinh dang. Chay .\scripts\format.ps1 de sua.' -ForegroundColor Red
        exit 1
    }
    Write-Host 'Tat ca file da dung dinh dang.' -ForegroundColor Green
}
else
{
    & $clangFormat -i --style=file $files.FullName
    if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }
    Write-Host 'Da dinh dang xong.' -ForegroundColor Green
}
