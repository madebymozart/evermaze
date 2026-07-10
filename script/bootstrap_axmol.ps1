[CmdletBinding()]
param(
    [string]$CacheRoot,
    [switch]$Setup,
    [ValidateSet("mac", "ios", "android")]
    [string]$Platform = "mac"
)

$ErrorActionPreference = "Stop"
$RepositoryRoot = (Resolve-Path (Join-Path $PSScriptRoot "..")).Path
$PinnedVersion = (Get-Content (Join-Path $RepositoryRoot ".axmol-version") -Raw).Trim()
$KnownVersion = "2.11.4"
$OfficialMd5 = "1550c62a924ead89be2ce4e54d1845d6"

if ($PinnedVersion -ne $KnownVersion) {
    throw "No trusted Axmol artifact is registered for version '$PinnedVersion'. Expected $KnownVersion."
}

if ([string]::IsNullOrWhiteSpace($CacheRoot)) {
    if ($IsWindows) {
        $CacheRoot = Join-Path $env:LOCALAPPDATA "Evermaze/Axmol"
    }
    elseif ($IsMacOS) {
        $CacheRoot = Join-Path $HOME "Library/Caches/com.mz3games.evermaze/Axmol"
    }
    else {
        $CacheRoot = Join-Path $HOME ".cache/evermaze/axmol"
    }
}

$CacheRoot = [System.IO.Path]::GetFullPath($CacheRoot)
$ArchiveName = "axmol-$PinnedVersion.zip"
$ArchivePath = Join-Path $CacheRoot $ArchiveName
$EngineRoot = Join-Path $CacheRoot "axmol-$PinnedVersion"
$DownloadUrl = "https://github.com/axmolengine/axmol/releases/download/v$PinnedVersion/$ArchiveName"

function Assert-AxmolVersion([string]$Root) {
    $VersionHeader = Join-Path $Root "core/axmolver.h.in"
    if (!(Test-Path $VersionHeader -PathType Leaf)) {
        throw "The Axmol cache at '$Root' is incomplete."
    }

    $Header = Get-Content $VersionHeader -Raw
    $Major = [regex]::Match($Header, "AX_VERSION_MAJOR\s+(\d+)").Groups[1].Value
    $Minor = [regex]::Match($Header, "AX_VERSION_MINOR\s+(\d+)").Groups[1].Value
    $Patch = [regex]::Match($Header, "AX_VERSION_PATCH\s+(\d+)").Groups[1].Value
    $ActualVersion = "$Major.$Minor.$Patch"
    if ($ActualVersion -ne $PinnedVersion) {
        throw "Axmol version mismatch: repository pins $PinnedVersion but '$Root' contains $ActualVersion."
    }
}

New-Item -ItemType Directory -Force -Path $CacheRoot | Out-Null

if (!(Test-Path $EngineRoot -PathType Container)) {
    if (!(Test-Path $ArchivePath -PathType Leaf)) {
        Write-Host "Downloading Axmol $PinnedVersion to $ArchivePath"
        Invoke-WebRequest -Uri $DownloadUrl -OutFile $ArchivePath
    }

    $ActualMd5 = (Get-FileHash -Algorithm MD5 -Path $ArchivePath).Hash.ToLowerInvariant()
    if ($ActualMd5 -ne $OfficialMd5) {
        Remove-Item $ArchivePath -Force
        throw "Axmol archive checksum mismatch. Expected $OfficialMd5, received $ActualMd5."
    }

    Write-Host "Verified official Axmol $PinnedVersion artifact checksum."
    Expand-Archive -LiteralPath $ArchivePath -DestinationPath $CacheRoot -Force
}

Assert-AxmolVersion $EngineRoot
$env:AX_ROOT = $EngineRoot
$CliRoot = Join-Path $EngineRoot "tools/cmdline"
if (($env:PATH -split [System.IO.Path]::PathSeparator) -notcontains $CliRoot) {
    $env:PATH = "$CliRoot$([System.IO.Path]::PathSeparator)$env:PATH"
}

if ($Setup) {
    Write-Host "Running Axmol setup for $Platform."
    & (Join-Path $EngineRoot "setup.ps1") -p $Platform
    if ($LASTEXITCODE -ne 0) {
        throw "Axmol setup failed with exit code $LASTEXITCODE."
    }
    Assert-AxmolVersion $EngineRoot
}

Write-Host "AX_ROOT=$EngineRoot"
Write-Output $EngineRoot
