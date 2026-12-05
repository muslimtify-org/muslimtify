<#
.SYNOPSIS
  Publish a new muslimtify release to winget in one run.

.DESCRIPTION
  Run this after the release workflow has attached the installers to the GitHub
  release for the tag. It syncs your winget-pkgs fork, generates the manifest with
  wingetcreate, rewrites the old rizukirr/muslimtify URLs to muslimtify-org, and
  submits the pull request to microsoft/winget-pkgs.

.EXAMPLE
  .\.packages\winget\publish.ps1                 # version from CMakeLists.txt
  .\.packages\winget\publish.ps1 -Version 0.5.1
  .\.packages\winget\publish.ps1 -DryRun         # generate and check, do not submit
#>
param(
  [string]$Version,
  [string]$Token,
  [switch]$DryRun
)

$ErrorActionPreference = 'Stop'

$PackageId = 'rizukirr.Muslimtify'
$Repo = 'muslimtify-org/muslimtify'
$RepoRoot = Resolve-Path (Join-Path $PSScriptRoot '..\..')

function Assert-Tool([string]$Name) {
  if (-not (Get-Command $Name -ErrorAction SilentlyContinue)) {
    throw "$Name not found on PATH."
  }
}

function Invoke-Native([string]$Exe, [string[]]$Arguments) {
  & $Exe @Arguments
  if ($LASTEXITCODE -ne 0) {
    throw "$Exe $($Arguments -join ' ') failed with exit code $LASTEXITCODE."
  }
}

Assert-Tool 'gh'
Assert-Tool 'wingetcreate'

if (-not $Version) {
  $cmake = Get-Content (Join-Path $RepoRoot 'CMakeLists.txt') -Raw
  if ($cmake -notmatch 'project\(muslimtify VERSION ([0-9.]+)') {
    throw 'Could not read the version from CMakeLists.txt. Pass -Version.'
  }
  $Version = $Matches[1]
}
$Version = $Version.TrimStart('v')
$Tag = "v$Version"
Write-Host "Publishing $PackageId $Version to winget"

# The installers must already be on the release, or winget validation fails.
$assets = Invoke-Native 'gh' @('release', 'view', $Tag, '--repo', $Repo, '--json', 'assets', '--jq', '.assets[].name')
$urls = @()
foreach ($arch in 'x64', 'arm64') {
  $name = "muslimtify-$Version-setup-$arch.exe"
  if ($assets -notcontains $name) {
    throw "Release $Tag has no $name yet. Wait for the release workflow to finish."
  }
  $urls += "https://github.com/$Repo/releases/download/$Tag/$name"
}

if (-not $Token) { $Token = $env:WINGET_CREATE_GITHUB_TOKEN }
if (-not $Token) { $Token = (Invoke-Native 'gh' @('auth', 'token')).Trim() }

# wingetcreate submit fails if the fork has drifted from upstream.
$login = (Invoke-Native 'gh' @('api', 'user', '--jq', '.login')).Trim()
Write-Host "Syncing $login/winget-pkgs with microsoft/winget-pkgs"
Invoke-Native 'gh' @('repo', 'sync', "$login/winget-pkgs", '--source', 'microsoft/winget-pkgs', '--branch', 'master')

$out = Join-Path ([IO.Path]::GetTempPath()) "muslimtify-winget-$Version"
if (Test-Path $out) { Remove-Item -Recurse -Force $out }
Invoke-Native 'wingetcreate' (@('update', $PackageId, '--version', $Version, '--urls') + $urls + @('--out', $out, '--token', $Token))

$manifestDir = Join-Path $out "manifests\r\rizukirr\Muslimtify\$Version"
if (-not (Test-Path $manifestDir)) { throw "wingetcreate wrote no manifest to $manifestDir." }

# The package identifier predates the move to muslimtify-org, so wingetcreate
# carries the old repo URLs forward from the last published manifest.
$utf8 = New-Object System.Text.UTF8Encoding($false)
foreach ($file in Get-ChildItem $manifestDir -Filter *.yaml) {
  $text = [IO.File]::ReadAllText($file.FullName)
  $fixed = $text -replace 'github\.com/rizukirr/muslimtify', "github.com/$Repo"
  # The first manifest said MIT. The project is GPL-3.0 (see LICENSE).
  $fixed = $fixed -replace '(?m)^License: .*$', 'License: GPL-3.0-only'
  if ($fixed -ne $text) { [IO.File]::WriteAllText($file.FullName, $fixed, $utf8) }
}
$stale = Select-String -Path (Join-Path $manifestDir '*.yaml') -Pattern 'rizukirr/muslimtify'
if ($stale) { throw "Old URLs remain in the manifest:`n$($stale -join "`n")" }

Get-ChildItem $manifestDir -Filter *.yaml | ForEach-Object {
  Write-Host "`n--- $($_.Name)"
  Get-Content $_.FullName | Write-Host
}

if ($DryRun) {
  Write-Host "`nDry run: manifest left in $manifestDir, nothing submitted."
  exit 0
}

Invoke-Native 'wingetcreate' @('submit', $manifestDir, '--token', $Token)
Write-Host "`nSubmitted. Track it at https://github.com/microsoft/winget-pkgs/pulls?q=$PackageId+$Version"
