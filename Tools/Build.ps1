param(
    [ValidateSet('debug', 'release')][string]$Preset = 'debug'
)
$ErrorActionPreference = 'Stop'
$repository = Split-Path -Parent $PSScriptRoot
Push-Location $repository
try {
    $compiler = Join-Path $repository '.tools/llvm/llvm-mingw-20261117-ucrt-x86_64/bin'
    $cmake = Join-Path $repository '.tools/cmake/cmake-4.5.1-windows-x86_64/bin'
    $ninja = Join-Path $repository '.tools/ninja'
    if (-not (Test-Path -LiteralPath (Join-Path $compiler 'clang++.exe'))) {
        throw 'Portable toolchain is not installed. Use CMake presets with your installed C++20 compiler, or follow Docs/Building.md.'
    }
    $previousPath = $env:PATH
    $env:PATH = "$compiler;$cmake;$ninja;$env:PATH"
    & (Join-Path $cmake 'cmake.exe') --preset $Preset '-DCMAKE_CXX_COMPILER=clang++' "-DLUMEN_DEPENDENCY_CACHE=$repository/.tools/dependencies"
    if ($LASTEXITCODE -ne 0) { throw 'Configure failed' }
    & (Join-Path $cmake 'cmake.exe') --build --preset $Preset --parallel 4
    if ($LASTEXITCODE -ne 0) { throw 'Build failed' }
    & (Join-Path $cmake 'ctest.exe') --preset $Preset
    if ($LASTEXITCODE -ne 0) { throw 'Tests failed' }
} finally {
    if ($null -ne $previousPath) { $env:PATH = $previousPath }
    Pop-Location
}
