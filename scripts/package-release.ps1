# Build Release and pack a GitHub release zip for the current Version.hpp string.
# Usage (from repo root, or any cwd):
#   powershell -NoProfile -File scripts\package-release.ps1

$ErrorActionPreference = 'Stop'
$repoRoot = Split-Path -Parent $PSScriptRoot
Set-Location $repoRoot

$versionHeader = Get-Content -Raw (Join-Path $repoRoot 'src\Version.hpp')
if ($versionHeader -notmatch 'GSA_VERSION_STRING\s+"([^"]+)"') {
    throw 'Could not read GSA_VERSION_STRING from src\Version.hpp'
}
$version = $Matches[1]
Write-Host "Version: $version"

$cmakeCandidates = @(
    'C:\Program Files\Microsoft Visual Studio\18\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe',
    'C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\IDE\CommonExtensions\Microsoft\CMake\CMake\bin\cmake.exe',
    'C:\Program Files\CMake\bin\cmake.exe'
)
$cmake = $cmakeCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $cmake) { throw 'cmake.exe not found' }

$buildDir = Join-Path $repoRoot 'build'
if (-not (Test-Path $buildDir)) {
    New-Item -ItemType Directory -Path $buildDir | Out-Null
}
& $cmake -S $repoRoot -B $buildDir -G 'Visual Studio 18 2026' -A x64
if ($LASTEXITCODE -ne 0) {
    & $cmake -S $repoRoot -B $buildDir -G 'Visual Studio 17 2022' -A x64
}
if ($LASTEXITCODE -ne 0) { throw 'cmake configure failed' }

& $cmake --build $buildDir --config Release -j 8
if ($LASTEXITCODE -ne 0) { throw 'cmake build failed' }

$exe = Join-Path $buildDir 'Release\GoScreenAddendum.exe'
if (-not (Test-Path $exe)) { throw "Missing $exe" }
& $exe -v

$distDir = Join-Path $repoRoot 'dist'
$stage = Join-Path $distDir "GoScreenAddendum-$version-win64"
$zip = Join-Path $distDir "GoScreenAddendum-$version-win64.zip"
if (Test-Path $stage) { Remove-Item -Recurse -Force $stage }
if (Test-Path $zip) { Remove-Item -Force $zip }
New-Item -ItemType Directory -Path $stage | Out-Null

Copy-Item $exe $stage
Copy-Item (Join-Path $repoRoot 'LICENSE') $stage
Copy-Item (Join-Path $repoRoot 'NOTICE') $stage
Copy-Item (Join-Path $repoRoot 'README.md') $stage

Compress-Archive -Path (Join-Path $stage '*') -DestinationPath $zip -Force
Write-Host "Packed: $zip"
Get-Item $zip | Format-List FullName, Length, LastWriteTime
