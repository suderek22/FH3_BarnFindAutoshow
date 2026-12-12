param(
    [Parameter(Mandatory)]
    [string] $ToolchainBin,
    [Parameter(Mandatory)]
    [string] $PlatformInclude
)

$ErrorActionPreference = 'Stop'
$compiler = Join-Path $ToolchainBin 'x86_64-w64-mingw32-clang++.exe'
$windres = Join-Path $ToolchainBin 'x86_64-w64-mingw32-windres.exe'
$resource = Join-Path $PSScriptRoot 'BarnFindAutoshow.res'
$output = Join-Path $PSScriptRoot 'BarnFindAutoshow.dll'

& $windres -i (Join-Path $PSScriptRoot 'BarnFindAutoshow.rc') -O res -o $resource
if ($LASTEXITCODE -ne 0) { throw 'Failed to compile the Windows version resource.' }

& $compiler -std=c++17 -O2 -Wall -Wextra -Werror -shared -static "-I$PlatformInclude" `
    (Join-Path $PSScriptRoot 'BarnFindAutoshow.cpp') $resource -o $output
if ($LASTEXITCODE -ne 0) { throw 'Failed to build BarnFindAutoshow.dll.' }
