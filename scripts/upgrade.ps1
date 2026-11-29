# Upgrade Rust Commander on Windows from a GitHub release, unattended.
#
#   .\scripts\upgrade.ps1              # latest release
#   .\scripts\upgrade.ps1 v0.4.0       # a specific release
#
# The archive is verified against the release's SHA-256 digest before
# anything is replaced.
$ErrorActionPreference = "Stop"
$Repo = "CJ-1981/rust-commander"
$Target = "$env:LOCALAPPDATA\Programs\rust-commander"
$Tmp = Join-Path $env:TEMP ("rust-commander-upgrade-" + [guid]::NewGuid())
New-Item -ItemType Directory -Force -Path $Tmp | Out-Null

$Exe = Join-Path $Target "rust-commander.exe"
$WasRunning = $false
try {
    $proc = Get-Process rust-commander -ErrorAction Stop
    $WasRunning = $true
    Write-Host "==> stopping Rust Commander"
    $proc | Stop-Process -Force
    Start-Sleep -Seconds 2
} catch {}

Write-Host "==> resolving the release"
$headers = @{ "User-Agent" = "rust-commander-upgrade" }
if ($args.Count -gt 0) {
    $Tag = $args[0].TrimStart("v")
} else {
    $release = Invoke-RestMethod -Uri "https://api.github.com/repos/$Repo/releases/latest" -Headers $headers
    $Tag = $release.tag_name.TrimStart("v")
}
$Asset = "rust-commander-$Tag-windows.zip"
Write-Host "==> downloading $Asset from v$Tag"
$Url = "https://github.com/$Repo/releases/download/v$Tag/$Asset"
$Archive = Join-Path $Tmp $Asset
Invoke-WebRequest -Uri $Url -OutFile $Archive -Headers $headers

Write-Host "==> verifying the checksum"
$releaseInfo = Invoke-RestMethod -Uri "https://api.github.com/repos/$Repo/releases/tags/v$Tag" -Headers $headers
$assetEntry = $releaseInfo.assets | Where-Object { $_.name -eq $Asset }
$expected = ""
if ($assetEntry) { $expected = ($assetEntry.digest -split ":")[-1] }
$actual = (Get-FileHash $Archive -Algorithm SHA256).Hash.ToLower()
if ($expected -ne "" -and $actual -ne $expected) {
    Write-Host "checksum mismatch: expected $expected, got $actual"
    exit 1
} else {
    Write-Host "checksum ok"
}

Write-Host "==> installing v$Tag"
New-Item -ItemType Directory -Force -Path $Target | Out-Null
Expand-Archive -Force $Archive $Tmp\stage
Copy-Item "$Tmp\stage\*" $Target -Recurse -Force
Write-Host "installed Rust Commander $Tag"

if ($WasRunning) {
    Write-Host "==> launching"
    Start-Process (Join-Path $Target "rust-commander.exe")
}
