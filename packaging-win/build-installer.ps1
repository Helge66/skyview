$ErrorActionPreference = 'Stop'

if ([Environment]::OSVersion.Platform -ne [PlatformID]::Win32NT) {
    throw 'This script must run on Windows.'
}

$repoRoot = [IO.Path]::GetFullPath((Join-Path $PSScriptRoot '..'))
$buildDir = Join-Path $repoRoot 'build-release'
$releaseDir = Join-Path $buildDir 'Release'
$cachePath = Join-Path $buildDir 'CMakeCache.txt'
$outputDir = Join-Path $repoRoot 'dist'
$stageDir = Join-Path $outputDir 'windows\skyview'

if (-not (Test-Path -LiteralPath $cachePath -PathType Leaf)) {
    throw "Configure the Release build first: $buildDir"
}

function Get-CMakeCacheValue {
    param([string]$Name)

    $pattern = '^' + [regex]::Escape($Name) + ':[^=]*=(.*)$'
    foreach ($line in Get-Content -LiteralPath $cachePath) {
        if ($line -match $pattern) {
            return $Matches[1].Trim()
        }
    }
}

function Invoke-Checked {
    param([string]$Executable, [string[]]$Arguments)

    & $Executable @Arguments
    if ($LASTEXITCODE -ne 0) {
        throw "Command failed ($LASTEXITCODE): $Executable $($Arguments -join ' ')"
    }
}

$cmake = (Get-Command 'cmake.exe' -ErrorAction Stop).Source
$ctest = (Get-Command 'ctest.exe' -ErrorAction Stop).Source

$qtRoot = $env:QT_ROOT
if (-not $qtRoot) {
    $qtRoot = (Get-CMakeCacheValue 'CMAKE_PREFIX_PATH' -split ';' | Select-Object -First 1)
}
if (-not $qtRoot) {
    throw "Set QT_ROOT or configure the build with CMAKE_PREFIX_PATH."
}
$qtBin = Join-Path $qtRoot 'bin'
$windeployqt = Join-Path $qtBin 'windeployqt.exe'
if (-not (Test-Path -LiteralPath $windeployqt -PathType Leaf)) {
    throw "Set QT_ROOT or check the Qt path in $cachePath; windeployqt.exe was not found."
}

$vcpkgRoot = $env:VCPKG_ROOT
if (-not $vcpkgRoot) {
    $toolchain = Get-CMakeCacheValue 'CMAKE_TOOLCHAIN_FILE'
    if ($toolchain) {
        $vcpkgRoot = Split-Path -Parent (Split-Path -Parent (Split-Path -Parent $toolchain))
    }
}
if (-not $vcpkgRoot) {
    throw "Set VCPKG_ROOT or configure the build with the vcpkg toolchain."
}

$triplet = Get-CMakeCacheValue 'VCPKG_TARGET_TRIPLET'
if (-not $triplet) {
    $triplet = 'x64-windows'
}
if ($triplet -ne 'x64-windows') {
    throw "This installer expects x64-windows; found '$triplet'."
}
$vcpkgBin = Join-Path $vcpkgRoot "installed\$triplet\bin"
if (-not (Test-Path -LiteralPath $vcpkgBin -PathType Container)) {
    throw "vcpkg DLL directory not found: $vcpkgBin"
}

$isccCommand = Get-Command 'ISCC.exe' -ErrorAction SilentlyContinue
$iscc = if ($isccCommand) { $isccCommand.Source } else { $null }
if (-not $iscc) {
    $innoPaths = @(
        (Join-Path ([Environment]::GetFolderPath('ProgramFilesX86')) 'Inno Setup 6\ISCC.exe'),
        (Join-Path ([Environment]::GetFolderPath('ProgramFiles')) 'Inno Setup 6\ISCC.exe'),
        (Join-Path $env:LOCALAPPDATA 'Programs\Inno Setup 6\ISCC.exe')
    )
    $iscc = $innoPaths | Where-Object { Test-Path -LiteralPath $_ -PathType Leaf } | Select-Object -First 1
}
if (-not $iscc) {
    throw 'Install Inno Setup 6 or add ISCC.exe to PATH.'
}

$projectText = Get-Content -LiteralPath (Join-Path $repoRoot 'CMakeLists.txt') -Raw
$versionMatch = [regex]::Match($projectText, 'project\s*\(\s*skyview\s+VERSION\s+([0-9]+\.[0-9]+\.[0-9]+)')
if (-not $versionMatch.Success) {
    throw 'Could not read the project version from CMakeLists.txt.'
}
$version = $versionMatch.Groups[1].Value
$releaseExe = Join-Path $releaseDir 'skyview.exe'
$issFile = Join-Path $PSScriptRoot 'skyview.iss'

$oldPath = $env:PATH
try {
    $env:PATH = @($releaseDir, $qtBin, $vcpkgBin, $oldPath) -join ';'

    Write-Host 'Building Release...'
    Invoke-Checked $cmake @('--build', $buildDir, '--config', 'Release', '--parallel')

    Write-Host 'Running Release tests...'
    Invoke-Checked $ctest @('--test-dir', $buildDir, '-C', 'Release', '--output-on-failure')

    if (-not (Test-Path -LiteralPath $releaseExe -PathType Leaf)) {
        throw "Release executable not found: $releaseExe"
    }
    $runtimeDlls = @(Get-ChildItem -LiteralPath $releaseDir -Filter '*.dll' -File)
    if ($runtimeDlls.Count -eq 0) {
        throw "No app-local DLLs found beside $releaseExe."
    }

    New-Item -ItemType Directory -Path $outputDir -Force | Out-Null
    if (Test-Path -LiteralPath $stageDir) {
        Remove-Item -LiteralPath $stageDir -Recurse -Force
    }
    New-Item -ItemType Directory -Path $stageDir -Force | Out-Null
    Copy-Item -LiteralPath $releaseExe -Destination (Join-Path $stageDir 'skyview.exe')
    foreach ($dll in $runtimeDlls) {
        Copy-Item -LiteralPath $dll.FullName -Destination $stageDir
    }

    # Phase 14: manual.md and LICENSE are deliverables. The app resolves
    # manual.md via applicationDirPath(), so both must sit next to skyview.exe.
    foreach ($docFile in @('manual.md', 'LICENSE')) {
        $source = Join-Path $repoRoot $docFile
        if (-not (Test-Path -LiteralPath $source -PathType Leaf)) {
            throw "Required deliverable not found in repo root: $source"
        }
        Copy-Item -LiteralPath $source -Destination $stageDir
    }

    Write-Host 'Deploying Qt and compiler runtime...'
    Invoke-Checked $windeployqt @(
        '--release', '--compiler-runtime',
        '--add-plugin-types', 'imageformats,iconengines',
        '--dir', $stageDir, (Join-Path $stageDir 'skyview.exe')
    )

    foreach ($file in @(
        'cfitsio.dll', 'tiff.dll', 'heif.dll', 'raw.dll',
        'Qt6Core.dll', 'Qt6Gui.dll', 'Qt6Widgets.dll',
        'platforms\qwindows.dll', 'imageformats\qjpeg.dll', 'imageformats\qsvg.dll',
        'manual.md', 'LICENSE'
    )) {
        if (-not (Test-Path -LiteralPath (Join-Path $stageDir $file) -PathType Leaf)) {
            throw "Deployment is incomplete; missing $file"
        }
    }

    Write-Host 'Creating Inno Setup installer...'
    Invoke-Checked $iscc @(
        "/DAppVersion=`"$version`"",
        "/O$outputDir",
        $issFile
    )

    $installer = Join-Path $outputDir "skyview-setup-$version-x64.exe"
    if (-not (Test-Path -LiteralPath $installer -PathType Leaf)) {
        throw "Installer was not created: $installer"
    }

    $installerPath = [IO.Path]::GetFullPath($installer)
    foreach ($entry in Get-ChildItem -LiteralPath $outputDir -Force) {
        if ([string]::Equals(
                [IO.Path]::GetFullPath($entry.FullName),
                $installerPath,
                [StringComparison]::OrdinalIgnoreCase)) {
            continue
        }
        Remove-Item -LiteralPath $entry.FullName -Recurse -Force
    }

    Write-Host "Created: $installer"
}
finally {
    $env:PATH = $oldPath
}
