param(
    [Parameter(Mandatory=$true)][string]$OldArtifactDir,
    [Parameter(Mandatory=$true)][string]$NewExe,
    [Parameter(Mandatory=$true)][string]$OutputDir,
    [Parameter(Mandatory=$true)][string]$FromVersion,
    [Parameter(Mandatory=$true)][string]$ToVersion
)
$ErrorActionPreference = 'Stop'
# Explicitly inspect native tool exit codes, including the expected rejection.
$PSNativeCommandUseErrorActionPreference = $false
Set-StrictMode -Version Latest

function Check-X86([string]$Path) {
    $stream = [System.IO.File]::OpenRead($Path)
    try {
        $reader = [System.IO.BinaryReader]::new($stream)
        if ($reader.ReadUInt16() -ne 0x5A4D) { throw "$Path : missing MZ header" }
        $stream.Position = 0x3c
        $header = $reader.ReadUInt32()
        $stream.Position = $header
        if ($reader.ReadUInt32() -ne 0x00004550 -or $reader.ReadUInt16() -ne 0x014c) {
            throw "$Path : not a Windows x86 executable"
        }
    } finally { $stream.Dispose() }
}

# Use the verified executable from the preceding incremental release when
# available. Retain the installer baseline path for older releases.
$previousExe = Join-Path $OldArtifactDir 'opencpn.exe'
$previousManifest = Join-Path $OldArtifactDir 'update-manifest.json'
if ((Test-Path -LiteralPath $previousExe -PathType Leaf) -and
    (Test-Path -LiteralPath $previousManifest -PathType Leaf)) {
    $previous = Get-Content -LiteralPath $previousManifest -Raw | ConvertFrom-Json
    if ($previous.schema -ne 1 -or
        $previous.product -ne 'OpenCPN-Custom-Windows-x86' -or
        $previous.to_version -ne $FromVersion -or
        (Get-FileHash -LiteralPath $previousExe -Algorithm SHA256).Hash -ne $previous.to_sha256) {
        throw 'Previous update manifest or executable did not match the requested baseline.'
    }
    $oldExe = $previousExe
} else {
    $oldSetups = @(Get-ChildItem -LiteralPath $OldArtifactDir -Recurse -File -Filter '*setup.exe')
    if ($oldSetups.Count -ne 1) { throw 'Expected exactly one previous Custom installer.' }
    $sevenZip = (Get-Command 7z.exe -ErrorAction SilentlyContinue)
    if ($null -eq $sevenZip) { $sevenZipPath = Join-Path $env:ProgramFiles '7-Zip\7z.exe' }
    else { $sevenZipPath = $sevenZip.Source }
    if (-not (Test-Path -LiteralPath $sevenZipPath)) { throw '7-Zip unavailable.' }
    
    $extract = Join-Path $OldArtifactDir 'extracted'
    New-Item -ItemType Directory -Path $extract -Force | Out-Null
    & $sevenZipPath x -y "-o$extract" $oldSetups[0].FullName
    if ($LASTEXITCODE -ne 0) { throw 'Could not extract the previous installer.' }
    $oldExes = @(Get-ChildItem -LiteralPath $extract -Recurse -File -Filter 'opencpn.exe')
    if ($oldExes.Count -ne 1) { throw 'Expected exactly one previous OpenCPN executable.' }
    $oldExe = $oldExes[0].FullName
    
}

Check-X86 $oldExe
Check-X86 $NewExe
$oldHash = (Get-FileHash -LiteralPath $oldExe -Algorithm SHA256).Hash
$newHash = (Get-FileHash -LiteralPath $NewExe -Algorithm SHA256).Hash
if ($oldHash -eq $newHash) { throw 'The old and new binaries are identical.' }

New-Item -ItemType Directory -Path $OutputDir -Force | Out-Null
Copy-Item -LiteralPath $NewExe -Destination (Join-Path $OutputDir 'opencpn.exe')
foreach ($name in @('Update-OpenCPN.ps1', 'Mettre-a-jour.cmd',
                    'Restaurer-version-precedente.cmd', 'README.txt')) {
    Copy-Item -LiteralPath (Join-Path $PSScriptRoot $name) -Destination $OutputDir
}
[ordered]@{
    schema = 1
    product = 'OpenCPN-Custom-Windows-x86'
    from_version = $FromVersion
    to_version = $ToVersion
    from_sha256 = $oldHash
    to_sha256 = $newHash
    source_commit = $env:GITHUB_SHA
} | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $OutputDir 'update-manifest.json') -Encoding utf8

# Exercise the exact delivered updater and rollback against the extracted
# old executable in an isolated directory; test that unrelated files are unchanged.
$testDir = Join-Path $OldArtifactDir 'update-test'
New-Item -ItemType Directory -Path $testDir -Force | Out-Null
$target = Join-Path $testDir 'opencpn.exe'
$untouched = Join-Path $testDir 'opencpn.ini'
Copy-Item -LiteralPath $oldExe -Destination $target
Set-Content -LiteralPath $untouched -Value 'test-user-settings'
$unchangedHash = (Get-FileHash -LiteralPath $untouched -Algorithm SHA256).Hash
$script = Join-Path $OutputDir 'Update-OpenCPN.ps1'
& powershell.exe -NoProfile -ExecutionPolicy Bypass -File $script -TargetExe $target -NonInteractive
if ($LASTEXITCODE -ne 0 -or (Get-FileHash -LiteralPath $target).Hash -ne $newHash) {
    throw 'Update smoke test failed.'
}
& powershell.exe -NoProfile -ExecutionPolicy Bypass -File $script -TargetExe $target -NonInteractive -Rollback
if ($LASTEXITCODE -ne 0 -or (Get-FileHash -LiteralPath $target).Hash -ne $oldHash) {
    throw 'Rollback smoke test failed.'
}
if ((Get-FileHash -LiteralPath $untouched).Hash -ne $unchangedHash) {
    throw 'Unexpected change to user settings.'
}
Set-Content -LiteralPath $target -Value 'unrelated binary'
$unrelatedHash = (Get-FileHash -LiteralPath $target).Hash
& powershell.exe -NoProfile -ExecutionPolicy Bypass -File $script -TargetExe $target -NonInteractive
if ($LASTEXITCODE -eq 0 -or (Get-FileHash -LiteralPath $target).Hash -ne $unrelatedHash) {
    throw 'Wrong-version rejection smoke test failed.'
}
Write-Host 'UPDATE TESTS PASSED (replacement, rollback, user data, wrong version).'
# The expected wrong-version test ended with exit code 1; reset the workflow
# shell's native command exit status via explicit success.
exit 0
