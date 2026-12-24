[CmdletBinding()]
param(
    [switch]$Install,
    [string]$CaptureFolder = "",
    [string]$Configuration = "Release"
)
$ErrorActionPreference = "Stop"
$Root = Split-Path -Parent $MyInvocation.MyCommand.Path
$Build = Join-Path $Root "build"

function Invoke-Native {
    param([string]$Command, [string[]]$Arguments)
    & $Command @Arguments
    if ($LASTEXITCODE -ne 0) { throw "$Command failed with exit code $LASTEXITCODE" }
}

Write-Host "Configuring SLAMMIN MARSHALL SLP Capture Selector..."
Invoke-Native "cmake" @("-S", $Root, "-B", $Build, "-A", "x64", "-DCMAKE_BUILD_TYPE=$Configuration")
Write-Host "Building capture catalog tests..."
Invoke-Native "cmake" @("--build", $Build, "--config", $Configuration, "--target", "CaptureCatalogTests")
Write-Host "Running capture catalog tests..."
Invoke-Native "ctest" @("--test-dir", $Build, "-C", $Configuration, "--output-on-failure")
Write-Host "Building VST3 and NAM model smoke test..."
Invoke-Native "cmake" @("--build", $Build, "--config", $Configuration, "--target", "SlamminMarshallSLPCaptureSelector_VST3", "NAMModelSmokeTest")

if ($CaptureFolder -ne "") {
    if (-not (Test-Path -LiteralPath $CaptureFolder -PathType Container)) {
        throw "CaptureFolder does not exist or is not a directory: $CaptureFolder"
    }
    $SmokeTest = Get-ChildItem -Path $Build -Filter "NAMModelSmokeTest.exe" -Recurse -File |
        Select-Object -First 1
    if (-not $SmokeTest) { throw "NAMModelSmokeTest.exe was not produced." }
    Write-Host "Loading and rendering all NAM files in $CaptureFolder ..."
    Invoke-Native $SmokeTest.FullName @($CaptureFolder)
}

$Bundle = Get-ChildItem -Path $Build -Filter "*.vst3" -Recurse -Directory |
    Where-Object { $_.FullName -match "\\VST3\\[^\\]+\.vst3$" } |
    Select-Object -First 1
if (-not $Bundle) { throw "VST3 bundle was not found below $Build. Inspect the CMake output." }

Write-Host "VST3 bundle: $($Bundle.FullName)"
if ($Install) {
    $Destination = Join-Path $env:CommonProgramFiles "VST3"
    New-Item -ItemType Directory -Force -Path $Destination | Out-Null
    $Target = Join-Path $Destination $Bundle.Name
    if (Test-Path $Target) { Remove-Item -Recurse -Force $Target }
    Copy-Item -Recurse -Force $Bundle.FullName $Destination
    Write-Host "Installed to $Target"
    Write-Host "Restart REAPER and rescan VST plug-ins."
} else {
    Write-Host "Run .\build.ps1 -Install from an elevated PowerShell to install to the system VST3 folder."
}
