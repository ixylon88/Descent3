#requires -Version 5.1

<#
.SYNOPSIS
  Build, test and stage the current Descent 3 checkout for Windows x64.
.DESCRIPTION
  Run from a 64-bit PowerShell. Local edits are included. No Git checkout,
  update or game launch is performed. Visual Studio runs in a child shell.
.EXAMPLE
  .\Build-Descent3.ps1
.EXAMPLE
  .\Build-Descent3.ps1 -VS2026 -Configuration Debug -Jobs 8
.EXAMPLE
  .\Build-Descent3.ps1 -WindowsSdkVersion 10.0.26100.0 -NoEditor
#>
[CmdletBinding(PositionalBinding = $false)]
param(
  [ValidateSet('Release', 'Debug')]
  [string] $Configuration = 'Release',
  [switch] $VS2026,
  [ValidatePattern('^\d+\.\d+\.\d+\.\d+$')]
  [string] $WindowsSdkVersion,
  [ValidateRange(1, 64)]
  [int] $Jobs = 4,
  [switch] $NoEditor,
  [Parameter(DontShow = $true)]
  [switch] $BuildWorker
)

$ErrorActionPreference = 'Stop'
$PSNativeCommandUseErrorActionPreference = $false
if ($env:OS -ne 'Windows_NT' -or -not [Environment]::Is64BitProcess) {
  throw 'Run this script in a 64-bit PowerShell on Windows.'
}

# Keep compiler, SDK and vcpkg environment changes out of the calling shell.
if (-not $BuildWorker) {
  $exe = if ($PSVersionTable.PSEdition -eq 'Desktop') { 'powershell.exe' } else { 'pwsh.exe' }
  $childArgs = @('-NoLogo', '-NoProfile', '-File', $PSCommandPath, '-BuildWorker',
                 '-Configuration', $Configuration, '-Jobs', $Jobs)
  if ($VS2026) { $childArgs += '-VS2026' }
  if ($NoEditor) { $childArgs += '-NoEditor' }
  if ($WindowsSdkVersion) { $childArgs += @('-WindowsSdkVersion', $WindowsSdkVersion) }
  & (Join-Path $PSHOME $exe) @childArgs
  exit $LASTEXITCODE
}

# A developer prompt may already have loaded a different Visual Studio version.
if ($env:VSCMD_VER -and $env:__VSCMD_PREINIT_PATH) {
  $env:PATH = $env:__VSCMD_PREINIT_PATH
  foreach ($key in 'INCLUDE', 'LIB', 'LIBPATH', 'VSINSTALLDIR', 'VCINSTALLDIR', 'VisualStudioVersion',
          'VCToolsInstallDir', 'VCToolsVersion', 'WindowsSdkDir', 'WindowsSDKVersion',
          'WindowsSdkBinPath', 'WindowsSdkVerBinPath', 'WindowsSDKLibVersion',
          'UniversalCRTSdkDir', 'UCRTVersion') {
    Remove-Item -LiteralPath "Env:$key" -ErrorAction SilentlyContinue
  }
  Remove-Item -Path 'Env:VSCMD_*', 'Env:__VSCMD_*' -ErrorAction SilentlyContinue
}

$year = if ($VS2026) { '2026' } else { '2022' }
$range = if ($VS2026) { '[18.0,19.0)' } else { '[17.0,18.0)' }
$vswhere = Join-Path ${env:ProgramFiles(x86)} 'Microsoft Visual Studio\Installer\vswhere.exe'
if (-not (Test-Path -LiteralPath $vswhere -PathType Leaf)) {
  throw 'Visual Studio Installer (vswhere.exe) was not found.'
}
$vs = & $vswhere -latest -products '*' -version $range -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if ($LASTEXITCODE -ne 0 -or -not $vs) {
  throw "Visual Studio $year with MSVC x64/x86 build tools was not found."
}
$originalRoot = $env:VCPKG_ROOT
Import-Module (Join-Path $vs 'Common7\Tools\Microsoft.VisualStudio.DevShell.dll')
$devArgs = '-arch=amd64 -host_arch=amd64'
if ($WindowsSdkVersion) { $devArgs += " -winsdk=$WindowsSdkVersion" }
Enter-VsDevShell -VsInstallPath $vs -SkipAutomaticLocation -DevCmdArguments $devArgs | Out-Null

$sdkVersion = ([string]$env:WindowsSDKVersion).TrimEnd([char[]]'\/')
if ($WindowsSdkVersion -and $sdkVersion -ne $WindowsSdkVersion) {
  throw "Requested Windows SDK $WindowsSdkVersion, but Visual Studio selected '$sdkVersion'."
}

# Some developer shells omit the SDK tools from PATH. Use a matching pair.
$rcDir = Get-Command rc.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty Source | Split-Path -Parent
$mtDir = Get-Command mt.exe -CommandType Application -ErrorAction SilentlyContinue | Select-Object -First 1 -ExpandProperty Source | Split-Path -Parent
if ($WindowsSdkVersion -or -not $rcDir -or $rcDir -ne $mtDir) {
  $sdkBins = @()
  if ($env:WindowsSdkVerBinPath) {
    $sdkBins += Join-Path $env:WindowsSdkVerBinPath 'x64'
  }
  if ($sdkVersion) {
    $sdkRoots = @($env:WindowsSdkDir)
    $sdkRoots += Get-ItemPropertyValue -LiteralPath 'HKLM:\SOFTWARE\Microsoft\Windows Kits\Installed Roots' -Name KitsRoot10 -ErrorAction SilentlyContinue
    $sdkRoots += Join-Path ${env:ProgramFiles(x86)} 'Windows Kits\10'
    foreach ($sdkRoot in $sdkRoots) {
      if ($sdkRoot) { $sdkBins += Join-Path $sdkRoot "bin\$sdkVersion\x64" }
    }
  }
  $sdkBins = @($sdkBins | Select-Object -Unique)
  $sdkBin = $sdkBins | Where-Object {
    (-not $sdkVersion -or (Split-Path -Leaf (Split-Path -Parent $_)) -eq $sdkVersion) -and
    (Test-Path -LiteralPath (Join-Path $_ 'rc.exe') -PathType Leaf) -and
    (Test-Path -LiteralPath (Join-Path $_ 'mt.exe') -PathType Leaf)
  } | Select-Object -First 1
  if (-not $sdkBin) {
    throw "Cannot find rc.exe and mt.exe for Windows SDK '$sdkVersion'. Check -WindowsSdkVersion."
  }
  $env:PATH = $sdkBin + [IO.Path]::PathSeparator + $env:PATH
}

# Prefer tools on PATH, then try the CMake and Ninja bundled with Visual Studio.
$cmakeTools = Join-Path $vs 'Common7\IDE\CommonExtensions\Microsoft\CMake'
foreach ($dir in 'CMake\bin', 'Ninja') {
  $toolDir = Join-Path $cmakeTools $dir
  if (Test-Path -LiteralPath $toolDir -PathType Container) {
    $env:PATH += [IO.Path]::PathSeparator + $toolDir
  }
}
foreach ($name in 'cl.exe', 'link.exe', 'rc.exe', 'mt.exe', 'git.exe', 'cmake.exe', 'ctest.exe', 'ninja.exe') {
  if (-not (Get-Command $name -CommandType Application -ErrorAction SilentlyContinue)) {
    throw "Missing $name. See the Windows prerequisites in BUILD.md."
  }
}
$compiler = (Get-Command cl.exe -CommandType Application | Select-Object -First 1).Source
if (-not $compiler.StartsWith(($vs + [IO.Path]::DirectorySeparatorChar), [StringComparison]::OrdinalIgnoreCase)) {
  throw "Expected a Visual Studio $year compiler, found $compiler."
}

$roots = @((Join-Path $vs 'VC\vcpkg'), $originalRoot, $env:VCPKG_ROOT)
$roots += Get-Command vcpkg.exe -CommandType Application -All -ErrorAction SilentlyContinue |
  ForEach-Object { Split-Path -Parent $_.Source }
$foundRoot = $null
foreach ($candidate in $roots) {
  if ($candidate -and (Test-Path -LiteralPath (Join-Path $candidate 'vcpkg.exe') -PathType Leaf) -and
    (Test-Path -LiteralPath (Join-Path $candidate 'scripts\buildsystems\vcpkg.cmake') -PathType Leaf)) {
    $foundRoot = $candidate
    break
  }
}
if (-not $foundRoot) { throw 'Missing vcpkg.exe or scripts\buildsystems\vcpkg.cmake. See BUILD.md.' }
$env:VCPKG_ROOT = $foundRoot
$env:VCPKG_VISUAL_STUDIO_PATH = $vs
$env:VCPKG_MAX_CONCURRENCY = "$Jobs"
Write-Host "Compiler      $compiler"
Write-Host "Windows SDK   $sdkVersion"
Write-Host "RC            $((Get-Command rc.exe -CommandType Application | Select-Object -First 1).Source)"
Write-Host "MT            $((Get-Command mt.exe -CommandType Application | Select-Object -First 1).Source)"
Write-Host "vcpkg         $foundRoot"

$editor = 'OFF'
if (-not $NoEditor) {
  if ($env:VCToolsInstallDir -and (Test-Path -LiteralPath (Join-Path $env:VCToolsInstallDir 'atlmfc\include\afxwin.h'))) {
    $editor = 'ON'
  } else {
    Write-Warning 'MFC was not found. Building without Descent3Editor.'
  }
}

# Use the win preset with a separate cache for each compiler and separate
# install directories for playable Debug and Release builds.
$build = Join-Path $PSScriptRoot "builds\win-vs$year"
$package = Join-Path $build "installed\$Configuration"
Push-Location -LiteralPath $PSScriptRoot
try {
  Write-Host "Descent 3  |  $PSScriptRoot  |  VS $year  |  x64 $Configuration  |  Editor $editor"
  if (Test-Path -LiteralPath '.git') {
    $revision = & git.exe describe --always --dirty
    if ($LASTEXITCODE -ne 0) { throw 'Cannot read the local Git revision.' }
    Write-Host "Revision      $revision"
  }

  Write-Host '[1/4] Configure CMake and vcpkg'
  $configure = @(
    '--preset', 'win', '-B', $build, '-DCMAKE_C_COMPILER=cl.exe', '-DCMAKE_CXX_COMPILER=cl.exe',
    '-DUSE_VCPKG=ON', '-DVCPKG_MANIFEST_MODE=ON', "-DBUILD_EDITOR=$editor",
    '-DBUILD_TESTING=ON', '-DENABLE_LOGGER=ON', '-DENABLE_MOCK_CLOCK=OFF',
    '-DFORCE_PORTABLE_INSTALL=ON'
  )
  & cmake.exe @configure
  if ($LASTEXITCODE -ne 0) { throw 'CMake configuration or vcpkg installation failed.' }

  Write-Host "[2/4] Build $Configuration"
  & cmake.exe --build $build --config $Configuration --parallel $Jobs
  if ($LASTEXITCODE -ne 0) { throw 'Build failed.' }

  Write-Host '[3/4] Run tests'
  & ctest.exe --test-dir $build -C $Configuration --output-on-failure --no-tests=error
  if ($LASTEXITCODE -ne 0) { throw 'CTest failed. Skipping installation.' }

  Write-Host '[4/4] Stage the portable game'
  & cmake.exe --install $build --config $Configuration --prefix $package
  if ($LASTEXITCODE -ne 0) { throw 'Installation failed.' }
  foreach ($name in 'Descent3.exe', 'd3-win.hog') {
    $file = Join-Path $package $name
    if (-not (Test-Path -LiteralPath $file -PathType Leaf) -or (Get-Item -LiteralPath $file).Length -eq 0) {
      throw "Missing or empty file $file"
    }
  }
} finally {
  Pop-Location
}

$game = Join-Path $package 'Descent3.exe'
Write-Host "Ready  |  $game" -ForegroundColor Green
Write-Host 'To start manually, replace the example directory with the folder containing d3.hog.'
Write-Host "& '$($game.Replace("'", "''"))' -windowed -useexedir -additionaldir 'D:\Games\Descent3'"
