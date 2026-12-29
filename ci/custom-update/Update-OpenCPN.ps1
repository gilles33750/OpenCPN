param(
    [string]$TargetExe,
    [switch]$Rollback,
    [switch]$NonInteractive
)
$ErrorActionPreference = 'Stop'
Set-StrictMode -Version Latest

function Hash-File([string]$Path) {
    return (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToUpperInvariant()
}

function Select-OpenCPN {
    Add-Type -AssemblyName System.Windows.Forms
    $dialog = New-Object System.Windows.Forms.OpenFileDialog
    try {
        $dialog.Title = 'Selectionnez opencpn.exe de votre version CUSTOM (pas OpenCPN officiel)'
        $dialog.Filter = 'OpenCPN (opencpn.exe)|opencpn.exe'
        $dialog.CheckFileExists = $true
        $dialog.Multiselect = $false
        $dialog.FileName = 'opencpn.exe'
        if ($dialog.ShowDialog() -ne [System.Windows.Forms.DialogResult]::OK) {
            return $null
        }
        return $dialog.FileName
    } finally { $dialog.Dispose() }
}

$stage = $null
try {
    $manifestPath = Join-Path $PSScriptRoot 'update-manifest.json'
    $manifest = Get-Content -LiteralPath $manifestPath -Raw | ConvertFrom-Json
    if ($manifest.schema -ne 1 -or $manifest.product -ne 'OpenCPN-Custom-Windows-x86' -or
        $manifest.from_version -notmatch '^\d+\.\d+$' -or
        $manifest.to_version -notmatch '^\d+\.\d+$' -or
        $manifest.from_sha256 -notmatch '^[A-Fa-f0-9]{64}$' -or
        $manifest.to_sha256 -notmatch '^[A-Fa-f0-9]{64}$' -or
        $manifest.from_sha256 -eq $manifest.to_sha256) {
        throw 'Manifeste de mise a jour incorrect.'
    }
    if ($NonInteractive -and [string]::IsNullOrWhiteSpace($TargetExe)) {
        throw 'Le chemin exact de opencpn.exe est requis.'
    }
    if ([string]::IsNullOrWhiteSpace($TargetExe)) {
        $TargetExe = Select-OpenCPN
        if ([string]::IsNullOrWhiteSpace($TargetExe)) {
            Write-Host 'Operation annulee. Aucun fichier modifie.'
            exit 0
        }
    }
    $targetItem = Get-Item -LiteralPath $TargetExe
    if ($targetItem.PSIsContainer -or $targetItem.Name -ine 'opencpn.exe' -or
        ($targetItem.Attributes -band [System.IO.FileAttributes]::ReparsePoint)) {
        throw 'Selectionnez le vrai fichier opencpn.exe de votre installation Custom.'
    }
    $target = $targetItem.FullName
    $folder = $targetItem.DirectoryName
    $oldHash = $manifest.from_sha256.ToUpperInvariant()
    $newHash = $manifest.to_sha256.ToUpperInvariant()
    $currentHash = Hash-File $target

    if ($Rollback) {
        $fromVersion = $manifest.to_version
        $toVersion = $manifest.from_version
        $expectedCurrent = $newHash
        $expectedSource = $oldHash
        if ($currentHash -eq $oldHash) {
            Write-Host "V$toVersion deja presente. Aucun changement."
            exit 0
        }
    } else {
        $fromVersion = $manifest.from_version
        $toVersion = $manifest.to_version
        $expectedCurrent = $oldHash
        $expectedSource = $newHash
        if ($currentHash -eq $newHash) {
            Write-Host "V$toVersion deja presente. Aucun changement."
            exit 0
        }
    }
    # Never overwrite the official program or another release.
    if ($currentHash -ne $expectedCurrent) {
        throw "Version refusee : ce fichier n'est pas exactement OpenCPN Custom V$fromVersion. Aucun fichier modifie."
    }
    if (@(Get-Process -Name 'opencpn' -ErrorAction SilentlyContinue).Count -gt 0) {
        throw 'Fermez toutes les fenetres OpenCPN (Custom et officiel), puis relancez.'
    }
    if ($Rollback) {
        $pattern = "opencpn.exe.navpilot-v$toVersion.*.bak"
        $source = $null
        $backups = @(Get-ChildItem -LiteralPath $folder -Filter $pattern -File |
                     Sort-Object LastWriteTimeUtc -Descending)
        foreach ($candidate in $backups) {
            if ((Hash-File $candidate.FullName) -eq $expectedSource) {
                $source = $candidate.FullName
                break
            }
        }
        if ([string]::IsNullOrWhiteSpace($source)) {
            throw "Sauvegarde V$toVersion valide introuvable. Aucun fichier modifie."
        }
    } else {
        $source = Join-Path $PSScriptRoot 'opencpn.exe'
    }
    if ((Hash-File $source) -ne $expectedSource) {
        throw 'Empreinte SHA256 du fichier de mise a jour incorrecte. Aucun fichier modifie.'
    }
    Write-Host ""
    Write-Host "OpenCPN Custom V$fromVersion -> V$toVersion"
    Write-Host "Cible : $target"
    if (-not $NonInteractive) {
        if ((Read-Host 'Confirmer en tapant OUI') -ine 'OUI') {
            Write-Host 'Operation annulee. Aucun fichier modifie.'
            exit 0
        }
    }

    $stamp = [DateTime]::UtcNow.ToString('yyyyMMdd-HHmmss') + '-' +
             [Guid]::NewGuid().ToString('N').Substring(0,8)
    $backup = Join-Path $folder "opencpn.exe.navpilot-v$fromVersion.$stamp.bak"
    $stage = Join-Path $folder ".navpilot-update-$stamp.tmp"
    # Stage in the same directory/volume. No in-place overwrite or deletion.
    Copy-Item -LiteralPath $source -Destination $stage
    if ((Hash-File $stage) -ne $expectedSource) { throw 'Copie temporaire invalide.' }
    if ((Hash-File $target) -ne $expectedCurrent) {
        throw 'Le fichier cible a change pendant la preparation. Operation annulee.'
    }
    # File.Replace performs the replacement and creates the backup together.
    [System.IO.File]::Replace($stage, $target, $backup)
    $stage = $null
    if ((Hash-File $target) -ne $expectedSource -or (Hash-File $backup) -ne $expectedCurrent) {
        throw "Verification apres remplacement incorrecte. Conservez $backup et contactez le support."
    }
    Write-Host ""
    Write-Host "SUCCES : OpenCPN Custom V$toVersion."
    Write-Host "Sauvegarde : $backup"
    Write-Host 'Cartes, configuration, traces, routes et plugins non modifies.'
    Write-Host 'Relancez OpenCPN Custom avec votre raccourci habituel.'
    exit 0
} catch {
    Write-Host ""
    Write-Host ('ERREUR : ' + $_.Exception.Message) -ForegroundColor Red
    if ($_.Exception -is [System.UnauthorizedAccessException] -or
        $_.Exception.InnerException -is [System.UnauthorizedAccessException]) {
        Write-Host 'Si necessaire, relancez le fichier CMD en tant qu administrateur.'
    }
    exit 1
} finally {
    if ($null -ne $stage -and (Test-Path -LiteralPath $stage)) {
        Remove-Item -LiteralPath $stage -Force -ErrorAction SilentlyContinue
    }
}
